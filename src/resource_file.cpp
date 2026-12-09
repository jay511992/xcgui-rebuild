// Shared file lookup, independent of GDI+/WIC and template construction.
#include "resource_file.h"
#include <shlwapi.h>
#include <io.h>
#include <algorithm>
#include <cwchar>
#include <vector>

extern "C" BOOL WINAPI XC_IsInit();

namespace xcgui::resource_file {
namespace {
// The original keeps these until module destruction, including across Exit/Init.
std::vector<std::wstring> directories;
BOOL delay_load = FALSE;
LoadCallback load_callback = nullptr;

bool LocalFileName(const wchar_t* file) {
    if (!file || !*file || (file[0] == L'\\' && file[1] == L'\\')) return false;
    const DWORD required = GetFullPathNameW(file, 0, nullptr, nullptr);
    if (!required || required > 32768) return false;
    std::wstring absolute(required, L'\0');
    const DWORD length = GetFullPathNameW(file, required, absolute.data(), nullptr);
    if (!length || length >= required || length < 3 || absolute[1] != L':') return false;
    const wchar_t drive[] = {absolute[0], L':', L'\\', L'\0'};
    return GetDriveTypeW(drive) != DRIVE_REMOTE;
}

struct Lookup {
    std::wstring path;
    bool found = false;
    bool attempted = false;
};

Lookup Search(const wchar_t* file, Usage usage) {
    Lookup result;
    if (!file || !*file) return result;
    const bool local = usage == Usage::local_template;
    if (local && !LocalFileName(file)) return result;
    if (file[1] == L':' || (local && !XC_IsInit())) {
        // Keep the established pre-Init local-template entry point usable.
        if (!local && std::wcslen(file) >= MAX_PATH) return result;
        result.path = file;
        result.attempted = true;
        result.found = _waccess(result.path.c_str(), 0) == 0;
        if (file[1] == L':' || result.found || directories.empty()) return result;
    }
    wchar_t combined[MAX_PATH]{};
    for (const auto& directory : directories) {
        if (PathCombineW(combined, directory.c_str(), file) && (!local || LocalFileName(combined))) {
            result.path = combined;
            result.attempted = true;
            if (_waccess(combined, 0) == 0) {
                result.found = true;
                break;
            }
        }
    }
    return result;
}
} // namespace

void AppendInitialDirectories() {
    wchar_t path[MAX_PATH]{};
    const DWORD exe_length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (exe_length && exe_length < MAX_PATH && PathRemoveFileSpecW(path)) directories.emplace_back(path);
    const DWORD cwd_length = GetCurrentDirectoryW(MAX_PATH, path);
    if (cwd_length && cwd_length < MAX_PATH) directories.emplace_back(path);
}

BOOL DelayLoad() { return delay_load; }

bool RequestLoad(const wchar_t* file) {
    return delay_load && load_callback && load_callback(file) != FALSE;
}

std::wstring Resolve(const wchar_t* file, Usage usage) {
    auto result = Search(file, usage);
    if (!result.found && result.attempted && RequestLoad(file)) result = Search(file, usage);
    // A missing file retains the last combined path. GDI delayed publication
    // and its later callback observe this exact path, not the original name.
    return result.path;
}

bool IsImageFileName(const wchar_t* file) {
    if (!file) return false;
    const auto* extension = std::wcsrchr(file, L'.');
    if (!extension) return false;
    for (const auto* allowed : {L".png", L".PNG", L".jpg", L".JPG", L".jpeg", L".JPEG",
                                L".gif", L".GIF", L".bmp", L".BMP", L".ico", L".ICO"}) {
        if (std::wcscmp(extension, allowed) == 0) return true;
    }
    return false;
}
} // namespace xcgui::resource_file

extern "C" void WINAPI XC_AddFileSearchPath(const wchar_t* path) {
    if (!path) return;
    try {
        auto& paths = xcgui::resource_file::directories;
        if (std::find(paths.begin(), paths.end(), path) == paths.end()) paths.emplace_back(path);
    } catch (...) { }
}
extern "C" void WINAPI XRes_EnableDelayLoad(BOOL enabled) { xcgui::resource_file::delay_load = enabled; }
extern "C" void WINAPI XRes_SetLoadFileCallback(xcgui::resource_file::LoadCallback callback) {
    xcgui::resource_file::load_callback = callback;
}
