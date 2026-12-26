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
	world::store_handle rules;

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
	out.joined = cell [ 58 ] != 0;
	out.placed = cell [ 59 ] != 0;
	stock::bytes_copy ( &out.layer, cell + 60, 4 );
	stock::bytes_copy ( &rules, cell + 64, 8 );
	stock::bytes_copy ( out.art, cell + 72, 8 );
	stock::bytes_copy ( &out.grid, cell + 80, 4 );
	out.picture = world::store_text ( in.data, picture );
	out.rules = world::store_text ( in.data, rules );

	for ( int32_t i = 0; i < 2; i++ )
		if ( !( out.art [ i ] > 0.0f ) )
			out.art [ i ] = out.cell [ i ];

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

const play::tilework_rules* play::tiling_rules ( const tiling_map& map ) {

	const tilework_file* file = tilework_find ( map.rules );

	return file ? &file->rules : nullptr;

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

void play::tiling_lay ( world::world& in, world::entity one, int32_t x, int32_t y, uint32_t width, uint32_t height, uint32_t value ) {

	tiling_map map;

	if ( !tiling_read ( in, one, map ) )
		return;

	int32_t first_x = stock::max ( x, 0 );
	int32_t first_y = stock::max ( y, 0 );
	int32_t last_x = static_cast < int32_t > ( stock::min < int64_t > ( static_cast < int64_t > ( x ) + width, map.width ) );
	int32_t last_y = static_cast < int32_t > ( stock::min < int64_t > ( static_cast < int64_t > ( y ) + height, map.height ) );

	for ( int32_t row = first_y; row < last_y; row++ )
		for ( int32_t column = first_x; column < last_x; column++ )
			tiling_set ( in, one, column, row, value );

	tiling_refit ( in, one, first_x, first_y, last_x, last_y );

}

bool play::tiling_neighbor ( const tiling_map& map, int32_t row, int32_t column, int32_t& x, int32_t& y ) {

	if ( map.grid == lathe::GRID_2D_HEX_ROWS ) {

		x += row == 1 ? column * 2 - 1 : column - 1 + ( y & 1 );
		y += 1 - row;

		return column < 2;

	}

	if ( map.grid == lathe::GRID_2D_HEX_COLUMNS ) {

		y += column == 1 ? 1 - row : ( x & 1 ) - ( row == 0 ? 0 : 1 );
		x += column - 1;

		return row != 1;

	}

	x += column - 1;
	y += 1 - row;

	return true;

}

void play::tiling_around ( const tiling_map& map, const tilework_rules& rules, int32_t blend, int32_t x, int32_t y, tilework_around& out ) {

	out = tilework_around ( );

	for ( int32_t r = 0; r < TILEWORK_ROWS; r++ ) {

		for ( int32_t c = 0; c < TILEWORK_ACROSS_MOST; c++ ) {

			int32_t nx = x;
			int32_t ny = y;

			if ( !tiling_neighbor ( map, r, c, nx, ny ) )
				continue;

			bool inside = nx >= 0 && ny >= 0 && nx < static_cast < int32_t > ( map.width ) && ny < static_cast < int32_t > ( map.height );
			bool same = inside ? tilework_of ( rules, tiling_at ( map, nx, ny ) ).blend == blend : rules.blends [ blend ].edge;

			out.rows [ r ] [ c ] = same ? '1' : '0';

		}

	}

}

void play::tiling_refit ( world::world& in, world::entity one, int32_t first_x, int32_t first_y, int32_t last_x, int32_t last_y ) {

	tiling_map map;
	tilework_around around;
	const tilework_rules* rules = tiling_read ( in, one, map ) ? tiling_rules ( map ) : nullptr;

	if ( !rules || rules->blends.empty ( ) )
		return;

	for ( int32_t y = first_y - 1; y <= last_y; y++ ) {

		for ( int32_t x = first_x - 1; x <= last_x; x++ ) {

			uint32_t tile = tiling_at ( map, x, y );
			tilework_tile rule = tilework_of ( *rules, tile );

			if ( rule.blend == TILEWORK_NONE || rule.stays )
				continue;

			tiling_around ( map, *rules, rule.blend, x, y, around );

			uint32_t chosen = tilework_choose ( *rules, rule.blend, around, x, y );

			if ( chosen == 0 || chosen == tile )
				continue;

			tiling_set ( in, one, x, y, chosen );
			tiling_read ( in, one, map );

		}

	}

}

bool play::tiling_hex ( const tiling_map& map ) {

	return map.grid == lathe::GRID_2D_HEX_ROWS || map.grid == lathe::GRID_2D_HEX_COLUMNS;

}

void play::tiling_middle ( const tiling_map& map, double x, double y, double& lx, double& ly ) {

	const double wide = map.cell [ 0 ];
	const double high = map.cell [ 1 ];

	switch ( map.grid ) {

		case lathe::GRID_2D_DIAMOND:

			lx = ( x - y ) * 0.5 * wide;
			ly = ( x + y + 1.0 ) * 0.5 * high;

			break;

		case lathe::GRID_2D_HEX_ROWS:

			lx = ( x + 0.5 + 0.5 * ( static_cast < int32_t > ( y ) & 1 ) ) * wide;
			ly = ( y * 0.75 + 0.5 ) * high;

			break;

		case lathe::GRID_2D_HEX_COLUMNS:

			lx = ( x * 0.75 + 0.5 ) * wide;
			ly = ( y + 0.5 + 0.5 * ( static_cast < int32_t > ( x ) & 1 ) ) * high;

			break;

		default:

			lx = ( x + 0.5 ) * wide;
			ly = ( y + 0.5 ) * high;

			break;

	}

}

int32_t play::tiling_outline ( const tiling_map& map, int32_t width, int32_t height, stock::vector2* out ) {

	const stock::vector2 square [ 4 ] = { { -0.5f, -0.5f }, { 0.5f, -0.5f }, { 0.5f, 0.5f }, { -0.5f, 0.5f } };
	const stock::vector2 standing [ 6 ] = { { 0.0f, -0.5f }, { 0.5f, -0.25f }, { 0.5f, 0.25f }, { 0.0f, 0.5f }, { -0.5f, 0.25f }, { -0.5f, -0.25f } };
	const stock::vector2 lying [ 6 ] = { { -0.25f, -0.5f }, { 0.25f, -0.5f }, { 0.5f, 0.0f }, { 0.25f, 0.5f }, { -0.25f, 0.5f }, { -0.5f, 0.0f } };
	const stock::vector2* corners = map.grid == lathe::GRID_2D_HEX_ROWS ? standing : map.grid == lathe::GRID_2D_HEX_COLUMNS ? lying : square;
	int32_t count = tiling_hex ( map ) ? 6 : 4;

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector2 at = { corners [ i ].x * static_cast < float > ( width ), corners [ i ].y * static_cast < float > ( height ) };

		if ( map.grid == lathe::GRID_2D_DIAMOND )
			at = { ( at.x - at.y ) * 0.5f, ( at.x + at.y ) * 0.5f };

		out [ i ] = { at.x * map.cell [ 0 ], at.y * map.cell [ 1 ] };

	}

	return count;

}

