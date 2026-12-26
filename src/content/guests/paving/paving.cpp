#include "content/guests/paving/paving.h"
#include "content/guests/gleaming/gleaming.h"
#include "content/guests/stamping/stamping.h"
#include "stock/codecs/hex/hex.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/essentials/endian/endian.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::paving_known ( const guest_part& part ) {

	const char* names [ 4 ] = { PAVING_MAP, PAVING_DRAWN, PAVING_SOLID, PAVING_GRID };
	stock::text name = part.from ? sheets_key ( *part.from, part.node ) : stock::text ( );

	for ( const char* one : names )
		if ( name == one )
			return true;

	return false;

}

const content::guest_part* content::paving_find ( const guest_turn& turn, const guest_stand& stand, const char* kind ) {

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];

		if ( part.from && sheets_key ( *part.from, part.node ) == kind )
			return &part;

	}

	return nullptr;

}

void content::paving_put ( guest_turn& turn, const guest_stand& stand, uint64_t key ) {

	const guest_part* map = paving_find ( turn, stand, PAVING_MAP );
	const guest_part* drawn = paving_find ( turn, stand, PAVING_DRAWN );
	const guest_part* solid = paving_find ( turn, stand, PAVING_SOLID );
	const char* channels [ 4 ] = { "r", "g", "b", "a" };

	if ( !map || casting_whole ( *map, "m_Enabled", nullptr, 1 ) == 0 )
		return;

	if ( !turn.flat ) {

		turning_left ( turn.tally, stock::text ( "tile maps in a 3D scene" ) );
		return;

	}

	guest_paving made = { turn, *map, key };

	made.shown = drawn && casting_whole ( *drawn, "m_Enabled", nullptr, 1 ) != 0;
	made.solid = solid && casting_whole ( *solid, "m_Enabled", nullptr, 1 ) != 0;

	if ( made.solid && casting_whole ( *solid, "m_IsTrigger", nullptr, 0 ) != 0 ) {

		turning_left ( turn.tally, stock::text ( "tile maps that only notice what touches them, which do not collide" ) );
		made.solid = false;

	}

	if ( turn.mirrored )
		turning_left ( turn.tally, stock::text ( "tile maps that are mirrored by a negative scale, which are drawn unmirrored" ) );

	for ( int32_t k = 0; k < 4; k++ )
		made.tint [ k ] = casting_real ( *map, "m_Color", channels [ k ], 1.0 ) * ( k == 3 && !made.shown ? 0.0 : 1.0 );

	paving_grid ( made, stand );
	paving_tiles ( made );
	paving_poses ( made );
	paving_colors ( made );
	paving_cells ( made );
	paving_runs ( made );

	bool together = paving_together ( made );

	for ( int32_t i = 0; i < made.layers.count ( ); i++ )
		paving_lay ( made, i, together );

	paving_loose ( made );

	if ( made.solid && !together )
		paving_solid ( made );

}

void content::paving_grid ( guest_paving& in, const guest_stand& stand ) {

	const guest_part* grid = paving_find ( in.turn, stand, PAVING_GRID );

	for ( int32_t at = stand.above, i = 0; !grid && at >= 0 && i < TURNING_DEEPEST; at = in.turn.stands [ at ].above, i++ )
		grid = paving_find ( in.turn, in.turn.stands [ at ], PAVING_GRID );

	in.anchor [ 0 ] = casting_real ( in.part, "m_TileAnchor", "x", 0.5 );
	in.anchor [ 1 ] = casting_real ( in.part, "m_TileAnchor", "y", 0.5 );

	if ( !grid )
		return;

	int64_t layout = casting_whole ( *grid, "m_CellLayout", nullptr, 0 );
	int64_t swizzle = casting_whole ( *grid, "m_CellSwizzle", nullptr, 0 );
	const char* sides [ 2 ] = { "x", "y" };

	for ( int32_t i = 0; i < 2; i++ ) {

		in.cell [ i ] = casting_real ( *grid, "m_CellSize", sides [ i ], 1.0 );
		in.cell [ i ] = in.cell [ i ] > 0.0001 && in.cell [ i ] < PAVING_FAR ? in.cell [ i ] : 1.0;
		in.stride [ i ] = in.cell [ i ] + casting_real ( *grid, "m_CellGap", sides [ i ], 0.0 );
		in.stride [ i ] = in.stride [ i ] > 0.0001 && in.stride [ i ] < PAVING_FAR ? in.stride [ i ] : in.cell [ i ];

	}

	in.lattice = layout == 1 ? guest_lattice::HEX_ROWS : layout == 2 || layout == 3 ? guest_lattice::DIAMOND : guest_lattice::SQUARE;
	in.swapped = swizzle == 2 && in.lattice != guest_lattice::DIAMOND;

	if ( swizzle != 0 && !in.swapped )
		turning_left ( in.turn.tally, stock::text ( "tile maps whose axes are exchanged, which are laid upright" ) );

	if ( !in.swapped )
		return;

	in.lattice = in.lattice == guest_lattice::HEX_ROWS ? guest_lattice::HEX_COLUMNS : in.lattice;
	stock::swap ( in.cell [ 0 ], in.cell [ 1 ] );
	stock::swap ( in.stride [ 0 ], in.stride [ 1 ] );
	stock::swap ( in.anchor [ 0 ], in.anchor [ 1 ] );

}

