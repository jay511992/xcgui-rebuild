// Undocumented PE exports: add only after x64 static evidence is established.
// Generic decompiler __int64 placeholders are not sufficient evidence.
#ifndef XCGUI_REBUILD_UNDOCUMENTED_H
#define XCGUI_REBUILD_UNDOCUMENTED_H

// Keep this header usable by COM translation units without the full SDK's
// POINTF definition. This is the same opaque handle type as DECLARE_HANDLEX.
typedef struct HIMAGE__* HIMAGE;

#ifdef __cplusplus
extern "C" {
#endif

// Evidence: 1800387C0/180038960/180038C80/180038C00/180038B50.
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
// Evidence: 180017C80 (signed __int64), 180017D30 (double in XMM0).
XCGUI_UNDOCUMENTED_API const wchar_t* WINAPI XC_i64tow(__int64 value);
XCGUI_UNDOCUMENTED_API const wchar_t* WINAPI XC_fftow(double value);
// Evidence: 180038770 - two LPCWSTR arguments, pointer return; returns the caller's own
// pointer for drive-qualified names, otherwise a function-local static MAX_PATH buffer
// filled by PathCombineW, or a static empty string on NULL/empty/failure.
XCGUI_UNDOCUMENTED_API const wchar_t* WINAPI XC_MakeFullPath(const wchar_t* pszDir, const wchar_t* pszFile);
// Evidence: 18005FA00 / 18005FA80 - one pointer argument, void return; the A form
// converts CP_ACP to UTF-16 when the UTF-8 flag is set, the W form runs a manual
// UTF-16 -> UTF-8 encoder (1-3 bytes per code unit) under the same flag.
XCGUI_UNDOCUMENTED_API void WINAPI XDebug_OutputDebugStringA(const char* text);
XCGUI_UNDOCUMENTED_API void WINAPI XDebug_OutputDebugStringW(const wchar_t* text);
// Evidence: 18005F400 - ECX level, RDX pointer, 32-bit DWORD return; level >= 2
// enters the fatal branch, which with the default flags calls exit(0).
XCGUI_UNDOCUMENTED_API DWORD WINAPI XDebug_Print(int level, const char* text);
// Evidence: 18005FBE0 - one 32-bit integer argument, void return, global flag store.
XCGUI_UNDOCUMENTED_API void WINAPI XDebug_Set_OutputDebugString_UTF8(int enable);

// Target-bound ABI: docs/abi-evidence/image-frame-attach (ordinal 22).
// slot must point to writable HIMAGE storage. The stored frame owns one ref;
// equality is checked before validation, otherwise old is released first.
XCGUI_UNDOCUMENTED_API void WINAPI ImgFrame_Attach(HIMAGE* slot, HIMAGE image);

#ifdef __cplusplus
}
#endif
#endif
