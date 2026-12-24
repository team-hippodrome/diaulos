// What a console shows of diaulos's log line under a code page, set up as AttachToConsole does (src/port/main.cpp)
#include <windows.h>
#include <io.h>
#include <cstdio>
#include <cstdlib>
int main(int, char** argv) {
    FreeConsole();
    if (!AllocConsole()) return 1;
    FILE* f;
    SetConsoleOutputCP(atoi(argv[1]));
    freopen_s(&f, "CONOUT$", "w", stderr);
    setvbuf(stderr, nullptr, _IONBF, 0);
    fprintf(stderr, "%s: 1 Pok\xC3\xA9mon\n", "A");
    fputs("fputs Pok\xC3\xA9mon\n", stderr);
    for (const char* p = "bytes Pok\xC3\xA9mon\n"; *p; p++) fputc(*p, stderr);
    HANDLE h = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE, 3, 0, OPEN_EXISTING, 0, 0);
    FILE* out = fopen("out.txt", "w");
    fprintf(out, "code page %u\n", GetConsoleOutputCP());
    for (short y = 0; y < 3; y++) {
        wchar_t w[24]; DWORD n = 0;
        ReadConsoleOutputCharacterW(h, w, 24, COORD{ 0, y }, &n);
        for (DWORD i = 0; i < n; i++) w[i] < 128 ? fprintf(out, "%c", (char)w[i]) : fprintf(out, "<U+%04X>", w[i]);
        fprintf(out, "\n");
    }
    fclose(out);
}
