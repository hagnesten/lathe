#include "navigation/building/regions/regions.h"
#include "stock/math/scalar/scalar.h"

bool navigation::regions_inside ( const open_field& field, int32_t x, int32_t z ) {

	return x >= field.border && z >= field.border && x < field.width - field.border && z < field.depth - field.border;

}

int32_t navigation::regions_build ( open_field& field, int32_t least_area ) {

	int32_t next = 1;

	for ( open_span& one : field.spans )
		one.region = REGIONS_NONE;

	regions_border ( field );
	regions_sweep ( field, next );
	regions_islands ( field, least_area );

	return regions_renumber ( field );

}

void navigation::regions_border ( open_field& field ) {

	if ( field.border <= 0 )
		return;

	for ( int32_t z = 0; z < field.depth; z++ ) {

		for ( int32_t x = 0; x < field.width; x++ ) {

			if ( regions_inside ( field, x, z ) )
				continue;

			int32_t side = x < field.border ? 0 : x >= field.width - field.border ? 2 : z < field.border ? 3 : 1;
			int32_t column = x + z * field.width;

			for ( int32_t i = field.firsts [ column ]; i < field.firsts [ column ] + field.counts [ column ]; i++ )
				if ( field.spans [ i ].area != 0 )
					field.spans [ i ].region = static_cast < uint16_t > ( REGIONS_BORDER | ( side + 1 ) );

		}

	}

}

void navigation::regions_sweep ( open_field& field, int32_t& next ) {

	stock::list < open_span >& spans = field.spans;
	stock::list < int32_t > sweep_of;
	stock::list < region_sweep > sweeps;
	stock::list < int32_t > below_count;
	stock::list < int32_t > row;
	stock::list < int32_t > touched;

	sweep_of.fill ( spans.count ( ), -1 );
	below_count.fill ( 64, 0 );

	for ( int32_t z = field.border; z < field.depth - field.border; z++ ) {

		sweeps.clear ( );
		row.clear ( );
		touched.clear ( );

		for ( int32_t x = field.border; x < field.width - field.border; x++ ) {

			int32_t column = x + z * field.width;

			for ( int32_t i = field.firsts [ column ]; i < field.firsts [ column ] + field.counts [ column ]; i++ ) {

				const open_span& one = spans [ i ];

				if ( one.area == 0 || one.region != REGIONS_NONE )
					continue;

				int32_t sweep = -1;
				int32_t left = one.links [ 0 ];

				if ( left != OPENINGS_NONE && x - 1 >= field.border && spans [ left ].area == one.area && sweep_of [ left ] >= 0 )
					sweep = sweep_of [ left ];

				if ( sweep < 0 ) {

					sweeps.push ( region_sweep ( ) );
					sweep = sweeps.count ( ) - 1;

				}

				sweep_of [ i ] = sweep;
				row.push ( i );

				int32_t down = one.links [ 3 ];

				if ( down == OPENINGS_NONE || z - 1 < field.border )
					continue;

				int32_t region = spans [ down ].region;

				if ( region == REGIONS_NONE || ( region & REGIONS_BORDER ) != 0 || spans [ down ].area != one.area )
					continue;

				while ( below_count.count ( ) <= region )
					below_count.push ( 0 );

				if ( below_count [ region ] == 0 )
					touched.push ( region );

				below_count [ region ]++;

				region_sweep& joined = sweeps [ sweep ];

				if ( joined.below == REGIONS_NONE || joined.below == region ) {

					joined.below = region;
					joined.samples++;

				} else {

					joined.below = REGIONS_MIXED;

				}

			}

		}

		for ( region_sweep& one : sweeps ) {

			if ( one.below != REGIONS_NONE && one.below != REGIONS_MIXED && below_count [ one.below ] == one.samples )
				one.id = one.below;
			else if ( next < REGIONS_BORDER - 1 )
				one.id = next++;
			else
				one.id = REGIONS_NONE;

		}

		for ( int32_t i : row )
			spans [ i ].region = static_cast < uint16_t > ( sweeps [ sweep_of [ i ] ].id );

		for ( int32_t region : touched )
			below_count [ region ] = 0;

	}

}

void navigation::regions_islands ( open_field& field, int32_t least_area ) {

	stock::list < open_span >& spans = field.spans;
	stock::list < uint8_t > seen;
	stock::list < int32_t > members;
	stock::list < int32_t > waiting;

	seen.fill ( spans.count ( ), 0 );

	for ( int32_t start = 0; start < spans.count ( ); start++ ) {

		int32_t region = spans [ start ].region;

		if ( seen [ start ] || region == REGIONS_NONE || ( region & REGIONS_BORDER ) != 0 )
			continue;

		bool touches = false;

		members.clear ( );
		waiting.clear ( );
		waiting.push ( start );
		seen [ start ] = 1;

		while ( !waiting.empty ( ) ) {

			int32_t at = waiting.back ( );

			waiting.pop ( );
			members.push ( at );

			for ( int32_t d = 0; d < 4; d++ ) {

				int32_t other = spans [ at ].links [ d ];

				if ( other == OPENINGS_NONE )
					continue;

				int32_t other_region = spans [ other ].region;

				if ( ( other_region & REGIONS_BORDER ) != 0 ) {

					touches = true;

					continue;

				}

				if ( other_region == REGIONS_NONE || seen [ other ] )
					continue;

				seen [ other ] = 1;
				waiting.push ( other );

			}

		}

		if ( members.count ( ) < least_area && !touches )
			for ( int32_t at : members )
				spans [ at ].region = REGIONS_NONE;

	}

}

int32_t navigation::regions_renumber ( open_field& field ) {

	stock::list < int32_t > given;
	int32_t next = 1;

	given.fill ( REGIONS_BORDER, 0 );

	for ( open_span& one : field.spans ) {

		if ( one.region == REGIONS_NONE || ( one.region & REGIONS_BORDER ) != 0 )
			continue;

		if ( given [ one.region ] == 0 )
			given [ one.region ] = next++;

		one.region = static_cast < uint16_t > ( given [ one.region ] );

	}

	return next;

}