#include "sound/formats/opus/shaping/shaping.h"
#include "sound/formats/opus/scaling/scaling.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/bits/bits.h"
#include "stock/math/scalar/scalar.h"

constexpr uint8_t opus_narrow_shapes [ OPUS_SHAPES * 10 ] = {

	12, 35, 60, 83, 108, 132, 157, 180, 206, 228, 15, 32, 55, 77, 101, 125, 151, 175, 201, 225,
	19, 42, 66, 89, 114, 137, 162, 184, 209, 230, 12, 25, 50, 72, 97, 120, 147, 172, 200, 223,
	26, 44, 69, 90, 114, 135, 159, 180, 205, 225, 13, 22, 53, 80, 106, 130, 156, 180, 205, 228,
	15, 25, 44, 64, 90, 115, 142, 168, 196, 222, 19, 24, 62, 82, 100, 120, 145, 168, 190, 214,
	22, 31, 50, 79, 103, 120, 151, 170, 203, 227, 21, 29, 45, 65, 106, 124, 150, 171, 196, 224,
	30, 49, 75, 97, 121, 142, 165, 186, 209, 229, 19, 25, 52, 70, 93, 116, 143, 166, 192, 219,
	26, 34, 62, 75, 97, 118, 145, 167, 194, 217, 25, 33, 56, 70, 91, 113, 143, 165, 196, 223,
	21, 34, 51, 72, 97, 117, 145, 171, 196, 222, 20, 29, 50, 67, 90, 117, 144, 168, 197, 221,
	22, 31, 48, 66, 95, 117, 146, 168, 196, 222, 24, 33, 51, 77, 116, 134, 158, 180, 200, 224,
	21, 28, 70, 87, 106, 124, 149, 170, 194, 217, 26, 33, 53, 64, 83, 117, 152, 173, 204, 225,
	27, 34, 65, 95, 108, 129, 155, 174, 210, 225, 20, 26, 72, 99, 113, 131, 154, 176, 200, 219,
	34, 43, 61, 78, 93, 114, 155, 177, 205, 229, 23, 29, 54, 97, 124, 138, 163, 179, 209, 229,
	30, 38, 56, 89, 118, 129, 158, 178, 200, 231, 21, 29, 49, 63, 85, 111, 142, 163, 193, 222,
	27, 48, 77, 103, 133, 158, 179, 196, 215, 232, 29, 47, 74, 99, 124, 151, 176, 198, 220, 237,
	33, 42, 61, 76, 93, 121, 155, 174, 207, 225, 29, 53, 87, 112, 136, 154, 170, 188, 208, 227,
	24, 30, 52, 84, 131, 150, 166, 186, 203, 229, 37, 48, 64, 84, 104, 118, 156, 177, 201, 230

};

constexpr uint8_t opus_narrow_odds [ OPUS_SHAPES * 2 ] = {

	212, 178, 148, 129, 108, 96, 85, 82, 79, 77, 61, 59, 57, 56, 51, 49, 48, 45, 42, 41,
	40, 38, 36, 34, 31, 30, 21, 12, 10, 3, 1, 0, 255, 245, 244, 236, 233, 225, 217, 203,
	190, 176, 175, 161, 149, 136, 125, 114, 102, 91, 81, 71, 60, 52, 43, 35, 28, 20, 19, 18,
	12, 11, 5, 0

};

