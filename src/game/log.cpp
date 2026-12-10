#include "log.h"
#include <cstdarg>
#include <cstdio>

static FILE* g_log = nullptr;

void LogOpen(const char* path) {
    if (!g_log) g_log = std::fopen(path, "w");
}

void Log(const char* fmt, ...) {
    if (!g_log) return;
    va_list ap;
    va_start(ap, fmt);
    std::vfprintf(g_log, fmt, ap);
    va_end(ap);
    std::fputc('\n', g_log);
    std::fflush(g_log);
}