void content::paving_tiles ( guest_paving& in ) {

	const sheet& from = *in.part.from;
	int32_t list = sheets_child ( from, in.part.node, "m_TileSpriteArray" );

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0 && in.tiles.count ( ) < PAVING_CELLS_MOST; at = from.nodes [ at ].next ) {

		guest_tile made;

		paving_tile ( in, casting_link ( from, sheets_child ( from, at, "m_Data" ) ), made );
		in.tiles.push ( made );

	}

}

void content::paving_tile ( guest_paving& in, const guest_link& link, guest_tile& out ) {

	const int32_t* file = in.turn.company.census.known.find ( link.id );

	if ( link.file == 0 || !file || in.turn.company.census.files [ *file ].asset != asset_kind::PICTURE )
		return;

	const guest_plate& plate = stamping_plate ( in.turn.company, *file );
	const guest_stamp* stamp = stamping_find ( plate, link.file );

	if ( !stamping_fits ( plate, stamp ) )
		return;

	out.file = *file;
	out.stamp = stamp == &plate.whole ? CENSUS_NONE : static_cast < int32_t > ( stamp - plate.stamps.data ( ) );
	out.pixels = plate.pixels;
	out.smooth = plate.smooth;
	out.fine = true;

	for ( int32_t i = 0; i < 2; i++ ) {

		out.pivot [ i ] = stamp->pivot [ i ];
		out.size [ i ] = stamp->size [ i ];

	}

	out.form = paving_form ( in, out, *stamp );
	out.floor = paving_floor ( in, *file, plate, *stamp );
	out.number = out.floor < 0 ? 0 : paving_number ( in.floors [ out.floor ], plate, *stamp );
	out.floor = out.number == 0 ? CENSUS_NONE : out.floor;

}

int32_t content::paving_floor ( guest_paving& in, int32_t file, const guest_plate& plate, const guest_stamp& stamp ) {

	guest_floor made;
	stock::list < int32_t > places [ 2 ];
	int32_t least [ 2 ] = { };
	int32_t apart = 0;

	for ( int32_t i = 0; i < in.floors.count ( ); i++ )
		if ( in.floors [ i ].file == file && in.floors [ i ].size [ 0 ] == stamp.size [ 0 ] && in.floors [ i ].size [ 1 ] == stamp.size [ 1 ] )
			return i;

	made.file = file;
	made.size [ 0 ] = stamp.size [ 0 ];
	made.size [ 1 ] = stamp.size [ 1 ];

	for ( int32_t i = -1; i < plate.stamps.count ( ); i++ ) {

		const guest_stamp& one = i < 0 ? stamp : plate.stamps [ i ];

		if ( one.size [ 0 ] != stamp.size [ 0 ] || one.size [ 1 ] != stamp.size [ 1 ] )
			continue;

		places [ 0 ].push ( one.from [ 0 ] );
		places [ 1 ].push ( plate.height - one.from [ 1 ] - one.size [ 1 ] );

	}

	for ( int32_t k = 0; k < 2; k++ ) {

		stock::sort_in_place ( places [ k ], [ ] ( int32_t a, int32_t b ) {

			return a < b;

		} );

		least [ k ] = places [ k ] [ 0 ];

		for ( int32_t i = 1; i < places [ k ].count ( ); i++ ) {

			int32_t gap = places [ k ] [ i ] - places [ k ] [ i - 1 ] - made.size [ k ];

			if ( gap >= 0 && ( apart == 0 || gap + 1 < apart ) )
				apart = gap + 1;

		}

	}

	made.spacing = apart > 0 ? apart - 1 : 0;
	made.margin = least [ 0 ] % ( made.size [ 0 ] + made.spacing );

	if ( least [ 1 ] % ( made.size [ 1 ] + made.spacing ) != made.margin )
		made.margin = stock::min ( least [ 0 ], least [ 1 ] );

	made.columns = ( plate.width - 2 * made.margin + made.spacing ) / ( made.size [ 0 ] + made.spacing );
	made.rows = ( plate.height - 2 * made.margin + made.spacing ) / ( made.size [ 1 ] + made.spacing );
	in.floors.push ( made );

	return in.floors.count ( ) - 1;

}

int32_t content::paving_number ( const guest_floor& floor, const guest_plate& plate, const guest_stamp& stamp ) {

	int32_t x = stamp.from [ 0 ] - floor.margin;
	int32_t y = plate.height - stamp.from [ 1 ] - stamp.size [ 1 ] - floor.margin;
	int32_t wide = floor.size [ 0 ] + floor.spacing;
	int32_t high = floor.size [ 1 ] + floor.spacing;

	if ( x < 0 || y < 0 || x % wide != 0 || y % high != 0 || x / wide >= floor.columns || y / high >= floor.rows || floor.columns > PAVING_SHEET_MOST || floor.rows > PAVING_SHEET_MOST )
		return 0;

	int32_t number = y / high * floor.columns + x / wide + 1;

	return number > 65535 ? 0 : number;

}

