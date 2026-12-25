#include "graphics/traced/around/around.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "stock/memory/bytes/bytes.h"
#include "tools/profiler/marks/marks.h"

void graphics::around_begin ( around_state& state, gpu::device on ) {

	pools_begin ( state.pool, on );

}

void graphics::around_end ( around_state& state ) {

	gpu::ray_scene_destroy ( state.pool.on, state.scene );
	pools_end ( state.pool );
	state = around_state ( );

}

bool graphics::around_gather ( mesh_drawer& drawer, around_state& state, gpu::commands list, const float* eye, const double* origin, float reach, const solid_batch* standing, const mesh_item* items, int32_t count, uint32_t sees ) {

	tools::mark_scope marked ( "mirrored things", tools::mark_group::PASS );
	repeat_state& found = drawer.repeats;
	const float low [ 3 ] = { -0.5f, -0.5f, -0.5f };
	const float high [ 3 ] = { 0.5f, 0.5f, 0.5f };

	pools_turn ( state.pool );
	found.draws.clear ( );
	found.cut = solid_cut ( );
	found.cut.sees = sees;
	drawer.details = detail_view ( );
	state.items.clear ( );
	state.rows.clear ( );
	state.looks.clear ( );
	state.lacking = false;

	for ( int32_t i = 0; i < count; i++ ) {

		const mesh_item& one = items [ i ];
		int32_t slot = -1;

		if ( state.casting && !around_casts ( drawer, state, one ) )
			continue;

		if ( one.sheet.get ( ) || one.round || one.liquid )
			continue;

		if ( !one.file.empty ( ) ) {

			if ( meshes_file_here ( drawer, one, false, MESH_BLEND_OPAQUE, slot ) && around_near ( drawer.files [ slot ].low, drawer.files [ slot ].high, one.model, eye, reach ) && !repeats_gather ( drawer, items, i, slot, false ) )
				return false;

			continue;

		}

		repeat_draw made;

		if ( materials_blend ( drawer, one ) != MESH_BLEND_OPAQUE || !around_near ( low, high, one.model, eye, reach ) )
			continue;

		around_solid ( drawer, one, made );

		if ( made.look.value )
			found.draws.push ( made );

	}

	if ( standing ) {

		if ( !materials_sets ( drawer, *standing, false ) )
			return false;

		around_kept ( drawer, eye, origin, reach, *standing, state.casting ? state.casters : MESH_LAYERS_ALL );

	}

	for ( const repeat_draw& one : found.draws ) {

		bool solid = one.slot < 0;
		gpu::buffer points = solid ? drawer.points : drawer.files [ one.slot ].points;
		gpu::buffer indices = solid ? drawer.indices : drawer.files [ one.slot ].indices;
		pool_find shape;
		gpu::ray_item item;
		around_row row;

		if ( state.items.count ( ) == GPU_RAY_ITEMS_MOST )
			break;

		if ( one.points.value != points.value || !pools_take ( state.pool, list, points, indices, one.first_index, one.index_count, shape ) )
			continue;

		int32_t look = around_look_of ( state, one );

		if ( look < 0 )
			continue;

		for ( int32_t r = 0; r < 3; r++ )
			for ( int32_t c = 0; c < 4; c++ )
				item.place [ r * 4 + c ] = one.made.model [ c * 4 + r ];

		item.mesh = shape.mesh;
		row.made = one.made;
		row.made.lit [ 1 ] = 0.0f;
		row.first_point = shape.first_point;
		row.first_index = shape.first_index;
		row.look = static_cast < uint32_t > ( look );
		state.items.push ( item );
		state.rows.push ( row );

	}

	found.draws.clear ( );

	return around_build ( state, list );

}

bool graphics::around_casts ( mesh_drawer& drawer, around_state& state, const mesh_item& item ) {

	if ( !item.casts || ( item.layers & state.casters ) == 0 || materials_blend ( drawer, item ) != MESH_BLEND_OPAQUE )
		return false;

	const material_slot* look = materials_find ( drawer, item.material );
	bool lacks = item.sheet.get ( ) || item.round || item.liquid || ( look && ( look->look.cutout > 0.0f || look->sway > 0.0f || look->flutter > 0.0f ) );
	int32_t slot = -1;

	if ( !lacks && meshes_file_here ( drawer, item, true, MESH_BLEND_OPAQUE, slot ) ) {

		lacks = drawer.files [ slot ].skinning.skinned;

		for ( const models::model_part& part : drawer.files [ slot ].parts )
			lacks = lacks || ( !look && part.cutout > 0.0f );

	}

	state.lacking = state.lacking || lacks;

	return !lacks;

}

