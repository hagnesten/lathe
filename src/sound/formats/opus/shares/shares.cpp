#include "sound/formats/opus/shares/shares.h"
#include "stock/essentials/basics/basics.h"

constexpr uint8_t opus_edges [ OPUS_BANDS + 1 ] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 20, 24, 28, 34, 40, 48, 60, 78, 100 };

constexpr uint8_t opus_share_rows [ 11 ] [ OPUS_BANDS ] = {

	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 90, 80, 75, 69, 63, 56, 49, 40, 34, 29, 20, 18, 10, 0, 0, 0, 0, 0, 0, 0, 0 },
	{ 110, 100, 90, 84, 78, 71, 65, 58, 51, 45, 39, 32, 26, 20, 12, 0, 0, 0, 0, 0, 0 },
	{ 118, 110, 103, 93, 86, 80, 75, 70, 65, 59, 53, 47, 40, 31, 23, 15, 4, 0, 0, 0, 0 },
	{ 126, 119, 112, 104, 95, 89, 83, 78, 72, 66, 60, 54, 47, 39, 32, 25, 17, 12, 1, 0, 0 },
	{ 134, 127, 120, 114, 103, 97, 91, 85, 78, 72, 66, 60, 54, 47, 41, 35, 29, 23, 16, 10, 1 },
	{ 144, 137, 130, 124, 113, 107, 101, 95, 88, 82, 76, 70, 64, 57, 51, 45, 39, 33, 26, 15, 1 },
	{ 152, 145, 138, 132, 123, 117, 111, 105, 98, 92, 86, 80, 74, 67, 61, 55, 49, 43, 36, 20, 1 },
	{ 162, 155, 148, 142, 133, 127, 121, 115, 108, 102, 96, 90, 84, 77, 71, 65, 59, 53, 46, 30, 1 },
	{ 172, 165, 158, 152, 143, 137, 131, 125, 118, 112, 106, 100, 94, 87, 81, 75, 69, 63, 56, 45, 20 },
	{ 200, 200, 200, 200, 200, 200, 200, 200, 198, 193, 188, 183, 178, 173, 168, 163, 158, 153, 148, 129, 104 }

};

constexpr uint8_t opus_band_sizes [ OPUS_BANDS ] = { 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 8, 8, 16, 16, 16, 21, 21, 24, 29, 34, 36 };

constexpr int16_t opus_cost_rows [ 5 ] [ OPUS_BANDS ] = {

	{ -1, -1, -1, -1, -1, -1, -1, -1, 0, 0, 0, 0, 41, 41, 41, 82, 82, 123, 164, 200, 222 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 41, 41, 41, 41, 123, 123, 123, 164, 164, 240, 266, 283, 295 },
	{ 41, 41, 41, 41, 41, 41, 41, 41, 123, 123, 123, 123, 240, 240, 240, 266, 266, 305, 318, 328, 336 },
	{ 123, 123, 123, 123, 123, 123, 123, 123, 240, 240, 240, 240, 305, 305, 305, 318, 318, 343, 351, 358, 364 },
	{ 240, 240, 240, 240, 240, 240, 240, 240, 305, 305, 305, 305, 343, 343, 343, 351, 351, 370, 376, 382, 387 }

};

