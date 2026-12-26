#include "graphics/standing/standing.h"
#include "graphics/meshes/meshes.h"
#include "graphics/palettes/palettes.h"
#include "graphics/shaders/shaders.h"
#include "graphics/wind/wind.h"
#include "stock/strings/writer/writer.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::standing_mesh_source =
	"struct standing_point {\n"
	"\tfloat3 position;\n"
	"\tfloat3 normal;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tangent;\n"
	"}\n"
	"\n"
	"struct standing_pick {\n"
	"\tuint row;\n"
	"}\n"
	"\n"
	"struct standing_tint {\n"
	"\tfloat4 share;\n"
	"}\n"
	"\n"
	"[draw] uniform mesh_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"\tfloat4 sun;\n"
	"\tfloat4 sun_color;\n"
	"\tfloat4 ambient;\n"
	"\tfloat4 eye;\n"
	"}\n"
	"\n"
	"[draw] buffer < float4 > standing_rows;\n"
	"\n"
	"struct mesh_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat3 normal;\n"
	"\tfloat3 world;\n"
	"\tfloat4 color;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 finish;\n"
	"\tfloat4 tangent;\n"
	"\tfloat4 glow;\n"
	"\tfloat4 own;\n"
	"\tfloat4 fill;\n"
	"\tfloat4 top;\n"
	"\tfloat2 lit;\n"
	"\tfloat4 tint;\n"
	"\tfloat4 baked;\n"
	"}\n"
	"\n"
	"vertex mesh_to_pixel standing_vertex ( standing_point point, standing_pick pick, standing_tint tint ) {\n"
	"\tmesh_to_pixel out;\n"
	"\tuint at = pick.row * 7u;\n"
	"\tfloat4 across = standing_rows [ at ];\n"
	"\tfloat4 up = standing_rows [ at + 1u ];\n"
	"\tfloat4 forward = standing_rows [ at + 2u ];\n"
	"\tfloat bumps = look_chosen ( forward.w );\n"
	"\tfloat3 origin = float3 ( mesh_camera.sun.w, mesh_camera.sun_color.w, mesh_camera.ambient.w );\n"
	"\tfloat3 place = ( standing_rows [ at + 3u ].xyz - origin ) + standing_rows [ at + 4u ].xyz;\n"
	"\tfloat3 world = across.xyz * point.position.x + up.xyz * point.position.y + forward.xyz * point.position.z + place;\n"
	"\tfloat3 side = cross ( up.xyz, forward.xyz );\n"
	"\tfloat3 turned = side * point.normal.x + cross ( forward.xyz, across.xyz ) * point.normal.y + cross ( across.xyz, up.xyz ) * point.normal.z;\n"
	"\tout.normal = dot ( side, across.xyz ) < 0 ? -turned : turned;\n"
	"\tout.world = wind_moved ( world, point.position, out.normal, up.xyz, float2 ( -0.5, standing_rows [ at + 4u ].w ), standing_rows [ at + 3u ].xz + standing_rows [ at + 4u ].xz );\n"
	"\tout.position = mesh_camera.view_projection * float4 ( out.world, 1 );\n"
	"\tout.color = standing_rows [ at + 5u ];\n"
	"\tout.uv = point.uv;\n"
	"\tout.finish = float4 ( across.w, up.w, bumps, 0 );\n"
	"\tout.tangent = float4 ( across.xyz * point.tangent.x + up.xyz * point.tangent.y + forward.xyz * point.tangent.z, dot ( side, across.xyz ) < 0 ? -point.tangent.w : point.tangent.w );\n"
	"\tout.glow = float4 ( 0, 0, 0, 0 );\n"
	"\tout.own = standing_rows [ at + 6u ];\n"
	"\tout.fill = float4 ( 0, 0, 0, 0 );\n"
	"\tout.top = float4 ( 0, 0, 0, 0 );\n"
	"\tout.lit = float2 ( standing_rows [ at + 3u ].w, 0.0 );\n"
	"\tout.tint = tint.share;\n"
	"\tout.baked = float4 ( 0.0 );\n"
	"\treturn out;\n"
	"}";