void play::tiling_bounds ( const tiling_map& map, tiling_solid& out ) {

	int32_t width = static_cast < int32_t > ( map.width );
	int32_t height = static_cast < int32_t > ( map.height );

	if ( !tiling_hex ( map ) ) {

		tiling_middle ( map, ( width - 1 ) * 0.5, ( height - 1 ) * 0.5, out.x, out.y );
		out.count = tiling_outline ( map, width, height, out.corners );

		return;

	}

	bool rows = map.grid == lathe::GRID_2D_HEX_ROWS;
	float across = rows ? static_cast < float > ( width ) + ( height > 1 ? 0.5f : 0.0f ) : static_cast < float > ( width ) * 0.75f + 0.25f;
	float down = rows ? static_cast < float > ( height ) * 0.75f + 0.25f : static_cast < float > ( height ) + ( width > 1 ? 0.5f : 0.0f );
	stock::vector2 half = { across * map.cell [ 0 ] * 0.5f, down * map.cell [ 1 ] * 0.5f };

	out.x = half.x;
	out.y = half.y;
	out.count = 4;
	out.corners [ 0 ] = { -half.x, -half.y };
	out.corners [ 1 ] = { half.x, -half.y };
	out.corners [ 2 ] = half;
	out.corners [ 3 ] = { -half.x, half.y };

}

