#ifndef UTILS_LOG_H
#define UTILS_LOG_H

#include <unistd.h>

#define PRINT_EMIT(level, errnum, padding, ...) \
    log_emit(PRINT_STDERR, (level), __FILE__, __LINE__, __func__, (errnum), (padding), __VA_ARGS__)

#define PRINT_RESULT(...) \
    log_emit(PRINT_STDOUT, "INFO", __FILE__, __LINE__, __func__, 0, PRINT_PADDING_ON, __VA_ARGS__)

#define PRINT_ASYNC_INFO(...) \
    log_emit(PRINT_ASYNC_STDERR, "INFO", __FILE__, __LINE__, __func__, 0, PRINT_PADDING_ON, __VA_ARGS__)

#define PRINT_ASYNC_PERROR(errnum, ...) \
    log_emit(PRINT_ASYNC_STDERR, "ERR", __FILE__, __LINE__, __func__, (errnum), PRINT_PADDING_ON, __VA_ARGS__)

#define PRINT_INFO(...) PRINT_EMIT("INFO", 0, PRINT_PADDING_ON, __VA_ARGS__)
#define PRINT_WARN(...) PRINT_EMIT("WARN", 0, PRINT_PADDING_ON, __VA_ARGS__)
#define PRINT_ERR(...) PRINT_EMIT("ERR", 0, PRINT_PADDING_ON, __VA_ARGS__)
#define PRINT_WARN_ERRNO(errnum, ...) PRINT_EMIT("WARN", (errnum), PRINT_PADDING_ON, __VA_ARGS__)
#define PRINT_PERROR(errnum, ...) PRINT_EMIT("ERR", (errnum), PRINT_PADDING_ON, __VA_ARGS__)

#define PRINT_INFO_NO_PADDING(...) PRINT_EMIT("INFO", 0, PRINT_PADDING_OFF, __VA_ARGS__)
#define PRINT_WARN_NO_PADDING(...) PRINT_EMIT("WARN", 0, PRINT_PADDING_OFF, __VA_ARGS__)
#define PRINT_ERR_NO_PADDING(...) PRINT_EMIT("ERR", 0, PRINT_PADDING_OFF, __VA_ARGS__)
#define PRINT_WARN_ERRNO_NO_PADDING(errnum, ...) \
    PRINT_EMIT("WARN", (errnum), PRINT_PADDING_OFF, __VA_ARGS__)
#define PRINT_PERROR_NO_PADDING(errnum, ...) \
    PRINT_EMIT("ERR", (errnum), PRINT_PADDING_OFF, __VA_ARGS__)

enum print_padding {
    PRINT_PADDING_OFF = 0,
    PRINT_PADDING_ON,
};

enum print_destination {
    PRINT_STDERR = 0,
    PRINT_STDOUT,
    PRINT_ASYNC_STDERR,
};

void log_emit(enum print_destination destination, const char *level, const char *file, int line, const char *func,
              int errnum, enum print_padding padding, const char *fmt_nullable, ...)
__attribute__((format(printf, 8, 9), cold));

#endif /* UTILS_LOG_H */
