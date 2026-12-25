#include "films/hevc/levels/levels.h"
#include "films/hevc/asking/asking.h"
#include "films/hevc/tables/orders/orders.h"
#include "films/hevc/units/units.h"
#include "stock/essentials/basics/basics.h"

int32_t films::hevc_order_pick ( const hevc_decoder& of, int32_t size, int32_t plane, int32_t mode ) {

	if ( mode < 0 || !( size == 2 || ( size == 3 && ( plane == 0 || of.now.chroma == 3 ) ) ) )
		return 0;

	return mode >= 6 && mode <= 14 ? 2 : mode >= 22 && mode <= 30 ? 1 : 0;

}

int32_t films::hevc_last_ask ( hevc_walk& in, int32_t first, const hevc_block& block ) {

	int32_t offset = block.plane == 0 ? 3 * ( block.size - 2 ) + ( ( block.size - 1 ) >> 2 ) : 15;
	int32_t shift = block.plane == 0 ? ( block.size + 1 ) >> 2 : block.size - 2;
	int32_t most = block.size * 2 - 1;
	int32_t made = 0;

	while ( made < most && avc_bin ( in.chances, first + offset + ( made >> shift ) ) )
		made++;

	return made;

}

int32_t films::hevc_last_more ( hevc_walk& in, int32_t prefix ) {

	if ( prefix < 4 )
		return prefix;

	int32_t bits = ( prefix >> 1 ) - 1;

	return ( ( 2 + ( prefix & 1 ) ) << bits ) + hevc_even_bins ( in, bits );

}

int32_t films::hevc_level_rest ( hevc_walk& in, int32_t rice ) {

	int32_t ones = hevc_even_run ( in, HEVC_RUN_MOST );

	if ( ones < 4 )
		return ( ones << rice ) + hevc_even_bins ( in, rice );

	if ( ones - 3 + rice > HEVC_ESCAPE_MOST ) {

		in.damaged = true;
		return 0;

	}

	return ( ( ( 1 << ( ones - 3 ) ) + 2 ) << rice ) + hevc_even_bins ( in, ones - 3 + rice );

}

void films::hevc_group_places ( hevc_walk& in, const hevc_block& block, hevc_group& group, int32_t from, bool given ) {

	const uint8_t small [ 16 ] = { 0, 1, 4, 5, 2, 3, 4, 5, 6, 6, 8, 8, 7, 7, 8, 8 };
	const uint8_t patterns [ 4 ] [ 16 ] = {

		{ 2, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0 },
		{ 2, 2, 2, 2, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 },
		{ 2, 1, 0, 0, 2, 1, 0, 0, 2, 1, 0, 0, 2, 1, 0, 0 },
		{ 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2 }

	};
	int32_t side = block.groups [ group.y ] [ group.x + 1 ] | block.groups [ group.y + 1 ] [ group.x ] << 1;
	const uint8_t* pattern = block.size == 2 ? small : patterns [ side ];
	int32_t base = HEVC_CHANCE_LEVEL_ANY + ( block.plane == 0 ? 0 : HEVC_LEVEL_CHROMA );
	int32_t first = base;

	if ( block.loose ) {

		pattern = nullptr;
		base += block.plane == 0 ? HEVC_LEVEL_STILL : HEVC_LEVEL_STILL_CHROMA;
		first = base;

	} else if ( block.size > 2 ) {

		if ( block.plane == 0 )
			base += ( group.which > 0 ? 3 : 0 ) + ( block.size > 3 ? 21 : block.order == 0 ? 9 : 15 );
		else
			base += block.size == 3 ? 9 : 12;

		if ( group.which > 0 )
			first = base + pattern [ 0 ];

	}

	for ( int32_t n = from; n > 0; n-- ) {

		int32_t place = block.inner [ n ];
		int32_t at = ( place >> 4 ) * 4 + ( place & 15 );

		if ( avc_bin ( in.chances, base + ( pattern ? pattern [ at ] : 0 ) ) )
			group.places [ group.count++ ] = static_cast < uint8_t > ( n );

	}

	if ( from >= 0 && ( ( given && group.count == 0 ) || avc_bin ( in.chances, first ) ) )
		group.places [ group.count++ ] = 0;

}

