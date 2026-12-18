#include "image/jpeg/jpeg.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/memory/allocator/allocator.h"

bool image::jpeg_is ( const uint8_t* data, int64_t size ) {

	return data && size >= 3 && data [ 0 ] == 0xFF && data [ 1 ] == 0xD8 && data [ 2 ] == 0xFF;

}

image::status image::jpeg_read ( const uint8_t* data, int64_t size, picture& into ) {

	if ( !jpeg_is ( data, size ) )
		return status::NOT_THIS_FORMAT;

	jpeg_reader* reader = stock::create < jpeg_reader > ( stock::memory_tag::ASSETS );
	int64_t at = 2;
	status result = status::OK;
	bool done = false;

	if ( !reader )
		return status::NO_MEMORY;

	reader->data = data;
	reader->size = size;

	for ( int32_t x = 0; x < 8; x++ )
		for ( int32_t u = 0; u < 8; u++ )
			reader->basis [ x * 8 + u ] = ( u == 0 ? 0.70710678f : 1.0f ) * stock::cos ( static_cast < float > ( ( 2 * x + 1 ) * u ) * stock::pi_float / 16.0f );

	while ( !done && result == status::OK && at + 1 < size ) {

		if ( data [ at ] != 0xFF ) {

			at++;

			continue;

		}

		uint8_t marker = data [ at + 1 ];

		if ( marker == 0xFF ) {

			at++;

			continue;

		}

		if ( marker == 0xD9 ) {

			done = true;

			continue;

		}

		if ( marker == 0x01 || ( marker >= 0xD0 && marker <= 0xD7 ) ) {

			at += 2;

			continue;

		}

		if ( at + 4 > size ) {

			result = status::TRUNCATED;

			continue;

		}

		int32_t length = ( static_cast < int32_t > ( data [ at + 2 ] ) << 8 ) | data [ at + 3 ];

		if ( length < 2 || at + 2 + length > size ) {

			result = status::TRUNCATED;

			continue;

		}

		const uint8_t* segment = data + at + 4;
		int32_t inside = length - 2;

		if ( marker == 0xDB ) {

			result = jpeg_tables ( *reader, segment, inside );

		} else if ( marker == 0xC4 ) {

			result = jpeg_huffman_tables ( *reader, segment, inside );

		} else if ( marker == 0xC0 || marker == 0xC1 ) {

			result = jpeg_frame ( *reader, segment, inside );

		} else if ( ( marker >= 0xC2 && marker <= 0xC3 ) || ( marker >= 0xC5 && marker <= 0xC7 ) || ( marker >= 0xC9 && marker <= 0xCB ) || ( marker >= 0xCD && marker <= 0xCF ) ) {

			result = status::UNSUPPORTED;

		} else if ( marker == 0xDD ) {

			reader->restart = inside >= 2 ? ( static_cast < int32_t > ( segment [ 0 ] ) << 8 ) | segment [ 1 ] : 0;

		} else if ( marker == 0xEE ) {

			if ( inside >= 12 && segment [ 0 ] == 'A' && segment [ 1 ] == 'd' && segment [ 2 ] == 'o' && segment [ 3 ] == 'b' && segment [ 4 ] == 'e' )
				reader->adobe = segment [ 11 ];

		} else if ( marker == 0xDA ) {

			reader->at = at + 2 + length;
			result = jpeg_scan ( *reader, segment, inside );
			at = reader->at;

			continue;

		}

		at += 2 + length;

	}

	if ( result == status::OK && ( !reader->framed || !reader->scanned ) )
		result = reader->framed ? status::TRUNCATED : status::BAD_HEADER;

	if ( result == status::OK )
		result = jpeg_colors ( *reader, into );

	stock::destroy ( reader );

	return result;

}

image::status image::jpeg_tables ( jpeg_reader& reader, const uint8_t* at, int32_t length ) {

	int32_t used = 0;

	while ( used < length ) {

		int32_t precision = at [ used ] >> 4;
		int32_t index = at [ used ] & 15;
		int32_t needed = precision == 0 ? 64 : 128;

		if ( index >= JPEG_TABLES || precision > 1 || used + 1 + needed > length )
			return status::BAD_DATA;

		for ( int32_t k = 0; k < 64; k++ )
			reader.tables [ index ] [ k ] = precision == 0 ? at [ used + 1 + k ] : static_cast < uint16_t > ( ( at [ used + 1 + k * 2 ] << 8 ) | at [ used + 2 + k * 2 ] );

		used += 1 + needed;

	}

	return status::OK;

}

