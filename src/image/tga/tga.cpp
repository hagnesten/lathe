#include "image/tga/tga.h"
#include "image/convert/convert.h"
#include "image/output/output.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

constinit const char image::tga_signature [ 18 ] = { 'T', 'R', 'U', 'E', 'V', 'I', 'S', 'I', 'O', 'N', '-', 'X', 'F', 'I', 'L', 'E', '.', 0 };

image::status image::tga_read_header ( const uint8_t* data, int64_t size, tga_header& into ) {

	into = tga_header ( );

	if ( size < TGA_HEADER )
		return status::TRUNCATED;

	into.id_length = data [ 0 ];
	into.map_type = data [ 1 ];
	into.kind = data [ 2 ] & 7;
	into.packed = ( data [ 2 ] & TGA_PACKED ) != 0;
	into.map_first = stock::read_le16 ( data + 3 );
	into.map_length = stock::read_le16 ( data + 5 );
	into.map_bits = data [ 7 ];
	into.width = stock::read_le16 ( data + 12 );
	into.height = stock::read_le16 ( data + 14 );
	into.bits = data [ 16 ];
	into.alpha_bits = data [ 17 ] & 15;
	into.right_to_left = ( data [ 17 ] & TGA_RIGHT_TO_LEFT ) != 0;
	into.top_to_bottom = ( data [ 17 ] & TGA_TOP_TO_BOTTOM ) != 0;

	if ( into.map_type > 1 || ( data [ 2 ] & ~( TGA_PACKED | 7 ) ) != 0 || into.kind < TGA_MAPPED || into.kind > TGA_GRAY )
		return status::NOT_THIS_FORMAT;

	if ( ( data [ 17 ] & 0xC0 ) != 0 )
		return status::UNSUPPORTED;

	bool map_fine = into.map_bits == 15 || into.map_bits == 16 || into.map_bits == 24 || into.map_bits == 32;

	if ( into.map_type == 1 && ( !map_fine || into.map_length == 0 ) )
		return status::BAD_HEADER;

	if ( into.kind == TGA_MAPPED && ( into.map_type != 1 || ( into.bits != 8 && into.bits != 16 ) ) )
		return status::BAD_HEADER;

	if ( into.kind == TGA_TRUE_COLOR && into.bits != 15 && into.bits != 16 && into.bits != 24 && into.bits != 32 )
		return status::BAD_HEADER;

	if ( into.kind == TGA_GRAY && into.bits != 8 && into.bits != 16 )
		return status::BAD_HEADER;

	if ( into.width == 0 || into.height == 0 )
		return status::BAD_HEADER;

	if ( !size_allowed ( into.width, into.height ) )
		return status::TOO_LARGE;

	into.map_at = TGA_HEADER + into.id_length;
	into.pixels_at = into.map_at + ( into.map_type == 1 ? static_cast < int64_t > ( into.map_length ) * ( ( into.map_bits + 7 ) / 8 ) : 0 );

	if ( into.pixels_at > size )
		return status::TRUNCATED;

	if ( size >= TGA_HEADER + TGA_FOOTER && stock::bytes_equal ( data + size - 18, tga_signature, 18 ) ) {

		int64_t extension = stock::read_le32 ( data + size - TGA_FOOTER );

		if ( extension >= TGA_HEADER && extension + TGA_EXTENSION <= size - TGA_FOOTER && stock::read_le16 ( data + extension ) >= TGA_EXTENSION )
			into.alpha_kind = data [ extension + 494 ];

	}

	return status::OK;

}

void image::tga_color ( const uint8_t* from, int32_t bits, uint8_t out [ 4 ] ) {

	if ( bits == 15 || bits == 16 ) {

		uint32_t value = stock::read_le16 ( from );

		out [ 0 ] = static_cast < uint8_t > ( ( ( ( value >> 10 ) & 31 ) * 255 + 15 ) / 31 );
		out [ 1 ] = static_cast < uint8_t > ( ( ( ( value >> 5 ) & 31 ) * 255 + 15 ) / 31 );
		out [ 2 ] = static_cast < uint8_t > ( ( ( value & 31 ) * 255 + 15 ) / 31 );
		out [ 3 ] = ( value & 0x8000 ) != 0 ? 255 : 0;

		return;

	}

	out [ 0 ] = from [ 2 ];
	out [ 1 ] = from [ 1 ];
	out [ 2 ] = from [ 0 ];
	out [ 3 ] = bits == 32 ? from [ 3 ] : 255;

}

