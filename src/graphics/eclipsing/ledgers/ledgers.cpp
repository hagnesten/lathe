#include "graphics/eclipsing/ledgers/ledgers.h"
#include "graphics/meshes/meshes.h"
#include "graphics/palettes/palettes.h"
#include "graphics/shaders/shaders.h"
#include "graphics/wind/wind.h"
#include "gpu/frames/frames.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::ledgers_write_source =
	LEDGERS_CORNERS_CODE
	"struct ledger_pick {\n"
	"\tuint row;\n"
	"}\n"
	"\n"
	"struct ledger_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tuint2 seen;\n"
	"}\n"
	"\n"
	"vertex ledger_to_pixel ledger_vertex ( uint corner : vertex_index, ledger_pick pick ) {\n"
	"\tledger_to_pixel out;\n"
	"\tout.position = standing_placed ( ledger_point ( ledger_corners [ corner ] ), pick.row, float4 ( 1.0 ) ).position;\n"
	"\tout.seen = uint2 ( pick.row + 1u, corner / 3u );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float2 ledger_pixel ( ledger_to_pixel from ) {\n"
	"\treturn float2 ( from.seen );\n"
	"}\n";

constinit const char* const graphics::ledgers_sort_source =
	"[pass] rw_buffer < uint > ledger_tiles;\n"
	"\n"
	"compute ( 1, 1, 1 ) void ledger_sort ( uint3 thread : thread_id ) {\n"
	"\tuint samples = ledger_knobs.ledger_size.z;\n"
	"\tuint most = 0u;\n"
	"\tfloat2 first = load ( ledger_seen, int2 ( thread.xy * 8u ), 0 ).xy;\n"
	"\tbool alike = first.x > 0.0;\n"
	"\tfor ( uint y = 0u; y < 8u && alike; y++ )\n"
	"\t\tfor ( uint x = 0u; x < 8u && alike; x++ )\n"
	"\t\t\tfor ( uint s = 0u; s < samples; s++ ) {\n"
	"\t\t\t\tfloat2 here = ledger_at ( thread.xy * 8u + uint2 ( x, y ), s );\n"
	"\t\t\t\talike = alike && ( here.x == 0.0 || ( here.x == first.x && here.y == first.y ) );\n"
	"\t\t\t}\n"
	"\tif ( alike )\n"
	"\t\tmost = 1u;\n"
	"\tfor ( uint q = 0u; q < 16u && !alike; q++ )\n"
	"\t\tmost = max ( most, ledger_kinds ( thread.xy * 8u + uint2 ( q & 3u, q >> 2u ) * 2u ) );\n"
	"\tfor ( uint i = 0u; i < most; i++ ) {\n"
	"\t\tuint at = atomic_add ( ledger_tiles [ 1u ], 1u );\n"
	"\t\tif ( at < ledger_knobs.ledger_size.w )\n"
	"\t\t\tledger_tiles [ 4u + at ] = thread.x | ( thread.y << 12u ) | ( i << 24u );\n"
	"\t}\n"
	"}\n";

