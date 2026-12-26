#include "graphics/traced/around/around.h"
#include "graphics/liquids/liquids.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/modeling/modeling.h"
#include "graphics/wind/wind.h"
#include "models/materials/materials.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "tools/profiler/marks/marks.h"

bool graphics::around_begin ( around_state& state, gpu::device on, bool own ) {

	pools_begin ( state.pool, on );
	state.pool.walk = &state.walk;
	sheeting_begin ( state.sheeting, on );

	return walking_begin ( state.walk, on, own ) && bending_begin ( state.bending, on );

}

void graphics::around_end ( around_state& state ) {

	gpu::ray_scene_destroy ( state.pool.on, state.scene );
	bending_end ( state.bending, state.pool );
	sheeting_end ( state.sheeting, state.pool );
	pools_end ( state.pool );
	walking_end ( state.walk );
	state = around_state ( );

}

bool graphics::around_gather ( mesh_drawer& drawer, around_state& state, gpu::commands list, const float* eye, const double* origin, float reach, const solid_batch* standing, const mesh_item* items, int32_t count, uint32_t sees ) {

	tools::mark_scope marked ( "mirrored things", tools::mark_group::PASS );
	repeat_state& found = drawer.repeats;
	const float low [ 3 ] = { -0.5f, -0.5f, -0.5f };
	const float high [ 3 ] = { 0.5f, 0.5f, 0.5f };

	walking_turn ( state.walk );
	pools_turn ( state.pool );
	bending_turn ( state.bending, state.pool );
	sheeting_turn ( state.sheeting, state.pool );
	found.draws.clear ( );
	found.cut = solid_cut ( );
	found.cut.sees = sees;
	drawer.details = detail_view ( );
	state.items.clear ( );
	state.rows.clear ( );
	state.looks.clear ( );
	state.lacking = false;
	state.glassy = false;
	state.cut = false;

	for ( int32_t i = 0; i < count; i++ )
		if ( items [ i ].sheet.get ( ) )
			sheeting_keep ( state.sheeting, state.pool, items [ i ].sheet.get ( )->key );

	for ( int32_t i = 0; i < count; i++ ) {

		const mesh_item& one = items [ i ];
		int32_t slot = -1;

		if ( state.casting && !around_casts ( drawer, state, one ) )
			continue;

		if ( one.round || !around_takes ( drawer, state, one ) )
			continue;

		if ( one.sheet.get ( ) ) {

			if ( !around_sheet ( drawer, state, list, one, eye, reach ) )
				return false;

			continue;

		}

		if ( !one.file.empty ( ) ) {

			if ( modeling_here ( drawer, one, false, materials_blend ( drawer, one ), slot ) && around_near ( drawer.files [ slot ].low, drawer.files [ slot ].high, one.model, eye, reach ) && ( !repeats_gather ( drawer, items, i, slot, false ) || !around_bent ( drawer, state, list, one, slot, eye ) ) )
				return false;

			continue;

		}

		repeat_draw made;

		if ( !around_near ( low, high, one.model, eye, reach ) )
			continue;

		around_solid ( drawer, one, made );
		liquids_fill ( one, low, high, made.made );
		wind_place ( drawer, one, -0.5f, one.shape == solid::PLANE ? -0.5f : 0.5f, made.made );
		made.item = i;

		if ( made.look.value )
			found.draws.push ( made );

	}

	if ( standing ) {

		if ( !( state.clear ? around_clear_looks ( drawer, *standing ) : materials_sets ( drawer, *standing, false ) ) )
			return false;

		around_kept ( drawer, eye, origin, reach, *standing, state.casting ? state.casters : MESH_LAYERS_ALL, state.clear );

	}

	around_winds ( drawer, state, eye, standing, items );

	for ( repeat_draw& one : found.draws ) {

		if ( one.left && state.casting ) {

			state.lacking = true;

			continue;

		}

		bool solid = one.slot < 0;
		gpu::buffer points = solid ? drawer.points : drawer.files [ one.slot ].points;
		gpu::buffer indices = solid ? drawer.indices : drawer.files [ one.slot ].indices;
		stock::name material = around_material ( one, standing, items );
		pool_find shape;
		bool here = one.blows || one.points.value != points.value ? around_shaped ( drawer, state, list, one.item >= 0 ? &items [ one.item ] : nullptr, material, one, shape ) : pools_take ( state.pool, list, points, indices, one.first_index, one.index_count, shape );

		if ( one.item >= 0 )
			one.whole = materials_blend ( drawer, items [ one.item ] ) == MESH_BLEND_OPAQUE;

		if ( state.clear && one.item >= 0 ) {

			one.pours = items [ one.item ].liquid;
			one.fronts = !one.pours && !one.whole && materials_sides ( drawer, items [ one.item ] ) == static_cast < int32_t > ( models::material_sides::FRONT );

		}

		if ( here )
			around_put ( drawer, state, material, one, shape );

	}

	found.draws.clear ( );

	return ( state.clear && state.items.empty ( ) ) || around_build ( state, list );

}

