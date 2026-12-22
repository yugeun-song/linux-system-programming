# linux-system-programming

Example programs for Linux system programming (processes, signals, threads, and async-signal-safe logging).

## Targets

- **OS**: Linux only (glibc `>= 2.32` for `strerrordesc_np()`; `gettid()` and `uc_mcontext` in `signal/siginfo_and_ucontext.c` use GNU/Linux extensions).
- **Architectures**: `x86_64`, `aarch64`, and `riscv64` (`signal/siginfo_and_ucontext.c` guards with `#error` outside those three).
- **Toolchains**: GCC or Clang (GNU11, `-std=gnu11`), GNU Make. Cross builds follow Linux kernel conventions (`CROSS_COMPILE=`, `LLVM=1`, or `CC=`).

## Layout

Each `.c` under a topic directory builds into `bin/<arch>-linux-<cc>/<mode>/<dir>/<name>`; `utils/` compiles into every program. New `.c` files in an existing topic directory are picked up automatically; new topic directories go into `SRC_DIRS` in `Makefile`.

| Path | Contents |
|---|---|
| `utils/` | `log.c`, `log.h` — async-signal-safe logging library linked into all programs |
| `process/` | `fork.c`, `fork_thread_locals.c`, `posix_spawnp.c` |
| `signal/` | `sigaction_basics.c`, `siginfo_and_ucontext.c`, `mutex_in_signal_handler.c` |
| `thread/` | `pthread_create.c` |
| `io/`, `ipc/`, `memory/`, `time/`, `user/` | reserved topic directories listed in `SRC_DIRS` |
| `Makefile`, `build.mk` | project config (`Makefile`) and shared Make rules (`build.mk`) |
| `scripts/` | `audit-binaries.py`, `check-column-limit.py`, `runtime.py`, `shell-completion.sh`, `tests.json`, `tools.py` |

## Build and run

The default build uses GNU Make's native `CC` (normally `cc`) with the running
Linux host's architecture. Supply `CROSS_COMPILE=` or a compiler on the command
line for a different target. `TARGET_ARCH=` can assert the requested architecture.
The build checks the compiler's actual Linux target, then compiles and links the
requested sources. A target mismatch or a compiler or linker error stops the build. An explicit `sanitize` goal also fails if its runtime cannot link.

For Clang cross builds, `LLVM=1 CROSS_COMPILE=<prefix>` derives the target
and sysroot from the matching GCC toolchain. Set `SYSROOT=<dir>` to select
headers and libraries explicitly. The same sysroot is used by QEMU user mode.

GNU builds use BFD and GNU `readelf`, and Debug uses gprof where it links.
Clang builds use LLD and `llvm-readelf`. Use GDB for GCC output and LLDB for
Clang output. On targets with the Clang XRay runtime, build with
`CFLAGS=-fxray-instrument LDFLAGS=-fxray-instrument`, set
`XRAY_OPTIONS="patch_premain=true xray_mode=xray-basic"` when running the binary
and analyze its trace with `llvm-xray account --instr_map=<binary> <trace>`.

Run `source scripts/shell-completion.sh` in Bash or Zsh from the repository,
then use Tab after `make` for goals, build targets and options such as
`PROFILE=`. Use `make help` for command descriptions.

With `argcomplete` installed, the same Bash or Zsh script enables Tab completion
for `./scripts/runtime.py` and `./scripts/tools.py` when run from the checkout.

```bash
make                                            # debug and sanitize builds (one job per CPU)
make release                                    # -O2, hardened, PIE, LTO
make LLVM=1                                     # build with clang + lld
make CROSS_COMPILE=aarch64-linux-gnu- check     # cross-build every supported mode
make compdb                                      # export compiler commands for editor tools
make help                                       # goals, variables, and programs
```

### Build types

`build.mk` probes every compiler and linker flag once per toolchain and drops unsupported flags. All modes use `-std=gnu11 -Wall -Wextra -pedantic -Wshadow -Wno-unused-parameter -Wformat -Werror=format-security -Wconversion -Wsign-conversion -pthread -I.` and link with `-Wl,-z,now -pthread`.

- **Debug**: `-O0 -ggdb3 -fno-builtin -fno-inline -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -fno-optimize-sibling-calls -fasynchronous-unwind-tables -grecord-gcc-switches -pg -fno-pie`, no default hardening, linked `-no-pie -rdynamic -Wl,--build-id`.
- **Sanitize**: Debug plus `-fsanitize=<SANITIZE> -fno-sanitize-recover=all` (`address,undefined` by default).
- **Release**: `-O2 -g -fexceptions`, stack/CFI hardening, `_FORTIFY_SOURCE=3`, `-DNDEBUG`, `-fPIE`, linked `-pie -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack -Wl,-z,pack-relative-relocs -Wl,--as-needed -Wl,--build-id`, with LTO.

Why project-specific flags are set:

