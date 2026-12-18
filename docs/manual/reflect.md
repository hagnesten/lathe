# Reflection and the generator

`src/code/reflect` reads game code's C++ source to learn its components, systems and actions, checks them, and writes the code that registers them with the engine. It is not a compiler: it reads declarations and skips function bodies. This page covers tokens, preprocessor lines, constant expressions, declarations, the model with its checks, and the generated code.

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

## Declarations

`code::declare_read ( file, unit, report )` (`src/code/reflect/declarations`) reads the declarations in a file's taken tokens into a `declared_unit`: a list of `declaration`s and one pool of `type_ref`s they point into.

| Read | Kept |
| --- | --- |
| Namespaces, nested, inline and anonymous | Each declaration's `space`, such as `outer::inner` |
| `[[lathe::name ( ... )]]` attributes | Name and arguments: a word, a decoded string or a number, each optionally with values in parentheses, as in `before ( spawn )`. Attributes from other namespaces are skipped |
| Structs and classes | Name (nested ones as `outer::inner`), attributes, whether they have bases, virtual functions or member functions, and every data member: its type, array size (a constant expression, worked out), default as written, static or bit field, and its own attributes. Several members in one declaration each count. Constructors, destructors, operators and member functions are skipped |
| Enums, scoped or not | Name, underlying type and each enumerator's value, counted on from the last and worked out from constant expressions that may name earlier enumerators |
| Functions with `lathe` attributes | Return type, name and parameters |
| Types | A tree: the name as written (qualified, or words such as `unsigned int` joined), `const`, reference and pointer, and template arguments, which may be types or numbers; `>>` closes two lists |

Templates, `using`, `typedef`, `static_assert`, `friend`, `extern "C"` blocks, access labels, function bodies and initializers are skipped as balanced groups, so the reader follows any C++ it is given without understanding it. An array size or enumerator it cannot work out, a struct, namespace, parameter list or attribute list never closed and too deep a nesting are reported with file, line and column, and `declare_read` returns false. Every step moves forward, so any input, random tokens included, ends.

## The model

`code::model_build ( name, sources, model, report )` (`src/code/reflect/model`) turns the declarations of a module's files into a `model`: its types, its systems and the headers the generated code includes. `code::gather_module ( name, paths, model, report )` (`src/code/reflect/gather`) does the same from files on disk; a path ending in `.h`, `.hpp`, `.hh` or `.hxx` is a header.

Types are structs with one of these attributes:

| Attribute | Means |
| --- | --- |
| `[[lathe::component]]` | Data on entities. `( frame )` marks frame state, which tick systems cannot see; `( interpolated )` asks for blending between ticks |
| `[[lathe::tag]]` | A component with no data |
| `[[lathe::resource]]` | One value per world |
| `[[lathe::event]]` | A message read in the phase after it was sent |
| `[[lathe::value]]` | Plain data held inside other types |

Each data member becomes a field. `bool`, the sized integers and their plain spellings, `float` and `double` are numbers; `lathe::entity`, `lathe::text` and `lathe::buffer` are handles; an enum is stored as its underlying type; another reflected type, or one of the SDK's values (`lathe::vector3`, `lathe::quaternion`...), is a record. Arrays keep their size. `[[lathe::was ( old_name )]]` on a field keeps saved data and live state when a field is renamed. `range`, `unit`, `tip`, `hidden`, `replicated` and `saved` are accepted for the inspector and the network.

Systems are functions with `[[lathe::system ( phase, before ( name ), after ( name ), parallel )]]`, where phase is `input`, `before_tick`, `tick`, `after_tick`, `frame` or `draw`. Each parameter says what the system touches:

| Parameter | Becomes |
| --- | --- |
| `lathe::query < lathe::position&, const mover& >` | A query; `const` terms are read, the others written |
| `lathe::commands` | Deferred commands |
| `lathe::events < hit >`, `lathe::emit < hit >` | Events read or sent |
| `const score&`, `score&` | A resource read or written |
| `lathe::draw` | Painting; only in the draw phase |
| `lathe::sounds` | Sound cues; any phase but draw |

From these the schedule learns each system's reads and writes, so nothing is declared twice.

The checks, each reported with file, line and column:

- an unknown attribute or system option, with the closest known name (`did you mean lathe::component?`)
- a reflected type outside a header, with base classes or virtual functions, a tag holding data, a bit field, a pointer or reference field, a field of a type the generator does not know
- a system without a phase or with two, a parameter it does not know (a resource taken by value, events of something that is not an event, a query of something that is not a component)
- a tick system that sees frame state (the `view` resource included), a draw system that writes, holds commands or plays sounds, painting outside the draw phase
- two types or two systems with one name, and ordering against a system that does not exist

## Generated code

`code::emit_module ( model, writer )` (`src/code/reflect/emit`) writes the module's registration as one C++ file that includes `lathe.h` and the module's headers:

- an id for every type and `lathe::id_of < type > ( )` returning it
- a declaration of each system and a glue function that builds its parameters from the system's context and calls it
- `lathe_module ( lathe::registry* )`, exported from the module, which finds the built-in types by name, registers the module's types with their fields (records before the types holding them) and then its systems with their queries, reads, writes and order

Sizes, alignments and offsets come from the compiler (`sizeof`, `alignof`, `__builtin_offsetof`), so the layout the engine sees is always the one the game code was built with. The same model always writes the same text.

`lathe reflect <module> <files...>` reads a module's files, prints its problems or its types and systems, and with `--out file.cpp` writes the generated code:

```
lathe reflect game game.h game.cpp --out game.generated.cpp
```

```
game: 6 types, 3 systems
  value game::lane_pair  2 fields
  component game::mover  7 fields
  tag game::frozen
  resource game::score  1 field
  event game::bumped  2 fields
  component game::glow  1 field
  system game::move_things  tick
  system game::count_bumps  after_tick
  system game::paint  draw
```

Tests: `generator_model_reads_a_module`, `generator_model_reports_mistakes`, `generator_suggests_close_names`, `generator_emits_registration_and_glue`, `generator_orders_records_first`.