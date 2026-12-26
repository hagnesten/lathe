#include "image/jpeg/jpeg.h"
#include "image/arrange/arrange.h"
#include "image/transfer/transfer.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/memory/allocator/allocator.h"

constinit const uint8_t image::jpeg_order [ 64 ] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };

bool image::jpeg_is ( const uint8_t* data, int64_t size ) {

	return data && size >= 3 && data [ 0 ] == 0xFF && data [ 1 ] == 0xD8 && data [ 2 ] == 0xFF;

}

image::status image::jpeg_read ( const uint8_t* data, int64_t size, picture& into ) {

	into.reset ( );

	if ( !jpeg_is ( data, size ) )
		return status::NOT_THIS_FORMAT;

	jpeg_reader* reader = stock::create < jpeg_reader > ( stock::memory_tag::ASSETS );

	if ( !reader )
		return status::NO_MEMORY;

	reader->data = data;
	reader->size = size;

	status result = jpeg_segments ( *reader );

	if ( result == status::OK )
		result = jpeg_colors ( *reader, into );

	stock::destroy ( reader );

	if ( result != status::OK )
		into.reset ( );

	return result;

}

image::status image::jpeg_segments ( jpeg_reader& reader ) {

	const uint8_t* data = reader.data;
	int64_t size = reader.size;
	int64_t at = 2;
	bool done = false;

	while ( !done && at + 1 < size ) {

		if ( data [ at ] != 0xFF || data [ at + 1 ] == 0xFF ) {

			at++;

			continue;

		}

		uint8_t marker = data [ at + 1 ];

		if ( marker == 0xD9 ) {

			done = true;

			continue;

		}

		if ( marker <= 0x01 || ( marker >= 0xD0 && marker <= 0xD8 ) ) {

			at += 2;

			continue;

		}

		if ( at + 4 > size )
			return status::TRUNCATED;

		int32_t length = stock::read_be16 ( data + at + 2 );

		if ( length < 2 || at + 2 + length > size )
			return status::TRUNCATED;

		const uint8_t* segment = data + at + 4;
		int32_t inside = length - 2;
		status result = status::OK;

		at += 2 + length;

		if ( marker == 0xDB ) {

			result = jpeg_tables ( reader, segment, inside );

		} else if ( marker == 0xC4 ) {

			result = jpeg_huffman_tables ( reader, segment, inside );

		} else if ( marker == 0xCC ) {

			result = jpeg_chances_tables ( reader.chances, segment, inside ) ? status::OK : status::BAD_DATA;

		} else if ( ( marker >= 0xC0 && marker <= 0xC3 ) || marker == 0xC9 || marker == 0xCA ) {

			reader.progressive = marker == 0xC2 || marker == 0xCA;
			reader.chanced = marker >= 0xC9;
			reader.exact = marker == 0xC3;
			result = jpeg_frame ( reader, segment, inside );

		} else if ( marker >= 0xC3 && marker <= 0xCF ) {

			result = status::UNSUPPORTED;

		} else if ( marker == 0xDD ) {

			reader.restart = inside >= 2 ? stock::read_be16 ( segment ) : 0;

		} else if ( marker == 0xE0 ) {

			reader.jfif = reader.jfif || ( inside >= 5 && stock::bytes_equal ( segment, "JFIF", 5 ) );

		} else if ( marker == 0xE1 ) {

			if ( inside >= 14 && stock::bytes_equal ( segment, "Exif\0", 6 ) )
				reader.turned = jpeg_turned ( segment + 6, inside - 6 );

		} else if ( marker == 0xE2 ) {

			if ( reader.profile_parts >= 0 )
				inks_gather ( segment, inside, reader.profile, reader.profile_parts );

		} else if ( marker == 0xEE ) {

			if ( inside >= 12 && stock::bytes_equal ( segment, "Adobe", 5 ) )
				reader.adobe = segment [ 11 ];

		} else if ( marker == 0xDA ) {

			reader.at = at;
			result = jpeg_scan ( reader, segment, inside );
			at = reader.at;

		}

		if ( result != status::OK )
			return result;

	}

	if ( !reader.framed )
		return status::BAD_HEADER;

	return reader.scanned ? status::OK : status::TRUNCATED;

}

int32_t image::jpeg_turned ( const uint8_t* at, int32_t length ) {

	if ( length < 14 )
		return 1;

	bool little = at [ 0 ] == 'I';
	uint32_t place = little ? stock::read_le32 ( at + 4 ) : stock::read_be32 ( at + 4 );

	if ( place < 8 || place > static_cast < uint32_t > ( length - 2 ) )
		return 1;

	int32_t count = little ? stock::read_le16 ( at + place ) : stock::read_be16 ( at + place );
	int32_t entry = static_cast < int32_t > ( place ) + 2;

	for ( int32_t i = 0; i < count && entry + 12 <= length; i++, entry += 12 ) {

		int32_t tag = little ? stock::read_le16 ( at + entry ) : stock::read_be16 ( at + entry );
		int32_t value = little ? stock::read_le16 ( at + entry + 8 ) : stock::read_be16 ( at + entry + 8 );

		if ( tag == 0x0112 )
			return value >= 1 && value <= 8 ? value : 1;

	}

	return 1;

}

