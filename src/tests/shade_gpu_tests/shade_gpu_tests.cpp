#include "tests/shade_gpu_tests/shade_gpu_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "tests/shade_parser_tests/shade_parser_tests.h"
#include "tests/shade_processor_tests/shade_processor_tests.h"
#include "shade/processor/module/module.h"
#include "shade/processor/run/run.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/bits/bits.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::shade_gpu_compute_source =
	"[pass] uniform settings {\n"
	"\tfloat3x4 affine;\n"
	"\tfloat4x4 matrix;\n"
	"\tfloat scale;\n"
	"\tuint count;\n"
	"}\n"
	"\n"
	"[pass] buffer < float4 > inputs;\n"
	"[pass] rw_buffer < float > reals;\n"
	"[pass] rw_buffer < uint > wholes;\n"
	"\n"
	"const float WEIGHTS [ 4 ] = { 0.5, -1.25, 2, 0.125 };\n"
	"\n"
	"option int SHIFT = 1;\n"
	"\n"
	"uint hash ( uint x ) {\n"
	"\tx ^= x >> 16;\n"
	"\tx *= 0x7feb352du;\n"
	"\tx ^= x >> 15;\n"
	"\tx *= 0x846ca68bu;\n"
	"\treturn x ^ ( x >> 16 );\n"
	"}\n"
	"\n"
	"void split ( float value, out float whole, inout float total ) {\n"
	"\twhole = floor ( value );\n"
	"\ttotal += value - whole;\n"
	"}\n"
	"\n"
	"bool bump ( inout uint c ) {\n"
	"\tc++;\n"
	"\treturn true;\n"
	"}\n"
	"\n"
	"uint bumped ( inout uint c ) {\n"
	"\tc += 1u;\n"
	"\treturn 1u;\n"
	"}\n"
	"\n"
	"compute ( 64, 1, 1 ) void run ( uint3 thread : thread_id, uint3 group : group_id, uint3 local : local_id ) {\n"
	"\tuint i = thread.x;\n"
	"\tif ( i >= settings.count )\n"
	"\t\treturn;\n"
	"\tfloat4 v = inputs [ i ];\n"
	"\tfloat x = v.x;\n"
	"\tfloat y = v.y;\n"
	"\tfloat z = v.z;\n"
	"\tfloat w = v.w;\n"
	"\tfloat r [ 32 ];\n"
	"\tr [ 0 ] = x + y * z - w / 3;\n"
	"\tr [ 1 ] = mod ( x, 1.5 );\n"
	"\tr [ 2 ] = fmod ( x, 1.5 );\n"
	"\tr [ 3 ] = floor ( x ) + ceil ( y ) * 10;\n"
	"\tr [ 4 ] = round ( z + 0.5 );\n"
	"\tr [ 5 ] = trunc ( x ) + fract ( y );\n"
	"\tr [ 6 ] = min ( x, z ) + max ( y, w );\n"
	"\tr [ 7 ] = clamp ( x, -1.0, 1.0 );\n"
	"\tr [ 8 ] = lerp ( x, w, 0.25 );\n"
	"\tr [ 9 ] = step ( 0, x ) + smoothstep ( -2, 2, x );\n"
	"\tr [ 10 ] = sqrt ( y ) + rsqrt ( y );\n"
	"\tr [ 11 ] = pow ( y, 1.5 );\n"
	"\tr [ 12 ] = exp ( x * 0.1 ) + log ( y );\n"
	"\tr [ 13 ] = sin ( x * 0.125 ) + cos ( x * 0.125 );\n"
	"\tr [ 14 ] = atan2 ( x, y );\n"
	"\tr [ 15 ] = dot ( v.xyz, float3 ( 1, 2, 3 ) );\n"
	"\tr [ 16 ] = length ( cross ( v.xyz, float3 ( 0, 1, 0 ) ) );\n"
	"\tr [ 17 ] = ( settings.affine * float4 ( v.xyz, 1 ) ).y;\n"
	"\tr [ 18 ] = ( settings.matrix * v ).x + ( v * settings.matrix ).z;\n"
	"\tfloat s = 0;\n"
	"\tfor ( int k = 0; k < 10; k++ ) {\n"
	"\t\tif ( k == int ( z ) + 3 )\n"
	"\t\t\tcontinue;\n"
	"\t\tif ( k > 7 )\n"
	"\t\t\tbreak;\n"
	"\t\ts += k;\n"
	"\t}\n"
	"\tr [ 19 ] = s;\n"
	"\tint n = 0;\n"
	"\tfloat t = y;\n"
	"\twhile ( t < 5 ) {\n"
	"\t\tt *= 2;\n"
	"\t\tn++;\n"
	"\t}\n"
	"\tdo {\n"
	"\t\tt -= 1;\n"
	"\t} while ( t > 3 );\n"
	"\tr [ 20 ] = n + t;\n"
	"\tfloat whole = 0;\n"
	"\tfloat total = 0.5;\n"
	"\tsplit ( x * 3.25, whole, total );\n"
	"\tr [ 21 ] = whole + total * 10;\n"
	"\tr [ 22 ] = ( x > 0 ? y : z ) + ( ( x > 0 && y > 0.5 ) || z == 0 ? 100 : 0 );\n"
	"\tr [ 23 ] = WEIGHTS [ i % 4u ] * x;\n"
	"\tfloat a [ 4 ] = { x, y, z, w };\n"
	"\tr [ 24 ] = a [ i % 4u ] + a [ ( i + 1u ) % 4u ] * 2;\n"
	"\tfloat4 q = v;\n"
	"\tq.yx = q.xy * 2;\n"
	"\tq.z += 1;\n"
	"\tq.w++;\n"
	"\tr [ 25 ] = q.x - q.y + q.z * 0.5 + q.w * 0.25;\n"
	"\tr [ 26 ] = select ( x > 0, x, -x ) + float ( any ( v > float4 ( 5 ) ) ) * 10 + float ( all ( v > float4 ( -100 ) ) ) * 100;\n"
	"\tr [ 27 ] = float ( int ( x ) ) + float ( uint ( abs ( x ) ) ) * 0.5 + float ( x > 1 );\n"
	"\tfloat2x2 m2 = float2x2 ( 1, 2, 3, 4 );\n"
	"\tfloat2 p = float2 ( x, y );\n"
	"\tr [ 28 ] = ( m2 * p ).x + ( transpose ( m2 ) * p ).y * 10;\n"
	"\tr [ 29 ] = determinant ( float2x2 ( x, y, z, w ) );\n"
	"\tfloat3x3 m3 = float3x3 ( float3 ( 1, 2, 3 ), float3 ( 4, 5, 6 ), float3 ( 7, 8, 9 ) );\n"
	"\tm3 [ 1 ].y = 5 + x;\n"
	"\tr [ 30 ] = m3 [ i % 3u ].z + m3 [ 1 ].y * 10;\n"
	"\tr [ 31 ] = settings.scale * normalize ( float3 ( x, y, 1 ) ).x;\n"
	"\tfor ( uint k = 0u; k < 32u; k++ )\n"
	"\t\treals [ i * 32u + k ] = r [ k ];\n"
	"\tuint u [ 16 ];\n"
	"\tu [ 0 ] = i * 2654435761u;\n"
	"\tu [ 1 ] = hash ( i );\n"
	"\tu [ 2 ] = count_bits ( i * 12345u );\n"
	"\tu [ 3 ] = reverse_bits ( i + 1u );\n"
	"\tu [ 4 ] = first_bit_high ( i + 1u );\n"
	"\tu [ 5 ] = first_bit_low ( i + 8u );\n"
	"\tu [ 6 ] = as_uint ( x );\n"
	"\tu [ 7 ] = as_uint ( ( int ( i ) - 64 ) / 5 );\n"
	"\tu [ 8 ] = as_uint ( ( int ( i ) - 64 ) % 5 );\n"
	"\tu [ 9 ] = ( i * 1000u ) / 7u;\n"
	"\tu [ 10 ] = ( 0x80000000u >> ( i % 32u ) ) | ( 1u << ( i % 31u ) );\n"
	"\tu [ 11 ] = as_uint ( -int ( i ) >> 2 );\n"
	"\tu [ 12 ] = as_uint ( mod ( int ( i ) - 64, 5 ) );\n"
	"\tu [ 13 ] = ( ~i & 0xFFu ) ^ 0x0Fu;\n"
	"\tuint c = 0u;\n"
	"\tbool r1 = i % 2u == 0u && bump ( c );\n"
	"\tbool r2 = i % 3u == 0u || bump ( c );\n"
	"\tuint d = i % 5u == 0u ? bumped ( c ) : 0u;\n"
	"\tu [ 14 ] = c + d * 10u + uint ( SHIFT ) * 100u + ( r1 ? 1000u : 0u ) + ( r2 ? 2000u : 0u );\n"
	"\tu [ 15 ] = local.x + group.x * 1000u;\n"
	"\tfor ( int k = 0; k < 16; k++ )\n"
	"\t\twholes [ i * 16u + uint ( k ) ] = u [ k ];\n"
	"}";