constexpr uint8_t opus_narrow_choices [ OPUS_SHAPES * 5 ] = {

	16, 0, 0, 0, 0, 99, 66, 36, 36, 34, 36, 34, 34, 34, 34, 83, 69, 36, 52, 34,
	116, 102, 70, 68, 68, 176, 102, 68, 68, 34, 65, 85, 68, 84, 36, 116, 141, 152, 139, 170,
	132, 187, 184, 216, 137, 132, 249, 168, 185, 139, 104, 102, 100, 68, 68, 178, 218, 185, 185, 170,
	244, 216, 187, 187, 170, 244, 187, 187, 219, 138, 103, 155, 184, 185, 137, 116, 183, 155, 152, 136,
	132, 217, 184, 184, 170, 164, 217, 171, 155, 139, 244, 169, 184, 185, 170, 164, 216, 223, 218, 138,
	214, 143, 188, 218, 168, 244, 141, 136, 155, 170, 168, 138, 220, 219, 139, 164, 219, 202, 216, 137,
	168, 186, 246, 185, 139, 116, 185, 219, 185, 138, 100, 100, 134, 100, 102, 34, 68, 68, 100, 68,
	168, 203, 221, 218, 168, 167, 154, 136, 104, 70, 164, 246, 171, 137, 139, 137, 155, 218, 219, 139

};

constexpr uint8_t opus_narrow_rests [ 72 ] = {

	255, 254, 253, 238, 14, 3, 2, 1, 0, 255, 254, 252, 218, 35, 3, 2, 1, 0, 255, 254,
	250, 208, 59, 4, 2, 1, 0, 255, 254, 246, 194, 71, 10, 2, 1, 0, 255, 252, 236, 183,
	82, 8, 2, 1, 0, 255, 252, 235, 180, 90, 17, 2, 1, 0, 255, 248, 224, 171, 97, 30,
	4, 1, 0, 255, 254, 236, 173, 95, 37, 7, 1, 0

};

constexpr uint8_t opus_narrow_leans [ 18 ] = { 179, 138, 140, 148, 151, 149, 153, 151, 163, 116, 67, 82, 59, 92, 72, 100, 89, 92 };

constexpr int16_t opus_narrow_gaps [ 11 ] = { 250, 3, 6, 3, 3, 3, 4, 3, 3, 3, 461 };

constexpr uint8_t opus_wide_shapes [ OPUS_SHAPES * 16 ] = {

	7, 23, 38, 54, 69, 85, 100, 116, 131, 147, 162, 178, 193, 208, 223, 239, 13, 25, 41, 55,
	69, 83, 98, 112, 127, 142, 157, 171, 187, 203, 220, 236, 15, 21, 34, 51, 61, 78, 92, 106,
	126, 136, 152, 167, 185, 205, 225, 240, 10, 21, 36, 50, 63, 79, 95, 110, 126, 141, 157, 173,
	189, 205, 221, 237, 17, 20, 37, 51, 59, 78, 89, 107, 123, 134, 150, 164, 184, 205, 224, 240,
	10, 15, 32, 51, 67, 81, 96, 112, 129, 142, 158, 173, 189, 204, 220, 236, 8, 21, 37, 51,
	65, 79, 98, 113, 126, 138, 155, 168, 179, 192, 209, 218, 12, 15, 34, 55, 63, 78, 87, 108,
	118, 131, 148, 167, 185, 203, 219, 236, 16, 19, 32, 36, 56, 79, 91, 108, 118, 136, 154, 171,
	186, 204, 220, 237, 11, 28, 43, 58, 74, 89, 105, 120, 135, 150, 165, 180, 196, 211, 226, 241,
	6, 16, 33, 46, 60, 75, 92, 107, 123, 137, 156, 169, 185, 199, 214, 225, 11, 19, 30, 44,
	57, 74, 89, 105, 121, 135, 152, 169, 186, 202, 218, 234, 12, 19, 29, 46, 57, 71, 88, 100,
	120, 132, 148, 165, 182, 199, 216, 233, 17, 23, 35, 46, 56, 77, 92, 106, 123, 134, 152, 167,
	185, 204, 222, 237, 14, 17, 45, 53, 63, 75, 89, 107, 115, 132, 151, 171, 188, 206, 221, 240,
	9, 16, 29, 40, 56, 71, 88, 103, 119, 137, 154, 171, 189, 205, 222, 237, 16, 19, 36, 48,
	57, 76, 87, 105, 118, 132, 150, 167, 185, 202, 218, 236, 12, 17, 29, 54, 71, 81, 94, 104,
	126, 136, 149, 164, 182, 201, 221, 237, 15, 28, 47, 62, 79, 97, 115, 129, 142, 155, 168, 180,
	194, 208, 223, 238, 8, 14, 30, 45, 62, 78, 94, 111, 127, 143, 159, 175, 192, 207, 223, 239,
	17, 30, 49, 62, 79, 92, 107, 119, 132, 145, 160, 174, 190, 204, 220, 235, 14, 19, 36, 45,
	61, 76, 91, 108, 121, 138, 154, 172, 189, 205, 222, 238, 12, 18, 31, 45, 60, 76, 91, 107,
	123, 138, 154, 171, 187, 204, 221, 236, 13, 17, 31, 43, 53, 70, 83, 103, 114, 131, 149, 167,
	185, 203, 220, 237, 17, 22, 35, 42, 58, 78, 93, 110, 125, 139, 155, 170, 188, 206, 224, 240,
	8, 15, 34, 50, 67, 83, 99, 115, 131, 146, 162, 178, 193, 209, 224, 239, 13, 16, 41, 66,
	73, 86, 95, 111, 128, 137, 150, 163, 183, 206, 225, 241, 17, 25, 37, 52, 63, 75, 92, 102,
	119, 132, 144, 160, 175, 191, 212, 231, 19, 31, 49, 65, 83, 100, 117, 133, 147, 161, 174, 187,
	200, 213, 227, 242, 18, 31, 52, 68, 88, 103, 117, 126, 138, 149, 163, 177, 192, 207, 223, 239,
	16, 29, 47, 61, 76, 90, 106, 119, 133, 147, 161, 176, 193, 209, 224, 240, 15, 21, 35, 50,
	61, 73, 86, 97, 110, 119, 129, 141, 175, 198, 218, 237

};