stock::name graphics::around_material ( const repeat_draw& of, const solid_batch* standing, const mesh_item* items ) {

	if ( of.item >= 0 )
		return items [ of.item ].material;

	return of.item < -1 ? standing->materials [ -1 - of.item ] : stock::name ( );

}

bool graphics::around_sways ( const mesh_drawer& drawer, const material_slot* look, const mesh_instance& made, const float* eye, float& away ) {

	float reach = look && made.model [ 7 ] > 0.0f ? wind_reach ( drawer.wind, *look ) : 0.0f;

	away = 0.0f;

	for ( int32_t c = 0; c < 3; c++ )
		away += ( made.model [ 12 + c ] - eye [ c ] ) * ( made.model [ 12 + c ] - eye [ c ] );

	return reach > 0.0f && away <= reach * reach * AROUND_WIND_SEEN * AROUND_WIND_SEEN;

}

void graphics::around_winds ( mesh_drawer& drawer, around_state& state, const float* eye, const solid_batch* standing, const mesh_item* items ) {

	stock::list < repeat_draw >& draws = drawer.repeats.draws;
	int64_t triangles = state.bending.triangles;
	int32_t blown = 0;

	state.nearness.clear ( );
	state.blown.clear ( );

	for ( int32_t i = 0; i < draws.count ( ); i++ ) {

		float away = 0.0f;

		if ( !around_sways ( drawer, materials_find ( drawer, around_material ( draws [ i ], standing, items ) ), draws [ i ].made, eye, away ) )
			continue;

		uint32_t bits = 0;

		stock::bytes_copy ( &bits, &away, 4 );
		state.nearness.push ( bits );
		state.blown.push ( i );

	}

	stock::sort_by_keys ( state.nearness, state.blown );

	for ( int32_t i : state.blown ) {

		repeat_draw& one = draws [ i ];

		triangles += one.index_count / 3;
		one.blows = blown < AROUND_BLOWN_MOST && triangles <= BENDING_TRIANGLES_A_FRAME;
		one.left = !one.blows;
		blown++;

	}

}