int32_t content::paving_form ( guest_paving& in, const guest_tile& tile, const guest_stamp& stamp ) {

	stock::list < stock::vector2 > made;
	int32_t way = 0;

	if ( !in.solid || in.lattice != guest_lattice::SQUARE || stamp.shape.count ( ) < 3 || stamp.shape.count ( ) > PAVING_CORNERS_MOST )
		return 1;

	for ( const stock::vector2& one : stamp.shape ) {

		double x = ( in.anchor [ 0 ] * in.cell [ 0 ] + ( one.x + ( 0.5 - tile.pivot [ 0 ] ) * tile.size [ 0 ] ) / tile.pixels ) / in.stride [ 0 ];
		double y = ( in.anchor [ 1 ] * in.cell [ 1 ] + ( one.y + ( 0.5 - tile.pivot [ 1 ] ) * tile.size [ 1 ] ) / tile.pixels ) / in.stride [ 1 ];

		if ( x < -0.02 || y < -0.02 || x > 1.02 || y > 1.02 )
			return 1;

		made.push ( { static_cast < float > ( stock::clamp ( x, 0.0, 1.0 ) ), static_cast < float > ( stock::clamp ( y, 0.0, 1.0 ) ) } );

	}

	for ( int32_t i = 0; i < made.count ( ); i++ ) {

		stock::vector2 a = made [ i ];
		stock::vector2 b = made [ ( i + 1 ) % made.count ( ) ];
		stock::vector2 c = made [ ( i + 2 ) % made.count ( ) ];
		float bend = ( b.x - a.x ) * ( c.y - b.y ) - ( b.y - a.y ) * ( c.x - b.x );
		int32_t side = bend > 0.00001f ? 1 : bend < -0.00001f ? -1 : 0;

		if ( side == 0 || ( way != 0 && side != way ) )
			return 1;

		way = side;

	}

	for ( int32_t i = 0; i < in.forms.count ( ); i++ ) {

		bool same = in.forms [ i ].count ( ) == made.count ( );

		for ( int32_t k = 0; same && k < made.count ( ); k++ )
			same = in.forms [ i ] [ k ].x == made [ k ].x && in.forms [ i ] [ k ].y == made [ k ].y;

		if ( same )
			return i + 2;

	}

	in.forms.push ( made );

	return in.forms.count ( ) + 1;

}

void content::paving_poses ( guest_paving& in ) {

	const char* names [ 6 ] = { "e00", "e01", "e10", "e11", "e03", "e13" };
	const sheet& from = *in.part.from;
	int32_t list = sheets_child ( from, in.part.node, "m_TileMatrixArray" );

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0 && in.poses.count ( ) < PAVING_CELLS_MOST; at = from.nodes [ at ].next ) {

		guest_pose made;
		int32_t held = sheets_child ( from, at, "m_Data" );
		bool whole = true;

		for ( int32_t i = 0; i < 6; i++ ) {

			double value = sheets_real ( from, sheets_child ( from, held, names [ i ] ), i == 0 || i == 3 ? 1.0 : 0.0 );
			double near = stock::round ( value );

			value = stock::abs ( value ) < PAVING_FAR ? value : 0.0;
			whole = whole && stock::abs ( value - near ) < 0.001 && stock::abs ( near ) <= 1.0;
			( i < 4 ? made.turn [ i ] : made.shift [ i - 4 ] ) = value;

		}

		const double* turn = made.turn;
		bool straight = stock::abs ( turn [ 0 ] ) > 0.5 && stock::abs ( turn [ 3 ] ) > 0.5 && stock::abs ( turn [ 1 ] ) < 0.001 && stock::abs ( turn [ 2 ] ) < 0.001;
		bool crossed = stock::abs ( turn [ 1 ] ) > 0.5 && stock::abs ( turn [ 2 ] ) > 0.5 && stock::abs ( turn [ 0 ] ) < 0.001 && stock::abs ( turn [ 3 ] ) < 0.001;

		made.plain = whole && ( straight || crossed ) && stock::abs ( made.shift [ 0 ] ) < 0.001 && stock::abs ( made.shift [ 1 ] ) < 0.001;

		if ( made.plain && straight )
			made.flips = static_cast < uint8_t > ( ( turn [ 0 ] < 0.0 ? PAVING_FLIP_X : 0u ) | ( turn [ 3 ] < 0.0 ? PAVING_FLIP_Y : 0u ) );
		else if ( made.plain )
			made.flips = static_cast < uint8_t > ( PAVING_FLIP_AXES | ( turn [ 1 ] > 0.0 ? PAVING_FLIP_X : 0u ) | ( turn [ 2 ] > 0.0 ? PAVING_FLIP_Y : 0u ) );

		in.poses.push ( made );

	}

	if ( in.poses.empty ( ) )
		in.poses.emplace ( );

}

void content::paving_colors ( guest_paving& in ) {

	const char* names [ 4 ] = { "r", "g", "b", "a" };
	const sheet& from = *in.part.from;
	int32_t list = sheets_child ( from, in.part.node, "m_TileColorArray" );

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0 && in.colors.count ( ) < PAVING_CELLS_MOST; at = from.nodes [ at ].next ) {

		stock::vector4 made = { 1.0f, 1.0f, 1.0f, 1.0f };
		float* to [ 4 ] = { &made.x, &made.y, &made.z, &made.w };

		for ( int32_t k = 0; k < 4; k++ )
			*to [ k ] = static_cast < float > ( sheets_real ( from, sheets_child ( from, sheets_child ( from, at, "m_Data" ), names [ k ] ), 1.0 ) );

		in.colors.push ( made );

	}

	if ( in.colors.empty ( ) )
		in.colors.push ( { 1.0f, 1.0f, 1.0f, 1.0f } );

}