constexpr uint8_t opus_cost_bits [ 392 ] = {

	40, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
	7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
	7, 40, 15, 23, 28, 31, 34, 36, 38, 39, 41, 42, 43, 44, 45, 46, 47, 47, 49, 50,
	51, 52, 53, 54, 55, 55, 57, 58, 59, 60, 61, 62, 63, 63, 65, 66, 67, 68, 69, 70,
	71, 71, 40, 20, 33, 41, 48, 53, 57, 61, 64, 66, 69, 71, 73, 75, 76, 78, 80, 82,
	85, 87, 89, 91, 92, 94, 96, 98, 101, 103, 105, 107, 108, 110, 112, 114, 117, 119, 121, 123,
	124, 126, 128, 40, 23, 39, 51, 60, 67, 73, 79, 83, 87, 91, 94, 97, 100, 102, 105, 107,
	111, 115, 118, 121, 124, 126, 129, 131, 135, 139, 142, 145, 148, 150, 153, 155, 159, 163, 166, 169,
	172, 174, 177, 179, 35, 28, 49, 65, 78, 89, 99, 107, 114, 120, 126, 132, 136, 141, 145, 149,
	153, 159, 165, 171, 176, 180, 185, 189, 192, 199, 205, 211, 216, 220, 225, 229, 232, 239, 245, 251,
	21, 33, 58, 79, 97, 112, 125, 137, 148, 157, 166, 174, 182, 189, 195, 201, 207, 217, 227, 235,
	243, 251, 17, 35, 63, 86, 106, 123, 139, 152, 165, 177, 187, 197, 206, 214, 222, 230, 237, 250,
	25, 31, 55, 75, 91, 105, 117, 128, 138, 146, 154, 161, 168, 174, 180, 185, 190, 200, 208, 215,
	222, 229, 235, 240, 245, 255, 16, 36, 65, 89, 110, 128, 144, 159, 173, 185, 196, 207, 217, 226,
	234, 242, 250, 11, 41, 74, 103, 128, 151, 172, 191, 209, 225, 241, 255, 9, 43, 79, 110, 138,
	163, 186, 207, 227, 246, 12, 39, 71, 99, 123, 144, 164, 182, 198, 214, 228, 241, 253, 9, 44,
	81, 113, 142, 168, 192, 214, 235, 255, 7, 49, 90, 127, 160, 191, 220, 247, 6, 51, 95, 134,
	170, 203, 234, 7, 47, 87, 123, 155, 184, 212, 237, 6, 52, 97, 137, 174, 208, 240, 5, 57,
	106, 151, 192, 231, 5, 59, 111, 158, 202, 243, 5, 55, 103, 147, 187, 224, 5, 60, 113, 161,
	206, 248, 4, 65, 122, 175, 224, 4, 67, 127, 182, 234

};

constexpr uint8_t opus_share_most [ 8 ] [ OPUS_BANDS ] = {

	{ 224, 224, 224, 224, 224, 224, 224, 224, 160, 160, 160, 160, 185, 185, 185, 178, 178, 168, 134, 61, 37 },
	{ 224, 224, 224, 224, 224, 224, 224, 224, 240, 240, 240, 240, 207, 207, 207, 198, 198, 183, 144, 66, 40 },
	{ 160, 160, 160, 160, 160, 160, 160, 160, 185, 185, 185, 185, 193, 193, 193, 183, 183, 172, 138, 64, 38 },
	{ 240, 240, 240, 240, 240, 240, 240, 240, 207, 207, 207, 207, 204, 204, 204, 193, 193, 180, 143, 66, 40 },
	{ 185, 185, 185, 185, 185, 185, 185, 185, 193, 193, 193, 193, 193, 193, 193, 183, 183, 172, 138, 65, 39 },
	{ 207, 207, 207, 207, 207, 207, 207, 207, 204, 204, 204, 204, 201, 201, 201, 188, 188, 176, 141, 66, 40 },
	{ 193, 193, 193, 193, 193, 193, 193, 193, 193, 193, 193, 193, 194, 194, 194, 184, 184, 173, 139, 65, 39 },
	{ 204, 204, 204, 204, 204, 204, 204, 204, 201, 201, 201, 201, 198, 198, 198, 187, 187, 175, 140, 66, 40 }

};

constexpr uint8_t opus_choice_bits [ 24 ] = { 0, 8, 13, 16, 19, 21, 23, 24, 26, 27, 28, 29, 30, 31, 32, 32, 33, 34, 34, 35, 36, 36, 37, 37 };

int32_t sound::opus_edge ( int32_t band ) {

	return opus_edges [ band ];

}

int32_t sound::opus_band_size ( int32_t band ) {

	return opus_band_sizes [ band ];

}

const uint8_t* sound::opus_costs ( int32_t band, int32_t scale ) {

	return opus_cost_bits + opus_cost_rows [ scale + 1 ] [ band ];

}

void sound::opus_shares_most ( opus_shares& to, int32_t scale, int32_t channels ) {

	for ( int32_t i = 0; i < OPUS_BANDS; i++ )
		to.most [ i ] = ( opus_share_most [ 2 * scale + channels - 1 ] [ i ] + 64 ) * channels * ( ( opus_edges [ i + 1 ] - opus_edges [ i ] ) << scale ) >> 2;

}