image::status image::jpeg_tables ( jpeg_reader& reader, const uint8_t* at, int32_t length ) {

	int32_t used = 0;

	while ( used < length ) {

		int32_t precision = at [ used ] >> 4;
		int32_t index = at [ used ] & 15;
		int32_t needed = precision == 0 ? 64 : 128;

		if ( index >= JPEG_TABLES || precision > 1 || used + 1 + needed > length )
			return status::BAD_DATA;

		for ( int32_t k = 0; k < 64; k++ ) {

			uint16_t step = precision == 0 ? at [ used + 1 + k ] : stock::read_be16 ( at + used + 1 + k * 2 );

			if ( step == 0 )
				return status::BAD_DATA;

			reader.tables [ index ] [ jpeg_order [ k ] ] = step;

		}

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

		if ( !jpeg_huffman_build ( table ) )
			return status::BAD_DATA;

		used += 17 + total;

	}

	return used == length ? status::OK : status::BAD_DATA;

}

bool image::jpeg_huffman_build ( jpeg_huffman& table ) {

	int32_t code = 0;
	int32_t index = 0;

	table.present = false;
	stock::bytes_zero ( table.quick_length, sizeof ( table.quick_length ) );

	for ( int32_t length = 1; length <= 16; length++ ) {

		table.first [ length ] = index;
		table.least [ length ] = code;

		for ( int32_t i = 0; i < table.counts [ length ]; i++ ) {

			if ( code >= 1 << length )
				return false;

			for ( int32_t k = 0; length <= JPEG_QUICK_BITS && k < 1 << ( JPEG_QUICK_BITS - length ); k++ ) {

				int32_t slot = ( code << ( JPEG_QUICK_BITS - length ) ) + k;

				table.quick_length [ slot ] = static_cast < uint8_t > ( length );
				table.quick_value [ slot ] = table.values [ index ];

			}

			code++;
			index++;

		}

		table.most [ length ] = table.counts [ length ] > 0 ? code - 1 : -1;
		code <<= 1;

	}

	table.present = true;

	return true;

}

