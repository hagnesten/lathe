#include "films/hevc/asking/asking.h"
#include "films/hevc/beside/beside.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void films::hevc_chances_begin ( hevc_walk& in, int32_t set, int32_t quant ) {

	int32_t strength = stock::clamp ( quant, 0, 51 );

	for ( int32_t i = 0; i < HEVC_CHANCES; i++ ) {

		int32_t given = hevc_starts [ set ] [ i ];
		int32_t slope = ( given >> 4 ) * 5 - 45;
		int32_t start = ( ( given & 15 ) << 3 ) - 16;
		int32_t made = stock::clamp ( ( ( slope * strength ) >> 4 ) + start, 1, 126 );

		in.chances.states [ i ] = static_cast < uint8_t > ( made <= 63 ? ( 63 - made ) << 1 : ( ( made - 64 ) << 1 ) | 1 );

	}

	stock::bytes_zero ( in.stats, sizeof ( in.stats ) );

}

void films::hevc_chances_save ( const hevc_walk& in, hevc_saved& to ) {

	stock::bytes_copy ( to.states, in.chances.states, HEVC_CHANCES );
	stock::bytes_copy ( to.stats, in.stats, HEVC_STATS );

}

void films::hevc_chances_load ( hevc_walk& in, const hevc_saved& from ) {

	stock::bytes_copy ( in.chances.states, from.states, HEVC_CHANCES );
	stock::bytes_copy ( in.stats, from.stats, HEVC_STATS );

}

int32_t films::hevc_even_bins ( hevc_walk& in, int32_t count ) {

	int32_t value = 0;

	for ( int32_t i = 0; i < count; i++ )
		value = ( value << 1 ) | ( avc_even_bin ( in.chances ) ? 1 : 0 );

	return value;

}

int32_t films::hevc_even_run ( hevc_walk& in, int32_t most ) {

	int32_t count = 0;

	while ( count < most && avc_even_bin ( in.chances ) )
		count++;

	return count;

}

int32_t films::hevc_even_golomb ( hevc_walk& in, int32_t order ) {

	int32_t value = 0;

	while ( avc_even_bin ( in.chances ) ) {

		value += 1 << order;
		order++;

		if ( order > HEVC_ESCAPE_MOST ) {

			in.damaged = true;
			return 0;

		}

	}

	return value + hevc_even_bins ( in, order );

}

bool films::hevc_split_ask ( const hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y, int32_t depth ) {

	const hevc_spot* left = hevc_beside_left ( of, in, x, y );
	const hevc_spot* above = hevc_beside_above ( of, in, x, y );
	int32_t more = ( left && left->depth > depth ? 1 : 0 ) + ( above && above->depth > depth ? 1 : 0 );

	return avc_bin ( in.chances, HEVC_CHANCE_SPLIT + more );

}

bool films::hevc_skip_ask ( const hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y ) {

	const hevc_spot* left = hevc_beside_left ( of, in, x, y );
	const hevc_spot* above = hevc_beside_above ( of, in, x, y );
	int32_t more = ( left && ( left->marks & HEVC_SPOT_SKIPPED ) != 0 ? 1 : 0 ) + ( above && ( above->marks & HEVC_SPOT_SKIPPED ) != 0 ? 1 : 0 );

	return avc_bin ( in.chances, HEVC_CHANCE_SKIP + more );

}

int32_t films::hevc_part_ask ( const hevc_decoder& of, hevc_walk& in ) {

	bool least = in.size == of.now.unit_small;

	if ( avc_bin ( in.chances, HEVC_CHANCE_PART ) )
		return 0;

	if ( in.inside )
		return 3;

	bool across = avc_bin ( in.chances, HEVC_CHANCE_PART + 1 );

	if ( least ) {

		if ( across )
			return 1;

		return in.size == 3 || avc_bin ( in.chances, HEVC_CHANCE_PART + 2 ) ? 2 : 3;

	}

	if ( !of.now.uneven || avc_bin ( in.chances, HEVC_CHANCE_PART + 3 ) )
		return across ? 1 : 2;

	return ( across ? 4 : 6 ) + ( avc_even_bin ( in.chances ) ? 1 : 0 );

}

int32_t films::hevc_merge_ask ( hevc_walk& in ) {

	int32_t most = in.rules->head.merges - 1;

	if ( most < 1 || !avc_bin ( in.chances, HEVC_CHANCE_MERGE_PLACE ) )
		return 0;

	return 1 + hevc_even_run ( in, most - 1 );

}

int32_t films::hevc_ref_ask ( hevc_walk& in, int32_t list ) {

	int32_t most = in.rules->head.counts [ list ] - 1;
	int32_t at = 0;

	while ( at < stock::min ( most, 2 ) ) {

		if ( !avc_bin ( in.chances, HEVC_CHANCE_REF + at ) )
			return at;

		at++;

	}

	return at + hevc_even_run ( in, most - at );

}

films::hevc_move films::hevc_step_ask ( hevc_walk& in ) {

	int32_t values [ 2 ] = { };
	bool any [ 2 ] = { };
	bool more [ 2 ] = { };

	for ( bool& one : any )
		one = avc_bin ( in.chances, HEVC_CHANCE_STEP_ANY );

	for ( int32_t i = 0; i < 2; i++ )
		more [ i ] = any [ i ] && avc_bin ( in.chances, HEVC_CHANCE_STEP_MORE );

	for ( int32_t i = 0; i < 2; i++ ) {

		if ( !any [ i ] )
			continue;

		values [ i ] = more [ i ] ? hevc_even_golomb ( in, 1 ) + 2 : 1;

		if ( avc_even_bin ( in.chances ) )
			values [ i ] = -values [ i ];

	}

	return hevc_move { static_cast < int16_t > ( values [ 0 ] ), static_cast < int16_t > ( values [ 1 ] ) };

}

int32_t films::hevc_quant_ask ( hevc_walk& in ) {

	int32_t value = 0;

	while ( value < 5 && avc_bin ( in.chances, HEVC_CHANCE_QUANT + ( value > 0 ? 1 : 0 ) ) )
		value++;

	if ( value == 5 )
		value += hevc_even_golomb ( in, 0 );

	return value != 0 && avc_even_bin ( in.chances ) ? -value : value;

}

void films::hevc_chroma_ask ( const hevc_decoder& of, hevc_walk& in ) {

	int32_t which = 0;

	in.chroma_known = true;
	in.chroma_extra [ 0 ] = 0;
	in.chroma_extra [ 1 ] = 0;

	if ( !avc_bin ( in.chances, HEVC_CHANCE_CHROMA_STEP ) )
		return;

	while ( which < of.look.chroma_count - 1 && avc_bin ( in.chances, HEVC_CHANCE_CHROMA_PLACE ) )
		which++;

	for ( int32_t i = 0; i < 2; i++ )
		in.chroma_extra [ i ] = of.look.chroma_steps [ i ] [ which ];

}

int32_t films::hevc_cross_ask ( hevc_walk& in, int32_t which ) {

	int32_t size = 0;

	while ( size < 4 && avc_bin ( in.chances, HEVC_CHANCE_CROSS + which * 4 + size ) )
		size++;

	if ( size == 0 )
		return 0;

	return avc_bin ( in.chances, HEVC_CHANCE_CROSS_SIGN + which ) ? -( 1 << ( size - 1 ) ) : 1 << ( size - 1 );

}