void sound::opus_shares_make ( opus_shares& to, opus_range& from, int32_t first, int32_t end, int32_t trim, int32_t total, int32_t scale, int32_t channels ) {

	int32_t least [ OPUS_BANDS ] = { };
	int32_t tilt [ OPUS_BANDS ] = { };
	int32_t rows [ 2 ] [ OPUS_BANDS ] = { };
	int32_t whole = channels << 3;
	int32_t skipped = first;
	int32_t low = 1;
	int32_t high = 10;

	total = stock::max ( total, 0 );

	int32_t skip_bits = total >= 8 ? 8 : 0;
	int32_t share_bits = 0;
	int32_t apart_bits = 0;

	total -= skip_bits;

	if ( channels == 2 && opus_choice_bits [ end - first ] <= total ) {

		share_bits = opus_choice_bits [ end - first ];
		total -= share_bits;
		apart_bits = total >= 8 ? 8 : 0;
		total -= apart_bits;

	}

	for ( int32_t i = first; i < end; i++ ) {

		int32_t wide = opus_edges [ i + 1 ] - opus_edges [ i ];

		least [ i ] = stock::max ( whole, ( 3 * wide << scale << 3 ) >> 4 );
		tilt [ i ] = channels * wide * ( trim - 5 - scale ) * ( end - i - 1 ) * ( 1 << ( scale + 3 ) ) >> 6;

		if ( wide << scale == 1 )
			tilt [ i ] -= whole;

	}

	while ( low <= high ) {

		int32_t middle = ( low + high ) >> 1;
		int32_t sum = 0;
		bool done = false;

		for ( int32_t i = end - 1; i >= first; i-- ) {

			int32_t bits = channels * ( opus_edges [ i + 1 ] - opus_edges [ i ] ) * opus_share_rows [ middle ] [ i ] << scale >> 2;

			if ( bits > 0 )
				bits = stock::max ( bits + tilt [ i ], 0 );

			bits += to.extra [ i ];
			done = done || bits >= least [ i ];
			sum += done ? stock::min ( bits, to.most [ i ] ) : bits >= whole ? whole : 0;

		}

		if ( sum > total )
			high = middle - 1;
		else
			low = middle + 1;

	}

	for ( int32_t i = first; i < end; i++ ) {

		for ( int32_t k = 0; k < 2; k++ ) {

			int32_t row = low - 1 + k;
			int32_t bits = row >= 11 ? to.most [ i ] : channels * ( opus_edges [ i + 1 ] - opus_edges [ i ] ) * opus_share_rows [ row ] [ i ] << scale >> 2;

			if ( bits > 0 )
				bits = stock::max ( bits + tilt [ i ], 0 );

			rows [ k ] [ i ] = bits + ( row > 0 ? to.extra [ i ] : 0 );

		}

		if ( to.extra [ i ] > 0 )
			skipped = i;

		rows [ 1 ] [ i ] = stock::max ( rows [ 1 ] [ i ] - rows [ 0 ] [ i ], 0 );

	}

	low = 0;
	high = 64;

	for ( int32_t step = 0; step < 6; step++ ) {

		int32_t middle = ( low + high ) >> 1;
		int32_t sum = 0;
		bool done = false;

		for ( int32_t i = end - 1; i >= first; i-- ) {

			int32_t bits = rows [ 0 ] [ i ] + ( middle * rows [ 1 ] [ i ] >> 6 );

			done = done || bits >= least [ i ];
			sum += done ? stock::min ( bits, to.most [ i ] ) : bits >= whole ? whole : 0;

		}

		if ( sum > total )
			high = middle;
		else
			low = middle;

	}

	int32_t sum = 0;
	bool done = false;

	for ( int32_t i = end - 1; i >= first; i-- ) {

		int32_t bits = rows [ 0 ] [ i ] + ( low * rows [ 1 ] [ i ] >> 6 );

		done = done || bits >= least [ i ];
		to.bits [ i ] = stock::min ( done ? bits : bits >= whole ? whole : 0, to.most [ i ] );
		sum += to.bits [ i ];

	}

	for ( to.coded = end; ; to.coded-- ) {

		int32_t i = to.coded - 1;

		if ( i <= skipped ) {

			total += skip_bits;

			break;

		}

		int32_t reach = opus_edges [ to.coded ] - opus_edges [ first ];
		int32_t each = ( total - sum ) / reach;
		int32_t rest = stock::max ( total - sum - reach * each - ( opus_edges [ i ] - opus_edges [ first ] ), 0 );
		int32_t bits = to.bits [ i ] + each * ( opus_edges [ to.coded ] - opus_edges [ i ] ) + rest;

		if ( bits >= stock::max ( least [ i ], whole + 8 ) ) {

			int32_t enough = ( i < to.kept ? 7 : 9 ) * channels * ( opus_edges [ i + 1 ] - opus_edges [ i ] ) << scale << 3 >> 4;

			if ( opus_range_rare ( from, 1, bits > enough ) )
				break;

			sum += 8;
			bits -= 8;

		}

		sum -= to.bits [ i ] + share_bits;
		share_bits = share_bits > 0 ? opus_choice_bits [ i - first ] : 0;
		to.bits [ i ] = bits >= whole ? whole : 0;
		sum += share_bits + to.bits [ i ];

	}

	to.shared = share_bits > 0 ? first + static_cast < int32_t > ( opus_range_even ( from, static_cast < uint32_t > ( to.coded + 1 - first ), static_cast < uint32_t > ( stock::clamp ( to.shared, first, to.coded ) - first ) ) ) : 0;

	if ( to.shared <= first ) {

		total += apart_bits;
		apart_bits = 0;

	}

	to.apart = apart_bits > 0 && opus_range_rare ( from, 1, to.apart );

	int32_t reach = opus_edges [ to.coded ] - opus_edges [ first ];
	int32_t each = ( total - sum ) / reach;
	int32_t left = total - sum - reach * each;

	for ( int32_t i = first; i < to.coded; i++ ) {

		int32_t wide = opus_edges [ i + 1 ] - opus_edges [ i ];
		int32_t more = stock::min ( left, wide );

		to.bits [ i ] += each * wide + more;
		left -= more;

	}

	opus_shares_split ( to, first, scale, channels );

	for ( int32_t i = to.coded; i < end; i++ ) {

		to.fine [ i ] = to.bits [ i ] >> ( channels - 1 ) >> 3;
		to.bits [ i ] = 0;
		to.late [ i ] = to.fine [ i ] < 1 ? 1 : 0;

	}

}