image::status image::jpeg_frame ( jpeg_reader& reader, const uint8_t* at, int32_t length ) {

	if ( length < 6 || reader.framed )
		return status::BAD_HEADER;

	int32_t precision = at [ 0 ];
	int64_t blocks = 0;

	reader.height = stock::read_be16 ( at + 1 );
	reader.width = stock::read_be16 ( at + 3 );
	reader.part_count = at [ 5 ];

	reader.precision = precision;

	if ( ( reader.exact ? precision < 2 || precision > 16 : precision != 8 && precision != 12 ) || reader.height == 0 )
		return status::UNSUPPORTED;

	if ( reader.width == 0 )
		return status::BAD_HEADER;

	if ( !size_allowed ( reader.width, reader.height ) )
		return status::TOO_LARGE;

	if ( ( reader.part_count != 1 && reader.part_count != 3 && reader.part_count != 4 ) || length < 6 + reader.part_count * 3 )
		return status::BAD_HEADER;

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

	int32_t unit = reader.exact ? 1 : 8;

	reader.mcus_wide = ( reader.width + reader.wide_most * unit - 1 ) / ( reader.wide_most * unit );
	reader.mcus_high = ( reader.height + reader.high_most * unit - 1 ) / ( reader.high_most * unit );

	for ( int32_t i = 0; i < reader.part_count; i++ ) {

		jpeg_part& part = reader.parts [ i ];

		part.blocks_wide = reader.mcus_wide * part.wide;
		part.blocks_high = reader.mcus_high * part.high;
		part.stride = part.blocks_wide * unit;
		part.rows = part.blocks_high * unit;
		blocks += static_cast < int64_t > ( part.blocks_wide ) * part.blocks_high;

	}

	if ( blocks * unit * unit > PICTURE_MOST_PIXELS * 4 )
		return status::TOO_LARGE;

	if ( !reader.chanced && blocks > reader.size * ( reader.exact ? 8 : 16 ) )
		return status::TRUNCATED;

	if ( reader.chanced && blocks / 4096 > reader.size )
		return status::TRUNCATED;

	for ( int32_t i = 0; i < reader.part_count; i++ ) {

		jpeg_part& part = reader.parts [ i ];
		int32_t samples = part.stride * part.rows;

		if ( precision > 8 || reader.exact )
			part.deep.fill ( samples, 0 );
		else
			part.plane.fill ( samples, 0 );

		if ( reader.progressive )
			part.coefficients.fill ( samples, 0 );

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

	const uint8_t* rest = at + 1 + count * 2;

	reader.pass = jpeg_pass ( );

	if ( reader.progressive ) {

		reader.pass.first = rest [ 0 ];
		reader.pass.last = rest [ 1 ];
		reader.pass.high = rest [ 2 ] >> 4;
		reader.pass.low = rest [ 2 ] & 15;

		bool direct = reader.pass.first == 0;

		if ( reader.pass.last > 63 || reader.pass.first > reader.pass.last || ( direct && reader.pass.last != 0 ) || ( !direct && count != 1 ) || reader.pass.low > 13 || ( reader.pass.high != 0 && reader.pass.high != reader.pass.low + 1 ) )
			return status::BAD_HEADER;

	}

	if ( reader.exact ) {

		reader.pass.first = rest [ 0 ];
		reader.pass.low = rest [ 2 ] & 15;

		if ( reader.pass.first < 1 || reader.pass.first > 7 || reader.pass.low >= reader.precision )
			return status::BAD_HEADER;

	}

	bool needs_dc = !reader.progressive || ( reader.pass.first == 0 && reader.pass.high == 0 );
	bool needs_ac = !reader.exact && ( !reader.progressive || reader.pass.first > 0 );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t id = at [ 1 + i * 2 ];

		for ( int32_t p = 0; p < reader.part_count; p++ )
			if ( reader.parts [ p ].id == id && !chosen [ i ] )
				chosen [ i ] = &reader.parts [ p ];

		if ( !chosen [ i ] )
			return status::BAD_HEADER;

		for ( int32_t k = 0; k < i; k++ )
			if ( chosen [ k ] == chosen [ i ] )
				return status::BAD_HEADER;

		jpeg_part& part = *chosen [ i ];

		part.dc_table = at [ 2 + i * 2 ] >> 4;
		part.ac_table = at [ 2 + i * 2 ] & 15;
		part.previous = 0;
		part.habit = 0;

		if ( part.dc_table >= JPEG_TABLES || part.ac_table >= JPEG_TABLES || ( !reader.chanced && ( ( needs_dc && !reader.dc [ part.dc_table ].present ) || ( needs_ac && !reader.ac [ part.ac_table ].present ) ) ) )
			return status::BAD_HEADER;

		if ( part.stepped )
			continue;

		if ( !reader.exact && reader.tables [ part.table ] [ 0 ] == 0 )
			return status::BAD_HEADER;

		stock::bytes_copy ( part.steps, reader.tables [ part.table ], sizeof ( part.steps ) );
		part.stepped = true;

	}

	reader.bits = 0;
	reader.bit_count = 0;
	reader.padding = 0;
	reader.ended = false;
	reader.end_run = 0;

	if ( reader.chanced )
		jpeg_chances_start ( reader.chances, reader.data, reader.size, reader.at );

	if ( reader.exact && !jpeg_exact_scan ( reader, chosen, count ) )
		return reader.padding > reader.bit_count ? status::TRUNCATED : status::BAD_DATA;

	int32_t across = reader.mcus_wide;
	int32_t down = reader.exact ? 0 : reader.mcus_high;
	int32_t units = 0;

	if ( count == 1 && !reader.exact ) {

		jpeg_part& part = *chosen [ 0 ];

		across = ( ( reader.width * part.wide + reader.wide_most - 1 ) / reader.wide_most + 7 ) / 8;
		down = ( ( reader.height * part.high + reader.high_most - 1 ) / reader.high_most + 7 ) / 8;

	}

	for ( int32_t y = 0; y < down; y++ ) {

		for ( int32_t x = 0; x < across; x++ ) {

			if ( reader.restart > 0 && units > 0 && units % reader.restart == 0 && !jpeg_restart ( reader ) )
				return status::BAD_DATA;

			units++;

			for ( int32_t i = 0; i < count; i++ ) {

				int32_t wide = count == 1 ? 1 : chosen [ i ]->wide;
				int32_t high = count == 1 ? 1 : chosen [ i ]->high;

				for ( int32_t k = 0; k < wide * high; k++ )
					if ( !jpeg_unit ( reader, *chosen [ i ], x * wide + k % wide, y * high + k / wide ) )
						return reader.chances.short_of || reader.padding > reader.bit_count ? status::TRUNCATED : status::BAD_DATA;

			}

		}

	}

	reader.at = reader.chanced ? reader.chances.at : reader.at;

	while ( reader.at + 1 < reader.size && ( reader.data [ reader.at ] != 0xFF || reader.data [ reader.at + 1 ] == 0x00 || ( reader.data [ reader.at + 1 ] >= 0xD0 && reader.data [ reader.at + 1 ] <= 0xD7 ) ) )
		reader.at++;

	reader.scanned = true;

	return status::OK;

}

void image::jpeg_fill ( jpeg_reader& reader ) {

	while ( reader.bit_count <= 24 ) {

		uint32_t byte = 0;

		if ( !reader.ended && reader.at >= reader.size )
			reader.ended = true;

		if ( !reader.ended ) {

			byte = reader.data [ reader.at ];

			if ( byte != 0xFF ) {

				reader.at++;

			} else if ( reader.at + 1 < reader.size && reader.data [ reader.at + 1 ] == 0x00 ) {

				reader.at += 2;

			} else {

				reader.ended = true;
				byte = 0;

			}

		}

		if ( reader.ended )
			reader.padding += 8;

		reader.bits |= byte << ( 24 - reader.bit_count );
		reader.bit_count += 8;

	}

}

int32_t image::jpeg_bits ( jpeg_reader& reader, int32_t count ) {

	if ( count == 0 )
		return 0;

	if ( reader.bit_count < count )
		jpeg_fill ( reader );

	int32_t value = static_cast < int32_t > ( reader.bits >> ( 32 - count ) );

	reader.bits <<= count;
	reader.bit_count -= count;

	return value;

}

int32_t image::jpeg_extend ( int32_t value, int32_t count ) {

	if ( count == 0 )
		return 0;

	return value < ( 1 << ( count - 1 ) ) ? value - ( 1 << count ) + 1 : value;

}

