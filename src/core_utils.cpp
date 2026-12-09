// Independent implementations of low-level XCGUI utility exports.
// Semantics follow the official SDK and the cited local decompiled functions.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include "xcgui_undocumented.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>

namespace {

constexpr std::size_t text_capacity = 10240;

template <typename T>
struct LocalBuffer {
    static T* get() {
        thread_local std::array<T, text_capacity> buffer{};
        buffer[0] = 0;
        return buffer.data();
    }
};

std::uint32_t parse_hex_wide(const wchar_t* text) {
    std::uint32_t value = 0;
    std::size_t count = 0;
    while (text[count]) { ++count; }
    if (count > 8) { return 0; }
    for (std::size_t i = 0; i < count; ++i) {
        const wchar_t c = text[i];
        unsigned digit = 16;
        if (c >= L'0' && c <= L'9') { digit = static_cast<unsigned>(c - L'0'); }
        else if (c >= L'a' && c <= L'f') { digit = static_cast<unsigned>(c - L'a' + 10); }
        else if (c >= L'A' && c <= L'F') { digit = static_cast<unsigned>(c - L'A' + 10); }
        if (digit == 16) { return 0; }
        value |= digit << (4 * (count - i - 1));
    }
    return value;
}

std::uint32_t parse_hex_ansi(const char* text) {
    std::uint32_t value = 0;
    std::size_t count = 0;
    while (text[count]) { ++count; }
    if (count > 8) { return 0; }
    for (std::size_t i = 0; i < count; ++i) {
        const char c = text[i];
        unsigned digit = 16;
        if (c >= '0' && c <= '9') { digit = static_cast<unsigned>(c - '0'); }
        else if (c >= 'a' && c <= 'f') { digit = static_cast<unsigned>(c - 'a' + 10); }
        else if (c >= 'A' && c <= 'F') { digit = static_cast<unsigned>(c - 'A' + 10); }
        if (digit == 16) { return 0; }
        value |= digit << (4 * (count - i - 1));
    }
    return value;
}

COLORREF argb_to_color(std::uint32_t argb) {
    COLORREF value = (argb & 0xFF00FF00u) | ((argb & 0xFFu) << 16) | ((argb >> 16) & 0xFFu);
    if ((argb & 0xFF000000u) == 0) { value |= 0xFF000000u; }
    return value;
}

COLORREF parse_color_wide(const wchar_t* text) {
    if (!text) { return 0xFF000000u; }
    if (*text == L'#') { ++text; }
    const std::size_t length = std::wcslen(text);
    if (length == 0) { return 0xFF000000u; }
    wchar_t buffer[10]{};
    if (length != 3) { std::memcpy(buffer, L"FF000000", 9 * sizeof(wchar_t)); }
    if (length == 3) {
        for (int i = 0; i < 3; ++i) {
            buffer[2 * i] = text[i];
            buffer[2 * i + 1] = text[i];
        }
        buffer[6] = 0;
    } else if (length > 8) {
        std::memcpy(buffer, text, 8 * sizeof(wchar_t));
        buffer[8] = 0;
    } else {
        wchar_t* destination = length <= 6 ? buffer + 2 : buffer;
        std::memcpy(destination, text, length * sizeof(wchar_t));
    }
    return argb_to_color(parse_hex_wide(buffer));
}

COLORREF parse_color_ansi(const char* text) {
    if (!text) { return 0xFF000000u; }
    if (*text == '#') { ++text; }
    const std::size_t length = std::strlen(text);
    if (length == 0) { return 0xFF000000u; }
    char buffer[10]{};
    if (length != 3) { std::memcpy(buffer, "FF000000", 9); }
    if (length == 3) {
        for (int i = 0; i < 3; ++i) {
            buffer[2 * i] = text[i];
            buffer[2 * i + 1] = text[i];
        }
        buffer[6] = 0;
    } else if (length > 8) {
        std::memcpy(buffer, text, 8);
        buffer[8] = 0;
    } else {
        char* destination = length <= 6 ? buffer + 2 : buffer;
        std::memcpy(destination, text, length);
    }
    return argb_to_color(parse_hex_ansi(buffer));
}

int utf8_sequence(const unsigned char* data, std::size_t remaining) {
    if (remaining == 0) { return 0; }
    const unsigned char first = data[0];
    if (first < 0x80) { return 1; }
    if ((first & 0xFE) == 0xC0) { return 0; }
    const int length = (first & 0xE0) == 0xC0 ? 2 :
        (first & 0xF0) == 0xE0 ? 3 : (first & 0xF8) == 0xF0 ? 4 :
        (first & 0xFC) == 0xF8 ? 5 : (first & 0xFE) == 0xFC ? 6 : 0;
    if (length == 0 || remaining < static_cast<std::size_t>(length)) { return 0; }
    for (int i = 1; i < length; ++i) {
        if ((data[i] & 0xC0) != 0x80) { return 0; }
    }
    return length;
}

// The recovered conversion stores each decoded sequence in one UTF-16 unit,
// including historical five/six-byte forms; it does not make surrogate pairs.
// This is intentionally preserved rather than replaced by a different codec.
const wchar_t* utf8_to_wide(const char* input, int length) {
    wchar_t* output = LocalBuffer<wchar_t>::get();
    if (!input) { return output; }
    if (length < -1 || (length >= 0 && static_cast<std::int16_t>(length) <= 0)) { return output; }
    const std::size_t available = length < 0 ? std::strlen(input) :
        static_cast<std::size_t>(static_cast<std::int16_t>(length));
    std::size_t position = 0;
    std::size_t count = 0;
    while (position < available && input[position] && count < 10239) {
        const auto* data = reinterpret_cast<const unsigned char*>(input + position);
        const int width = utf8_sequence(data, available - position);
        std::uint32_t value = data[0];
        int advance = 1;
        if (width >= 2) {
            if (width == 2) { value = data[0] & 0x1F; }
            else if (width == 3) { value = data[0] & 0x0F; }
            else if (width == 4) { value = data[0] & 0x07; }
            else if (width == 5) { value = data[0] & 0x03; }
            else { value = data[0] & 0x01; }
            for (int index = 1; index < width; ++index) {
                value = (value << 6) | (data[index] & 0x3F);
            }
            advance = width;
        }
        if (width != 0) {
            output[count++] = static_cast<wchar_t>(value & 0xFFFFu);
        }
        position += advance;
    }
    output[count] = 0;
    return output;
}

std::wstring wide_from_ansi(const char* input) {
    std::wstring result(text_capacity, L'\0');
    if (!input) { result.clear(); return result; }
    const int converted = MultiByteToWideChar(CP_ACP, 0, input, -1, result.data(), 10239);
    if (converted <= 0) { result.clear(); return result; }
    result.resize(static_cast<std::size_t>(converted - 1));
    return result;
}

const char* wide_to_utf8(const wchar_t* input, int length) {
    char* output = LocalBuffer<char>::get();
    if (!input) { return output; }
    std::size_t count = length < 0 ? std::wcslen(input) : static_cast<std::size_t>(length);
    std::size_t bytes = 0;
    for (std::size_t index = 0; index < count && input[index] && bytes < text_capacity - 1; ++index) {
        const std::uint32_t value = static_cast<std::uint16_t>(input[index]);
        if ((value & 0xFF80u) == 0) { output[bytes++] = static_cast<char>(value); }
        else if ((value & 0xF800u) == 0) {
            if (bytes + 2 >= text_capacity) { break; }
            output[bytes++] = static_cast<char>(((value >> 6) & 0x1F) | 0xC0);
            output[bytes++] = static_cast<char>((value & 0x3F) | 0x80);
        } else {
            if (bytes + 3 >= text_capacity) { break; }
            output[bytes++] = static_cast<char>((value >> 12) | 0xE0);
            output[bytes++] = static_cast<char>(((value >> 6) & 0x3F) | 0x80);
            output[bytes++] = static_cast<char>((value & 0x3F) | 0x80);
        }
    }
    output[bytes] = 0;
    return output;
}

const char* wide_to_ansi(const wchar_t* input) {
    char* output = LocalBuffer<char>::get();
    if (!input) { return output; }
    if (WideCharToMultiByte(CP_ACP, 0, input, -1, output, 10239, nullptr, nullptr) <= 0) {
        output[0] = 0;
    }
    return output;
}

} // namespace