image::status image::tga_read ( const uint8_t* data, int64_t size, picture& into ) {

	into.reset ( );

	tga_header header;
	status found = tga_read_header ( data, size, header );

	if ( found != status::OK )
		return found;

	bool gray = header.kind == TGA_GRAY;
	bool mapped = header.kind == TGA_MAPPED;
	int32_t step = ( header.bits + 7 ) / 8;
	int32_t entry = ( header.map_bits + 7 ) / 8;
	int64_t total = static_cast < int64_t > ( header.width ) * header.height;
	int64_t at = header.pixels_at;
	picture work;

	if ( !header.packed && total * step > size - at )
		return status::TRUNCATED;

	if ( !work.create ( header.width, header.height, layout::RGBA8 ) )
		return status::NO_MEMORY;

	int64_t done = 0;
	int32_t left = 0;
	bool repeat = false;
	uint8_t pixel [ 4 ] = { 0, 0, 0, 0 };

	while ( done < total ) {

		const uint8_t* from = nullptr;

		if ( header.packed ) {

			if ( left == 0 ) {

				if ( at >= size )
					return status::TRUNCATED;

				repeat = ( data [ at ] & 0x80 ) != 0;
				left = ( data [ at ] & 0x7F ) + 1;
				at++;

				if ( left > total - done )
					return status::BAD_DATA;

				if ( repeat ) {

					if ( at + step > size )
						return status::TRUNCATED;

					from = data + at;
					at += step;

				}

			}

			if ( !repeat ) {

				if ( at + step > size )
					return status::TRUNCATED;

				from = data + at;
				at += step;

			}

			left--;

		} else {

			from = data + at;
			at += step;

		}

		if ( from ) {

			if ( mapped ) {

				int32_t index = ( step == 1 ? from [ 0 ] : stock::read_le16 ( from ) ) - header.map_first;

				if ( index < 0 || index >= header.map_length )
					return status::BAD_DATA;

				tga_color ( data + header.map_at + static_cast < int64_t > ( index ) * entry, header.map_bits, pixel );

			} else if ( gray ) {

				pixel [ 0 ] = from [ 0 ];
				pixel [ 1 ] = from [ 0 ];
				pixel [ 2 ] = from [ 0 ];
				pixel [ 3 ] = step == 2 ? from [ 1 ] : 255;

			} else {

				tga_color ( from, header.bits, pixel );

			}

		}

		int32_t file_row = static_cast < int32_t > ( done / header.width );
		int32_t file_column = static_cast < int32_t > ( done % header.width );
		int32_t y = header.top_to_bottom ? file_row : header.height - 1 - file_row;
		int32_t x = header.right_to_left ? header.width - 1 - file_column : file_column;

		stock::bytes_copy ( work.row ( y ) + x * 4, pixel, 4 );
		done++;

	}

	int32_t source_bits = mapped ? header.map_bits : header.bits;
	bool carried = gray ? header.bits == 16 : source_bits == 32 || source_bits == 16;
	bool alpha = carried && ( header.alpha_bits > 0 || source_bits == 32 );

	if ( header.alpha_kind >= 0 && header.alpha_kind <= 2 )
		alpha = false;
	else if ( header.alpha_kind == TGA_ALPHA_USEFUL || header.alpha_kind == TGA_ALPHA_PREMULTIPLIED )
		alpha = carried;
	else if ( alpha )
		alpha = !alpha_all_zero ( work );

	layout wanted = gray ? ( alpha ? layout::GRAY_ALPHA8 : layout::GRAY8 ) : ( alpha ? layout::RGBA8 : layout::RGB8 );

	if ( wanted == layout::RGBA8 ) {

		into = stock::move ( work );
		into.premultiplied = header.alpha_kind == TGA_ALPHA_PREMULTIPLIED;

		return status::OK;

	}

	if ( !alpha )
		alpha_fill_opaque ( work );

	if ( !into.create ( work.width, work.height, wanted ) )
		return status::NO_MEMORY;

	into.premultiplied = alpha && header.alpha_kind == TGA_ALPHA_PREMULTIPLIED;

	for ( int32_t y = 0; y < work.height; y++ )
		convert_row_bytes ( work.row ( y ), 4, into.row ( y ), into.channels ( ), work.width );

	return status::OK;

}