int32_t image::jpeg_decode ( jpeg_reader& reader, const jpeg_huffman& table ) {

	if ( reader.bit_count < 16 )
		jpeg_fill ( reader );

	uint32_t slot = reader.bits >> ( 32 - JPEG_QUICK_BITS );
	int32_t quick = table.quick_length [ slot ];

	if ( quick > 0 ) {

		reader.bits <<= quick;
		reader.bit_count -= quick;

		return table.quick_value [ slot ];

	}

	for ( int32_t length = JPEG_QUICK_BITS + 1; length <= 16; length++ ) {

		int32_t code = static_cast < int32_t > ( reader.bits >> ( 32 - length ) );

		if ( table.most [ length ] < 0 || code > table.most [ length ] || code < table.least [ length ] )
			continue;

		reader.bits <<= length;
		reader.bit_count -= length;

		return table.values [ table.first [ length ] + code - table.least [ length ] ];

	}

	return -1;

}

bool image::jpeg_unit ( jpeg_reader& reader, jpeg_part& part, int32_t block_x, int32_t block_y ) {

	if ( block_x >= part.blocks_wide || block_y >= part.blocks_high )
		return false;

	int16_t whole [ 64 ] = { };
	int16_t* block = reader.progressive ? part.coefficients.data ( ) + ( static_cast < int64_t > ( block_y ) * part.blocks_wide + block_x ) * 64 : whole;

	if ( reader.chanced ) {

		bool fine = jpeg_unit_chanced ( reader, part, block );

		if ( fine && !reader.progressive )
			jpeg_place ( reader, part, block, block_x, block_y );

		return fine;

	}

	if ( reader.pass.first == 0 && !jpeg_block_dc ( reader, part, block ) )
		return false;

	if ( reader.pass.last > 0 && !( reader.pass.high == 0 ? jpeg_block_ac ( reader, part, block ) : jpeg_block_refine ( reader, part, block ) ) )
		return false;

	if ( !reader.progressive )
		jpeg_place ( reader, part, block, block_x, block_y );

	return reader.padding <= reader.bit_count;

}

bool image::jpeg_unit_chanced ( jpeg_reader& reader, jpeg_part& part, int16_t* out ) {

	const jpeg_pass& pass = reader.pass;
	int32_t step = 0;

	if ( pass.first == 0 && pass.high > 0 && jpeg_chances_sign ( reader.chances ) )
		out [ 0 ] = static_cast < int16_t > ( out [ 0 ] | ( 1 << pass.low ) );

	if ( pass.first == 0 && pass.high == 0 ) {

		if ( !jpeg_chances_dc ( reader.chances, part.dc_table, part.habit, step ) )
			return false;

		part.previous = static_cast < int16_t > ( part.previous + step );
		out [ 0 ] = static_cast < int16_t > ( part.previous * ( 1 << pass.low ) );

	}

	if ( pass.last == 0 )
		return !reader.chances.short_of;

	int32_t first = stock::max ( pass.first, 1 );

	return pass.high == 0 ? jpeg_chances_ac ( reader.chances, part.ac_table, first, pass.last, pass.low, jpeg_order, out ) : jpeg_chances_refine ( reader.chances, part.ac_table, first, pass.last, pass.low, jpeg_order, out );

}

bool image::jpeg_block_dc ( jpeg_reader& reader, jpeg_part& part, int16_t* out ) {

	if ( reader.pass.high != 0 ) {

		if ( jpeg_bits ( reader, 1 ) != 0 )
			out [ 0 ] = static_cast < int16_t > ( out [ 0 ] | ( 1 << reader.pass.low ) );

		return true;

	}

	int32_t size = jpeg_decode ( reader, reader.dc [ part.dc_table ] );

	if ( size < 0 || size > ( reader.precision > 8 ? 15 : 11 ) )
		return false;

	part.previous = static_cast < int16_t > ( part.previous + jpeg_extend ( jpeg_bits ( reader, size ), size ) );
	out [ 0 ] = static_cast < int16_t > ( part.previous * ( 1 << reader.pass.low ) );

	return true;

}

bool image::jpeg_block_ac ( jpeg_reader& reader, jpeg_part& part, int16_t* out ) {

	const jpeg_huffman& table = reader.ac [ part.ac_table ];

	if ( reader.end_run > 0 ) {

		reader.end_run--;

		return true;

	}

	for ( int32_t k = stock::max ( reader.pass.first, 1 ); k <= reader.pass.last; k++ ) {

		int32_t symbol = jpeg_decode ( reader, table );
		int32_t run = symbol >> 4;
		int32_t bits = symbol & 15;

		if ( symbol < 0 )
			return false;

		if ( bits == 0 && run != 15 ) {

			reader.end_run = ( 1 << run ) - 1 + jpeg_bits ( reader, run );

			return true;

		}

		k += run;

		if ( bits == 0 )
			continue;

		if ( k > reader.pass.last )
			return false;

		out [ jpeg_order [ k ] ] = static_cast < int16_t > ( jpeg_extend ( jpeg_bits ( reader, bits ), bits ) * ( 1 << reader.pass.low ) );

	}

	return true;

}

void image::jpeg_refine_one ( jpeg_reader& reader, int16_t& value ) {

	int32_t bit = 1 << reader.pass.low;

	if ( jpeg_bits ( reader, 1 ) == 0 || ( value & bit ) != 0 )
		return;

	value = static_cast < int16_t > ( value > 0 ? value + bit : value - bit );

}

