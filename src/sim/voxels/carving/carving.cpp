#include "sim/voxels/carving/carving.h"
#include "stock/math/scalar/scalar.h"

int32_t sim::carving_fine ( float cells ) {

	float most = static_cast < float > ( CARVING_REACH );

	return static_cast < int32_t > ( stock::floor ( stock::clamp ( cells * static_cast < float > ( CARVING_FINE ), -most, most ) + 0.5f ) );

}

sim::carve_shape sim::carving_ball ( stock::vector3 at, float radius, uint32_t power ) {

	carve_shape made;

	made.form = carve_form::BALL;
	made.at [ 0 ] = carving_fine ( at.x );
	made.at [ 1 ] = carving_fine ( at.y );
	made.at [ 2 ] = carving_fine ( at.z );
	made.radius = carving_fine ( stock::max ( radius, 0.0f ) );
	made.power = power;

	return made;

}

sim::carve_shape sim::carving_capsule ( stock::vector3 at, stock::vector3 to, float radius, uint32_t power ) {

	carve_shape made = carving_ball ( at, radius, power );

	made.form = carve_form::CAPSULE;
	made.to [ 0 ] = carving_fine ( to.x );
	made.to [ 1 ] = carving_fine ( to.y );
	made.to [ 2 ] = carving_fine ( to.z );

	return made;

}

