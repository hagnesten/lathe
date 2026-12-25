#include "films/avc/levels/levels.h"
#include "films/avc/beside/beside.h"
#include "films/avc/chances/chances.h"
#include "films/avc/tables/codes/codes.h"
#include "films/avc/words/words.h"
#include "stock/essentials/basics/basics.h"

constexpr uint16_t films::avc_coded_from [ AVC_LEVEL_KINDS ] = { 85, 89, 93, 97, 101, 1012, 460, 464, 468, 1016, 472, 476, 480, 1020 };

constexpr uint16_t films::avc_place_from [ 2 ] [ AVC_LEVEL_KINDS ] = {

	{ 105, 120, 134, 149, 152, 402, 484, 499, 513, 660, 528, 543, 557, 718 },
	{ 277, 292, 306, 321, 324, 436, 776, 791, 805, 675, 820, 835, 849, 733 }

};

constexpr uint16_t films::avc_last_from [ 2 ] [ AVC_LEVEL_KINDS ] = {

	{ 166, 181, 195, 210, 213, 417, 572, 587, 601, 690, 616, 631, 645, 748 },
	{ 338, 353, 367, 382, 385, 451, 864, 879, 893, 699, 908, 923, 937, 757 }

};

constexpr uint16_t films::avc_size_from [ AVC_LEVEL_KINDS ] = { 227, 237, 247, 257, 266, 426, 952, 962, 972, 708, 982, 992, 1002, 766 };

constexpr uint8_t films::avc_wide_colors [ 8 ] = { 0, 2, 1, 4, 6, 3, 5, 7 };

bool films::avc_levels_read ( avc_decoder& of, avc_walk& in ) {

	int32_t chroma = of.now.chroma;
	int32_t place = of.values.count ( );
	int32_t colors = chroma == 0 ? 0 : of.chroma_wide * of.chroma_high;

	of.values.resize ( place + AVC_LUMA_VALUES + 2 * colors );
	in.square->values = place;

	int32_t* out = of.values.data ( ) + place;

	avc_plane_read ( of, in, 0, out );

	if ( chroma == 3 ) {

		avc_plane_read ( of, in, 1, out + AVC_LUMA_VALUES );
		avc_plane_read ( of, in, 2, out + 2 * AVC_LUMA_VALUES );

	} else if ( chroma != 0 )
		avc_colors_levels ( of, in, out + AVC_LUMA_VALUES );

	in.damaged = in.damaged || in.bits.over || in.chances.over;

	return !in.damaged;

}

void films::avc_plane_read ( avc_decoder& of, avc_walk& in, int32_t plane, int32_t* out ) {

	avc_square& square = *in.square;
	const uint8_t* scan = in.field ? avc_scan_4_field : avc_scan_4;
	bool whole = square.kind == avc_kind::INSIDE_16;
	int32_t kind = plane == 0 ? 0 : 2 + plane * 4;

	if ( whole ) {

		int32_t levels [ 16 ] = { };
		avc_block block { kind, plane, 0, 0, 16, true, false };

		if ( avc_block_levels ( of, in, block, levels ) > 0 )
			for ( int32_t i = 0; i < 16; i++ )
				out [ avc_block_at ( scan [ i ] & 3, scan [ i ] >> 2 ) * 16 ] = levels [ i ];

	}

	for ( int32_t part = 0; part < 4; part++ ) {

		if ( ( ( square.pattern >> part ) & 1 ) == 0 )
			continue;

		if ( square.wide ) {

			avc_plane_wide ( of, in, plane, part, out + part * 64 );
			continue;

		}

		for ( int32_t i = part * 4; i < part * 4 + 4; i++ ) {

			int32_t levels [ 16 ] = { };
			int32_t from = whole ? 1 : 0;
			avc_block block { kind + 2 - from, plane, avc_block_x ( i ), avc_block_y ( i ), 16 - from, false, false };

			if ( avc_block_levels ( of, in, block, levels ) > 0 )
				for ( int32_t k = from; k < 16; k++ )
					out [ i * 16 + scan [ k ] ] = levels [ k - from ];

		}

	}

}