constinit const char* const graphics::ledgers_shade_source =
	"[draw] buffer < uint > ledger_tiles;\n"
	"\n"
	"struct ledger_tile_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tuint3 of;\n"
	"}\n"
	"\n"
	"vertex ledger_tile_to_pixel ledger_tile_vertex ( uint corner : vertex_index, uint which : instance_index ) {\n"
	"\tledger_tile_to_pixel out;\n"
	"\tuint tile = ledger_tiles [ 4u + which ];\n"
	"\tuint side = corner == 0u ? 0u : ( corner == 1u || corner == 3u ? 1u : ( corner == 2u || corner == 5u ? 2u : 3u ) );\n"
	"\tfloat2 at = float2 ( uint2 ( tile & 4095u, ( tile >> 12u ) & 4095u ) + uint2 ( side & 1u, side >> 1u ) ) * 8.0;\n"
	"\tfloat2 size = mesh_ledger_size ( );\n"
	"\tout.position = float4 ( at.x / size.x * 2.0 - 1.0, 1.0 - at.y / size.y * 2.0, 0.5, 1.0 );\n"
	"\tout.of = uint3 ( tile >> 24u, 0u, 0u );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel mesh_shown ledger_tile_pixel ( ledger_tile_to_pixel from ) {\n"
	"\tuint2 at = uint2 ( from.position.xy );\n"
	"\tfloat2 one = ledger_kind ( at & uint2 ( 0xfffffffeu, 0xfffffffeu ), from.of.x );\n"
	"\tif ( one.x == 0.0 )\n"
	"\t\tdiscard;\n"
	"\tuint row = uint ( one.x ) - 1u;\n"
	"\tuint corner = uint ( one.y ) * 3u;\n"
	"\tmesh_to_pixel a = standing_placed ( ledger_point ( ledger_corners [ corner ] ), row, float4 ( 1.0 ) );\n"
	"\tmesh_to_pixel b = standing_placed ( ledger_point ( ledger_corners [ corner + 1u ] ), row, float4 ( 1.0 ) );\n"
	"\tmesh_to_pixel c = standing_placed ( ledger_point ( ledger_corners [ corner + 2u ] ), row, float4 ( 1.0 ) );\n"
	"\tfloat2 half_size = mesh_ledger_size ( ) * 0.5;\n"
	"\tfloat2 here = from.position.xy / half_size - float2 ( 1.0 );\n"
	"\there.y = -here.y;\n"
	"\tfloat2 p = a.position.xy / a.position.w - here;\n"
	"\tfloat2 q = b.position.xy / b.position.w - here;\n"
	"\tfloat2 r = c.position.xy / c.position.w - here;\n"
	"\tfloat3 flat = float3 ( q.x * r.y - q.y * r.x, r.x * p.y - r.y * p.x, p.x * q.y - p.y * q.x );\n"
	"\tflat = flat / ( flat.x + flat.y + flat.z );\n"
	"\tfloat3 share = flat / float3 ( a.position.w, b.position.w, c.position.w );\n"
	"\tfloat whole = share.x + share.y + share.z;\n"
	"\tshare = share / whole;\n"
	"\tmesh_to_pixel worn = a;\n"
	"\tworn.position = float4 ( from.position.xy, dot ( flat, float3 ( a.position.z / a.position.w, b.position.z / b.position.w, c.position.z / c.position.w ) ), whole );\n"
	"\tworn.normal = a.normal * share.x + b.normal * share.y + c.normal * share.z;\n"
	"\tworn.world = a.world * share.x + b.world * share.y + c.world * share.z;\n"
	"\tworn.uv = a.uv * share.x + b.uv * share.y + c.uv * share.z;\n"
	"\tworn.tangent = a.tangent * share.x + b.tangent * share.y + c.tangent * share.z;\n"
	"\tworn.finish.z = min ( look_chosen ( a.finish.z ), 1.0 );\n"
	"\tuint mask = 0u;\n"
	"\tfor ( uint s = 0u; s < ledger_samples ( ); s++ ) {\n"
	"\t\tfloat2 there = ledger_at ( at, s );\n"
	"\t\tif ( there.x == one.x && there.y == one.y )\n"
	"\t\t\tmask = mask | ( 1u << s );\n"
	"\t}\n"
	"\tuint covered;\n"
	"\tfloat4 gloss;\n"
	"\tfloat4 color = mesh_surface_over ( worn, mesh_samples ( ), covered, gloss );\n"
	"\tmesh_shown out = mixing_shown ( color, worn.world - mesh_camera.eye.xyz );\n"
	"\tout.covered = covered & mask;\n"
	"\treturn out;\n"
	"}\n";

bool graphics::ledgers_begin ( mesh_drawer& drawer ) {

	ledger_state& state = drawer.eclipse.ledgers;
	const char* const names [ LEDGERS_SLOTS ] = { "standing_rows", "ledger_points", "ledger_corners", "ledger_seen", "ledger_tiles" };
	shade::result codes [ 2 ];
	gpu::pipeline_desc desc;
	stock::text source = stock::writer ( ).add ( palettes_table_source ).add ( wind_source ).add ( STANDING_POINT_CODE STANDING_CAMERA_CODE STANDING_PLACED_CODE ).add ( ledgers_write_source ).take ( );

	state.begun = true;

	if ( !shaders_compile ( source.get ( ), "ledger_vertex", codes [ 0 ], state.problem ) || !shaders_compile ( source.get ( ), "ledger_pixel", codes [ 1 ], state.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &codes [ 0 ].reflect, &codes [ 1 ].reflect };

	state.vertex = shaders_make ( drawer.on, codes [ 0 ] );
	state.pixel = shaders_make ( drawer.on, codes [ 1 ] );

	for ( int32_t i = 0; i < LEDGERS_SLOTS; i++ )
		state.slots [ i ] = i < 3 ? shaders_binding ( codes [ 0 ].reflect, names [ i ] ) : -1;

	if ( !shaders_layouts ( drawer.on, stages, 2, state.layouts ) || !state.vertex.value || !state.pixel.value ) {

		state.problem = stock::text ( "the shaders that note which triangle a pixel shows could not be made" );

		return false;

	}

	desc.vertex = state.vertex;
	desc.pixel = state.pixel;
	desc.layout_count = 4;

	for ( int32_t i = 0; i < 4; i++ )
		desc.layouts [ i ] = i == 2 ? drawer.palettes.layout : state.layouts [ i ];

	desc.draw_data_size = STANDING_MESH_DRAW_DATA;
	desc.streams [ 0 ].stride = 4;
	desc.streams [ 0 ].per_instance = true;
	desc.stream_count = 1;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::UINT1, 0 };
	desc.attribute_count = 1;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = gpu::format::RG32_FLOAT;
	desc.color_count = 1;
	desc.depth = drawer.palettes.mesh.desc.depth;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "triangle ledger";
	state.write.desc = desc;

	return true;

}