bool graphics::around_bent ( mesh_drawer& drawer, around_state& state, gpu::commands list, const mesh_item& item, int32_t slot, const float* eye ) {

	const mesh_model_slot& file = drawer.files [ slot ];
	stock::list < stock::matrix4 > deltas;
	stock::list < float > weights;
	bend_from from;
	int32_t body = -1;

	if ( !file.skinning.skinned )
		return true;

	modeling_pose ( file, item, deltas );
	modeling_weights ( file, item, weights );
	from.slot = slot;
	from.key = skinning_hash ( skinning_hash ( 14695981039346656037ull, deltas.data ( ), static_cast < int64_t > ( deltas.count ( ) ) * 64 ), weights.data ( ), static_cast < int64_t > ( weights.count ( ) ) * 4 );
	from.key += shifting_key ( drawer, item );
	from.count = gpu::buffer_about ( drawer.on, file.skinning.bound )->size / POOLS_POINT_BYTES;
	from.bones = file.skinning.bones;
	from.first_joint = skinning_rows ( drawer.skinned, slot, meshes_pose_key ( item ), file.skinning, file.skins, file.nodes, deltas );
	from.joints = drawer.skinned.rows.buffer;

	const material_slot* worn = materials_find ( drawer, item.material );
	mesh_instance placed = meshes_instance ( item );
	float away = 0.0f;

	if ( wind_place ( drawer, item, file.low [ 1 ], file.high [ 1 ], placed ) && around_sways ( drawer, worn, placed, eye, away ) && blowing_fill ( drawer.wind, worn->sway, worn->flutter, placed, drawer.origin [ 1 ], from.blown ) ) {

		from.blows = true;
		from.key = skinning_hash ( from.key, &from.blown, BLOWING_BYTES );

	}

	if ( from.first_joint >= 0 && meshes_item_points ( drawer, slot, item, true, from.points, from.points_at ) )
		body = bending_body ( state.bending, state.pool, list, from );

	if ( body < 0 ) {

		state.lacking = state.lacking || state.casting;

		return true;

	}

	for ( const models::model_part& part : file.parts ) {

		repeat_draw made;
		mesh_part_look look;
		pool_find shape;
		detail_pick picks [ 2 ];

		if ( part.skin < 0 || !meshes_part_drawn ( item, part ) || details_pick ( part, 0.0f, drawer.details.fade, picks ) < 1 )
			continue;

		if ( !meshes_part_look ( drawer, file, part, item, false, look ) )
			return false;

		made.slot = slot;
		made.paint = materials_paint ( drawer, item.material );
		made.look = look.set;
		made.painted = look.painted;
		made.lamps = look.lamps;
		made.whole = materials_blend ( drawer, item ) == MESH_BLEND_OPAQUE;
		made.fronts = state.clear && !made.whole && materials_sides ( drawer, item ) == static_cast < int32_t > ( models::material_sides::FRONT );
		made.first_index = picks [ 0 ].first_index;
		made.index_count = picks [ 0 ].index_count;
		made.made = meshes_instance ( item );
		stock::bytes_copy ( made.made.color, look.color, 16 );
		stock::bytes_copy ( made.made.surface, look.surface, 16 );
		stock::bytes_copy ( made.made.glow, look.glow, 16 );

		if ( bending_shape ( state.bending, state.pool, list, body, file.indices, made.first_index, made.index_count, shape ) )
			around_put ( drawer, state, item.material, made, shape );
		else
			state.lacking = state.lacking || state.casting;

	}

	return true;

}

bool graphics::around_shaped ( mesh_drawer& drawer, around_state& state, gpu::commands list, const mesh_item* item, stock::name material, const repeat_draw& of, pool_find& out ) {

	const material_slot* worn = materials_find ( drawer, material );
	stock::list < float > weights;
	gpu::buffer indices = drawer.solid_corners;
	bend_from from;

	from.slot = of.slot;
	from.points = of.points;
	from.points_at = of.points_at;
	from.key = stock::hash_bytes ( &of.shifted, 8, 14695981039346656037ull );

	if ( of.slot >= 0 ) {

		const mesh_model_slot& file = drawer.files [ of.slot ];

		modeling_weights ( file, *item, weights );
		from.key = skinning_hash ( from.key, weights.data ( ), static_cast < int64_t > ( weights.count ( ) ) * 4 );
		from.count = gpu::buffer_about ( drawer.on, file.points )->size / POOLS_POINT_BYTES;
		indices = file.indices;

	} else {

		for ( const solid_range& one : drawer.solids.ranges [ 0 ] ) {

			if ( one.first_index != of.first_index )
				continue;

			from.points_at = static_cast < int64_t > ( one.first_point ) * POOLS_POINT_BYTES;
			from.count = one.point_count;
			from.key = skinning_hash ( from.key, &one.first_point, 4 );

		}

	}

	if ( of.blows && blowing_fill ( drawer.wind, worn->sway, worn->flutter, of.made, drawer.origin [ 1 ], from.blown ) ) {

		from.blows = true;
		from.key = skinning_hash ( from.key, &from.blown, BLOWING_BYTES );

	}

	int32_t body = bending_body ( state.bending, state.pool, list, from );
	bool here = body >= 0 && bending_shape ( state.bending, state.pool, list, body, indices, of.first_index, of.index_count, out );

	state.lacking = state.lacking || ( state.casting && !here );

	return here;

}