int32_t image::tga_run_length ( const uint8_t* line, int32_t count, int32_t step ) {

	int32_t run = 1;

	while ( run < count && run < 128 && stock::bytes_equal ( line, line + run * step, step ) )
		run++;

	return run;

}

bool image::tga_write ( const picture& from, stock::list < uint8_t >& into, bool packed ) {

	into.clear ( );

	bool alpha = layout_has_alpha ( from.form );
	picture ready;

	if ( !convert_for_file ( from, alpha ? layout::RGBA8 : layout::RGB8, ready ) )
		return false;

	if ( ready.width > 65535 || ready.height > 65535 )
		return false;

	int32_t step = alpha ? 4 : 3;
	int64_t most = TGA_HEADER + static_cast < int64_t > ( ready.width ) * ready.height * ( step + 1 ) + TGA_EXTENSION + TGA_FOOTER;

	if ( most > 0x7FFFFFFF )
		return false;

	put8 ( into, 0 );
	put8 ( into, 0 );
	put8 ( into, TGA_TRUE_COLOR | ( packed ? TGA_PACKED : 0 ) );
	put_zeros ( into, 5 );
	put_le16 ( into, 0 );
	put_le16 ( into, 0 );
	put_le16 ( into, static_cast < uint32_t > ( ready.width ) );
	put_le16 ( into, static_cast < uint32_t > ( ready.height ) );
	put8 ( into, alpha ? 32 : 24 );
	put8 ( into, alpha ? 8 : 0 );

	uint8_t* swapped = static_cast < uint8_t* > ( stock::allocate ( ready.row_bytes ( ), stock::memory_tag::ASSETS ) );

	if ( !swapped )
		return false;

	for ( int32_t y = ready.height - 1; y >= 0; y-- ) {

		const uint8_t* line = ready.row ( y );

		for ( int32_t x = 0; x < ready.width; x++ ) {

			swapped [ x * step ] = line [ x * step + 2 ];
			swapped [ x * step + 1 ] = line [ x * step + 1 ];
			swapped [ x * step + 2 ] = line [ x * step ];

			if ( alpha )
				swapped [ x * step + 3 ] = line [ x * step + 3 ];

		}

		if ( !packed ) {

			put_bytes ( into, swapped, static_cast < int32_t > ( ready.row_bytes ( ) ) );

			continue;

		}

		int32_t x = 0;

		while ( x < ready.width ) {

			int32_t run = tga_run_length ( swapped + x * step, ready.width - x, step );

			if ( run >= 2 ) {

				put8 ( into, 0x80 | ( run - 1 ) );
				put_bytes ( into, swapped + x * step, step );
				x += run;

				continue;

			}

			int32_t count = 1;

			while ( x + count < ready.width && count < 128 && tga_run_length ( swapped + ( x + count ) * step, ready.width - x - count, step ) < 2 )
				count++;

			put8 ( into, count - 1 );
			put_bytes ( into, swapped + x * step, count * step );
			x += count;

		}

	}

	stock::release ( swapped );

	uint32_t extension = 0;

	if ( alpha ) {

		extension = static_cast < uint32_t > ( into.count ( ) );
		put_le16 ( into, TGA_EXTENSION );
		put_zeros ( into, TGA_EXTENSION - 3 );
		put8 ( into, TGA_ALPHA_USEFUL );

	}

	put_le32 ( into, extension );
	put_le32 ( into, 0 );
	put_bytes ( into, tga_signature, 18 );

	return true;

}