STD := gnu11
SUPPORTED_ARCHES := x86_64 aarch64 riscv64
WARNINGS_EXTRA := -Wconversion -Wsign-conversion
CPPFLAGS_EXTRA := -I.
LDFLAGS_EXTRA := -Wl,-z,now
CFLAGS_EXTRA := -pthread
LDLIBS := -pthread

SRC_DIRS := user process thread memory io ipc signal time
LIB_SRCS := $(wildcard utils/*.c)
PROGRAMS := $(patsubst %.c,%,$(wildcard $(addsuffix /*.c,$(SRC_DIRS))))

TESTS := fork fork_thread_locals posix_spawnp pthread_create siginfo_and_ucontext
fork_TEST = rc=0; $(2) $(1)/process/fork > /dev/null || rc=$$?; [ "$$rc" -eq 23 ]
fork_thread_locals_TEST = $(2) $(1)/process/fork_thread_locals > /dev/null
posix_spawnp_TEST = $(2) $(1)/process/posix_spawnp > /dev/null
pthread_create_TEST = $(2) $(1)/thread/pthread_create > /dev/null
siginfo_and_ucontext_TEST = $(2) $(1)/signal/siginfo_and_ucontext > /dev/null

include build.mk