bool image::jpeg_block_refine ( jpeg_reader& reader, jpeg_part& part, int16_t* out ) {

	const jpeg_huffman& table = reader.ac [ part.ac_table ];
	int32_t k = reader.pass.first;

	while ( reader.end_run == 0 && k <= reader.pass.last ) {

		int32_t symbol = jpeg_decode ( reader, table );
		int32_t run = symbol >> 4;
		int32_t bits = symbol & 15;
		int32_t made = 0;

		if ( symbol < 0 || bits > 1 )
			return false;

		if ( bits == 1 )
			made = jpeg_bits ( reader, 1 ) != 0 ? 1 << reader.pass.low : -( 1 << reader.pass.low );

		if ( bits == 0 && run != 15 ) {

			reader.end_run = ( 1 << run ) + jpeg_bits ( reader, run );

			break;

		}

		for ( ; k <= reader.pass.last; k++ ) {

			int16_t& value = out [ jpeg_order [ k ] ];

			if ( value != 0 ) {

				jpeg_refine_one ( reader, value );

				continue;

			}

			if ( run == 0 ) {

				value = static_cast < int16_t > ( made );
				k++;

				break;

			}

			run--;

		}

	}

	if ( reader.end_run == 0 )
		return true;

	for ( ; k <= reader.pass.last; k++ )
		if ( out [ jpeg_order [ k ] ] != 0 )
			jpeg_refine_one ( reader, out [ jpeg_order [ k ] ] );

	reader.end_run--;

	return true;

}

void image::jpeg_inverse_line ( const float* in, int32_t in_step, float* out, int32_t out_step ) {

	const float c1 = 0.98078528f;
	const float c2 = 0.92387953f;
	const float c3 = 0.83146961f;
	const float c4 = 0.70710678f;
	const float c5 = 0.55557023f;
	const float c6 = 0.38268343f;
	const float c7 = 0.19509032f;
	float s1 = in [ in_step ];
	float s2 = in [ in_step * 2 ];
	float s3 = in [ in_step * 3 ];
	float s5 = in [ in_step * 5 ];
	float s6 = in [ in_step * 6 ];
	float s7 = in [ in_step * 7 ];
	float e0 = ( in [ 0 ] + in [ in_step * 4 ] ) * c4;
	float e1 = ( in [ 0 ] - in [ in_step * 4 ] ) * c4;
	float e2 = s2 * c2 + s6 * c6;
	float e3 = s2 * c6 - s6 * c2;
	float even [ 4 ] = { e0 + e2, e1 + e3, e1 - e3, e0 - e2 };
	float odd [ 4 ] = { s1 * c1 + s3 * c3 + s5 * c5 + s7 * c7, s1 * c3 - s3 * c7 - s5 * c1 - s7 * c5, s1 * c5 - s3 * c1 + s5 * c7 + s7 * c3, s1 * c7 - s3 * c5 + s5 * c3 - s7 * c1 };

	for ( int32_t i = 0; i < 4; i++ ) {

		out [ i * out_step ] = even [ i ] + odd [ i ];
		out [ ( 7 - i ) * out_step ] = even [ i ] - odd [ i ];

	}

}

void image::jpeg_inverse ( const int16_t* coefficients, const uint16_t* steps, uint8_t* out, int32_t stride ) {

	float scaled [ 64 ];
	float half [ 64 ];
	float made [ 64 ];
	bool flat = true;

	for ( int32_t i = 1; i < 64 && flat; i++ )
		flat = coefficients [ i ] == 0;

	if ( flat ) {

		float value = static_cast < float > ( coefficients [ 0 ] * steps [ 0 ] ) * 0.125f + 128.5f;
		uint8_t level = static_cast < uint8_t > ( stock::clamp ( value, 0.0f, 255.0f ) );

		for ( int32_t y = 0; y < 8; y++ )
			stock::bytes_fill ( out + y * stride, level, 8 );

		return;

	}

	for ( int32_t i = 0; i < 64; i++ )
		scaled [ i ] = static_cast < float > ( coefficients [ i ] * steps [ i ] );

	for ( int32_t u = 0; u < 8; u++ )
		jpeg_inverse_line ( scaled + u, 8, half + u, 8 );

	for ( int32_t y = 0; y < 8; y++ )
		jpeg_inverse_line ( half + y * 8, 1, made + y * 8, 1 );

	for ( int32_t y = 0; y < 8; y++ )
		for ( int32_t x = 0; x < 8; x++ )
			out [ y * stride + x ] = static_cast < uint8_t > ( stock::clamp ( made [ y * 8 + x ] * 0.25f + 128.5f, 0.0f, 255.0f ) );

}

void image::jpeg_inverse_deep ( const int16_t* coefficients, const uint16_t* steps, uint16_t* out, int32_t stride ) {

	float scaled [ 64 ];
	float half [ 64 ];
	float made [ 64 ];

	for ( int32_t i = 0; i < 64; i++ )
		scaled [ i ] = static_cast < float > ( coefficients [ i ] * steps [ i ] );

	for ( int32_t u = 0; u < 8; u++ )
		jpeg_inverse_line ( scaled + u, 8, half + u, 8 );

	for ( int32_t y = 0; y < 8; y++ )
		jpeg_inverse_line ( half + y * 8, 1, made + y * 8, 1 );

	for ( int32_t y = 0; y < 8; y++ )
		for ( int32_t x = 0; x < 8; x++ )
			out [ y * stride + x ] = static_cast < uint16_t > ( stock::clamp ( made [ y * 8 + x ] * 0.25f + 2048.5f, 0.0f, 4095.0f ) );

}

