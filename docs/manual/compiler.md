# The compiler

`lathe cc` is Lathe's own C++ compiler and linker (stage 5b). It reads the C++20 that the SDK and game modules use and writes the same PE modules that clang and lld write, so a game needs no outside toolchain: `lathe build --compiler lathe` and `lathe ship --compiler lathe` build Glean, Ember and Ledge with it, and the shipped games tick to the same world hashes as their clang builds. This page says what is built, what each part accepts and refuses, and the limits it keeps.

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
| `front/cleanup`, `front/dynamic` | Destructors at the end of scopes and full expressions; `new`, `delete`, allocation functions and deleting destructors |
| `front/lower`, `middle/ir` | The IR the front end writes |
| `middle/ssa`, `middle/optimize` | SSA form and the optimizer |
| `middle/evaluate`, `front/constants` | Running `constexpr` calls at compile time on the IR |
| `front/statics`, `front/closures` | Static locals with their guards; generic lambdas |
| `back/machine`, `back/select` | Machine code with virtual registers, chosen from the IR |
| `back/allocate` | Register allocation |
| `back/encode`, `back/assemble` | x86-64 encoding, frames, prologues, epilogues and unwind codes |
| `back/generate` | One unit from IR to machine code |
| `link/memory` | Loading a unit's code into executable memory, for tests and tools |
| `link/objects` | A unit's machine code and data as a COFF object: sections, symbols, relocations, COMDATs and unwind data |
| `link/coff`, `link/archives` | Reading and writing COFF objects (regular and big), reading archives and short import entries |
| `link/linker`, `link/layout`, `link/image` | Symbol resolution, sections laid out, relocations applied, imports, exports, exception and relocation directories, the PE file |
| `link/inspect` | Reading a PE image back, for tests and checks |
| `link/system` | Finding the Windows SDK's import libraries |
| `units` | One source file to one COFF object, with its dependency list |
| `command` | `lathe cc` on the command line |

## lathe cc

```
lathe cc <files...> [-o file] [-c] [-O0|-O1|-O2|-O3] [-g] [--target x86_64-pc-windows-msvc]
         [-I folder] [-D name[=value]] [--dll] [--export name] [--entry name] [--windows]
         [-L folder] [-l library] [--ir]
```

Files ending in `.cpp`, `.cc`, `.cxx` or `.c` are compiled; every other file is linked: COFF objects from Lathe or from clang and MSVC, and archives (`.lib`). Without `-c` the result is linked into an executable, or into a DLL with `--dll`.

| Option | Meaning |
| --- | --- |
| `-o file` | The output. Without it an executable or DLL is named after the first input, and `-c` writes `<stem>.obj` in the current folder |
| `-c` | Compile only; one object per source. `-o` then names the object and needs a single source |
| `-O0` to `-O3` | Accepted and recorded. Every level runs the same passes today (SSA, folding, the identities, dead code); the stages ahead add the rest |
| `-g` | Accepted; no debug information is written yet |
| `--target` | `x86_64-pc-windows-msvc` (also spelled `x86_64-windows`, `x86_64-windows-msvc`, `x86_64-pc-windows`). Any other target is refused by name |
| `-I`, `-D` | Include folders, in order, and macros (`NAME` is 1, `NAME=value`), as one argument or two |
| `--dll` | Link a DLL; `__declspec ( dllexport )` functions and data are its exports |
| `--export name` | Export one more symbol, in the linker's `/EXPORT` form (`name`, `name=target`, `,DATA`, `,PRIVATE`, `,NONAME`, `,@ordinal`) |
| `--entry name` | The entry point. An executable without one starts in a small piece of code Lathe adds, which calls `int main ( )` and passes its result to `ExitProcess` |
| `--windows` | An executable for the Windows subsystem instead of the console |
| `-L folder`, `-l name` | Library folders and libraries (`-lkernel32` finds `kernel32.lib`). The Windows SDK's `um` and `ucrt` folders are searched after the given ones |
| `--ir` | Print each function's IR as the front end wrote it |

Errors come back as `file:line:column: error: message`, the exit code is 0 when everything was written, 1 when compiling or linking failed and 2 for a wrong command line.

## The linker

`code::link_image ( objects, options, out, report )` links COFF objects already in memory; `code::link_files` reads them from files. Both search the libraries the options and the objects name.