bool tests::shade_gpu_compile ( const char* source, const char* entry, const shade::option* options, int32_t option_count, shade::result& into ) {

	shade::request asked;

	asked.file = "test.shade";
	asked.source = source;
	asked.entry = entry;

	for ( int32_t i = 0; i < option_count; i++ )
		asked.options.push ( options [ i ] );

	return shade::compile ( asked, into ) && into.words.count ( ) > 5;

}

gpu::shader tests::shade_gpu_shader ( gpu::device on, const shade::result& compiled ) {

	gpu::shader_desc desc;
	gpu::shader_stage stages [ 3 ] = { gpu::shader_stage::VERTEX, gpu::shader_stage::PIXEL, gpu::shader_stage::COMPUTE };

	desc.stage = stages [ static_cast < int32_t > ( compiled.reflect.of ) ];
	desc.words = compiled.words.data ( );
	desc.word_count = compiled.words.count ( );
	desc.name = compiled.reflect.entry.get ( );

	return gpu::shader_make ( on, desc );

}

bool tests::shade_gpu_layouts ( gpu::device on, const shade::reflection* const* stages, int32_t stage_count, gpu::bind_layout* layouts ) {

	gpu::bind_layout_desc sets [ 4 ];
	uint32_t stage_bits [ 3 ] = { GPU_STAGE_VERTEX, GPU_STAGE_PIXEL, GPU_STAGE_COMPUTE };

	for ( int32_t s = 0; s < stage_count; s++ ) {

		for ( const shade::resource& each : stages [ s ]->resources ) {

			if ( each.kind == shade::resource_kind::DRAW_CONSTANTS || each.set < 0 || each.set > 3 )
				continue;

			gpu::bind_layout_desc& set = sets [ each.set ];
			gpu::bind_entry* found = nullptr;

			for ( int32_t e = 0; e < set.count; e++ )
				if ( set.entries [ e ].slot == each.binding )
					found = &set.entries [ e ];

			if ( !found ) {

				gpu::bind_kind kinds [ static_cast < int32_t > ( shade::resource_kind::COUNT ) ] = { gpu::bind_kind::UNIFORM_BUFFER, gpu::bind_kind::UNIFORM_BUFFER, gpu::bind_kind::STORAGE_BUFFER, gpu::bind_kind::STORAGE_BUFFER, gpu::bind_kind::SAMPLED_TEXTURE, gpu::bind_kind::SAMPLED_TEXTURE, gpu::bind_kind::STORAGE_TEXTURE, gpu::bind_kind::SAMPLER, gpu::bind_kind::SAMPLER, gpu::bind_kind::RAY_SCENE };

				found = &set.entries [ set.count++ ];
				found->slot = each.binding;
				found->count = each.count;
				found->kind = kinds [ static_cast < int32_t > ( each.kind ) ];
				found->stages = 0;

			}

			found->stages |= stage_bits [ static_cast < int32_t > ( stages [ s ]->of ) ];

		}

	}

	bool made = true;

	for ( int32_t i = 0; i < 4; i++ ) {

		layouts [ i ] = gpu::bind_layout_make ( on, sets [ i ] );
		made = made && layouts [ i ].value != 0;

	}

	return made;

}