void image::jpeg_place ( const jpeg_reader& reader, jpeg_part& part, const int16_t* coefficients, int32_t block_x, int32_t block_y ) {

	int64_t at = static_cast < int64_t > ( block_y ) * 8 * part.stride + block_x * 8;

	if ( reader.precision > 8 )
		jpeg_inverse_deep ( coefficients, part.steps, part.deep.data ( ) + at, part.stride );
	else
		jpeg_inverse ( coefficients, part.steps, part.plane.data ( ) + at, part.stride );

}

int32_t image::jpeg_exact_step ( jpeg_reader& reader, jpeg_part& part ) {

	int32_t size = jpeg_decode ( reader, reader.dc [ part.dc_table ] );

	if ( size < 0 || size > 16 )
		return -65536;

	return size == 16 ? 32768 : jpeg_extend ( jpeg_bits ( reader, size ), size );

}

int32_t image::jpeg_exact_guess ( const uint16_t* at, int32_t stride, int32_t x, bool top, int32_t way, int32_t middle ) {

	if ( top )
		return x > 0 ? at [ -1 ] : middle;

	int32_t above = at [ -stride ];

	if ( x == 0 )
		return above;

	int32_t left = at [ -1 ];
	int32_t corner = at [ -stride - 1 ];

	switch ( way ) {

		case 1: return left;
		case 2: return above;
		case 3: return corner;
		case 4: return left + above - corner;
		case 5: return left + ( ( above - corner ) >> 1 );
		case 6: return above + ( ( left - corner ) >> 1 );
		default: return ( left + above ) >> 1;

	}

}

bool image::jpeg_exact_scan ( jpeg_reader& reader, jpeg_part* const* chosen, int32_t count ) {

	int32_t across = reader.mcus_wide;
	int32_t down = reader.mcus_high;
	int32_t middle = 1 << ( reader.precision - reader.pass.low - 1 );
	int32_t units = 0;
	int32_t fresh = 0;

	if ( count == 1 ) {

		across = ( reader.width * chosen [ 0 ]->wide + reader.wide_most - 1 ) / reader.wide_most;
		down = ( reader.height * chosen [ 0 ]->high + reader.high_most - 1 ) / reader.high_most;

	}

	if ( reader.restart % across != 0 )
		return false;

	for ( int32_t y = 0; y < down; y++ ) {

		if ( reader.restart > 0 && units > 0 && units % reader.restart == 0 ) {

			if ( !jpeg_restart ( reader ) )
				return false;

			fresh = y;

		}

		for ( int32_t x = 0; x < across; x++, units++ ) {

			for ( int32_t i = 0; i < count; i++ ) {

				jpeg_part& part = *chosen [ i ];
				int32_t wide = count == 1 ? 1 : part.wide;
				int32_t high = count == 1 ? 1 : part.high;

				for ( int32_t k = 0; k < wide * high; k++ ) {

					int32_t column = x * wide + k % wide;
					int32_t row = y * high + k / wide;
					uint16_t* at = part.deep.data ( ) + static_cast < int64_t > ( row ) * part.stride + column;
					int32_t step = jpeg_exact_step ( reader, part );

					if ( step == -65536 || reader.padding > reader.bit_count )
						return false;

					*at = static_cast < uint16_t > ( jpeg_exact_guess ( at, part.stride, column, row == fresh * high, reader.pass.first, middle ) + step );

				}

			}

		}

	}

	for ( int32_t i = 0; i < count && reader.pass.low > 0; i++ )
		for ( uint16_t& value : chosen [ i ]->deep )
			value = static_cast < uint16_t > ( value << reader.pass.low );

	return true;

}

bool image::jpeg_restart ( jpeg_reader& reader ) {

	reader.bits = 0;
	reader.bit_count = 0;
	reader.padding = 0;
	reader.ended = false;
	reader.end_run = 0;
	reader.at = reader.chanced ? reader.chances.at : reader.at;

	while ( reader.at + 1 < reader.size && !( reader.data [ reader.at ] == 0xFF && reader.data [ reader.at + 1 ] >= 0xD0 && reader.data [ reader.at + 1 ] <= 0xD7 ) ) {

		if ( reader.data [ reader.at ] == 0xFF && reader.data [ reader.at + 1 ] != 0x00 && reader.data [ reader.at + 1 ] != 0xFF )
			return false;

		reader.at++;

	}

	if ( reader.at + 1 >= reader.size )
		return false;

	reader.at += 2;

	for ( int32_t i = 0; i < reader.part_count; i++ ) {

		reader.parts [ i ].previous = 0;
		reader.parts [ i ].habit = 0;

	}

	if ( reader.chanced )
		jpeg_chances_start ( reader.chances, reader.data, reader.size, reader.at );

	return true;

}

