# ncal-blood

Display a calendar and the date of Easter: the BSD `cal(1)` and `ncal(1)`.

```
$ ncal -w 9 1752
    September 1752
Mo    18 25
Tu  1 19 26
We  2 20 27
Th 14 21 28
Fr 15 22 29
Sa 16 23 30
Su 17 24
      38 39
```

[Blood](https://github.com/anomalyco/blood) port of the Rust
[`ncal`](https://github.com/mikemadden42/ncal), itself a port of the C sources
in macOS 26 (`misc_cmds-45`), which come from FreeBSD. It behaves like the Rust
port, whose README lists the deliberate differences from the original. See
`man/ncal.1` for the options. macOS and Linux only.

## Build and test

```sh
make                             # builds ncal, and cal as a link to it
make check                       # types, ownership and lints
make test                        # unit tests, and tests/run_tests.sh
make compare REF=some/directory  # against another ncal and cal
```

This needs Blood 0.0.28, Clang 16 or newer, and ncurses, for highlighting.
ncurses is part of macOS; on Linux, install its development package (such as
`libncurses-dev`). If `blood` isn't in your `PATH`, use `make BLOOD=/path/to/blood`.

There is a single program, which behaves like `cal` if its name starts with
that. To install it, copy or link it under both names.

## Layout

| File             | Contents                                             |
| ---------------- | ---------------------------------------------------- |
| `main.blood`     | the program: runs the options, and reports errors    |
| `options.blood`  | command line parsing                                 |
| `calendar.blood` | dates, day numbers, weekdays and weeks               |
| `easter.blood`   | dates of Easter                                      |
| `reform.blood`   | switches from the Julian to the Gregorian calendar   |
| `render.blood`   | layout of months and years                           |
| `names.blood`    | names of months and weekdays in the user's locale    |
| `system.blood`   | declarations for `ncal_sys.c`                        |
| `ncal_sys.c`     | the C library calls that Blood's `std` doesn't offer |

Blood has no locales, `strftime`, or terminal database, so these come from C.
`package.blood` compiles that part into the program.

Text widths come from `std.text.char_width`. For some vowel signs, such as those
of Bengali, Tamil and Malayalam, it has one column where the Rust port has none,
so months can be aligned differently in those languages.

## License

MIT for the port (`LICENSE`); the original's BSD license (`LICENSE-BSD`)
applies as well.
