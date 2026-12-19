#include "play/tiling/tiling.h"
#include "world/store/store.h"
#include "world/types/types.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

bool play::tiling_read ( const world::world& in, world::entity one, tiling_map& out ) {

	out = tiling_map ( );

	if ( in.types.tile_map_2d < 0 || !world::world_has ( in, one, in.types.tile_map_2d ) )
		return false;

	const uint8_t* cell = world::world_read ( in, one, in.types.tile_map_2d );
	world::store_handle picture;
	world::store_handle cells;

	if ( !cell )
		return false;

	stock::bytes_copy ( &picture, cell, 8 );
	stock::bytes_copy ( &cells, cell + 8, 8 );
	stock::bytes_copy ( out.color, cell + 16, 16 );
	stock::bytes_copy ( out.cell, cell + 32, 8 );
	stock::bytes_copy ( &out.columns, cell + 40, 4 );
	stock::bytes_copy ( &out.rows, cell + 44, 4 );
	stock::bytes_copy ( &out.width, cell + 48, 4 );
	stock::bytes_copy ( &out.height, cell + 52, 4 );
	out.smooth = cell [ 56 ] != 0;
	out.solid = cell [ 57 ] != 0;
	stock::bytes_copy ( &out.layer, cell + 60, 4 );
	out.picture = world::store_text ( in.data, picture );
	out.columns = stock::clamp < uint32_t > ( out.columns, 1u, TYPES_SPRITE_SHEET_MOST );
	out.rows = stock::clamp < uint32_t > ( out.rows, 1u, TYPES_SPRITE_SHEET_MOST );
	out.width = stock::min < uint32_t > ( out.width, TYPES_TILE_MAP_SIDE_MOST );
	out.height = stock::min < uint32_t > ( out.height, TYPES_TILE_MAP_SIDE_MOST );

	const uint8_t* bytes = world::store_bytes ( in.data, cells );
	int32_t size = world::store_size ( in.data, cells );

	if ( !bytes || size < TILING_HEAD )
		return true;

	uint16_t across = 0;
	uint16_t down = 0;

	stock::bytes_copy ( &across, bytes, 2 );
	stock::bytes_copy ( &down, bytes + 2, 2 );

	int64_t count = static_cast < int64_t > ( across ) * down;

	if ( static_cast < int64_t > ( TILING_HEAD ) + count * 2 > size )
		return true;

	out.stored_width = across;
	out.stored_height = down;
	out.cells = bytes + TILING_HEAD;

	if ( static_cast < int64_t > ( TILING_HEAD ) + count * 3 <= size )
		out.flips = bytes + TILING_HEAD + count * 2;

	return true;

}

uint32_t play::tiling_flip_at ( const tiling_map& map, int32_t x, int32_t y ) {

	if ( !map.cells || !map.flips || x < 0 || y < 0 )
		return 0;

	uint32_t ux = static_cast < uint32_t > ( x );
	uint32_t uy = static_cast < uint32_t > ( y );

	if ( ux >= map.width || uy >= map.height || ux >= map.stored_width || uy >= map.stored_height )
		return 0;

	return map.flips [ static_cast < uint64_t > ( uy ) * map.stored_width + ux ] & ( TILING_FLIP_X | TILING_FLIP_Y | TILING_FLIP_DIAGONAL );

}

void play::tiling_turn ( uint32_t flips, bool& flip_x, bool& flip_y, int32_t& quarter ) {

	bool across = ( flips & TILING_FLIP_X ) != 0;
	bool down = ( flips & TILING_FLIP_Y ) != 0;

	flip_x = across;
	flip_y = down;
	quarter = 0;

	if ( ( flips & TILING_FLIP_DIAGONAL ) == 0 )
		return;

	if ( !across && !down ) {

		flip_x = false;
		flip_y = true;
		quarter = 1;

	} else if ( across && !down ) {

		flip_x = false;
		flip_y = false;
		quarter = 1;

	} else if ( !across && down ) {

		flip_x = false;
		flip_y = false;
		quarter = -1;

	} else {

		flip_x = true;
		flip_y = false;
		quarter = 1;

	}

}

