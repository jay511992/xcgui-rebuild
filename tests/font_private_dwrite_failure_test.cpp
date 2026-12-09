#include <windows.h>
#include "font_private_dwrite_factory.h"
#include "../src/font_private_dwrite.h"
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;
namespace {
unsigned checks = 0;
void require(bool value, const char* message) { ++checks; if (!value) throw std::runtime_error(message); }
using Glyphs = std::array<UINT16, 4>;
Glyphs inspect(xcgui::fonts::PrivateWriteFont& font) {
    require(std::wcscmp(font.Name(), L"XCPriv_20261207_A") == 0, "private loader family");
    const UINT32 codepoints[]{'A', 'B', 'C', 'D'};
    Glyphs glyphs{};
    require(SUCCEEDED(font.Face()->GetGlyphIndices(codepoints, 4, glyphs.data())), "real private font face");
    for (const auto glyph : glyphs) require(glyph != 0, "private witness has all glyphs");
    ComPtr<IDWriteTextLayout> layout;
    require(SUCCEEDED(font.Factory()->CreateTextLayout(L"ABCD", 4, font.Format(), 10000, 10000, &layout)), "post-failure real layout");
    DWRITE_TEXT_METRICS metrics{};
    require(SUCCEEDED(layout->GetMetrics(&metrics)) && metrics.width > 0 && metrics.height > 0, "post-failure real metrics");
    return glyphs;
}
void exclusive(const fs::path& path) {
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    require(file != INVALID_HANDLE_VALUE, "loader failure released file"); require(CloseHandle(file) != FALSE, "file proof close");
}
}
int wmain(int argc, wchar_t** argv) {
    try {
        require(argc == 2, "private fixture path required");
        const fs::path path = fs::absolute(argv[1]);
        std::ifstream stream(path, std::ios::binary);
        std::vector<BYTE> bytes((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
        require(!bytes.empty(), "private source bytes"); stream.close();
        const HMODULE module = LoadLibraryExW(L"DWrite.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        require(module != nullptr, "system DirectWrite only");
        const auto create = reinterpret_cast<decltype(&DWriteCreateFactory)>(GetProcAddress(module, "DWriteCreateFactory"));
        require(create != nullptr, "system factory entry");
        {
            ComPtr<IDWriteFactory> real;
            require(SUCCEEDED(create(DWRITE_FACTORY_TYPE_ISOLATED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(real.GetAddressOf()))), "isolated real factory");
            ComPtr<FontFactoryProbe> probe; probe.Attach(new FontFactoryProbe(real.Get()));
            Glyphs expected{};
            { xcgui::fonts::PrivateWriteFont warm; require(warm.LoadMemory(probe.Get(), bytes.data(), static_cast<UINT>(bytes.size()), 12, 0), "warm native loader"); expected = inspect(warm); }
            const FontFactoryFailure points[]{FontFactoryFailure::file_reference, FontFactoryFailure::file_registration,
                FontFactoryFailure::custom_file, FontFactoryFailure::collection_registration, FontFactoryFailure::collection, FontFactoryFailure::format};
            unsigned faults = 0;
            for (bool memory : {false, true}) for (const auto point : points) {
                if (memory ? point == FontFactoryFailure::file_reference : point == FontFactoryFailure::file_registration || point == FontFactoryFailure::custom_file) continue;
                probe->failure = point; probe->injected = false;
                {
                    xcgui::fonts::PrivateWriteFont font;
                    const bool ok = memory ? font.LoadMemory(probe.Get(), bytes.data(), static_cast<UINT>(bytes.size()), 12, 0)
                                           : font.LoadFile(probe.Get(), path.c_str(), 12, 0);
                    require(!ok && probe->injected, "selected native loader boundary failed"); ++faults;
                }
                require(probe->files == 0 && probe->collections == 0 && probe->References() == 1, "loader/native failure balanced every registration and factory reference");
                exclusive(path);
                {
                    xcgui::fonts::PrivateWriteFont recovered;
                    require(memory ? recovered.LoadMemory(probe.Get(), bytes.data(), static_cast<UINT>(bytes.size()), 12, 0)
                                   : recovered.LoadFile(probe.Get(), path.c_str(), 12, 0), "loader recovery success");
                    require(inspect(recovered) == expected, "loader recovery has exact private witness glyphs");
                }
                require(probe->files == 0 && probe->collections == 0 && probe->References() == 1, "successful recovery releases loader registrations");
                std::printf("LOADER_RECOVERY|memory=%d|boundary=%d|registrations=0|factory-refs=1\n", memory, static_cast<int>(point));
            }
            {
                auto caller = bytes;
                xcgui::fonts::PrivateWriteFont copy;
                require(copy.LoadMemory(probe.Get(), caller.data(), static_cast<UINT>(caller.size()), 12, 0), "private copied-memory font");
                std::fill(caller.begin(), caller.end(), static_cast<BYTE>(0xcc)); caller.clear(); caller.shrink_to_fit();
                require(inspect(copy) == expected, "DWrite owns copied bytes through last font access");
            }
            require(probe->files == 0 && probe->collections == 0 && probe->References() == 1, "copied memory cleanup");
            std::printf("FAULTS|%u\n", faults);
        }
        require(FreeLibrary(module) != FALSE, "system factory/module cleanup");
        std::printf("RESULT=PASS checks=%u\n", checks); return 0;
    } catch (const std::exception& error) { std::fprintf(stderr, "FAIL private DWrite loader: %s\n", error.what()); return 1; }
}
