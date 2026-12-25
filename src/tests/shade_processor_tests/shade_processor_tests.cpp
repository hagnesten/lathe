#include "tests/shade_processor_tests/shade_processor_tests.h"
#include "tests/shade_gpu_tests/shade_gpu_tests.h"
#include "tests/shade_parser_tests/shade_parser_tests.h"
#include "tests/bending_tests/bending_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/traced_tests/traced_tests.h"
#include "gpu/reference/objects/objects.h"
#include "os/files/folders/folders.h"
#include "shade/processor/module/module.h"
#include "shade/processor/run/run.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::processor_probe_source =
	"[material] texture2d picture;\n"
	"[material] sampler smooth;\n"
	"[material] depth2d shadow;\n"
	"[material] sampler_compare shadow_test;\n"
	"\n"
	"struct to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"option int QUAD = 0;\n"
	"\n"
	"vertex to_pixel cover ( uint id : vertex_index ) {\n"
	"\tto_pixel out;\n"
	"\tfloat2 spot = float2 ( id == 1u ? 3.0 : -1.0, id == 2u ? 3.0 : -1.0 );\n"
	"\tfloat base = QUAD == 0 ? 0.375 : 0.25;\n"
	"\tfloat stride = QUAD == 0 ? 0.25 : 0.5;\n"
	"\tout.position = float4 ( spot, 0, 1 );\n"
	"\tout.uv = float2 ( base + stride * ( spot.x + 0.5 ), base + stride * ( 0.5 - spot.y ) );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"struct probes {\n"
	"\tfloat4 a : target0;\n"
	"\tfloat4 b : target1;\n"
	"\tfloat4 c : target2;\n"
	"\tfloat4 d : target3;\n"
	"\tfloat4 e : target4;\n"
	"}\n"
	"\n"
	"pixel probes probe ( to_pixel from ) {\n"
	"\tprobes out;\n"
	"\tout.a = sample ( picture, smooth, from.uv );\n"
	"\tout.b = sample_level ( picture, smooth, from.uv, 1.0 );\n"
	"\tout.c = gather ( picture, smooth, from.uv );\n"
	"\tout.d = load ( picture, int2 ( 1, 2 ), 0 );\n"
	"\tout.e = float4 ( ddx ( from.uv.x ), ddy ( from.uv.y ), sample_compare ( shadow, shadow_test, from.uv, 0.5 ), float ( size ( picture ).x * 10 + levels ( picture ) ) );\n"
	"\treturn out;\n"
	"}";

bool tests::processor_binding_of ( const shade::reflection& seen, const char* name, int32_t& set, int32_t& binding ) {

	for ( const shade::resource& each : seen.resources ) {

		if ( each.name == name ) {

			set = each.set;
			binding = each.binding;

			return true;

		}

	}

	return false;

}

void tests::processor_texels_read ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* texel ) {

	( void ) z;
	( void ) layer;
	( void ) mip;

	const processor_test_texels& source = *static_cast < const processor_test_texels* > ( context );

	if ( x < 0 || y < 0 || x >= source.width || y >= source.height )
		return;

	for ( int32_t c = 0; c < 4; c++ )
		texel [ c ] = __builtin_bit_cast ( uint32_t, source.values [ ( y * source.width + x ) * 4 + c ] );

}

void tests::processor_probe_value ( int32_t x, int32_t y, int32_t mip, float* value ) {

	if ( mip == 0 ) {

		value [ 0 ] = static_cast < float > ( x ) * 0.25f;
		value [ 1 ] = static_cast < float > ( y ) * 0.25f;
		value [ 2 ] = 0.5f;
		value [ 3 ] = 1.0f;

	} else if ( mip == 1 ) {

		value [ 0 ] = 0.1f + static_cast < float > ( x ) * 0.5f;
		value [ 1 ] = 0.2f + static_cast < float > ( y ) * 0.5f;
		value [ 2 ] = 0.25f;
		value [ 3 ] = 1.0f;

	} else {

		value [ 0 ] = 0.9f;
		value [ 1 ] = 0.8f;
		value [ 2 ] = 0.7f;
		value [ 3 ] = 0.6f;

	}

}

