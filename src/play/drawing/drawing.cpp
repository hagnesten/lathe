#include "play/drawing/drawing.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/resources/resources.h"
#include "world/queries/queries.h"
#include "world/lines/lines.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"

void play::drawing_add ( world::schedule& plan, code::module_output* output ) {

	if ( world::schedule_find ( plan, DRAWING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( DRAWING_SYSTEM );
	made.when = world::phase::DRAW;
	made.run = drawing_shapes;
	made.given = output;
	made.module = -1;
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::drawing_shapes ( world::system_context& context ) {

	world::world& in = *context.in;
	const code::module_output* output = static_cast < const code::module_output* > ( context.record->given );
	const uint8_t* seen = world::resource_read ( in, in.types.view );

	if ( !output || !output->shape || !seen || in.types.shape_2d < 0 )
		return;

	lathe::view facts;

	stock::bytes_copy ( &facts, seen, sizeof ( lathe::view ) );

	if ( facts.width <= 0 || facts.height <= 0 )
		return;

	stock::list < drawing_item > items;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.shape_2d, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			drawing_item item;

			item.one = chunk.ids [ r ];
			item.placed = drawing_place ( in, item.one );
			item.key = world::scene_key ( in, item.one );
			items.push ( item );

		}

	}

	stock::sort_stable ( items, [ ] ( const drawing_item& a, const drawing_item& b ) {

		if ( a.placed.position.z != b.placed.position.z )
			return a.placed.position.z < b.placed.position.z;

		return a.key < b.key;

	} );

	drawing_camera camera = drawing_find_camera ( in );

	for ( const drawing_item& item : items )
		output->shape ( output->given, drawing_shape ( in, item, camera, static_cast < float > ( facts.width ), static_cast < float > ( facts.height ) ) );

}

world::placed_transform play::drawing_place ( const world::world& in, world::entity one ) {

	world::entity chain [ DRAWING_DEPTH ];
	int32_t count = 0;

	for ( world::entity at = one; at.valid ( ) && count < DRAWING_DEPTH; at = world::hierarchy_parent ( in, at ) )
		chain [ count++ ] = at;

	world::placed_transform placed;

	for ( int32_t i = count - 1; i >= 0; i-- )
		placed = world::transforms_combine ( placed, world::transforms_local ( in, chain [ i ] ) );

	return placed;

}

play::drawing_camera play::drawing_find_camera ( world::world& in ) {

	drawing_camera found;

	if ( in.types.camera_2d < 0 )
		return found;

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	uint64_t best = 0;
	bool any = false;

	world::query_add ( all, in.types.camera_2d, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			uint64_t key = world::scene_key ( in, one );

			if ( any && key >= best )
				continue;

			world::placed_transform placed = drawing_place ( in, one );
			float height = DRAWING_HEIGHT;

			stock::bytes_copy ( &height, world::world_read ( in, one, in.types.camera_2d ), 4 );
			found.x = placed.position.x;
			found.y = placed.position.y;
			found.height = height > 0.0f ? height : DRAWING_HEIGHT;
			best = key;
			any = true;

		}

	}

	return found;

}

float play::drawing_turn ( const stock::quaternion& rotation ) {

	return 2.0f * stock::atan2 ( rotation.z, rotation.w );

}

lathe::shape play::drawing_shape ( const world::world& in, const drawing_item& item, const drawing_camera& camera, float width, float height ) {

	lathe::shape made;
	const uint8_t* cell = world::world_read ( in, item.one, in.types.shape_2d );
	uint32_t kind = 0;
	float scale = height / camera.height;

	if ( cell ) {

		stock::bytes_copy ( &kind, cell, 4 );
		stock::bytes_copy ( made.color, cell + 4, 16 );

	}

	made.kind = kind == lathe::SHAPE_2D_CIRCLE ? lathe::shape_kind::ELLIPSE : lathe::shape_kind::BOX;
	made.center [ 0 ] = width * 0.5f + static_cast < float > ( item.placed.position.x - camera.x ) * scale;
	made.center [ 1 ] = height * 0.5f - static_cast < float > ( item.placed.position.y - camera.y ) * scale;
	made.size [ 0 ] = stock::abs ( item.placed.scale.x ) * scale;
	made.size [ 1 ] = stock::abs ( item.placed.scale.y ) * scale;
	made.angle = -drawing_turn ( item.placed.rotation );

	return made;

}