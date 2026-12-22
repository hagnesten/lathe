#include "sound/formats/mp3/spectrum/spectrum.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void sound::mp3_tables_make ( mp3_tables& out ) {

	constexpr float leaks [ MP3_SOFT_LINES ] = { -0.6f, -0.535f, -0.33f, -0.185f, -0.095f, -0.041f, -0.0142f, -0.0037f };

	mp3_codes_make ( out.codes );

	for ( int32_t i = 0; i < MP3_POWERS; i++ )
		out.powers [ i ] = static_cast < float > ( stock::pow ( static_cast < double > ( i ), 4.0 / 3.0 ) );

	for ( int32_t i = 0; i < MP3_SOFT_LINES; i++ ) {

		out.soft [ i ] [ 0 ] = 1.0f / stock::sqrt ( 1.0f + leaks [ i ] * leaks [ i ] );
		out.soft [ i ] [ 1 ] = leaks [ i ] * out.soft [ i ] [ 0 ];

	}

}

void sound::mp3_scales_read ( bit_reader& from, const mp3_part& part, uint32_t shared, mp3_scales& into ) {

	constexpr int32_t low_bits [ 16 ] = { 0, 0, 0, 0, 3, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4 };
	constexpr int32_t high_bits [ 16 ] = { 0, 1, 2, 3, 0, 1, 2, 3, 1, 2, 3, 1, 2, 3, 2, 3 };
	constexpr int32_t groups [ 5 ] = { 0, 6, 11, 16, 21 };
	int32_t low = low_bits [ part.packing ];
	int32_t high = high_bits [ part.packing ];

	if ( part.block == MP3_BLOCK_SHORT ) {

		for ( int32_t band = 0; part.mixed && band < 8; band++ )
			into.longs [ band ] = static_cast < int32_t > ( bits_take ( from, low ) );

		for ( int32_t band = part.mixed ? 3 : 0; band < 12; band++ )
			for ( int32_t& scale : into.shorts [ band ] )
				scale = static_cast < int32_t > ( bits_take ( from, band < 6 ? low : high ) );

	} else {

		for ( int32_t group = 0; group < 4; group++ )
			for ( int32_t band = groups [ group ]; ( shared >> ( 3 - group ) & 1 ) == 0 && band < groups [ group + 1 ]; band++ )
				into.longs [ band ] = static_cast < int32_t > ( bits_take ( from, group < 2 ? low : high ) );

	}

	for ( int32_t band = 0; band < MP3_LONG_BANDS; band++ )
		into.long_places [ band ] = into.longs [ band ] < 7 ? into.longs [ band ] : MP3_NO_PLACE;

	for ( int32_t band = 0; band < MP3_SHORT_BANDS; band++ )
		for ( int32_t w = 0; w < 3; w++ )
			into.short_places [ band ] [ w ] = into.shorts [ band ] [ w ] < 7 ? into.shorts [ band ] [ w ] : MP3_NO_PLACE;

}

void sound::mp3_scales_read_halved ( bit_reader& from, mp3_part& part, bool second, mp3_scales& into ) {

	constexpr uint8_t counts [ 6 ] [ 3 ] [ 4 ] = {

		{ { 6, 5, 5, 5 }, { 9, 9, 9, 9 }, { 6, 9, 9, 9 } },
		{ { 6, 5, 7, 3 }, { 9, 9, 12, 6 }, { 6, 9, 12, 6 } },
		{ { 11, 10, 0, 0 }, { 18, 18, 0, 0 }, { 15, 18, 0, 0 } },
		{ { 7, 7, 7, 0 }, { 12, 12, 12, 0 }, { 6, 15, 12, 0 } },
		{ { 6, 6, 6, 3 }, { 12, 9, 9, 6 }, { 6, 12, 9, 6 } },
		{ { 8, 8, 5, 0 }, { 15, 12, 9, 0 }, { 6, 18, 9, 0 } }

	};
	int32_t packing = second ? part.packing >> 1 : part.packing;
	int32_t kind = 0;
	int32_t bits [ 4 ] = { };

	if ( second ) {

		kind = packing < 180 ? 3 : packing < 244 ? 4 : 5;
		packing -= kind == 3 ? 0 : kind == 4 ? 180 : 244;

	} else {

		kind = packing < 400 ? 0 : packing < 500 ? 1 : 2;
		packing -= kind == 0 ? 0 : kind == 1 ? 400 : 500;
		part.raised = kind == 2;

	}

	if ( kind < 2 ) {

		int32_t high = kind == 0 ? packing >> 4 : packing >> 2;

		bits [ 0 ] = high / 5;
		bits [ 1 ] = high % 5;
		bits [ 2 ] = kind == 0 ? packing >> 2 & 3 : packing & 3;
		bits [ 3 ] = kind == 0 ? packing & 3 : 0;

	} else if ( kind == 3 ) {

		bits [ 0 ] = packing / 36;
		bits [ 1 ] = packing % 36 / 6;
		bits [ 2 ] = packing % 6;

	} else if ( kind == 4 ) {

		bits [ 0 ] = packing >> 4;
		bits [ 1 ] = packing >> 2 & 3;
		bits [ 2 ] = packing & 3;

	} else {

		bits [ 0 ] = packing / 3;
		bits [ 1 ] = packing % 3;

	}

	bool brief = part.block == MP3_BLOCK_SHORT;
	const uint8_t* wanted = counts [ kind ] [ !brief ? 0 : part.mixed ? 2 : 1 ];
	int32_t longs = !brief ? 21 : part.mixed ? 6 : 0;
	int32_t at = 0;

	for ( int32_t group = 0; group < 4; group++ ) {

		int32_t top = ( 1 << bits [ group ] ) - 1;

		for ( int32_t i = 0; i < wanted [ group ]; i++, at++ ) {

			int32_t scale = static_cast < int32_t > ( bits_take ( from, bits [ group ] ) );
			int32_t place = bits [ group ] > 0 && scale == top ? MP3_NO_PLACE : scale;

			if ( at < longs ) {

				into.longs [ at ] = scale;
				into.long_places [ at ] = place;

			} else {

				int32_t beyond = at - longs + ( longs > 0 ? 9 : 0 );

				into.shorts [ beyond / 3 ] [ beyond % 3 ] = scale;
				into.short_places [ beyond / 3 ] [ beyond % 3 ] = place;

			}

		}

	}

}

