#include "graphics/repeats/repeats.h"
#include "graphics/impostors/impostors.h"
#include "graphics/liquids/liquids.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/modeling/modeling.h"
#include "graphics/wind/wind.h"
#include "gpu/drawing/drawing.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

float graphics::repeats_reach ( const float* low, const float* high, const float* model, float* middle ) {

	float radius = 0.0f;

	for ( int32_t c = 0; c < 3; c++ )
		middle [ c ] = model [ 12 + c ];

	for ( int32_t a = 0; a < 3; a++ ) {

		float wide = 0.0f;

		for ( int32_t c = 0; c < 3; c++ ) {

			middle [ c ] += model [ a * 4 + c ] * ( low [ a ] + high [ a ] ) * 0.5f;
			wide += model [ a * 4 + c ] * model [ a * 4 + c ];

		}

		radius += stock::sqrt ( wide ) * ( high [ a ] - low [ a ] ) * 0.5f;

	}

	return radius;

}

bool graphics::repeats_out_of_view ( const mesh_drawer& drawer, const mesh_model_slot& file, const mesh_item& item ) {

	const material_slot* look = materials_find ( drawer, item.material );

	if ( !item.pose.empty ( ) || item.animated || !file.skinning.morphs.empty ( ) || ( look && ( look->shift >= 0 || look->sway + look->flutter > 0.0f ) ) )
		return false;

	float middle [ 3 ];
	float radius = repeats_reach ( file.low, file.high, item.model, middle );

	return !batches_seen ( drawer.repeats.cut, middle, radius );

}

bool graphics::repeats_alike ( const repeat_draw& a, const repeat_draw& b, const mesh_item* items ) {

	return a.slot == b.slot && a.paint == b.paint && a.thin == b.thin && a.points.value == b.points.value && a.points_at == b.points_at && a.look.value == b.look.value && a.first_index == b.first_index && a.index_count == b.index_count && items [ a.item ].liquid == items [ b.item ].liquid;

}