void content::paving_forms ( const guest_paving& in, stock::list < int32_t >& out ) {

	const sheet& from = *in.part.from;
	int32_t list = sheets_child ( from, in.part.node, "m_TileAssetArray" );

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0 && out.count ( ) < PAVING_CELLS_MOST; at = from.nodes [ at ].next ) {

		guest_link link = casting_link ( from, sheets_child ( from, at, "m_Data" ) );
		const int32_t* file = in.turn.company.census.known.find ( link.id );
		sheet* held = nullptr;
		stock::text why;
		int64_t way = 1;

		if ( file && casting_sheet ( in.turn.company, in.turn.company.census.files [ *file ], held, why ) )
			for ( const sheet_page& page : held->pages )
				if ( page.id == link.file || held->pages.count ( ) == 1 )
					way = sheets_whole ( *held, sheets_child ( *held, held->nodes [ page.root ].first, "m_ColliderType" ), sheets_whole ( *held, sheets_child ( *held, held->nodes [ page.root ].first, "m_DefaultColliderType" ), 1 ) );

		out.push ( static_cast < int32_t > ( stock::clamp < int64_t > ( way, 0, 2 ) ) );

	}

}

void content::paving_cells ( guest_paving& in ) {

	const sheet& from = *in.part.from;
	int32_t list = sheets_child ( from, in.part.node, "m_Tiles" );
	stock::list < int32_t > ways;
	stock::table < int64_t, int32_t > taken;
	int32_t loose = 0;

	paving_forms ( in, ways );

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

		int32_t place = sheets_child ( from, at, "first" );
		int32_t held = sheets_child ( from, at, "second" );
		int64_t x = sheets_whole ( from, sheets_child ( from, place, "x" ), 0 );
		int64_t y = sheets_whole ( from, sheets_child ( from, place, "y" ), 0 );
		int64_t tile = sheets_whole ( from, sheets_child ( from, held, "m_TileSpriteIndex" ), CENSUS_NONE );
		int64_t pose = sheets_whole ( from, sheets_child ( from, held, "m_TileMatrixIndex" ), 0 );
		int64_t color = sheets_whole ( from, sheets_child ( from, held, "m_TileColorIndex" ), 0 );
		int64_t asset = sheets_whole ( from, sheets_child ( from, held, "m_TileIndex" ), CENSUS_NONE );
		guest_cell made;

		if ( in.swapped )
			stock::swap ( x, y );

		if ( x < -PAVING_FAR || y < -PAVING_FAR || x > PAVING_FAR || y > PAVING_FAR || in.cells.count ( ) >= PAVING_CELLS_MOST ) {

			turning_left ( in.turn.tally, stock::text ( "tiles too far from the others" ) );
			continue;

		}

		made.x = static_cast < int32_t > ( x );
		made.y = static_cast < int32_t > ( y );
		made.z = static_cast < int32_t > ( stock::clamp < int64_t > ( sheets_whole ( from, sheets_child ( from, place, "z" ), 0 ), -PAVING_FAR, PAVING_FAR ) );
		made.tile = tile >= 0 && tile < in.tiles.count ( ) && in.tiles [ static_cast < int32_t > ( tile ) ].fine ? static_cast < int32_t > ( tile ) : CENSUS_NONE;
		made.pose = pose >= 0 && pose < in.poses.count ( ) ? static_cast < int32_t > ( pose ) : 0;
		made.color = color >= 0 && color < in.colors.count ( ) ? static_cast < int32_t > ( color ) : 0;

		int32_t way = asset >= 0 && asset < ways.count ( ) ? ways [ static_cast < int32_t > ( asset ) ] : 1;

		made.form = !in.solid || way == 0 ? 0 : way == 1 && made.tile >= 0 ? in.tiles [ made.tile ].form : way == 2 ? 1 : 0;

		int64_t spot = y * PAVING_FAR * 4 + x;
		const int32_t* there = taken.find ( spot );

		if ( made.tile < 0 && tile >= 0 && tile < 65535 )
			turning_left ( in.turn.tally, stock::text ( "tiles whose picture is not there" ) );

		if ( made.tile < 0 && made.form == 0 )
			continue;

		if ( there ) {

			turning_left ( in.turn.tally, stock::text ( "tiles that lie above another tile of the same map" ) );

			if ( in.cells [ *there ].z < made.z )
				in.cells [ *there ] = made;

			continue;

		}

		taken.set ( spot, in.cells.count ( ) );
		in.cells.push ( made );

	}

	for ( guest_cell& one : in.cells ) {

		one.layer = one.tile < 0 ? CENSUS_NONE : paving_layer ( in, one );
		loose += one.tile >= 0 && one.layer < 0 ? 1 : 0;

	}

	for ( int32_t i = PAVING_LOOSE_MOST; i < loose; i++ )
		turning_left ( in.turn.tally, stock::text ( "tiles that fit no even sheet, past the first 4096 of a map" ) );

}

int32_t content::paving_layer ( guest_paving& in, const guest_cell& cell ) {

	const guest_tile& tile = in.tiles [ cell.tile ];
	const guest_pose& pose = in.poses [ cell.pose ];
	bool centered [ 2 ] = { stock::abs ( tile.pivot [ 0 ] - 0.5 ) < 0.001, stock::abs ( tile.pivot [ 1 ] - 0.5 ) < 0.001 };
	bool hexagons = in.lattice == guest_lattice::HEX_ROWS || in.lattice == guest_lattice::HEX_COLUMNS;

	if ( tile.floor < 0 || !pose.plain || ( ( pose.flips & PAVING_FLIP_X ) != 0 && !centered [ 0 ] ) || ( ( pose.flips & PAVING_FLIP_Y ) != 0 && !centered [ 1 ] ) )
		return CENSUS_NONE;

	if ( ( pose.flips & PAVING_FLIP_AXES ) != 0 && ( hexagons || !centered [ 0 ] || !centered [ 1 ] || tile.size [ 0 ] != tile.size [ 1 ] ) )
		return CENSUS_NONE;

	for ( int32_t i = 0; i < in.layers.count ( ); i++ ) {

		guest_layer& one = in.layers [ i ];
		const guest_tile& other = in.tiles [ one.tile ];

		if ( other.floor != tile.floor || one.color != cell.color || stock::abs ( other.pivot [ 0 ] - tile.pivot [ 0 ] ) > 0.0001 || stock::abs ( other.pivot [ 1 ] - tile.pivot [ 1 ] ) > 0.0001 )
			continue;

		one.cells++;

		return i;

	}

	if ( in.layers.count ( ) >= PAVING_LAYERS_MOST )
		return CENSUS_NONE;

	in.layers.push ( { cell.tile, cell.color, 1 } );

	return in.layers.count ( ) - 1;

}