- `-Wl,-z,now` resolves all PLT entries before `main()`, preventing lazy dynamic-linker calls inside a signal handler (not async-signal-safe).
- `-pthread` is passed at compile and link time so headers and `clangd` match the build.
- `-pg` in Debug/Sanitize writes `gmon.out` in the working directory; children exiting via `_exit()` write none.

### Goals and variables

| Goal | Effect |
|---|---|
| `all` (default) | `debug` and `sanitize`, or `release` with `PROFILE=release` |
| `debug`, `sanitize`, `release`, `<dir>/<name>` | build a mode or a single program (`PROFILE` mode) |
| `check` | build Debug, Release, and Sanitize when the toolchain supports it |
| `compdb` | export compile commands for the selected profile |
| `clean`, `distclean`, `list`, `help` | clean outputs, list programs, or print help |

Variables: `PROFILE=debug|release` (default `debug`), `SANITIZE=<list>` (default `address,undefined`), `CROSS_COMPILE=<prefix>`, `LLVM=1`, `CC=<compiler>`. Once `make compdb` writes `compile_commands.json`, later builds refresh it when flags change.

## Verification

Build and test in one shell command, or repeat the second command against an
existing build. Substitute the target reported by Make for the example preset.

```sh
make check &&
  python3 scripts/runtime.py test x86_64-linux-gcc
```

Use `python3 scripts/runtime.py --help` to run or debug one binary. For editor
indexes, run `make compdb` followed by `python3 scripts/tools.py index`.

- `make check` builds every supported profile. `python3 scripts/runtime.py test x86_64-linux-gcc` runs five non-interactive tests with ASan leak detection and UBSan stack traces: `process/fork` (asserts child exit code `23`), `process/fork_thread_locals`, `process/posix_spawnp`, `thread/pthread_create`, and `signal/siginfo_and_ucontext`.
- `signal/sigaction_basics` waits for an external signal (`SIGINT`/`SIGTERM`), and `signal/mutex_in_signal_handler` deliberately deadlocks in its final stage, so neither runs in the runtime suite.
- `python3 scripts/tools.py --help` lists audit, source checks, and editor commands.

## Output and signal safety

Examples use the `PRINT_*()` macros in `utils/log.h`. Logs go to stderr and `PRINT_RESULT()` writes to stdout. The logger retries interrupted or partial output writes without stdio:

```text
HH:MM:SS.mmm [LEVEL] [pid/tid] file:line func(): message: description (errno=N)
```

- Use `PRINT_INFO()`, `PRINT_WARN()`, `PRINT_ERR()`, `PRINT_PERROR(errnum, ...)`, `PRINT_WARN_ERRNO(errnum, ...)`, and their `*_NO_PADDING()` variants in normal execution. Pass `errno` or a `pthread_*` or `posix_spawn*` return code directly.
- Use `PRINT_ASYNC_INFO()` and `PRINT_ASYNC_PERROR(errnum, ...)` in signal handlers and in children between `fork()` and `exec` or `_exit()`. Evaluate their arguments with the same restrictions as other code in those contexts. The macros format into a local buffer, preserve `errno`, and enqueue each record with one nonblocking system call. The async path uses no mutex, heap allocation, or output descriptor. Compiler sanitizers may add runtime calls in sanitize builds.
- The logger opens a nonblocking pipe before `main()`. Each queued record fits in one atomic pipe write. Normal logging drains a bounded batch to stderr before printing its own record, and normal process exit drains another batch. The parent can drain a child's records after `waitpid()`. When the pipe is unavailable or full, the logger drops async records. Records can also remain queued if execution stops before a drain.
- Pipe and socket writes use nonblocking I/O. A full destination can lose output. For a blocking pipe, the logger opens a separate nonblocking descriptor through `/proc/self/fd` and drops output if it cannot open that descriptor. Regular files and terminals can block during normal logging. Concurrent callers format independently, and output destinations that accept partial writes can interleave records.
- The logger preserves `errno` and restores the caller's signal mask. It blocks `SIGPIPE` and `SIGXFSZ` around output writes and attempts to consume a write-generated signal when that signal was not already pending. Linux write and signal-wait system calls avoid deferred cancellation points. Timestamp formatting uses `CLOCK_REALTIME` modulo one day.
- The formatter accepts a subset of `printf` (integer, character, string, pointer, `%m`, and `%#m`). It clamps field widths and precision, caps records at 1023 bytes, and prints floating-point specifiers verbatim while consuming their arguments.
- The last stage of `signal/mutex_in_signal_handler.c` deliberately deadlocks when the holding thread tries to lock `gs_mutex` again from a `SIGALRM` handler. The main thread prints the expected deadlock before arming the alarm because it cannot drain the handler's log afterward.

## Coding style

Follows [`c-programming/docs/coding-style.en.md`](https://github.com/yugeun-song/c-programming/blob/main/docs/coding-style.en.md) ([Korean edition](https://github.com/yugeun-song/c-programming/blob/main/docs/coding-style.ko.md)) with no exceptions. `.clang-format`, `.editorconfig`, `.gitattributes`, `.clangd`, `.ctags.d/default.ctags`, and `ruff.toml` enforce formatting and tool settings.