constinit const char* const graphics::standing_shadow_source =
	"struct standing_point {\n"
	"\tfloat3 position;\n"
	"\tfloat3 normal;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tangent;\n"
	"}\n"
	"\n"
	"struct standing_pick {\n"
	"\tuint row;\n"
	"}\n"
	"\n"
	"[draw] uniform shadow_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"\tfloat4 eye;\n"
	"\tfloat4 origin;\n"
	"}\n"
	"\n"
	"[draw] buffer < float4 > standing_rows;\n"
	"\n"
	"struct shadow_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat depth;\n"
	"\tfloat3 world;\n"
	"\tfloat2 uv;\n"
	"\tfloat cut;\n"
	"\tfloat alpha;\n"
	"\tfloat over;\n"
	"\tfloat level;\n"
	"\tfloat3 normal;\n"
	"\tfloat4 color;\n"
	"\tfloat4 tint;\n"
	"\tfloat4 own;\n"
	"}\n"
	"\n"
	"struct standing_tint {\n"
	"\tfloat4 share;\n"
	"}\n"
	"\n"
	"vertex shadow_to_pixel standing_shadow_vertex ( standing_point point, standing_pick pick, standing_tint tint ) {\n"
	"\tshadow_to_pixel out;\n"
	"\tuint at = pick.row * 7u;\n"
	"\tfloat3 place = ( standing_rows [ at + 3u ].xyz - shadow_camera.origin.xyz ) + standing_rows [ at + 4u ].xyz;\n"
	"\tfloat3 across = standing_rows [ at ].xyz;\n"
	"\tfloat3 up = standing_rows [ at + 1u ].xyz;\n"
	"\tfloat3 forward = standing_rows [ at + 2u ].xyz;\n"
	"\tfloat3 still = across * point.position.x + up * point.position.y + forward * point.position.z + place;\n"
	"\tfloat3 facing = across * point.normal.x + up * point.normal.y + forward * point.normal.z;\n"
	"\tfloat3 world = wind_moved ( still, point.position, facing, up, float2 ( -0.5, standing_rows [ at + 4u ].w ), standing_rows [ at + 3u ].xz + standing_rows [ at + 4u ].xz );\n"
	"\tout.position = shadow_camera.view_projection * float4 ( world, 1 );\n"
	"\tout.depth = out.position.z / out.position.w;\n"
	"\tout.world = world;\n"
	"\tout.uv = point.uv;\n"
	"\tout.cut = 0;\n"
	"\tout.alpha = 1;\n"
	"\tout.over = 0;\n"
	"\tout.level = 0;\n"
	"\tfloat3 side = cross ( up, forward );\n"
	"\tfloat3 turned = side * point.normal.x + cross ( forward, across ) * point.normal.y + cross ( across, up ) * point.normal.z;\n"
	"\tout.normal = dot ( side, across ) < 0 ? -turned : turned;\n"
	"\tout.color = standing_rows [ at + 5u ];\n"
	"\tout.tint = tint.share;\n"
	"\tout.own = standing_rows [ at + 6u ];\n"
	"\tif ( ( uint ( standing_rows [ at + 3u ].w + 0.5 ) & uint ( shadow_camera.origin.w ) ) == 0u )\n"
	"\t\tout.position = float4 ( 0, 0, -1, 1 );\n"
	"\treturn out;\n"
	"}";

bool graphics::standing_begin ( standing_state& state, gpu::device on, gpu::shader pixel, const gpu::bind_layout* layouts, gpu::format color, gpu::format depth ) {

	state = standing_state ( );
	state.on = on;
	state.indices.name = "picked meshes";

	shade::result code;

	stock::text source = stock::writer ( ).add ( wind_values_source ).add ( wind_source ).add ( palettes_chosen_source ).add ( standing_mesh_source ).take ( );

	if ( !shaders_compile ( source.get ( ), "standing_vertex", code, state.problem ) )
		return false;

	const shade::reflection* stages [ 1 ] = { &code.reflect };
	gpu::bind_layout made [ 4 ];

	state.vertex = shaders_make ( on, code );

	if ( !shaders_layouts ( on, stages, 1, made ) || !state.vertex.value ) {

		state.problem = stock::text ( "the kept mesh shader or its layout could not be made" );

		return false;

	}

	for ( int32_t i = 0; i < 3; i++ )
		gpu::bind_layout_destroy ( on, made [ i ] );

	state.layout = made [ 3 ];
	state.binding = shaders_binding ( code.reflect, "standing_rows" );

	gpu::pipeline_desc desc;

	desc.vertex = state.vertex;
	desc.pixel = pixel;
	desc.layout_count = 4;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = layouts [ i ];

	desc.layouts [ 3 ] = state.layout;
	desc.draw_data_size = STANDING_MESH_DRAW_DATA;
	standing_streams ( desc );
	desc.colors [ 0 ] = color;
	desc.depth = depth;
	desc.name = "kept meshes";
	state.mesh.desc = desc;

	return true;

}