void play::tiling_place ( const world::placed_transform& placed, double lx, double ly, double& wx, double& wy ) {

	double turn = static_cast < double > ( drawing_turn ( placed.rotation ) );
	double c = stock::cos ( turn );
	double s = stock::sin ( turn );

	lx *= placed.scale.x;
	ly *= placed.scale.y;
	wx = placed.position.x + lx * c - ly * s;
	wy = placed.position.y + lx * s + ly * c;

}

bool play::tiling_unplace ( const world::placed_transform& placed, double wx, double wy, double& lx, double& ly ) {

	if ( placed.scale.x == 0.0f || placed.scale.y == 0.0f )
		return false;

	double turn = static_cast < double > ( drawing_turn ( placed.rotation ) );
	double c = stock::cos ( turn );
	double s = stock::sin ( turn );
	double dx = wx - placed.position.x;
	double dy = wy - placed.position.y;

	lx = ( dx * c + dy * s ) / placed.scale.x;
	ly = ( dy * c - dx * s ) / placed.scale.y;

	return true;

}

bool play::tiling_cell_of ( const tiling_map& map, const world::placed_transform& placed, double wx, double wy, int32_t& x, int32_t& y ) {

	double lx = 0.0;
	double ly = 0.0;

	if ( map.cell [ 0 ] == 0.0f || map.cell [ 1 ] == 0.0f || !tiling_unplace ( placed, wx, wy, lx, ly ) )
		return false;

	double across = lx / map.cell [ 0 ];
	double up = ly / map.cell [ 1 ];
	double column = stock::floor ( map.grid == lathe::GRID_2D_DIAMOND ? up + across : map.grid == lathe::GRID_2D_HEX_COLUMNS ? across / 0.75 : across );
	double row = stock::floor ( map.grid == lathe::GRID_2D_DIAMOND ? up - across : map.grid == lathe::GRID_2D_HEX_ROWS ? up / 0.75 : up );

	if ( column < -1.0 || row < -1.0 || column > static_cast < double > ( map.width ) || row > static_cast < double > ( map.height ) )
		return false;

	x = static_cast < int32_t > ( column );
	y = static_cast < int32_t > ( row );

	if ( tiling_hex ( map ) ) {

		const double regular = 1.7320508075688772;
		bool rows = map.grid == lathe::GRID_2D_HEX_ROWS;
		int32_t near_x = x;
		int32_t near_y = y;
		double nearest = stock::double_infinity;

		for ( int32_t i = 0; i < 9; i++ ) {

			int32_t cx = near_x + i % 3 - 1;
			int32_t cy = near_y + i / 3 - 1;
			double mx = 0.0;
			double my = 0.0;

			tiling_middle ( map, cx, cy, mx, my );

			double away_x = ( lx - mx ) / map.cell [ 0 ] * ( rows ? regular : 2.0 );
			double away_y = ( ly - my ) / map.cell [ 1 ] * ( rows ? 2.0 : regular );
			double away = away_x * away_x + away_y * away_y;

			if ( away >= nearest )
				continue;

			nearest = away;
			x = cx;
			y = cy;

		}

		if ( nearest > 1.0 )
			return false;

	}

	return x >= 0 && y >= 0 && x < static_cast < int32_t > ( map.width ) && y < static_cast < int32_t > ( map.height );

}

