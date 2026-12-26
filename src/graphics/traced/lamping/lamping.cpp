#include "graphics/traced/lamping/lamping.h"
#include "gpu/device/device.h"
#include "graphics/facings/facings.h"
#include "graphics/lamps/lamps.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::lamping_one_source =
	"[pass] texture2d met_gloss;\n"
	"[pass] image2d < rgba32ui > met_hits;\n"
	"[pass] buffer < float4 > lamped_rows;\n"
	"[pass] image2d < rgba16f > lamped_open;\n"
	"\n"
	"float lamped_size ( float round, float gap ) {\n"
	"\treturn round / sqrt ( max ( 1.0 - round * round / max ( gap * gap, 0.000001 ), 0.04 ) );\n"
	"}\n"
	"\n"
	"float2 lamped_one ( uint at, float3 start, float3 flat, float2 chance ) {\n"
	"\tfloat4 place = lamped_rows [ at ];\n"
	"\tfloat4 aim = lamped_rows [ at + 1u ];\n"
	"\tfloat4 side = lamped_rows [ at + 2u ];\n"
	"\tfloat4 made = lamped_rows [ at + 3u ];\n"
	"\tfloat2 clear = float2 ( 1.0, -0.5 );\n"
	"\tfloat3 to_lamp = place.xyz - start;\n"
	"\tfloat gap = length ( to_lamp );\n"
	"\tif ( made.w < 0.5 || gap >= place.w || gap < 0.0001 )\n"
	"\t\treturn clear;\n"
	"\tfloat3 l = to_lamp / gap;\n"
	"\tif ( -dot ( l, aim.xyz ) <= aim.w )\n"
	"\t\treturn clear;\n"
	"\tfloat3 wide = side.xyz * side.w;\n"
	"\tfloat3 high = cross ( side.xyz, aim.xyz ) * made.z;\n"
	"\tif ( made.x < 0.5 ) {\n"
	"\t\twide = facing_across ( l ) * lamped_size ( made.y, gap );\n"
	"\t\thigh = cross ( l, wide );\n"
	"\t} else if ( made.x > 2.5 ) {\n"
	"\t\tfloat3 level = cross ( side.xyz, l );\n"
	"\t\tfloat sine = max ( length ( level ), 0.0001 );\n"
	"\t\thigh = level * ( lamped_size ( made.z, gap * sine ) / sine );\n"
	"\t}\n"
	"\tfloat2 on = chance * 2.0 - 1.0;\n"
	"\tif ( made.x < 0.5 || ( made.x > 1.5 && made.x < 2.5 ) )\n"
	"\t\ton = float2 ( cos ( chance.x * 6.2831853 ), sin ( chance.x * 6.2831853 ) ) * sqrt ( chance.y );\n"
	"\tfloat3 off = wide * on.x + high * on.y;\n"
	"\tfloat3 toward = to_lamp + off;\n"
	"\tif ( dot ( toward, flat ) <= 0.0 )\n"
	"\t\ttoward = to_lamp - off;\n"
	"\tfloat far = length ( toward );\n"
	"\tif ( dot ( toward, flat ) <= 0.0 || far <= 0.05 )\n"
	"\t\treturn clear;\n"
	"\tuint4 hit = met_meet ( start, 0.0, toward / far, far - 0.05 );\n"
	"\tif ( hit.y == 4294967295u )\n"
	"\t\treturn clear;\n"
	"\tfloat met = as_float ( hit.x );\n"
	"\treturn float2 ( 0.0, 2.0 * sqrt ( length ( wide ) * length ( high ) ) * met / max ( far - met, 0.01 ) );\n"
	"}\n"
	"\n";