bool graphics::standing_shadows_begin ( standing_state& state, gpu::shader pixel, const gpu::bind_layout* layouts ) {

	shade::result code;

	stock::text source = stock::writer ( ).add ( wind_values_source ).add ( wind_source ).add ( standing_shadow_source ).take ( );

	if ( !shaders_compile ( source.get ( ), "standing_shadow_vertex", code, state.problem ) )
		return false;

	state.shadow_vertex = shaders_make ( state.on, code );

	gpu::pipeline_desc desc;

	desc.vertex = state.shadow_vertex;
	desc.pixel = pixel;
	desc.layout_count = 4;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = layouts [ i ];

	desc.layouts [ 3 ] = state.layout;
	desc.draw_data_size = STANDING_SHADOW_DRAW_DATA;
	standing_streams ( desc );
	desc.colors [ 0 ] = gpu::format::R32_FLOAT;
	desc.depth = gpu::format::D32_FLOAT;
	desc.name = "kept shadows";
	state.shadow_desc = desc;
	state.shadow = gpu::pipeline_make ( state.on, desc );

	if ( !state.shadow.value )
		state.problem = stock::text ( "the kept shadow shader or pipeline could not be made" );

	return state.shadow.value != 0;

}

void graphics::standing_streams ( gpu::pipeline_desc& desc ) {

	desc.streams [ 0 ].stride = SOLIDS_POINT_BYTES;
	desc.streams [ 1 ].stride = 4;
	desc.streams [ 1 ].per_instance = true;
	desc.stream_count = 2;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT3, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT3, 12 };
	desc.attributes [ 2 ] = gpu::vertex_attribute { 2, 0, gpu::vertex_format::FLOAT2, 24 };
	desc.attributes [ 3 ] = gpu::vertex_attribute { 3, 0, gpu::vertex_format::FLOAT4, 32 };
	desc.attributes [ 4 ] = gpu::vertex_attribute { 4, 1, gpu::vertex_format::UINT1, 0 };
	desc.attributes [ 5 ] = gpu::vertex_attribute { 5, 0, gpu::vertex_format::HALF4, SOLIDS_POINT_TINT };
	desc.attribute_count = 6;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.color_count = 1;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;

}

void graphics::standing_end ( standing_state& state ) {

	if ( gpu::device_valid ( state.on ) ) {

		for ( standing_store& store : state.stores ) {

			gpu::bind_set_destroy ( state.on, store.set );
			gpu::buffer_destroy ( state.on, store.rows );

		}

		sampling_drop ( state.on, state.mesh );
		gpu::pipeline_destroy ( state.on, state.shadow );
		gpu::shader_destroy ( state.on, state.vertex );
		gpu::shader_destroy ( state.on, state.shadow_vertex );
		gpu::bind_layout_destroy ( state.on, state.layout );
		instances_drop ( state.on, state.indices );

	}

	state = standing_state ( );

}

graphics::standing_store* graphics::standing_store_find ( standing_state& state, const solid_batch& of ) {

	for ( standing_store& store : state.stores )
		if ( store.batch == of.serial && store.rows.value )
			return &store;

	return nullptr;

}

bool graphics::standing_store_grow ( standing_state& state, standing_store& store, int32_t rows ) {

	gpu::buffer_desc desc;
	gpu::bind_item item;

	gpu::bind_set_destroy ( state.on, store.set );
	gpu::buffer_destroy ( state.on, store.rows );
	store.sent.clear ( );
	store.room = stock::max ( rows, store.room + store.room / 2 );
	desc.size = static_cast < int64_t > ( store.room ) * STANDING_ROW_BYTES;
	desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET;
	desc.name = "kept mesh rows";
	store.rows = gpu::buffer_make ( state.on, desc );
	item.slot = state.binding;
	item.data = store.rows;
	item.size = desc.size;
	store.set = store.rows.value ? gpu::bind_set_make ( state.on, state.layout, &item, 1 ) : gpu::bind_set ( );

	if ( !store.set.value )
		store.room = 0;

	return store.set.value != 0;

}

