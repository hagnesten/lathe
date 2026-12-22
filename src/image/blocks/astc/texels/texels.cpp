#include "image/blocks/astc/texels/texels.h"
#include "image/blocks/astc/ends/ends.h"
#include "image/blocks/bits/bits.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/half/half.h"

bool image::astc_grid_read ( uint32_t code, astc_grid& out ) {

	constexpr astc_range ranges [ 12 ] = {

		{ 1, false, false }, { 0, true, false }, { 2, false, false }, { 0, false, true }, { 1, true, false }, { 3, false, false },
		{ 1, false, true }, { 2, true, false }, { 4, false, false }, { 2, false, true }, { 3, true, false }, { 5, false, false }

	};

	int32_t a = static_cast < int32_t > ( ( code >> 5 ) & 3 );
	int32_t b = static_cast < int32_t > ( ( code >> 7 ) & 3 );
	uint32_t range = ( code >> 4 ) & 1;
	bool fine = ( code >> 9 ) & 1;
	bool two = ( code >> 10 ) & 1;

	if ( ( code & 3 ) != 0 ) {

		range |= ( code & 3 ) << 1;

		switch ( ( code >> 2 ) & 3 ) {

			case 0:
				out.width = b + 4;
				out.height = a + 2;
				break;

			case 1:
				out.width = b + 8;
				out.height = a + 2;
				break;

			case 2:
				out.width = a + 2;
				out.height = b + 8;
				break;

			default:
				out.width = b & 2 ? ( b & 1 ) + 2 : a + 2;
				out.height = b & 2 ? a + 2 : ( b & 1 ) + 6;
				break;

		}

	} else {

		range |= ( ( code >> 2 ) & 3 ) << 1;

		switch ( b ) {

			case 0:
				out.width = 12;
				out.height = a + 2;
				break;

			case 1:
				out.width = a + 2;
				out.height = 12;
				break;

			case 2:
				out.width = a + 6;
				out.height = static_cast < int32_t > ( ( code >> 9 ) & 3 ) + 6;
				fine = false;
				two = false;
				break;

			default:
				out.width = a == 0 ? 6 : 10;
				out.height = a == 0 ? 10 : 6;

				if ( a > 1 )
					return false;

				break;

		}

	}

	if ( range < 2 )
		return false;

	out.range = ranges [ range - 2 + ( fine ? 6 : 0 ) ];
	out.planes = two ? 2 : 1;

	return true;

}

uint32_t image::astc_hash ( uint32_t value ) {

	value ^= value >> 15;
	value -= value << 17;
	value += value << 7;
	value += value << 4;
	value ^= value >> 5;
	value += value << 16;
	value ^= value >> 7;
	value ^= value >> 3;
	value ^= value << 6;
	value ^= value >> 17;

	return value;

}

int32_t image::astc_part ( int32_t shape, int32_t x, int32_t y, int32_t parts, bool small ) {

	if ( parts == 1 )
		return 0;

	if ( small ) {

		x <<= 1;
		y <<= 1;

	}

	uint32_t seed = static_cast < uint32_t > ( shape + ( parts - 1 ) * 1024 );
	uint32_t random = astc_hash ( seed );
	uint32_t by_seed = seed & 2 ? 4 : 5;
	uint32_t by_parts = parts == 3 ? 6 : 5;
	uint32_t shifts [ 2 ] = { seed & 1 ? by_seed : by_parts, seed & 1 ? by_parts : by_seed };
	int32_t best = 0;
	uint32_t most = 0;

	for ( int32_t i = 0; i < parts; i++ ) {

		uint32_t across = ( random >> ( i * 8 ) ) & 15;
		uint32_t down = ( random >> ( i * 8 + 4 ) ) & 15;
		uint32_t value = ( ( ( across * across ) >> shifts [ 0 ] ) * static_cast < uint32_t > ( x ) + ( ( down * down ) >> shifts [ 1 ] ) * static_cast < uint32_t > ( y ) + ( random >> ( 14 - i * 4 ) ) ) & 63;

		if ( i == 0 || value > most ) {

			best = i;
			most = value;

		}

	}

	return best;

}