image::status image::jpeg_huffman_tables ( jpeg_reader& reader, const uint8_t* at, int32_t length ) {

	int32_t used = 0;

	while ( used + 17 <= length ) {

		int32_t kind = at [ used ] >> 4;
		int32_t index = at [ used ] & 15;
		int32_t total = 0;

		if ( kind > 1 || index >= JPEG_TABLES )
			return status::BAD_DATA;

		jpeg_huffman& table = kind == 0 ? reader.dc [ index ] : reader.ac [ index ];

		for ( int32_t i = 1; i <= 16; i++ ) {

			table.counts [ i ] = at [ used + i ];
			total += table.counts [ i ];

		}

		if ( total > 256 || used + 17 + total > length )
			return status::BAD_DATA;

		for ( int32_t i = 0; i < total; i++ )
			table.values [ i ] = at [ used + 17 + i ];

		jpeg_huffman_build ( table );
		used += 17 + total;

	}

	return used == length ? status::OK : status::BAD_DATA;

}

void image::jpeg_huffman_build ( jpeg_huffman& table ) {

	int32_t code = 0;
	int32_t index = 0;

	for ( int32_t length = 1; length <= 16; length++ ) {

		table.first [ length ] = index;
		table.least [ length ] = code;
		code += table.counts [ length ];
		index += table.counts [ length ];
		table.most [ length ] = table.counts [ length ] > 0 ? code - 1 : -1;
		code <<= 1;

	}

	table.most [ 17 ] = 0x7FFFFFFF;
	table.present = true;

}

image::status image::jpeg_frame ( jpeg_reader& reader, const uint8_t* at, int32_t length ) {

	if ( length < 6 || reader.framed )
		return status::BAD_HEADER;

	int32_t precision = at [ 0 ];

	reader.height = ( at [ 1 ] << 8 ) | at [ 2 ];
	reader.width = ( at [ 3 ] << 8 ) | at [ 4 ];
	reader.part_count = at [ 5 ];

	if ( precision != 8 )
		return status::UNSUPPORTED;

	if ( reader.width <= 0 || reader.height <= 0 || reader.width > JPEG_SIDE_MOST || reader.height > JPEG_SIDE_MOST )
		return reader.height == 0 ? status::UNSUPPORTED : status::TOO_LARGE;

	if ( ( reader.part_count != 1 && reader.part_count != 3 ) || length < 6 + reader.part_count * 3 )
		return reader.part_count == 4 ? status::UNSUPPORTED : status::BAD_HEADER;

	for ( int32_t i = 0; i < reader.part_count; i++ ) {

		jpeg_part& part = reader.parts [ i ];

		part.id = at [ 6 + i * 3 ];
		part.wide = at [ 7 + i * 3 ] >> 4;
		part.high = at [ 7 + i * 3 ] & 15;
		part.table = at [ 8 + i * 3 ];

		if ( part.wide < 1 || part.wide > 4 || part.high < 1 || part.high > 4 || part.table >= JPEG_TABLES )
			return status::BAD_HEADER;

		reader.wide_most = stock::max ( reader.wide_most, part.wide );
		reader.high_most = stock::max ( reader.high_most, part.high );

	}

	reader.mcus_wide = ( reader.width + reader.wide_most * 8 - 1 ) / ( reader.wide_most * 8 );
	reader.mcus_high = ( reader.height + reader.high_most * 8 - 1 ) / ( reader.high_most * 8 );

	for ( int32_t i = 0; i < reader.part_count; i++ ) {

		jpeg_part& part = reader.parts [ i ];

		part.blocks_wide = reader.mcus_wide * part.wide;
		part.blocks_high = reader.mcus_high * part.high;
		part.plane.fill ( part.blocks_wide * 8 * part.blocks_high * 8, 0 );

	}

	reader.framed = true;

	return status::OK;

}