constexpr uint8_t opus_wide_odds [ OPUS_SHAPES * 2 ] = {

	225, 204, 201, 184, 183, 175, 158, 154, 153, 135, 119, 115, 113, 110, 109, 99, 98, 95, 79, 68,
	52, 50, 48, 45, 43, 32, 31, 27, 18, 10, 3, 0, 255, 251, 235, 230, 212, 201, 196, 182,
	167, 166, 163, 151, 138, 124, 110, 104, 90, 78, 76, 70, 69, 57, 45, 34, 24, 21, 11, 6,
	5, 4, 3, 0

};

constexpr uint8_t opus_wide_choices [ OPUS_SHAPES * 8 ] = {

	0, 0, 0, 0, 0, 0, 0, 1, 100, 102, 102, 68, 68, 36, 34, 96, 164, 107, 158, 185,
	180, 185, 139, 102, 64, 66, 36, 34, 34, 0, 1, 32, 208, 139, 141, 191, 152, 185, 155, 104,
	96, 171, 104, 166, 102, 102, 102, 132, 1, 0, 0, 0, 0, 16, 16, 0, 80, 109, 78, 107,
	185, 139, 103, 101, 208, 212, 141, 139, 173, 153, 123, 103, 36, 0, 0, 0, 0, 0, 0, 1,
	48, 0, 0, 0, 0, 0, 0, 32, 68, 135, 123, 119, 119, 103, 69, 98, 68, 103, 120, 118,
	118, 102, 71, 98, 134, 136, 157, 184, 182, 153, 139, 134, 208, 168, 248, 75, 189, 143, 121, 107,
	32, 49, 34, 34, 34, 0, 17, 2, 210, 235, 139, 123, 185, 137, 105, 134, 98, 135, 104, 182,
	100, 183, 171, 134, 100, 70, 68, 70, 66, 66, 34, 131, 64, 166, 102, 68, 36, 2, 1, 0,
	134, 166, 102, 68, 34, 34, 66, 132, 212, 246, 158, 139, 107, 107, 87, 102, 100, 219, 125, 122,
	137, 118, 103, 132, 114, 135, 137, 105, 171, 106, 50, 34, 164, 214, 141, 143, 185, 151, 121, 103,
	192, 34, 0, 0, 0, 0, 0, 1, 208, 109, 74, 187, 134, 249, 159, 137, 102, 110, 154, 118,
	87, 101, 119, 101, 0, 2, 0, 36, 36, 66, 68, 35, 96, 164, 102, 100, 36, 0, 2, 33,
	167, 138, 174, 102, 100, 84, 2, 2, 100, 107, 120, 119, 36, 197, 24, 0

};