void films::hevc_group_levels ( const hevc_decoder& of, hevc_walk& in, hevc_block& block, hevc_group& group ) {

	int32_t set = ( group.which > 0 && block.plane == 0 ? 2 : 0 ) + ( block.rest == 0 ? 1 : 0 );
	int32_t chroma = block.plane == 0 ? 0 : 1;
	int32_t asked = stock::min ( group.count, HEVC_LEVEL_ASKED );
	int32_t bigger = -1;

	block.rest = 1;

	for ( int32_t i = 0; i < group.count; i++ )
		group.levels [ i ] = 1;

	for ( int32_t i = 0; i < asked; i++ ) {

		bool more = avc_bin ( in.chances, HEVC_CHANCE_LEVEL_MORE + chroma * 16 + set * 4 + stock::min ( block.rest, 3 ) );

		if ( more ) {

			group.levels [ i ] = 2;
			block.rest = 0;
			bigger = bigger < 0 ? i : bigger;

		} else if ( block.rest > 0 )
			block.rest++;

	}

	if ( bigger >= 0 && avc_bin ( in.chances, HEVC_CHANCE_LEVEL_THREE + chroma * 4 + set ) )
		group.levels [ bigger ] = 3;

	bool hidden = block.hide && group.places [ 0 ] - group.places [ group.count - 1 ] > 3;
	int32_t signs = group.count - ( hidden ? 1 : 0 );
	int32_t given = hevc_even_bins ( in, signs ) << ( hidden ? 1 : 0 );
	int32_t kind = ( chroma == 0 ? 2 : 0 ) + ( block.still || in.exact ? 1 : 0 );
	int32_t rice = of.now.stats ? in.stats [ kind ] >> 2 : 0;
	int32_t sum = 0;
	bool fresh = true;

	for ( int32_t i = 0; i < group.count; i++ ) {

		int32_t& level = group.levels [ i ];

		if ( level == ( i >= HEVC_LEVEL_ASKED ? 1 : i == bigger ? 3 : 2 ) ) {

			int32_t rest = hevc_level_rest ( in, rice );

			level += rest;

			if ( level > 3 * ( 1 << rice ) )
				rice = of.now.stats ? rice + 1 : stock::min ( rice + 1, 4 );

			if ( fresh && of.now.stats ) {

				uint8_t& stat = in.stats [ kind ];

				if ( rest >= 3 << ( stat >> 2 ) )
					stat++;
				else if ( rest * 2 < 1 << ( stat >> 2 ) && stat > 0 )
					stat--;

			}

			fresh = false;

		}

		sum += level;

		if ( ( given >> ( group.count - 1 - i ) ) & 1 )
			level = -level;

	}

	if ( hidden && ( sum & 1 ) != 0 )
		group.levels [ group.count - 1 ] = -group.levels [ group.count - 1 ];

}

