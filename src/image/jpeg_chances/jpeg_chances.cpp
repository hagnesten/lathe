#include "image/jpeg_chances/jpeg_chances.h"

constexpr image::jpeg_chance_step jpeg_chance_steps [ JPEG_CHANCE_STEPS ] = {

	{ 23069, 1, 1, true }, { 9606, 14, 2, false }, { 4372, 16, 3, false }, { 2059, 18, 4, false }, { 984, 20, 5, false }, { 474, 23, 6, false },
	{ 229, 25, 7, false }, { 111, 28, 8, false }, { 54, 30, 9, false }, { 26, 33, 10, false }, { 13, 35, 11, false }, { 6, 9, 12, false },
	{ 3, 10, 13, false }, { 1, 12, 13, false }, { 23167, 15, 15, true }, { 16165, 36, 16, false }, { 11506, 38, 17, false }, { 8316, 39, 18, false },
	{ 6073, 40, 19, false }, { 4482, 42, 20, false }, { 3311, 43, 21, false }, { 2465, 45, 22, false }, { 1839, 46, 23, false }, { 1372, 48, 24, false },
	{ 1030, 49, 25, false }, { 771, 51, 26, false }, { 576, 52, 27, false }, { 433, 54, 28, false }, { 324, 56, 29, false }, { 245, 57, 30, false },
	{ 183, 59, 31, false }, { 138, 60, 32, false }, { 104, 62, 33, false }, { 78, 63, 34, false }, { 59, 32, 35, false }, { 44, 33, 9, false },
	{ 23265, 37, 37, true }, { 18508, 64, 38, false }, { 14861, 65, 39, false }, { 12017, 67, 40, false }, { 9759, 68, 41, false }, { 7987, 69, 42, false },
	{ 6568, 70, 43, false }, { 5400, 72, 44, false }, { 4471, 73, 45, false }, { 3700, 74, 46, false }, { 3067, 75, 47, false }, { 2552, 77, 48, false },
	{ 2145, 78, 49, false }, { 1798, 79, 50, false }, { 1485, 48, 51, false }, { 1246, 50, 52, false }, { 1039, 50, 53, false }, { 867, 51, 54, false },
	{ 724, 52, 55, false }, { 604, 53, 56, false }, { 504, 54, 57, false }, { 420, 55, 58, false }, { 352, 56, 59, false }, { 293, 57, 60, false },
	{ 246, 58, 61, false }, { 203, 59, 62, false }, { 171, 61, 63, false }, { 143, 61, 32, false }, { 23314, 65, 65, true }, { 19716, 80, 66, false },
	{ 16684, 81, 67, false }, { 14296, 82, 68, false }, { 12264, 83, 69, false }, { 10556, 84, 70, false }, { 9081, 86, 71, false }, { 7903, 87, 72, false },
	{ 6825, 87, 73, false }, { 5966, 72, 74, false }, { 5156, 72, 75, false }, { 4508, 74, 76, false }, { 3947, 74, 77, false }, { 3409, 75, 78, false },
	{ 2998, 77, 79, false }, { 2624, 77, 48, false }, { 22578, 80, 81, true }, { 19740, 88, 82, false }, { 17294, 89, 83, false }, { 15325, 90, 84, false },
	{ 13550, 91, 85, false }, { 11950, 92, 86, false }, { 10650, 93, 87, false }, { 9494, 86, 71, false }, { 21872, 88, 89, true }, { 19625, 95, 90, false },
	{ 17625, 96, 91, false }, { 15906, 97, 92, false }, { 14372, 99, 93, false }, { 12980, 99, 94, false }, { 11799, 93, 86, false }, { 22184, 95, 96, true },
	{ 20294, 101, 97, false }, { 18405, 102, 98, false }, { 16847, 103, 99, false }, { 15421, 104, 100, false }, { 14174, 99, 93, false }, { 21041, 105, 102, false },
	{ 19471, 106, 103, false }, { 17977, 107, 104, false }, { 16734, 103, 99, false }, { 22055, 105, 106, true }, { 20711, 108, 107, false }, { 19333, 109, 103, false },
	{ 21911, 110, 109, false }, { 20559, 111, 107, false }, { 23056, 110, 111, true }, { 21794, 112, 109, false }, { 23019, 112, 111, true }

};

bool image::jpeg_chances_tables ( jpeg_chances& to, const uint8_t* at, int32_t length ) {

	for ( int32_t i = 0; i + 2 <= length; i += 2 ) {

		int32_t kind = at [ i ] >> 4;
		int32_t index = at [ i ] & 15;
		uint8_t value = at [ i + 1 ];

		if ( kind > 1 || index >= JPEG_CHANCE_TABLES || ( kind == 0 && ( value & 15 ) > value >> 4 ) || ( kind == 1 && ( value < 1 || value > 63 ) ) )
			return false;

		if ( kind == 1 ) {

			to.ac_near [ index ] = value;

			continue;

		}

		to.dc_low [ index ] = value & 15;
		to.dc_high [ index ] = value >> 4;

	}

	return length % 2 == 0;

}

void image::jpeg_chances_start ( jpeg_chances& to, const uint8_t* data, int64_t size, int64_t at ) {

	to.data = data;
	to.size = size;
	to.at = at;
	to.code = 0;
	to.span = 65536;
	to.ready = 0;
	to.marked = false;
	to.short_of = false;

	for ( int32_t t = 0; t < JPEG_CHANCE_TABLES; t++ ) {

		for ( jpeg_chance& one : to.dc [ t ] )
			one = jpeg_chance ( );

		for ( jpeg_chance& one : to.ac [ t ] )
			one = jpeg_chance ( );

	}

	for ( int32_t i = 0; i < 2; i++ ) {

		jpeg_chances_byte ( to );
		to.code <<= 8;

	}

}