bool graphics::around_near ( const float* low, const float* high, const float* model, const float* eye, float reach ) {

	float middle [ 3 ];
	float far = reach + repeats_reach ( low, high, model, middle );
	float away = 0.0f;

	for ( int32_t c = 0; c < 3; c++ )
		away += ( middle [ c ] - eye [ c ] ) * ( middle [ c ] - eye [ c ] );

	return away <= far * far;

}

void graphics::around_solid ( mesh_drawer& drawer, const mesh_item& item, repeat_draw& out ) {

	const solid_range& range = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( item.shape ) ];

	out.slot = -1;
	out.paint = materials_paint ( drawer, item.material );
	out.points = drawer.points;
	out.look = meshes_apart ( item ) ? meshes_item_set ( drawer, item, false ) : meshes_plain_set ( drawer, false );
	out.first_index = range.first_index;
	out.index_count = range.index_count;
	out.made = meshes_instance ( item );

}

void graphics::around_kept ( mesh_drawer& drawer, const float* eye, const double* origin, float reach, const solid_batch& from, uint32_t layers ) {

	for ( int32_t b = 0; b < from.used; b++ ) {

		const solid_block& block = from.blocks [ b ];

		for ( int32_t i = 0; i < block.spots.count ( ); i++ ) {

			const solid_spot& spot = block.spots [ i ];
			const solid_look& look = block.looks [ i ];

			if ( ( ( drawer.repeats.cut.sees >> spot.layer ) & 1u ) == 0 || ( look.layers & layers ) == 0 )
				continue;

			gpu::bind_set set = drawer.kept_looks [ spot.material ];
			float far = reach + spot.radius;
			float away = 0.0f;
			float place [ 3 ];

			for ( int32_t c = 0; c < 3; c++ ) {

				place [ c ] = static_cast < float > ( spot.place [ c ] - origin [ c ] );
				away += ( place [ c ] - eye [ c ] ) * ( place [ c ] - eye [ c ] );

			}

			if ( !set.value || away > far * far )
				continue;

			mesh_item item;

			stock::bytes_copy ( item.model, look.turn, 12 );
			stock::bytes_copy ( item.model + 4, look.turn + 3, 12 );
			stock::bytes_copy ( item.model + 8, look.turn + 6, 12 );
			stock::bytes_copy ( item.model + 12, place, 12 );
			stock::bytes_copy ( item.color, look.color, 16 );
			stock::bytes_copy ( item.own, look.own, 16 );
			item.shape = spot.shape;
			item.metal = look.metal;
			item.rough = look.rough;
			item.layers = look.layers;

			repeat_draw& made = drawer.repeats.draws.push ( repeat_draw ( ) );

			around_solid ( drawer, item, made );
			made.look = set;
			made.paint = spot.material > 0 ? materials_paint ( drawer, from.materials [ spot.material ] ) : -1;

		}

	}

}

int32_t graphics::around_look_of ( around_state& state, const repeat_draw& of ) {

	for ( int32_t i = state.looks.count ( ) - 1; i >= 0; i-- )
		if ( state.looks [ i ].set.value == of.look.value && state.looks [ i ].paint == of.paint )
			return i;

	if ( state.looks.count ( ) == AROUND_LOOKS_MOST )
		return -1;

	state.looks.push ( { of.look, of.paint } );

	return state.looks.count ( ) - 1;

}

bool graphics::around_build ( around_state& state, gpu::commands list ) {

	int32_t count = state.items.count ( );

	if ( ( !state.pool.points.data.value && !pools_grow ( state.pool, list, state.pool.points, 1 ) ) || ( !state.pool.indices.data.value && !pools_grow ( state.pool, list, state.pool.indices, 1 ) ) )
		return false;

	if ( !state.scene.value || state.room < count ) {

		int32_t room = state.room > 0 ? state.room : AROUND_FIRST_ITEMS;

		while ( room < count )
			room *= 2;

		gpu::ray_scene_destroy ( state.pool.on, state.scene );
		state.scene = gpu::ray_scene_make ( state.pool.on, room, "mirrored things" );
		state.room = room;

	}

	return gpu::ray_scene_build ( list, state.scene, state.items.data ( ), count );

}