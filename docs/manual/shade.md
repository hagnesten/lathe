# Shade

`src/shade` is the compiler for Lathe's shader language. The language itself is described in [the design](../design/shade.md). This page covers how engine code calls the compiler and what it gets back.

## Compiling

`shade/program/program.h` is the whole interface. One call compiles one entry point of one file:

```cpp
shade::request ask;
shade::result got;

ask.file = "game:/shaders/sprite.shade";
ask.source = letters;
ask.source_size = size;
ask.entry = "sprite_pixel";
ask.to = shade::target::SPIRV;
ask.options.push ( outlined );

if ( !shade::compile ( ask, got ) )
	for ( const shade::error& each : got.errors )
		report ( each.file, each.line, each.column, each.message );
```

| Field of `request` | Meaning |
| --- | --- |
| `file` | The name of the file, used in errors and handed to the import reader as `from`. |
| `source`, `source_size` | The source text as UTF-8 and its size in bytes. The caller keeps it alive during the call. |
| `entry` | The name of the entry point to compile. |
| `to` | `target::SPIRV` gives SPIR-V 1.5 for Vulkan 1.3. `target::NONE` checks the shader and fills the reflection without producing code. |
| `options` | Values for the shader's `option` declarations, by name. `value` is 0 or 1 for a `bool` option. Options that are not listed keep the default written in the shader. Naming an option the shader does not declare is an error. |
| `reader`, `reader_context` | How `import` finds files (below). Without a reader every `import` is an error. |
| `previous` | The `outputs` of the stage that feeds this one (the vertex stage when compiling a pixel entry point). When given, inputs take their locations from the outputs with the same name, and a missing name or a different type is an error. When null, locations follow declaration order, which already matches when both stages use the same struct. |

`compile` returns true when there were no errors. It keeps no state between calls and may be called from several threads at once.

| Field of `result` | Meaning |
| --- | --- |
| `errors` | Every error found, in source order. Each has `file`, `line` and `column` (both counted from 1; a column is a character, not a byte) and `message`. |
| `words` | The target code as 32-bit words. Empty when there are errors or the target is `NONE`. |
| `reflect` | The reflection data. |

## Imports

```cpp
bool read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source );
```

The compiler calls the reader for every `import "name";`. `from` is the path of the file holding the import. The reader fills `path` with the full name of the file it found and `source` with its text, and returns false when there is no such file. The compiler uses `path` to bring each file in only once, however many files import it, and in error positions.

## Reflection

| Field of `reflection` | Meaning |
| --- | --- |
| `of` | The stage: `VERTEX`, `PIXEL` or `COMPUTE`. |
| `entry` | The entry point's name. In SPIR-V the entry point is always called `main`. |
| `inputs`, `outputs` | The values that enter and leave the stage. |
| `resources` | Every resource the file and its imports declare. |
| `options` | Every option the file and its imports declare, with the value this compile used. |
| `group` | The compute group size; zeros for the other stages. |

### Inputs and outputs

A `stage_value` has a `name`, a `type`, a `location` and a `built`.

- A struct parameter or return value gives one value per member, named after the member. A single value is named after its parameter. The single value a pixel function returns is `target0`, and the single `float4` a vertex function returns is `position`.
- `type` is a `numeric`: the scalar kind (`BOOL`, `INT`, `UINT`, `FLOAT`), `rows` (the components of a vector, or the rows of a matrix) and `columns` (1 unless it is a matrix).
- Values tagged with a built-in have `built` set and `location` -1. All others have `built` `NONE` and a location counted from 0 in declaration order. A matrix takes one location per column.
- Pixel outputs `target0` to `target7` have locations 0 to 7.
- Whole-number pixel inputs are not interpolated.

### Resources

A `resource` has a `name`, a `kind`, a `set` and a `binding`.

The set is the frequency tag: `[frame]` 0, `[pass]` 1, `[material]` 2 (also when no tag is written), `[draw]` 3. The binding is the resource's place among the resources of its set, counted from 0 in declaration order, imports first where they are imported. Every entry point of a file therefore agrees on every number. `used` says whether this entry point reaches the resource; the SPIR-V declares only those.