void sound::mp3_lines_read ( const mp3_tables& tables, bit_reader& from, int64_t end, const mp3_part& part, mp3_spectrum& into ) {

	int32_t line = 0;
	int32_t stop = part.big_values * 2;

	stock::bytes_zero ( into.lines, sizeof ( into.lines ) );

	while ( line < stop && from.at < end ) {

		int32_t select = part.selects [ line < part.regions [ 0 ] ? 0 : line < part.regions [ 1 ] ? 1 : 2 ];
		int32_t pair [ 2 ] = { };

		if ( select != 0 )
			mp3_codes_pair ( tables.codes, select, from, pair );

		for ( int32_t value : pair )
			into.lines [ line++ ] = value < 0 ? -tables.powers [ -value ] : tables.powers [ value ];

	}

	line = stop;

	while ( line + 4 <= MP3_LINES && from.at < end ) {

		int32_t quad = mp3_codes_quad ( tables.codes, part.flat_quads, from );
		float four [ 4 ] = { };

		for ( int32_t i = 0; i < 4; i++ )
			if ( quad >> ( 3 - i ) & 1 )
				four [ i ] = bits_take ( from, 1 ) != 0 ? -1.0f : 1.0f;

		if ( from.at > end )
			break;

		stock::bytes_copy ( into.lines + line, four, sizeof ( four ) );
		line += 4;

	}

	into.used = line;

	while ( into.used > 0 && into.lines [ into.used - 1 ] == 0.0f )
		into.used--;

}

void sound::mp3_lines_scale ( const mp3_frame& frame, const mp3_part& part, mp3_spectrum& into ) {

	constexpr uint8_t raises [ MP3_LONG_BANDS ] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 3, 2, 0 };
	const int16_t* longs = mp3_long_bands ( frame.rate_index );
	const int16_t* shorts = mp3_short_bands ( frame.rate_index );
	float step = part.coarse ? 1.0f : 0.5f;
	float whole = static_cast < float > ( part.gain - 210 ) * 0.25f;
	bool brief = part.block == MP3_BLOCK_SHORT;
	int32_t stop = mp3_lines_long ( frame, part );

	for ( int32_t band = 0; band < MP3_LONG_BANDS && longs [ band ] < stop; band++ ) {

		int32_t scale = into.scales.longs [ band ] + ( part.raised ? raises [ band ] : 0 );
		float gain = stock::pow ( 2.0f, whole - static_cast < float > ( scale ) * step );

		for ( int32_t i = longs [ band ]; i < longs [ band + 1 ]; i++ )
			into.lines [ i ] *= gain;

	}

	for ( int32_t band = 0; brief && band < MP3_SHORT_BANDS; band++ ) {

		int32_t width = shorts [ band + 1 ] - shorts [ band ];

		for ( int32_t w = 0; w < 3; w++ ) {

			int32_t first = shorts [ band ] * 3 + w * width;
			float gain = stock::pow ( 2.0f, whole - static_cast < float > ( part.window_gains [ w ] ) * 2.0f - static_cast < float > ( into.scales.shorts [ band ] [ w ] ) * step );

			for ( int32_t i = stock::max ( first, stop ); i < first + width; i++ )
				into.lines [ i ] *= gain;

		}

	}

}