constexpr uint8_t opus_wide_rests [ 72 ] = {

	255, 254, 253, 244, 12, 3, 2, 1, 0, 255, 254, 252, 224, 38, 3, 2, 1, 0, 255, 254,
	251, 209, 57, 4, 2, 1, 0, 255, 254, 244, 195, 69, 4, 2, 1, 0, 255, 251, 232, 184,
	84, 7, 2, 1, 0, 255, 254, 240, 186, 86, 14, 2, 1, 0, 255, 254, 239, 178, 91, 30,
	5, 1, 0, 255, 248, 227, 177, 100, 19, 2, 1, 0

};

constexpr uint8_t opus_wide_leans [ 30 ] = {

	175, 148, 160, 176, 178, 173, 174, 164, 177, 174, 196, 182, 198, 192, 182, 68, 62, 66, 60, 72,
	117, 85, 90, 118, 136, 151, 142, 160, 142, 155

};

constexpr int16_t opus_wide_gaps [ 17 ] = { 100, 3, 40, 3, 3, 3, 5, 14, 14, 10, 11, 3, 8, 9, 7, 3, 347 };

constexpr int16_t opus_cosines [ 129 ] = {

	8192, 8190, 8182, 8170, 8152, 8130, 8104, 8072, 8034, 7994, 7946, 7896, 7840, 7778, 7714, 7644, 7568, 7490, 7406, 7318,
	7226, 7128, 7026, 6922, 6812, 6698, 6580, 6458, 6332, 6204, 6070, 5934, 5792, 5648, 5502, 5352, 5198, 5040, 4880, 4718,
	4552, 4382, 4212, 4038, 3862, 3684, 3502, 3320, 3136, 2948, 2760, 2570, 2378, 2186, 1990, 1794, 1598, 1400, 1202, 1002,
	802, 602, 402, 202, 0, -202, -402, -602, -802, -1002, -1202, -1400, -1598, -1794, -1990, -2186, -2378, -2570, -2760, -2948,
	-3136, -3320, -3502, -3684, -3862, -4038, -4212, -4382, -4552, -4718, -4880, -5040, -5198, -5352, -5502, -5648, -5792, -5934, -6070, -6204,
	-6332, -6458, -6580, -6698, -6812, -6922, -7026, -7128, -7226, -7318, -7406, -7490, -7568, -7644, -7714, -7778, -7840, -7896, -7946, -7994,
	-8034, -8072, -8104, -8130, -8152, -8170, -8182, -8190, -8192

};

constexpr uint8_t opus_far_odds [ 7 ] = { 100, 40, 16, 7, 3, 1, 0 };

constexpr uint8_t opus_order_16 [ 16 ] = { 0, 15, 8, 7, 4, 11, 12, 3, 2, 13, 10, 5, 6, 9, 14, 1 };

constexpr uint8_t opus_order_10 [ 10 ] = { 0, 9, 6, 3, 4, 5, 8, 1, 2, 7 };

constexpr sound::opus_book opus_books [ 2 ] = {

	{ 10, 11796, opus_narrow_shapes, opus_narrow_odds, opus_narrow_choices, opus_narrow_rests, opus_narrow_leans, opus_narrow_gaps },
	{ 16, 9830, opus_wide_shapes, opus_wide_odds, opus_wide_choices, opus_wide_rests, opus_wide_leans, opus_wide_gaps }

};

