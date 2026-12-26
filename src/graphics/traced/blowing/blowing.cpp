#include "graphics/traced/blowing/blowing.h"
#include "graphics/instances/instances.h"
#include "graphics/shaders/shaders.h"
#include "graphics/wind/wind.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::blowing_source =
	"[draw] uniform mesh_material {\n"
	"\tfloat4 wind_bend;\n"
	"\tfloat4 wind_phase;\n"
	"\tfloat4 across;\n"
	"\tfloat4 up;\n"
	"\tfloat4 forward;\n"
	"\tfloat4 place;\n"
	"\tuint4 from;\n"
	"}\n"
	"\n"
	"[pass] rw_buffer < uint2 > blow_points;\n"
	"\n"
	"float2 wind_added ( float3 foot ) {\n"
	"\treturn mesh_material.place.zw;\n"
	"}\n"
	"\n";

bool graphics::blowing_begin ( blowing_state& state, gpu::device on, stock::text& problem ) {

	shade::result code;
	gpu::pipeline_desc desc;
	stock::text source = stock::writer ( ).add ( blowing_source ).add ( wind_source ).add (
		"compute ( 64, 1, 1 ) void blow_run ( uint3 thread : thread_id ) {\n"
		"\tif ( thread.x >= mesh_material.from.y )\n"
		"\t\treturn;\n"
		"\tuint at = mesh_material.from.x + thread.x * 7u;\n"
		"\tfloat4 first = as_float ( uint4 ( blow_points [ at ], blow_points [ at + 1u ] ) );\n"
		"\tfloat2 second = as_float ( blow_points [ at + 2u ] );\n"
		"\tfloat3 across = mesh_material.across.xyz;\n"
		"\tfloat3 up = mesh_material.up.xyz;\n"
		"\tfloat3 forward = mesh_material.forward.xyz;\n"
		"\tfloat3 facing = across * first.w + up * second.x + forward * second.y;\n"
		"\tfloat3 moved = wind_moved ( float3 ( 0.0 ), first.xyz, facing, float3 ( 0.0, mesh_material.forward.w, 0.0 ), float2 ( mesh_material.across.w, mesh_material.up.w ), mesh_material.place.xy );\n"
		"\tfirst.xyz += float3 ( dot ( across, moved ), dot ( up, moved ), dot ( forward, moved ) );\n"
		"\tblow_points [ at ] = as_uint ( first.xy );\n"
		"\tblow_points [ at + 1u ] = as_uint ( first.zw );\n"
		"}\n" ).take ( );

	state.on = on;

	if ( !shaders_compile ( source.get ( ), "blow_run", code, problem ) )
		return false;

	const shade::reflection* stages [ 1 ] = { &code.reflect };

	state.code = shaders_make ( on, code );

	if ( !state.code.value || !shaders_layouts ( on, stages, 1, state.layouts ) )
		return false;

	state.binding = shaders_binding ( code.reflect, "blow_points" );
	desc.compute = state.code;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = state.layouts [ 0 ];
	desc.layouts [ 1 ] = state.layouts [ 1 ];
	desc.draw_data_size = BLOWING_BYTES;
	desc.name = "points in the wind";
	state.pipeline = gpu::pipeline_make ( on, desc );

	return state.pipeline.value != 0;

}

void graphics::blowing_end ( blowing_state& state ) {

	gpu::pipeline_destroy ( state.on, state.pipeline );
	gpu::shader_destroy ( state.on, state.code );

	for ( gpu::bind_layout one : state.layouts )
		gpu::bind_layout_destroy ( state.on, one );

	state = blowing_state ( );

}

bool graphics::blowing_fill ( const wind_state& wind, float sway, float flutter, const mesh_instance& made, double height, blowing_knobs& out ) {

	const float* model = made.model;
	stock::vector3 across = { model [ 0 ], model [ 1 ], model [ 2 ] };
	stock::vector3 up = { model [ 4 ], model [ 5 ], model [ 6 ] };
	stock::vector3 forward = { model [ 8 ], model [ 9 ], model [ 10 ] };
	const stock::vector3 sides [ 3 ] = { stock::cross ( up, forward ), stock::cross ( forward, across ), stock::cross ( across, up ) };
	float volume = stock::dot ( across, sides [ 0 ] );
	wind_values values;

	if ( stock::abs ( volume ) < 0.000000000001f )
		return false;

	wind_values_of ( wind, sway, flutter, values );
	stock::bytes_copy ( out.bend, values.bend, 16 );
	stock::bytes_copy ( out.phase, values.phase, 16 );

	for ( int32_t r = 0; r < 3; r++ ) {

		out.back [ r * 4 ] = sides [ r ].x / volume;
		out.back [ r * 4 + 1 ] = sides [ r ].y / volume;
		out.back [ r * 4 + 2 ] = sides [ r ].z / volume;

	}

	out.back [ 3 ] = model [ 3 ];
	out.back [ 7 ] = model [ 7 ];
	out.back [ 11 ] = stock::length ( up );
	out.place [ 0 ] = model [ 11 ];
	out.place [ 1 ] = model [ 15 ];

	const double foot [ 3 ] = { static_cast < double > ( model [ 11 ] ), height + static_cast < double > ( model [ 13 ] + model [ 5 ] * model [ 3 ] ), static_cast < double > ( model [ 15 ] ) };

	wind_near_at ( wind, foot, out.place + 2 );

	return true;

}

bool graphics::blowing_run ( blowing_state& state, gpu::commands list, gpu::buffer points, int64_t first_pair, int64_t count, blowing_knobs knobs ) {

	const gpu::buffer_desc* about = gpu::buffer_about ( state.on, points );
	gpu::bind_item item;

	if ( !about )
		return false;

	knobs.from [ 0 ] = static_cast < uint32_t > ( first_pair );
	knobs.from [ 1 ] = static_cast < uint32_t > ( count );
	item.slot = state.binding;
	item.data = points;
	item.size = about->size;

	gpu::bind_set set = gpu::bind_set_make ( state.on, state.layouts [ 1 ], &item, 1 );
	bool fine = set.value && gpu::pipeline_set ( list, state.pipeline ) && gpu::draw_data ( list, &knobs, BLOWING_BYTES ) && gpu::bind_set_use ( list, 1, set ) && gpu::dispatch ( list, static_cast < int32_t > ( ( count + BLOWING_GROUP - 1 ) / BLOWING_GROUP ), 1, 1 );

	gpu::bind_set_destroy ( state.on, set );

	return fine;

}