void sound::opus_shares_split ( opus_shares& to, int32_t first, int32_t scale, int32_t channels ) {

	int32_t spare = 0;

	for ( int32_t i = first; i < to.coded; i++ ) {

		int32_t count = ( opus_edges [ i + 1 ] - opus_edges [ i ] ) << scale;
		int32_t bits = to.bits [ i ] + spare;
		int32_t over = 0;

		if ( count > 1 ) {

			int32_t free = channels * count + ( channels == 2 && count > 2 && !to.apart && i < to.shared ? 1 : 0 );
			int32_t wide = free * ( opus_band_sizes [ i ] + ( scale << 3 ) );
			int32_t offset = ( wide >> 1 ) - free * 21;

			over = stock::max ( bits - to.most [ i ], 0 );
			bits -= over;

			if ( count == 2 )
				offset += free << 3 >> 2;

			if ( bits + offset < free * 2 << 3 )
				offset += wide >> 2;
			else if ( bits + offset < free * 3 << 3 )
				offset += wide >> 3;

			int32_t fine = stock::max ( bits + offset + ( free << 2 ), 0 ) / ( free << 3 );

			if ( channels * fine > bits >> 3 )
				fine = bits >> ( channels - 1 ) >> 3;

			fine = stock::min ( fine, OPUS_FINE_MOST );
			to.fine [ i ] = fine;
			to.late [ i ] = fine * ( free << 3 ) >= bits + offset ? 1 : 0;
			bits -= channels * fine << 3;

		} else {

			over = stock::max ( bits - ( channels << 3 ), 0 );
			bits -= over;
			to.fine [ i ] = 0;
			to.late [ i ] = 1;

		}

		if ( over > 0 ) {

			int32_t more = stock::min ( over >> ( channels + 2 ), OPUS_FINE_MOST - to.fine [ i ] );
			int32_t used = more * channels << 3;

			to.fine [ i ] += more;
			to.late [ i ] = used >= over - spare ? 1 : 0;
			over -= used;

		}

		to.bits [ i ] = bits;
		spare = over;

	}

	to.spare = spare;

}