void graphics::standing_row_write ( const solid_spot& spot, const solid_look& look, standing_row& out ) {

	stock::bytes_copy ( out.across, look.turn, 12 );
	stock::bytes_copy ( out.up, look.turn + 3, 12 );
	stock::bytes_copy ( out.forward, look.turn + 6, 12 );
	stock::bytes_copy ( out.color, look.color, 16 );
	stock::bytes_copy ( out.own, look.own, 16 );
	out.metal = look.metal;
	out.rough = look.rough;
	out.bumps = static_cast < float > ( spot.material );
	out.place [ 3 ] = meshes_layers ( look.layers );
	out.rest [ 3 ] = spot.shape == solid::PLANE ? 0.0f : 1.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		out.place [ i ] = static_cast < float > ( spot.place [ i ] );
		out.rest [ i ] = static_cast < float > ( spot.place [ i ] - static_cast < double > ( out.place [ i ] ) );

	}

}

bool graphics::standing_send ( standing_state& state, gpu::commands list, const solid_batch& of ) {

	standing_store* store = standing_store_find ( state, of );

	if ( of.rooms == 0 )
		return true;

	if ( !store ) {

		store = &state.stores [ 0 ];

		for ( standing_store& other : state.stores )
			if ( other.frame < store->frame )
				store = &other;

		store->batch = of.serial;
		store->sent.clear ( );
		store->seen_key = 0;

	}

	store->frame = gpu::frame_number ( state.on );

	if ( of.rooms > store->room && !standing_store_grow ( state, *store, of.rooms ) )
		return false;

	while ( store->sent.count ( ) < of.used )
		store->sent.push ( 0 );

	int32_t start = 0;
	bool fine = true;

	state.sending.clear ( );

	for ( int32_t b = 0; fine && b < of.used; b++ ) {

		const solid_block& block = of.blocks [ b ];
		bool changed = store->sent [ b ] != block.change;

		if ( changed ) {

			if ( state.sending.empty ( ) )
				start = block.first;

			state.sending.resize ( block.first - start + block.spots.count ( ) );
			store->sent [ b ] = block.change;
			state.rows_sent += block.spots.count ( );

			for ( int32_t r = 0; r < block.spots.count ( ); r++ )
				standing_row_write ( block.spots [ r ], block.looks [ r ], state.sending [ block.first - start + r ] );

		}

		if ( state.sending.empty ( ) || ( changed && b + 1 < of.used && state.sending.count ( ) < STANDING_SEND_ROWS ) )
			continue;

		fine = gpu::upload_to_buffer ( list, store->rows, static_cast < int64_t > ( start ) * STANDING_ROW_BYTES, state.sending.data ( ), static_cast < int64_t > ( state.sending.count ( ) ) * STANDING_ROW_BYTES );
		state.sending.clear ( );

	}

	if ( !fine )
		store->sent.clear ( );

	return fine;

}

const graphics::solid_picks& graphics::standing_pick ( standing_state& state, standing_store& store, const standing_view& view, const float* matrix ) {

	uint64_t key = stock::hash_bytes ( matrix, 64, stock::hash_bytes ( view.origin, 24, stock::hash_bytes ( view.eye, 12, view.batch->change + stock::float_bits ( view.pixels_high ) + ( static_cast < uint64_t > ( stock::float_bits ( view.reach ) ) << 32 ) ) ) );

	key = stock::hash_bytes ( &view.sees, 4, key ) + ( view.only ? 1 : 0 );

	if ( view.hides )
		key = stock::hash_bytes ( &view.hides->key, 8, key );

	if ( !view.shadow && key == store.seen_key )
		return store.seen;

	solid_picks& into = view.shadow ? state.cast : store.seen;
	solid_cut cut;

	batches_cut ( matrix, view.eye, view.pixels_high, cut );
	cut.reach = view.reach;
	cut.sees = view.sees;
	cut.hides = view.hides;
	cut.beyond = view.beyond;
	cut.only = view.only;
	batches_pick ( *view.batch, view.origin, cut, into );
	state.picked++;

	if ( !view.shadow )
		store.seen_key = key;

	return into;

}