| Kind | Vulkan descriptor | Extra fields |
| --- | --- | --- |
| `UNIFORM` | Uniform buffer | `size` is the block size in bytes; `members` describes it |
| `DRAW_CONSTANTS` | Push constants at offset 0 | The same. `set` and `binding` are -1. |
| `BUFFER`, `RW_BUFFER` | Storage buffer | `size` is the bytes from one element to the next; `element` and `element_name` give its type; `members` describes a struct element |
| `TEXTURE`, `DEPTH_TEXTURE` | Sampled image | `shape`, and `sampled` (`FLOAT`, `INT` or `UINT`) |
| `IMAGE` | Storage image | `shape`, `sampled` and `format` |
| `SAMPLER`, `SAMPLER_COMPARE` | Sampler | |

The first `[draw] uniform` of 128 bytes or less is the draw constants. Any other `[draw] uniform` is an ordinary uniform buffer in set 3.

### Members

A `member` describes one field of a block.

| Field | Meaning |
| --- | --- |
| `name`, `type_name` | The field's name and the name of its type as written in the shader |
| `type` | The numeric type; `scalar::NONE` for a struct |
| `offset` | Bytes from the start of the enclosing block or struct |
| `size` | Bytes the field covers, every array element included |
| `count`, `stride` | For an array, the number of elements and the bytes from one element to the next; 0 otherwise |
| `matrix_stride`, `by_rows` | For a matrix, the bytes from one stored vector to the next, and whether those vectors are rows |
| `members` | The fields of a struct, with offsets from the start of the struct |

Uniform blocks and draw constants follow the std140 rules and buffers the std430 rules. Square matrices are stored by column. A `float3x4` is stored as its three rows, 48 bytes. `bool` has no place in a block.

## Inside the compiler

