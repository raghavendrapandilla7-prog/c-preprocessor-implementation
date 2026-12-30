# User-Defined C Preprocessor

A simple user-defined preprocessor written in one C file. It does the basic work of the
standard C preprocessor (`gcc -E`) and shows what happens to source code before
it is compiled.

## Features

- Removes `//` and `/* */` comments
- Inserts the contents of header files: `#include "file.h"`
- Replaces simple macros: `#define MAX 10`

Text inside quotes is never changed. System headers such as `<stdio.h>` are left for the compiler.

## Build and run

```sh
make
./preprocessor sample/main.c > main.i
```

## Example

Input:

```c
#define MAX 10
int a = MAX; // limit
```

Output:

```c
int a = 10;
```

## How it works

The program reads one line at a time:

1. `remove_comments` deletes comments.
2. `add_macro` saves each `#define` name and value in an array.
3. `include_file` opens the header and processes it in the same way.
4. `expand_macros` replaces macro names in all other lines and prints them.

## Limitations

- Macros with arguments, such as `SQUARE(x)`, are not supported
- `#ifdef`, `#if`, `#undef` and other directives are not supported
- Lines ending in `\` are not supported

These give an error message with the file name and line number.

## Tests

```sh
make test
```

## License

[MIT](LICENSE)