void content::paving_runs ( guest_paving& in ) {

	const sheet& from = *in.part.from;
	int32_t list = sheets_child ( from, in.part.node, "m_AnimatedTiles" );
	double pace = casting_real ( in.part, "m_AnimationFrameRate", nullptr, 1.0 );
	stock::table < int64_t, int32_t > cells;

	if ( list < 0 || from.nodes [ list ].first < 0 )
		return;

	for ( int32_t i = 0; i < in.cells.count ( ); i++ )
		cells.set ( static_cast < int64_t > ( in.cells [ i ].y ) * PAVING_FAR * 4 + in.cells [ i ].x, i );

	for ( int32_t at = from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

		int32_t place = sheets_child ( from, at, "first" );
		int32_t held = sheets_child ( from, at, "second" );
		int32_t steps = sheets_child ( from, held, "m_AnimatedSprites" );
		int64_t x = stock::clamp < int64_t > ( sheets_whole ( from, sheets_child ( from, place, in.swapped ? "y" : "x" ), 0 ), -PAVING_FAR, PAVING_FAR );
		int64_t y = stock::clamp < int64_t > ( sheets_whole ( from, sheets_child ( from, place, in.swapped ? "x" : "y" ), 0 ), -PAVING_FAR, PAVING_FAR );
		const int32_t* cell = cells.find ( y * PAVING_FAR * 4 + x );
		guest_run made;
		bool known = false;
		bool fine = true;

		if ( !cell || in.cells [ *cell ].layer < 0 || steps < 0 ) {

			turning_left ( in.turn.tally, stock::text ( "moving tiles that fit no even sheet" ) );
			continue;

		}

		made.tile = in.cells [ *cell ].tile;
		made.rate = stock::clamp ( pace * sheets_real ( from, sheets_child ( from, held, "m_AnimationSpeed" ), 1.0 ), 0.001, 1000.0 );

		for ( const guest_run& one : in.runs )
			known = known || one.tile == made.tile;

		if ( known )
			continue;

		for ( int32_t step = from.nodes [ steps ].first; step >= 0 && made.steps.count ( ) < PAVING_STEPS_MOST; step = from.nodes [ step ].next ) {

			guest_tile shown;

			paving_tile ( in, casting_link ( from, step ), shown );
			fine = fine && shown.fine && shown.floor >= 0 && shown.floor == in.tiles [ made.tile ].floor;
			made.steps.push ( shown.number );

		}

		if ( fine && !made.steps.empty ( ) )
			in.runs.push ( made );
		else
			turning_left ( in.turn.tally, stock::text ( "moving tiles whose pictures are of several sheets" ) );

	}

}

void content::paving_point ( const guest_paving& in, double x, double y, double& out_x, double& out_y ) {

	double odd = stock::floor ( stock::abs ( in.lattice == guest_lattice::HEX_ROWS ? y : x ) + 0.5 );
	double aside = odd - 2.0 * stock::floor ( odd * 0.5 );

	out_x = x * in.stride [ 0 ];
	out_y = y * in.stride [ 1 ];

	if ( in.lattice == guest_lattice::DIAMOND ) {

		out_x = ( x - y ) * 0.5 * in.stride [ 0 ];
		out_y = ( x + y ) * 0.5 * in.stride [ 1 ];

	} else if ( in.lattice == guest_lattice::HEX_ROWS ) {

		out_x = ( x + 0.5 * aside - 0.5 ) * in.stride [ 0 ];
		out_y = ( y * 0.75 - 0.5 ) * in.stride [ 1 ];

	} else if ( in.lattice == guest_lattice::HEX_COLUMNS ) {

		out_x = ( x * 0.75 - 0.5 ) * in.stride [ 0 ];
		out_y = ( y + 0.5 * aside - 0.5 ) * in.stride [ 1 ];

	}

}

void content::paving_corner ( const guest_paving& in, const guest_tile& tile, double& out_x, double& out_y ) {

	out_x = in.anchor [ 0 ] * in.cell [ 0 ];
	out_y = in.anchor [ 1 ] * in.cell [ 1 ];

	if ( in.lattice == guest_lattice::DIAMOND ) {

		out_x = ( in.anchor [ 0 ] - in.anchor [ 1 ] ) * 0.5 * in.cell [ 0 ];
		out_y = ( in.anchor [ 0 ] + in.anchor [ 1 ] ) * 0.5 * in.cell [ 1 ];

	} else if ( in.lattice != guest_lattice::SQUARE ) {

		out_x = in.stride [ 0 ] * 0.5 + in.anchor [ 0 ] * in.cell [ 0 ] * ( in.lattice == guest_lattice::HEX_ROWS ? 1.0 : 0.75 );
		out_y = in.stride [ 1 ] * 0.5 + in.anchor [ 1 ] * in.cell [ 1 ] * ( in.lattice == guest_lattice::HEX_ROWS ? 0.75 : 1.0 );

	}

	out_x -= tile.pivot [ 0 ] * tile.size [ 0 ] / tile.pixels;
	out_y -= tile.pivot [ 1 ] * tile.size [ 1 ] / tile.pixels;

}