extern "C" int WINAPI XC_UnicodeToAnsi(const wchar_t* input, int input_length, char* output, int output_length) {
    const int result = WideCharToMultiByte(CP_ACP, 0, input, input_length, output, output_length, nullptr, nullptr);
    if (result == 0 && output_length > 0) { *output = 0; }
    return result;
}

extern "C" int WINAPI XC_AnsiToUnicode(const char* input, int input_length, wchar_t* output, int output_length) {
    const int result = MultiByteToWideChar(CP_ACP, 0, input, input_length, output, output_length);
    if (result == 0 && output_length > 0) { *output = 0; }
    return result;
}

extern "C" const char* WINAPI XC_itoa(int value) {
    char* output = LocalBuffer<char>::get();
    std::snprintf(output, text_capacity, "%d", value);
    return output;
}

extern "C" const wchar_t* WINAPI XC_itow(int value) {
    wchar_t* output = LocalBuffer<wchar_t>::get();
    std::swprintf(output, text_capacity, L"%d", value);
    return output;
}

extern "C" const char* WINAPI XC_ftoa(float value) {
    char* output = LocalBuffer<char>::get();
    std::snprintf(output, text_capacity, "%f", static_cast<double>(value));
    return output;
}

extern "C" const wchar_t* WINAPI XC_ftow(float value) {
    wchar_t* output = LocalBuffer<wchar_t>::get();
    std::swprintf(output, text_capacity, L"%.2f", static_cast<double>(value));
    return output;
}

