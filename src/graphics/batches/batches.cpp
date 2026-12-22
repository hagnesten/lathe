#include "graphics/batches/batches.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

constinit stock::atomic < uint64_t > graphics::batch_changes;

int32_t graphics::batches_count ( const solid_batch& of ) {

	int32_t total = 0;

	for ( int32_t b = 0; b < of.used; b++ )
		total += of.blocks [ b ].spots.count ( );

	return total;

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

	for ( int32_t level = 0; level < SOLIDS_LEVELS; level++ )
		for ( int32_t shape = 0; shape < SOLIDS_COUNT; shape++ )
			out.found [ level ] [ shape ].clear ( );

	out.total = 0;

	for ( int32_t b = 0; b < from.used; b++ ) {

		const stock::list < solid_spot >& spots = from.blocks [ b ].spots;

		for ( int32_t r = 0; r < spots.count ( ); r++ ) {

			const solid_spot& spot = spots [ r ];
			float x = static_cast < float > ( spot.place [ 0 ] - origin [ 0 ] );
			float y = static_cast < float > ( spot.place [ 1 ] - origin [ 1 ] );
			float z = static_cast < float > ( spot.place [ 2 ] - origin [ 2 ] );
			bool inside = true;

			for ( int32_t p = 0; inside && p < BATCH_PLANES; p++ )
				inside = cut.planes [ p ] [ 0 ] * x + cut.planes [ p ] [ 1 ] * y + cut.planes [ p ] [ 2 ] * z + cut.planes [ p ] [ 3 ] >= -spot.radius;

			if ( !inside )
				continue;

			float dx = x - cut.eye [ 0 ];
			float dy = y - cut.eye [ 1 ];
			float dz = z - cut.eye [ 2 ];
			int32_t level = batches_level ( cut, spot.shape, spot.radius, stock::sqrt ( dx * dx + dy * dy + dz * dz ) );

			out.found [ level ] [ static_cast < int32_t > ( spot.shape ) ].push ( { b, r } );
			out.total++;

		}

	}

}

void graphics::batches_write ( const solid_batch& from, const double* origin, const solid_picks& picks, uint8_t* into ) {

	for ( int32_t level = 0; level < SOLIDS_LEVELS; level++ ) {

		for ( int32_t shape = 0; shape < SOLIDS_COUNT; shape++ ) {

			for ( const solid_pick& pick : picks.found [ level ] [ shape ] ) {

				const solid_block& block = from.blocks [ pick.block ];
				const solid_spot& spot = block.spots [ pick.row ];
				const solid_look& look = block.looks [ pick.row ];
				solid_instance made;

				for ( int32_t c = 0; c < 3; c++ ) {

					for ( int32_t i = 0; i < 3; i++ )
						made.model [ c * 4 + i ] = look.turn [ c * 3 + i ];

					made.model [ 12 + c ] = static_cast < float > ( spot.place [ c ] - origin [ c ] );

				}

				made.model [ 15 ] = 1.0f;
				stock::bytes_copy ( made.color, look.color, 16 );
				made.surface [ 0 ] = look.metal;
				made.surface [ 1 ] = look.rough;
				stock::bytes_copy ( into, &made, sizeof ( solid_instance ) );
				into += sizeof ( solid_instance );

			}

		}

	}

}