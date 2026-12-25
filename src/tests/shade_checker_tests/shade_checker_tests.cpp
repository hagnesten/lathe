#include "tests/shade_checker_tests/shade_checker_tests.h"
#include "tests/shade_parser_tests/shade_parser_tests.h"
#include "stock/strings/writer/writer.h"

bool tests::shade_compiles ( const char* source, const char* entry, shade::result& into ) {

	shade::request asked;

	asked.file = "test.shade";
	asked.source = source;
	asked.entry = entry;

	return shade::compile ( asked, into );

}

stock::text tests::shade_first_error ( const char* source, const char* entry ) {

	shade::result got;

	if ( shade_compiles ( source, entry, got ) || got.errors.empty ( ) )
		return stock::text ( );

	return got.errors [ 0 ].message;

}

const shade::member* tests::shade_member_named ( const shade::resource& of, const char* name ) {

	for ( const shade::member& each : of.members )
		if ( each.name == name )
			return &each;

	return nullptr;

}

void tests::shade_checker_accepts_well_formed_shaders ( check& report ) {

	const char* good [ ] = {
		"float f ( float a ) { return a * 2; }",
		"float f ( int i, float x ) { return x * i + i; }",
		"float3 f ( float3 v ) { return v * 2 + 1; }",
		"float2 f ( float4 v ) { return v.zx + v.rg; }",
		"float4 f ( float3 v ) { return float4 ( v, 1 ); }\nfloat3 g ( ) { return float3 ( 0 ); }",
		"float4 f ( float4x4 m, float4 v ) { return m * v; }\nfloat3 g ( float3x4 m, float4 v ) { return m * v; }",
		"const float weights [ 3 ] = { 0.25, 0.5, 0.25 };\nfloat f ( int i ) { return weights [ i ] + weights [ 2 ]; }",
		"float g ( float a ) { return a; }\nint g ( int a ) { return a; }\nfloat f ( ) { return g ( 1.5 ) + float ( g ( 2 ) ); }",
		"float f ( ) { float sum = 0; for ( int i = 0; i < 8; i++ ) { if ( i == 3 ) continue; if ( i > 6 ) break; sum += float ( i ); } return sum; }",
		"void h ( out float x, inout int y ) { x = 1; y += 2; }\nfloat f ( ) { float a; int b = 0; h ( a, b ); return a; }",
		"uint f ( uint a, uint b ) { return ( a & b ) | ( a << 2u ) ^ ~b; }",
		"bool f ( float3 a, float3 b ) { return all ( a < b ) || any ( a == b ); }",
		"float f ( float3 a, float3 b ) { return dot ( normalize ( a ), b ) + length ( cross ( a, b ) ) + clamp ( a.x, 0, 1 ) + lerp ( a, b, 0.5 ).y; }",
		"struct s { float a; int b; }\nfloat f ( ) { s v = s ( 1.0, 2 ); s w = { 2.0, 3 }; return v.a + float ( w.b ); }",
		"float f ( float x ) { return x > 0 ? x : -x; }",
		"float f ( float2x2 m ) { float3x3 big = float3x3 ( float4x4 ( 1 , 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 ) ); return determinant ( m ) + big [ 0 ].x; }",
		"compute ( 8, 8, 1 ) void fill ( uint3 id : thread_id ) { }",
		"rw_buffer < float4 > items;\ncompute ( 64, 1, 1 ) void grow ( uint3 id : thread_id ) { items [ id.x ] = items [ id.x ] * 2; }",
		"struct look { float4 color; float rough; }\n[own] look worn;\n[own] float weights [ 3 ];\nfloat f ( ) { return worn.rough * worn.color.x + weights [ 1 ]; }\nfloat g ( ) { worn.rough = 0.5; worn.color.xy = float2 ( 1, 2 ); weights [ 1 ] = 4; return f ( ); }"
	};
	int32_t wrong = 0;
	stock::writer which;

	for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof ( good ) / sizeof ( good [ 0 ] ) ); i++ ) {

		stock::text error = shade_first_error ( good [ i ], "" );

		if ( !error.empty ( ) ) {

			wrong++;
			which.add ( " [" ).number ( i ).add ( ": " ).add ( error ).add ( "]" );

		}

	}

	stock::writer line;

	line.add ( "well-formed sources check cleanly" ).add ( which.get ( ) );
	report.same ( wrong, 0, line.get ( ) );

	shade::result sprite;

	report.expect ( shade_compiles ( shade_sprite_source, "sprite_vertex", sprite ), "the sprite shader's vertex entry checks" );
	report.expect ( shade_compiles ( shade_sprite_source, "sprite_pixel", sprite ), "and its pixel entry" );

}