void films::avc_plane_wide ( avc_decoder& of, avc_walk& in, int32_t plane, int32_t part, int32_t* out ) {

	const uint8_t* scan = in.field ? avc_scan_8_field : avc_scan_8;

	if ( of.look.by_chance ) {

		int32_t levels [ 64 ] = { };
		avc_block block { 5 + plane * 4, plane, ( part & 1 ) * 2, ( part >> 1 ) * 2, 64, false, false };

		if ( avc_block_levels ( of, in, block, levels ) > 0 )
			for ( int32_t i = 0; i < 64; i++ )
				out [ scan [ i ] ] = levels [ i ];

		return;

	}

	for ( int32_t k = 0; k < 4; k++ ) {

		int32_t levels [ 16 ] = { };
		avc_block block { 0, plane, avc_block_x ( part * 4 + k ), avc_block_y ( part * 4 + k ), 16, false, false };

		if ( avc_block_levels ( of, in, block, levels ) > 0 )
			for ( int32_t i = 0; i < 16; i++ )
				out [ scan [ i * 4 + k ] ] = levels [ i ];

	}

}

void films::avc_colors_levels ( avc_decoder& of, avc_walk& in, int32_t* out ) {

	avc_square& square = *in.square;
	const uint8_t* scan = in.field ? avc_scan_4_field : avc_scan_4;
	int32_t count = of.chroma_high >> 1;
	int32_t size = of.chroma_wide * of.chroma_high;

	if ( ( square.pattern >> 4 ) == 0 )
		return;

	for ( int32_t c = 0; c < 2; c++ ) {

		int32_t levels [ 8 ] = { };
		avc_block block { 3, c + 1, 0, 0, count, true, true };

		if ( avc_block_levels ( of, in, block, levels ) > 0 )
			for ( int32_t i = 0; i < count; i++ )
				out [ c * size + ( count == 8 ? avc_wide_colors [ i ] : i ) * 16 ] = levels [ i ];

	}

	if ( ( square.pattern >> 4 ) != 2 )
		return;

	for ( int32_t c = 0; c < 2; c++ ) {

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t levels [ 16 ] = { };
			avc_block block { 4, c + 1, i & 1, i >> 1, 15, false, true };

			if ( avc_block_levels ( of, in, block, levels ) > 0 )
				for ( int32_t k = 1; k < 16; k++ )
					out [ c * size + i * 16 + scan [ k ] ] = levels [ k - 1 ];

		}

	}

}

int32_t films::avc_block_levels ( avc_decoder& of, avc_walk& in, const avc_block& block, int32_t* levels ) {

	avc_square& square = *in.square;
	int32_t at = block.y * ( block.colored ? 2 : 4 ) + block.x;

	if ( in.damaged )
		return 0;

	if ( !of.look.by_chance ) {

		int32_t around = block.kind == 3 ? block.most == 4 ? -1 : -2 : avc_counts_around ( of, in, block );
		int32_t count = avc_block_read ( in.bits, of.words, around, block.most, levels );

		if ( !block.whole )
			square.counts [ block.plane ] [ at ] = static_cast < uint8_t > ( count );

		in.damaged = in.bits.over;

		return count;

	}

	bool asked = block.most != 64 || of.now.chroma == 3;

	if ( asked && !avc_coded_ask ( of, in, block ) )
		return 0;

	if ( block.whole )
		square.middle |= static_cast < uint8_t > ( 1 << block.plane );
	else
		square.coded [ block.plane ] |= static_cast < uint16_t > ( ( block.most == 64 ? 0x33 : 1 ) << at );

	int32_t count = avc_chance_levels ( in, block, levels );

	if ( !block.whole )
		for ( int32_t i = 0; i < ( block.most == 64 ? 4 : 1 ); i++ )
			square.counts [ block.plane ] [ at + ( i & 1 ) + ( i >> 1 ) * 4 ] = static_cast < uint8_t > ( stock::min ( count, 16 ) );

	return count;

}