void image::jpeg_chances_byte ( jpeg_chances& of ) {

	if ( !of.marked && of.at < of.size && of.data [ of.at ] == 0xFF ) {

		of.short_of = of.at + 1 >= of.size;
		of.marked = of.short_of || of.data [ of.at + 1 ] != 0;

		if ( !of.marked ) {

			of.code += 0xFF00;
			of.at += 2;

		}

		return;

	}

	if ( of.marked )
		return;

	if ( of.at >= of.size ) {

		of.marked = true;
		of.short_of = true;

		return;

	}

	of.code += static_cast < uint32_t > ( of.data [ of.at++ ] ) << 8;

}

bool image::jpeg_chances_next ( jpeg_chances& of, jpeg_chance& by ) {

	const jpeg_chance_step& step = jpeg_chance_steps [ by.step ];
	uint32_t size = step.size;
	bool out = by.likely;

	of.span -= size;

	bool above = of.code >> 16 >= of.span;

	if ( !above && of.span >= 32768 )
		return out;

	bool rare = above == ( of.span >= size );

	if ( above ) {

		of.code -= of.span << 16;
		of.span = size;

	}

	if ( rare ) {

		out = !out;
		by.likely = step.turn ? out : by.likely;
		by.step = step.rare;

	} else {

		by.step = step.usual;

	}

	while ( of.span < 32768 ) {

		if ( of.ready == 0 ) {

			jpeg_chances_byte ( of );
			of.ready = 8;

		}

		of.span <<= 1;
		of.code <<= 1;
		of.ready--;

	}

	return out;

}

bool image::jpeg_chances_sign ( jpeg_chances& of ) {

	of.even = jpeg_chance ( );

	return jpeg_chances_next ( of, of.even );

}

int32_t image::jpeg_chances_rest ( jpeg_chances& of, jpeg_chance* by, int32_t top ) {

	int32_t value = top;

	while ( top >>= 1 )
		if ( jpeg_chances_next ( of, *by ) )
			value |= top;

	return value + 1;

}

bool image::jpeg_chances_dc ( jpeg_chances& of, int32_t table, int32_t& habit, int32_t& step ) {

	jpeg_chance* by = of.dc [ table ] + habit;

	step = 0;

	if ( !jpeg_chances_next ( of, by [ 0 ] ) ) {

		habit = 0;

		return true;

	}

	bool below = jpeg_chances_next ( of, by [ 1 ] );
	int32_t top = 0;

	by += below ? 3 : 2;

	if ( jpeg_chances_next ( of, *by ) ) {

		top = 1;
		by = of.dc [ table ] + 20;

		while ( jpeg_chances_next ( of, *by ) ) {

			top <<= 1;
			by++;

			if ( top == 32768 )
				return false;

		}

	}

	habit = top < ( 1 << of.dc_low [ table ] ) >> 1 ? 0 : top > ( 1 << of.dc_high [ table ] ) >> 1 ? below ? 16 : 12 : below ? 8 : 4;
	step = jpeg_chances_rest ( of, by + 14, top );
	step = below ? -step : step;

	return !of.short_of;

}

bool image::jpeg_chances_ac ( jpeg_chances& of, int32_t table, int32_t first, int32_t last, int32_t low, const uint8_t* order, int16_t* out ) {

	for ( int32_t k = first; k <= last; k++ ) {

		jpeg_chance* by = of.ac [ table ] + 3 * ( k - 1 );

		if ( jpeg_chances_next ( of, by [ 0 ] ) )
			break;

		while ( !jpeg_chances_next ( of, by [ 1 ] ) ) {

			by += 3;
			k++;

			if ( k > last )
				return false;

		}

		bool below = jpeg_chances_sign ( of );
		int32_t top = 0;

		by += 2;

		if ( jpeg_chances_next ( of, *by ) ) {

			top = 1;

			if ( jpeg_chances_next ( of, *by ) ) {

				top = 2;
				by = of.ac [ table ] + ( k <= of.ac_near [ table ] ? 189 : 217 );

				while ( jpeg_chances_next ( of, *by ) ) {

					top <<= 1;
					by++;

					if ( top == 32768 )
						return false;

				}

			}

		}

		int32_t value = jpeg_chances_rest ( of, by + 14, top );

		out [ order [ k ] ] = static_cast < int16_t > ( ( below ? -value : value ) * ( 1 << low ) );

	}

	return !of.short_of;

}

bool image::jpeg_chances_refine ( jpeg_chances& of, int32_t table, int32_t first, int32_t last, int32_t low, const uint8_t* order, int16_t* out ) {

	int32_t known = last;
	int32_t bit = 1 << low;

	while ( known > 0 && out [ order [ known ] ] == 0 )
		known--;

	for ( int32_t k = first; k <= last; k++ ) {

		jpeg_chance* by = of.ac [ table ] + 3 * ( k - 1 );

		if ( k > known && jpeg_chances_next ( of, by [ 0 ] ) )
			break;

		for ( ; ; k++, by += 3 ) {

			if ( k > last )
				return false;

			int16_t& value = out [ order [ k ] ];

			if ( value != 0 ) {

				if ( jpeg_chances_next ( of, by [ 2 ] ) )
					value = static_cast < int16_t > ( value > 0 ? value + bit : value - bit );

				break;

			}

			if ( jpeg_chances_next ( of, by [ 1 ] ) ) {

				value = static_cast < int16_t > ( jpeg_chances_sign ( of ) ? -bit : bit );

				break;

			}

		}

	}

	return !of.short_of;

}