void tests::shade_checker_reports_each_rule_with_its_message ( check& report ) {

	const shade_case cases [ ] = {
		{ "float f ( ) { return y; }", "unknown name y" },
		{ "int f ( float x ) { return x; }", "expected int but found float" },
		{ "uint f ( int a, uint b ) { return a + b; }", "mixes int and uint" },
		{ "float3 f ( float2 a, float3 b ) { return a + b; }", "needs the same sizes" },
		{ "float f ( float2 v ) { return v.z; }", "has no part z" },
		{ "float2 f ( float4 v ) { return v.xg; }", "has no part xg" },
		{ "float f ( ) { const float a = 1; a = 2; return a; }", "cannot be written" },
		{ "void f ( ) { break; }", "break outside a loop" },
		{ "struct o { float4 p : position; }\nvertex o v ( ) { o r; discard; return r; }", "only pixel entry points may" },
		{ "texture2d t;\nsampler s;\nvertex float4 v ( ) { return sample ( t, s, float2 ( 0 ) ); }", "only pixel entry points may" },
		{ "texture2d_samples t;\nsampler s;\nfloat4 f ( ) { return sample ( t, s, float2 ( 0 ) ); }", "load" },
		{ "texture2d_samples t;\nint f ( ) { return levels ( t ); }", "has one level" },
		{ "float f ( float a ) { return f ( a ); }", "calls itself" },
		{ "float f ( ) { return; }", "must return float" },
		{ "uniform u { bool b; }", "bool has no layout" },
		{ "struct s { float a; }\nstruct s { float b; }", "already declared" },
		{ "float f ( float a ) { return pow ( a ); }", "pow takes 2 arguments, not 1" },
		{ "float4 f ( ) { return load ( ); }", "load takes 3 arguments, not 0" },
		{ "void f ( ) { store ( ); }", "store takes 3 arguments, not 0" },
		{ "float3 f ( ) { return float3 ( 1, 2 ); }", "needs 3 parts, not 2" },
		{ "float f ( int n ) { float a [ n ]; return 0; }", "array size" },
		{ "foo f ( ) { }", "unknown type foo" },
		{ "struct o { float4 c; }\nvertex o v ( ) { o r; return r; }", "marked : position" },
		{ "void h ( out float x ) { x = 1; }\nfloat f ( ) { h ( 2.0 ); return 0; }", "out or inout argument" },
		{ "float f ( float a, float b ) { return a % b; }", "works on whole numbers" },
		{ "float f ( float3 v ) { return v [ 3 ]; }", "index 3 is outside" },
		{ "float f ( ) { return 3000000000; }", "too large for an int" },
		{ "float f ( float a ) { return frobnicate ( a ); }", "unknown function frobnicate" },
		{ "float f ( bool b ) { if ( 1 ) return 0; return 1; }", "if needs a bool" },
		{ "option float SPEED = 1;", "an option is a bool or an int" },
		{ "[sometimes] texture2d t;", "unknown frequency sometimes" },
		{ "float x;", "must be a resource" },
		{ "[own] texture2d t;", "cannot be a variable of its own" },
		{ "[own] float x;\nfloat x ( ) { return 0; }\n[own] int x;", "already declared" },
		{ "float f ( ) { float a = 1; float a = 2; return a; }", "already declared" },
		{ "float f ( float a ) { float a = 2; return a; }", "a is already declared here" },
		{ "pixel float4 p ( uint i : vertex_index ) { return float4 ( 0 ); }", "vertex_index is not a pixel input" },
		{ "float f ( float a ) { return dot ( a, float2 ( 1 ) ); }", "needs two vectors of one size" },
		{ "float4 f ( float4x4 m, float3 v ) { return m * v; }", "does not fit together" },
		{ "float g ( float a ) { return a; }\nfloat g ( float b ) { return b; }", "already declared with these parameters" }
	};
	int32_t wrong = 0;
	stock::writer which;

	for ( const shade_case& each : cases ) {

		stock::text error = shade_first_error ( each.source, "" );

		if ( error.find ( each.wanted ) < 0 ) {

			wrong++;
			which.add ( " [wanted '" ).add ( each.wanted ).add ( "', got '" ).add ( error ).add ( "']" );

		}

	}

	stock::writer line;

	line.add ( "each broken rule gives its message" ).add ( which.get ( ) );
	report.same ( wrong, 0, line.get ( ) );

}

