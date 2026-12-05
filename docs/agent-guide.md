# linux-system-programming

Example programs for Linux system programming. Each `.c` file in a topic
directory builds to its own program, and every program links the
async-signal-safe logger in `utils/`.

- In `README.md`, "Build and run" lists the make goals and explains the
  flags whose reasons the build files do not state. "Output and signal
  safety" sets the rules for printing, for signal handlers and for the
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
