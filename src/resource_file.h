#pragma once
#include <windows.h>
#include <string>

namespace xcgui::resource_file {
using LoadCallback = BOOL (CALLBACK*)(const wchar_t*);
enum class Usage { image, local_template };

// No graphics initialization is needed for path state or template file lookup.
void AppendInitialDirectories();
BOOL DelayLoad();
bool RequestLoad(const wchar_t* file);
std::wstring Resolve(const wchar_t* file, Usage usage = Usage::image);
bool IsImageFileName(const wchar_t* file);
} // namespace xcgui::resource_file