void image::jpeg_spread ( const jpeg_reader& reader, const jpeg_part& part, int32_t y, uint8_t* out ) {

	int32_t stride = part.stride;
	int32_t wide = ( reader.width * part.wide + reader.wide_most - 1 ) / reader.wide_most;
	int32_t high = ( reader.height * part.high + reader.high_most - 1 ) / reader.high_most;

	if ( part.wide == reader.wide_most && part.high == reader.high_most ) {

		stock::bytes_copy ( out, part.plane.data ( ) + static_cast < int64_t > ( y ) * stride, reader.width );

		return;

	}

	int32_t down = stock::clamp ( ( 2 * y + 1 ) * part.high * 128 / reader.high_most - 128, 0, ( high - 1 ) * 256 );
	int32_t fy = down & 255;
	const uint8_t* upper = part.plane.data ( ) + static_cast < int64_t > ( down >> 8 ) * stride;
	const uint8_t* lower = fy != 0 ? upper + stride : upper;
	int32_t last = ( wide - 1 ) * 256;

	for ( int32_t x = 0; x < reader.width; x++ ) {

		int32_t along = stock::clamp ( ( 2 * x + 1 ) * part.wide * 128 / reader.wide_most - 128, 0, last );
		int32_t fx = along & 255;
		int32_t left = along >> 8;
		int32_t right = fx != 0 ? left + 1 : left;
		int32_t top = upper [ left ] * ( 256 - fx ) + upper [ right ] * fx;
		int32_t bottom = lower [ left ] * ( 256 - fx ) + lower [ right ] * fx;

		out [ x ] = static_cast < uint8_t > ( ( top * ( 256 - fy ) + bottom * fy + 32768 ) >> 16 );

	}

}

void image::jpeg_spread_deep ( const jpeg_reader& reader, const jpeg_part& part, int32_t y, uint16_t* out ) {

	int32_t wide = ( reader.width * part.wide + reader.wide_most - 1 ) / reader.wide_most;
	int32_t high = ( reader.height * part.high + reader.high_most - 1 ) / reader.high_most;
	int32_t down = stock::clamp ( ( 2 * y + 1 ) * part.high * 128 / reader.high_most - 128, 0, ( high - 1 ) * 256 );
	int64_t fy = down & 255;
	const uint16_t* upper = part.deep.data ( ) + static_cast < int64_t > ( down >> 8 ) * part.stride;
	const uint16_t* lower = fy != 0 ? upper + part.stride : upper;
	int64_t most = ( 1ll << reader.precision ) - 1;

	for ( int32_t x = 0; x < reader.width; x++ ) {

		int32_t along = stock::clamp ( ( 2 * x + 1 ) * part.wide * 128 / reader.wide_most - 128, 0, ( wide - 1 ) * 256 );
		int64_t fx = along & 255;
		int32_t left = along >> 8;
		int32_t right = fx != 0 ? left + 1 : left;
		int64_t sum = ( upper [ left ] * ( 256 - fx ) + upper [ right ] * fx ) * ( 256 - fy ) + ( lower [ left ] * ( 256 - fx ) + lower [ right ] * fx ) * fy;

		out [ x ] = static_cast < uint16_t > ( ( stock::min ( sum, most << 16 ) * 65535 + ( most << 15 ) ) / ( most << 16 ) );

	}

}

void image::jpeg_flatten ( jpeg_reader& reader ) {

	int32_t most = ( 1 << reader.precision ) - 1;

	for ( int32_t i = 0; i < reader.part_count; i++ ) {

		jpeg_part& part = reader.parts [ i ];

		part.plane.resize ( part.deep.count ( ) );

		for ( int32_t k = 0; k < part.deep.count ( ); k++ )
			part.plane [ k ] = static_cast < uint8_t > ( ( stock::min < int32_t > ( part.deep [ k ], most ) * 255 + most / 2 ) / most );

		part.deep = stock::list < uint16_t > ( );

	}

}

bool image::jpeg_luma ( const jpeg_reader& reader ) {

	bool named_rgb = reader.parts [ 0 ].id == 'R' && reader.parts [ 1 ].id == 'G' && reader.parts [ 2 ].id == 'B';

	return reader.part_count == 4 ? reader.adobe == 2 : reader.adobe >= 0 ? reader.adobe != 0 : reader.jfif || ( !named_rgb && !reader.exact );

}

image::status image::jpeg_colors_deep ( const jpeg_reader& reader, picture& into ) {

	if ( !into.create ( reader.width, reader.height, reader.part_count == 1 ? layout::GRAY16 : layout::RGB16 ) )
		return status::NO_MEMORY;

	bool luma = jpeg_luma ( reader );
	stock::list < uint16_t > lines [ 3 ];

	into.srgb = true;

	for ( int32_t i = 0; i < reader.part_count; i++ )
		lines [ i ].resize ( reader.width );

	for ( int32_t y = 0; y < reader.height; y++ ) {

		uint16_t* row = reinterpret_cast < uint16_t* > ( into.row ( y ) );

		for ( int32_t i = 0; i < reader.part_count; i++ )
			jpeg_spread_deep ( reader, reader.parts [ i ], y, lines [ i ].data ( ) );

		for ( int32_t x = 0; x < reader.width; x++ ) {

			if ( reader.part_count == 1 ) {

				row [ x ] = lines [ 0 ] [ x ];

				continue;

			}

			float made [ 3 ] = { static_cast < float > ( lines [ 0 ] [ x ] ), static_cast < float > ( lines [ 1 ] [ x ] ), static_cast < float > ( lines [ 2 ] [ x ] ) };

			if ( luma ) {

				float bright = made [ 0 ];
				float blue = made [ 1 ] - 32768.0f;
				float red = made [ 2 ] - 32768.0f;

				made [ 0 ] = bright + 1.402f * red;
				made [ 1 ] = bright - 0.344136f * blue - 0.714136f * red;
				made [ 2 ] = bright + 1.772f * blue;

			}

			for ( int32_t c = 0; c < 3; c++ )
				row [ x * 3 + c ] = static_cast < uint16_t > ( stock::clamp ( made [ c ] + 0.5f, 0.0f, 65535.0f ) );

		}

	}

	return jpeg_turn ( reader.turned, into ) ? status::OK : status::NO_MEMORY;

}

