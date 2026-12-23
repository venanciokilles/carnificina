#pragma once
// mensagem de erro: no terminal e, no Windows, também numa janela (lá o jogo abre sem terminal)
#include <SDL3/SDL_messagebox.h>
#include <cstdarg>
#include <cstdio>
inline bool semJanela = false; // --headless
inline void falha(const char* f, ...) {
    char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); fputs(b, stderr); fflush(stderr);
#ifdef _WIN32
    if (!semJanela) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Carnificina", b, nullptr);
#endif
}
