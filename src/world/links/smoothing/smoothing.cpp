#include "world/links/smoothing/smoothing.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"

void world::smoothing_capture ( smoothing& into, world& in ) {

	uint64_t since = into.edition == in.edition ? into.tick : 0;
	bool turned = transforms_any_touched ( in, since );
	const int32_t kinds [ 2 ] = { in.types.position, in.types.position_2d };

	if ( into.edition != in.edition )
		into.before.clear ( );

	into.edition = in.edition;
	into.tick = in.tick;

	if ( into.before.count ( ) < in.entities.slots.count ( ) )
		into.before.resize ( in.entities.slots.count ( ) );

	if ( !turned )
		return;

	for ( int32_t kind : kinds ) {

		query_walk walk;
		query_chunk chunk;

		while ( query_each ( in, kind, walk, chunk ) ) {

			const table& rows = in.tables [ chunk.table_index ];
			bool held = table_column_of ( rows, in.types.parent ) != TABLE_NO_COLUMN;

			if ( !held && !transforms_touched ( in, rows, rows.chunks [ chunk.chunk ], since ) )
				continue;

			for ( int32_t r = 0; r < chunk.count; r++ ) {

				entity one = chunk.ids [ r ];
				smoothing_entry& kept = into.before [ static_cast < int32_t > ( one.index ) ];

				kept.generation = one.generation;
				kept.placed = transforms_world ( in, one );
				into.captured++;

			}

		}

	}

}

void world::smoothing_exact ( smoothing& into, const stock::list < entity >& moved ) {

	for ( entity one : moved ) {

		int32_t at = static_cast < int32_t > ( one.index );

		if ( at >= into.exact.count ( ) )
			into.exact.resize ( at + 1 );

		into.exact [ at ] = one.generation;

	}

}

bool world::smoothing_is_exact ( const world& in, const smoothing& of, entity one ) {

	for ( ; one.valid ( ); one = hierarchy_parent ( in, one ) ) {

		int32_t at = static_cast < int32_t > ( one.index );

		if ( at < of.exact.count ( ) && of.exact [ at ] == one.generation )
			return true;

	}

	return false;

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

	return smoothing_from ( in, one, transforms_world ( in, one ) );

}

world::placed_transform world::smoothing_from ( const world& in, entity one, const placed_transform& now ) {

	const smoothing* smooth = in.smooth;

	if ( !smooth || smooth->blend >= 1.0f || static_cast < int32_t > ( one.index ) >= smooth->before.count ( ) )
		return now;

	const smoothing_entry& kept = smooth->before [ static_cast < int32_t > ( one.index ) ];

	if ( kept.generation != one.generation || smoothing_is_exact ( in, *smooth, one ) )
		return now;

	return smoothing_mix ( kept.placed, now, smooth->blend );

}