| Input | Accepted |
| --- | --- |
| Objects | x86-64 COFF, in the regular form and the big form (more than 65,279 sections); long section names in both `/123` and `//base64` spellings |
| Archives | With or without the symbol index; long member names; members that are objects or short import entries (by name, by ordinal, no prefix, undecorated, export-as) |
| Symbols | External, static, weak externals with their fallbacks (searched or not), common symbols (sized by the largest), `__ImageBase`, and the zero-valued guard and hybrid symbols the system libraries name |
| COMDATs | Every selection: no duplicates, any, same size, exact match, largest, and associative sections that follow their leader in and out of the image |
| Relocations | `ADDR64`, `ADDR32`, `ADDR32NB`, `REL32` to `REL32_5`, `SECTION`, `SECREL`, `ABSOLUTE` |
| Directives | `/EXPORT`, `/INCLUDE`, `/ALTERNATENAME`, `/DEFAULTLIB`, `/NODEFAULTLIB` in `.drectve` |

The image is PE32+ for x86-64 with 4 KB sections and 512-byte file alignment, based at `0x180000000` for a DLL and `0x140000000` for an executable, relocatable and high-entropy, NX-compatible. Sections that nothing reaches from the exports, the entry and the `/INCLUDE`s are left out when they are COMDATs (`/OPT:REF` for COMDATs). Pieces are grouped by output section and ordered by their full name, so `$` groupings sort the way the PE rules say. The linker writes:

| Part | How |
| --- | --- |
| `.text`, `.rdata`, `.data`, `.pdata`, `.tls`, `.reloc` | Only the ones that hold something; code gaps are filled with `int3` |
| Imports | One descriptor per DLL, lookup and address tables, hint and name entries, and a `jmp [slot]` thunk for each function called directly |
| Exports | Sorted by name, with ordinals given or assigned from 1 |
| Exception directory | Every kept `.pdata` entry, sorted by start address |
| Base relocations | `DIR64` for every absolute 64-bit address, grouped by 4 KB page |
| Load configuration | Made when code uses `__security_cookie` and nothing defines it: the cookie is the default value the system loader replaces with a random one when the image loads |
| Checksum | The PE checksum over the whole file |

What is refused, with an error naming the file: objects for another machine, objects built for link-time code generation (`/GL`), damaged section, symbol and relocation tables, symbols defined twice outside COMDATs, undefined symbols (with the object that used them), exports of undefined symbols, relocations that do not reach their target, relocation kinds not in the table, and images over 2 GB. The first 50 errors are reported.

## Building game modules with Lathe's compiler

The build driver takes `--compiler lathe` or `--compiler clang` (the default):

```
lathe build <module> <files...> --compiler lathe [--release]
lathe ship --project game.project --compiler lathe
```