void tests::shade_gpu_inputs ( int32_t index, float* value ) {

	value [ 0 ] = static_cast < float > ( 6 * ( index - 64 ) + 1 ) / 16.0f;
	value [ 1 ] = static_cast < float > ( index ) * 0.125f + 0.25f;
	value [ 2 ] = static_cast < float > ( index % 7 - 3 );
	value [ 3 ] = static_cast < float > ( index ) * 1.5f;

}

void tests::shade_gpu_settings_fill ( shade_gpu_settings& into ) {

	const float rows [ 3 ] [ 4 ] = { { 1.0f, 2.0f, 3.0f, 4.0f }, { 0.5f, -1.0f, 0.25f, 2.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } };

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 4; c++ )
			into.affine [ r ] [ c ] = rows [ r ] [ c ];

	for ( int32_t c = 0; c < 4; c++ )
		for ( int32_t r = 0; r < 4; r++ )
			into.matrix [ c ] [ r ] = static_cast < float > ( c * 4 + r + 1 ) * 0.25f - 1.0f;

	into.scale = 2.5f;
	into.count = SHADE_GPU_THREADS;

}

void tests::shade_gpu_expected ( int32_t index, const shade_gpu_settings& settings, double* reals, uint32_t* wholes ) {

	float given [ 4 ] = { };

	shade_gpu_inputs ( index, given );

	double x = given [ 0 ];
	double y = given [ 1 ];
	double z = given [ 2 ];
	double w = given [ 3 ];
	double v [ 4 ] = { x, y, z, w };
	double clamped = stock::min ( stock::max ( ( x + 2.0 ) / 4.0, 0.0 ), 1.0 );
	const double weights [ 4 ] = { 0.5, -1.25, 2.0, 0.125 };
	const double columns [ 3 ] = { 3.0, 6.0, 9.0 };
	uint32_t i = static_cast < uint32_t > ( index );

	reals [ 0 ] = x + y * z - w / 3.0;
	reals [ 1 ] = x - 1.5 * stock::floor ( x / 1.5 );
	reals [ 2 ] = x - 1.5 * stock::trunc ( x / 1.5 );
	reals [ 3 ] = stock::floor ( x ) + stock::ceil ( y ) * 10.0;
	reals [ 4 ] = stock::round_even ( z + 0.5 );
	reals [ 5 ] = stock::trunc ( x ) + ( y - stock::floor ( y ) );
	reals [ 6 ] = stock::min ( x, z ) + stock::max ( y, w );
	reals [ 7 ] = stock::min ( stock::max ( x, -1.0 ), 1.0 );
	reals [ 8 ] = x + ( w - x ) * 0.25;
	reals [ 9 ] = ( x < 0.0 ? 0.0 : 1.0 ) + clamped * clamped * ( 3.0 - 2.0 * clamped );
	reals [ 10 ] = stock::sqrt ( y ) + 1.0 / stock::sqrt ( y );
	reals [ 11 ] = stock::pow ( y, 1.5 );
	reals [ 12 ] = stock::exp ( x * 0.1 ) + stock::log ( y );
	reals [ 13 ] = stock::sin ( x * 0.125 ) + stock::cos ( x * 0.125 );
	reals [ 14 ] = stock::atan2 ( x, y );
	reals [ 15 ] = x + 2.0 * y + 3.0 * z;
	reals [ 16 ] = stock::sqrt ( z * z + x * x );
	reals [ 17 ] = settings.affine [ 1 ] [ 0 ] * x + settings.affine [ 1 ] [ 1 ] * y + settings.affine [ 1 ] [ 2 ] * z + settings.affine [ 1 ] [ 3 ];
	reals [ 18 ] = 0.0;

	for ( int32_t k = 0; k < 4; k++ )
		reals [ 18 ] += settings.matrix [ k ] [ 0 ] * v [ k ] + v [ k ] * settings.matrix [ 2 ] [ k ];

	reals [ 19 ] = 28.0 - static_cast < double > ( index % 7 );

	double t = y;
	int32_t n = 0;

	while ( t < 5.0 ) {

		t *= 2.0;
		n++;

	}

	do
		t -= 1.0;
	while ( t > 3.0 );

	reals [ 20 ] = n + t;

	double whole = stock::floor ( x * 3.25 );

	reals [ 21 ] = whole + ( 0.5 + x * 3.25 - whole ) * 10.0;
	reals [ 22 ] = ( x > 0.0 ? y : z ) + ( ( x > 0.0 && y > 0.5 ) || z == 0.0 ? 100.0 : 0.0 );
	reals [ 23 ] = weights [ index % 4 ] * x;
	reals [ 24 ] = v [ index % 4 ] + v [ ( index + 1 ) % 4 ] * 2.0;
	reals [ 25 ] = 2.0 * y - 2.0 * x + ( z + 1.0 ) * 0.5 + ( w + 1.0 ) * 0.25;
	reals [ 26 ] = stock::abs ( x ) + ( x > 5.0 || y > 5.0 || z > 5.0 || w > 5.0 ? 10.0 : 0.0 ) + 100.0;
	reals [ 27 ] = stock::trunc ( x ) + stock::trunc ( stock::abs ( x ) ) * 0.5 + ( x > 1.0 ? 1.0 : 0.0 );
	reals [ 28 ] = x + 3.0 * y + ( 3.0 * x + 4.0 * y ) * 10.0;
	reals [ 29 ] = x * w - z * y;
	reals [ 30 ] = columns [ index % 3 ] + ( 5.0 + x ) * 10.0;
	reals [ 31 ] = 2.5 * x / stock::sqrt ( x * x + y * y + 1.0 );

	uint32_t hashed = i;

	hashed ^= hashed >> 16;
	hashed *= 0x7feb352du;
	hashed ^= hashed >> 15;
	hashed *= 0x846ca68bu;
	hashed ^= hashed >> 16;

	float as_float = given [ 0 ];
	float floored = static_cast < float > ( ( ( index - 64 ) % 5 + 5 ) % 5 );
	uint32_t c = ( i % 2u == 0u ? 1u : 0u ) + ( i % 3u != 0u ? 1u : 0u ) + ( i % 5u == 0u ? 1u : 0u );

	wholes [ 0 ] = i * 2654435761u;
	wholes [ 1 ] = hashed;
	wholes [ 2 ] = static_cast < uint32_t > ( stock::bit_count ( i * 12345u ) );
	wholes [ 3 ] = stock::reverse_bits_32 ( i + 1u );
	wholes [ 4 ] = static_cast < uint32_t > ( stock::bit_width ( i + 1u ) - 1 );
	wholes [ 5 ] = static_cast < uint32_t > ( stock::trailing_zeros ( i + 8u ) );
	wholes [ 6 ] = __builtin_bit_cast ( uint32_t, as_float );
	wholes [ 7 ] = static_cast < uint32_t > ( ( index - 64 ) / 5 );
	wholes [ 8 ] = static_cast < uint32_t > ( ( index - 64 ) % 5 );
	wholes [ 9 ] = ( i * 1000u ) / 7u;
	wholes [ 10 ] = ( 0x80000000u >> ( i % 32u ) ) | ( 1u << ( i % 31u ) );
	wholes [ 11 ] = static_cast < uint32_t > ( -index >> 2 );
	wholes [ 12 ] = __builtin_bit_cast ( uint32_t, floored );
	wholes [ 13 ] = ( ~i & 0xFFu ) ^ 0x0Fu;
	wholes [ 14 ] = c + ( i % 5u == 0u ? 10u : 0u ) + 300u + ( i % 2u == 0u ? 1000u : 0u ) + 2000u;
	wholes [ 15 ] = i % 64u + ( i / 64u ) * 1000u;

}