void tests::shade_checker_folds_options_and_constants ( check& report ) {

	const char* source = "option int MODE = 2;\noption bool FAST = false;\nconst int DOUBLE = MODE * 2;\nconst float SCALES [ DOUBLE - MODE * 2 + 4 ] = { 1.0, 2.0, 3.0, 4.0 };\npixel float4 p ( ) { if ( MODE == 3 && FAST ) return float4 ( float ( DOUBLE ) ); return float4 ( SCALES [ MODE ] ); }";
	shade::request asked;
	shade::result got;
	shade::option fast;

	asked.file = "options.shade";
	asked.source = source;
	asked.entry = "p";
	report.expect ( shade::compile ( asked, got ), "constants built from options size arrays" );
	report.same ( got.reflect.options.count ( ), 2, "both options are reported" );
	report.expect ( got.reflect.options.count ( ) == 2 && got.reflect.options [ 0 ].name == "MODE" && got.reflect.options [ 0 ].value == 2, "with their default values" );
	fast.name = stock::text ( "FAST" );
	fast.type = shade::scalar::BOOL;
	fast.value = 1;
	asked.options.push ( fast );

	shade::option mode;

	mode.name = stock::text ( "MODE" );
	mode.value = 3;
	asked.options.push ( mode );
	report.expect ( shade::compile ( asked, got ), "options set by the caller are taken" );
	report.expect ( got.reflect.options.count ( ) == 2 && got.reflect.options [ 0 ].value == 3 && got.reflect.options [ 1 ].value == 1, "and reported as given" );

}

void tests::shade_checker_reports_many_errors_in_one_run ( check& report ) {

	shade::result got;
	const char* source = "float f ( ) { return a; }\nfloat g ( ) { return b; }\nint h ( float x ) { return x; }\nfloat3 k ( ) { return float3 ( 1, 2 ); }";

	report.expect ( !shade_compiles ( source, "", got ), "a file with four mistakes fails" );
	report.same ( got.errors.count ( ), 4, "and all four are reported" );
	report.expect ( got.errors.count ( ) == 4 && got.errors [ 0 ].line == 1 && got.errors [ 3 ].line == 4, "in order, with their lines" );
	report.expect ( got.errors.count ( ) >= 1 && got.errors [ 0 ].column == 22 && got.errors [ 0 ].file == "test.shade", "and columns and the file name" );

}