void sound::mp3_lines_join ( const mp3_frame& frame, const mp3_part& part, mp3_spectrum& left, mp3_spectrum& right ) {

	const int16_t* longs = mp3_long_bands ( frame.rate_index );
	const int16_t* shorts = mp3_short_bands ( frame.rate_index );
	bool brief = part.block == MP3_BLOCK_SHORT;
	int32_t stop = mp3_lines_long ( frame, part );
	bool heard [ 3 ] = { };

	for ( int32_t band = MP3_SHORT_BANDS - 1; brief && band >= 0 && shorts [ band ] * 3 >= stop; band-- ) {

		int32_t width = shorts [ band + 1 ] - shorts [ band ];

		for ( int32_t w = 2; w >= 0; w-- ) {

			int32_t first = shorts [ band ] * 3 + w * width;

			for ( int32_t i = first; i < first + width; i++ )
				heard [ w ] = heard [ w ] || right.lines [ i ] != 0.0f;

			int32_t place = !frame.intensity || heard [ w ] ? MP3_NO_PLACE : right.scales.short_places [ stock::min ( band, MP3_SHORT_BANDS - 2 ) ] [ w ];

			mp3_lines_place ( frame, part, place, left.lines + first, right.lines + first, width );

		}

	}

	bool any = heard [ 0 ] || heard [ 1 ] || heard [ 2 ];

	for ( int32_t band = MP3_LONG_BANDS - 1; band >= 0; band-- ) {

		int32_t first = longs [ band ];
		int32_t width = longs [ band + 1 ] - first;

		if ( first >= stop )
			continue;

		for ( int32_t i = first; i < first + width; i++ )
			any = any || right.lines [ i ] != 0.0f;

		int32_t place = !frame.intensity || any ? MP3_NO_PLACE : right.scales.long_places [ stock::min ( band, MP3_LONG_BANDS - 2 ) ];

		mp3_lines_place ( frame, part, place, left.lines + first, right.lines + first, width );

	}

	left.used = MP3_LINES;
	right.used = MP3_LINES;

}

void sound::mp3_lines_place ( const mp3_frame& frame, const mp3_part& part, int32_t place, float* left, float* right, int32_t count ) {

	constexpr float half = stock::sqrt_two_float * 0.5f;
	constexpr float shares [ 7 ] = { 0.0f, 0.211324865f, 0.366025404f, 0.5f, 0.633974596f, 0.788675135f, 1.0f };

	if ( place == MP3_NO_PLACE ) {

		for ( int32_t i = 0; frame.middle && i < count; i++ ) {

			float middle = left [ i ] * half;
			float side = right [ i ] * half;

			left [ i ] = middle + side;
			right [ i ] = middle - side;

		}

		return;

	}

	float gains [ 2 ] = { 1.0f, 1.0f };

	if ( frame.halved ) {

		gains [ place & 1 ? 0 : 1 ] = stock::pow ( 2.0f, static_cast < float > ( ( place + 1 ) / 2 ) * ( part.packing & 1 ? -0.5f : -0.25f ) );

	} else {

		gains [ 0 ] = shares [ place ];
		gains [ 1 ] = 1.0f - shares [ place ];

	}

	for ( int32_t i = 0; i < count; i++ ) {

		right [ i ] = left [ i ] * gains [ 1 ];
		left [ i ] *= gains [ 0 ];

	}

}

void sound::mp3_lines_order ( const mp3_frame& frame, const mp3_part& part, mp3_spectrum& into ) {

	const int16_t* shorts = mp3_short_bands ( frame.rate_index );
	int32_t stop = mp3_lines_long ( frame, part );
	float old [ MP3_LINES ];

	if ( part.block != MP3_BLOCK_SHORT )
		return;

	stock::bytes_copy ( old, into.lines, sizeof ( old ) );

	for ( int32_t band = 0; band < MP3_SHORT_BANDS; band++ ) {

		int32_t first = shorts [ band ] * 3;
		int32_t width = shorts [ band + 1 ] - shorts [ band ];

		for ( int32_t i = 0; first >= stop && i < width * 3; i++ )
			into.lines [ first + i % width * 3 + i / width ] = old [ first + i ];

	}

	into.used = MP3_LINES;

}

void sound::mp3_lines_soften ( const mp3_tables& tables, const mp3_part& part, mp3_spectrum& into ) {

	int32_t stop = part.block != MP3_BLOCK_SHORT ? MP3_LINES : part.mixed ? 36 : 0;

	for ( int32_t edge = 18; edge < stop; edge += 18 ) {

		for ( int32_t i = 0; i < MP3_SOFT_LINES; i++ ) {

			float below = into.lines [ edge - 1 - i ];
			float above = into.lines [ edge + i ];

			into.lines [ edge - 1 - i ] = below * tables.soft [ i ] [ 0 ] - above * tables.soft [ i ] [ 1 ];
			into.lines [ edge + i ] = above * tables.soft [ i ] [ 0 ] + below * tables.soft [ i ] [ 1 ];

		}

	}

	into.used = stock::min ( into.used + MP3_SOFT_LINES * 2, MP3_LINES );

}

int32_t sound::mp3_lines_long ( const mp3_frame& frame, const mp3_part& part ) {

	return part.block != MP3_BLOCK_SHORT ? MP3_LINES : part.mixed ? mp3_short_bands ( frame.rate_index ) [ 3 ] * 3 : 0;

}