bool tests::shade_gpu_loose ( int32_t index ) {

	return index == 10 || index == 11 || index == 12 || index == 13 || index == 14 || index == 16 || index == 31;

}

void tests::shade_compute_matches_the_cpu ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "shade_compute_matches_the_cpu", report, session ) )
		return;

	gpu::device on = session.device;
	shade::result compiled;
	shade::option shift;

	shift.name = stock::text ( "SHIFT" );
	shift.type = shade::scalar::INT;
	shift.value = 3;

	bool fine = shade_gpu_compile ( shade_gpu_compute_source, "run", &shift, 1, compiled );

	for ( const shade::error& each : compiled.errors ) {

		stock::writer line;

		line.add ( "compile error: " ).number ( each.line ).letter ( ':' ).number ( each.column ).add ( " " ).add ( each.message );
		report.expect ( false, line.get ( ) );

	}

	report.expect ( fine, "the compute shader compiles to SPIR-V" );

	if ( !fine ) {

		gpu_end ( session );

		return;

	}

	const shade::reflection* stages [ 1 ] = { &compiled.reflect };
	gpu::bind_layout layouts [ 4 ];
	shade_gpu_settings settings;
	stock::list < float > inputs;
	int64_t real_bytes = static_cast < int64_t > ( SHADE_GPU_THREADS ) * SHADE_GPU_REALS * 4;
	int64_t whole_bytes = static_cast < int64_t > ( SHADE_GPU_THREADS ) * SHADE_GPU_WHOLES * 4;

	report.same ( compiled.reflect.group [ 0 ], 64, "the group size is reflected" );
	report.expect ( shade_gpu_layouts ( on, stages, 1, layouts ), "bind layouts are made from the reflection" );
	shade_gpu_settings_fill ( settings );
	inputs.resize ( SHADE_GPU_THREADS * 4 );

	for ( int32_t i = 0; i < SHADE_GPU_THREADS; i++ )
		shade_gpu_inputs ( i, inputs.data ( ) + i * 4 );

	gpu::buffer_desc uniform_desc;
	gpu::buffer_desc input_desc;
	gpu::buffer_desc real_desc;
	gpu::buffer_desc whole_desc;

	uniform_desc.size = sizeof ( shade_gpu_settings );
	uniform_desc.uses = GPU_BUFFER_UNIFORM | GPU_BUFFER_COPY_TARGET;
	input_desc.size = inputs.count ( ) * 4;
	input_desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET;
	real_desc.size = real_bytes;
	real_desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_SOURCE;
	whole_desc.size = whole_bytes;
	whole_desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_SOURCE;

	gpu::buffer uniform = gpu::buffer_make ( on, uniform_desc );
	gpu::buffer input = gpu::buffer_make ( on, input_desc );
	gpu::buffer real_buffer = gpu::buffer_make ( on, real_desc );
	gpu::buffer whole_buffer = gpu::buffer_make ( on, whole_desc );
	gpu::buffer real_back = gpu_readback_buffer ( on, real_bytes );
	gpu::buffer whole_back = gpu_readback_buffer ( on, whole_bytes );
	gpu::shader program = shade_gpu_shader ( on, compiled );
	gpu::pipeline_desc desc;
	gpu::bind_item items [ 4 ];
	int32_t item_count = 0;

	report.expect ( program.value != 0, "the driver takes the compiled words" );

	for ( const shade::resource& each : compiled.reflect.resources ) {

		gpu::bind_item& item = items [ item_count++ ];

		item.slot = each.binding;

		if ( each.name == "settings" )
			item.data = uniform;
		else if ( each.name == "inputs" )
			item.data = input;
		else if ( each.name == "reals" )
			item.data = real_buffer;
		else
			item.data = whole_buffer;

	}

	desc.compute = program;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = layouts [ 0 ];
	desc.layouts [ 1 ] = layouts [ 1 ];
	desc.name = "compiled compute";

	gpu::pipeline pipe = gpu::pipeline_make ( on, desc );
	gpu::bind_set set = gpu::bind_set_make ( on, layouts [ 1 ], items, item_count );

	report.expect ( pipe.value != 0 && set.value != 0, "a compute pipeline and its set are made" );
	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );
	bool ran = gpu::upload_to_buffer ( list, uniform, 0, &settings, sizeof ( settings ) );

	ran = ran && gpu::upload_to_buffer ( list, input, 0, inputs.data ( ), inputs.count ( ) * 4 );
	ran = ran && gpu::pipeline_set ( list, pipe ) && gpu::bind_set_use ( list, 1, set );
	ran = ran && gpu::dispatch ( list, SHADE_GPU_THREADS / 64, 1, 1 );
	ran = ran && gpu::copy_buffer ( list, real_buffer, 0, real_back, 0, real_bytes );
	ran = ran && gpu::copy_buffer ( list, whole_buffer, 0, whole_back, 0, whole_bytes );

	uint64_t ticket = gpu::commands_submit ( on, list );

	gpu::frame_end ( on );

	stock::list < float > reals;
	stock::list < uint32_t > wholes;

	reals.resize ( SHADE_GPU_THREADS * SHADE_GPU_REALS );
	wholes.resize ( SHADE_GPU_THREADS * SHADE_GPU_WHOLES );
	ran = ran && gpu::read ( on, real_back, ticket, 0, reals.data ( ), real_bytes, true );
	ran = ran && gpu::read ( on, whole_back, ticket, 0, wholes.data ( ), whole_bytes, true );
	report.expect ( ran, "the shader runs and its results come back" );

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
			double room = ( shade_gpu_loose ( k ) ? 2e-3 : 2e-5 ) * stock::max ( 1.0, stock::abs ( want_reals [ k ] ) );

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
		line.add ( "real result " ).number ( k ).add ( " matches on every thread (thread " ).number ( first_real [ k ] ).add ( " got " ).real ( reals [ first_real [ k ] * SHADE_GPU_REALS + k ] ).add ( ", wanted " ).real ( want_reals [ k ] ).letter ( ')' );
		report.same ( real_misses [ k ], 0, line.get ( ) );

	}

	for ( int32_t k = 0; ran && k < SHADE_GPU_WHOLES; k++ ) {

		stock::writer line;
		double want_reals [ SHADE_GPU_REALS ] = { };
		uint32_t want_wholes [ SHADE_GPU_WHOLES ] = { };

		shade_gpu_expected ( first_whole [ k ], settings, want_reals, want_wholes );
		line.add ( "whole result " ).number ( k ).add ( " matches on every thread (thread " ).number ( first_whole [ k ] ).add ( " got " ).natural ( wholes [ first_whole [ k ] * SHADE_GPU_WHOLES + k ] ).add ( ", wanted " ).natural ( want_wholes [ k ] ).letter ( ')' );
		report.same ( whole_misses [ k ], 0, line.get ( ) );

	}

	gpu::bind_set_destroy ( on, set );
	gpu::pipeline_destroy ( on, pipe );
	gpu::shader_destroy ( on, program );

	for ( int32_t i = 0; i < 4; i++ )
		gpu::bind_layout_destroy ( on, layouts [ i ] );

	gpu::buffer_destroy ( on, uniform );
	gpu::buffer_destroy ( on, input );
	gpu::buffer_destroy ( on, real_buffer );
	gpu::buffer_destroy ( on, whole_buffer );
	gpu::buffer_destroy ( on, real_back );
	gpu::buffer_destroy ( on, whole_back );
	gpu_end ( session );

}

