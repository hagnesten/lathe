#include "play/camerawork/gathering/gathering.h"
#include "world/links/smoothing/smoothing.h"
#include "world/links/transforms/transforms.h"
#include "world/queries/queries.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool play::gathering_read ( const world::world& in, world::entity one, lathe::gather_2d& out ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.gather_2d );

	if ( !cell )
		return false;

	stock::bytes_copy ( &out, cell, sizeof ( out ) );

	return true;

}

play::gathering_box play::gathering_around ( world::world& in, uint32_t group ) {

	gathering_box made;
	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.gathered_2d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::gathered_2d one;

			stock::bytes_copy ( &one, world::world_read ( in, chunk.ids [ r ], in.types.gathered_2d ), sizeof ( one ) );

			if ( one.group != group || !world::transforms_placed ( in, chunk.ids [ r ] ) )
				continue;

			world::placed_transform placed = world::transforms_world ( in, chunk.ids [ r ] );
			double half_x = stock::abs ( one.size.x * placed.scale.x ) * 0.5;
			double half_y = stock::abs ( one.size.y * placed.scale.y ) * 0.5;
			bool first = made.held == 0;

			made.left = first ? placed.position.x - half_x : stock::min ( made.left, placed.position.x - half_x );
			made.right = first ? placed.position.x + half_x : stock::max ( made.right, placed.position.x + half_x );
			made.bottom = first ? placed.position.y - half_y : stock::min ( made.bottom, placed.position.y - half_y );
			made.top = first ? placed.position.y + half_y : stock::max ( made.top, placed.position.y + half_y );
			made.held++;

		}

	}

	return made;

}

bool play::gathering_aim ( world::world& in, world::entity camera, float step, stock::vector3d& at ) {

	lathe::gather_2d gather;

	if ( !gathering_read ( in, camera, gather ) )
		return false;

	gathering_box box = gathering_around ( in, gather.group );
	lathe::vector2 wanted = { static_cast < float > ( box.right - box.left ), static_cast < float > ( box.top - box.bottom ) };
	float share = gather.held > 0 && gather.settle > 0.0f ? 1.0f - stock::exp ( -GATHERING_CATCH * step / gather.settle ) : 1.0f;

	if ( box.held > 0 ) {

		lathe::vector2 last = gather.span;

		gather.span.x += ( wanted.x - gather.span.x ) * share;
		gather.span.y += ( wanted.y - gather.span.y ) * share;
		gather.before = gather.held > 0 ? last : gather.span;
		gather.held = box.held;
		at.x = ( box.left + box.right ) * 0.5;
		at.y = ( box.bottom + box.top ) * 0.5;

	} else
		gather.before = gather.span;

	stock::bytes_copy ( world::world_write ( in, camera, in.types.gather_2d ), &gather, sizeof ( gather ) );

	return box.held > 0;

}

float play::gathering_height ( const world::world& in, world::entity camera, float height, float aspect ) {

	lathe::gather_2d gather;

	if ( !gathering_read ( in, camera, gather ) || gather.held == 0 || aspect <= 0.0f )
		return height;

	float blend = in.smooth ? in.smooth->blend : 1.0f;
	float edge = stock::max ( gather.edge, 0.0f ) * 2.0f;
	float wide = gather.before.x + ( gather.span.x - gather.before.x ) * blend + edge;
	float tall = gather.before.y + ( gather.span.y - gather.before.y ) * blend + edge;
	float least = stock::max ( gather.least, 0.01f );

	return stock::clamp ( stock::max ( tall, wide / aspect ), least, stock::max ( gather.most, least ) );

}