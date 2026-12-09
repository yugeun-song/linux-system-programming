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

include build.mk