void tests::shade_sprites_draw_with_compiled_shaders ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "shade_sprites_draw_with_compiled_shaders", report, session ) )
		return;

	gpu::device on = session.device;
	shade::result vertex_code;
	shade::result pixel_code;
	shade::option outlined;

	outlined.name = stock::text ( "OUTLINED" );
	outlined.type = shade::scalar::BOOL;
	outlined.value = 1;
	report.expect ( shade_gpu_compile ( shade_sprite_source, "sprite_vertex", nullptr, 0, vertex_code ), "the sprite vertex entry compiles" );
	report.expect ( shade_gpu_compile ( shade_sprite_source, "sprite_pixel", &outlined, 1, pixel_code ), "the pixel entry compiles with the outline option on" );

	if ( vertex_code.words.empty ( ) || pixel_code.words.empty ( ) ) {

		gpu_end ( session );

		return;

	}

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::bind_layout layouts [ 4 ];
	gpu::shader vertex = shade_gpu_shader ( on, vertex_code );
	gpu::shader pixel = shade_gpu_shader ( on, pixel_code );
	gpu::pipeline_desc desc;

	report.expect ( shade_gpu_layouts ( on, stages, 2, layouts ), "layouts are made from both stages" );
	report.expect ( vertex.value != 0 && pixel.value != 0, "the driver takes both stages" );
	desc.vertex = vertex;
	desc.pixel = pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = layouts [ i ];

	desc.streams [ 0 ].stride = sizeof ( sprite_point_data );
	desc.stream_count = 1;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT2, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT2, 8 };
	desc.attributes [ 2 ] = gpu::vertex_attribute { 2, 0, gpu::vertex_format::FLOAT4, 16 };
	desc.attribute_count = 3;
	desc.colors [ 0 ] = gpu::format::RGBA8_UNORM;
	desc.color_count = 1;
	desc.name = "compiled sprites";

	gpu::pipeline pipe = gpu::pipeline_make ( on, desc );
	sprite_point_data corners [ 6 ];
	const float spots [ 6 ] [ 2 ] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 1, 1 }, { 0, 1 } };

	for ( int32_t i = 0; i < 6; i++ ) {

		corners [ i ].position [ 0 ] = 16.0f + spots [ i ] [ 0 ] * 32.0f;
		corners [ i ].position [ 1 ] = 16.0f + spots [ i ] [ 1 ] * 32.0f;
		corners [ i ].uv [ 0 ] = spots [ i ] [ 0 ];
		corners [ i ].uv [ 1 ] = spots [ i ] [ 1 ];
		corners [ i ].tint [ 0 ] = 1.0f;
		corners [ i ].tint [ 1 ] = 0.5f;
		corners [ i ].tint [ 2 ] = 1.0f;
		corners [ i ].tint [ 3 ] = 1.0f;

	}

	float view [ 20 ] = { 2.0f / 64.0f, 0, 0, 0, 0, 2.0f / 64.0f, 0, 0, 0, 0, 1, 0, -1, -1, 0, 1, 0, 0, 0, 0 };
	const uint8_t atlas_pixels [ 16 ] = { 255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 0 };
	gpu::buffer_desc vertex_desc;
	gpu::buffer_desc view_desc;
	gpu::texture_desc atlas_desc;
	gpu::texture_desc target_desc;
	gpu::sampler_desc nearest;

	vertex_desc.size = sizeof ( corners );
	vertex_desc.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_COPY_TARGET;
	view_desc.size = sizeof ( view );
	view_desc.uses = GPU_BUFFER_UNIFORM | GPU_BUFFER_COPY_TARGET;
	atlas_desc.width = 2;
	atlas_desc.height = 2;
	target_desc.width = 64;
	target_desc.height = 64;
	target_desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;
	nearest.larger = gpu::filter::NEAREST;
	nearest.smaller = gpu::filter::NEAREST;
	nearest.between_mips = gpu::filter::NEAREST;
	nearest.u = gpu::address::CLAMP;
	nearest.v = gpu::address::CLAMP;

	gpu::buffer points = gpu::buffer_make ( on, vertex_desc );
	gpu::buffer view_buffer = gpu::buffer_make ( on, view_desc );
	gpu::texture atlas = gpu::texture_make ( on, atlas_desc );
	gpu::texture target = gpu::texture_make ( on, target_desc );
	gpu::sampler filter = gpu::sampler_make ( on, nearest );
	gpu::buffer readback = gpu_readback_buffer ( on, 64 * 64 * 4 );
	gpu::bind_item view_item;
	gpu::bind_item atlas_items [ 2 ];

	for ( const shade::resource& each : vertex_code.reflect.resources )
		if ( each.name == "view" )
			view_item.slot = each.binding;

	for ( const shade::resource& each : pixel_code.reflect.resources ) {

		if ( each.name == "atlas" )
			atlas_items [ 0 ].slot = each.binding;

		if ( each.name == "atlas_sampler" )
			atlas_items [ 1 ].slot = each.binding;

	}

	view_item.data = view_buffer;
	atlas_items [ 0 ].picture = gpu::texture_view ( on, atlas );
	atlas_items [ 1 ].filter = filter;

	gpu::bind_set view_set = gpu::bind_set_make ( on, layouts [ 0 ], &view_item, 1 );
	gpu::bind_set atlas_set = gpu::bind_set_make ( on, layouts [ 2 ], atlas_items, 2 );

	report.expect ( pipe.value != 0 && view_set.value != 0 && atlas_set.value != 0, "the pipeline and both sets are made" );
	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );
	gpu::pass_desc pass;
	gpu::texture_copy region;
	bool drawn = gpu::upload_to_buffer ( list, points, 0, corners, sizeof ( corners ) );

	drawn = drawn && gpu::upload_to_buffer ( list, view_buffer, 0, view, sizeof ( view ) );
	drawn = drawn && gpu::upload_to_texture ( list, atlas, 0, 0, atlas_pixels, 8 );
	pass.colors [ 0 ].target = gpu::texture_view ( on, target );
	pass.colors [ 0 ].clear.real [ 2 ] = 0.25f;
	pass.colors [ 0 ].clear.real [ 3 ] = 1.0f;
	pass.color_count = 1;
	pass.width = 64;
	pass.height = 64;
	region.width = 64;
	region.height = 64;
	drawn = drawn && gpu::pass_begin ( list, pass ) && gpu::pipeline_set ( list, pipe );
	drawn = drawn && gpu::bind_set_use ( list, 0, view_set ) && gpu::bind_set_use ( list, 2, atlas_set );
	drawn = drawn && gpu::vertices_set ( list, 0, points, 0 ) && gpu::draw ( list, 6 );
	gpu::pass_end ( list );
	drawn = drawn && gpu::copy_to_buffer ( list, target, readback, region );

	uint64_t ticket = gpu::commands_submit ( on, list );

	gpu::frame_end ( on );

	stock::list < uint8_t > pixels;

	pixels.resize ( 64 * 64 * 4 );
	drawn = drawn && gpu::read ( on, readback, ticket, 0, pixels.data ( ), 64 * 64 * 4, true );
	report.expect ( drawn, "the sprites are drawn and read back" );

	int32_t wrong = 0;
	int32_t first_wrong = -1;

	for ( int32_t row = 0; drawn && row < 64; row++ ) {

		for ( int32_t column = 0; column < 64; column++ ) {

			double world_x = column + 0.5;
			double world_y = 64.0 - ( row + 0.5 );
			uint8_t wanted [ 4 ] = { 0, 0, 64, 255 };

			if ( world_x > 16.0 && world_x < 48.0 && world_y > 16.0 && world_y < 48.0 ) {

				int32_t texel_x = ( world_x - 16.0 ) / 32.0 < 0.5 ? 0 : 1;
				int32_t texel_y = ( world_y - 16.0 ) / 32.0 < 0.5 ? 0 : 1;
				const uint8_t* texel = atlas_pixels + ( texel_y * 2 + texel_x ) * 4;

				if ( texel [ 3 ] != 0 ) {

					wanted [ 0 ] = texel [ 0 ];
					wanted [ 1 ] = static_cast < uint8_t > ( texel [ 1 ] == 255 ? 128 : 0 );
					wanted [ 2 ] = texel [ 2 ];
					wanted [ 3 ] = texel [ 3 ];

				}

			}

			const uint8_t* got = pixels.data ( ) + ( row * 64 + column ) * 4;
			bool close = true;

			for ( int32_t c = 0; c < 4; c++ )
				close = close && stock::abs ( static_cast < int32_t > ( got [ c ] ) - wanted [ c ] ) <= 1;

			if ( !close && wrong++ == 0 )
				first_wrong = row * 64 + column;

		}

	}

	stock::writer line;

	line.add ( "every pixel shows the atlas times the tint, with the clear alpha texel discarded (first wrong at " ).number ( first_wrong ).letter ( ')' );
	report.same ( wrong, 0, line.get ( ) );
	gpu::bind_set_destroy ( on, view_set );
	gpu::bind_set_destroy ( on, atlas_set );
	gpu::pipeline_destroy ( on, pipe );
	gpu::shader_destroy ( on, vertex );
	gpu::shader_destroy ( on, pixel );

	for ( int32_t i = 0; i < 4; i++ )
		gpu::bind_layout_destroy ( on, layouts [ i ] );

	gpu::buffer_destroy ( on, points );
	gpu::buffer_destroy ( on, view_buffer );
	gpu::buffer_destroy ( on, readback );
	gpu::texture_destroy ( on, atlas );
	gpu::texture_destroy ( on, target );
	gpu::sampler_destroy ( on, filter );
	gpu_end ( session );

}

