// parent: a shell with a console in code page 437. child: a program that uses windows_console.h
#include "windows_console.h"
int main(int argc, char** argv) {
    if (argc == 1) {
        Port::AttachToConsole();
        fprintf(stderr, "[mods] 1 Pok\xC3\xA9mon\n");
        printf("printf Pok\xC3\xA9mon\n");
        fflush(stdout);
        return 0;
    }
    FreeConsole();
    AllocConsole();
    SetConsoleOutputCP(437);
    STARTUPINFOA si = { sizeof si };
    PROCESS_INFORMATION pi;
    HANDLE h = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE, 3, 0, OPEN_EXISTING, 0, 0);
    SetStdHandle(STD_OUTPUT_HANDLE, h), SetStdHandle(STD_ERROR_HANDLE, h);
    if (!CreateProcessA(argv[1], 0, 0, 0, FALSE, 0, 0, 0, &si, &pi)) return 1;
    WaitForSingleObject(pi.hProcess, 20000);
    FILE* out = fopen("out.txt", "w");
    fprintf(out, "%s: code page now %u\n", argv[1], GetConsoleOutputCP());
    for (short y = 0; y < 2; y++) {
        wchar_t w[24]; DWORD n = 0;
        ReadConsoleOutputCharacterW(h, w, 24, COORD{ 0, y }, &n);
        for (DWORD i = 0; i < n; i++) w[i] < 128 ? fprintf(out, "%c", (char)w[i]) : fprintf(out, "<U+%04X>", w[i]);
        fprintf(out, "\n");
    }
    fclose(out);
}