void play::tiling_cell_center ( const tiling_map& map, const world::placed_transform& placed, int32_t x, int32_t y, double& wx, double& wy ) {

	double lx = 0.0;
	double ly = 0.0;

	tiling_middle ( map, x, y, lx, ly );
	tiling_place ( placed, lx, ly, wx, wy );

}

play::tiling_range play::tiling_visible ( const tiling_map& map, double low_x, double low_y, double high_x, double high_y ) {

	double left = low_x / map.cell [ 0 ];
	double right = high_x / map.cell [ 0 ];
	double bottom = low_y / map.cell [ 1 ];
	double top = high_y / map.cell [ 1 ];
	tiling_range made;

	if ( map.grid == lathe::GRID_2D_DIAMOND ) {

		double low = bottom - right;
		double high = top - left;

		left += bottom;
		right += top;
		bottom = low;
		top = high;

	} else if ( map.grid == lathe::GRID_2D_HEX_ROWS ) {

		bottom /= 0.75;
		top /= 0.75;

	} else if ( map.grid == lathe::GRID_2D_HEX_COLUMNS ) {

		left /= 0.75;
		right /= 0.75;

	}

	made.first_x = static_cast < int64_t > ( stock::clamp ( stock::floor ( left ) - 1.0, 0.0, 1e7 ) );
	made.first_y = static_cast < int64_t > ( stock::clamp ( stock::floor ( bottom ) - 1.0, 0.0, 1e7 ) );
	made.last_x = stock::min < int64_t > ( static_cast < int64_t > ( stock::clamp ( stock::ceil ( right ) + 1.0, 0.0, 1e7 ) ), stock::min ( map.width, map.stored_width ) );
	made.last_y = stock::min < int64_t > ( static_cast < int64_t > ( stock::clamp ( stock::ceil ( top ) + 1.0, 0.0, 1e7 ) ), stock::min ( map.height, map.stored_height ) );

	return made;

}

bool play::tiling_stood_for ( const tiling_map& map, const tilework_rules* rules, uint32_t tile ) {

	return rules && map.placed && tilework_object ( *rules, tile );

}