void tests::processor_probe_color ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* texel ) {

	( void ) context;
	( void ) z;
	( void ) layer;

	float value [ 4 ] = { };

	processor_probe_value ( x, y, mip, value );

	for ( int32_t c = 0; c < 4; c++ )
		texel [ c ] = __builtin_bit_cast ( uint32_t, value [ c ] );

}

void tests::processor_probe_depth ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* texel ) {

	( void ) context;
	( void ) z;
	( void ) layer;
	( void ) mip;

	const float depths [ 4 ] = { 0.2f, 0.8f, 0.6f, 0.4f };

	texel [ 0 ] = __builtin_bit_cast ( uint32_t, depths [ ( y & 1 ) * 2 + ( x & 1 ) ] );

}

void tests::processor_probe_bilinear ( float u, float v, int32_t mip, float* out ) {

	int32_t size = 4 >> mip;
	float su = u * static_cast < float > ( size ) - 0.5f;
	float sv = v * static_cast < float > ( size ) - 0.5f;
	int32_t i0 = static_cast < int32_t > ( stock::floor ( su ) );
	int32_t j0 = static_cast < int32_t > ( stock::floor ( sv ) );
	float a = su - stock::floor ( su );
	float b = sv - stock::floor ( sv );

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = 0.0f;

	for ( int32_t dj = 0; dj < 2; dj++ ) {

		for ( int32_t di = 0; di < 2; di++ ) {

			float value [ 4 ] = { };
			int32_t x = stock::min ( stock::max ( i0 + di, 0 ), size - 1 );
			int32_t y = stock::min ( stock::max ( j0 + dj, 0 ), size - 1 );
			float weight = ( di ? a : 1.0f - a ) * ( dj ? b : 1.0f - b );

			processor_probe_value ( x, y, mip, value );

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] += weight * value [ c ];

		}

	}

}

float tests::processor_probe_uv ( int32_t quad, int32_t lane, int32_t axis ) {

	float base = quad == 0 ? 0.375f : 0.25f;
	float stride = quad == 0 ? 0.25f : 0.5f;

	return base + stride * static_cast < float > ( axis == 0 ? lane & 1 : lane >> 1 );

}

void tests::processor_probe_bindings ( const shade::reflection& seen, shade::processor_bindings& bound ) {

	shade::processor_picture picture;
	shade::processor_picture shadow;
	shade::processor_filter smooth;
	shade::processor_filter shadow_test;

	processor_binding_of ( seen, "picture", picture.set, picture.binding );
	processor_binding_of ( seen, "shadow", shadow.set, shadow.binding );
	processor_binding_of ( seen, "smooth", smooth.set, smooth.binding );
	processor_binding_of ( seen, "shadow_test", shadow_test.set, shadow_test.binding );
	picture.width = 4;
	picture.height = 4;
	picture.mips = 3;
	picture.read = processor_probe_color;
	shadow.width = 2;
	shadow.height = 2;
	shadow.read = processor_probe_depth;
	smooth.address [ 0 ] = 2;
	smooth.address [ 1 ] = 2;
	shadow_test.address [ 0 ] = 2;
	shadow_test.address [ 1 ] = 2;
	shadow_test.comparing = true;
	shadow_test.compare = 1;
	bound.pictures.push ( picture );
	bound.pictures.push ( shadow );
	bound.filters.push ( smooth );
	bound.filters.push ( shadow_test );

}

bool tests::processor_probe_quad ( shade::processor_run& run, int32_t quad, shade::processor_stage_values* lanes ) {

	for ( int32_t i = 0; i < 4; i++ ) {

		lanes [ i ] = shade::processor_stage_values ( );
		lanes [ i ].position [ 0 ] = 0.5f + static_cast < float > ( i & 1 );
		lanes [ i ].position [ 1 ] = 0.5f + static_cast < float > ( i >> 1 );
		lanes [ i ].position [ 3 ] = 1.0f;
		lanes [ i ].locations [ 0 ] [ 0 ] = __builtin_bit_cast ( uint32_t, processor_probe_uv ( quad, i, 0 ) );
		lanes [ i ].locations [ 0 ] [ 1 ] = __builtin_bit_cast ( uint32_t, processor_probe_uv ( quad, i, 1 ) );

	}

	return shade::processor_invoke ( run, lanes, 4 );

}