void tests::shade_probe_matches_the_processor ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "shade_probe_matches_the_processor", report, session ) )
		return;

	gpu::device on = session.device;
	shade::result pixel_code;
	shade::result vertex_codes [ 2 ];
	shade::option quads [ 2 ];

	for ( int32_t q = 0; q < 2; q++ ) {

		quads [ q ].name = stock::text ( "QUAD" );
		quads [ q ].value = q;
		report.expect ( shade_gpu_compile ( processor_probe_source, "cover", &quads [ q ], 1, vertex_codes [ q ] ), "the covering vertex entry compiles" );

	}

	report.expect ( shade_gpu_compile ( processor_probe_source, "probe", nullptr, 0, pixel_code ), "the probe entry compiles" );

	shade::processor_module module;
	shade::processor_bindings reference_bound;
	shade::processor_run run;
	stock::text why;

	processor_probe_bindings ( pixel_code.reflect, reference_bound );

	if ( !report.expect ( shade::processor_load ( pixel_code.words.data ( ), pixel_code.words.count ( ), module, why ) && shade::processor_prepare ( run, module, reference_bound ), "the reference takes the probe" ) ) {

		gpu_end ( session );

		return;

	}

	const shade::reflection* stages [ 2 ] = { &vertex_codes [ 0 ].reflect, &pixel_code.reflect };
	gpu::bind_layout layouts [ 4 ];
	gpu::shader pixel = shade_gpu_shader ( on, pixel_code );
	gpu::shader vertices [ 2 ] = { shade_gpu_shader ( on, vertex_codes [ 0 ] ), shade_gpu_shader ( on, vertex_codes [ 1 ] ) };
	gpu::pipeline pipes [ 2 ];

	report.expect ( shade_gpu_layouts ( on, stages, 2, layouts ), "layouts are made" );

	for ( int32_t q = 0; q < 2; q++ ) {

		gpu::pipeline_desc desc;

		desc.vertex = vertices [ q ];
		desc.pixel = pixel;
		desc.layout_count = 3;

		for ( int32_t i = 0; i < 3; i++ )
			desc.layouts [ i ] = layouts [ i ];

		for ( int32_t t = 0; t < 5; t++ )
			desc.colors [ t ] = gpu::format::RGBA32_FLOAT;

		desc.color_count = 5;
		desc.name = "probe";
		pipes [ q ] = gpu::pipeline_make ( on, desc );

	}

	gpu::texture_desc picture_desc;
	gpu::texture_desc shadow_desc;
	gpu::texture_desc target_desc;
	gpu::sampler_desc smooth_desc;
	gpu::sampler_desc compare_desc;

	picture_desc.pixels = gpu::format::RGBA32_FLOAT;
	picture_desc.width = 4;
	picture_desc.height = 4;
	picture_desc.mips = 3;
	shadow_desc.pixels = gpu::format::D32_FLOAT;
	shadow_desc.width = 2;
	shadow_desc.height = 2;
	target_desc.pixels = gpu::format::RGBA32_FLOAT;
	target_desc.width = 2;
	target_desc.height = 2;
	target_desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;
	smooth_desc.u = gpu::address::CLAMP;
	smooth_desc.v = gpu::address::CLAMP;
	compare_desc.u = gpu::address::CLAMP;
	compare_desc.v = gpu::address::CLAMP;
	compare_desc.comparing = true;
	compare_desc.compare_with = gpu::compare::LESS;

	gpu::texture picture = gpu::texture_make ( on, picture_desc );
	gpu::texture shadow = gpu::texture_make ( on, shadow_desc );
	gpu::sampler smooth = gpu::sampler_make ( on, smooth_desc );
	gpu::sampler shadow_test = gpu::sampler_make ( on, compare_desc );
	gpu::texture targets [ 5 ];
	gpu::buffer readback = gpu_readback_buffer ( on, 5 * 64 );
	gpu::bind_item items [ 4 ];
	const char* names [ 4 ] = { "picture", "smooth", "shadow", "shadow_test" };

	for ( int32_t t = 0; t < 5; t++ )
		targets [ t ] = gpu::texture_make ( on, target_desc );

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t set = 0;

		processor_binding_of ( pixel_code.reflect, names [ i ], set, items [ i ].slot );

	}

	items [ 0 ].picture = gpu::texture_view ( on, picture );
	items [ 1 ].filter = smooth;
	items [ 2 ].picture = gpu::texture_view ( on, shadow );
	items [ 3 ].filter = shadow_test;

	gpu::bind_set material = gpu::bind_set_make ( on, layouts [ 2 ], items, 4 );

	report.expect ( pipes [ 0 ].value != 0 && pipes [ 1 ].value != 0 && picture.value != 0 && shadow.value != 0 && material.value != 0, "pipelines, textures and the material set are made" );

	float mips [ 3 ] [ 64 ] = { };
	const float depths [ 4 ] = { 0.2f, 0.8f, 0.6f, 0.4f };

	for ( int32_t mip = 0; mip < 3; mip++ )
		for ( int32_t y = 0; y < ( 4 >> mip ); y++ )
			for ( int32_t x = 0; x < ( 4 >> mip ); x++ )
				processor_probe_value ( x, y, mip, mips [ mip ] + ( y * ( 4 >> mip ) + x ) * 4 );

	int32_t worst_probe = -1;
	float worst = 0.0f;

	for ( int32_t q = 0; q < 2; q++ ) {

		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );
		gpu::pass_desc pass;
		bool drawn = true;

		if ( q == 0 ) {

			for ( int32_t mip = 0; mip < 3; mip++ )
				drawn = drawn && gpu::upload_to_texture ( list, picture, mip, 0, mips [ mip ], ( 4 >> mip ) * 16 );

			drawn = drawn && gpu::upload_to_texture ( list, shadow, 0, 0, depths, 8 );

		}

		for ( int32_t t = 0; t < 5; t++ )
			pass.colors [ t ].target = gpu::texture_view ( on, targets [ t ] );

		pass.color_count = 5;
		pass.width = 2;
		pass.height = 2;
		drawn = drawn && gpu::pass_begin ( list, pass ) && gpu::pipeline_set ( list, pipes [ q ] ) && gpu::bind_set_use ( list, 2, material ) && gpu::draw ( list, 3 );
		gpu::pass_end ( list );

		for ( int32_t t = 0; t < 5; t++ ) {

			gpu::texture_copy region;

			region.buffer_offset = t * 64;
			region.width = 2;
			region.height = 2;
			drawn = drawn && gpu::copy_to_buffer ( list, targets [ t ], readback, region );

		}

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );

		float seen [ 5 ] [ 16 ] = { };

		drawn = drawn && gpu::read ( on, readback, ticket, 0, seen, sizeof ( seen ), true );
		report.expect ( drawn, "the probe quad is drawn and read back" );

		shade::processor_stage_values lanes [ 4 ];

		report.expect ( processor_probe_quad ( run, q, lanes ), "the reference runs the same quad" );

		for ( int32_t probe = 0; drawn && probe < 5; probe++ ) {

			for ( int32_t lane = 0; lane < 4; lane++ ) {

				for ( int32_t c = 0; c < 4; c++ ) {

					float gpu_value = seen [ probe ] [ lane * 4 + c ];
					float reference = __builtin_bit_cast ( float, lanes [ lane ].locations [ probe ] [ c ] );
					float miss = stock::abs ( gpu_value - reference );

					if ( !( miss <= worst ) ) {

						worst = miss;
						worst_probe = probe;

					}

				}

			}

		}

	}

	stock::writer line;

	line.add ( "every probe matches the hardware within 1/512 (worst " ).real ( worst ).add ( " in probe " ).number ( worst_probe ).letter ( ')' );
	report.expect ( worst <= 1.0f / 512.0f, line.get ( ) );

	gpu::bind_set_destroy ( on, material );

	for ( int32_t q = 0; q < 2; q++ ) {

		gpu::pipeline_destroy ( on, pipes [ q ] );
		gpu::shader_destroy ( on, vertices [ q ] );

	}

	gpu::shader_destroy ( on, pixel );

	for ( int32_t i = 0; i < 4; i++ )
		gpu::bind_layout_destroy ( on, layouts [ i ] );

	for ( int32_t t = 0; t < 5; t++ )
		gpu::texture_destroy ( on, targets [ t ] );

	gpu::texture_destroy ( on, picture );
	gpu::texture_destroy ( on, shadow );
	gpu::sampler_destroy ( on, smooth );
	gpu::sampler_destroy ( on, shadow_test );
	gpu::buffer_destroy ( on, readback );
	gpu_end ( session );

}

void tests::shade_gpu_tests ( suite& into ) {

	into.add ( "shade_compute_matches_the_cpu", shade_compute_matches_the_cpu );
	into.add ( "shade_sprites_draw_with_compiled_shaders", shade_sprites_draw_with_compiled_shaders );
	into.add ( "shade_probe_matches_the_processor", shade_probe_matches_the_processor );

}