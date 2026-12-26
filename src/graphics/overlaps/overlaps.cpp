#include "graphics/overlaps/overlaps.h"
#include "graphics/meshes/meshes.h"
#include "graphics/behind/behind.h"
#include "graphics/modeling/modeling.h"
#include "stock/math/scalar/scalar.h"

void graphics::overlaps_box ( const mesh_drawer& drawer, const mesh_item& item, const float* matrix, overlap_box& out ) {

	const mesh_sheet* sheet = item.sheet.get ( );
	int32_t slot = modeling_find ( drawer, item.file );

	for ( int32_t i = 0; i < 8; i++ ) {

		float world [ 3 ] = { item.model [ 12 ], item.model [ 13 ], item.model [ 14 ] };
		float seen [ 4 ] = { };

		for ( int32_t c = 0; c < 3; c++ ) {

			float side = ( ( i >> c ) & 1 ) ? 0.5f : -0.5f;

			if ( sheet )
				side = ( ( i >> c ) & 1 ) ? sheet->high [ c ] : sheet->low [ c ];
			else if ( slot >= 0 )
				side = ( drawer.files [ slot ].low [ c ] + drawer.files [ slot ].high [ c ] ) * 0.5f + ( drawer.files [ slot ].high [ c ] - drawer.files [ slot ].low [ c ] ) * side * OVERLAPS_POSED;

			for ( int32_t r = 0; r < 3; r++ )
				world [ r ] += item.model [ c * 4 + r ] * side;

		}

		for ( int32_t r = 0; r < 4; r++ )
			seen [ r ] = matrix [ r ] * world [ 0 ] + matrix [ 4 + r ] * world [ 1 ] + matrix [ 8 + r ] * world [ 2 ] + matrix [ 12 + r ];

		for ( int32_t a = 0; a < 2; a++ ) {

			out.low [ a ] = stock::min ( out.low [ a ], seen [ 3 ] > 0.0f ? seen [ a ] / seen [ 3 ] : -1.0e9f );
			out.high [ a ] = stock::max ( out.high [ a ], seen [ 3 ] > 0.0f ? seen [ a ] / seen [ 3 ] : 1.0e9f );

		}

	}

}

bool graphics::overlaps_meet ( const overlap_box& a, const overlap_box& b ) {

	return a.low [ 0 ] < b.high [ 0 ] && b.low [ 0 ] < a.high [ 0 ] && a.low [ 1 ] < b.high [ 1 ] && b.low [ 1 ] < a.high [ 1 ];

}

int32_t graphics::overlaps_level ( stock::list < overlap_box >& boxes ) {

	int32_t most = 0;

	for ( int32_t i = 0; i < boxes.count ( ); i++ ) {

		overlap_box& one = boxes [ i ];

		for ( int32_t j = 0; j < i; j++ )
			if ( boxes [ j ].level + ( one.glass ? 1 : 0 ) > one.level && overlaps_meet ( one, boxes [ j ] ) )
				one.level = boxes [ j ].level + ( one.glass ? 1 : 0 );

		most = stock::max ( most, one.level );

	}

	return most;

}

void graphics::overlaps_order ( mesh_drawer& drawer, const float* matrix ) {

	int32_t count = drawer.blended_stages [ MESH_STAGE_SORTED ];
	int32_t near = stock::max ( count - OVERLAPS_MOST, 0 );

	drawer.overlaps.clear ( );

	for ( int32_t i = near; i < count; i++ ) {

		overlap_box made;

		made.glass = materials_glass ( drawer, drawer.blended [ i ].item->material );
		overlaps_box ( drawer, *drawer.blended [ i ].item, matrix, made );
		drawer.overlaps.push ( made );

	}

	int32_t most = overlaps_level ( drawer.overlaps );
	int32_t merged = stock::max ( most - ( BEHIND_TAKES_MOST - 1 ), 0 );

	drawer.leveled.clear ( );
	drawer.levels.clear ( );

	for ( int32_t i = 0; i < near; i++ ) {

		drawer.leveled.push ( drawer.blended [ i ].item );
		drawer.levels.push ( 0 );

	}

	for ( int32_t level = 0; level <= most - merged; level++ ) {

		for ( int32_t i = near; i < count; i++ ) {

			if ( stock::max ( drawer.overlaps [ i - near ].level - merged, 0 ) != level )
				continue;

			drawer.leveled.push ( drawer.blended [ i ].item );
			drawer.levels.push ( level );

		}

	}

	for ( int32_t i = count; i < drawer.blended.count ( ); i++ ) {

		drawer.leveled.push ( drawer.blended [ i ].item );
		drawer.levels.push ( most );

	}

}