#ifndef TEMPO_H
#define TEMPO_H

#ifdef _WIN32
#include <windows.h>
static double tempo_agora_ms(void) {
    LARGE_INTEGER contador, frequencia;
    if (!QueryPerformanceFrequency(&frequencia) || !QueryPerformanceCounter(&contador)) return 0.0;
    return 1000.0 * (double)contador.QuadPart / (double)frequencia.QuadPart;
}
#else
#include <sys/time.h>
static double tempo_agora_ms(void) {
    struct timeval agora;
    if (gettimeofday(&agora, NULL) != 0) return 0.0;
    return 1000.0 * (double)agora.tv_sec + (double)agora.tv_usec / 1000.0;
}
#endif

#endif
