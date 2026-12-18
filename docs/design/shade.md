# The shader language

Lathe has one shader language. Files end in `.shade`. Lathe's own compiler (`src/shade`) turns a file into SPIR-V for Vulkan, later DXIL, Metal text and WGSL, and it can also run any shader on the processor. The processor run is the reference every GPU result is tested against.

The language looks like the shader languages game developers already know, with the rough edges removed: no preprocessor, no semantics strings, no binding numbers.

## A whole shader

```
struct sprite_point {
	float2 position;
	float2 uv;
	float4 tint;
}

[frame] uniform view {
	float4x4 view_projection;
	float time;
}

[material] texture2d atlas;
[material] sampler atlas_sampler;

option bool OUTLINED = false;

struct to_pixel {
	float4 position : position;
	float2 uv;
	float4 tint;
}

vertex to_pixel sprite_vertex ( sprite_point from ) {
	to_pixel out;
	out.position = view.view_projection * float4 ( from.position, 0, 1 );
	out.uv = from.uv;
	out.tint = from.tint;
	return out;
}

pixel float4 sprite_pixel ( to_pixel from ) {
	float4 color = sample ( atlas, atlas_sampler, from.uv ) * from.tint;
	if ( OUTLINED && color.a < 0.5 )
		discard;
	return color;
}
```

## Types

| Kind | Types |
| --- | --- |
| Scalars | `bool`, `int`, `uint`, `float` (all 32-bit) |
| Vectors | `float2` `float3` `float4`, `int2` `int3` `int4`, `uint2` `uint3` `uint4`, `bool2` `bool3` `bool4` |
| Matrices | `float2x2`, `float3x3`, `float4x4`, `float3x4` (three rows of an affine transform). Column-major; `m [ 1 ]` is the second column. |
| Arrays | `float4 colors [ 4 ]`, fixed size, of any type but textures and samplers |
| Structs | `struct name { members }` |
| Textures | `texture2d`, `texture2d_array`, `texture3d`, `texture_cube`, `texture_cube_array`; a sample type may follow, `texture2d < uint >`; the default is float |
| Depth textures | `depth2d`, `depth2d_array`, `depth_cube`, sampled with `sampler_compare` |
| Storage images | `image2d < format >`, `image3d < format >`, with formats such as `rgba8`, `rgba16f`, `r32f`, `r32ui`, `rg16f` |
| Samplers | `sampler`, `sampler_compare` |
| Blocks | `uniform name { members }` read-only data; `buffer < type > name` a read-only array on the GPU; `rw_buffer < type > name` a read-write one |

Conversions: a whole-number literal adapts to `float` where a float is wanted. `int` and `uint` convert to `float` in arithmetic with a float, in arguments to built-in functions and in compound assignments. A scalar spreads to a vector in arithmetic with a vector (`v * 2`). Nothing else converts silently: float to int, signed to unsigned and vector shortening all need a constructor (`int ( x )`, `v.xy`). Comparisons work per component, so comparing two vectors gives a bool vector for `any` and `all`.

## Declarations at file scope

| Form | Meaning |
| --- | --- |
| `struct` | A plain data type |
| `uniform`, `texture...`, `sampler`, `buffer`, `rw_buffer`, `image...` | Resources. Each may carry one frequency tag: `[frame]`, `[pass]`, `[material]` (the default), `[draw]`. |
| `const float PI = 3.14159265;` | A compile-time constant |
| `option bool NAME = false;` `option int NAME = 4;` | A switch set when the shader is compiled. Branches on options are resolved at compile time and the dead side is removed, so one source gives many variants with no preprocessor. |
| `import "common.shade";` | Brings in another file's declarations, once |
| Functions | `float3 name ( float3 a, float b ) { ... }`; overloading by parameter types; `out` and `inout` parameters; no recursion |
| Entry points | A function marked `vertex`, `pixel` or `compute ( x, y, z )` (the group size). One file may hold many. |

Binding numbers are assigned by the compiler: the frequency tag picks the set (frame 0, pass 1, material 2, draw 3) and declaration order picks the binding, counted over every resource of that set in the file and its imports, so all entry points of a file agree. The first `[draw] uniform` of 128 bytes or less is passed as inline draw constants; any other `[draw] uniform` is an ordinary uniform buffer in set 3. Engine code binds by name through the reflection data; nothing in a shader or in engine code writes a number.

Entry point inputs and outputs are a struct or a single value; an entry point may take several parameters. Members are matched between stages by name: locations follow declaration order, which already agrees when both stages use the same struct, and when the compiler is handed the outputs of the stage before, inputs take their locations from the outputs of the same name. A member, or a parameter that is a single value, may name a built-in after a colon:

| Built-in | Stage | Type |
| --- | --- | --- |
| `position` | vertex out, pixel in | `float4` clip position; in the pixel stage, the pixel position |
| `vertex_index`, `instance_index` | vertex in | `uint` |
| `front_facing` | pixel in | `bool` |
| `depth` | pixel out | `float` |
| `target0` to `target7` | pixel out | Color targets; a pixel function that returns one `float4` writes target 0 |
| `thread_id`, `group_id`, `local_id` | compute in | `uint3` |