bool content::paving_range ( const guest_paving& in, int32_t layer, int32_t from [ 2 ], int32_t size [ 2 ] ) {

	int32_t to [ 2 ] = { };
	bool any = false;

	for ( const guest_cell& one : in.cells ) {

		if ( layer >= 0 ? one.layer != layer : one.form == 0 )
			continue;

		from [ 0 ] = any ? stock::min ( from [ 0 ], one.x ) : one.x;
		from [ 1 ] = any ? stock::min ( from [ 1 ], one.y ) : one.y;
		to [ 0 ] = any ? stock::max ( to [ 0 ], one.x ) : one.x;
		to [ 1 ] = any ? stock::max ( to [ 1 ], one.y ) : one.y;
		any = true;

	}

	if ( !any )
		return false;

	from [ 0 ] -= in.lattice == guest_lattice::HEX_COLUMNS ? from [ 0 ] & 1 : 0;
	from [ 1 ] -= in.lattice == guest_lattice::HEX_ROWS ? from [ 1 ] & 1 : 0;
	size [ 0 ] = to [ 0 ] - from [ 0 ] + 1;
	size [ 1 ] = to [ 1 ] - from [ 1 ] + 1;

	return size [ 0 ] <= PAVING_SIDE_MOST && size [ 1 ] <= PAVING_SIDE_MOST && static_cast < int64_t > ( size [ 0 ] ) * size [ 1 ] <= PAVING_AREA_MOST;

}

bool content::paving_together ( const guest_paving& in ) {

	stock::table < int32_t, int32_t > forms;
	double x = 0.0;
	double y = 0.0;

	if ( !in.solid || in.layers.count ( ) != 1 )
		return false;

	const guest_tile& tile = in.tiles [ in.layers [ 0 ].tile ];

	paving_corner ( in, tile, x, y );
	x -= in.lattice == guest_lattice::DIAMOND ? -0.5 * tile.size [ 0 ] / tile.pixels : ( in.stride [ 0 ] - tile.size [ 0 ] / tile.pixels ) * 0.5;

	if ( stock::abs ( x ) > in.cell [ 0 ] * 0.01 || stock::abs ( y ) > in.cell [ 1 ] * 0.01 )
		return false;

	for ( const guest_cell& one : in.cells ) {

		if ( one.layer < 0 )
			return false;

		int32_t number = in.tiles [ one.tile ].number;
		const int32_t* known = forms.find ( number );

		if ( known && *known != one.form )
			return false;

		forms.set ( number, one.form );

	}

	return true;

}

void content::paving_buffer ( guest_paving& in, uint64_t key, int32_t layer, const int32_t from [ 2 ], const int32_t size [ 2 ] ) {

	int64_t count = static_cast < int64_t > ( size [ 0 ] ) * size [ 1 ];
	stock::list < uint8_t > bytes;
	bool flipped = false;

	bytes.fill ( static_cast < int32_t > ( 4 + count * 3 ), 0 );
	stock::write_le16 ( bytes.data ( ), static_cast < uint16_t > ( size [ 0 ] ) );
	stock::write_le16 ( bytes.data ( ) + 2, static_cast < uint16_t > ( size [ 1 ] ) );

	for ( const guest_cell& one : in.cells ) {

		if ( layer >= 0 ? one.layer != layer : one.form == 0 )
			continue;

		int64_t at = static_cast < int64_t > ( one.y - from [ 1 ] ) * size [ 0 ] + one.x - from [ 0 ];
		uint8_t flips = layer >= 0 || one.form > 1 ? in.poses [ one.pose ].flips : 0;

		stock::write_le16 ( bytes.data ( ) + 4 + at * 2, static_cast < uint16_t > ( layer >= 0 ? in.tiles [ one.tile ].number : one.form ) );
		bytes [ static_cast < int32_t > ( 4 + count * 2 + at ) ] = flips;
		flipped = flipped || flips != 0;

	}

	if ( !flipped )
		bytes.cut ( static_cast < int32_t > ( 4 + count * 2 ) );

	turning_words ( in.turn, key, "tile_map_2d.cells", stock::hex_write ( bytes.data ( ), bytes.count ( ) ) );

}

void content::paving_map ( guest_paving& in, uint64_t key, const int32_t from [ 2 ], const int32_t size [ 2 ], const double aside [ 2 ] ) {

	double x = 0.0;
	double y = 0.0;

	paving_point ( in, from [ 0 ], from [ 1 ], x, y );

	const double place [ 3 ] = { x + aside [ 0 ], y + aside [ 1 ], 0.0 };

	turning_numbers ( in.turn, key, "position.value", place, 3 );
	turning_number ( in.turn, key, "tile_map_2d.width", size [ 0 ] );
	turning_number ( in.turn, key, "tile_map_2d.height", size [ 1 ] );
	turning_numbers ( in.turn, key, "tile_map_2d.cell", in.stride, 2 );
	turning_number ( in.turn, key, "tile_map_2d.grid", static_cast < double > ( static_cast < int32_t > ( in.lattice ) ) );

}

