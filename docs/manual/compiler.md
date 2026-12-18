# The compiler

`lathe cc` is Lathe's own C++ compiler and linker (stage 5b). It reads the C++20 that the SDK and game modules use and will write the same PE modules that clang and lld write today, so a game needs no outside toolchain. This page says what is built, what each part accepts and refuses, and the limits it keeps.

The code lives in `src/code/compile`:

| Folder | Job |
| --- | --- |
| `front/names` | Interned names: every identifier becomes a number once, keywords first |
| `front/expand` | The preprocessor |

## Names

`code::name_table` holds every identifier of a unit once, with its letters in an arena. `names_start` puts the C++ keywords and the compiler's built-in names first, in the order of `code::keyword`, so a keyword is recognized by comparing two numbers. Lookups hash the letters once (FNV-1a) and probe an open table that doubles at half full.

## The preprocessor

`code::expand_path ( path, settings, names, into, report )` reads a file and everything it includes and leaves the finished tokens in `into.out`, ending with an end token. `expand_text` does the same for text in memory. Each token keeps the file, line and column it came from; tokens made by a macro carry the place where the outermost macro was used, so errors point at the line a developer wrote.

| Part | Behavior |
| --- | --- |
| Lines | Backslash-newline joins lines before anything else; a byte order mark is skipped |
| `#include "file"` | Looked for beside the including file, then in each include folder in order |
| `#include <file>` | Looked for in the include folders only. A path made by a macro is expanded first |
| `#include_next` | Continues the search after the folder the current file came from |
| `#pragma once`, `_Pragma ( "once" )` | The file is read only once per unit. Other pragmas are ignored |
| `#define`, `#undef` | Object and function macros, `...` with `__VA_ARGS__` and `__VA_OPT__`, `#` and `##`. Defining a macro again with another body gives a warning |
| `#if`, `#ifdef`, `#ifndef`, `#elif`, `#elifdef`, `#elifndef`, `#else`, `#endif` | Conditions use 64-bit arithmetic with C++ rules for unsigned values; `defined`, `__has_include`, `__has_include_next`, `__has_builtin`, `__has_attribute` and `__has_cpp_attribute` are understood; names left after expansion count as 0 |
| `#error`, `#warning` | An error or a warning with the line's text |
| `#line`, `#ident` | Accepted and ignored |
| Built-in macros | `__FILE__`, `__LINE__`, `__COUNTER__`, and `__DATE__` and `__TIME__`, which are fixed (`"Jan  1 2000"`, `"00:00:00"`) so builds are reproducible |

Macro expansion follows the standard's rescanning rules: a macro is turned off while its own replacement is read, and a name met while it is off is marked so it never expands later. Arguments are expanded on their own before they are put in, except next to `#` and `##`.

### Predefined macros

`__cplusplus` is `202002L`. `__LATHE_CC__`, `_WIN32`, `_WIN64`, `_M_X64`, `_M_AMD64`, `__x86_64__`, `__SSE__` and `__SSE2__` are 1 or the usual values, and the `__INT8_TYPE__` to `__UINTPTR_TYPE__`, `__SIZEOF_*__`, `__*_MAX__` and byte-order macros match Windows on x86-64 (`long` is 4 bytes). `__clang__` and `_MSC_VER` are not defined. Command-line defines are `NAME` (as 1) or `NAME=value`.

### Limits

Every limit stops with an error at a file, line and column instead of running on.

| Limit | Value |
| --- | --- |
| Include depth | 200 files |
| Macro nesting | 4096 replacements open at once |
| Tokens made by macros | 2,097,152 per unit |
| Macro parameters | 256 |
| File size | 256 MB |
| Errors | 100 per unit; the rest are left out and reading stops |

## Tests

`names_intern_once_and_keep_keywords_first`, `expand_replaces_object_and_function_macros`, `expand_stringizes_and_pastes`, `expand_paints_names_that_would_recurse`, `expand_spreads_variadic_arguments`, `expand_evaluates_conditions`, `expand_reports_errors_with_places`, `expand_includes_files_once`, `expand_refuses_runaway_input`, `expand_survives_mutated_source` (400 randomly changed files, each must finish).