void films::hevc_levels_read ( hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y, int32_t size, int32_t plane, int32_t mode, int32_t scale ) {

	int32_t chroma = plane == 0 ? 0 : 1;
	bool straight = mode == HEVC_MODE_ACROSS || mode == HEVC_MODE_DOWN;
	int32_t add = 0;
	hevc_block block;

	block.size = size;
	block.plane = plane;
	block.still = of.look.still && !in.exact && size <= of.look.still_most && avc_bin ( in.chances, HEVC_CHANCE_STILL + chroma );
	block.loose = of.now.still_context && ( block.still || in.exact );

	if ( block.still || in.exact ) {

		if ( mode < 0 && of.now.add_told && avc_bin ( in.chances, HEVC_CHANCE_ADD + chroma ) )
			add = avc_bin ( in.chances, HEVC_CHANCE_ADD_WAY + chroma ) ? HEVC_TASK_ADD_DOWN : HEVC_TASK_ADD_ACROSS;
		else if ( straight && of.now.add_silent )
			add = mode == HEVC_MODE_DOWN ? HEVC_TASK_ADD_DOWN : HEVC_TASK_ADD_ACROSS;

	}

	block.hide = of.look.signs_hidden && !in.exact && add == 0;
	block.order = hevc_order_pick ( of, size, plane, mode );
	block.inner = hevc_order_4 [ block.order ];
	block.outer = size == 5 ? hevc_order_8 : size == 4 ? hevc_order_4 [ 0 ] : hevc_order_2 [ block.order ];

	int32_t last_x = hevc_last_ask ( in, HEVC_CHANCE_LAST_X, block );
	int32_t last_y = hevc_last_ask ( in, HEVC_CHANCE_LAST_Y, block );

	last_x = hevc_last_more ( in, last_x );
	last_y = hevc_last_more ( in, last_y );

	if ( block.order == 2 )
		stock::swap ( last_x, last_y );

	int32_t outer = ( last_y >> 2 ) << 4 | last_x >> 2;
	int32_t inner = ( last_y & 3 ) << 4 | ( last_x & 3 );
	int32_t last_group = 0;
	int32_t last_place = 0;
	int32_t first = of.values.count ( );

	while ( block.outer [ last_group ] != outer )
		last_group++;

	while ( block.inner [ last_place ] != inner )
		last_place++;

	for ( int32_t i = last_group; i >= 0 && !in.damaged; i-- ) {

		hevc_group group;
		bool asked = i > 0 && i < last_group;
		int32_t from = 15;

		group.which = i;
		group.x = block.outer [ i ] & 15;
		group.y = block.outer [ i ] >> 4;

		if ( asked ) {

			int32_t near = block.groups [ group.y ] [ group.x + 1 ] | block.groups [ group.y + 1 ] [ group.x ];

			if ( !avc_bin ( in.chances, HEVC_CHANCE_GROUP + chroma * 2 + near ) )
				continue;

		}

		block.groups [ group.y ] [ group.x ] = 1;

		if ( i == last_group ) {

			from = last_place - 1;
			group.places [ group.count++ ] = static_cast < uint8_t > ( last_place );

		}

		hevc_group_places ( in, block, group, from, asked );

		if ( group.count == 0 )
			continue;

		hevc_group_levels ( of, in, block, group );

		for ( int32_t k = 0; k < group.count; k++ ) {

			int32_t place = block.inner [ group.places [ k ] ];
			uint32_t at = static_cast < uint32_t > ( ( group.y * 4 + ( place >> 4 ) ) << 5 | ( group.x * 4 + ( place & 15 ) ) );

			of.values.push ( at << 16 | static_cast < uint16_t > ( stock::clamp ( group.levels [ k ], -32768, 32767 ) ) );

		}

	}

	hevc_task& made = hevc_task_add ( of, in, hevc_work::CHANGE, x, y );

	made.plane = static_cast < uint8_t > ( plane );
	made.size = static_cast < uint8_t > ( size );
	made.scale = static_cast < int8_t > ( scale );
	made.quant = static_cast < uint8_t > ( plane == 0 ? in.quant + 6 * ( of.now.depth - 8 ) : hevc_quant_chroma ( of, in, plane ) );
	made.matrix = static_cast < uint8_t > ( ( mode < 0 ? 3 : 0 ) + plane );
	made.marks = static_cast < uint8_t > ( add | ( block.still ? HEVC_TASK_STILL : 0 ) | ( in.exact ? HEVC_TASK_EXACT : 0 ) | ( of.now.turned && size == 2 && mode >= 0 ? HEVC_TASK_TURNED : 0 ) | ( mode >= 0 && size == 2 && plane == 0 ? HEVC_TASK_SHORT : 0 ) );
	made.values = first;
	made.count = of.values.count ( ) - first;

}