void play::tiling_pictures ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < code::module_picture >& out ) {

	tiling_map map;

	if ( !tiling_read ( in, one, map ) || !map.cells || !map.picture || !map.picture [ 0 ] || !( frame.scale > 0.0f ) || map.cell [ 0 ] == 0.0f || map.cell [ 1 ] == 0.0f )
		return;

	double low_x = 0.0;
	double low_y = 0.0;
	double high_x = 0.0;
	double high_y = 0.0;

	for ( int32_t corner = 0; corner < 4; corner++ ) {

		double sx = ( corner & 1 ) ? frame.width * 0.5 : -frame.width * 0.5;
		double sy = ( corner & 2 ) ? frame.height * 0.5 : -frame.height * 0.5;
		double lx = 0.0;
		double ly = 0.0;

		if ( !tiling_unplace ( placed, frame.x + sx / frame.scale, frame.y - sy / frame.scale, lx, ly ) )
			return;

		low_x = corner == 0 ? lx : stock::min ( low_x, lx );
		low_y = corner == 0 ? ly : stock::min ( low_y, ly );
		high_x = corner == 0 ? lx : stock::max ( high_x, lx );
		high_y = corner == 0 ? ly : stock::max ( high_y, ly );

	}

	double half_x = stock::max ( stock::abs ( map.cell [ 0 ] ), stock::abs ( map.art [ 0 ] ) ) * 0.5;
	double above = stock::max ( stock::abs ( map.art [ 1 ] ) - stock::abs ( map.cell [ 1 ] ) * 0.5, stock::abs ( map.cell [ 1 ] ) * 0.5 );

	low_x -= half_x;
	high_x += half_x;
	low_y -= above;
	high_y += stock::abs ( map.cell [ 1 ] ) * 0.5;

	tiling_range seen = tiling_visible ( map, low_x, low_y, high_x, high_y );
	const tilework_rules* rules = tiling_rules ( map );
	double seconds = rules ? drawing_seconds ( in, 0.0 ) : 0.0;
	double turn = static_cast < double > ( drawing_turn ( placed.rotation ) );
	double c = stock::cos ( turn );
	double s = stock::sin ( turn );
	uint32_t sheet = map.columns * map.rows;
	float wide = stock::abs ( map.art [ 0 ] * placed.scale.x ) * frame.scale;
	float high = stock::abs ( map.art [ 1 ] * placed.scale.y ) * frame.scale;
	double rise = ( static_cast < double > ( map.art [ 1 ] ) - map.cell [ 1 ] ) * 0.5;
	bool diamond = map.grid == lathe::GRID_2D_DIAMOND;
	bool columns = map.grid == lathe::GRID_2D_HEX_COLUMNS;
	bool layered = map.grid != lathe::GRID_2D_SQUARE || map.art [ 0 ] != map.cell [ 0 ] || map.art [ 1 ] != map.cell [ 1 ];

	if ( layered && !map.smooth && high > 0.0f ) {

		float taller = TILING_OVERLAP + high * static_cast < float > ( map.rows ) / TILING_SHEET_STEPS;

		wide += TILING_OVERLAP + wide * static_cast < float > ( map.columns ) / TILING_SHEET_STEPS;
		rise *= 1.0 + static_cast < double > ( taller / high );
		high += taller;

	}

	int64_t farthest = diamond ? seen.last_x + seen.last_y - 2 : columns ? seen.last_y * 2 - 1 : seen.last_y - 1;
	int64_t closest = diamond ? seen.first_x + seen.first_y : columns ? seen.first_y * 2 : seen.first_y;

	for ( int64_t rank = farthest; rank >= closest; rank-- ) {

		int64_t from = diamond ? stock::max ( seen.first_x, rank - seen.last_y + 1 ) : columns ? seen.first_x + ( ( seen.first_x ^ rank ) & 1 ) : seen.first_x;
		int64_t to = diamond ? stock::min ( seen.last_x, rank - seen.first_y + 1 ) : seen.last_x;

		for ( int64_t column = from; column < to; column += columns ? 2 : 1 ) {

			int32_t x = static_cast < int32_t > ( column );
			int32_t y = static_cast < int32_t > ( diamond ? rank - column : columns ? rank >> 1 : rank );
			uint32_t value = tiling_at ( map, x, y );
			double lx = 0.0;
			double ly = 0.0;

			tiling_middle ( map, x, y, lx, ly );

			if ( value == 0 || tiling_stood_for ( map, rules, value ) || out.count ( ) >= TILING_DRAWN_MOST || lx < low_x || lx > high_x || ly < low_y || ly > high_y )
				continue;

			code::module_picture made;
			uint32_t index = ( ( rules ? tilework_shown ( *rules, value, seconds ) : value ) - 1 ) % sheet;
			bool turn_x = false;
			bool turn_y = false;
			int32_t quarter = 0;

			lx *= placed.scale.x;
			ly = ( ly + rise ) * placed.scale.y;
			tiling_turn ( tiling_flip_at ( map, x, y ), turn_x, turn_y, quarter );
			made.path = map.picture;
			made.center [ 0 ] = frame.left + frame.width * 0.5f + static_cast < float > ( ( placed.position.x + lx * c - ly * s - frame.x ) * frame.scale );
			made.center [ 1 ] = frame.top + frame.height * 0.5f - static_cast < float > ( ( placed.position.y + lx * s + ly * c - frame.y ) * frame.scale );
			made.size [ 0 ] = quarter == 0 ? wide : high;
			made.size [ 1 ] = quarter == 0 ? high : wide;
			made.angle = static_cast < float > ( -turn ) + static_cast < float > ( quarter ) * stock::half_pi_float;
			made.window [ 0 ] = static_cast < float > ( index % map.columns ) / static_cast < float > ( map.columns );
			made.window [ 1 ] = static_cast < float > ( index / map.columns ) / static_cast < float > ( map.rows );
			made.window [ 2 ] = 1.0f / static_cast < float > ( map.columns );
			made.window [ 3 ] = 1.0f / static_cast < float > ( map.rows );
			made.flip_x = ( map.cell [ 0 ] * placed.scale.x < 0.0f ) != turn_x;
			made.flip_y = ( map.cell [ 1 ] * placed.scale.y < 0.0f ) != turn_y;
			made.crisp = !map.smooth;

			if ( turn == 0.0 )
				drawing_snap ( frame, made.center, made.size );

			for ( int32_t i = 0; i < 4; i++ )
				made.color [ i ] = map.color [ i ];

			out.push ( made );

		}

	}

}