void tests::processor_runs_the_compute_test_like_the_cpu ( check& report ) {

	shade::result compiled;
	shade::option shift;

	shift.name = stock::text ( "SHIFT" );
	shift.value = 3;

	if ( !report.expect ( shade_gpu_compile ( shade_gpu_compute_source, "run", &shift, 1, compiled ), "the compute test shader compiles" ) )
		return;

	shade::processor_module module;
	stock::text why;

	if ( !report.expect ( shade::processor_load ( compiled.words.data ( ), compiled.words.count ( ), module, why ), "the reference reads the module" ) )
		return;

	shade_gpu_settings settings;
	stock::list < float > inputs;
	stock::list < float > reals;
	stock::list < uint32_t > wholes;
	shade::processor_bindings bound;
	const char* names [ 4 ] = { "settings", "inputs", "reals", "wholes" };
	uint8_t* places [ 4 ] = { };
	int64_t sizes [ 4 ] = { };

	shade_gpu_settings_fill ( settings );
	inputs.resize ( SHADE_GPU_THREADS * 4 );
	reals.fill ( SHADE_GPU_THREADS * SHADE_GPU_REALS, -1.0f );
	wholes.fill ( SHADE_GPU_THREADS * SHADE_GPU_WHOLES, 0xDEADu );

	for ( int32_t i = 0; i < SHADE_GPU_THREADS; i++ )
		shade_gpu_inputs ( i, inputs.data ( ) + i * 4 );

	places [ 0 ] = reinterpret_cast < uint8_t* > ( &settings );
	places [ 1 ] = reinterpret_cast < uint8_t* > ( inputs.data ( ) );
	places [ 2 ] = reinterpret_cast < uint8_t* > ( reals.data ( ) );
	places [ 3 ] = reinterpret_cast < uint8_t* > ( wholes.data ( ) );
	sizes [ 0 ] = sizeof ( settings );
	sizes [ 1 ] = inputs.count ( ) * 4;
	sizes [ 2 ] = reals.count ( ) * 4;
	sizes [ 3 ] = wholes.count ( ) * 4;

	for ( int32_t i = 0; i < 4; i++ ) {

		shade::processor_buffer buffer;

		processor_binding_of ( compiled.reflect, names [ i ], buffer.set, buffer.binding );
		buffer.bytes = places [ i ];
		buffer.size = sizes [ i ];
		bound.buffers.push ( buffer );

	}

	bool ran = shade::processor_dispatch ( module, bound, SHADE_GPU_THREADS / 64, 1, 1, why );

	report.expect ( ran, ran ? "every invocation runs" : why.get ( ) );

	int32_t real_misses [ SHADE_GPU_REALS ] = { };
	int32_t whole_misses [ SHADE_GPU_WHOLES ] = { };
	int32_t first_real [ SHADE_GPU_REALS ] = { };
	int32_t first_whole [ SHADE_GPU_WHOLES ] = { };

	for ( int32_t i = 0; ran && i < SHADE_GPU_THREADS; i++ ) {

		double want_reals [ SHADE_GPU_REALS ] = { };
		uint32_t want_wholes [ SHADE_GPU_WHOLES ] = { };

		shade_gpu_expected ( i, settings, want_reals, want_wholes );

		for ( int32_t k = 0; k < SHADE_GPU_REALS; k++ ) {

			double got = reals [ i * SHADE_GPU_REALS + k ];
			double room = ( shade_gpu_loose ( k ) ? 1e-5 : 1e-6 ) * stock::max ( 1.0, stock::abs ( want_reals [ k ] ) );

			if ( !( stock::abs ( got - want_reals [ k ] ) <= room ) && real_misses [ k ]++ == 0 )
				first_real [ k ] = i;

		}

		for ( int32_t k = 0; k < SHADE_GPU_WHOLES; k++ )
			if ( wholes [ i * SHADE_GPU_WHOLES + k ] != want_wholes [ k ] && whole_misses [ k ]++ == 0 )
				first_whole [ k ] = i;

	}

	for ( int32_t k = 0; ran && k < SHADE_GPU_REALS; k++ ) {

		stock::writer line;
		double want_reals [ SHADE_GPU_REALS ] = { };
		uint32_t want_wholes [ SHADE_GPU_WHOLES ] = { };

		shade_gpu_expected ( first_real [ k ], settings, want_reals, want_wholes );
		line.add ( "real result " ).number ( k ).add ( " matches the CPU on every invocation (thread " ).number ( first_real [ k ] ).add ( " got " ).real ( reals [ first_real [ k ] * SHADE_GPU_REALS + k ] ).add ( ", wanted " ).real ( want_reals [ k ] ).letter ( ')' );
		report.same ( real_misses [ k ], 0, line.get ( ) );

	}

	for ( int32_t k = 0; ran && k < SHADE_GPU_WHOLES; k++ ) {

		stock::writer line;
		double want_reals [ SHADE_GPU_REALS ] = { };
		uint32_t want_wholes [ SHADE_GPU_WHOLES ] = { };

		shade_gpu_expected ( first_whole [ k ], settings, want_reals, want_wholes );
		line.add ( "whole result " ).number ( k ).add ( " matches the CPU on every invocation (thread " ).number ( first_whole [ k ] ).add ( " got " ).natural ( wholes [ first_whole [ k ] * SHADE_GPU_WHOLES + k ] ).add ( ", wanted " ).natural ( want_wholes [ k ] ).letter ( ')' );
		report.same ( whole_misses [ k ], 0, line.get ( ) );

	}

}