int32_t films::avc_counts_around ( const avc_decoder& of, const avc_walk& in, const avc_block& block ) {

	int32_t wide = block.colored ? of.chroma_wide : 16;
	int32_t high = block.colored ? of.chroma_high : 16;
	int32_t total = 0;
	int32_t found = 0;

	for ( int32_t side = AVC_LEFT; side <= AVC_ABOVE; side++ ) {

		avc_spot spot = avc_beside ( of, in, block.x * 4 - ( side == AVC_LEFT ? 1 : 0 ), block.y * 4 - ( side == AVC_ABOVE ? 1 : 0 ), wide, high );

		if ( spot.square < 0 )
			continue;

		total += of.squares [ spot.square ].counts [ block.plane ] [ ( spot.y >> 2 ) * ( wide >> 2 ) + ( spot.x >> 2 ) ];
		found++;

	}

	return found == 2 ? ( total + 1 ) >> 1 : total;

}

bool films::avc_coded_beside ( const avc_decoder& of, const avc_walk& in, const avc_block& block, int32_t side ) {

	int32_t wide = block.colored ? of.chroma_wide : 16;
	int32_t high = block.colored ? of.chroma_high : 16;
	avc_spot spot = avc_beside ( of, in, block.x * 4 - ( side == AVC_LEFT ? 1 : 0 ), block.y * 4 - ( side == AVC_ABOVE ? 1 : 0 ), wide, high );

	if ( spot.square < 0 )
		return in.square->inside ( );

	const avc_square& square = of.squares [ spot.square ];

	if ( block.whole )
		return ( ( square.middle >> block.plane ) & 1 ) != 0;

	if ( block.most == 64 && !square.wide && square.kind != avc_kind::PLAIN )
		return false;

	return ( ( square.coded [ block.plane ] >> ( ( spot.y >> 2 ) * ( wide >> 2 ) + ( spot.x >> 2 ) ) ) & 1 ) != 0;

}

bool films::avc_coded_ask ( const avc_decoder& of, avc_walk& in, const avc_block& block ) {

	int32_t around = ( avc_coded_beside ( of, in, block, AVC_LEFT ) ? 1 : 0 ) + ( avc_coded_beside ( of, in, block, AVC_ABOVE ) ? 2 : 0 );

	return avc_bin ( in.chances, avc_coded_from [ block.kind ] + around );

}

int32_t films::avc_chance_levels ( avc_walk& in, const avc_block& block, int32_t* levels ) {

	avc_chances& from = in.chances;
	int32_t place = avc_place_from [ in.field ? 1 : 0 ] [ block.kind ];
	int32_t last = avc_last_from [ in.field ? 1 : 0 ] [ block.kind ];
	int32_t size = avc_size_from [ block.kind ];
	const uint8_t* wide = in.field ? avc_places_8_field : avc_places_8;
	int32_t small = block.kind == 3 ? block.most >> 2 : 1;
	uint8_t places [ 64 ];
	int32_t count = 0;
	int32_t i = 0;

	for ( ; i < block.most - 1; i++ ) {

		int32_t step = block.kind == 3 ? stock::min ( i / small, 2 ) : i;

		if ( !avc_bin ( from, place + ( block.most == 64 ? wide [ i ] : step ) ) )
			continue;

		places [ count++ ] = static_cast < uint8_t > ( i );

		if ( avc_bin ( from, last + ( block.most == 64 ? avc_lasts_8 [ i ] : step ) ) )
			break;

	}

	if ( i == block.most - 1 )
		places [ count++ ] = static_cast < uint8_t > ( i );

	int32_t ones = 0;
	int32_t more = 0;
	int32_t most = block.kind == 3 ? 3 : 4;

	for ( int32_t k = count - 1; k >= 0; k-- ) {

		int32_t level = 1;

		if ( avc_bin ( from, size + ( more > 0 ? 0 : stock::min ( 4, 1 + ones ) ) ) ) {

			int32_t which = size + 5 + stock::min ( most, more );

			level = 2;

			while ( level <= AVC_LEVEL_PREFIX && avc_bin ( from, which ) )
				level++;

			if ( level > AVC_LEVEL_PREFIX ) {

				int32_t width = 0;

				while ( avc_even_bin ( from ) ) {

					level += 1 << width;

					if ( ++width > AVC_LEVEL_BITS_MOST ) {

						in.damaged = true;
						return 0;

					}

				}

				while ( width-- > 0 )
					level += avc_even_bin ( from ) << width;

			}

			more++;

		} else
			ones++;

		levels [ places [ k ] ] = avc_even_bin ( from ) ? -level : level;

	}

	return count;

}