void content::paving_lay ( guest_paving& in, int32_t layer, bool together ) {

	const guest_layer& one = in.layers [ layer ];
	const guest_tile& tile = in.tiles [ one.tile ];
	const guest_floor& floor = in.floors [ tile.floor ];
	const guest_plate& plate = stamping_plate ( in.turn.company, tile.file );
	const stock::vector4& own = in.colors [ one.color ];
	const double color [ 4 ] = { own.x * in.tint [ 0 ], own.y * in.tint [ 1 ], own.z * in.tint [ 2 ], own.w * in.tint [ 3 ] };
	const double art [ 2 ] = { tile.size [ 0 ] / tile.pixels, tile.size [ 1 ] / tile.pixels };
	uint64_t key = turning_key ( in.turn, in.part.id, PAVING_KEY_LAYER + layer );
	stock::writer picture;
	stock::writer name;
	int32_t from [ 2 ] = { };
	int32_t size [ 2 ] = { };
	double aside [ 2 ] = { };

	if ( !paving_range ( in, layer, from, size ) ) {

		for ( int32_t i = 0; i < one.cells; i++ )
			turning_left ( in.turn.tally, stock::text ( "tiles of maps that spread too far" ) );

		return;

	}

	const stock::text& relative = in.turn.company.census.files [ tile.file ].relative;

	name.add ( "Tiles" );

	if ( in.layers.count ( ) > 1 )
		name.add ( " (" ).add ( stock::path_stem ( relative ) ).letter ( ')' );

	picture.add ( in.turn.prefix ).add ( relative );

	if ( floor.margin != 0 || floor.spacing != 0 || floor.columns * floor.size [ 0 ] != plate.width || floor.rows * floor.size [ 1 ] != plate.height )
		picture.add ( "#grid=" ).number ( floor.size [ 0 ] ).letter ( ',' ).number ( floor.size [ 1 ] ).letter ( ',' ).number ( floor.margin ).letter ( ',' ).number ( floor.spacing );

	paving_corner ( in, tile, aside [ 0 ], aside [ 1 ] );
	aside [ 0 ] -= in.lattice == guest_lattice::DIAMOND ? -0.5 * art [ 0 ] : ( in.stride [ 0 ] - art [ 0 ] ) * 0.5;
	turning_entity ( in.turn, key, name.take ( ), in.key, in.children++ );
	paving_map ( in, key, from, size, aside );
	turning_words ( in.turn, key, "tile_map_2d.picture", picture.take ( ) );
	turning_number ( in.turn, key, "tile_map_2d.columns", floor.columns );
	turning_number ( in.turn, key, "tile_map_2d.rows", floor.rows );
	turning_numbers ( in.turn, key, "tile_map_2d.color", color, 4 );
	turning_truth ( in.turn, key, "tile_map_2d.smooth", tile.smooth );

	if ( stock::abs ( art [ 0 ] - in.stride [ 0 ] ) > 0.0001 || stock::abs ( art [ 1 ] - in.stride [ 1 ] ) > 0.0001 )
		turning_numbers ( in.turn, key, "tile_map_2d.art", art, 2 );

	if ( together ) {

		turning_truth ( in.turn, key, "tile_map_2d.solid", true );
		gleaming_rest ( in.turn, key );
		turning_truth ( in.turn, key, "tile_map_2d.joined", true );

	}

	paving_rules ( in, key, layer, together );
	paving_buffer ( in, key, layer, from, size );

}

void content::paving_solid ( guest_paving& in ) {

	uint64_t key = turning_key ( in.turn, in.part.id, PAVING_KEY_SOLID );
	int32_t from [ 2 ] = { };
	int32_t size [ 2 ] = { };
	const double aside [ 2 ] = { };

	if ( !paving_range ( in, CENSUS_NONE, from, size ) )
		return;

	turning_entity ( in.turn, key, stock::text ( "Walls" ), in.key, in.children++ );
	paving_map ( in, key, from, size, aside );
	turning_truth ( in.turn, key, "tile_map_2d.solid", true );
	gleaming_rest ( in.turn, key );
	turning_truth ( in.turn, key, "tile_map_2d.joined", true );
	paving_rules ( in, key, CENSUS_NONE, true );
	paving_buffer ( in, key, CENSUS_NONE, from, size );

}