void play::tiling_solid_rects ( const tiling_map& map, const tilework_rules* rules, stock::list < tiling_rect >& out, const tiling_range* within ) {

	tiling_range all = tiling_stored ( map, within );
	int32_t across = static_cast < int32_t > ( all.last_x - all.first_x );
	int32_t down = static_cast < int32_t > ( all.last_y - all.first_y );

	out.clear ( );

	if ( !map.cells || across <= 0 || down <= 0 )
		return;

	stock::list < uint8_t > free;
	stock::list < uint8_t > kinds;

	free.fill ( across * down, 0 );
	tiling_kinds ( rules, kinds );

	for ( int32_t y = 0; y < down; y++ )
		tiling_row_kinds ( map, kinds, static_cast < int32_t > ( all.first_x ), static_cast < int32_t > ( all.first_y ) + y, across, free.data ( ) + y * across );

	for ( uint8_t& kind : free )
		kind = kind == TILING_WHOLE;

	tiling_cover ( free, across, down, !tiling_hex ( map ), out );

	for ( tiling_rect& one : out ) {

		one.x += static_cast < int32_t > ( all.first_x );
		one.y += static_cast < int32_t > ( all.first_y );

	}

}

play::tiling_range play::tiling_stored ( const tiling_map& map, const tiling_range* within ) {

	tiling_range made;

	made.last_x = stock::min ( map.width, map.stored_width );
	made.last_y = stock::min ( map.height, map.stored_height );

	if ( within ) {

		made.first_x = stock::max < int64_t > ( within->first_x, 0 );
		made.first_y = stock::max < int64_t > ( within->first_y, 0 );
		made.last_x = stock::min ( made.last_x, within->last_x );
		made.last_y = stock::min ( made.last_y, within->last_y );

	}

	return made;

}

void play::tiling_kinds ( const tilework_rules* rules, stock::list < uint8_t >& out ) {

	out.fill ( rules ? stock::max ( rules->tiles.count ( ), 1 ) : 1, TILING_WHOLE );
	out [ 0 ] = TILING_NOTHING;

	for ( int32_t i = 1; i < out.count ( ); i++ )
		out [ i ] = rules->tiles [ i ].form != TILEWORK_NONE ? TILING_FORMED : rules->tiles [ i ].open ? TILING_NOTHING : TILING_WHOLE;

}

void play::tiling_row_kinds ( const tiling_map& map, const stock::list < uint8_t >& kinds, int32_t x, int32_t y, int32_t count, uint8_t* out ) {

	const uint8_t* row = map.cells + ( static_cast < uint64_t > ( y ) * map.stored_width + static_cast < uint32_t > ( x ) ) * 2;
	const uint8_t* known = kinds.data ( );
	int32_t most = kinds.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t tile = row [ i * 2 ] | row [ i * 2 + 1 ] << 8;

		out [ i ] = tile < most ? known [ tile ] : static_cast < uint8_t > ( TILING_WHOLE );

	}

}

