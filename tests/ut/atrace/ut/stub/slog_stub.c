#include "slog.h"
#include <unistd.h>

int g_log_level = DLOG_WARN;

char *GetLevelString(int level)
{
    switch(level) {
        case DLOG_DEBUG:
            return "DEBUG";
        case DLOG_INFO:
            return "INFO";
        case DLOG_WARN:
            return "WARING";
        case DLOG_ERROR:
            return "ERROR";
        case DLOG_EVENT:
            return "EVENT";
    }
    return "";
}

void DlogRecord(int moduleId, int level, const char *fmt, ...)
{
    va_list args;
    char buffer[4096] = {0};
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    printf("[%s][pid:%d]%s", GetLevelString(level), getpid(), buffer);
    va_end(args);
}

int CheckLogLevel(int moduleId, int level)
{
    if (moduleId & RUN_LOG_MASK) {
        return 1;
    }
    if (level >= g_log_level) {
        return 1;
    }
    return 0;
}