void tests::processor_runs_the_sprite_shaders ( check& report ) {

	shade::result vertex_code;
	shade::result pixel_code;
	shade::option outlined;

	outlined.name = stock::text ( "OUTLINED" );
	outlined.type = shade::scalar::BOOL;
	outlined.value = 1;

	if ( !report.expect ( shade_gpu_compile ( shade_sprite_source, "sprite_vertex", nullptr, 0, vertex_code ) && shade_gpu_compile ( shade_sprite_source, "sprite_pixel", &outlined, 1, pixel_code ), "both sprite entries compile" ) )
		return;

	shade::processor_module vertex;
	shade::processor_module pixel;
	stock::text why;

	report.expect ( shade::processor_load ( vertex_code.words.data ( ), vertex_code.words.count ( ), vertex, why ), "the reference reads the vertex module" );
	report.expect ( shade::processor_load ( pixel_code.words.data ( ), pixel_code.words.count ( ), pixel, why ), "and the pixel module" );

	float view [ 20 ] = { 2, 0, 0, 0, 0, 3, 0, 0, 0, 0, 1, 0, 0.5f, -0.25f, 0, 1, 0, 0, 0, 0 };
	shade::processor_bindings vertex_bound;
	shade::processor_buffer view_buffer;
	shade::processor_run run;

	processor_binding_of ( vertex_code.reflect, "view", view_buffer.set, view_buffer.binding );
	view_buffer.bytes = reinterpret_cast < uint8_t* > ( view );
	view_buffer.size = sizeof ( view );
	vertex_bound.buffers.push ( view_buffer );
	report.expect ( shade::processor_prepare ( run, vertex, vertex_bound ), "the view uniform binds" );

	const float corners [ 3 ] [ 2 ] = { { 0.0f, 0.0f }, { 1.5f, -2.0f }, { -0.25f, 4.0f } };
	bool placed = true;
	bool passed = true;

	for ( int32_t i = 0; i < 3; i++ ) {

		shade::processor_stage_values io;
		float uv [ 2 ] = { 0.1f * static_cast < float > ( i ), 0.2f * static_cast < float > ( i ) };
		float tint [ 4 ] = { 1.0f, 0.5f, 0.25f, 1.0f };

		for ( int32_t c = 0; c < 2; c++ ) {

			io.locations [ 0 ] [ c ] = __builtin_bit_cast ( uint32_t, corners [ i ] [ c ] );
			io.locations [ 1 ] [ c ] = __builtin_bit_cast ( uint32_t, uv [ c ] );

		}

		for ( int32_t c = 0; c < 4; c++ )
			io.locations [ 2 ] [ c ] = __builtin_bit_cast ( uint32_t, tint [ c ] );

		placed = shade::processor_invoke ( run, &io, 1 ) && placed;
		placed = placed && io.position [ 0 ] == 2.0f * corners [ i ] [ 0 ] + 0.5f && io.position [ 1 ] == 3.0f * corners [ i ] [ 1 ] - 0.25f && io.position [ 2 ] == 0.0f && io.position [ 3 ] == 1.0f;

		for ( int32_t c = 0; c < 2; c++ )
			passed = passed && io.locations [ 0 ] [ c ] == __builtin_bit_cast ( uint32_t, uv [ c ] );

		for ( int32_t c = 0; c < 4; c++ )
			passed = passed && io.locations [ 1 ] [ c ] == __builtin_bit_cast ( uint32_t, tint [ c ] );

	}

	report.expect ( placed, "the vertex stage multiplies by the view matrix from the uniform" );
	report.expect ( passed, "and passes uv and tint through to the pixel stage's locations" );

	const float atlas_values [ 16 ] = { 1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 1, 1, 1, 1, 0 };
	processor_test_texels atlas_texels;
	shade::processor_bindings pixel_bound;
	shade::processor_picture atlas;
	shade::processor_filter nearest;

	atlas_texels.values = atlas_values;
	atlas_texels.width = 2;
	atlas_texels.height = 2;
	processor_binding_of ( pixel_code.reflect, "atlas", atlas.set, atlas.binding );
	processor_binding_of ( pixel_code.reflect, "atlas_sampler", nearest.set, nearest.binding );
	atlas.width = 2;
	atlas.height = 2;
	atlas.context = &atlas_texels;
	atlas.read = processor_texels_read;
	nearest.linear_larger = false;
	nearest.linear_smaller = false;
	nearest.linear_mips = false;
	nearest.address [ 0 ] = 2;
	nearest.address [ 1 ] = 2;
	pixel_bound.pictures.push ( atlas );
	pixel_bound.filters.push ( nearest );
	report.expect ( shade::processor_prepare ( run, pixel, pixel_bound ), "the atlas and its sampler bind" );

	shade::processor_stage_values quad [ 4 ];
	const float tint [ 4 ] = { 1.0f, 0.5f, 1.0f, 1.0f };

	for ( int32_t i = 0; i < 4; i++ ) {

		float uv [ 2 ] = { 0.25f + 0.5f * static_cast < float > ( i & 1 ), 0.25f + 0.5f * static_cast < float > ( i >> 1 ) };

		quad [ i ].position [ 0 ] = 0.5f + static_cast < float > ( i & 1 );
		quad [ i ].position [ 1 ] = 0.5f + static_cast < float > ( i >> 1 );
		quad [ i ].position [ 3 ] = 1.0f;

		for ( int32_t c = 0; c < 2; c++ )
			quad [ i ].locations [ 0 ] [ c ] = __builtin_bit_cast ( uint32_t, uv [ c ] );

		for ( int32_t c = 0; c < 4; c++ )
			quad [ i ].locations [ 1 ] [ c ] = __builtin_bit_cast ( uint32_t, tint [ c ] );

	}

	report.expect ( shade::processor_invoke ( run, quad, 4 ), "a quad of pixels runs" );

	bool colored = true;

	for ( int32_t i = 0; i < 3; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			colored = colored && __builtin_bit_cast ( float, quad [ i ].locations [ 0 ] [ c ] ) == atlas_values [ i * 4 + c ] * tint [ c ];

	report.expect ( colored, "each pixel shows its atlas texel times the tint" );
	report.expect ( !quad [ 0 ].killed && !quad [ 1 ].killed && !quad [ 2 ].killed && quad [ 3 ].killed, "the clear texel is discarded with the outline option on" );

}

void tests::processor_samples_like_vulkan ( check& report ) {

	shade::result compiled;

	if ( !report.expect ( shade_gpu_compile ( processor_probe_source, "probe", nullptr, 0, compiled ), "the probe shader compiles" ) )
		return;

	shade::processor_module module;
	stock::text why;

	if ( !report.expect ( shade::processor_load ( compiled.words.data ( ), compiled.words.count ( ), module, why ), "the reference reads it" ) )
		return;

	shade::processor_bindings bound;
	shade::processor_run run;

	processor_probe_bindings ( compiled.reflect, bound );
	report.expect ( shade::processor_prepare ( run, module, bound ), "both textures and both samplers bind" );

	const float steps [ 2 ] = { 0.25f, 0.5f };
	const float depths [ 4 ] = { 0.2f, 0.8f, 0.6f, 0.4f };
	int32_t wrong [ 5 ] = { };

	for ( int32_t q = 0; q < 2; q++ ) {

		shade::processor_stage_values quad [ 4 ];
		bool ran = processor_probe_quad ( run, q, quad );

		if ( !report.expect ( ran, ran ? "a quad of probes runs" : run.why.get ( ) ) )
			return;

		for ( int32_t i = 0; i < 4; i++ ) {

			float u = processor_probe_uv ( q, i, 0 );
			float v = processor_probe_uv ( q, i, 1 );
			float want [ 5 ] [ 4 ] = { };
			float su = u * 4.0f - 0.5f;
			float sv = v * 4.0f - 0.5f;
			int32_t i0 = static_cast < int32_t > ( stock::floor ( su ) );
			int32_t j0 = static_cast < int32_t > ( stock::floor ( sv ) );
			const int32_t corners [ 4 ] [ 2 ] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 0, 0 } };
			float shadow_u = u * 2.0f - 0.5f;
			float shadow_v = v * 2.0f - 0.5f;
			int32_t s0 = static_cast < int32_t > ( stock::floor ( shadow_u ) );
			int32_t t0 = static_cast < int32_t > ( stock::floor ( shadow_v ) );
			float a = shadow_u - stock::floor ( shadow_u );
			float b = shadow_v - stock::floor ( shadow_v );
			float passed = 0.0f;

			processor_probe_bilinear ( u, v, q == 0 ? 0 : 1, want [ 0 ] );
			processor_probe_bilinear ( u, v, 1, want [ 1 ] );

			for ( int32_t k = 0; k < 4; k++ ) {

				float value [ 4 ] = { };

				processor_probe_value ( stock::min ( stock::max ( i0 + corners [ k ] [ 0 ], 0 ), 3 ), stock::min ( stock::max ( j0 + corners [ k ] [ 1 ], 0 ), 3 ), 0, value );
				want [ 2 ] [ k ] = value [ 0 ];

			}

			processor_probe_value ( 1, 2, 0, want [ 3 ] );

			for ( int32_t dj = 0; dj < 2; dj++ ) {

				for ( int32_t di = 0; di < 2; di++ ) {

					int32_t x = stock::min ( stock::max ( s0 + di, 0 ), 1 );
					int32_t y = stock::min ( stock::max ( t0 + dj, 0 ), 1 );

					if ( 0.5f < depths [ y * 2 + x ] )
						passed += ( di ? a : 1.0f - a ) * ( dj ? b : 1.0f - b );

				}

			}

			want [ 4 ] [ 0 ] = steps [ q ];
			want [ 4 ] [ 1 ] = steps [ q ];
			want [ 4 ] [ 2 ] = passed;
			want [ 4 ] [ 3 ] = 43.0f;

			for ( int32_t probe = 0; probe < 5; probe++ ) {

				bool close = true;

				for ( int32_t c = 0; c < 4; c++ )
					close = close && stock::abs ( __builtin_bit_cast ( float, quad [ i ].locations [ probe ] [ c ] ) - want [ probe ] [ c ] ) <= 1e-6f;

				if ( !close && wrong [ probe ] == 0 ) {

					stock::writer line;

					line.add ( "probe " ).number ( probe ).add ( " quad " ).number ( q ).add ( " lane " ).number ( i ).add ( " got" );

					for ( int32_t c = 0; c < 4; c++ )
						line.letter ( ' ' ).real ( __builtin_bit_cast ( float, quad [ i ].locations [ probe ] [ c ] ) );

					line.add ( " wanted" );

					for ( int32_t c = 0; c < 4; c++ )
						line.letter ( ' ' ).real ( want [ probe ] [ c ] );

					report.expect ( false, line.get ( ) );

				}

				wrong [ probe ] += close ? 0 : 1;

			}

		}

	}

	report.same ( wrong [ 0 ], 0, "sample picks its mip from the quad's derivatives and filters linearly" );
	report.same ( wrong [ 1 ], 0, "sample_level reads the asked mip" );
	report.same ( wrong [ 2 ], 0, "gather returns the four red values in Vulkan's order" );
	report.same ( wrong [ 3 ], 0, "load reads one texel exactly" );
	report.same ( wrong [ 4 ], 0, "ddx, ddy, sample_compare, size and levels give the right values" );

}

