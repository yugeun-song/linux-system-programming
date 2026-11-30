# linux-system-programming

Example programs for Linux system programming. Each `.c` file in a topic
directory builds to its own program, and every program links the
async-signal-safe logger in `utils/`.

- Read `README.md` first. "Build" lists the make goals and explains the
  flags whose reasons the build files do not state. "Output" and "Signal
  safety" set the rules for printing, for signal handlers and for the
  child after `fork()`.
- Examples print only through the `PRINT_*()` macros of `utils/log.h`
  and use no stdio.
- `build.mk` holds the rules and flag tables shared with the other
  repositories that build with Make. Put the program list and the flags
  of this tree in `Makefile`. A new topic directory needs an entry in
  `SRC_DIRS` there.
- The code follows the c-programming coding style with no exceptions;
  `README.md` links it under "Coding style". `.clang-format` holds its
  formatting part.
- `make` builds the debug and the sanitize programs, and
  `make format-check` fails when a file needs reformatting. Both goals
  come from `build.mk`, and `make help` lists the others.

## 6. Fail fast at dead ends

When a dispatch enumerates a closed set of cases — across preprocessor
branches (`#if`/`#elif`), C control flow (`if`/`else if`, `switch`), build
scripts (CMake, Make), or helper scripts — do not end the chain at
`else if` or omit `default`. Terminate it with an explicit `else` or
`default` branch that logs or prints the diagnostic context (the offending
value, state, or configuration) and fails immediately (`#error`, `abort`,
non-zero exit, or `FATAL_ERROR`). Crashing clearly with the cause is
better than continuing in an undefined or half-working state. Leave
optional filters and binary feature toggles out of this rule when falling
through is the intended normal path.
