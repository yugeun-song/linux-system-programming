#define _GNU_SOURCE

#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/ucontext.h>
#include <unistd.h>

#include "utils/log.h"

static volatile sig_atomic_t gs_log_fd = -1;

#if defined(__x86_64__)
#define UC_PC(uc) ((unsigned long long)(uc)->uc_mcontext.gregs[REG_RIP])
#define UC_SP(uc) ((unsigned long long)(uc)->uc_mcontext.gregs[REG_RSP])
#elif defined(__aarch64__)
#define UC_PC(uc) ((unsigned long long)(uc)->uc_mcontext.pc)
#define UC_SP(uc) ((unsigned long long)(uc)->uc_mcontext.sp)
#elif defined(__riscv) && (__riscv_xlen == 64)
#define UC_PC(uc) ((unsigned long long)(uc)->uc_mcontext.__gregs[REG_PC])
#define UC_SP(uc) ((unsigned long long)(uc)->uc_mcontext.__gregs[REG_SP])
#else
#error "unsupported architecture (need x86_64, aarch64, or rv64)"
#endif

static const char *get_si_code_name(int si_code)
{
    switch (si_code) {
    case SI_USER:
        return "SI_USER";
    case SI_KERNEL:
        return "SI_KERNEL";
    case SI_QUEUE:
        return "SI_QUEUE";
    case SI_TIMER:
        return "SI_TIMER";
    case SI_MESGQ:
        return "SI_MESGQ";
    case SI_ASYNCIO:
        return "SI_ASYNCIO";
    case SI_SIGIO:
        return "SI_SIGIO";
    case SI_TKILL:
        return "SI_TKILL";
    default:
        return "?";
    }
}

static void handle_signal(int signum, siginfo_t *mut_info, void *mut_ucontext)
{
    int saved_errno = errno;
    const ucontext_t *uc = mut_ucontext;

    PRINT_QUEUED_INFO(gs_log_fd, "signum=%d si_code=%s si_pid=%d pc=0x%016llx sp=0x%016llx",
                      signum,
                      get_si_code_name(mut_info->si_code),
                      mut_info->si_pid,
                      UC_PC(uc),
                      UC_SP(uc));

    errno = saved_errno;
}

int main(void)
{
    int log_fds[2];
    if (log_open_queue(log_fds) < 0) {
        PRINT_PERROR(errno, "failed to open signal log queue");
        return EXIT_FAILURE;
    }
    gs_log_fd = log_fds[1];

    struct sigaction sa = { 0 };
    sa.sa_sigaction = handle_signal;
    sa.sa_flags = SA_SIGINFO;

    if (sigemptyset(&sa.sa_mask) == -1) {
        PRINT_PERROR(errno, "failed to initialize signal set with sigemptyset");
        return EXIT_FAILURE;
    }

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        PRINT_PERROR(errno, "failed to register SIGINT handler");
        return EXIT_FAILURE;
    }

    PRINT_INFO("raising SIGINT to inspect signal context");

    if (raise(SIGINT) != 0) {
        PRINT_PERROR(errno, "failed to raise SIGINT");
        return EXIT_FAILURE;
    }

    if (log_drain_queue(log_fds[0], STDERR_FILENO) < 0) {
        PRINT_PERROR(errno, "failed to drain signal log queue");
        return EXIT_FAILURE;
    }

    gs_log_fd = -1;
    close(log_fds[1]);
    close(log_fds[0]);
    PRINT_INFO("finished");
    return 0;
}