void tests::processor_discarded_pixels_still_help_their_neighbors ( check& report ) {

	const char* source =
		"struct to_pixel {\n"
		"\tfloat4 position : position;\n"
		"\tfloat2 uv;\n"
		"}\n"
		"\n"
		"float cut ( float2 uv ) {\n"
		"\tif ( uv.x < 0.5 || uv.y < 0.5 )\n"
		"\t\treturn uv.x * uv.x;\n"
		"\tdiscard;\n"
		"}\n"
		"\n"
		"pixel float4 edge ( to_pixel from ) {\n"
		"\tfloat kept = cut ( from.uv );\n"
		"\tfloat after = from.uv.x * from.uv.x + from.uv.y * 4.0;\n"
		"\treturn float4 ( ddx ( after ), ddy ( after ), kept, 1 );\n"
		"}";
	shade::result compiled;
	shade::processor_module module;
	shade::processor_bindings bound;
	shade::processor_run run;
	shade::processor_stage_values quad [ 4 ];
	stock::text why;

	if ( !report.expect ( shade_gpu_compile ( source, "edge", nullptr, 0, compiled ), "a shader that discards and then takes derivatives compiles" ) )
		return;

	if ( !report.expect ( shade::processor_load ( compiled.words.data ( ), compiled.words.count ( ), module, why ) && shade::processor_prepare ( run, module, bound ), why.get ( ) ) )
		return;

	for ( int32_t i = 0; i < 4; i++ ) {

		quad [ i ].locations [ 0 ] [ 0 ] = __builtin_bit_cast ( uint32_t, 0.25f + 0.5f * static_cast < float > ( i & 1 ) );
		quad [ i ].locations [ 0 ] [ 1 ] = __builtin_bit_cast ( uint32_t, 0.25f + 0.5f * static_cast < float > ( i >> 1 ) );

	}

	report.expect ( shade::processor_invoke ( run, quad, 4 ) && quad [ 3 ].killed && !quad [ 1 ].killed && !quad [ 2 ].killed, "the last of four pixels is discarded" );

	bool right = true;

	for ( int32_t i = 0; i < 3; i++ )
		right = right && __builtin_bit_cast ( float, quad [ i ].locations [ 0 ] [ 0 ] ) == 0.5f && __builtin_bit_cast ( float, quad [ i ].locations [ 0 ] [ 1 ] ) == 2.0f;

	report.expect ( right, "and the three beside it still get 0.75 squared less 0.25 squared across, and 4 times 0.5 down" );

}
void tests::processor_refuses_bad_modules_and_endless_loops ( check& report ) {

	shade::processor_module module;
	stock::text why;
	uint32_t garbage [ 8 ] = { 1, 2, 3, 4, 5, 6, 7, 8 };

	report.expect ( !shade::processor_load ( garbage, 8, module, why ), "words that are not SPIR-V are refused" );

	shade::result compiled;
	const char* forever = "[pass] rw_buffer < uint > counts;\n\ncompute ( 1, 1, 1 ) void spin ( ) {\n\tuint i = 0u;\n\twhile ( i < 10u ) {\n\t\tcounts [ 0 ] = i;\n\t}\n}";

	report.expect ( shade_gpu_compile ( forever, "spin", nullptr, 0, compiled ), "a shader that never ends compiles" );

	stock::list < uint32_t > cut;

	cut.add ( compiled.words.data ( ), compiled.words.count ( ) / 2 );
	report.expect ( !shade::processor_load ( cut.data ( ), cut.count ( ), module, why ) || module.entry == 0, "a module cut in half is refused" );
	report.expect ( shade::processor_load ( compiled.words.data ( ), compiled.words.count ( ), module, why ), "the whole module is read" );

	shade::processor_bindings bound;
	shade::processor_run run;

	report.expect ( !shade::processor_prepare ( run, module, bound ), "a missing buffer is refused before running" );

	uint32_t counts [ 4 ] = { };
	shade::processor_buffer buffer;

	processor_binding_of ( compiled.reflect, "counts", buffer.set, buffer.binding );
	buffer.bytes = reinterpret_cast < uint8_t* > ( counts );
	buffer.size = sizeof ( counts );
	bound.buffers.push ( buffer );
	report.expect ( shade::processor_prepare ( run, module, bound ), "with the buffer bound it prepares" );
	run.steps_most = 20000;

	shade::processor_stage_values io;

	report.expect ( !shade::processor_invoke ( run, &io, 1 ), "the endless loop is stopped" );
	report.expect ( run.why.find ( "too long" ) >= 0, "with a message that says so" );

}