bool graphics::around_sheet ( mesh_drawer& drawer, around_state& state, gpu::commands list, const mesh_item& item, const float* eye, float reach ) {

	const mesh_sheet& sheet = *item.sheet.get ( );
	repeat_draw made;
	mesh_part_look look;
	pool_find shape;

	if ( sheet.corners.empty ( ) || meshes_carded ( drawer, item, false ) || !around_near ( sheet.low, sheet.high, item.model, eye, reach ) || !sheets_look ( drawer, item, false, made.made, look ) )
		return true;

	const sheet_place* place = sheets_put ( drawer, sheet );

	if ( !place )
		return false;

	made.paint = materials_paint ( drawer, item.material );
	made.look = look.set;
	made.painted = look.painted || !item.picture.empty ( );
	made.lamps = look.lamps;
	made.whole = materials_blend ( drawer, item ) == MESH_BLEND_OPAQUE;

	if ( sheeting_take ( state.sheeting, state.pool, list, sheet, *place, item.sheet_first, item.sheet_count > 0 ? item.sheet_count : sheet.corners.count ( ), shape ) )
		around_put ( drawer, state, item.material, made, shape );
	else
		state.lacking = state.lacking || state.casting;

	return true;

}

void graphics::around_throws ( const mesh_drawer& drawer, stock::name material, const repeat_draw& of, around_row& row ) {

	const material_slot* slot = materials_find ( drawer, material );
	material_values worn;

	if ( slot )
		materials_values ( slot->look, worn );

	bool painted = slot ? !slot->look.pictures [ 0 ].empty ( ) || !slot->look.code.empty ( ) : of.painted;
	bool lamps = slot ? !slot->look.pictures [ 3 ].empty ( ) : of.lamps;

	for ( int32_t c = 0; c < 3; c++ ) {

		row.matte [ c ] = row.made.color [ c ] * worn.color [ c ] * ( painted ? AROUND_PAINTED : 1.0f );
		row.shone [ c ] = ( row.made.glow [ c ] + worn.glow [ c ] ) * ( lamps ? AROUND_PAINTED : 1.0f );

	}

}

void graphics::around_put ( mesh_drawer& drawer, around_state& state, stock::name material, const repeat_draw& of, const pool_find& shape ) {

	gpu::ray_item item;
	around_row row;
	const material_slot* worn = materials_find ( drawer, material );
	bool cut = of.whole && !of.pours && ( of.made.surface [ 3 ] > 0.0f || ( worn && worn->look.cutout > 0.0f ) );

	if ( state.clear && of.whole && !of.pours && !cut )
		return;

	int32_t look = state.items.count ( ) < GPU_RAY_ITEMS_MOST ? around_look_of ( state, of ) : -1;

	if ( look < 0 )
		return;

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 4; c++ )
			item.place [ r * 4 + c ] = of.made.model [ c * 4 + r ];

	item.mesh = shape.mesh;
	row.made = of.made;
	row.made.lit [ 1 ] = 0.0f;
	row.first_point = shape.first_point;
	row.first_index = shape.first_index;
	row.look = static_cast < uint32_t > ( look );
	row.moved = state.clear ? ( of.pours ? AROUND_POURS : of.fronts ? AROUND_FRONTS : 0u ) | ( of.whole ? AROUND_WHOLE : 0u ) : ( shape.moved ? AROUND_MOVED : 0u ) | ( cut ? AROUND_CUT : 0u );
	state.cut = state.cut || cut;
	state.glassy = state.glassy || ( state.clear && materials_glass ( drawer, material ) );
	around_throws ( drawer, material, of, row );
	state.items.push ( item );
	state.rows.push ( row );

}

bool graphics::around_casts ( mesh_drawer& drawer, around_state& state, const mesh_item& item ) {

	if ( !item.casts || ( item.layers & state.casters ) == 0 || materials_blend ( drawer, item ) != MESH_BLEND_OPAQUE )
		return false;

	bool lacks = item.round || item.liquid || around_cuts ( drawer, item );

	state.lacking = state.lacking || lacks;

	return !lacks;

}

