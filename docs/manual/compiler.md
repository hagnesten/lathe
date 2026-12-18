# The compiler

`lathe cc` is Lathe's own C++ compiler and linker (stage 5b). It reads the C++20 that the SDK and game modules use and will write the same PE modules that clang and lld write today, so a game needs no outside toolchain. This page says what is built, what each part accepts and refuses, and the limits it keeps.

The code lives in `src/code/compile`:

| Folder | Job |
| --- | --- |
| `front/names` | Interned names: every identifier becomes a number once, keywords first |
| `front/expand` | The preprocessor |
| `front/types` | Interned types: one number per distinct type, so comparing types compares numbers |
| `front/entities`, `front/unit` | Symbols, scopes, records, enums, functions, templates and the state of one unit |
| `front/reader`, `front/qualify` | The token cursor, errors with places, limits, and qualified names with template arguments |
| `front/declarations` | Namespaces, classes, enums, functions, globals, typedefs, `using`, `extern "C"`, `static_assert` |
| `front/templates` | Template parameters and arguments, packs, partial specialization, deduction, instantiation |
| `front/expressions`, `front/convert`, `front/calls` | Expressions, conversions, overload resolution and calls by the Windows x64 rules |
| `front/initialize`, `front/statements` | Initialization of locals and globals, statements and function bodies |
| `front/lower`, `middle/ir` | The IR the front end writes |
| `middle/ssa`, `middle/optimize` | SSA form and the optimizer |
| `back/machine`, `back/select` | Machine code with virtual registers, chosen from the IR |
| `back/allocate` | Register allocation |
| `back/encode`, `back/assemble` | x86-64 encoding, frames, prologues, epilogues and unwind codes |
| `back/generate` | One unit from IR to machine code |
| `link/memory` | Loading a unit's code into executable memory, for tests and tools |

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

## The front end

`code::translate_file ( path, settings, unit, report )` preprocesses a file and turns it into IR in one pass: declarations are read and checked as they come, and each function body is checked and written as IR in the same walk over its tokens, with no syntax tree in between. Function bodies inside classes, inline functions and template instances are written only when something uses them, so a header full of inline code costs nothing until it is called. Template bodies are kept as token ranges and read again for each set of arguments; a template that is never used is never checked.

Every name is looked up as it is read, the way the language requires (`a * b;` declares `b` when `a` is a type). Constants fold while they are read: integer math wraps the way the processor does, and float math is done in the type's own precision with the same operations the generated code would run, so a folded value has the same bits as the computed one.

### C++ that is supported

| Area | Supported |
| --- | --- |
| Types | `bool`, `char` and its signed, unsigned and Unicode forms, `short`, `int`, `long` (4 bytes), `long long`, `float`, `double`, pointers, references, rvalue references, arrays of any depth, function pointers, `const`, `auto` and `decltype` |
| Classes | `struct`, `class` and `union` with fields, default member initializers, member functions (const or not), operators, nested types, member templates, forward declarations; the layout matches clang and MSVC on x64 |
| Enums | Scoped and unscoped, with a fixed base type or without, nameless enums inside classes |
| Namespaces | Nested, reopened, inline, `using namespace`, `using a::b`, `using x = type`, definitions with qualified names |
| Templates | Class and function templates, value and type parameters, defaults, parameter packs, `sizeof...`, pack expansion in template arguments and braced lists, partial specialization with ordering, explicit specialization, argument deduction from calls, the injected class name |
| Functions | Overloading with exact, promotion and conversion ranks, default arguments, `extern "C"`, `__declspec ( dllexport )`, `__attribute__ ( ( ... ) )`, function pointers |
| Expressions | All arithmetic, bit, shift, comparison and logical operators with short-circuit, `?:`, assignment and compound assignment, `++` and `--`, `.`, `->`, `[ ]`, `&`, `*`, calls, `static_cast`, `reinterpret_cast`, `const_cast`, C casts and functional casts, `sizeof`, `alignof`, `__builtin_offsetof`, `__builtin_sqrtf`, `__builtin_sqrt`, string literals with joining, lambdas with `[ ]`, `[ & ]`, `[ = ]` and named captures |
| Statements | Blocks, `if` and `if constexpr`, `while`, `do`, `for`, range `for` over arrays and classes with `begin` and `end`, `switch` with `case` and `default`, `break`, `continue`, `return`, structured bindings by value and by reference over arrays, plain classes and the tuple protocol (`std::tuple_size`, `std::tuple_element`, member `get`) |
| Initialization | Default, value and aggregate initialization with nested braces, brace elision, string literals into char arrays, `T ( )`, `T { }`; globals must be set by constants and are written as data, so no code runs when a module loads |

### What is refused, with an error at its place