void graphics::repeats_group ( repeat_state& state, const mesh_item* items ) {

	int32_t size = 64;
	int32_t start = 0;

	while ( size < state.draws.count ( ) * 2 )
		size *= 2;

	state.groups.clear ( );
	state.places.fill ( size, -1 );

	for ( int32_t i = 0; i < state.draws.count ( ); i++ ) {

		repeat_draw& one = state.draws [ i ];
		const uint64_t parts [ 4 ] = { one.points.value, static_cast < uint64_t > ( one.points_at ), one.look.value, static_cast < uint64_t > ( one.first_index ) };
		int32_t at = static_cast < int32_t > ( stock::hash_bytes ( parts, sizeof ( parts ) ) & static_cast < uint64_t > ( size - 1 ) );

		while ( state.places [ at ] >= 0 && !repeats_alike ( state.draws [ state.groups [ state.places [ at ] ].first ], one, items ) )
			at = ( at + 1 ) & ( size - 1 );

		if ( state.places [ at ] < 0 ) {

			state.places [ at ] = state.groups.count ( );
			state.groups.push ( { i } );

		}

		one.group = state.places [ at ];
		state.groups [ one.group ].count++;

	}

	for ( repeat_group& group : state.groups ) {

		group.start = start;
		start += group.count;

	}

}
bool graphics::repeats_gather ( mesh_drawer& drawer, const mesh_item* items, int32_t at, int32_t slot, bool casters_only ) {

	const mesh_model_slot& file = drawer.files [ slot ];
	const mesh_item& item = items [ at ];
	repeat_state& state = drawer.repeats;
	repeat_draw made;

	if ( !state.all && repeats_out_of_view ( drawer, file, item ) ) {

		state.hidden++;

		return true;

	}

	made.item = at;
	made.slot = slot;
	made.paint = casters_only ? -1 : materials_paint ( drawer, item.material );
	made.shifted = shifting_key ( drawer, item );
	modeling_pose ( file, item, state.deltas );

	if ( !meshes_item_points ( drawer, slot, item, false, made.points, made.points_at ) ) {

		made.points = file.points;
		made.points_at = 0;

	}

	repeat_draw pictured = made;
	float far = casters_only ? 0.0f : impostors_take ( drawer, item, slot, pictured );

	if ( far > 0.0f )
		state.draws.push ( pictured );

	if ( far >= 1.0f )
		return true;

	for ( const models::model_part& part : file.parts ) {

		mesh_part_look look;
		detail_pick picks [ 2 ];

		if ( ( part.skin >= 0 && file.skinning.skinned ) || !meshes_part_drawn ( item, part ) )
			continue;

		made.made = meshes_instance ( item );

		if ( part.skin < 0 && part.node >= 0 && part.node < state.deltas.count ( ) ) {

			stock::matrix4 whole;

			stock::bytes_copy ( &whole, item.model, 64 );
			whole = whole * state.deltas [ part.node ];
			stock::bytes_copy ( made.made.model, &whole, 64 );

		}

		if ( !meshes_part_look ( drawer, file, part, item, casters_only, look ) )
			return false;

		made.part = static_cast < int32_t > ( &part - file.parts.data ( ) );
		made.look = look.set;
		made.thin = look.thin;
		made.painted = look.painted;
		made.lamps = look.lamps;
		stock::bytes_copy ( made.made.color, look.color, 16 );
		stock::bytes_copy ( made.made.surface, look.surface, 16 );
		stock::bytes_copy ( made.made.glow, look.glow, 16 );
		liquids_fill ( item, file.low, file.high, made.made );

		float allowed = details_allowed ( drawer.details, made.made.model, file.low, file.high );

		bool blows = wind_place ( drawer, item, file.low [ 1 ], file.high [ 1 ], made.made );
		bool skipped = false;

		if ( blows || made.shifted )
			allowed = 0.0f;

		if ( flakes_take ( drawer, item, file, made, blows, skipped ) || skipped )
			continue;

		int32_t picked = details_pick ( part, allowed, far > 0.0f ? 0.0f : drawer.details.fade, picks );

		if ( far > 0.0f )
			picks [ 0 ].share = -far;

		if ( part.level_count > 0 )
			trims_note ( drawer, slot, picks [ picked - 1 ].level );

		for ( int32_t d = 0; d < picked; d++ ) {

			made.made.lit [ 1 ] = static_cast < float > ( picks [ d ].level * 4 ) + picks [ d ].share;
			made.first_index = picks [ d ].first_index;
			made.index_count = picks [ d ].index_count;
			state.draws.push ( made );

		}

	}

	return true;

}

bool graphics::repeats_draw ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, bool casters_only ) {

	repeat_state& state = drawer.repeats;
	int32_t count = state.draws.count ( );
	int64_t offset = 0;

	if ( count == 0 )
		return true;

	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( count ) * MESH_INSTANCE_BYTES, offset );

	if ( !into || !gpu::vertices_set ( list, 1, drawer.instances.buffer, offset ) )
		return false;

	repeats_group ( state, items );

	for ( const repeat_draw& one : state.draws ) {

		repeat_group& group = state.groups [ one.group ];

		stock::bytes_copy ( into + static_cast < int64_t > ( group.start + group.filled++ ) * MESH_INSTANCE_BYTES, &one.made, MESH_INSTANCE_BYTES );

	}

	bool fine = true;

	for ( const repeat_group& group : state.groups ) {

		const repeat_draw& first = state.draws [ group.first ];

		fine = fine && ( casters_only ? holes_use ( drawer, list, items [ first.item ].material, hole_kind::MESH ) : meshes_part_paint ( drawer, list, items [ first.item ], first.thin ) ) && gpu::vertices_set ( list, 0, first.points, first.points_at ) && gpu::indices_set ( list, first.slot < 0 ? drawer.indices : drawer.files [ first.slot ].indices, 0, true );
		fine = fine && gpu::bind_set_use ( list, 2, first.look ) && gpu::draw_indexed ( list, first.index_count, group.count, first.first_index, 0, group.start );
		drawer.triangles += static_cast < int64_t > ( first.index_count / 3 ) * group.count;
		drawer.draws++;

	}

	return fine;

}