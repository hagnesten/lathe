#include "graphics/eclipsing/outlines/outlines.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"

constinit const char* const graphics::outlines_source =
	"struct outline_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat4 color;\n"
	"}\n"
	"\n"
	"[draw] uniform outline_knobs {\n"
	"\tfloat4 small;\n"
	"\tfloat4 behind;\n"
	"}\n"
	"\n"
	"[pass] buffer < float4 > outline_rows;\n"
	"[pass] buffer < uint2 > outline_order;\n"
	"[pass] buffer < uint4 > outline_about;\n"
	"[pass] buffer < float4 > outline_look;\n"
	"[pass] buffer < uint > outline_marks;\n"
	"\n"
	"vertex outline_to_pixel outline_vertex ( uint point : vertex_index, uint thing : instance_index ) {\n"
	"\toutline_to_pixel out;\n"
	"\tuint reason = outline_marks [ thing ] >> 8u;\n"
	"\tout.position = float4 ( 0.0, 0.0, -1.0, 1.0 );\n"
	"\tout.color = reason == 3u ? outline_knobs.small : outline_knobs.behind;\n"
	"\tif ( reason < 3u )\n"
	"\t\treturn out;\n"
	"\tuint2 one = outline_order [ thing ];\n"
	"\tuint family = ( one.y & 0x7fffffffu ) * 6u;\n"
	"\tuint row = one.x * 7u;\n"
	"\tfloat3 least = as_float ( outline_about [ family + 4u ].xyz );\n"
	"\tfloat3 most = as_float ( outline_about [ family + 5u ].xyz );\n"
	"\tuint edge = point / 2u;\n"
	"\tuint along = edge / 4u;\n"
	"\tuint far = point & 1u;\n"
	"\tuint3 side = uint3 ( edge & 1u, ( edge >> 1u ) & 1u, far );\n"
	"\tuint3 corner = along == 0u ? side.zxy : ( along == 1u ? side.xzy : side.xyz );\n"
	"\tfloat3 share = lerp ( least, most, float3 ( corner ) );\n"
	"\tfloat3 rest = outline_rows [ row + 4u ].xyz + outline_look [ 12 ].xyz;\n"
	"\tfloat3 at = ( outline_rows [ row + 3u ].xyz - outline_look [ 11 ].xyz ) + rest;\n"
	"\tat += outline_rows [ row ].xyz * share.x + outline_rows [ row + 1u ].xyz * share.y + outline_rows [ row + 2u ].xyz * share.z;\n"
	"\tout.position = outline_look [ 0 ] * at.x + outline_look [ 1 ] * at.y + outline_look [ 2 ] * at.z + outline_look [ 3 ];\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 outline_pixel ( outline_to_pixel from ) {\n"
	"\treturn from.color;\n"
	"}\n";

bool graphics::outlines_begin ( outline_state& state, const mesh_drawer& drawer ) {

	const char* const names [ OUTLINES_SLOTS ] = { "outline_rows", "outline_order", "outline_about", "outline_look", "outline_marks" };
	shade::result codes [ 2 ];
	gpu::pipeline_desc desc;

	state.begun = true;
	state.on = drawer.on;

	if ( !shaders_compile ( outlines_source, "outline_vertex", codes [ 0 ], state.problem ) || !shaders_compile ( outlines_source, "outline_pixel", codes [ 1 ], state.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &codes [ 0 ].reflect, &codes [ 1 ].reflect };

	state.vertex = shaders_make ( state.on, codes [ 0 ] );
	state.pixel = shaders_make ( state.on, codes [ 1 ] );

	for ( int32_t i = 0; i < OUTLINES_SLOTS; i++ )
		state.slots [ i ] = shaders_binding ( codes [ 0 ].reflect, names [ i ] );

	if ( !shaders_layouts ( state.on, stages, 2, state.layouts ) || !state.vertex.value || !state.pixel.value ) {

		state.problem = stock::text ( "the shaders that outline hidden things could not be made" );

		return false;

	}

	desc.vertex = state.vertex;
	desc.pixel = state.pixel;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = state.layouts [ 0 ];
	desc.layouts [ 1 ] = state.layouts [ 1 ];
	desc.draw_data_size = OUTLINES_KNOBS;
	desc.shape = gpu::topology::LINES;
	desc.colors [ 0 ] = drawer.lines.desc.colors [ 0 ];
	desc.blends [ 0 ] = gpu::blend_alpha ( );
	desc.color_count = 1;
	desc.depth = drawer.lines.desc.depth;
	desc.depth_test = false;
	desc.depth_write = false;
	desc.name = "outlines of hidden things";
	state.lines.desc = desc;

	return true;

}

void graphics::outlines_end ( outline_state& state ) {

	if ( gpu::device_valid ( state.on ) ) {

		sampling_drop ( state.on, state.lines );
		gpu::shader_destroy ( state.on, state.vertex );
		gpu::shader_destroy ( state.on, state.pixel );

		for ( gpu::bind_layout one : state.layouts )
			gpu::bind_layout_destroy ( state.on, one );

	}

	state = outline_state ( );

}

bool graphics::outlines_one ( outline_state& state, gpu::commands list, const sift_view& from, gpu::buffer knobs, int32_t samples ) {

	if ( from.rows == 0 )
		return true;

	const float colors [ OUTLINES_KNOBS / 4 ] = { 0.05f, 0.3f, 1.0f, 0.8f, 1.0f, 0.12f, 0.03f, 0.8f };
	const eclipse_bound bound [ OUTLINES_SLOTS ] = { from.table->rows_from, from.table->order_from, from.table->about_from, { knobs, from.knobs_at, sizeof ( sift_knobs ) }, { from.marks } };
	gpu::bind_item items [ OUTLINES_SLOTS ];

	for ( int32_t i = 0; i < OUTLINES_SLOTS; i++ ) {

		const gpu::buffer_desc* about = gpu::buffer_about ( state.on, bound [ i ].data );

		if ( !about )
			return false;

		items [ i ].slot = state.slots [ i ];
		items [ i ].data = bound [ i ].data;
		items [ i ].offset = bound [ i ].offset;
		items [ i ].size = bound [ i ].size > 0 ? bound [ i ].size : about->size - bound [ i ].offset;

	}

	gpu::bind_set set = gpu::bind_set_make ( state.on, state.layouts [ 1 ], items, OUTLINES_SLOTS );
	bool fine = set.value && gpu::pipeline_set ( list, sampling_take ( state.on, state.lines, samples ) ) && gpu::draw_data ( list, colors, OUTLINES_KNOBS ) && gpu::bind_set_use ( list, 1, set ) && gpu::draw ( list, OUTLINES_POINTS, from.rows );

	gpu::bind_set_destroy ( state.on, set );

	return fine;

}

bool graphics::outlines_draw ( outline_state& state, const mesh_drawer& drawer, gpu::commands list, const eclipse_view& from, int32_t samples ) {

	if ( !from.ready || ( !state.begun && !outlines_begin ( state, drawer ) ) || !state.problem.empty ( ) )
		return true;

	gpu::buffer knobs = drawer.eclipse.sifts.knobs.buffer;

	return outlines_one ( state, list, from.still, knobs, samples ) && outlines_one ( state, list, from.moving, knobs, samples );

}