sim::carve_shape sim::carving_box ( stock::vector3 at, const stock::vector3* axes, stock::vector3 half, uint32_t power ) {

	carve_shape made = carving_ball ( at, 0.0f, power );
	float one = static_cast < float > ( 1 << CARVING_AXIS_SHIFT );

	made.form = carve_form::BOX;
	made.half [ 0 ] = carving_fine ( stock::max ( half.x, 0.0f ) );
	made.half [ 1 ] = carving_fine ( stock::max ( half.y, 0.0f ) );
	made.half [ 2 ] = carving_fine ( stock::max ( half.z, 0.0f ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		made.axes [ i ] [ 0 ] = static_cast < int32_t > ( stock::floor ( stock::clamp ( axes [ i ].x, -1.0f, 1.0f ) * one + 0.5f ) );
		made.axes [ i ] [ 1 ] = static_cast < int32_t > ( stock::floor ( stock::clamp ( axes [ i ].y, -1.0f, 1.0f ) * one + 0.5f ) );
		made.axes [ i ] [ 2 ] = static_cast < int32_t > ( stock::floor ( stock::clamp ( axes [ i ].z, -1.0f, 1.0f ) * one + 0.5f ) );

	}

	return made;

}

void sim::carving_reach ( const carve_shape& of, chunk_place& low, chunk_place& high ) {

	int32_t least [ 3 ] = { };
	int32_t most [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		int64_t reach = of.radius;
		int32_t other = of.form == carve_form::CAPSULE ? of.to [ i ] : of.at [ i ];

		if ( of.form == carve_form::BOX ) {

			reach = 1;

			for ( int32_t a = 0; a < 3; a++ )
				reach += ( static_cast < int64_t > ( stock::abs ( of.axes [ a ] [ i ] ) ) * of.half [ a ] >> CARVING_AXIS_SHIFT ) + 1;

		}

		least [ i ] = static_cast < int32_t > ( ( static_cast < int64_t > ( stock::min ( of.at [ i ], other ) ) - reach ) >> 8 );
		most [ i ] = static_cast < int32_t > ( ( static_cast < int64_t > ( stock::max ( of.at [ i ], other ) ) + reach ) >> 8 );

	}

	static_assert ( CARVING_FINE == 1 << 8, "a cell is 256 parts wide" );
	low = { least [ 0 ], least [ 1 ], least [ 2 ] };
	high = { most [ 0 ], most [ 1 ], most [ 2 ] };

}

uint32_t sim::carving_share ( const carve_shape& of, int32_t x, int32_t y, int32_t z ) {

	const int32_t cell [ 3 ] = { x, y, z };
	const uint32_t whole = 1u << CARVING_SHARE_SHIFT;
	int64_t away [ 3 ] = { };
	int64_t far = 0;

	for ( int32_t i = 0; i < 3; i++ )
		away [ i ] = static_cast < int64_t > ( cell [ i ] ) * CARVING_FINE + CARVING_FINE / 2 - of.at [ i ];

	if ( of.form == carve_form::BOX ) {

		for ( int32_t a = 0; a < 3; a++ ) {

			int64_t along = away [ 0 ] * of.axes [ a ] [ 0 ] + away [ 1 ] * of.axes [ a ] [ 1 ] + away [ 2 ] * of.axes [ a ] [ 2 ];

			if ( stock::abs ( along ) > static_cast < int64_t > ( of.half [ a ] ) << CARVING_AXIS_SHIFT )
				return 0;

		}

		return whole;

	}

	if ( of.form == carve_form::CAPSULE ) {

		int64_t line [ 3 ] = { };
		int64_t length = 0;
		int64_t along = 0;

		for ( int32_t i = 0; i < 3; i++ ) {

			line [ i ] = static_cast < int64_t > ( of.to [ i ] ) - of.at [ i ];
			length += line [ i ] * line [ i ];
			along += line [ i ] * away [ i ];

		}

		along = stock::clamp ( along, static_cast < int64_t > ( 0 ), length );

		for ( int32_t i = 0; i < 3 && length > 0; i++ )
			away [ i ] -= line [ i ] * ( ( along << 12 ) / length ) / 4096;

	}

	for ( int64_t one : away )
		far += one * one;

	int64_t round = static_cast < int64_t > ( of.radius ) * of.radius;

	if ( far > round || round == 0 )
		return 0;

	return stock::max ( static_cast < uint32_t > ( ( ( round - far ) << CARVING_SHARE_SHIFT ) / round ), 1u );

}

bool sim::carving_block ( stock::list < uint8_t >& bytes, chunk_place cells, uint32_t kind ) {

	const int32_t across = ( cells.x + CHUNKS_SIDE - 1 ) / CHUNKS_SIDE;
	const int32_t up = ( cells.y + CHUNKS_SIDE - 1 ) / CHUNKS_SIDE;
	const int32_t deep = ( cells.z + CHUNKS_SIDE - 1 ) / CHUNKS_SIDE;
	const int32_t whole = ( cells.x / CHUNKS_SIDE ) * ( cells.y / CHUNKS_SIDE ) * ( cells.z / CHUNKS_SIDE );
	chunk_grid grid;
	stock::list < int32_t > slots;

	if ( cells.x < 1 || cells.y < 1 || cells.z < 1 || kind >= CHUNKS_STORED || !chunks_clear ( bytes, across, up, deep, 0 ) )
		return false;

	if ( !chunks_grow ( bytes, kind ? across * up * deep - whole : 0 ) || !chunks_open ( bytes.data ( ), bytes.count ( ), grid ) )
		return false;

	for ( int32_t slot = 0; kind && slot < chunks_count ( grid ); slot++ ) {

		int32_t x = stock::min ( cells.x - slot % across * CHUNKS_SIDE, CHUNKS_SIDE );
		int32_t z = stock::min ( cells.z - slot / across % deep * CHUNKS_SIDE, CHUNKS_SIDE );
		int32_t y = stock::min ( cells.y - slot / across / deep * CHUNKS_SIDE, CHUNKS_SIDE );

		slots.push ( slot );

		if ( x == CHUNKS_SIDE && y == CHUNKS_SIDE && z == CHUNKS_SIDE ) {

			grid.table [ slot ] = kind;
			grid.head->solid += CHUNKS_CELLS;

			continue;

		}

		chunk* held = chunks_unpack ( grid, slot );

		for ( int32_t cell = 0; cell < CHUNKS_CELLS; cell++ )
			if ( cell % CHUNKS_SIDE < x && cell / CHUNKS_SIDE % CHUNKS_SIDE < z && cell / CHUNKS_ROWS < y )
				chunks_put ( grid, *held, cell, kind );

	}

	chunks_mark ( grid, slots.data ( ), slots.count ( ) );

	return true;

}

bool sim::carving_within ( const chunk_grid& of, chunk_place cells ) {

	const chunk_head& head = *of.head;

	if ( head.across != ( cells.x + CHUNKS_SIDE - 1 ) / CHUNKS_SIDE || head.up != ( cells.y + CHUNKS_SIDE - 1 ) / CHUNKS_SIDE || head.deep != ( cells.z + CHUNKS_SIDE - 1 ) / CHUNKS_SIDE )
		return false;

	for ( int32_t slot = 0; slot < chunks_count ( of ); slot++ ) {

		int32_t x = cells.x - slot % head.across * CHUNKS_SIDE;
		int32_t z = cells.z - slot / head.across % head.deep * CHUNKS_SIDE;
		int32_t y = cells.y - slot / head.across / head.deep * CHUNKS_SIDE;

		if ( ( x >= CHUNKS_SIDE && y >= CHUNKS_SIDE && z >= CHUNKS_SIDE ) || !chunks_solid ( of, slot ) )
			continue;

		uint32_t inside = x >= CHUNKS_SIDE ? 0xFFFFu : ( 1u << x ) - 1u;

		for ( int32_t row = 0; row < CHUNKS_ROWS; row++ )
			if ( chunks_row ( of, slot, row ) & ( row / CHUNKS_SIDE < y && row % CHUNKS_SIDE < z ? ~inside : ~0u ) )
				return false;

	}

	return true;

}

bool sim::carving_fit ( stock::list < uint8_t >& bytes, chunk_place cells ) {

	stock::list < uint8_t > made;
	stock::list < int32_t > slots;
	chunk_grid from;
	chunk_grid to;

	if ( !chunks_open ( bytes.data ( ), bytes.count ( ), from ) )
		return false;

	if ( carving_within ( from, cells ) )
		return true;

	if ( !carving_block ( made, cells, 0 ) || !chunks_open ( made.data ( ), made.count ( ), to ) )
		return false;

	for ( int32_t slot = 0; slot < chunks_count ( to ); slot++ ) {

		int32_t x = slot % to.head->across;
		int32_t z = slot / to.head->across % to.head->deep;
		int32_t y = slot / to.head->across / to.head->deep;

		if ( x >= from.head->across || y >= from.head->up || z >= from.head->deep || !chunks_solid ( from, chunks_slot ( from, x, y, z ) ) )
			continue;

		if ( chunks_left ( to ) == 0 && ( !chunks_grow ( made, to.head->used + CHUNKS_SIDE ) || !chunks_open ( made.data ( ), made.count ( ), to ) ) )
			return false;

		chunk* held = chunks_unpack ( to, slot );

		for ( int32_t cell = 0; cell < CHUNKS_CELLS; cell++ ) {

			chunk_place at = { x * CHUNKS_SIDE + cell % CHUNKS_SIDE, y * CHUNKS_SIDE + cell / CHUNKS_ROWS, z * CHUNKS_SIDE + cell / CHUNKS_SIDE % CHUNKS_SIDE };

			if ( at.x < cells.x && at.y < cells.y && at.z < cells.z )
				chunks_put ( to, *held, cell, chunks_kind ( from, at.x, at.y, at.z ) );

		}

		chunks_settle ( to, slot );
		slots.push ( slot );

	}

	chunks_mark ( to, slots.data ( ), slots.count ( ) );
	bytes = stock::move ( made );

	return true;

}

bool sim::carving_grow ( stock::list < uint8_t >& bytes, const carve_shape& with ) {

	chunk_grid grid;
	chunk_place low;
	chunk_place high;

	if ( !chunks_open ( bytes.data ( ), bytes.count ( ), grid ) )
		return false;

	carving_reach ( with, low, high );

	return chunks_grow ( bytes, chunks_need ( grid, low, high ) );

}

bool sim::carving_cut ( chunk_grid& of, const carve_shape& with, const uint32_t* strengths, carve_tally& out ) {

	int32_t first = out.slots.count ( );
	bool fits = carving_each ( of, with, [ & ] ( uint32_t was, int32_t x, int32_t y, int32_t z ) {

		if ( !was )
			return was;

		uint64_t share = carving_share ( with, x, y, z );

		if ( !share || ( with.power != CARVING_ALL && share * with.power >> CARVING_SHARE_SHIFT < strengths [ was ] ) )
			return was;

		return 0u;

	}, out );

	chunks_mark ( of, out.slots.data ( ) + first, out.slots.count ( ) - first );

	return fits;

}

bool sim::carving_fill ( chunk_grid& of, const carve_shape& with, uint32_t kind, chunk_place cells, carve_tally& out ) {

	if ( kind >= CHUNKS_STORED )
		return false;

	int32_t first = out.slots.count ( );
	bool fits = carving_each ( of, with, [ & ] ( uint32_t was, int32_t x, int32_t y, int32_t z ) {

		return x < cells.x && y < cells.y && z < cells.z && carving_share ( with, x, y, z ) ? kind : was;

	}, out );

	chunks_mark ( of, out.slots.data ( ) + first, out.slots.count ( ) - first );

	return fits;

}

bool sim::carving_paint ( chunk_grid& of, const carve_shape& with, uint32_t kind, carve_tally& out ) {

	if ( kind == 0 || kind >= CHUNKS_STORED )
		return false;

	int32_t first = out.slots.count ( );
	bool fits = carving_each ( of, with, [ & ] ( uint32_t was, int32_t x, int32_t y, int32_t z ) {

		return was && was != kind && carving_share ( with, x, y, z ) ? kind : was;

	}, out );

	chunks_mark ( of, out.slots.data ( ) + first, out.slots.count ( ) - first );

	return fits;

}