uint32_t play::tiling_at ( const tiling_map& map, int32_t x, int32_t y ) {

	if ( !map.cells || x < 0 || y < 0 )
		return 0;

	uint32_t ux = static_cast < uint32_t > ( x );
	uint32_t uy = static_cast < uint32_t > ( y );

	if ( ux >= map.width || uy >= map.height || ux >= map.stored_width || uy >= map.stored_height )
		return 0;

	uint16_t value = 0;

	stock::bytes_copy ( &value, map.cells + ( static_cast < uint64_t > ( uy ) * map.stored_width + ux ) * 2, 2 );

	return value;

}

bool play::tiling_set ( world::world& in, world::entity one, int32_t x, int32_t y, uint32_t value ) {

	tiling_map map;

	if ( !tiling_read ( in, one, map ) || x < 0 || y < 0 || static_cast < uint32_t > ( x ) >= map.width || static_cast < uint32_t > ( y ) >= map.height || value > 0xFFFFu )
		return false;

	if ( tiling_at ( map, x, y ) == value && tiling_flip_at ( map, x, y ) == 0 )
		return true;

	uint32_t across = stock::max ( map.stored_width, map.width );
	uint32_t down = stock::max ( map.stored_height, map.height );
	uint8_t* cell = world::world_write ( in, one, in.types.tile_map_2d );
	world::store_handle handle;
	bool flipped = map.flips != nullptr;

	stock::bytes_copy ( &handle, cell + 8, 8 );

	if ( across != map.stored_width || down != map.stored_height ) {

		int32_t size = TILING_HEAD + static_cast < int32_t > ( across * down * ( flipped ? 3 : 2 ) );
		stock::list < uint8_t > fresh;
		uint16_t head [ 2 ] = { static_cast < uint16_t > ( across ), static_cast < uint16_t > ( down ) };

		fresh.fill ( size, 0 );
		stock::bytes_copy ( fresh.data ( ), head, TILING_HEAD );

		for ( uint32_t row = 0; map.cells && row < map.stored_height; row++ )
			stock::bytes_copy ( fresh.data ( ) + TILING_HEAD + row * across * 2, map.cells + row * map.stored_width * 2, static_cast < int32_t > ( map.stored_width * 2 ) );

		for ( uint32_t row = 0; flipped && row < map.stored_height; row++ )
			stock::bytes_copy ( fresh.data ( ) + TILING_HEAD + across * down * 2 + row * across, map.flips + row * map.stored_width, static_cast < int32_t > ( map.stored_width ) );

		if ( !world::store_resize ( in.data, handle, size ) ) {

			world::store_free ( in.data, handle );
			handle = world::store_make ( in.data, size );

		}

		uint8_t* bytes = world::store_bytes ( in.data, handle );

		if ( !bytes )
			return false;

		stock::bytes_copy ( bytes, fresh.data ( ), size );
		stock::bytes_copy ( cell + 8, &handle, 8 );

	}

	uint8_t* bytes = world::store_bytes ( in.data, handle );
	uint16_t stored = static_cast < uint16_t > ( value );

	if ( !bytes )
		return false;

	stock::bytes_copy ( bytes + TILING_HEAD + ( static_cast < uint64_t > ( y ) * across + static_cast < uint32_t > ( x ) ) * 2, &stored, 2 );

	if ( flipped )
		bytes [ TILING_HEAD + static_cast < uint64_t > ( across ) * down * 2 + static_cast < uint64_t > ( y ) * across + static_cast < uint32_t > ( x ) ] = 0;

	return true;

}