image::status image::jpeg_colors ( jpeg_reader& reader, picture& into ) {

	for ( int32_t i = 0; i < reader.part_count; i++ ) {

		jpeg_part& part = reader.parts [ i ];

		if ( !part.stepped )
			return status::TRUNCATED;

		for ( int32_t block = 0; reader.progressive && block < part.blocks_wide * part.blocks_high; block++ )
			jpeg_place ( reader, part, part.coefficients.data ( ) + static_cast < int64_t > ( block ) * 64, block % part.blocks_wide, block / part.blocks_wide );

	}

	if ( reader.precision > 8 && reader.part_count < 4 )
		return jpeg_colors_deep ( reader, into );

	if ( reader.precision > 8 || reader.exact )
		jpeg_flatten ( reader );

	if ( !into.create ( reader.width, reader.height, reader.part_count == 1 ? layout::GRAY8 : layout::RGB8 ) )
		return status::NO_MEMORY;

	bool luma = jpeg_luma ( reader );
	stock::list < uint8_t > lines [ JPEG_PARTS_MOST ];

	inks_profile inks;

	into.srgb = true;

	if ( reader.part_count == 4 )
		inks_open ( reader.profile.data ( ), reader.profile.count ( ), inks );

	for ( int32_t i = 0; i < reader.part_count; i++ )
		lines [ i ].resize ( reader.width );

	for ( int32_t y = 0; y < reader.height; y++ ) {

		uint8_t* row = into.row ( y );

		for ( int32_t i = 0; i < reader.part_count; i++ )
			jpeg_spread ( reader, reader.parts [ i ], y, lines [ i ].data ( ) );

		if ( reader.part_count == 1 ) {

			stock::bytes_copy ( row, lines [ 0 ].data ( ), reader.width );

			continue;

		}

		for ( int32_t x = 0; x < reader.width; x++ ) {

			int32_t made [ 3 ] = { lines [ 0 ] [ x ], lines [ 1 ] [ x ], lines [ 2 ] [ x ] };

			if ( luma ) {

				int32_t bright = ( made [ 0 ] << 16 ) + 32768;
				int32_t blue = made [ 1 ] - 128;
				int32_t red = made [ 2 ] - 128;

				made [ 0 ] = stock::clamp ( ( bright + 91881 * red ) >> 16, 0, 255 );
				made [ 1 ] = stock::clamp ( ( bright - 22554 * blue - 46802 * red ) >> 16, 0, 255 );
				made [ 2 ] = stock::clamp ( ( bright + 116130 * blue ) >> 16, 0, 255 );

			}

			int32_t flip = reader.part_count == 4 && reader.adobe < 0 ? 255 : 0;
			int32_t black = reader.part_count == 4 ? lines [ 3 ] [ x ] ^ flip : 255;

			if ( inks.ready ) {

				for ( int32_t c = 0; c < 3; c++ )
					lines [ c ] [ x ] = static_cast < uint8_t > ( 255 - ( made [ c ] ^ flip ) );

				lines [ 3 ] [ x ] = static_cast < uint8_t > ( 255 - black );

				continue;

			}

			for ( int32_t c = 0; c < 3; c++ )
				row [ x * 3 + c ] = static_cast < uint8_t > ( ( ( made [ c ] ^ flip ) * black + 127 ) / 255 );

		}

		const uint8_t* held [ INKS_COUNT ] = { lines [ 0 ].data ( ), lines [ 1 ].data ( ), lines [ 2 ].data ( ), lines [ 3 ].data ( ) };

		if ( inks.ready )
			jpeg_colors_inked ( inks, held, reader.width, row );

	}

	return jpeg_turn ( reader.turned, into ) ? status::OK : status::NO_MEMORY;

}

void image::jpeg_colors_inked ( const inks_profile& profile, const uint8_t* const* lines, int32_t width, uint8_t* row ) {

	for ( int32_t x = 0; x < width; x++ ) {

		float inks [ INKS_COUNT ] = { };
		float linear [ 3 ] = { };
		bool same = x > 0;

		for ( int32_t i = 0; i < INKS_COUNT; i++ ) {

			inks [ i ] = static_cast < float > ( lines [ i ] [ x ] ) / 255.0f;
			same = same && lines [ i ] [ x ] == lines [ i ] [ x - 1 ];

		}

		if ( !same )
			inks_linear ( profile, inks, linear );

		for ( int32_t c = 0; c < 3; c++ )
			row [ x * 3 + c ] = same ? row [ x * 3 + c - 3 ] : srgb8_from_linear ( linear [ c ] );

	}

}

bool image::jpeg_turn ( int32_t turned, picture& into ) {

	if ( turned == 2 )
		flip_columns ( into );

	if ( turned == 4 )
		flip_rows ( into );

	if ( turned != 3 && turned < 5 )
		return true;

	picture made;

	if ( !rotate ( into, turned == 3 ? 2 : turned <= 6 ? -1 : 1, made ) )
		return false;

	if ( turned == 5 || turned == 7 )
		flip_columns ( made );

	into = stock::move ( made );

	return true;

}