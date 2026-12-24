#ifndef WINDOWS_CONSOLE_H
#define WINDOWS_CONSOLE_H
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace Port {
// diaulos.exe is a window-only program (no console window of its own); stdout/stderr (logs, crash reports) still
// reach a console when there is one. Output redirected to a file or pipe (diaulos.exe 2> log.txt) is kept as is;
// otherwise the program writes to the console of the shell it was started from, or to a console of its own with
// PORT_CONSOLE=1.
inline void AttachToConsole() {
    DWORD type = GetFileType(GetStdHandle(STD_ERROR_HANDLE));
    if (type == FILE_TYPE_DISK || type == FILE_TYPE_PIPE) {
        return;
    }
    const char* want = getenv("PORT_CONSOLE");
    if (!AttachConsole(ATTACH_PARENT_PROCESS)) {
        if (GetLastError() == ERROR_ACCESS_DENIED) { // it has one already, built as a console program
            SetConsoleOutputCP(CP_UTF8);
            return;
        }
        if (!(want != nullptr && strcmp(want, "1") == 0 && AllocConsole())) {
            return;
        }
    }
    SetConsoleOutputCP(CP_UTF8); // the text is UTF-8; a console starts with the system's old code page ("Pok├⌐mon")
    FILE* f;
    freopen_s(&f, "CONOUT$", "w", stdout);
    freopen_s(&f, "CONOUT$", "w", stderr);
    setvbuf(stderr, nullptr, _IONBF, 0);
    // for code that writes to the handles directly (spdlog's console sink)
    SetStdHandle(STD_OUTPUT_HANDLE, (HANDLE)_get_osfhandle(_fileno(stdout)));
    SetStdHandle(STD_ERROR_HANDLE, (HANDLE)_get_osfhandle(_fileno(stderr)));
}
} // namespace Port
#endif
#endif