int32_t image::astc_infill ( const uint8_t* weights, const astc_grid& grid, int32_t plane, int32_t x, int32_t y, int32_t width, int32_t height ) {

	int32_t across = ( ( ( 1024 + width / 2 ) / ( width - 1 ) ) * x * ( grid.width - 1 ) + 32 ) >> 6;
	int32_t down = ( ( ( 1024 + height / 2 ) / ( height - 1 ) ) * y * ( grid.height - 1 ) + 32 ) >> 6;
	int32_t part_x = across & 15;
	int32_t part_y = down & 15;
	int32_t both = ( part_x * part_y + 8 ) >> 4;
	const int32_t shares [ 4 ] = { 16 - part_x - part_y + both, part_x - both, part_y - both, both };
	int32_t sum = 8;

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t column = ( across >> 4 ) + ( i & 1 );
		int32_t row = ( down >> 4 ) + ( i >> 1 );

		if ( column < grid.width && row < grid.height )
			sum += shares [ i ] * weights [ ( row * grid.width + column ) * grid.planes + plane ];

	}

	return sum >> 4;

}

uint16_t image::astc_half ( int32_t value ) {

	if ( value == 65535 )
		return 0x3c00;

	if ( value < 4 )
		return static_cast < uint16_t > ( value << 8 );

	int32_t top = 31 - __builtin_clz ( static_cast < uint32_t > ( value ) );
	int32_t part = top > 10 ? value >> ( top - 10 ) : value << ( 10 - top );

	return static_cast < uint16_t > ( ( ( top - 1 ) << 10 ) | ( part & 0x3ff ) );

}

uint16_t image::astc_mix ( int32_t a, int32_t b, int32_t weight, int32_t channel, bool wide, astc_finish finish ) {

	if ( wide ) {

		int32_t value = ( a * 16 * ( 64 - weight ) + b * 16 * weight + 32 ) >> 6;
		int32_t low = value & 0x7ff;
		int32_t bent = low < 512 ? low * 3 : low < 1536 ? low * 4 - 512 : low * 5 - 2048;

		return static_cast < uint16_t > ( stock::min ( ( ( value >> 11 ) << 10 ) + ( bent >> 3 ), 0x7bff ) );

	}

	bool centered = finish == astc_finish::SCREEN && channel < 3;
	int32_t low = centered ? a * 256 + 128 : a * 257;
	int32_t high = centered ? b * 256 + 128 : b * 257;
	int32_t value = ( low * ( 64 - weight ) + high * weight + 32 ) >> 6;

	return finish == astc_finish::HALVES ? astc_half ( value ) : static_cast < uint16_t > ( value >> 8 );

}

bool image::astc_one_color ( const uint8_t* block, int32_t texels, astc_finish finish, uint16_t* rgba ) {

	bool wide = ( block [ 1 ] & 2 ) != 0;
	uint64_t span = stock::read_le64 ( block ) >> 12;
	uint32_t edges [ 4 ];

	for ( int32_t i = 0; i < 4; i++ )
		edges [ i ] = static_cast < uint32_t > ( span >> ( i * 13 ) ) & 0x1fff;

	bool everywhere = ( edges [ 0 ] & edges [ 1 ] & edges [ 2 ] & edges [ 3 ] ) == 0x1fff;

	if ( ( block [ 1 ] & 12 ) != 12 || ( wide && finish != astc_finish::HALVES ) || ( !everywhere && ( edges [ 0 ] >= edges [ 1 ] || edges [ 2 ] >= edges [ 3 ] ) ) )
		return false;

	for ( int32_t c = 0; c < 4; c++ ) {

		uint16_t value = stock::read_le16 ( block + 8 + c * 2 );

		if ( finish != astc_finish::HALVES )
			value >>= 8;
		else if ( !wide )
			value = astc_half ( value );

		for ( int32_t i = 0; i < texels; i++ )
			rgba [ i * 4 + c ] = value;

	}

	return true;

}