constinit const char* const graphics::lamping_source =
	"compute ( 8, 8, 1 ) void lamped_trace ( uint3 thread : thread_id ) {\n"
	"\tfloat4 size = met_knobs.size;\n"
	"\tif ( float ( thread.x ) >= size.x || float ( thread.y ) >= size.y )\n"
	"\t\treturn;\n"
	"\tint2 at = int2 ( thread.xy );\n"
	"\tint2 full = min ( at * int ( met_knobs.row.x ), int2 ( met_knobs.row.yz ) - 1 );\n"
	"\tfloat depth = load ( met_deep, full, 0 ).r;\n"
	"\tif ( depth <= 0.0 || load ( met_gloss, full, 0 ).w < 0.5 ) {\n"
	"\t\tstore ( met_hits, at, uint4 ( 0u, 4294967294u, 0u, 0u ) );\n"
	"\t\tstore ( lamped_open, at, float4 ( 0.0 ) );\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tuint turn = uint ( met_knobs.view.w );\n"
	"\tfloat3 flat = facing_flat ( load ( met_facing, full, 0 ).xyz );\n"
	"\tfloat3 look = met_looked ( full, depth, flat, met_even ( thread.yx + 977u, turn ) );\n"
	"\tfloat3 start = met_knobs.eye.xyz + look + flat * ( 0.0005 + length ( look ) * size.w );\n"
	"\tfloat2 first = lamped_one ( 0u, start, flat, met_chance ( thread.xy, turn ) );\n"
	"\tfloat2 second = lamped_one ( 4u, start, flat, met_chance ( thread.xy + uint2 ( 3571u, 811u ), turn ) );\n"
	"\tfloat2 third = lamped_one ( 8u, start, flat, met_chance ( thread.xy + uint2 ( 1223u, 6007u ), turn ) );\n"
	"\tuint met = first.x * second.x * third.x < 0.5 ? 0u : 4294967295u;\n"
	"\tstore ( met_hits, at, uint4 ( as_uint ( first.y ), met, as_uint ( second.y ), as_uint ( third.y ) ) );\n"
	"\tstore ( lamped_open, at, float4 ( first.x, second.x, third.x, 1.0 ) );\n"
	"}\n";

