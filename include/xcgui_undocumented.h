// Undocumented PE exports: add only after x64 static evidence is established.
// Use the verified x64 signatures rather than generic integer placeholders.
#ifndef XCGUI_REBUILD_UNDOCUMENTED_H
#define XCGUI_REBUILD_UNDOCUMENTED_H

// Keep this header usable by COM translation units without the full SDK's
// POINTF definition. This is the same opaque handle type as DECLARE_HANDLEX.
typedef struct HIMAGE__* HIMAGE;

#ifdef __cplusplus
extern "C" {
#endif

// These use a pointer/string input and 32-bit scalar return, not struct returns.
#ifdef XCGUI_REBUILD_IMPLEMENTATION
#define XCGUI_UNDOCUMENTED_API
#else
#define XCGUI_UNDOCUMENTED_API __declspec(dllimport)
#endif
XCGUI_UNDOCUMENTED_API COLORREF WINAPI XC_HexToColor(const wchar_t* text);
XCGUI_UNDOCUMENTED_API COLORREF WINAPI XC_HexToColorA(const char* text);
XCGUI_UNDOCUMENTED_API DWORD WINAPI XC_HexToDec(const wchar_t* text);
XCGUI_UNDOCUMENTED_API DWORD WINAPI XC_HexToDecA(const char* text);
XCGUI_UNDOCUMENTED_API const wchar_t* WINAPI XC_ColorToHex(COLORREF color);
XCGUI_UNDOCUMENTED_API const wchar_t* WINAPI XC_i64tow(__int64 value);
XCGUI_UNDOCUMENTED_API const wchar_t* WINAPI XC_fftow(double value);
// Returns the caller's pointer for drive-qualified names, a static combined
// path for relative names, or a static empty string on failure.
XCGUI_UNDOCUMENTED_API const wchar_t* WINAPI XC_MakeFullPath(const wchar_t* pszDir, const wchar_t* pszFile);
XCGUI_UNDOCUMENTED_API void WINAPI XDebug_OutputDebugStringA(const char* text);
XCGUI_UNDOCUMENTED_API void WINAPI XDebug_OutputDebugStringW(const wchar_t* text);
// A non-null message with level >= 2 ends the process.
XCGUI_UNDOCUMENTED_API DWORD WINAPI XDebug_Print(int level, const char* text);
XCGUI_UNDOCUMENTED_API void WINAPI XDebug_Set_OutputDebugString_UTF8(int enable);

// Image slot contract: docs/EVIDENCE-IMAGE-FRAME-ATTACH.md (ordinal 22).
// slot must point to writable HIMAGE storage. The stored frame owns one ref;
// equality is checked before validation, otherwise old is released first.
XCGUI_UNDOCUMENTED_API void WINAPI ImgFrame_Attach(HIMAGE* slot, HIMAGE image);

#ifdef __cplusplus
}
#endif
#endif