const sound::opus_book& sound::opus_book_of ( int32_t rate ) {

	return opus_books [ rate == 16 ? 1 : 0 ];

}

void sound::opus_shape_choices ( const opus_book& book, int32_t shape, int32_t* rows, int32_t* leans ) {

	const uint8_t* from = book.choices + shape * book.order / 2;

	for ( int32_t i = 0; i < book.order; i++ ) {

		int32_t half = from [ i / 2 ] >> ( ( i & 1 ) * 4 );

		rows [ i ] = ( half >> 1 & 7 ) * 9;
		leans [ i ] = book.leans [ i + ( half & 1 ) * ( book.order - 1 ) ];

	}

}

void sound::opus_shape_read ( opus_range& from, const opus_book& book, bool voiced, int8_t* picks ) {

	int32_t rows [ OPUS_ORDER_MOST ] = { };
	int32_t leans [ OPUS_ORDER_MOST ] = { };

	picks [ 0 ] = static_cast < int8_t > ( opus_range_pick ( from, book.odds + ( voiced ? OPUS_SHAPES : 0 ), 8 ) );
	opus_shape_choices ( book, picks [ 0 ], rows, leans );

	for ( int32_t i = 0; i < book.order; i++ ) {

		int32_t got = opus_range_pick ( from, book.rests + rows [ i ], 8 );

		if ( got == 0 )
			got -= opus_range_pick ( from, opus_far_odds, 8 );
		else if ( got == 8 )
			got += opus_range_pick ( from, opus_far_odds, 8 );

		picks [ i + 1 ] = static_cast < int8_t > ( got - 4 );

	}

}

void sound::opus_shape_lines ( const opus_book& book, const int8_t* picks, int32_t* lines ) {

	int32_t rows [ OPUS_ORDER_MOST ] = { };
	int32_t leans [ OPUS_ORDER_MOST ] = { };
	int32_t rests [ OPUS_ORDER_MOST ] = { };
	int32_t gaps [ OPUS_ORDER_MOST + 1 ] = { };
	int32_t rest = 0;
	int32_t before = 0;

	opus_shape_choices ( book, picks [ 0 ], rows, leans );

	for ( int32_t i = book.order - 1; i >= 0; i-- ) {

		int32_t lean = rest * leans [ i ] >> 8;
		int32_t pick = picks [ i + 1 ];

		rest = pick * 1024 - ( pick > 0 ? 102 : pick < 0 ? -102 : 0 );
		rest = lean + opus_scale ( rest, book.step );
		rests [ i ] = rest;

	}

	for ( int32_t i = 0; i < book.order; i++ ) {

		lines [ i ] = book.shapes [ picks [ 0 ] * book.order + i ] << 7;
		gaps [ i ] = 131072 / stock::max ( lines [ i ] - before, 1 );
		before = lines [ i ];

	}

	gaps [ book.order ] = 131072 / stock::max ( 32768 - before, 1 );

	for ( int32_t i = 0; i < book.order; i++ ) {

		int32_t weight = opus_root ( stock::min ( gaps [ i ] + gaps [ i + 1 ], 32767 ) << 16 );

		lines [ i ] = stock::clamp ( lines [ i ] + rests [ i ] * 16384 / weight, 0, 32767 );

	}

	opus_shape_settle ( book, lines );

}