bool graphics::ledgers_way ( mesh_drawer& drawer, int32_t which ) {

	ledger_state& state = drawer.eclipse.ledgers;
	ledger_way& way = state.ways [ which ];

	if ( way.begun )
		return state.problem.empty ( );

	way.begun = true;

	const char* const names [ LEDGERS_SLOTS ] = { "standing_rows", "ledger_points", "ledger_corners", "ledger_seen", "ledger_tiles" };
	const char* const sorted [ 2 ] = { "ledger_seen", "ledger_tiles" };
	const char* const seen [ 2 ] = { "texture2d ledger_seen;\n", "texture2d_samples ledger_seen;\n" };
	shade::result codes [ 2 ];
	gpu::bind_layout made [ 4 ];
	stock::writer source;
	stock::text sort = stock::writer ( ).add ( "[draw] uniform ledger_knobs {\n\tuint4 ledger_size;\n}\n\n[pass] " ).add ( seen [ which ] ).add ( "\nuint ledger_samples ( ) {\n\treturn ledger_knobs.ledger_size.z;\n}\n\n" ).add ( LEDGERS_KINDS_CODE ).add ( ledgers_sort_source ).take ( );

	source.add ( palettes_table_source );
	meshes_source_shared ( source, meeting_plain_source );
	source.add ( STANDING_POINT_CODE STANDING_PLACED_CODE LEDGERS_CORNERS_CODE "[draw] " ).add ( seen [ which ] );
	source.add ( "\nuint ledger_samples ( ) {\n\treturn max ( mesh_samples ( ), 1u );\n}\n\nfloat2 mesh_ledger_size ( ) {\n\treturn float2 ( size ( ledger_seen ).xy );\n}\n\n" ).add ( LEDGERS_KINDS_CODE ).add ( ledgers_shade_source );

	if ( !steps_begin ( way.sort, drawer.on, sort.get ( ), "ledger_sort", sorted, 2, LEDGERS_KNOBS, state.problem ) || !shaders_compile ( source.get ( ), "ledger_tile_vertex", codes [ 0 ], state.problem ) || !shaders_compile ( source.get ( ), "ledger_tile_pixel", codes [ 1 ], state.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &codes [ 0 ].reflect, &codes [ 1 ].reflect };

	way.vertex = shaders_make ( drawer.on, codes [ 0 ] );
	way.pixel = shaders_make ( drawer.on, codes [ 1 ] );

	for ( int32_t i = 0; i < LEDGERS_SLOTS; i++ )
		way.slots [ i ] = shaders_binding ( i == 4 ? codes [ 0 ].reflect : codes [ 1 ].reflect, names [ i ] );

	bool fine = shaders_layouts ( drawer.on, stages, 2, made ) && way.vertex.value && way.pixel.value;

	for ( int32_t i = 0; i < 3; i++ )
		gpu::bind_layout_destroy ( drawer.on, made [ i ] );

	way.layout = made [ 3 ];

	if ( !fine ) {

		state.problem = stock::text ( "the shaders that shade noted triangles could not be made" );

		return false;

	}

	gpu::pipeline_desc desc = drawer.palettes.mesh.desc;

	desc.vertex = way.vertex;
	desc.pixel = way.pixel;
	desc.layouts [ 3 ] = way.layout;
	desc.stream_count = 0;
	desc.attribute_count = 0;
	desc.depth_test = false;
	desc.depth_write = false;
	desc.name = "noted triangles";
	way.shade.desc = desc;

	return true;

}

void graphics::ledgers_end ( gpu::device on, ledger_state& state ) {

	if ( gpu::device_valid ( on ) ) {

		sampling_drop ( on, state.write );
		gpu::shader_destroy ( on, state.vertex );
		gpu::shader_destroy ( on, state.pixel );

		for ( gpu::bind_layout one : state.layouts )
			gpu::bind_layout_destroy ( on, one );

		for ( ledger_way& way : state.ways ) {

			sampling_drop ( on, way.shade );
			gpu::shader_destroy ( on, way.vertex );
			gpu::shader_destroy ( on, way.pixel );
			gpu::bind_layout_destroy ( on, way.layout );
			steps_end ( way.sort );

		}

	}

	state = ledger_state ( );

}

void graphics::ledgers_drop ( gpu::device on, ledger_view& of ) {

	gpu::texture_destroy ( on, of.seen );
	gpu::buffer_destroy ( on, of.tiles );
	gpu::buffer_destroy ( on, of.back );
	of = ledger_view ( );

}

bool graphics::ledgers_make ( gpu::device on, ledger_view& of, int32_t width, int32_t height, int32_t samples ) {

	if ( of.width != width || of.height != height || of.samples != samples ) {

		gpu::texture_desc desc;

		gpu::texture_destroy ( on, of.seen );
		desc.width = width;
		desc.height = height;
		desc.samples = samples;
		desc.pixels = gpu::format::RG32_FLOAT;
		desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
		desc.name = "triangle ledger";
		of.seen = gpu::texture_make ( on, desc );
		of.width = width;
		of.height = height;
		of.samples = samples;

	}

	int64_t tiles = static_cast < int64_t > ( steps_groups ( width, LEDGERS_TILE ) ) * steps_groups ( height, LEDGERS_TILE );

	return of.seen.value && steps_room ( on, of.tiles, of.room, ( tiles * samples * 4 + LEDGERS_HEAD ) * 4, GPU_BUFFER_STORAGE | GPU_BUFFER_INDIRECT | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE, "tiles of triangles" );

}

gpu::bind_set graphics::ledgers_set ( const mesh_drawer& drawer, const standing_store& store, gpu::bind_layout layout, const int32_t* slots, const ledger_view* seen ) {

	const gpu::buffer data [ LEDGERS_SLOTS ] = { store.rows, drawer.points, drawer.indices, gpu::buffer ( ), seen ? seen->tiles : gpu::buffer ( ) };
	gpu::bind_item items [ LEDGERS_SLOTS ];
	int32_t count = seen ? LEDGERS_SLOTS : 3;

	for ( int32_t i = 0; i < count; i++ ) {

		items [ i ].slot = slots [ i ];

		if ( i == 3 ) {

			items [ i ].picture = gpu::texture_view ( drawer.on, seen->seen );

			continue;

		}

		const gpu::buffer_desc* about = gpu::buffer_about ( drawer.on, data [ i ] );

		if ( !about )
			return gpu::bind_set ( );

		items [ i ].data = data [ i ];
		items [ i ].size = about->size;

	}

	return gpu::bind_set_make ( drawer.on, layout, items, count );

}

bool graphics::ledgers_wanted ( mesh_drawer& drawer, const sift_table& table ) {

	ledger_state& state = drawer.eclipse.ledgers;

	if ( !drawer.rules.wants ( cull_rule::LEDGER ) || !drawer.palettes.ready || !state.problem.empty ( ) )
		return false;

	bool any = false;

	for ( const sift_run& run : table.runs )
		any = any || ( run.material < 0 && run.wall );

	return any && table.rows > 0 && ( state.begun || ledgers_begin ( drawer ) );

}

bool graphics::ledgers_fill ( mesh_drawer& drawer, gpu::commands list, const sift_view& from, const standing_view& kept, const standing_store& store, const float* constants, gpu::texture depth, int32_t width, int32_t height, int32_t samples, ledger_view& into ) {

	ledger_state& state = drawer.eclipse.ledgers;
	int32_t which = samples > 1 ? 1 : 0;

	into.told = false;

	if ( !ledgers_way ( drawer, which ) || !ledgers_make ( drawer.on, into, width, height, samples ) )
		return true;

	float data [ STANDING_MESH_DRAW_DATA / 4 ] = { };
	gpu::pass_desc pass;
	gpu::pipeline pipeline = sampling_take ( drawer.on, state.write, samples );
	gpu::bind_set set = ledgers_set ( drawer, store, state.layouts [ 3 ], state.slots, nullptr );

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into.seen );
	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( drawer.on, depth );
	pass.depth.load = gpu::load_choice::LOAD;
	pass.width = width;
	pass.height = height;
	pass.name = "triangle ledger";
	standing_constants ( kept, constants, data );

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	bool many = gpu::device_features ( drawer.on ).multi_draw_indirect;
	bool fine = set.value && gpu::pipeline_set ( list, pipeline ) && gpu::draw_data ( list, data, STANDING_MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 2, kept.shared ) && gpu::bind_set_use ( list, 3, set ) && gpu::vertices_set ( list, 0, from.list, static_cast < int64_t > ( sift_part::ALL ) * from.rows * 4 );

	for ( const sift_run& run : from.table->runs ) {

		int64_t first = ( static_cast < int64_t > ( sift_part::COUNT ) * from.draws + run.first ) * SIFT_ARGS_BYTES;

		for ( int32_t d = 0; fine && run.material < 0 && run.wall && d < ( many ? 1 : run.count ); d++ )
			fine = gpu::draw_indirect ( list, from.args, first + d * SIFT_ARGS_BYTES, many ? run.count : 1, SIFT_ARGS_BYTES, false );

	}

	gpu::pass_end ( list );
	gpu::bind_set_destroy ( drawer.on, set );

	const uint32_t head [ LEDGERS_HEAD ] = { 6u, 0u, 0u, 0u };
	int32_t across = steps_groups ( width, LEDGERS_TILE );
	int32_t down = steps_groups ( height, LEDGERS_TILE );
	const uint32_t knobs [ LEDGERS_KNOBS / 4 ] = { static_cast < uint32_t > ( width ), static_cast < uint32_t > ( height ), static_cast < uint32_t > ( samples ), static_cast < uint32_t > ( across * down * samples * 4 ) };
	eclipse_bound bound [ 2 ];

	bound [ 0 ].picture = into.seen;
	bound [ 1 ].data = into.tiles;
	fine = fine && gpu::upload_to_buffer ( list, into.tiles, 0, head, sizeof ( head ) ) && steps_run ( state.ways [ which ].sort, list, bound, knobs, across, down );
	into.told = fine;

	if ( fine )
		ledgers_count ( drawer, list, into );

	return fine;

}