Virtual functions, base classes, constructors and destructors written by hand, `new` and `delete`, exceptions (`throw`, `try`), run-time type information, `goto` and labels, `static` local variables, `thread_local`, coroutines, conversion operators, function parameter packs, alias templates, variable templates, template template parameters, generic lambdas, capturing `this`, wide string literals, hexadecimal floating literals, `dllimport`. Errors stop after 50 per unit, and a unit that needs more than 400 million steps or nests deeper than 400 levels stops with an error.

## The IR and the optimizer

The front end writes each function as blocks of instructions on typed values (`b`, `i8` to `i64`, `f32`, `f64`): arithmetic, comparisons, conversions, loads and stores, calls, `phi`, jumps, branches and returns. Locals start as stack slots. `ssa_promote` removes blocks nothing reaches, builds the dominator tree (Cooper, Harvey and Kennedy) and its frontiers, and turns every slot whose address never escapes into SSA values with `phi`s, renaming without recursion so deep code cannot overflow the compiler's stack.

`optimize_function` then repeats, until nothing changes: constant folding (integers wrap at their width; float math runs in the value's own precision with the processor's operations, and is never reassociated or contracted), identities that are exact (`x + 0`, `x * 1`, `x & -1` on integers only; `x + 0.0` is never removed because of `-0.0`), branches on constants become jumps, `phi`s with one value disappear, and values nothing uses are removed.

## Code generation

Instruction selection walks the SSA blocks and writes x86-64 instructions on virtual registers. Loads and stores fold `address + constant`, `address + index * 1, 2, 4 or 8`, stack slots and globals into one memory operand; `+` with a constant or a second register becomes `lea`; a comparison used only by the branch after it becomes `cmp` and one conditional jump; float comparisons follow the language's rules for NaN (`ucomiss` with the parity flag for `==` and `!=`). Float constants live in read-only data and are loaded relative to the instruction pointer; negation flips the sign bit with `xorps`. `phi`s become copies, with critical edges split.

Calls follow the Windows x64 convention: the first four arguments in `rcx`, `rdx`, `r8`, `r9` or `xmm0` to `xmm3` by position, the rest on the stack above 32 bytes of shadow space, results in `rax` or `xmm0`. A class of 1, 2, 4 or 8 bytes is passed and returned in a register; larger classes are passed as a pointer to a copy and returned through a hidden pointer, which member functions always use, as MSVC and clang do. Generated code calls and is called by clang-built code without glue; the tests check this both ways.

Registers are given by linear scan over live intervals. Fixed uses of a physical register (arguments, results, `rax` and `rdx` for division, `cl` for shifts) and every call's clobbers block the registers they need, so a value that lives across a call goes into `rbx`, `rbp`, `rsi`, `rdi`, `r12` to `r15` or `xmm6` to `xmm15`, which the prologue saves. When registers run out the interval that ends last is spilled to the stack; `r10`, `r11`, `xmm4` and `xmm5` are kept back for spill code.

The frame keeps `rsp` 16-byte aligned at every call. Frames of 4 KB or more touch each page in order before `rsp` moves. Every function gets Windows x64 unwind codes (pushes, the allocation, saved vector registers) so debuggers and the system can walk the stack. Short jumps are used where they reach, found by encoding again until no jump grows.

### Stack cookies

A function with an array on its stack stores `__security_cookie` xor `rsp` below its locals in the prologue and checks it in every epilogue; a mismatch ends the process at once with `int 0x29` (fast fail, stack cookie code). `link/memory` gives the cookie a value that changes with the load address.

## Tests

`encode_matches_the_intel_encodings` (42 instructions against the bytes in the Intel manual), `encode_refuses_impossible_operands`, `generated_integer_code_runs`, `generated_float_code_matches_the_host_bits`, `generated_code_passes_and_returns_by_the_windows_rules`, `generated_code_handles_control_flow_and_lambdas`, `generated_code_keeps_values_across_calls_and_spills`, `generated_code_guards_stack_arrays`, `translate_reads_glean_and_its_registration`, `translate_reads_ember_and_its_registration` (every unit of both samples and their generated registration, with no problems), `translate_lowers_a_function_to_ir`, `translate_refuses_what_it_does_not_support`, `translate_reports_type_errors_with_places`, `names_intern_once_and_keep_keywords_first`, `expand_replaces_object_and_function_macros`, `expand_stringizes_and_pastes`, `expand_paints_names_that_would_recurse`, `expand_spreads_variadic_arguments`, `expand_evaluates_conditions`, `expand_reports_errors_with_places`, `expand_includes_files_once`, `expand_refuses_runaway_input`, `expand_survives_mutated_source` (400 randomly changed files, each must finish).