A project records the choice on its own line, `compiler lathe`; `lathe ship --project`, the editor's Ship and the editor's live module all build with it. Each unit is compiled in the Lathe process with the SDK folder and the module's folders as include folders and `LATHE_MODULE=1` defined; the object (`.o`, COFF), its dependency list (`.o.d`) and its stamp (`.o.stamp`) sit where clang's would, so up-to-date checks work the same and switching compilers builds everything again. The module is linked as a DLL with no entry and no default libraries. clang and lld are not needed for this path; no PDB is written yet.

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
| `#embed "file"`, `#embed <file>` | Found like `#include`; puts the file's bytes in as a comma-separated list of numbers, all of them or the first N with `limit ( N )`, up to 512 KB. A file named without a folder looks for quoted paths in the current folder |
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
| Conversion functions | `operator int ( ) const`, `operator T* ( )`, `operator T& ( )`, `explicit operator bool ( ) const`, declared in the class or defined outside it (`wrapper::operator double ( ) const { }`), inherited from bases, called by name (`x.operator int ( )`). An implicit one converts an object in initialization, assignment, arguments (ranked as a user-defined conversion in overload resolution), returns and the operands of built-in operators (`m * 2`, `m < 3`, `-m`); an explicit one only in `static_cast`, C casts and conditions (`if`, `?:`, `!`, `&&`, `||`). Among several, the one whose type needs the least conversion wins. Only one user-defined conversion is applied in a row |
| Comparisons | `bool operator== ( const T& ) const = default;` compares bases and members in order, member classes with their own `==` and arrays element by element, stopping at the first difference. `a != b` with no `operator!=` is rewritten as `!( a == b )`, and `<`, `>`, `<=`, `>=` with no such operator as `( a <=> b ) op 0` through a user `operator<=>`. `<=>` on numbers and pointers gives an `int` -1, 0 or 1 for now, since the `std` ordering types are not built in yet; a defaulted `operator<=>`, reversed candidates (`b == a`) and `friend` comparisons are not done yet |
| Static members | `static` data members declared in the class and defined once outside it (`int counter::made = 10;`), `static const` integers set in the class (constants usable in array sizes), `static constexpr` and `inline static` members set in the class, which are shared across units like inline functions; found as `counter::made`, through objects and from member functions. A class without a name cannot have them |
| Base classes | One or more bases (`struct both : base, other`), laid out before the members as MSVC lays them out: bases with a table pointer at their start first, then the others, each in the order written; an empty base takes no room and sits where the bases before it end, except that an empty base right after another empty one moves a byte on (so `struct two : e1, e2 { int x; }` is 8 bytes); members and member functions of bases found through the derived class, with `this` moved to the base; derived-to-base conversion of pointers (a null pointer stays null), references and values (the base part is copied), `static_cast` back down; bases built before members and destroyed after them, named in initializer lists. A class with bases is returned through a hidden pointer, as MSVC does. Virtual bases are refused |
| Virtual functions | `virtual`, `override`, `final`, pure functions (`= 0`) and virtual destructors; a function with the name and type of a base's virtual function overrides it with or without the keyword. A class with virtual functions holds a pointer to its table at offset 0, the one it shares with its first base that has one or, when no base has one, its own, which pushes the rest of the class back by 8 bytes or by the class's alignment when that is larger, as MSVC lays it out; tables are read-only data shared across units. Calls through objects, pointers and references go through the table except `Base::f ( )`; constructors and destructors set the table of their own class, so calls inside them reach that class's functions; copies get the table of their own type and assignment leaves it alone; a global gets its table without code at load. The destructor's slot holds each class's deleting destructor, as MSVC has it: `void* ( unsigned flags )`, which destroys the object (or, with flag 2, the array whose length sits 8 bytes before it, last element first), frees it with the class's `operator delete` when flag 1 is set, and returns the start of the storage. `p->~T ( )` and `delete p` call it through the table. The deleting destructor names `operator delete` as a weak external (searching libraries) that falls back to a trap in the same object, so a module with virtual destructors that never deletes links without defining `operator delete`, which a clang-built module cannot. Every other base with virtual functions keeps its own table pointer inside the object, and the class gets one more table per such base (also for the bases of its bases) whose entries move `this` back from that base to the class through small thunks before calling the overrider; calls through that base, through the class and `delete` through that base all go through it, and the deleting destructor frees the start of the whole object |
| `new` and `delete` | `new T`, `new T ( args )`, `new T { args }`, `new T [ n ]` with `n` known at run time or constant, `new T [ n ] ( )`, `new T [ n ] { a, b }` (the rest value-initialized), `new T [ n ] [ 3 ]`, `new ( T )`, `new auto ( value )`, placement `new ( args ) T`, `::new`, `delete p`, `delete [ ] p`, `::delete`. The allocation function is looked up in the class (and its bases) first, then globally; class `operator new` and `operator delete` are static members whether or not they say so. The size argument is `n * sizeof ( T )` plus the array cookie, or `~0` when that does not fit in 64 bits, so the allocation fails instead of writing past it. An array of a class with a destructor carries its length in the 8 bytes before the first element (more when the class is aligned beyond 8), as MSVC does. When the chosen `operator new` is `noexcept` and returns null, no constructor runs and `new` gives null; the reserved placement form `operator new ( size_t, void* )` is not checked. A type aligned beyond 16 bytes asks for `operator new ( size_t, std::align_val_t )` when `std::align_val_t` is declared and falls back to the plain form. `delete` does nothing for a null pointer, runs the destructor (through the table when it is virtual) and calls the usual `operator delete`: a class's own unsized form first, globally the sized form only when the program declares it, so a module that replaces only `operator delete ( void* )` links. The global `operator new`, `operator new [ ]`, `operator delete` and `operator delete [ ]` (plain and sized) are declared in every unit, as the standard says; a module defines them itself or links a library that does. `new` and `delete` at namespace scope (a global set by `new`) are refused, since no code runs when a module loads |
| Constructors | Declared in the class or defined outside it (`point::point ( int a ) : x ( a ) { }`), member initializer lists with `( )` and `{ }`, constructors that hand off to another, `= default` and `= delete`, `explicit`; locals built by `T x;`, `T x ( a, b )`, `T x { a, b }`, `T x = value` and `T x = { a, b }`, temporaries `T ( a )` and `T { }`, members and array elements built in order, converting constructors in overload resolution, when passing arguments and in `return value;`. `T x ( );` is a function declaration, as the language says. A global of a class with a constructor is refused, since no code runs when a module loads |
| Destructors | Declared in the class or defined outside it, `= default`, called by name (`x.~T ( )`). Objects are destroyed last built first: at the end of their block, by `return`, `break`, `continue` and `goto` for every block they leave, members after the destructor's body in reverse order, array elements last first, temporaries at the end of their full expression (unless they become a variable, bind to a reference or are returned), and parameters by the function that takes them, as the Windows rules have it |
| Copy and move | Copy and move constructors and `operator=` written by hand run wherever an object is copied, moved or assigned: `T b ( a )`, `T c = a`, value arguments, `return` through a reference, members of classes that copy member by member, array elements. An rvalue reference prefers the move constructor. A temporary is never copied: it becomes the object it initializes, and returning a local hands it over without a copy. A class whose copy is not plain is passed by a pointer to a copy and returned through a hidden pointer, as MSVC does |
| Enums | Scoped and unscoped, with a fixed base type or without, nameless enums inside classes |
| Namespaces | Nested, reopened, inline, nameless (one per enclosing namespace, its members found from outside and given internal linkage, member functions of its classes included), `using namespace`, `using a::b`, `using x = type`, `using enum color;` (a scoped enum's names in the enclosing scope or block), definitions with qualified names |
| Templates | Class and function templates, value and type parameters, defaults, parameter packs, `sizeof...`, pack expansion in template arguments and braced lists, partial specialization with ordering, explicit specialization, argument deduction from calls, the injected class name |
| Alias, variable and derived templates | `template < class T > using pointer = T*;` names the type it stands for wherever it is used, also inside other templates, and arguments are deduced through it (`T deref ( pointer < T > p )`). `template < int N > constexpr int squared = N * N;` gives one variable per set of arguments, shared across units, a constant when it is a `const` integer (usable as an array size). Class templates and partial specializations take base classes, dependent ones included (`struct flag : constant < bool, B > { }`); the bases are read when an instance is made, so their members are found from the template's body. A value parameter may take its type from an earlier parameter (`template < class T, T v >`), and `auto` value parameters take the argument's type. Template template parameters (`template < template < class > class C, class T > struct holder { C < T > inner; }`) take a class or alias template, qualified or not, with defaults, in class templates and, given explicitly, in function templates; they are not deduced from call arguments yet. Static members of class templates defined outside the class are refused for now |
| Concepts and constraints | `template < class T > concept small = sizeof ( T ) <= 4;`, concept-ids as `bool` constants (`small < char >`, in `static_assert`, `if constexpr`, other concepts), constrained parameters (`template < small T >`, `template < same_as < int > T >`, packs too), `requires` clauses after the template's parameters and after a function's declarator, and requires expressions with parameters and simple (`a + b;`), type (`typename T::type;`), compound (`{ v.size ( ) } -> same_as < int >;`, `noexcept`) and nested (`requires C < T >;`) requirements. A requirement that does not substitute is false, not an error. A function template whose constraints do not hold is left out of overload resolution. Subsumption (choosing the more constrained of two viable templates) and constraints on class templates are not done yet |
| Function parameter packs and folds | `template < class... Ts > void f ( Ts... values )`, `Ts&... values`, `const Ts&...`, packs after ordinary parameters (`T head, Rest... rest`), deduced from any number of arguments, none included; expansions in calls (`g ( values... )`, `g ( ( values * 2 )... )`), in braces (`point p { values... }`) and `sizeof... ( values )`. Fold expressions over function and template parameter packs: unary left `( ... op pack )`, unary right `( pack op ... )` and binary `( pack op ... op value )`, `( value op ... op pack )` with every binary operator but `.*` and `->*`; `&&` and `||` folds short-circuit left to right, a `,` fold runs left to right, an empty pack gives `true` for `&&`, `false` for `||` and `void` for `,`, and is an error for the rest. An operand of a fold is a cast-expression: anything longer needs ( ) |
| Functions | Overloading with exact, promotion and conversion ranks, default arguments, `extern "C"`, `__declspec ( dllexport )`, `__attribute__ ( ( ... ) )`, function pointers, braced lists as arguments (`cast ( { x, y }, { 0.0f, -1.0f } )`: a class, array or `const&` parameter is initialized from the list, a scalar from one value or none; a braced list never deduces a template parameter) |
| Expressions | All arithmetic, bit, shift, comparison and logical operators with short-circuit, `?:`, assignment and compound assignment, `++` and `--` (on classes both forms: `x++` calls `operator++ ( int )`, and a class with only the prefix form gets an error that says so), `.`, `->`, `[ ]`, `&`, `*`, calls, `static_cast`, `reinterpret_cast`, `const_cast`, C casts and functional casts, `sizeof`, `alignof`, `__builtin_offsetof`, `__builtin_sqrtf`, `__builtin_sqrt`, string literals with joining, wide and Unicode strings and characters (`L` as UTF-16 `wchar_t` the way Windows has it, `u` as UTF-16 `char16_t`, `U` as UTF-32 `char32_t`, `u8` as UTF-8 `char8_t`, raw forms too; an unprefixed piece joins a prefixed one, two different prefixes are an error), hexadecimal floating literals (`0x1.8p3`, `0x1p-149f`, rounded to the nearest value of their type with ties to even, subnormals included; one too large for its type is an error), lambdas with `[ ]`, `[ & ]`, `[ = ]`, named captures, `[ this ]` (members and member functions reached through the captured pointer; `[ & ]` and `[ = ]` capture `this` when the body uses a member) and `[ *this ]` (a copy of the object made with the lambda). Generic lambdas (`[ ] ( auto x )`, `auto&`, `const auto&`, `auto&&`, several `auto` parameters) get one call operator for each set of argument types, deduced at each call like a function template's, also when the lambda is passed to a template and called there; a generic lambda with `[ & ]` or `[ = ]` captures every enclosing local its body names when it is made |
| Statements | Blocks, `if` and `if constexpr`, `while`, `do`, `for`, conditions that declare (`if ( int y = x - 5 )`, `while ( int left = n - i )`, `auto` too) and init statements in `if` and `switch` (`if ( int half = x / 2; half > 3 )`), whose names live until the statement ends, range `for` over arrays and classes with `begin` and `end`, `switch` with `case` and `default`, `break`, `continue`, `return`, `goto` and labels (forward and back, out of nested loops; a label used but never defined, or defined twice, is an error at its place), structured bindings by value and by reference over arrays, plain classes and the tuple protocol (`std::tuple_size`, `std::tuple_element`, member `get`) |
| Static locals | `static` variables in functions, lambdas and inline functions, of any type, with any initializer. One set by a constant (`static int calls = 0;`, `static const int values [ 4 ] = { ... }`) is data written at compile time; any other starts the first time control passes its declaration, once, even when threads race to it: a 4-byte guard goes from 0 to 1 by `lock cmpxchg`, the thread that won runs the initializer and stores 2, the others spin with `pause` until they see 2, and later passes only read the guard. A static local of a class with a destructor registers a function that destroys it with `atexit`, named as a weak external that falls back to doing nothing, so a module without a C runtime links. The static locals of an inline function are one object across units |
| `thread_local` | Globals, static members (declared in the class and defined outside it) and locals (`thread_local int calls = 0;`), of any type set by constants. Each thread gets its own copy, started from the values in the image by the system's thread-local storage: the variables go in `.tls$`, and every unit that uses them carries, as COMDATs, `_tls_index`, the `.tls` and `.tls$ZZZ` markers and the `_tls_used` directory the linker points the image's TLS entry at. An access is four instructions: `_tls_index`, `gs:[0x58]`, the module's block, and the variable's offset as a `SECREL` relocation. A `thread_local` set at run time is refused for now, and so is linking one into a DLL, since the system does not start a DLL's variables when the DLL is loaded at run time (an `lld`-linked DLL behaves the same); programs built by `lathe cc` use them freely |
| Initialization | Default, value and aggregate initialization with nested braces, brace elision, designated initializers (`point a { .x = 1, .z = k }`, `.p { .y = k }`, `value u { .f = 2.5f }` choosing a union's member; members left out take their default member initializers or zero, and designators out of declaration order are an error), string literals into char arrays, `T ( )`, `T { }`; globals must be set by constants and are written as data, so no code runs when a module loads. A global declared `auto` takes the type of its value (`constexpr auto doubled = limit * 2;`); `inline` globals are shared across units and keep external linkage even when `const` |

### What is refused, with an error at its place

Virtual base classes, braces with values for a class with bases, exceptions (`throw`, `try`), run-time type information, static local references, coroutines, `dllimport`. Errors stop after 50 per unit, and a unit that needs more than 400 million steps or nests deeper than 400 levels stops with an error.

### Constant evaluation

A call to a `constexpr` (or `consteval`) function whose arguments are constants runs while the unit is read: the function is written as IR at once, and `middle/evaluate` runs that IR, the same IR the generated code comes from, so a value made at compile time has the bits the generated code would make. It runs loops, recursion (400 calls deep), locals, arrays, aggregates, range `for`, pointers into locals and into `constexpr` globals, and calls to other `constexpr` functions, for up to 50 million steps and 64 MB of objects. Its result is a constant wherever the language wants one: array sizes, `static_assert`, template arguments, `case` labels, and globals, which are then data written at compile time (`constexpr int global_value = fact ( 6 ) + fib ( 5 );`). The same call with a value known only at run time is an ordinary call. Arguments and results are integers, `bool`, enums and floating values for now; member functions, class results and pointers out of the evaluation are left to run time. An evaluation that cannot finish says why, after the place that needed the constant: dividing by zero, reading a global that is not a constant, calling a function that is not `constexpr`, reading outside an object or through a null pointer, a floating value that does not fit its integer, a function that ends without `return`, or running too long. `constexpr` globals are `const`, so they have internal linkage unless they are `inline`.

## The IR and the optimizer

The front end writes each function as blocks of instructions on typed values (`b`, `i8` to `i64`, `f32`, `f64`): arithmetic, comparisons, conversions, loads and stores, calls, `phi`, jumps, branches and returns, and the atomic operations `atomic_cas`, `atomic_swap` and `atomic_add` (`lock cmpxchg`, `xchg`, `lock xadd`), `pause` and `fence` (`mfence`), which the optimizer never removes or moves. Locals start as stack slots. `ssa_promote` removes blocks nothing reaches, builds the dominator tree (Cooper, Harvey and Kennedy) and its frontiers, and turns every slot whose address never escapes into SSA values with `phi`s, renaming without recursion so deep code cannot overflow the compiler's stack.

`optimize_function` then repeats, until nothing changes: constant folding (integers wrap at their width; float math runs in the value's own precision with the processor's operations, and is never reassociated or contracted), identities that are exact (`x + 0`, `x * 1`, `x & -1` on integers only; `x + 0.0` is never removed because of `-0.0`), branches on constants become jumps, `phi`s with one value disappear, and values nothing uses are removed.

## Code generation

Instruction selection walks the SSA blocks and writes x86-64 instructions on virtual registers. Loads and stores fold `address + constant`, `address + index * 1, 2, 4 or 8`, stack slots and globals into one memory operand; `+` with a constant or a second register becomes `lea`; a comparison used only by the branch after it becomes `cmp` and one conditional jump; float comparisons follow the language's rules for NaN (`ucomiss` with the parity flag for `==` and `!=`). Float constants live in read-only data and are loaded relative to the instruction pointer; negation flips the sign bit with `xorps`. `phi`s become copies, with critical edges split.

Calls follow the Windows x64 convention: the first four arguments in `rcx`, `rdx`, `r8`, `r9` or `xmm0` to `xmm3` by position, the rest on the stack above 32 bytes of shadow space, results in `rax` or `xmm0`. A class of 1, 2, 4 or 8 bytes is passed and returned in a register; larger classes are passed as a pointer to a copy and returned through a hidden pointer, which member functions always use, as MSVC and clang do. Generated code calls and is called by clang-built code without glue; the tests check this both ways.

Registers are given by linear scan over live intervals. Fixed uses of a physical register (arguments, results, `rax` and `rdx` for division, `cl` for shifts) and every call's clobbers block the registers they need, so a value that lives across a call goes into `rbx`, `rbp`, `rsi`, `rdi`, `r12` to `r15` or `xmm6` to `xmm15`, which the prologue saves. When registers run out the interval that ends last is spilled to the stack; `r10`, `r11`, `xmm4` and `xmm5` are kept back for spill code. Copies and clears longer than 128 bytes use `rep movsb` and `rep stosb`, and a function that does so saves `rsi` and `rdi` as the Windows rules require.

The frame keeps `rsp` 16-byte aligned at every call. Frames of 4 KB or more touch each page in order before `rsp` moves. Every function gets Windows x64 unwind codes (pushes, the allocation, saved vector registers) so debuggers and the system can walk the stack. Short jumps are used where they reach, found by encoding again until no jump grows.

### Stack cookies

A function with an array on its stack stores `__security_cookie` xor `rsp` below its locals in the prologue and checks it in every epilogue; a mismatch ends the process at once with `int 0x29` (fast fail, stack cookie code). `link/memory` gives the cookie a value that changes with the load address.

## Tests

The conformance suite, `src/tests/conformance_tests`, has a test for each part of the standard as it lands, named after its clause (`stmt_goto_jumps_forward_and_back`, `stmt_label_must_be_defined`, `stmt_conditions_declare_and_start`, `namespace_nameless_members_have_internal_linkage`, `lex_hex_floats_round_correctly`, `lex_wide_and_unicode_strings_hold_their_units`, `over_postfix_increment_takes_an_int`, `class_ctor_builds_objects`, `class_dtor_runs_in_reverse_order`, `class_copy_and_move_run_their_constructors`, `class_derived_holds_its_bases`, `expr_conditional_reads_only_its_branch`, `class_virtual_calls_reach_the_final_overrider`, `expr_new_and_delete_build_and_free_objects`, `class_static_members_live_once`, `class_conv_functions_convert_objects`, `stmt_static_locals_start_once`, which races four threads into one slow initializer, `temp_variadic_packs_expand_and_fold`, `temp_alias_variable_and_derived_templates`, `expr_lambda_captures_this`, `expr_lambda_generic_calls_deduce`, `expr_const_constexpr_calls_run_at_compile_time`, `dcl_init_designated_members`, `cpp_embed_and_using_enum`, `class_compare_defaulted_and_rewritten`, `temp_concepts_constrain_templates`, `temp_template_template_parameters`, `basic_thread_local_has_one_copy_per_thread`, which links and runs a program that starts a second thread): each compiles code, runs it and compares with the host's result, and each refusal is checked with its message, line and column. `projects_record_the_compiler_choice` reads and writes the project's `compiler` line. `lathe_built_glean_ticks_like_clang`, `lathe_built_ember_ticks_like_clang` and `lathe_built_ledge_ticks_like_clang` ship each sample twice, once built by clang and lld and once by Lathe's compiler and linker, play both for 900 ticks with the same held actions and require the same world hash after every tick. `coff_objects_survive_a_round_trip`, `coff_big_objects_survive_a_round_trip`, `archives_read_members_and_import_entries`, `link_makes_a_dll_the_system_loads` (exports, a relocated pointer, a COMDAT folded across two units and a guarded array, run through the system loader), `link_makes_a_program_that_runs`, `link_imports_from_system_libraries` (kernel32.lib from the Windows SDK), `link_reads_clang_objects_and_lld_reads_ours` (each linker reads the other compiler's objects), `link_reports_missing_and_doubled_symbols`, `link_survives_damaged_objects` (400 randomly changed objects, each must end), `generated_code_keeps_floats_and_saved_registers_across_calls`, `encode_matches_the_intel_encodings` (54 instructions against the bytes in the Intel manual, `lock cmpxchg`, `lock xadd`, `xchg`, `pause`, `mfence`, `gs:` loads and `SECREL` adds among them), `encode_refuses_impossible_operands`, `generated_integer_code_runs`, `generated_float_code_matches_the_host_bits`, `generated_code_passes_and_returns_by_the_windows_rules`, `generated_code_handles_control_flow_and_lambdas`, `generated_code_keeps_values_across_calls_and_spills`, `generated_code_guards_stack_arrays`, `translate_reads_glean_and_its_registration`, `translate_reads_ember_and_its_registration` (every unit of both samples and their generated registration, with no problems), `translate_lowers_a_function_to_ir`, `translate_refuses_what_it_does_not_support`, `translate_reports_type_errors_with_places`, `names_intern_once_and_keep_keywords_first`, `expand_replaces_object_and_function_macros`, `expand_stringizes_and_pastes`, `expand_paints_names_that_would_recurse`, `expand_spreads_variadic_arguments`, `expand_evaluates_conditions`, `expand_reports_errors_with_places`, `expand_includes_files_once`, `expand_refuses_runaway_input`, `expand_survives_mutated_source` (400 randomly changed files, each must finish).