void content::paving_loose ( guest_paving& in ) {

	int32_t laid = 0;

	for ( const guest_cell& one : in.cells ) {

		if ( one.tile < 0 || one.layer >= 0 || laid >= PAVING_LOOSE_MOST )
			continue;

		const guest_tile& tile = in.tiles [ one.tile ];
		const guest_plate& plate = stamping_plate ( in.turn.company, tile.file );
		const guest_stamp& stamp = tile.stamp < 0 ? plate.whole : plate.stamps [ tile.stamp ];
		const guest_pose& pose = in.poses [ one.pose ];
		const stock::vector4& own = in.colors [ one.color ];
		const double color [ 4 ] = { own.x * in.tint [ 0 ], own.y * in.tint [ 1 ], own.z * in.tint [ 2 ], own.w * in.tint [ 3 ] };
		const double art [ 2 ] = { tile.size [ 0 ] / tile.pixels, tile.size [ 1 ] / tile.pixels };
		bool turned = pose.turn [ 0 ] * pose.turn [ 3 ] - pose.turn [ 1 ] * pose.turn [ 2 ] < 0.0;
		const double pivot [ 2 ] = { turned ? 1.0 - tile.pivot [ 0 ] : tile.pivot [ 0 ], tile.pivot [ 1 ] };
		const double scale [ 2 ] = { stock::sqrt ( pose.turn [ 0 ] * pose.turn [ 0 ] + pose.turn [ 2 ] * pose.turn [ 2 ] ), stock::sqrt ( pose.turn [ 1 ] * pose.turn [ 1 ] + pose.turn [ 3 ] * pose.turn [ 3 ] ) };
		double angle = scale [ 1 ] > 0.000001 ? stock::atan2 ( -pose.turn [ 1 ], pose.turn [ 3 ] ) : 0.0;
		uint64_t key = turning_key ( in.turn, static_cast < int64_t > ( stock::hash_of ( in.part.id ) ^ stock::hash_of ( static_cast < int64_t > ( one.y ) * PAVING_FAR * 4 + one.x ) ), PAVING_KEY_LOOSE );
		double x = 0.0;
		double y = 0.0;
		double corner [ 2 ] = { };

		paving_point ( in, one.x, one.y, x, y );
		paving_corner ( in, tile, corner [ 0 ], corner [ 1 ] );

		const double place [ 3 ] = { x + corner [ 0 ] + tile.pivot [ 0 ] * art [ 0 ] + pose.shift [ 0 ], y + corner [ 1 ] + tile.pivot [ 1 ] * art [ 1 ] + pose.shift [ 1 ], 0.0 };

		turning_entity ( in.turn, key, stock::text ( "Tile" ), in.key, in.children++ );
		turning_numbers ( in.turn, key, "position.value", place, 3 );

		if ( stock::abs ( angle ) > 0.0000001 )
			turning_number ( in.turn, key, "rotation_2d.angle", angle );

		if ( stock::abs ( scale [ 0 ] - 1.0 ) > 0.0001 || stock::abs ( scale [ 1 ] - 1.0 ) > 0.0001 )
			turning_numbers ( in.turn, key, "scale_2d.value", scale, 2 );

		turning_words ( in.turn, key, "sprite_2d.picture", stock::writer ( ).add ( in.turn.prefix ).add ( in.turn.company.census.files [ tile.file ].relative ).add ( stamping_part ( plate, stamp ) ).take ( ) );
		turning_numbers ( in.turn, key, "sprite_2d.color", color, 4 );
		turning_numbers ( in.turn, key, "sprite_2d.size", art, 2 );
		turning_numbers ( in.turn, key, "sprite_2d.pivot", pivot, 2 );
		turning_truth ( in.turn, key, "sprite_2d.smooth", tile.smooth );

		if ( turned )
			turning_truth ( in.turn, key, "sprite_2d.flip_x", true );

		laid++;

	}

}

void content::paving_rules ( guest_paving& in, uint64_t key, int32_t layer, bool together ) {

	stock::list < int32_t > forms;
	stock::writer out;
	bool any = false;

	out.add ( "lathe tiles 1\n" );

	for ( const guest_cell& one : in.cells ) {

		if ( !together || ( layer >= 0 ? one.layer != layer : one.form < 2 ) )
			continue;

		int32_t tile = layer >= 0 ? in.tiles [ one.tile ].number : one.form;

		while ( forms.count ( ) <= tile )
			forms.push ( 1 );

		forms [ tile ] = one.form;

	}

	for ( int32_t i = 1; i < forms.count ( ); i++ ) {

		if ( forms [ i ] == 1 )
			continue;

		any = true;
		out.add ( "tile " ).number ( i );

		if ( forms [ i ] == 0 ) {

			out.add ( " open\n" );
			continue;

		}

		out.add ( " shape" );

		for ( const stock::vector2& corner : in.forms [ forms [ i ] - 2 ] ) {

			turning_value ( out.letter ( ' ' ), static_cast < double > ( corner.x ) );
			turning_value ( out.letter ( ' ' ), static_cast < double > ( corner.y ) );

		}

		out.letter ( '\n' );

	}

	for ( const guest_run& one : in.runs ) {

		if ( layer < 0 || in.tiles [ one.tile ].floor != in.tiles [ in.layers [ layer ].tile ].floor )
			continue;

		any = true;
		out.add ( "turn " ).number ( in.tiles [ one.tile ].number ).add ( " rate " );
		turning_value ( out, one.rate );

		for ( int32_t step : one.steps )
			out.letter ( ' ' ).number ( step );

		out.letter ( '\n' );

	}

	if ( !any )
		return;

	stock::text letters = out.take ( );
	stock::list < guest_side >& sides = in.turn.tally.sides;
	int32_t before = 0;

	for ( const guest_side& one : sides ) {

		if ( one.letters == letters && one.from == in.turn.source ) {

			turning_words ( in.turn, key, "tile_map_2d.rules", stock::writer ( ).add ( in.turn.prefix ).add ( one.to ).take ( ) );
			return;

		}

		before += one.from == in.turn.source ? 1 : 0;

	}

	guest_side& made = sides.emplace ( );

	made.from = in.turn.source;
	made.to = stock::writer ( ).add ( in.turn.source.get ( ), in.turn.source.size ( ) - stock::path_extension ( in.turn.source ).size ( ) - 1 ).add ( "-tiles" ).number ( before + 1 ).add ( ".tiles" ).take ( );
	made.letters = letters;
	turning_words ( in.turn, key, "tile_map_2d.rules", stock::writer ( ).add ( in.turn.prefix ).add ( made.to ).take ( ) );

}