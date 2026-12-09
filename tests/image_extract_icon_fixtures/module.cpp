#include <windows.h>

#ifdef FIXTURE_EXE
int main() { return 0; }
#else
BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
#endif