extern "C" const wchar_t* WINAPI XC_atow(const char* input) {
    wchar_t* output = LocalBuffer<wchar_t>::get();
    if (input && MultiByteToWideChar(CP_ACP, 0, input, -1, output, 10239) <= 0) { output[0] = 0; }
    return output;
}

extern "C" const char* WINAPI XC_wtoa(const wchar_t* input) { return wide_to_ansi(input); }
extern "C" const wchar_t* WINAPI XC_utf8tow(const char* input) { return utf8_to_wide(input, -1); }
extern "C" const wchar_t* WINAPI XC_utf8towEx(const char* input, int length) { return utf8_to_wide(input, length); }
extern "C" const char* WINAPI XC_utf8toa(const char* input) { return wide_to_ansi(utf8_to_wide(input, -1)); }
extern "C" const char* WINAPI XC_atoutf8(const char* input) {
    const std::wstring wide = wide_from_ansi(input);
    return wide_to_utf8(wide.c_str(), -1);
}
extern "C" const char* WINAPI XC_wtoutf8(const wchar_t* input) { return wide_to_utf8(input, -1); }
extern "C" const char* WINAPI XC_wtoutf8Ex(const wchar_t* input, int length) { return wide_to_utf8(input, length); }

extern "C" const wchar_t* WINAPI XC_i64tow(__int64 value) {
    wchar_t* output = LocalBuffer<wchar_t>::get();
    std::swprintf(output, text_capacity, L"%I64d", value);
    return output;
}

extern "C" const wchar_t* WINAPI XC_fftow(double value) {
    wchar_t* output = LocalBuffer<wchar_t>::get();
    std::swprintf(output, text_capacity, L"%.2f", value);
    return output;
}

extern "C" BOOL WINAPI XC_RectInRect(RECT* first, RECT* second) {
    return first->left < second->right && first->top < second->bottom &&
        first->right > second->left && first->bottom > second->top;
}

extern "C" void WINAPI XC_CombineRect(RECT* destination, RECT* first, RECT* second) {
    destination->left = std::min(first->left, second->left);
    destination->top = std::min(first->top, second->top);
    destination->right = std::max(first->right, second->right);
    destination->bottom = std::max(first->bottom, second->bottom);
}

extern "C" void* WINAPI XC_Malloc(int size) { return std::malloc(static_cast<unsigned int>(size)); }
extern "C" void WINAPI XC_Free(void* pointer) { std::free(pointer); }

extern "C" void WINAPI XC_InitFont(LOGFONTW* font, wchar_t* name, int size, BOOL bold, BOOL italic, BOOL underline, BOOL strikeout) {
    std::memset(font, 0, sizeof(*font));
    font->lfHeight = size;
    font->lfWeight = bold ? FW_BOLD : FW_NORMAL;
    font->lfItalic = static_cast<BYTE>(italic);
    font->lfUnderline = static_cast<BYTE>(underline);
    font->lfStrikeOut = static_cast<BYTE>(strikeout);
    font->lfCharSet = GB2312_CHARSET;
    if (name) { wcsncpy_s(font->lfFaceName, name, _TRUNCATE); }
}

extern "C" COLORREF WINAPI XC_HexToColor(const wchar_t* text) { return parse_color_wide(text); }
extern "C" COLORREF WINAPI XC_HexToColorA(const char* text) { return parse_color_ansi(text); }
extern "C" DWORD WINAPI XC_HexToDec(const wchar_t* text) { return parse_hex_wide(text); }
extern "C" DWORD WINAPI XC_HexToDecA(const char* text) { return parse_hex_ansi(text); }

extern "C" const wchar_t* WINAPI XC_ColorToHex(COLORREF color) {
    wchar_t* output = LocalBuffer<wchar_t>::get();
    std::swprintf(output, text_capacity, L"#%02X%02X%02X%02X",
        static_cast<unsigned>((color >> 24) & 0xFF), static_cast<unsigned>(color & 0xFF),
        static_cast<unsigned>((color >> 8) & 0xFF), static_cast<unsigned>((color >> 16) & 0xFF));
    return output;
}
