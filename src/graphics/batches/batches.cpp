#include "graphics/batches/batches.h"
#include "graphics/grounds/grounds.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

constinit stock::atomic < uint64_t > graphics::batch_changes;

uint64_t graphics::batches_change ( ) {

	return batch_changes.add ( 1 ) + 1;

}

void graphics::batches_lay ( solid_batch& of ) {

	of.rooms = 0;

	for ( int32_t b = 0; b < of.used; b++ ) {

		solid_block& block = of.blocks [ b ];

		if ( block.first != of.rooms ) {

			block.first = of.rooms;
			block.change = batches_change ( );

		}

		of.rooms += block.room;

	}

	of.change = batches_change ( );

	if ( of.serial == 0 )
		of.serial = of.change;

}

int32_t graphics::batches_count ( const solid_batch& of ) {

	int32_t total = 0;

	for ( int32_t b = 0; b < of.used; b++ )
		total += of.blocks [ b ].spots.count ( );

	return total;

}

int32_t graphics::batches_material ( solid_batch& of, stock::name path ) {

	if ( of.materials.empty ( ) ) {

		of.materials.push ( stock::name ( ) );
		of.asked.push ( stock::name ( ) );

	}

	int32_t at = of.asked.find ( path );

	if ( at >= 0 || of.materials.count ( ) >= BATCH_MATERIALS_MOST )
		return stock::max ( at, 0 );

	of.materials.push ( path );
	of.asked.push ( path );

	return of.materials.count ( ) - 1;

}

const graphics::solid_block* graphics::batches_block ( const solid_batch& of, uint32_t row ) {

	int32_t from = 0;
	int32_t to = of.used;

	while ( to - from > 1 ) {

		int32_t middle = ( from + to ) / 2;

		if ( static_cast < uint32_t > ( of.blocks [ middle ].first ) <= row )
			from = middle;
		else
			to = middle;

	}

	return &of.blocks [ from ];

}

void graphics::batches_cut ( const float* matrix, const float* eye, float pixels_high, solid_cut& out ) {

	const int32_t rows [ BATCH_PLANES ] = { 0, 0, 1, 1, 2, 2 };

	for ( int32_t p = 0; p < BATCH_PLANES; p++ ) {

		float side = p % 2 == 0 ? 1.0f : -1.0f;
		float whole = p == 4 ? 0.0f : 1.0f;
		float* plane = out.planes [ p ];

		for ( int32_t i = 0; i < 4; i++ )
			plane [ i ] = matrix [ i * 4 + 3 ] * whole + matrix [ i * 4 + rows [ p ] ] * side;

		float length = stock::sqrt ( plane [ 0 ] * plane [ 0 ] + plane [ 1 ] * plane [ 1 ] + plane [ 2 ] * plane [ 2 ] );

		for ( int32_t i = 0; length > 0.0f && i < 4; i++ )
			plane [ i ] /= length;

	}

	for ( int32_t i = 0; i < 3; i++ )
		out.eye [ i ] = eye [ i ];

	float up = stock::sqrt ( matrix [ 1 ] * matrix [ 1 ] + matrix [ 5 ] * matrix [ 5 ] + matrix [ 9 ] * matrix [ 9 ] );
	bool deep = matrix [ 3 ] != 0.0f || matrix [ 7 ] != 0.0f || matrix [ 11 ] != 0.0f;
	float allowed = BATCH_ERROR_PIXELS * 2.0f / ( up * pixels_high );

	out.slack = deep ? 0.0f : allowed;
	out.slack_far = deep ? allowed : 0.0f;

	for ( int32_t level = 0; level < SOLIDS_LEVELS; level++ )
		out.flatness [ level ] = solids_flatness ( level );

	out.hides = nullptr;
	out.only = nullptr;

}