void play::tiling_drawn ( const tiling_map& map, stock::list < tiling_solid >& out ) {

	int32_t across = static_cast < int32_t > ( stock::min ( map.width, map.stored_width ) );
	int32_t down = static_cast < int32_t > ( stock::min ( map.height, map.stored_height ) );
	stock::list < tiling_rect > rects;
	stock::list < uint8_t > free;

	out.clear ( );

	if ( !map.cells || across <= 0 || down <= 0 )
		return;

	free.fill ( across * down, 0 );

	for ( int32_t i = 0; i < free.count ( ); i++ )
		free [ i ] = tiling_at ( map, i % across, i / across ) != 0;

	tiling_cover ( free, across, down, !tiling_hex ( map ), rects );
	tiling_shapes ( map, rects, out );

}

void play::tiling_cover ( stock::list < uint8_t >& free, int32_t across, int32_t down, bool joins, stock::list < tiling_rect >& out ) {

	for ( int32_t y = 0; y < down; y++ ) {

		for ( int32_t x = 0; x < across; x++ ) {

			if ( !free [ y * across + x ] )
				continue;

			int32_t wide = 1;
			int32_t high = 1;
			bool grows = joins;

			while ( grows && x + wide < across && free [ y * across + x + wide ] )
				wide++;

			while ( grows && y + high < down ) {

				for ( int32_t i = 0; i < wide && grows; i++ )
					grows = free [ ( y + high ) * across + x + i ] != 0;

				if ( grows )
					high++;

			}

			for ( int32_t row = y; row < y + high; row++ )
				for ( int32_t i = 0; i < wide; i++ )
					free [ row * across + x + i ] = 0;

			tiling_rect made;

			made.x = x;
			made.y = y;
			made.width = wide;
			made.height = high;
			out.push ( made );

		}

	}

}

void play::tiling_shapes ( const tiling_map& map, const stock::list < tiling_rect >& rects, stock::list < tiling_solid >& out ) {

	for ( const tiling_rect& rect : rects ) {

		tiling_solid made;

		tiling_middle ( map, rect.x + ( rect.width - 1 ) * 0.5, rect.y + ( rect.height - 1 ) * 0.5, made.x, made.y );
		made.count = tiling_outline ( map, rect.width, rect.height, made.corners );
		made.box = map.grid == lathe::GRID_2D_SQUARE;
		out.push ( made );

	}

}

void play::tiling_solids ( const tiling_map& map, stock::list < tiling_solid >& out, const tiling_range* within ) {

	const tilework_rules* rules = tiling_rules ( map );
	stock::list < tiling_rect > rects;

	out.clear ( );
	tiling_solid_rects ( map, rules, rects, within );
	tiling_shapes ( map, rects, out );

	if ( !rules || rules->forms.empty ( ) || !map.cells )
		return;

	tiling_range all = tiling_stored ( map, within );

	for ( int32_t y = static_cast < int32_t > ( all.first_y ); y < static_cast < int32_t > ( all.last_y ); y++ ) {

		for ( int32_t x = static_cast < int32_t > ( all.first_x ); x < static_cast < int32_t > ( all.last_x ); x++ ) {

			int32_t form = tilework_of ( *rules, tiling_at ( map, x, y ) ).form;

			if ( form == TILEWORK_NONE )
				continue;

			tiling_solid made;

			tiling_middle ( map, x, y, made.x, made.y );
			made.count = tiling_form ( map, rules->forms [ form ], tiling_flip_at ( map, x, y ), made.corners );
			out.push ( made );

		}

	}

}

int32_t play::tiling_form ( const tiling_map& map, const tilework_form& form, uint32_t flips, stock::vector2* out ) {

	bool turn_x = false;
	bool turn_y = false;
	int32_t quarter = 0;

	tiling_turn ( flips, turn_x, turn_y, quarter );

	for ( int32_t i = 0; i < form.count; i++ ) {

		stock::vector2 at = form.corners [ i ] - stock::vector2 { 0.5f, 0.5f };

		at = { turn_x ? -at.x : at.x, turn_y ? -at.y : at.y };
		at = quarter == 0 ? at : stock::vector2 { at.y * static_cast < float > ( quarter ), -at.x * static_cast < float > ( quarter ) };
		out [ i ] = { at.x * map.cell [ 0 ], at.y * map.cell [ 1 ] };

	}

	return form.count;

}