void tests::shade_layout_follows_std140_for_uniforms ( check& report ) {

	const char* source = "struct inner { float x; float3 y; }\nuniform u { float3 a; float b; float2 c; float4x4 m; float d [ 2 ]; inner e; float3x4 f; float2 g; }\npixel float4 p ( ) { return float4 ( u.b ); }";
	shade::result got;

	report.expect ( shade_compiles ( source, "p", got ), "the shader compiles" );

	if ( !report.expect ( got.reflect.resources.count ( ) == 1, "one resource" ) )
		return;

	const shade::resource& block = got.reflect.resources [ 0 ];
	const int32_t wanted [ 8 ] = { 0, 12, 16, 32, 96, 128, 160, 208 };
	const char* names [ 8 ] = { "a", "b", "c", "m", "d", "e", "f", "g" };
	int32_t wrong = 0;

	for ( int32_t i = 0; i < 8; i++ ) {

		const shade::member* found = shade_member_named ( block, names [ i ] );

		if ( !found || found->offset != wanted [ i ] )
			wrong++;

	}

	report.same ( wrong, 0, "a float after a float3 packs into its last slot, arrays and structs round to 16" );
	report.same ( shade_member_named ( block, "d" ) ? shade_member_named ( block, "d" )->stride : 0, 16, "an array of floats has a stride of 16" );
	report.same ( shade_member_named ( block, "m" ) ? shade_member_named ( block, "m" )->matrix_stride : 0, 16, "a matrix's columns are 16 apart" );
	report.expect ( shade_member_named ( block, "f" ) && shade_member_named ( block, "f" )->by_rows && shade_member_named ( block, "f" )->size == 48, "a float3x4 is three rows, 48 bytes" );
	report.same ( block.size, 224, "the block rounds up to 16" );

	const shade::member* nested = shade_member_named ( block, "e" );

	report.expect ( nested && nested->members.count ( ) == 2 && nested->members [ 1 ].offset == 16, "inside a struct a float3 starts on 16" );

}

void tests::shade_layout_follows_std430_for_buffers ( check& report ) {

	const char* source = "struct particle { float3 position; float life; float2 speed; float3 colors [ 2 ]; }\nbuffer < particle > particles;\nbuffer < float > weights;\ncompute ( 64, 1, 1 ) void c ( uint3 id : thread_id ) { }";
	shade::result got;

	report.expect ( shade_compiles ( source, "c", got ), "the shader compiles" );

	if ( !report.expect ( got.reflect.resources.count ( ) == 2, "two buffers" ) )
		return;

	const shade::resource& particles = got.reflect.resources [ 0 ];

	report.expect ( shade_member_named ( particles, "life" ) && shade_member_named ( particles, "life" )->offset == 12, "a float packs after a float3" );
	report.expect ( shade_member_named ( particles, "speed" ) && shade_member_named ( particles, "speed" )->offset == 16, "a float2 starts on 8" );
	report.expect ( shade_member_named ( particles, "colors" ) && shade_member_named ( particles, "colors" )->offset == 32 && shade_member_named ( particles, "colors" )->stride == 16, "an array of float3 has a stride of 16" );
	report.same ( particles.size, 64, "the element is 64 bytes" );
	report.same ( got.reflect.resources [ 1 ].size, 4, "an array of floats packs to 4 bytes each" );
	report.expect ( got.reflect.group [ 0 ] == 64 && got.reflect.group [ 1 ] == 1, "the group size is reported" );

}

void tests::shade_layout_gives_sets_bindings_and_draw_constants ( check& report ) {

	const char* source = "[frame] uniform view { float4x4 projection; }\n[draw] uniform draw { float4x4 world; float4 tint; }\n[draw] uniform big { float4 many [ 16 ]; }\n[material] texture2d albedo;\n[material] sampler albedo_sampler;\n[pass] texture2d shadows;\ntexture2d normals;\npixel float4 p ( ) { return float4 ( 0 ); }";
	shade::result got;

	report.expect ( shade_compiles ( source, "p", got ), "the shader compiles" );

	if ( !report.expect ( got.reflect.resources.count ( ) == 7, "seven resources" ) )
		return;

	const stock::list < shade::resource >& found = got.reflect.resources;
	const int32_t sets [ 7 ] = { 0, -1, 3, 2, 2, 1, 2 };
	const int32_t bindings [ 7 ] = { 0, -1, 0, 0, 1, 0, 2 };
	int32_t wrong = 0;

	for ( int32_t i = 0; i < 7; i++ )
		if ( found [ i ].set != sets [ i ] || found [ i ].binding != bindings [ i ] )
			wrong++;

	report.same ( wrong, 0, "the tag picks the set and declaration order the binding; untagged is material" );
	report.expect ( found [ 1 ].kind == shade::resource_kind::DRAW_CONSTANTS && found [ 1 ].size == 80, "the first small draw uniform becomes draw constants" );
	report.expect ( found [ 2 ].kind == shade::resource_kind::UNIFORM && found [ 2 ].size == 256, "a second draw uniform is an ordinary uniform in set 3" );
	report.expect ( found [ 3 ].kind == shade::resource_kind::TEXTURE && found [ 3 ].shape == shade::texture_shape::TWO_D && found [ 3 ].sampled == shade::scalar::FLOAT, "textures report their shape and sample type" );
	report.expect ( found [ 4 ].kind == shade::resource_kind::SAMPLER, "and samplers their kind" );

}