void graphics::ledgers_count ( mesh_drawer& drawer, gpu::commands list, ledger_view& of ) {

	if ( of.waiting && gpu::frame_number ( drawer.on ) > of.asked + GPU_FRAMES_IN_FLIGHT ) {

		gpu::read ( drawer.on, of.back, 0, 0, &of.shaded, 4 );
		of.waiting = false;

	}

	drawer.eclipse.left [ static_cast < int32_t > ( tools::profile_left::TILES ) ] += of.shaded;

	if ( of.waiting )
		return;

	if ( !of.back.value ) {

		gpu::buffer_desc desc;

		desc.size = 4;
		desc.uses = GPU_BUFFER_COPY_TARGET;
		desc.memory = gpu::memory_kind::READBACK;
		desc.name = "shaded tiles read";
		of.back = gpu::buffer_make ( drawer.on, desc );

	}

	of.asked = gpu::frame_number ( drawer.on );
	of.waiting = of.back.value && gpu::copy_buffer ( list, of.tiles, 4, of.back, 0, 4 );

}

bool graphics::ledgers_draw ( mesh_drawer& drawer, gpu::commands list, const ledger_view& from, const standing_view& kept, const standing_store& store, const float* constants ) {

	ledger_way& way = drawer.eclipse.ledgers.ways [ from.samples > 1 ? 1 : 0 ];
	float data [ STANDING_MESH_DRAW_DATA / 4 ] = { };
	gpu::bind_set set = ledgers_set ( drawer, store, way.layout, way.slots, &from );

	standing_constants ( kept, constants, data );

	bool fine = set.value && gpu::pipeline_set ( list, sampling_take ( drawer.on, way.shade, from.samples ) ) && gpu::draw_data ( list, data, STANDING_MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, kept.lamps ) && gpu::bind_set_use ( list, 2, kept.shared ) && gpu::bind_set_use ( list, 3, set ) && gpu::draw_indirect ( list, from.tiles, 0, 1, 16, false );

	gpu::bind_set_destroy ( drawer.on, set );

	return fine;

}