bool graphics::standing_draw_shared ( standing_state& state, gpu::commands list, const standing_view& view, const solid_picks& picks, gpu::bind_set rows, uint8_t* into, int32_t& first ) {

	bool fine = gpu::bind_set_use ( list, 2, view.shared ) && gpu::bind_set_use ( list, 3, rows );

	for ( int32_t level = 0; fine && level < SOLIDS_LEVELS; level++ ) {

		for ( int32_t shape = 0; fine && shape < SOLIDS_COUNT; shape++ ) {

			const solid_range& range = view.solids->ranges [ level ] [ shape ];
			int32_t start = first;

			for ( int32_t m = 0; m < picks.groups.count ( ); m++ ) {

				const stock::list < uint32_t >& found = picks.groups [ m ].found [ level ] [ shape ];

				if ( found.empty ( ) || !( *view.merged ) [ m ] )
					continue;

				stock::bytes_copy ( into + static_cast < int64_t > ( first ) * 4, found.data ( ), static_cast < int64_t > ( found.count ( ) ) * 4 );
				first += found.count ( );

			}

			if ( first == start )
				continue;

			fine = gpu::draw_indexed ( list, range.index_count, first - start, range.first_index, 0, start );
			state.draws++;

		}

	}

	return fine;

}

void graphics::standing_constants ( const standing_view& view, const float* constants, float* out ) {

	stock::bytes_copy ( out, constants, view.shadow ? STANDING_SHADOW_DRAW_DATA : STANDING_MESH_DRAW_DATA );

	for ( int32_t i = 0; i < 3; i++ ) {

		float origin = static_cast < float > ( view.origin [ i ] );
		float left = static_cast < float > ( static_cast < double > ( origin ) - view.origin [ i ] );

		out [ view.shadow ? 20 + i : 19 + i * 4 ] = origin;

		for ( int32_t r = 0; r < 4; r++ )
			out [ 12 + r ] += constants [ i * 4 + r ] * left;

	}

}

bool graphics::standing_draw ( standing_state& state, gpu::commands list, const standing_view& view, const float* constants ) {

	standing_store* store = standing_store_find ( state, *view.batch );

	if ( !store )
		return true;

	const solid_picks& picks = standing_pick ( state, *store, view, constants );

	if ( picks.total == 0 )
		return true;

	float data [ STANDING_MESH_DRAW_DATA / 4 ] = { };
	int32_t size = view.shadow ? STANDING_SHADOW_DRAW_DATA : STANDING_MESH_DRAW_DATA;
	int64_t offset = 0;
	uint8_t* into = instances_take ( state.on, state.indices, static_cast < int64_t > ( picks.total ) * 4, offset );

	if ( !into )
		return false;

	standing_constants ( view, constants, data );

	gpu::pipeline using_now = view.shared.value ? view.shared_pipeline : ( *view.pipelines ) [ 0 ];
	bool fine = gpu::pipeline_set ( list, using_now ) && gpu::draw_data ( list, data, size ) && ( view.shadow || gpu::bind_set_use ( list, 1, view.lamps ) ) && gpu::bind_set_use ( list, 3, store->set );
	int32_t first = 0;

	fine = fine && gpu::vertices_set ( list, 0, view.points, 0 ) && gpu::vertices_set ( list, 1, state.indices.buffer, offset ) && gpu::indices_set ( list, view.indices, 0, true );

	if ( view.shared.value )
		fine = fine && standing_draw_shared ( state, list, view, picks, store->set, into, first );

	for ( int32_t m = 0; fine && m < picks.groups.count ( ); m++ ) {

		const solid_group& group = picks.groups [ m ];

		if ( group.total == 0 || !( *view.materials ) [ m ].value || ( view.shared.value && ( *view.merged ) [ m ] ) )
			continue;

		if ( ( *view.pipelines ) [ m ].value != using_now.value ) {

			using_now = ( *view.pipelines ) [ m ];
			fine = gpu::pipeline_set ( list, using_now );

		}

		fine = fine && gpu::bind_set_use ( list, 2, ( *view.materials ) [ m ] ) && gpu::bind_set_use ( list, 3, store->set );

		for ( int32_t level = 0; fine && level < SOLIDS_LEVELS; level++ ) {

			for ( int32_t shape = 0; fine && shape < SOLIDS_COUNT; shape++ ) {

				const stock::list < uint32_t >& found = group.found [ level ] [ shape ];
				const solid_range& range = view.solids->ranges [ level ] [ shape ];

				if ( found.empty ( ) )
					continue;

				stock::bytes_copy ( into + static_cast < int64_t > ( first ) * 4, found.data ( ), static_cast < int64_t > ( found.count ( ) ) * 4 );
				fine = gpu::draw_indexed ( list, range.index_count, found.count ( ), range.first_index, 0, first );
				first += found.count ( );
				state.draws++;

			}

		}

	}

	return fine;

}