void sound::opus_shape_settle ( const opus_book& book, int32_t* lines ) {

	int32_t order = book.order;

	for ( int32_t tries = 0; tries < OPUS_SHAPE_TRIES; tries++ ) {

		int32_t least = lines [ 0 ] - book.gaps [ 0 ];
		int32_t at = 0;

		for ( int32_t i = 1; i <= order; i++ ) {

			int32_t gap = ( i < order ? lines [ i ] : 32768 ) - lines [ i - 1 ] - book.gaps [ i ];

			if ( gap < least ) {

				least = gap;
				at = i;

			}

		}

		if ( least >= 0 )
			return;

		if ( at == 0 ) {

			lines [ 0 ] = book.gaps [ 0 ];

		} else if ( at == order ) {

			lines [ order - 1 ] = 32768 - book.gaps [ order ];

		} else {

			int32_t half = book.gaps [ at ] >> 1;
			int32_t low = half;
			int32_t high = 32768 - half;

			for ( int32_t i = 0; i < at; i++ )
				low += book.gaps [ i ];

			for ( int32_t i = order; i > at; i-- )
				high -= book.gaps [ i ];

			int32_t middle = stock::clamp ( opus_round ( lines [ at - 1 ] + lines [ at ], 1 ), low, high );

			lines [ at - 1 ] = middle - half;
			lines [ at ] = lines [ at - 1 ] + book.gaps [ at ];

		}

	}

	for ( int32_t i = 1; i < order; i++ ) {

		int32_t value = lines [ i ];
		int32_t j = i;

		for ( ; j > 0 && lines [ j - 1 ] > value; j-- )
			lines [ j ] = lines [ j - 1 ];

		lines [ j ] = value;

	}

	lines [ 0 ] = stock::max < int32_t > ( lines [ 0 ], book.gaps [ 0 ] );

	for ( int32_t i = 1; i < order; i++ )
		lines [ i ] = stock::max ( lines [ i ], stock::min ( lines [ i - 1 ] + book.gaps [ i ], 32767 ) );

	lines [ order - 1 ] = stock::min ( lines [ order - 1 ], 32768 - book.gaps [ order ] );

	for ( int32_t i = order - 2; i >= 0; i-- )
		lines [ i ] = stock::min ( lines [ i ], lines [ i + 1 ] - book.gaps [ i + 1 ] );

}

void sound::opus_shape_half ( const int32_t* turns, int32_t count, int32_t* out ) {

	out [ 0 ] = 65536;
	out [ 1 ] = -turns [ 0 ];

	for ( int32_t k = 1; k < count; k++ ) {

		int64_t turn = turns [ 2 * k ];

		out [ k + 1 ] = opus_add ( opus_shift ( out [ k - 1 ], 1 ), -opus_round ( turn * out [ k ], 16 ) );

		for ( int32_t n = k; n > 1; n-- )
			out [ n ] = opus_add ( out [ n ], opus_add ( out [ n - 2 ], -opus_round ( turn * out [ n - 1 ], 16 ) ) );

		out [ 1 ] = opus_add ( out [ 1 ], -turns [ 2 * k ] );

	}

}

void sound::opus_shape_soften ( int32_t* values, int32_t order, int32_t by ) {

	int32_t less = by - 65536;

	for ( int32_t i = 0; i < order; i++ ) {

		values [ i ] = opus_scale ( by, values [ i ] );
		by += opus_round ( opus_multiply ( by, less ), 16 );

	}

}

void sound::opus_shape_widen ( int16_t* filter, int32_t order, int32_t by ) {

	int32_t whole [ OPUS_ORDER_MOST ] = { };

	for ( int32_t i = 0; i < order; i++ )
		whole [ i ] = filter [ i ] * 32;

	opus_shape_soften ( whole, order, by );

	for ( int32_t i = 0; i < order; i++ )
		filter [ i ] = opus_clip ( opus_round ( whole [ i ], 5 ) );

}

