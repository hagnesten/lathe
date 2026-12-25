#include "sim/voxels/filling/filling.h"
#include "sim/voxels/carving/carving.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

double sim::filling_side ( stock::vector3 a, stock::vector3 b, double y, double z ) {

	bool turned = a.y > b.y || ( a.y == b.y && a.z > b.z );
	const stock::vector3& from = turned ? b : a;
	const stock::vector3& to = turned ? a : b;
	double side = ( static_cast < double > ( to.y ) - from.y ) * ( z - from.z ) - ( static_cast < double > ( to.z ) - from.z ) * ( y - from.y );

	if ( side == 0.0 )
		side = 1.0;

	return turned ? -side : side;

}

void sim::filling_face ( const fill_model& of, int32_t face, chunk_place cells, stock::list < fill_cross >& out ) {

	stock::vector3 at [ 3 ];

	for ( int32_t i = 0; i < 3; i++ )
		at [ i ] = ( of.points [ of.corners [ face * 3 + i ] ] - of.low ) * ( 1.0f / of.cell );

	stock::vector3 normal = stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] );

	if ( normal.x == 0.0f )
		return;

	auto first = [ ] ( float a, float b, float c ) {

		return stock::max ( static_cast < int32_t > ( stock::floor ( stock::min ( a, stock::min ( b, c ) ) - 0.5f ) ), 0 );

	};

	auto last = [ ] ( float a, float b, float c, int32_t count ) {

		return stock::min ( static_cast < int32_t > ( stock::floor ( stock::max ( a, stock::max ( b, c ) ) + 0.5f ) ), count - 1 );

	};

	for ( int32_t y = first ( at [ 0 ].y, at [ 1 ].y, at [ 2 ].y ); y <= last ( at [ 0 ].y, at [ 1 ].y, at [ 2 ].y, cells.y ); y++ ) {

		for ( int32_t z = first ( at [ 0 ].z, at [ 1 ].z, at [ 2 ].z ); z <= last ( at [ 0 ].z, at [ 1 ].z, at [ 2 ].z, cells.z ); z++ ) {

			double up = y + 0.5;
			double deep = z + 0.5;
			double sides [ 3 ] = { filling_side ( at [ 0 ], at [ 1 ], up, deep ), filling_side ( at [ 1 ], at [ 2 ], up, deep ), filling_side ( at [ 2 ], at [ 0 ], up, deep ) };
			bool ahead = sides [ 0 ] > 0.0 && sides [ 1 ] > 0.0 && sides [ 2 ] > 0.0;
			bool behind = sides [ 0 ] < 0.0 && sides [ 1 ] < 0.0 && sides [ 2 ] < 0.0;

			if ( !ahead && !behind )
				continue;

			fill_cross made;

			made.row = y * cells.z + z;
			made.x = at [ 0 ].x - ( normal.y * static_cast < float > ( up - at [ 0 ].y ) + normal.z * static_cast < float > ( deep - at [ 0 ].z ) ) / normal.x;
			made.way = ahead ? 1 : -1;
			made.kind = of.kinds [ face ];
			out.push ( made );

		}

	}

}

void sim::filling_cross ( const fill_model& of, chunk_place cells, stock::list < fill_cross >& out ) {

	out.clear ( );

	for ( int32_t face = 0; face < of.faces; face++ )
		filling_face ( of, face, cells, out );

	stock::sort_stable ( out, [ ] ( const fill_cross& a, const fill_cross& b ) {

		return a.row < b.row || ( a.row == b.row && a.x < b.x );

	} );

}

int32_t sim::filling_shut ( stock::list < fill_cross >& crosses ) {

	int32_t open = 0;

	for ( int32_t first = 0; first < crosses.count ( ); ) {

		int32_t end = first;
		int32_t inside = 0;

		while ( end < crosses.count ( ) && crosses [ end ].row == crosses [ first ].row )
			inside += crosses [ end++ ].way;

		if ( inside != 0 )
			open++;

		for ( int32_t i = first; inside != 0 && i < end; i++ )
			crosses [ i ].way = 0;

		first = end;

	}

	return open;

}

bool sim::filling_build ( const fill_model& of, chunk_place cells, stock::list < uint8_t >& bytes, int32_t& open ) {

	stock::list < fill_cross > crosses;
	stock::list < int32_t > slots;
	chunk_grid grid;

	if ( !( of.cell > 0.0f ) || !carving_block ( bytes, cells, 0 ) || !chunks_open ( bytes.data ( ), bytes.count ( ), grid ) )
		return false;

	filling_cross ( of, cells, crosses );
	open = filling_shut ( crosses );

	stock::list < int32_t > firsts;

	firsts.resize ( cells.y * cells.z + 1 );

	for ( const fill_cross& one : crosses )
		firsts [ one.row + 1 ]++;

	for ( int32_t i = 1; i < firsts.count ( ); i++ )
		firsts [ i ] += firsts [ i - 1 ];

	for ( int32_t slot = 0; slot < chunks_count ( grid ); slot++ ) {

		int32_t base = slot % grid.head->across * CHUNKS_SIDE;
		int32_t deep = slot / grid.head->across % grid.head->deep * CHUNKS_SIDE;
		int32_t up = slot / grid.head->across / grid.head->deep * CHUNKS_SIDE;
		uint8_t kinds [ CHUNKS_CELLS ] = { };
		bool any = false;

		for ( int32_t row = 0; row < CHUNKS_ROWS; row++ ) {

			int32_t y = up + row / CHUNKS_SIDE;
			int32_t z = deep + row % CHUNKS_SIDE;

			if ( y >= cells.y || z >= cells.z )
				continue;

			int32_t at = firsts [ y * cells.z + z ];
			int32_t end = firsts [ y * cells.z + z + 1 ];
			int32_t inside = 0;

			for ( int32_t x = 0; x < CHUNKS_SIDE && base + x < cells.x; x++ ) {

				float middle = static_cast < float > ( base + x ) + 0.5f;

				while ( at < end && crosses [ at ].x <= middle )
					inside += crosses [ at++ ].way;

				if ( inside == 0 )
					continue;

				bool nearer = at < end && ( at == firsts [ y * cells.z + z ] || crosses [ at ].x - middle < middle - crosses [ at - 1 ].x );

				kinds [ row * CHUNKS_SIDE + x ] = crosses [ nearer ? at : at - 1 ].kind;
				any = true;

			}

		}

		if ( !any )
			continue;

		if ( chunks_left ( grid ) == 0 && ( !chunks_grow ( bytes, grid.head->used + CHUNKS_SIDE ) || !chunks_open ( bytes.data ( ), bytes.count ( ), grid ) ) )
			return false;

		chunk* held = chunks_unpack ( grid, slot );

		for ( int32_t cell = 0; cell < CHUNKS_CELLS; cell++ )
			chunks_put ( grid, *held, cell, kinds [ cell ] );

		chunks_settle ( grid, slot );
		slots.push ( slot );

	}

	chunks_mark ( grid, slots.data ( ), slots.count ( ) );

	return true;

}