bool graphics::batches_seen ( const solid_cut& cut, const float* middle, float radius ) {

	for ( const float* plane : cut.planes )
		if ( plane [ 0 ] * middle [ 0 ] + plane [ 1 ] * middle [ 1 ] + plane [ 2 ] * middle [ 2 ] + plane [ 3 ] < -radius )
			return false;

	if ( cut.beyond ) {

		cut.beyond->told [ 0 ]++;

		for ( int32_t p = 0; p < cut.beyond->count; p++ ) {

			const float* plane = cut.beyond->planes [ p ];

			if ( plane [ 0 ] * middle [ 0 ] + plane [ 1 ] * middle [ 1 ] + plane [ 2 ] * middle [ 2 ] + plane [ 3 ] < -radius ) {

				cut.beyond->told [ 1 ]++;

				return false;

			}

		}

	}

	return !cut.hides || !shrouding_hides ( *cut.hides, middle, radius );

}

void graphics::batches_shroud ( const solid_batch& from, const double* origin, const solid_cut& cut, const stock::list < bool >& walls, shroud& out ) {

	for ( int32_t b = 0; b < from.used; b++ ) {

		const solid_block& block = from.blocks [ b ];

		for ( int32_t r = 0; r < block.spots.count ( ); r++ ) {

			const solid_spot& spot = block.spots [ r ];

			if ( spot.shape != solid::CUBE || ( ( cut.sees >> spot.layer ) & 1u ) == 0 || !walls [ spot.material ] )
				continue;

			shroud_box box;

			box.middle = { static_cast < float > ( spot.place [ 0 ] - origin [ 0 ] ), static_cast < float > ( spot.place [ 1 ] - origin [ 1 ] ), static_cast < float > ( spot.place [ 2 ] - origin [ 2 ] ) };

			if ( !batches_seen ( cut, &box.middle.x, spot.radius ) )
				continue;

			const float* turn = block.looks [ r ].turn;

			for ( int32_t c = 0; c < 3; c++ )
				box.sides [ c ] = { turn [ c * 3 ], turn [ c * 3 + 1 ], turn [ c * 3 + 2 ] };

			shrouding_offer ( out, box );

		}

	}

}

int32_t graphics::batches_level ( const solid_cut& cut, solid shape, float radius, float away ) {

	if ( !solids_round ( shape ) )
		return 0;

	float allowed = cut.slack + cut.slack_far * stock::max ( away - radius, 0.0f );
	int32_t level = SOLIDS_LEVELS - 1;

	while ( level > 0 && cut.flatness [ level ] * radius > allowed )
		level--;

	return level;

}

void graphics::batches_pick ( const solid_batch& from, const double* origin, const solid_cut& cut, solid_picks& out ) {

	while ( out.groups.count ( ) < stock::max ( from.materials.count ( ), 1 ) )
		out.groups.push ( solid_group ( ) );

	for ( solid_group& group : out.groups ) {

		group.total = 0;

		for ( auto& level : group.found )
			for ( stock::list < uint32_t >& found : level )
				found.clear ( );

	}

	out.total = 0;

	for ( int32_t b = 0; b < from.used; b++ ) {

		const stock::list < solid_spot >& spots = from.blocks [ b ].spots;

		if ( cut.part && !grounds_block_here ( *cut.part, b ) )
			continue;

		for ( int32_t r = 0; r < spots.count ( ); r++ ) {

			const solid_spot& spot = spots [ r ];

			if ( ( ( cut.sees >> spot.layer ) & 1u ) == 0 || ( cut.only && !( *cut.only ) [ spot.material ] ) || ( cut.part && grounds_moves ( *cut.part, b, r ) != cut.part->moving ) )
				continue;

			float x = static_cast < float > ( spot.place [ 0 ] - origin [ 0 ] );
			float y = static_cast < float > ( spot.place [ 1 ] - origin [ 1 ] );
			float z = static_cast < float > ( spot.place [ 2 ] - origin [ 2 ] );
			const float middle [ 3 ] = { x, y, z };

			if ( !batches_seen ( cut, middle, spot.radius + cut.reach ) )
				continue;

			float dx = x - cut.eye [ 0 ];
			float dy = y - cut.eye [ 1 ];
			float dz = z - cut.eye [ 2 ];
			int32_t level = batches_level ( cut, spot.shape, spot.radius, stock::sqrt ( dx * dx + dy * dy + dz * dz ) );

			solid_group& group = out.groups [ spot.material ];

			group.found [ level ] [ static_cast < int32_t > ( spot.shape ) ].push ( static_cast < uint32_t > ( from.blocks [ b ].first + r ) );
			group.total++;
			out.total++;

		}

	}

}