| Step | Where | State |
| --- | --- | --- |
| Lexer | `shade/lexer` | Bytes to tokens with byte offsets. Whole numbers must fit in 32 bits (in 31 without `u`); real numbers are read exactly, rounded to the nearest float with ties to even. |
| Parser | `shade/parser`, `shade/syntax` | Tokens to a syntax tree of `node`s held in one `store` per compile. Recovers at the next `;` or `}` after an error, so one run reports every error it can find (up to 64). Nesting deeper than 160 levels is an error, never a stack overflow. |
| Checker | `shade/checker`, `shade/expressions`, `shade/calls` | Names and scopes, types, overloads, the conversion rules, swizzles, constructors, built-in functions, stage rules, constant folding and options. Rewrites the tree in place into the checked tree: every node has its final type, names become variables, calls become `INVOKE`, `INTRINSIC` or `CONSTRUCT`, implicit conversions become explicit `CONVERT` nodes, and every constant expression becomes a `VALUE`. |
| Layout | `shade/layout` | Sets and bindings, draw constants, std140 and std430 offsets, input and output locations, the reflection |
| SPIR-V | `shade/spirv/words`, `shade/spirv/emit`, `shade/spirv/code` | The checked tree to a SPIR-V 1.5 module: types, constants and resources in `emit`, statements and expressions in `code`, the word builder in `words`. See [SPIR-V](#spir-v). |
| Processor reference | `shade/processor` | Runs SPIR-V on the processor: `module` reads it, `memory` handles pointers and block layouts, `numbers` the arithmetic and GLSL.std.450, `pictures` texture access, `step` one instruction, `run` the lockstep scheduler and the calls above. See [The processor reference](#the-processor-reference). |

`syntax_write` prints a tree as nested lists, `(binary + (name a) (number 1))`, which is what the parser tests compare against.

## The checker's rules

These are the language's rules as the checker applies them; [the design](../design/shade.md) has the language itself.

| Rule | Detail |
| --- | --- |
| Literals adapt | A whole-number literal becomes a `float`, `uint` or `int` where one is wanted, if it fits |
| Arithmetic widens | In arithmetic, calls to built-ins and compound assignments, an `int` or `uint` meets a `float` as a `float`, and a scalar spreads to a vector. `int` and `uint` never mix silently. |
| Assignments, returns and user calls are exact | Only literals adapt there; anything else needs a constructor such as `int ( x )` or `v.xy` |
| Comparisons | Work per component: comparing two `float3` gives a `bool3`, which `any` and `all` reduce |
| Overloads | A user function is chosen by exact parameter types, with literal adaptation as the only allowed difference; two equally good choices are an error |
| Folding | Constant expressions, constants and options are folded to values. An `if` on a known value keeps only the taken side when code is made, and `? :` on a known value keeps only its taken side. A known left side settles `&&` and `||`: `false && x` is `false` and `true && x` is `x`, so `if ( OPTION && ... )` disappears when the option is off. Array sizes and compute group sizes must fold. |
| Options | `bool` or `int`, with a default in the source; a value in the request's `options` replaces it |
| Stages | `discard`, `ddx`, `ddy`, `fwidth`, `sample`, `sample_bias` and `sample_compare` make a function pixel-only, and that follows every call; a vertex or compute entry point that reaches one is an error. Recursion is an error. |
| Entry points | Parameters are inputs; a struct parameter's members each become an input. Built-ins are checked against the table in the design: `vertex_index` is a vertex input, `position` a vertex output and a pixel input, and so on. A vertex entry point gives a `: position` member or returns a `float4`. |
| Scopes | Every `{ }` opens a scope; a name may hide one from an outer scope but not one in its own scope |

## Layout

Resources are laid out in the order they are declared, imports first. The frequency tag picks the set (`[frame]` 0, `[pass]` 1, `[material]` 2, the default, `[draw]` 3) and the order within the set picks the binding. The first `[draw] uniform` of 128 bytes or less becomes the draw constants and takes no binding. Stage inputs and outputs get locations in member order, skipping built-ins; a pixel `float4` result is color target 0; members marked `target0` to `target7` take that target. When the request carries the previous stage's outputs, inputs take the location of the output with the same name.

## SPIR-V

A module holds one entry point, named `main`, for Vulkan 1.3 with the `Shader` capability, plus `ImageQuery` when a shader asks a texture its size or mip count and `StorageImageExtendedFormats` for image formats outside the basic set. Every statically used global is listed on the entry point, as SPIR-V 1.4 and later require.

| Shade | SPIR-V |
| --- | --- |
| The entry point | A `main` wrapper that loads the inputs, calls the entry function and stores its result in the outputs. A vertex `position` goes through the `gl_PerVertex`-style block; integer values passed between stages are `Flat`. |
| `uniform` | A `Uniform` block with std140 offsets, decorated with its set and binding |
| The draw constants | A `PushConstant` block, std140 |
| `buffer < T >`, `rw_buffer < T >` | A `StorageBuffer` block holding a runtime array with the std430 stride; `buffer` is `NonWritable` |
| Textures, images, samplers | `UniformConstant` handles; `sample` pairs a texture and a sampler into a sampled image at the call |
| `const` arrays and structs | A `Private` variable with a constant initializer |
| Local variables, `out` and `inout` | `Function` variables at the top of the function; `out` and `inout` arguments go through a temporary and are copied back after the call |
| `if`, `for`, `while`, `do` | Structured selection and loop merges; an `if` on a known value keeps only the taken side |
| `&&`, `||`, `? :` | Branches and a `Phi`, so the unused side never runs |
| `discard` | `OpKill` |
| Built-in functions | `GLSL.std.450` instructions where one exists, core instructions otherwise |

Integer `%` truncates toward zero, like C: the sign of the result follows the dividend. It is made from `/`, `*` and `-` instead of `OpSRem`, because drivers do not all agree on `OpSRem` with negative operands. `round` rounds half-way cases to even. `mod` is floored and `fmod` truncates, both on floats.

The same source, entry point and options always give the same words.

### Checking a shader from the command line

```bash
lathe shade sprite.shade --entry sprite_pixel --out sprite_pixel.spv
```

prints every error as `file:line:column: message`, or the stage, the word count, the inputs, outputs and resources with their locations, sets and bindings, and writes the words to `--out` when it is given. Imports are read from the folder of the importing file. The exit code is 0 when the shader compiles.

## The processor reference

`src/shade/processor` runs a compiled SPIR-V module on the processor. It is how shaders are checked without a driver, and the base of the reference GPU backend.

```cpp
shade::processor_module module;
stock::text why;

if ( !shade::processor_load ( compiled.words.data ( ), compiled.words.count ( ), module, why ) )
	report ( why );

shade::processor_bindings bound;
shade::processor_buffer particles;

particles.set = 1;
particles.binding = 0;
particles.bytes = data;
particles.size = size;
bound.buffers.push ( particles );
shade::processor_dispatch ( module, bound, groups, 1, 1, why );
```

| Call | Does |
| --- | --- |
| `processor_load ( words, count, module, why )` | Reads a module: types, constants, variables, decorations, functions. Refuses words that are not SPIR-V, instructions that run past the end, ids outside the bound and modules without an entry point. |
| `processor_prepare ( run, module, bound )` | Matches every resource variable to a binding by set and binding number. A resource or draw data the shader uses and nobody bound is an error here, before anything runs. |
| `processor_invoke ( run, lanes, count )` | Runs the entry point for 1 to 4 invocations. Each `processor_stage_values` carries the inputs by location (four words each, one location per matrix column) and the built-ins, and receives the outputs the same way, plus `position`, `depth` and `killed`. |
| `processor_dispatch ( module, bound, x, y, z, why )` | Runs every invocation of a compute dispatch with its thread, group and local ids |

Bindings are plain: a `processor_buffer` is bytes, read and written with the block's std140 or std430 offsets, matrix strides and row order from the module's decorations. A `processor_picture` gives its size, layers and mips and a `read` callback that returns one texel as four words (floats, or whole numbers for integer textures); storage images add a `write` callback. A `processor_filter` is a sampler: filters, mip filter, address modes (repeat, mirror, clamp, border), compare operation and level of detail bias and range. Draw constants come from `draw_data`.

Four invocations passed together are a 2x2 pixel block: lane 0 top left, 1 top right, 2 bottom left, 3 bottom right. They run in lockstep: at every step the lanes at the earliest point in the code run one instruction together, so lanes that branch apart meet again at the merge block, and `ddx`, `ddy`, `fwidth` and implicit-level sampling read their neighbors' values at the same instruction. `ddx` and `ddy` are fine derivatives; the coarse ones use the top-left pair.

Sampling follows the Vulkan rules: the level of detail comes from the coordinates' derivatives scaled by the texture size (the cube-face formula for cube maps), magnification below level 0, nearest or linear mip selection, bilinear or trilinear filtering with the address modes, cube faces chosen by the major axis, `gather` returning the four texels in Vulkan's order, and depth compare applied per texel before filtering. Cube maps clamp at face edges instead of filtering across them.

Numbers follow the shader rules: float arithmetic in single precision, transcendental functions computed in double precision and rounded once, integer division and remainder by zero give 0, float to integer conversion saturates and turns NaN into 0, shifts of 32 or more give 0 (or the sign for arithmetic shifts). A run that takes more than `steps_most` steps (50 million by default) stops with an error, so a shader that loops forever cannot hang a test.

`shade_probe_matches_the_processor` draws a probe shader on the GPU and runs it on the reference: sampling with automatic and explicit levels, gather, fetch, compare, size, levels and derivatives agree within 1/512.

## Errors you will meet

| Message | Cause |
| --- | --- |
| `expected ';' but found '}'` | A statement or member is missing its `;`. The place is the token that was found. |
| `expected an expression but found ';'` | An operator or `=` with nothing after it. |
| `this number is too large for an int; add u for a uint: 3000000000` | Whole numbers without `u` are `int`. |
| `this is not a number: 12abc` | Letters run into a number. |
| `this comment is never closed with */` | The file ended inside a `/*` comment. |
| `this character has no meaning here: @` | A character outside the language. |
| `only resources take a frequency tag` | `[frame]` and the other tags go on resources, never on structs, constants or functions. |
| `a resource takes only one frequency tag` | Two tags on one declaration. |
| `this is nested too deeply` | More than 160 levels of parentheses, blocks or initializer braces. |
| `unknown name light_color` | A name that is not declared in this scope, an outer one or the file |
| `expected int but found float` | An assignment, return or argument where the types differ; use a constructor |
| `+ mixes int and uint; convert one with int ( ) or uint ( )` | `int` and `uint` never convert silently |
| `+ needs the same sizes, not float2 and float3` | Vectors of different sizes in one operation |
| `float2 has no part z` | A swizzle letter past the vector's size, or a mix of `xyzw` and `rgba` |
| `this cannot be written to` | Assigning to a constant, an input value or an expression |
| `sprite_vertex uses discard, a derivative or sample, which only pixel entry points may` | Something pixel-only reached from a vertex or compute entry point; use `sample_level` there |
| `blur calls itself; shaders cannot recurse` | A function reached from itself, directly or through others |
| `pow takes 2 arguments, not 1` | A built-in function with the wrong number of arguments |
| `float3 needs 3 parts, not 2` | A constructor whose parts do not add up |
| `an array size must be a positive whole-number constant` | Array sizes fold at compile time |
| `a vertex entry point must give a member marked : position` | The clip position is missing |
| `bool has no layout in a uniform; use uint` | `bool` cannot go in a uniform or a buffer |
| `vertex_index is not a pixel input here` | A built-in used in a stage where it does not exist |
| `a constant takes a value known while compiling` | A `const` array or struct whose initializer reads a variable or calls a function |

## Names

`stage_name`, `scalar_name`, `built_in_name`, `resource_kind_name`, `texture_shape_name` and `image_format_name` give the lowercase name of an enum value, for messages and tools.