image::status image::jpeg_scan ( jpeg_reader& reader, const uint8_t* at, int32_t length ) {

	if ( !reader.framed || length < 1 )
		return status::BAD_HEADER;

	int32_t count = at [ 0 ];
	jpeg_part* chosen [ JPEG_PARTS_MOST ] = { };

	if ( count < 1 || count > reader.part_count || length < 1 + count * 2 + 3 )
		return status::BAD_HEADER;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t id = at [ 1 + i * 2 ];

		for ( int32_t p = 0; p < reader.part_count; p++ )
			if ( reader.parts [ p ].id == id )
				chosen [ i ] = &reader.parts [ p ];

		if ( !chosen [ i ] )
			return status::BAD_HEADER;

		chosen [ i ]->dc_table = at [ 2 + i * 2 ] >> 4;
		chosen [ i ]->ac_table = at [ 2 + i * 2 ] & 15;
		chosen [ i ]->previous = 0;

		if ( chosen [ i ]->dc_table >= JPEG_TABLES || chosen [ i ]->ac_table >= JPEG_TABLES || !reader.dc [ chosen [ i ]->dc_table ].present || !reader.ac [ chosen [ i ]->ac_table ].present )
			return status::BAD_HEADER;

	}

	reader.bit_count = 0;
	reader.ended = false;

	int32_t units = 0;
	bool fine = true;

	if ( count == 1 ) {

		jpeg_part& part = *chosen [ 0 ];
		int32_t wide = ( ( reader.width * part.wide + reader.wide_most - 1 ) / reader.wide_most + 7 ) / 8;
		int32_t high = ( ( reader.height * part.high + reader.high_most - 1 ) / reader.high_most + 7 ) / 8;

		for ( int32_t y = 0; fine && y < high; y++ ) {

			for ( int32_t x = 0; fine && x < wide; x++ ) {

				if ( reader.restart > 0 && units > 0 && units % reader.restart == 0 )
					fine = jpeg_restart ( reader );

				fine = fine && jpeg_block ( reader, part, x, y );
				units++;

			}

		}

	} else {

		for ( int32_t my = 0; fine && my < reader.mcus_high; my++ ) {

			for ( int32_t mx = 0; fine && mx < reader.mcus_wide; mx++ ) {

				if ( reader.restart > 0 && units > 0 && units % reader.restart == 0 )
					fine = jpeg_restart ( reader );

				for ( int32_t i = 0; fine && i < count; i++ )
					for ( int32_t by = 0; fine && by < chosen [ i ]->high; by++ )
						for ( int32_t bx = 0; fine && bx < chosen [ i ]->wide; bx++ )
							fine = jpeg_block ( reader, *chosen [ i ], mx * chosen [ i ]->wide + bx, my * chosen [ i ]->high + by );

				units++;

			}

		}

	}

	if ( !fine )
		return status::BAD_DATA;

	while ( reader.at + 1 < reader.size && !( reader.data [ reader.at ] == 0xFF && reader.data [ reader.at + 1 ] != 0x00 && !( reader.data [ reader.at + 1 ] >= 0xD0 && reader.data [ reader.at + 1 ] <= 0xD7 ) ) )
		reader.at++;

	reader.scanned = true;

	return status::OK;

}

uint32_t image::jpeg_bit ( jpeg_reader& reader ) {

	if ( reader.bit_count == 0 ) {

		uint32_t byte = 0;

		if ( !reader.ended && reader.at < reader.size ) {

			byte = reader.data [ reader.at ];

			if ( byte == 0xFF ) {

				uint8_t next = reader.at + 1 < reader.size ? reader.data [ reader.at + 1 ] : 0;

				if ( next == 0x00 ) {

					reader.at += 2;

				} else {

					reader.ended = true;
					byte = 0;

				}

			} else {

				reader.at++;

			}

		}

		reader.bits = byte;
		reader.bit_count = 8;

	}

	reader.bit_count--;

	return ( reader.bits >> reader.bit_count ) & 1u;

}

int32_t image::jpeg_bits ( jpeg_reader& reader, int32_t count ) {

	int32_t value = 0;

	for ( int32_t i = 0; i < count; i++ )
		value = ( value << 1 ) | static_cast < int32_t > ( jpeg_bit ( reader ) );

	return value;

}

int32_t image::jpeg_extend ( int32_t value, int32_t count ) {

	if ( count == 0 )
		return 0;

	return value < ( 1 << ( count - 1 ) ) ? value - ( 1 << count ) + 1 : value;

}

int32_t image::jpeg_decode ( jpeg_reader& reader, const jpeg_huffman& table ) {

	int32_t code = static_cast < int32_t > ( jpeg_bit ( reader ) );

	for ( int32_t length = 1; length <= 16; length++ ) {

		if ( table.most [ length ] >= 0 && code <= table.most [ length ] && code >= table.least [ length ] )
			return table.values [ table.first [ length ] + code - table.least [ length ] ];

		code = ( code << 1 ) | static_cast < int32_t > ( jpeg_bit ( reader ) );

	}

	return -1;

}