bool graphics::around_cuts ( mesh_drawer& drawer, const mesh_item& item ) {

	const material_slot* look = materials_find ( drawer, item.material );
	int32_t slot = -1;

	if ( look )
		return look->look.cutout > 0.0f;

	const models::model_part* part = item.sheet.get ( ) ? sheets_part ( drawer, item, slot ) : nullptr;

	if ( part )
		return part->cutout > 0.0f;

	if ( !item.file.empty ( ) && modeling_here ( drawer, item, false, MESH_BLEND_OPAQUE, slot ) )
		for ( const models::model_part& one : drawer.files [ slot ].parts )
			if ( one.cutout > 0.0f )
				return true;

	return false;

}

bool graphics::around_takes ( mesh_drawer& drawer, const around_state& state, const mesh_item& item ) {

	bool clear = item.liquid || materials_blend ( drawer, item ) != MESH_BLEND_OPAQUE;

	return clear == state.clear || ( state.clear && around_cuts ( drawer, item ) );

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
	out.painted = !item.picture.empty ( );

}

bool graphics::around_clear_looks ( mesh_drawer& drawer, const solid_batch& from ) {

	drawer.kept_looks.clear ( );

	for ( int32_t m = 0; m < stock::max ( from.materials.count ( ), 1 ); m++ ) {

		const material_slot* look = m > 0 ? materials_find ( drawer, from.materials [ m ] ) : nullptr;

		if ( !look || ( models::material_solid ( look->look ) && look->look.cutout <= 0.0f ) ) {

			drawer.kept_looks.push ( gpu::bind_set ( ) );

			continue;

		}

		drawer.kept_looks.push ( materials_set ( drawer, look->path, false ) );

		if ( !drawer.kept_looks.back ( ).value )
			return false;

	}

	return true;

}

void graphics::around_kept ( mesh_drawer& drawer, const float* eye, const double* origin, float reach, const solid_batch& from, uint32_t layers, bool clear ) {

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
			made.item = -1 - spot.material;
			made.paint = spot.material > 0 ? materials_paint ( drawer, from.materials [ spot.material ] ) : -1;

			if ( spot.material > 0 )
				item.material = from.materials [ spot.material ];

			made.whole = materials_blend ( drawer, item ) == MESH_BLEND_OPAQUE;
			wind_place ( drawer, item, -0.5f, item.shape == solid::PLANE ? -0.5f : 0.5f, made.made );

			if ( clear ) {

				made.fronts = !made.whole && materials_sides ( drawer, item ) == static_cast < int32_t > ( models::material_sides::FRONT );

			}

		}

	}

}

int32_t graphics::around_look_of ( around_state& state, const repeat_draw& of ) {

	for ( int32_t i = state.looks.count ( ) - 1; i >= 0; i-- )
		if ( state.looks [ i ].set.value == of.look.value && state.looks [ i ].paint == of.paint && state.looks [ i ].pours == of.pours )
			return i;

	if ( state.looks.count ( ) == AROUND_LOOKS_MOST )
		return -1;

	state.looks.push ( { of.look, of.paint, of.pours } );

	return state.looks.count ( ) - 1;

}

bool graphics::around_build ( around_state& state, gpu::commands list ) {

	int32_t count = state.items.count ( );

	if ( ( !state.pool.points.data.value && !pools_grow ( state.pool, list, state.pool.points, 1 ) ) || ( !state.pool.indices.data.value && !pools_grow ( state.pool, list, state.pool.indices, 1 ) ) )
		return false;

	if ( !state.walk.used && ( !state.scene.value || state.room < count ) ) {

		int32_t room = state.room > 0 ? state.room : AROUND_FIRST_ITEMS;

		while ( room < count )
			room *= 2;

		gpu::ray_scene_destroy ( state.pool.on, state.scene );
		state.scene = gpu::ray_scene_make ( state.pool.on, room, "mirrored things" );
		state.room = room;

	}

	return walking_scene ( state.walk, list, state.scene, state.items.data ( ), count );

}