bool image::astc_read ( const uint8_t* block, int32_t width, int32_t height, astc_finish finish, uint16_t* rgba ) {

	constexpr astc_range ranges [ 17 ] = {

		{ 8, false, false }, { 6, true, false }, { 5, false, true }, { 7, false, false }, { 5, true, false }, { 4, false, true },
		{ 6, false, false }, { 4, true, false }, { 3, false, true }, { 5, false, false }, { 3, true, false }, { 2, false, true },
		{ 4, false, false }, { 2, true, false }, { 1, false, true }, { 3, false, false }, { 1, true, false }

	};

	block_bits bits ( block );
	uint32_t code = bits.take ( 11 );
	astc_grid grid;

	if ( ( code & 0x1ff ) == 0x1fc )
		return astc_one_color ( block, width * height, finish, rgba );

	if ( !astc_grid_read ( code, grid ) || grid.width > width || grid.height > height )
		return false;

	int32_t weight_count = grid.width * grid.height * grid.planes;
	int32_t weight_bits = astc_integers_bits ( grid.range, weight_count );
	int32_t parts = static_cast < int32_t > ( bits.take ( 2 ) ) + 1;

	if ( weight_count > ASTC_VALUES_MOST || weight_bits < 24 || weight_bits > 96 || ( parts == 4 && grid.planes == 2 ) )
		return false;

	int32_t shape = parts > 1 ? static_cast < int32_t > ( bits.take ( 10 ) ) : 0;
	uint32_t kinds = bits.take ( parts > 1 ? 6 : 4 );
	int32_t modes [ 4 ] = { static_cast < int32_t > ( kinds ) };
	int32_t colors_end = 128 - weight_bits;
	astc_source source;

	for ( int32_t i = 0; i < 16; i++ )
		source.bytes [ i ] = block [ i ];

	source.end = 128;

	if ( parts > 1 ) {

		uint32_t base = kinds & 3;

		kinds >>= 2;

		if ( base != 0 ) {

			colors_end -= parts * 3 - 4;
			source.at = colors_end;
			kinds |= source.take ( parts * 3 - 4 ) << 4;

		}

		for ( int32_t i = 0; i < parts; i++ )
			modes [ i ] = static_cast < int32_t > ( base == 0 ? kinds : ( ( base - 1 + ( ( kinds >> i ) & 1 ) ) << 2 ) | ( ( kinds >> ( parts + i * 2 ) ) & 3 ) );

	}

	int32_t second_channel = -1;

	if ( grid.planes == 2 ) {

		colors_end -= 2;
		source.at = colors_end;
		second_channel = static_cast < int32_t > ( source.take ( 2 ) );

	}

	int32_t color_count = 0;

	for ( int32_t i = 0; i < parts; i++ )
		color_count += ( ( modes [ i ] >> 2 ) + 1 ) * 2;

	source.at = parts > 1 ? 29 : 17;
	source.end = colors_end;

	const astc_range* range = nullptr;

	for ( const astc_range& one : ranges )
		if ( !range && astc_integers_bits ( one, color_count ) <= source.end - source.at )
			range = &one;

	if ( color_count > ASTC_COLOR_VALUES_MOST || !range )
		return false;

	uint8_t colors [ ASTC_COLOR_VALUES_MOST ];
	astc_ends ends [ 4 ];
	int32_t at = 0;

	astc_integers ( source, *range, color_count, colors );

	for ( int32_t i = 0; i < color_count; i++ )
		colors [ i ] = astc_color_widen ( *range, colors [ i ] );

	for ( int32_t i = 0; i < parts; i++ ) {

		astc_ends_read ( modes [ i ], colors + at, ends [ i ] );
		at += ( ( modes [ i ] >> 2 ) + 1 ) * 2;

	}

	for ( int32_t i = 0; i < 16; i++ )
		source.bytes [ i ] = __builtin_bitreverse8 ( block [ 15 - i ] );

	source.at = 0;
	source.end = weight_bits;

	uint8_t weights [ ASTC_VALUES_MOST ];

	astc_integers ( source, grid.range, weight_count, weights );

	for ( int32_t i = 0; i < weight_count; i++ )
		weights [ i ] = astc_weight_widen ( grid.range, weights [ i ] );

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ ) {

			const astc_ends& pair = ends [ astc_part ( shape, x, y, parts, width * height < 31 ) ];
			int32_t first = astc_infill ( weights, grid, 0, x, y, width, height );
			int32_t second = grid.planes == 2 ? astc_infill ( weights, grid, 1, x, y, width, height ) : first;

			if ( pair.wide_color && finish != astc_finish::HALVES ) {

				astc_magenta ( rgba + ( y * width + x ) * 4, 1, finish );

				continue;

			}

			for ( int32_t c = 0; c < 4; c++ )
				rgba [ ( y * width + x ) * 4 + c ] = astc_mix ( pair.colors [ 0 ] [ c ], pair.colors [ 1 ] [ c ], c == second_channel ? second : first, c, c < 3 ? pair.wide_color : pair.wide_alpha, finish );

		}

	return true;

}

void image::astc_magenta ( uint16_t* rgba, int32_t texels, astc_finish finish ) {

	uint16_t full = finish == astc_finish::HALVES ? 0x3c00 : 255;

	for ( int32_t i = 0; i < texels * 4; i++ )
		rgba [ i ] = ( i & 3 ) == 1 ? 0 : full;

}

void image::astc_block ( const uint8_t* block, int32_t width, int32_t height, astc_finish finish, uint16_t* rgba ) {

	if ( !astc_read ( block, width, height, finish, rgba ) )
		astc_magenta ( rgba, width * height, finish );

}