bool image::jpeg_block ( jpeg_reader& reader, jpeg_part& part, int32_t block_x, int32_t block_y ) {

	const uint8_t order [ 64 ] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };
	const uint16_t* steps = reader.tables [ part.table ];
	float coefficients [ 64 ] = { };
	int32_t size = jpeg_decode ( reader, reader.dc [ part.dc_table ] );

	if ( size < 0 || size > 11 )
		return false;

	part.previous += jpeg_extend ( jpeg_bits ( reader, size ), size );
	coefficients [ 0 ] = static_cast < float > ( part.previous * steps [ 0 ] );

	for ( int32_t k = 1; k < 64; ) {

		int32_t symbol = jpeg_decode ( reader, reader.ac [ part.ac_table ] );

		if ( symbol < 0 )
			return false;

		int32_t run = symbol >> 4;
		int32_t bits = symbol & 15;

		if ( bits == 0 ) {

			if ( run != 15 )
				break;

			k += 16;

			continue;

		}

		k += run;

		if ( k > 63 )
			return false;

		coefficients [ order [ k ] ] = static_cast < float > ( jpeg_extend ( jpeg_bits ( reader, bits ), bits ) * steps [ k ] );
		k++;

	}

	if ( block_x >= part.blocks_wide || block_y >= part.blocks_high )
		return true;

	int32_t stride = part.blocks_wide * 8;

	jpeg_inverse ( reader.basis, coefficients, part.plane.data ( ) + static_cast < int64_t > ( block_y ) * 8 * stride + block_x * 8, stride );

	return true;

}

void image::jpeg_inverse ( const float* basis, const float* coefficients, uint8_t* out, int32_t stride ) {

	float rows [ 64 ] = { };

	for ( int32_t y = 0; y < 8; y++ ) {

		for ( int32_t u = 0; u < 8; u++ ) {

			float total = 0.0f;

			for ( int32_t v = 0; v < 8; v++ )
				total += basis [ y * 8 + v ] * coefficients [ v * 8 + u ];

			rows [ y * 8 + u ] = total;

		}

	}

	for ( int32_t y = 0; y < 8; y++ ) {

		for ( int32_t x = 0; x < 8; x++ ) {

			float total = 0.0f;

			for ( int32_t u = 0; u < 8; u++ )
				total += basis [ x * 8 + u ] * rows [ y * 8 + u ];

			int32_t value = static_cast < int32_t > ( stock::floor ( total * 0.25f + 128.5f ) );

			out [ y * stride + x ] = static_cast < uint8_t > ( stock::clamp ( value, 0, 255 ) );

		}

	}

}

bool image::jpeg_restart ( jpeg_reader& reader ) {

	reader.bit_count = 0;
	reader.ended = false;

	while ( reader.at + 1 < reader.size && !( reader.data [ reader.at ] == 0xFF && reader.data [ reader.at + 1 ] >= 0xD0 && reader.data [ reader.at + 1 ] <= 0xD7 ) ) {

		if ( reader.data [ reader.at ] == 0xFF && reader.data [ reader.at + 1 ] != 0x00 )
			return false;

		reader.at++;

	}

	if ( reader.at + 1 >= reader.size )
		return false;

	reader.at += 2;

	for ( int32_t i = 0; i < reader.part_count; i++ )
		reader.parts [ i ].previous = 0;

	return true;

}

image::status image::jpeg_colors ( const jpeg_reader& reader, picture& into ) {

	if ( !into.create ( reader.width, reader.height, reader.part_count == 1 ? layout::GRAY8 : layout::RGB8 ) )
		return status::NO_MEMORY;

	into.srgb = true;

	for ( int32_t y = 0; y < reader.height; y++ ) {

		uint8_t* row = into.row ( y );

		for ( int32_t x = 0; x < reader.width; x++ ) {

			int32_t samples [ JPEG_PARTS_MOST ] = { };

			for ( int32_t i = 0; i < reader.part_count; i++ ) {

				const jpeg_part& part = reader.parts [ i ];
				int32_t px = x * part.wide / reader.wide_most;
				int32_t py = y * part.high / reader.high_most;

				samples [ i ] = part.plane [ py * part.blocks_wide * 8 + px ];

			}

			if ( reader.part_count == 1 ) {

				row [ x ] = static_cast < uint8_t > ( samples [ 0 ] );

				continue;

			}

			if ( reader.adobe == 0 ) {

				for ( int32_t c = 0; c < 3; c++ )
					row [ x * 3 + c ] = static_cast < uint8_t > ( samples [ c ] );

				continue;

			}

			float luma = static_cast < float > ( samples [ 0 ] );
			float blue = static_cast < float > ( samples [ 1 ] ) - 128.0f;
			float red = static_cast < float > ( samples [ 2 ] ) - 128.0f;
			float made [ 3 ] = { luma + 1.402f * red, luma - 0.344136f * blue - 0.714136f * red, luma + 1.772f * blue };

			for ( int32_t c = 0; c < 3; c++ )
				row [ x * 3 + c ] = static_cast < uint8_t > ( stock::clamp ( static_cast < int32_t > ( stock::floor ( made [ c ] + 0.5f ) ), 0, 255 ) );

		}

	}

	return status::OK;

}