bool play::tiling_cell_of ( const tiling_map& map, const world::placed_transform& placed, double wx, double wy, int32_t& x, int32_t& y ) {

	double unit_x = static_cast < double > ( map.cell [ 0 ] ) * placed.scale.x;
	double unit_y = static_cast < double > ( map.cell [ 1 ] ) * placed.scale.y;

	if ( unit_x == 0.0 || unit_y == 0.0 )
		return false;

	double turn = static_cast < double > ( drawing_turn ( placed.rotation ) );
	double c = stock::cos ( turn );
	double s = stock::sin ( turn );
	double dx = wx - placed.position.x;
	double dy = wy - placed.position.y;
	double lx = stock::floor ( ( dx * c + dy * s ) / unit_x );
	double ly = stock::floor ( ( dy * c - dx * s ) / unit_y );

	if ( lx < 0.0 || ly < 0.0 || lx >= static_cast < double > ( map.width ) || ly >= static_cast < double > ( map.height ) )
		return false;

	x = static_cast < int32_t > ( lx );
	y = static_cast < int32_t > ( ly );

	return true;

}

void play::tiling_cell_center ( const tiling_map& map, const world::placed_transform& placed, double x, double y, double& wx, double& wy ) {

	double turn = static_cast < double > ( drawing_turn ( placed.rotation ) );
	double c = stock::cos ( turn );
	double s = stock::sin ( turn );
	double lx = x * map.cell [ 0 ] * placed.scale.x;
	double ly = y * map.cell [ 1 ] * placed.scale.y;

	wx = placed.position.x + lx * c - ly * s;
	wy = placed.position.y + lx * s + ly * c;

}

void play::tiling_solid_rects ( const tiling_map& map, stock::list < tiling_rect >& out ) {

	out.clear ( );

	int32_t across = static_cast < int32_t > ( stock::min ( map.width, map.stored_width ) );
	int32_t down = static_cast < int32_t > ( stock::min ( map.height, map.stored_height ) );

	if ( !map.cells || across <= 0 || down <= 0 )
		return;

	stock::list < uint8_t > claimed;

	claimed.fill ( across * down, 0 );

	for ( int32_t y = 0; y < down; y++ ) {

		for ( int32_t x = 0; x < across; x++ ) {

			if ( claimed [ y * across + x ] || tiling_at ( map, x, y ) == 0 )
				continue;

			int32_t wide = 1;

			while ( x + wide < across && !claimed [ y * across + x + wide ] && tiling_at ( map, x + wide, y ) != 0 )
				wide++;

			int32_t high = 1;
			bool grows = true;

			while ( grows && y + high < down ) {

				for ( int32_t i = 0; i < wide && grows; i++ )
					grows = !claimed [ ( y + high ) * across + x + i ] && tiling_at ( map, x + i, y + high ) != 0;

				if ( grows )
					high++;

			}

			for ( int32_t row = y; row < y + high; row++ )
				for ( int32_t i = 0; i < wide; i++ )
					claimed [ row * across + x + i ] = 1;

			tiling_rect made;

			made.x = x;
			made.y = y;
			made.width = wide;
			made.height = high;
			out.push ( made );

		}

	}

}