A vertex function that returns one `float4` returns the clip position.

## Statements and expressions

`if`, `else`, `for`, `while`, `do`, `break`, `continue`, `return`, `discard`, blocks and local variables (`float x = 1;`, `const float y = 2;`, `float a = 1, b [ 2 ];`). Arrays and structs may be given whole with braces: `const float weights [ 3 ] = { 0.25, 0.5, 0.25 };`.

Numbers: `42`, `0x2A`, `42u` (a `uint`), `1.5`, `.5`, `1e-3`, `2.0f`. A whole number without `u` must fit in an `int`. `true` and `false` are `bool`.

`out` and `inout` mark a parameter only when they come before its type (`out float d`), so they stay usable as names (`to_pixel out;`). A function may name a built-in for its single return value after the parameter list: `pixel float shadow_depth ( to_pixel from ) : depth { ... }`.

Operators: `+ - * / %`, comparisons, `&& || !` (short-circuit), `& | ^ ~ << >>`, `? :` (the unused side is not run), assignment forms, `++ --`, member access, indexing and swizzles (`.xyzw`, `.rgba`). `matrix * vector`, `vector * matrix` and `matrix * matrix` are linear algebra; `*` between two vectors is per component.

Constructors: `float4 ( v.xyz, 1 )`, `float3 ( 0 )`, `float3x3 ( column0, column1, column2 )`, `float3x3 ( m4 )` (upper left), casts `int ( x )`.

## Built-in functions

| Group | Functions |
| --- | --- |
| Per component | `abs sign floor ceil round trunc fract min max clamp saturate lerp step smoothstep sqrt rsqrt pow exp exp2 log log2 sin cos tan asin acos atan atan2 sinh cosh tanh mod fmod` |
| Vector | `dot cross length distance normalize reflect refract any all select` |
| Matrix | `transpose determinant inverse` |
| Derivatives (pixel) | `ddx ddy fwidth` |
| Textures | `sample ( t, s, uv )`, `sample_level ( t, s, uv, level )`, `sample_bias`, `sample_grad ( t, s, uv, dx, dy )`, `sample_compare ( t, s, uv, reference )`, `load ( t, texel, level )`, `store ( image, texel, value )`, `size ( t )`, `levels ( t )`, `gather ( t, s, uv )` |
| Bits | `count_bits first_bit_low first_bit_high reverse_bits as_float as_int as_uint` |
| Tests | `is_nan is_inf` |
| Buffers | `name [ i ]`, `count ( name )` |

`mod` is floored (GLSL's); `fmod` truncates (C's). `lerp ( a, b, t )` is `a + ( b - a ) * t`. `saturate` clamps to 0..1.

## Layout of blocks

Uniform blocks and draw constants follow the std140 rules and buffers the std430 rules, on every target. The compiler reports every member's offset, and the engine generates the matching C++ struct, so C++ code never computes an offset.

Square matrices are stored by column. A `float3x4` is stored as its three rows (three `float4`, 48 bytes), which is what makes it smaller than a `float4x4`. `bool` has no defined layout, so a block or buffer member cannot be `bool`; use `uint`.

## What the compiler produces

For each compiled entry point: the target code (SPIR-V words), and reflection: inputs and outputs (name, type, location), resources (name, kind, set, binding, block size, member offsets), the options and their values, the group size for compute.

Errors carry file, line and column, and one compile reports every error it can find, not just the first.

## Inside the compiler

| Step | Folder | Does |
| --- | --- | --- |
| Lexer | `src/shade/lexer` | Bytes to tokens with positions. Comments are `//` and `/* */`. |
| Parser | `src/shade/parser` | Tokens to a syntax tree |
| Checker | `src/shade/checker` | Names, types, overloads, conversions, stage rules; folds constants and resolves options; produces the checked tree, in which every node has its final type |
| Layout | `src/shade/layout` | Sets, bindings, locations, block offsets, reflection |
| SPIR-V | `src/shade/spirv` | Checked tree to SPIR-V 1.5, structured control flow kept as written |
| Processor reference | `src/shade/processor` | Runs SPIR-V on the processor |

The checked tree is the one form every target reads. It stays structured (ifs and loops, not a flat graph), which is what SPIR-V, Metal text and WGSL all want.

## The processor reference

`src/shade/processor` runs a SPIR-V module, not the checked tree. That way it checks the code the compiler actually produced, and the reference GPU backend can run exactly the words the device layer is handed, as a driver would. Pixel functions run four pixels at a time as a 2x2 block in lockstep, so `ddx`, `ddy` and automatic mip selection have their neighbors. Textures are reached through callbacks that return texels; nearest, linear and mip-mapped filtering, address modes, cube faces, gather and depth compare follow the Vulkan rules and are written here. Buffers and blocks are plain bytes read with their std140 or std430 offsets. Every built-in is implemented with Lathe's own math functions, so the reference gives the same bits on every machine.

The reference is used three ways: tests compare each GPU backend against it (with a small tolerance, since GPUs round differently), the reference GPU backend uses it to draw whole frames without a GPU, and tools run shaders on the processor for baking and previews.