void tests::processor_draws_the_same_fast_and_step_by_step ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	bool drawn = traced_begin ( report, one ) && report.expect ( bending_files ( one ) && traced_floor ( one, "0.2" ), "the arms and a rough mirror are written" );

	if ( drawn ) {

		bending_thing ( one, "arm.glb", "Bend", 1.0f );
		one.spill.strength = 1.0f;
		one.spill.rays = 1.0f;
		one.light.sun_shadows = true;

		for ( int32_t c = 0; c < 3; c++ )
			one.light.ambient [ c ] = 0.3f;

	}

	for ( int32_t i = 0; drawn && i < 2; i++ ) {

		gpu::device on = reference_device_open ( report );

		if ( !gpu::device_valid ( on ) )
			break;

		static_cast < gpu::reference_device* > ( gpu::device_find ( on )->native )->plain = i == 1;
		drawn = materials_draw ( report, on, one, pixels [ i ], 3 );
		gpu::device_close ( on );

	}

	if ( drawn )
		report.expect ( materials_apart ( pixels [ 0 ], pixels [ 1 ] ) == 0, "a bent arm in a rough mirror, with shadows and thrown light, is the same to the last bit when shaders run fast on four threads and when they run an instruction at a time" );

	os::folder_remove_tree ( one.root );

}

void tests::shade_processor_tests ( suite& into ) {

	into.add ( "processor_runs_the_compute_test_like_the_cpu", processor_runs_the_compute_test_like_the_cpu );
	into.add ( "processor_runs_the_sprite_shaders", processor_runs_the_sprite_shaders );
	into.add ( "processor_samples_like_vulkan", processor_samples_like_vulkan );
	into.add ( "processor_discarded_pixels_still_help_their_neighbors", processor_discarded_pixels_still_help_their_neighbors );
	into.add ( "processor_refuses_bad_modules_and_endless_loops", processor_refuses_bad_modules_and_endless_loops );
	into.add ( "processor_draws_the_same_fast_and_step_by_step", processor_draws_the_same_fast_and_step_by_step );

}