void tests::shade_layout_matches_locations_between_stages ( check& report ) {

	const char* source = "struct to_pixel { float4 position : position; float2 uv; float4 tint; float depth_hint; }\nstruct from_vertex { float depth_hint; float4 tint; float2 uv; }\nvertex to_pixel v ( float3 at, float2 uv, uint i : vertex_index ) { to_pixel out; out.position = float4 ( at, 1 ); out.uv = uv; out.tint = float4 ( 1 ); out.depth_hint = 0; return out; }\npixel float4 p ( from_vertex from ) { return from.tint; }";
	shade::request asked;
	shade::result vertex;
	shade::result pixel;

	asked.file = "stages.shade";
	asked.source = source;
	asked.entry = "v";
	report.expect ( shade::compile ( asked, vertex ), "the vertex entry compiles" );
	report.expect ( vertex.reflect.inputs.count ( ) == 3 && vertex.reflect.inputs [ 0 ].location == 0 && vertex.reflect.inputs [ 1 ].location == 1 && vertex.reflect.inputs [ 2 ].built == shade::built_in::VERTEX_INDEX, "parameters take locations in order; built-ins take none" );
	report.expect ( vertex.reflect.outputs.count ( ) == 4 && vertex.reflect.outputs [ 0 ].built == shade::built_in::POSITION && vertex.reflect.outputs [ 1 ].location == 0 && vertex.reflect.outputs [ 3 ].location == 2, "outputs follow the struct, skipping the position" );
	asked.entry = "p";
	asked.previous = &vertex.reflect.outputs;
	report.expect ( shade::compile ( asked, pixel ), "the pixel entry compiles against the vertex outputs" );

	int32_t matched = 0;

	for ( const shade::stage_value& input : pixel.reflect.inputs )
		for ( const shade::stage_value& output : vertex.reflect.outputs )
			if ( input.name == output.name && input.location == output.location )
				matched++;

	report.same ( matched, 3, "inputs in another order take the locations of the outputs with their names" );
	report.expect ( pixel.reflect.outputs.count ( ) == 1 && pixel.reflect.outputs [ 0 ].location == 0, "a float4 result is color target 0" );

}

void tests::shade_checker_tests ( suite& into ) {

	into.add ( "shade_checker_accepts_well_formed_shaders", shade_checker_accepts_well_formed_shaders );
	into.add ( "shade_checker_reports_each_rule_with_its_message", shade_checker_reports_each_rule_with_its_message );
	into.add ( "shade_checker_folds_options_and_constants", shade_checker_folds_options_and_constants );
	into.add ( "shade_checker_reports_many_errors_in_one_run", shade_checker_reports_many_errors_in_one_run );
	into.add ( "shade_layout_follows_std140_for_uniforms", shade_layout_follows_std140_for_uniforms );
	into.add ( "shade_layout_follows_std430_for_buffers", shade_layout_follows_std430_for_buffers );
	into.add ( "shade_layout_gives_sets_bindings_and_draw_constants", shade_layout_gives_sets_bindings_and_draw_constants );
	into.add ( "shade_layout_matches_locations_between_stages", shade_layout_matches_locations_between_stages );

}