# Reflection reader

`src/code/reflect` reads game code's C++ source to learn its components, systems and actions. It is not a compiler: it reads declarations and skips function bodies. This page covers the parts that exist: tokens, preprocessor lines and constant expressions.

## Tokens

`code::lex_start ( state, letters, size, file, report )` then `code::lex ( state, token )` until it returns false. Each token holds its byte offset and size, line and column (1-based), a kind (`NAME`, `NUMBER`, `CHARACTER`, `STRING`, `MARK`, `OTHER`) and flags (`TOKENS_LINE_START`, `TOKENS_SPACE_BEFORE`, `TOKENS_FLOATING`, `TOKENS_RAW`, `TOKENS_BROKEN`).

| Read | Detail |
| --- | --- |
| Names | Letters, digits, underscores, and any byte of 0x80 or above, so UTF-8 names pass through |
| Numbers | Decimal, hex, octal and binary, digit separators, hex floats, exponents, every integer and floating suffix. `code::number_read` gives the value, base, signedness, and whether it overflowed. Malformed numbers are reported, not guessed. |
| Characters and strings | Every prefix (`u8`, `u`, `U`, `L`), every escape, raw strings with delimiters up to 16 letters, user-defined literal suffixes. `code::string_value` and `code::character_value` decode them. |
| Marks | Every operator and punctuator of C++20 including `<=>`, `::`, `...`, `->*`, and the digraphs. A mark is packed into a 32-bit value (`code::mark_of ( "<=>" )`) so comparing one is a single integer compare. |
| Comments | Skipped. Game code may have comments even though Lathe's own source does not. |
| Line splices | A backslash at the end of a line joins it to the next before anything else, with positions still reported against the original lines |

Problems (an unclosed string, character or comment, a bad escape, a bad number) are reported with file, line and column through `code::problems`, at most `TOKENS_MOST_PROBLEMS` per file, and reading always continues. Any input, including garbage bytes, truncated files and very deep nesting, ends in a bounded number of steps without a crash.

## Preprocessor lines

`code::source_read ( name, letters, size, file, report )` tokenizes a whole file and handles directives:

| Directive | What happens |
| --- | --- |
| `#include` | Recorded with its path, `<>` or `""`, and position. Nothing is opened. |
| `#pragma once` | Noted on the file |
| `#define`, `#undef` | Object-like and function-like macros are recorded so later conditions can test them. Macros are not expanded in the source. |
| `#if`, `#ifdef`, `#ifndef`, `#elif`, `#else`, `#endif` | Only the taken branch is read. Conditions are integer constant expressions over `defined`, numbers and macros. |
| Anything else | Skipped as a line |

Conditions see the file's own object-like macros and a fixed set of known macros describing the build Lathe targets: `_WIN32`, `_WIN64`, `_M_X64` and `_M_AMD64` (100), `__x86_64__`, `__clang__`, `__cplusplus` (202002), `LATHE` and `LATHE_REFLECT`. An unknown name in a condition is 0, as in C++. Unbalanced or misplaced conditionals are reported.

## Constant expressions

`src/code/reflect/constants` evaluates integer constant expressions in 64 bits with C++ precedence: unary `+ - ~ !`, `* / %`, `+ -`, shifts, comparisons, `& ^ |`, `&& ||`, `?:` and parentheses. Overflow, division by zero and shifts out of range are reported as problems rather than wrapping. The same evaluator will compute enum values, array bounds and `constexpr` integers in the declaration reader.

## Not yet

The declaration reader, the model and its checks, field layout and the generated code are still to come.