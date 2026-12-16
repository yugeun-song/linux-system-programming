#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "utils/log.h"

static __thread int gs_tls_value;

static void report_child_tls(int log_fd)
{
    PRINT_QUEUED_INFO(log_fd, "child tls=%d", gs_tls_value);
}

int main(void)
{
    gs_tls_value = 1000;
    PRINT_INFO("forking with tls=%d", gs_tls_value);

    int log_fds[2];
    if (log_open_queue(log_fds) < 0) {
        PRINT_PERROR(errno, "failed to open child log queue");
        return EXIT_FAILURE;
    }

    pid_t pid = fork();
    if (pid < 0) {
        PRINT_PERROR(errno, "fork failed");
        return EXIT_FAILURE;
    } else if (pid == 0) {
        report_child_tls(log_fds[1]);
        _exit(0);
    }

    while (waitpid(pid, NULL, 0) == -1) {
        if (errno != EINTR) {
            PRINT_PERROR(errno, "waitpid failed");
            return EXIT_FAILURE;
        }
    }

    if (log_drain_queue(log_fds[0], STDERR_FILENO) < 0) {
        PRINT_PERROR(errno, "failed to drain child log queue");
        return EXIT_FAILURE;
    }

    close(log_fds[1]);
    close(log_fds[0]);
    PRINT_INFO("child exited");

    return 0;
}
