#include "world/links/smoothing/smoothing.h"
#include "world/queries/queries.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"

void world::smoothing_capture ( smoothing& into, world& in ) {

	int32_t slots = in.entities.slots.count ( );

	if ( into.before.count ( ) < slots )
		into.before.fill ( slots, smoothing_entry ( ) );

	for ( smoothing_entry& one : into.before )
		one.kept = false;

	if ( in.types.position < 0 )
		return;

	query all;
	query_walk walk;
	query_chunk chunk;

	query_add ( all, in.types.position, query_access::READ );

	while ( query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			entity one = chunk.ids [ r ];

			if ( static_cast < int32_t > ( one.index ) >= into.before.count ( ) )
				continue;

			smoothing_entry& kept = into.before [ static_cast < int32_t > ( one.index ) ];

			kept.generation = one.generation;
			kept.placed = transforms_world ( in, one );
			kept.kept = true;

		}

	}

}

world::placed_transform world::smoothing_mix ( const placed_transform& from, const placed_transform& to, float blend ) {

	placed_transform made = to;
	float amount = stock::clamp ( blend, 0.0f, 1.0f );

	made.position = stock::lerp ( from.position, to.position, static_cast < double > ( amount ) );
	made.rotation = stock::nlerp ( from.rotation, to.rotation, amount );
	made.scale = stock::lerp ( from.scale, to.scale, amount );

	return made;

}

world::placed_transform world::smoothing_place ( const world& in, entity one ) {

	placed_transform now = transforms_world ( in, one );
	const smoothing* smooth = in.smooth;

	if ( !smooth || smooth->blend >= 1.0f || static_cast < int32_t > ( one.index ) >= smooth->before.count ( ) )
		return now;

	const smoothing_entry& kept = smooth->before [ static_cast < int32_t > ( one.index ) ];

	if ( !kept.kept || kept.generation != one.generation )
		return now;

	return smoothing_mix ( kept.placed, now, smooth->blend );

}