bool graphics::lamping_program ( lamping_drawer& drawer, gpu::device on, bool own, const char* source, const char* entry, const char* name ) {

	const char* names [ LAMPING_ITEMS ] = { "met_scene", "met_deep", "met_facing", "met_gloss", "met_hits", "lamped_open", "lamped_rows" };
	shade::result code;
	gpu::pipeline_desc desc;
	stock::text whole = stock::writer ( ).add ( facings_source ).add ( walking_source ( own ) ).add ( meeting_rays_source ).add ( lamping_one_source ).add ( source ).take ( );

	drawer.on = on;
	drawer.memory.name = name;
	drawer.memory.uses = GPU_BUFFER_STORAGE;
	drawer.memory.alignment = stock::max < int64_t > ( gpu::device_limits ( on ).storage_offset_alignment, 16 );

	if ( !shaders_compile ( whole.get ( ), entry, code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 1 ] = { &code.reflect };

	drawer.trace = shaders_make ( on, code );

	bool fine = shaders_layouts ( on, stages, 1, drawer.layouts );

	for ( int32_t i = 0; i < LAMPING_ITEMS; i++ )
		drawer.bindings [ i ] = shaders_binding ( code.reflect, names [ i ] );

	desc.compute = drawer.trace;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = drawer.layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.layouts [ 1 ];
	desc.draw_data_size = sizeof ( meeting_knobs );
	desc.name = name;
	drawer.pipeline = gpu::pipeline_make ( on, desc );
	fine = fine && drawer.pipeline.value;

	if ( !fine )
		drawer.problem = stock::text ( "the pipeline that sends rays to lamps could not be made" );

	return fine;

}

bool graphics::lamping_begin ( lamping_drawer& drawer, gpu::device on, bool own ) {

	return lamping_program ( drawer, on, own, lamping_source, "lamped_trace", "lamp rays" );

}

void graphics::lamping_end ( lamping_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::shader_destroy ( drawer.on, drawer.trace );
	instances_drop ( drawer.on, drawer.memory );

	for ( gpu::bind_layout one : drawer.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	drawer = lamping_drawer ( );

}

bool graphics::lamping_make ( lamping_drawer& drawer, int32_t width, int32_t height, meeting_picture& out ) {

	gpu::texture_desc desc;

	desc.width = width;
	desc.height = height;
	desc.uses = GPU_TEXTURE_STORAGE | GPU_TEXTURE_SAMPLED;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.name = "lamps in reach";
	out.light = gpu::texture_make ( drawer.on, desc );
	desc.pixels = gpu::format::RGBA32_UINT;
	desc.name = "lamps in the way";
	out.hits = gpu::texture_make ( drawer.on, desc );
	out.width = width;
	out.height = height;
	out.step = 1;

	return out.light.value && out.hits.value;

}

bool graphics::lamping_seen ( const float* view_projection, const mesh_lamp& lamp ) {

	for ( int32_t axis = 0; axis < 2; axis++ ) {

		float planes [ 10 ];

		lamps_plane ( view_projection, axis, -1.0f, planes );
		lamps_plane ( view_projection, axis, 1.0f, planes + 5 );

		if ( !lamps_beside ( planes, lamp.position, lamp.range ) )
			return false;

	}

	return true;

}

float graphics::lamping_away ( const mesh_lamp& lamp, const float* eye ) {

	float away = 0.0f;

	for ( int32_t c = 0; c < 3; c++ )
		away += ( lamp.position [ c ] - eye [ c ] ) * ( lamp.position [ c ] - eye [ c ] );

	return stock::sqrt ( away );

}

void graphics::lamping_choose ( const mesh_light& light, const float* view_projection, const float* eye, lamping_choice& choice ) {

	lamping_choice made;
	int32_t picked [ LAMPING_MOST ];
	bool placed [ LAMPING_MOST ] = { };
	float weights [ LAMPING_MOST ];
	bool sunned = light.sun_traced && light.sun_shadows;

	made.casters = light.sun_casters;

	for ( int32_t i = 0; i < light.lamps.count ( ); i++ ) {

		const mesh_lamp& lamp = light.lamps [ i ];

		if ( !lamp.traced || !lamp.shadows || !lamping_seen ( view_projection, lamp ) )
			continue;

		float weight = lamping_away ( lamp, eye ) - lamp.range;
		int32_t at = made.count;

		while ( at > 0 && weight < weights [ at - 1 ] )
			at--;

		if ( at >= LAMPING_MOST )
			continue;

		for ( int32_t k = stock::min ( made.count, LAMPING_MOST - 1 ); k > at; k-- ) {

			picked [ k ] = picked [ k - 1 ];
			weights [ k ] = weights [ k - 1 ];

		}

		picked [ at ] = i;
		weights [ at ] = weight;
		made.count = stock::min ( made.count + 1, LAMPING_MOST );

	}

	if ( !sunned && made.count > 0 )
		made.casters = light.lamps [ picked [ 0 ] ].casters;

	int32_t kept = 0;

	for ( int32_t k = 0; k < made.count; k++ )
		if ( light.lamps [ picked [ k ] ].casters == made.casters )
			picked [ kept++ ] = picked [ k ];

	made.count = kept;

	for ( int32_t k = 0; k < kept; k++ ) {

		for ( int32_t slot = 0; slot < LAMPING_MOST && !placed [ k ]; slot++ ) {

			if ( !choice.held [ slot ] || made.held [ slot ] || choice.keys [ slot ] != light.lamps [ picked [ k ] ].key )
				continue;

			made.at [ slot ] = picked [ k ];
			made.held [ slot ] = true;
			placed [ k ] = true;

		}

	}

	for ( int32_t k = 0; k < kept; k++ ) {

		for ( int32_t slot = 0; slot < LAMPING_MOST && !placed [ k ]; slot++ ) {

			if ( made.held [ slot ] )
				continue;

			made.at [ slot ] = picked [ k ];
			made.held [ slot ] = true;
			made.fresh |= 1u << slot;
			placed [ k ] = true;

		}

	}

	for ( int32_t slot = 0; slot < LAMPING_MOST; slot++ ) {

		if ( !made.held [ slot ] )
			continue;

		const mesh_lamp& lamp = light.lamps [ made.at [ slot ] ];

		made.keys [ slot ] = lamp.key;
		made.reach = stock::max ( made.reach, lamping_away ( lamp, eye ) + lamp.range );

	}

	choice = made;

}

void graphics::lamping_write ( const mesh_lamp& lamp, float* out ) {

	bool panel = lamp.kind == MESH_LAMP_PANEL;
	bool faces = panel && ( lamp.form == MESH_LAMP_FLAT || lamp.form == MESH_LAMP_DISC );
	bool round = !panel || lamp.form == MESH_LAMP_BALL;

	stock::bytes_copy ( out, lamp.position, 12 );
	stock::bytes_copy ( out + 4, lamp.toward, 12 );
	stock::bytes_copy ( out + 8, lamp.across, 12 );
	out [ 3 ] = lamp.range;
	out [ 7 ] = faces ? 0.0f : lamp.kind == MESH_LAMP_SPOT ? lamp.outer : LAMPING_EVERY_WAY;
	out [ 11 ] = lamp.half_wide;
	out [ 12 ] = round ? 0.0f : static_cast < float > ( lamp.form + 1 );
	out [ 13 ] = panel ? lamp.half_wide : lamp.wide;
	out [ 14 ] = lamp.half_high;
	out [ 15 ] = 1.0f;

}

bool graphics::lamping_run ( lamping_drawer& drawer, const around_state& around, gpu::commands list, const meeting_view& view, int64_t offset, int64_t bytes, const meeting_picture& into ) {

	const gpu::texture pictures [ LAMPING_ITEMS - 2 ] = { view.surfaces->deep, view.surfaces->facing, view.gloss, into.hits, into.light };
	gpu::bind_item items [ LAMPING_ITEMS ];
	meeting_knobs knobs;

	meeting_knobs_fill ( view, into, knobs );
	items [ 0 ].slot = drawer.bindings [ 0 ];
	walking_bind ( around.walk, around.scene, items [ 0 ] );

	for ( int32_t i = 0; i < LAMPING_ITEMS - 2; i++ ) {

		items [ i + 1 ].slot = drawer.bindings [ i + 1 ];
		items [ i + 1 ].picture = gpu::texture_view ( drawer.on, pictures [ i ] );

	}

	items [ LAMPING_ITEMS - 1 ].slot = drawer.bindings [ LAMPING_ITEMS - 1 ];
	items [ LAMPING_ITEMS - 1 ].data = drawer.memory.buffer;
	items [ LAMPING_ITEMS - 1 ].offset = offset;
	items [ LAMPING_ITEMS - 1 ].size = bytes;

	gpu::bind_set set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 1 ], items, LAMPING_ITEMS );
	bool fine = set.value && gpu::pipeline_set ( list, drawer.pipeline ) && gpu::draw_data ( list, &knobs, sizeof ( knobs ) ) && gpu::bind_set_use ( list, 1, set ) && gpu::dispatch ( list, ( into.width + 7 ) / 8, ( into.height + 7 ) / 8, 1 );

	gpu::bind_set_destroy ( drawer.on, set );

	return fine;

}

bool graphics::lamping_draw ( lamping_drawer& drawer, const around_state& around, gpu::commands list, const meeting_view& view, const lamping_choice& choice, const meeting_picture& into ) {

	tools::mark_scope marked ( "lamp rays", tools::mark_group::PASS );
	float rows [ LAMPING_BYTES / 4 ] = { };
	int64_t offset = 0;
	uint8_t* written = instances_take ( drawer.on, drawer.memory, LAMPING_BYTES, offset );

	if ( !written )
		return false;

	for ( int32_t slot = 0; slot < LAMPING_MOST; slot++ )
		if ( choice.held [ slot ] )
			lamping_write ( view.light->lamps [ choice.at [ slot ] ], rows + slot * LAMPING_ROWS * 4 );

	stock::bytes_copy ( written, rows, LAMPING_BYTES );

	return lamping_run ( drawer, around, list, view, offset, LAMPING_BYTES, into );

}