void play::tiling_pictures ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < code::module_picture >& out ) {

	tiling_map map;

	if ( !tiling_read ( in, one, map ) || !map.cells || !map.picture || !map.picture [ 0 ] || !( frame.scale > 0.0f ) )
		return;

	double unit_x = static_cast < double > ( map.cell [ 0 ] ) * placed.scale.x;
	double unit_y = static_cast < double > ( map.cell [ 1 ] ) * placed.scale.y;

	if ( unit_x == 0.0 || unit_y == 0.0 )
		return;

	double turn = static_cast < double > ( drawing_turn ( placed.rotation ) );
	double c = stock::cos ( turn );
	double s = stock::sin ( turn );
	double low_x = 0.0;
	double low_y = 0.0;
	double high_x = 0.0;
	double high_y = 0.0;

	for ( int32_t corner = 0; corner < 4; corner++ ) {

		double sx = ( corner & 1 ) ? frame.width * 0.5 : -frame.width * 0.5;
		double sy = ( corner & 2 ) ? frame.height * 0.5 : -frame.height * 0.5;
		double dx = frame.x + sx / frame.scale - placed.position.x;
		double dy = frame.y - sy / frame.scale - placed.position.y;
		double lx = ( dx * c + dy * s ) / unit_x;
		double ly = ( dy * c - dx * s ) / unit_y;

		low_x = corner == 0 ? lx : stock::min ( low_x, lx );
		low_y = corner == 0 ? ly : stock::min ( low_y, ly );
		high_x = corner == 0 ? lx : stock::max ( high_x, lx );
		high_y = corner == 0 ? ly : stock::max ( high_y, ly );

	}

	uint32_t across = stock::min ( map.width, map.stored_width );
	uint32_t down = stock::min ( map.height, map.stored_height );
	int64_t first_x = stock::max < int64_t > ( static_cast < int64_t > ( stock::clamp ( stock::floor ( low_x ) - 1.0, -1.0, 1e7 ) ), 0 );
	int64_t first_y = stock::max < int64_t > ( static_cast < int64_t > ( stock::clamp ( stock::floor ( low_y ) - 1.0, -1.0, 1e7 ) ), 0 );
	int64_t last_x = stock::min < int64_t > ( static_cast < int64_t > ( stock::clamp ( stock::ceil ( high_x ) + 1.0, -1.0, 1e7 ) ), across );
	int64_t last_y = stock::min < int64_t > ( static_cast < int64_t > ( stock::clamp ( stock::ceil ( high_y ) + 1.0, -1.0, 1e7 ) ), down );
	uint32_t sheet = map.columns * map.rows;
	float wide = static_cast < float > ( stock::abs ( unit_x ) ) * frame.scale;
	float high = static_cast < float > ( stock::abs ( unit_y ) ) * frame.scale;

	for ( int64_t y = first_y; y < last_y; y++ ) {

		for ( int64_t x = first_x; x < last_x; x++ ) {

			uint32_t value = tiling_at ( map, static_cast < int32_t > ( x ), static_cast < int32_t > ( y ) );

			if ( value == 0 || out.count ( ) >= TILING_DRAWN_MOST )
				continue;

			code::module_picture made;
			uint32_t index = ( value - 1 ) % sheet;
			double wx = 0.0;
			double wy = 0.0;

			tiling_cell_center ( map, placed, static_cast < double > ( x ) + 0.5, static_cast < double > ( y ) + 0.5, wx, wy );
			made.path = map.picture;
			made.center [ 0 ] = frame.left + frame.width * 0.5f + static_cast < float > ( ( wx - frame.x ) * frame.scale );
			made.center [ 1 ] = frame.top + frame.height * 0.5f - static_cast < float > ( ( wy - frame.y ) * frame.scale );
			made.size [ 0 ] = wide;
			made.size [ 1 ] = high;
			made.angle = static_cast < float > ( -turn );
			made.window [ 0 ] = static_cast < float > ( index % map.columns ) / static_cast < float > ( map.columns );
			made.window [ 1 ] = static_cast < float > ( index / map.columns ) / static_cast < float > ( map.rows );
			made.window [ 2 ] = 1.0f / static_cast < float > ( map.columns );
			made.window [ 3 ] = 1.0f / static_cast < float > ( map.rows );
			bool turn_x = false;
			bool turn_y = false;
			int32_t quarter = 0;

			tiling_turn ( tiling_flip_at ( map, static_cast < int32_t > ( x ), static_cast < int32_t > ( y ) ), turn_x, turn_y, quarter );
			made.flip_x = ( unit_x < 0.0 ) != turn_x;
			made.flip_y = ( unit_y < 0.0 ) != turn_y;
			made.crisp = !map.smooth;

			if ( quarter != 0 ) {

				float kept = made.size [ 0 ];

				made.angle += static_cast < float > ( quarter ) * stock::half_pi_float;
				made.size [ 0 ] = made.size [ 1 ];
				made.size [ 1 ] = kept;

			}

			if ( turn == 0.0 )
				drawing_snap ( frame, made.center, made.size );

			for ( int32_t i = 0; i < 4; i++ )
				made.color [ i ] = map.color [ i ];

			out.push ( made );

		}

	}

}