bool sound::opus_shape_steady ( const int16_t* filter, int32_t order ) {

	int32_t now [ OPUS_ORDER_MOST ] = { };
	int32_t next [ OPUS_ORDER_MOST ] = { };
	int32_t sum = 0;
	int32_t gain = 1073741824;

	for ( int32_t i = 0; i < order; i++ ) {

		sum += filter [ i ];
		now [ i ] = filter [ i ] * 4096;

	}

	if ( sum >= 4096 )
		return false;

	for ( int32_t k = order - 1; k >= 0; k-- ) {

		if ( now [ k ] > OPUS_SHAPE_NEAR || now [ k ] < -OPUS_SHAPE_NEAR )
			return false;

		int64_t turned = -static_cast < int64_t > ( now [ k ] ) * 128;
		int32_t left = 1073741824 - static_cast < int32_t > ( turned * turned >> 32 );

		gain = opus_shift ( static_cast < int32_t > ( static_cast < int64_t > ( gain ) * left >> 32 ), 2 );

		if ( k == 0 )
			break;

		int32_t bits = stock::bit_width ( static_cast < uint32_t > ( stock::abs ( left ) ) );
		int64_t over = opus_over ( left, bits + 30 );

		for ( int32_t n = 0; n < k; n++ ) {

			int64_t rest = static_cast < int64_t > ( now [ n ] ) - opus_round ( now [ k - n - 1 ] * turned, 31 );
			int64_t made = ( ( stock::clamp < int64_t > ( rest, -2147483648ll, 2147483647ll ) * over >> ( bits - 1 ) ) + 1 ) >> 1;

			if ( made > 2147483647ll || made < -2147483648ll )
				return false;

			next [ n ] = static_cast < int32_t > ( made );

		}

		for ( int32_t n = 0; n < k; n++ )
			now [ n ] = next [ n ];

	}

	return gain >= OPUS_SHAPE_LEAST;

}

void sound::opus_shape_filter ( const int32_t* lines, int32_t order, int16_t* filter ) {

	const uint8_t* places = order == 16 ? opus_order_16 : opus_order_10;
	int32_t turns [ OPUS_ORDER_MOST ] = { };
	int32_t sums [ OPUS_ORDER_MOST / 2 + 1 ] = { };
	int32_t rests [ OPUS_ORDER_MOST / 2 + 1 ] = { };
	int32_t whole [ OPUS_ORDER_MOST ] = { };
	int32_t half = order / 2;
	int32_t tries = 0;

	for ( int32_t i = 0; i < order; i++ ) {

		int32_t at = lines [ i ] >> 8;
		int32_t part = lines [ i ] & 255;

		turns [ places [ i ] ] = opus_round ( opus_cosines [ at ] * 256 + ( opus_cosines [ at + 1 ] - opus_cosines [ at ] ) * part, 4 );

	}

	opus_shape_half ( turns, half, sums );
	opus_shape_half ( turns + 1, half, rests );

	for ( int32_t i = 0; i < half; i++ ) {

		int32_t sum = opus_add ( sums [ i + 1 ], sums [ i ] );
		int32_t rest = opus_add ( rests [ i + 1 ], -rests [ i ] );

		whole [ i ] = opus_add ( -rest, -sum );
		whole [ order - 1 - i ] = opus_add ( rest, -sum );

	}

	for ( ; tries < 10; tries++ ) {

		int32_t most = 0;
		int32_t at = 0;

		for ( int32_t i = 0; i < order; i++ ) {

			if ( stock::abs ( whole [ i ] ) > most ) {

				most = stock::abs ( whole [ i ] );
				at = i;

			}

		}

		most = opus_round ( most, 5 );

		if ( most <= 32767 )
			break;

		most = stock::min ( most, 163838 );
		opus_shape_soften ( whole, order, 65470 - ( ( most - 32767 ) << 14 ) / ( most * ( at + 1 ) >> 2 ) );

	}

	for ( int32_t i = 0; i < order; i++ ) {

		filter [ i ] = opus_clip ( opus_round ( whole [ i ], 5 ) );

		if ( tries == 10 )
			whole [ i ] = filter [ i ] * 32;

	}

	for ( int32_t i = 0; i < 16 && !opus_shape_steady ( filter, order ); i++ ) {

		opus_shape_soften ( whole, order, 65536 - ( 2 << i ) );

		for ( int32_t k = 0; k < order; k++ )
			filter [ k ] = static_cast < int16_t > ( opus_round ( whole [ k ], 5 ) );

	}

}