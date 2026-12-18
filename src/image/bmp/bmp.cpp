#include "image/bmp/bmp.h"
#include "image/convert/convert.h"
#include "image/output/output.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

bool image::bmp_is ( const uint8_t* data, int64_t size ) {

	return size >= 2 && data [ 0 ] == 'B' && data [ 1 ] == 'M';

}

bool image::bmp_channel_make ( uint32_t mask, bmp_channel& into ) {

	into.mask = mask;
	into.shift = 0;
	into.bits = 0;

	if ( mask == 0 )
		return true;

	while ( ( ( mask >> into.shift ) & 1 ) == 0 )
		into.shift++;

	uint32_t rest = mask >> into.shift;

	while ( into.bits < 32 - into.shift && ( ( rest >> into.bits ) & 1 ) != 0 )
		into.bits++;

	return into.bits + into.shift == 32 || ( rest >> into.bits ) == 0;

}

uint8_t image::bmp_channel_take ( uint32_t value, const bmp_channel& from ) {

	if ( from.bits == 0 )
		return 0;

	uint64_t most = ( 1ull << from.bits ) - 1;
	uint64_t part = ( value & from.mask ) >> from.shift;

	return static_cast < uint8_t > ( ( part * 255 + most / 2 ) / most );

}

image::status image::bmp_read_header ( const uint8_t* data, int64_t size, bmp_header& into ) {

	into = bmp_header ( );

	if ( !bmp_is ( data, size ) )
		return status::NOT_THIS_FORMAT;

	if ( size < BMP_FILE_HEADER + 4 )
		return status::TRUNCATED;

	int64_t pixels_at = stock::read_le32 ( data + 10 );
	uint32_t info = stock::read_le32 ( data + 14 );
	bool core = info == BMP_CORE_HEADER;
	bool os2 = info == 16 || info == 64;

	if ( !core && !os2 && info != 40 && info != 52 && info != 56 && info != 108 && info != 124 )
		return status::BAD_HEADER;

	if ( size < BMP_FILE_HEADER + static_cast < int64_t > ( info ) )
		return status::TRUNCATED;

	const uint8_t* at = data + BMP_FILE_HEADER;
	int64_t width = 0;
	int64_t height = 0;
	uint32_t planes = 0;
	uint32_t compression = BMP_RGB;
	uint32_t used = 0;

	if ( core ) {

		width = stock::read_le16 ( at + 4 );
		height = stock::read_le16 ( at + 6 );
		planes = stock::read_le16 ( at + 8 );
		into.bits = stock::read_le16 ( at + 10 );
		into.palette_entry = 3;

	} else {

		width = static_cast < int32_t > ( stock::read_le32 ( at + 4 ) );
		height = static_cast < int32_t > ( stock::read_le32 ( at + 8 ) );
		planes = stock::read_le16 ( at + 12 );
		into.bits = stock::read_le16 ( at + 14 );
		compression = info >= 20 ? stock::read_le32 ( at + 16 ) : BMP_RGB;
		used = info >= 36 ? stock::read_le32 ( at + 32 ) : 0;

	}

	if ( planes != 1 || width <= 0 || height == 0 )
		return status::BAD_HEADER;

	into.top_down = height < 0;
	height = height < 0 ? -height : height;

	int32_t bits = into.bits;

	if ( bits != 1 && bits != 2 && bits != 4 && bits != 8 && bits != 16 && bits != 24 && bits != 32 )
		return bits == 64 || bits == 0 ? status::UNSUPPORTED : status::BAD_HEADER;

	if ( os2 && ( compression == 3 || compression == 4 ) )
		return status::UNSUPPORTED;

	if ( compression == BMP_JPEG || compression == BMP_PNG )
		return status::UNSUPPORTED;

	bool fields = compression == BMP_BITFIELDS || compression == BMP_ALPHA_BITFIELDS;

	if ( compression > BMP_ALPHA_BITFIELDS )
		return status::BAD_HEADER;

	if ( ( compression == BMP_RLE8 && bits != 8 ) || ( compression == BMP_RLE4 && bits != 4 ) || ( fields && bits != 16 && bits != 32 ) )
		return status::BAD_HEADER;

	if ( width > PICTURE_MOST_SIDE || height > PICTURE_MOST_SIDE || !size_allowed ( static_cast < int32_t > ( width ), static_cast < int32_t > ( height ) ) )
		return status::TOO_LARGE;

	into.width = static_cast < int32_t > ( width );
	into.height = static_cast < int32_t > ( height );
	into.compression = compression;

	int64_t table_at = BMP_FILE_HEADER + static_cast < int64_t > ( info );
	uint32_t masks [ 4 ] = { 0, 0, 0, 0 };

	if ( fields ) {

		int32_t count = compression == BMP_ALPHA_BITFIELDS ? 4 : 3;

		if ( info >= 52 ) {

			for ( int32_t i = 0; i < 3; i++ )
				masks [ i ] = stock::read_le32 ( at + 40 + i * 4 );

			if ( info >= 56 )
				masks [ 3 ] = stock::read_le32 ( at + 52 );

		} else {

			if ( size < table_at + count * 4 )
				return status::TRUNCATED;

			for ( int32_t i = 0; i < count; i++ )
				masks [ i ] = stock::read_le32 ( data + table_at + i * 4 );

			table_at += count * 4;

		}

		into.alpha_mask = masks [ 3 ] != 0;

	} else if ( bits == 16 ) {

		masks [ 0 ] = 0x7C00;
		masks [ 1 ] = 0x03E0;
		masks [ 2 ] = 0x001F;

	} else if ( bits == 32 ) {

		masks [ 0 ] = 0x00FF0000;
		masks [ 1 ] = 0x0000FF00;
		masks [ 2 ] = 0x000000FF;
		masks [ 3 ] = 0xFF000000;
		into.alpha_guess = true;

	}

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( bits < 32 && ( masks [ i ] >> bits ) != 0 )
			return status::BAD_HEADER;

		if ( !bmp_channel_make ( masks [ i ], into.channels [ i ] ) )
			return status::BAD_HEADER;

	}

	if ( bits <= 8 ) {

		int32_t most = 1 << bits;

		into.palette_count = used == 0 || used > static_cast < uint32_t > ( most ) ? most : static_cast < int32_t > ( used );

		if ( used == 0 && pixels_at >= table_at && ( pixels_at - table_at ) / into.palette_entry < most )
			into.palette_count = static_cast < int32_t > ( ( pixels_at - table_at ) / into.palette_entry );

	}

	into.palette_at = table_at;

	int64_t table_end = table_at + static_cast < int64_t > ( into.palette_count ) * into.palette_entry;

	if ( table_end > size )
		return status::TRUNCATED;

	if ( pixels_at < table_end || pixels_at >= size )
		return pixels_at >= size ? status::TRUNCATED : status::BAD_HEADER;

	into.pixels_at = pixels_at;

	return status::OK;

}

image::status image::bmp_read_plain ( const uint8_t* data, int64_t size, const bmp_header& header, const uint8_t* palette, picture& into ) {

	int32_t bits = header.bits;
	int64_t stride = ( ( static_cast < int64_t > ( header.width ) * bits + 31 ) / 32 ) * 4;

	if ( stride * header.height > size - header.pixels_at )
		return status::TRUNCATED;

	for ( int32_t file_row = 0; file_row < header.height; file_row++ ) {

		const uint8_t* line = data + header.pixels_at + stride * file_row;
		uint8_t* out = into.row ( header.top_down ? file_row : header.height - 1 - file_row );

		for ( int32_t x = 0; x < header.width; x++ ) {

			uint8_t* pixel = out + x * 4;

			if ( bits <= 8 ) {

				int64_t spot = static_cast < int64_t > ( x ) * bits;
				int32_t index = ( line [ spot / 8 ] >> ( 8 - bits - spot % 8 ) ) & ( ( 1 << bits ) - 1 );

				stock::bytes_copy ( pixel, palette + index * 4, 4 );

			} else if ( bits == 24 ) {

				const uint8_t* from = line + x * 3;

				pixel [ 0 ] = from [ 2 ];
				pixel [ 1 ] = from [ 1 ];
				pixel [ 2 ] = from [ 0 ];
				pixel [ 3 ] = 255;

			} else {

				uint32_t value = bits == 16 ? stock::read_le16 ( line + x * 2 ) : stock::read_le32 ( line + x * 4 );

				pixel [ 0 ] = bmp_channel_take ( value, header.channels [ 0 ] );
				pixel [ 1 ] = bmp_channel_take ( value, header.channels [ 1 ] );
				pixel [ 2 ] = bmp_channel_take ( value, header.channels [ 2 ] );
				pixel [ 3 ] = header.channels [ 3 ].bits > 0 ? bmp_channel_take ( value, header.channels [ 3 ] ) : 255;

			}

		}

	}

	return status::OK;

}

image::status image::bmp_read_packed ( const uint8_t* data, int64_t size, const bmp_header& header, const uint8_t* palette, picture& into ) {

	bool nibbles = header.compression == BMP_RLE4;
	int64_t at = header.pixels_at;
	int32_t x = 0;
	int32_t y = 0;

	while ( true ) {

		if ( at + 2 > size )
			return y >= header.height ? status::OK : status::TRUNCATED;

		int32_t first = data [ at ];
		int32_t second = data [ at + 1 ];

		at += 2;

		if ( first > 0 || second >= 3 ) {

			bool run = first > 0;
			int32_t count = run ? first : second;
			int64_t taken = nibbles ? ( count + 1 ) / 2 : count;

			if ( y >= header.height )
				return status::BAD_DATA;

			if ( !run && at + taken > size )
				return status::TRUNCATED;

			uint8_t* out = into.row ( header.top_down ? y : header.height - 1 - y );

			for ( int32_t i = 0; i < count; i++, x++ ) {

				int32_t index = 0;

				if ( run )
					index = nibbles ? ( i % 2 == 0 ? second >> 4 : second & 15 ) : second;
				else
					index = nibbles ? ( i % 2 == 0 ? data [ at + i / 2 ] >> 4 : data [ at + i / 2 ] & 15 ) : data [ at + i ];

				if ( x < header.width )
					stock::bytes_copy ( out + x * 4, palette + index * 4, 4 );

			}

			if ( !run )
				at += taken + ( taken & 1 );

			continue;

		}

		if ( second == 0 ) {

			x = 0;
			y++;

		} else if ( second == 1 ) {

			return status::OK;

		} else {

			if ( at + 2 > size )
				return status::TRUNCATED;

			x += data [ at ];
			y += data [ at + 1 ];
			at += 2;

		}

	}

}

image::status image::bmp_read ( const uint8_t* data, int64_t size, picture& into ) {

	into.reset ( );

	bmp_header header;
	status found = bmp_read_header ( data, size, header );

	if ( found != status::OK )
		return found;

	uint8_t palette [ 1024 ];
	bool gray = header.bits <= 8;

	stock::bytes_fill ( palette, 0, 1024 );

	for ( int32_t i = 0; i < 256; i++ )
		palette [ i * 4 + 3 ] = 255;

	for ( int32_t i = 0; i < header.palette_count; i++ ) {

		const uint8_t* entry = data + header.palette_at + static_cast < int64_t > ( i ) * header.palette_entry;

		palette [ i * 4 ] = entry [ 2 ];
		palette [ i * 4 + 1 ] = entry [ 1 ];
		palette [ i * 4 + 2 ] = entry [ 0 ];
		gray = gray && entry [ 0 ] == entry [ 1 ] && entry [ 1 ] == entry [ 2 ];

	}

	picture work;

	if ( !work.create ( header.width, header.height, layout::RGBA8 ) )
		return status::NO_MEMORY;

	bool packed = header.compression == BMP_RLE8 || header.compression == BMP_RLE4;

	found = packed ? bmp_read_packed ( data, size, header, palette, work ) : bmp_read_plain ( data, size, header, palette, work );

	if ( found != status::OK )
		return found;

	bool alpha = header.alpha_mask || packed;

	if ( header.alpha_guess )
		alpha = !alpha_all_zero ( work );

	if ( alpha && packed )
		alpha = !alpha_all_opaque ( work );

	if ( !alpha )
		alpha_fill_opaque ( work );

	layout wanted = gray ? ( alpha ? layout::GRAY_ALPHA8 : layout::GRAY8 ) : ( alpha ? layout::RGBA8 : layout::RGB8 );

	if ( wanted == layout::RGBA8 ) {

		into = stock::move ( work );

		return status::OK;

	}

	if ( !into.create ( work.width, work.height, wanted ) )
		return status::NO_MEMORY;

	for ( int32_t y = 0; y < work.height; y++ )
		convert_row_bytes ( work.row ( y ), 4, into.row ( y ), into.channels ( ), work.width );

	return status::OK;

}

bool image::bmp_write ( const picture& from, stock::list < uint8_t >& into ) {

	into.clear ( );

	bool alpha = layout_has_alpha ( from.form );
	picture ready;

	if ( !convert_for_file ( from, alpha ? layout::RGBA8 : layout::RGB8, ready ) )
		return false;

	int32_t step = alpha ? 4 : 3;
	int64_t stride = ( ( static_cast < int64_t > ( ready.width ) * step + 3 ) / 4 ) * 4;
	int64_t header = BMP_FILE_HEADER + ( alpha ? BMP_V4_HEADER : BMP_INFO_HEADER );
	int64_t total = header + stride * ready.height;

	if ( total > 0x7FFFFFFF )
		return false;

	into.reserve ( static_cast < int32_t > ( total ) );
	put8 ( into, 'B' );
	put8 ( into, 'M' );
	put_le32 ( into, static_cast < uint32_t > ( total ) );
	put_le32 ( into, 0 );
	put_le32 ( into, static_cast < uint32_t > ( header ) );
	put_le32 ( into, alpha ? BMP_V4_HEADER : BMP_INFO_HEADER );
	put_le32 ( into, static_cast < uint32_t > ( ready.width ) );
	put_le32 ( into, static_cast < uint32_t > ( ready.height ) );
	put_le16 ( into, 1 );
	put_le16 ( into, alpha ? 32 : 24 );
	put_le32 ( into, alpha ? BMP_BITFIELDS : BMP_RGB );
	put_le32 ( into, static_cast < uint32_t > ( stride * ready.height ) );
	put_le32 ( into, BMP_PIXELS_PER_METER );
	put_le32 ( into, BMP_PIXELS_PER_METER );
	put_le32 ( into, 0 );
	put_le32 ( into, 0 );

	if ( alpha ) {

		put_le32 ( into, 0x00FF0000 );
		put_le32 ( into, 0x0000FF00 );
		put_le32 ( into, 0x000000FF );
		put_le32 ( into, 0xFF000000 );
		put_le32 ( into, BMP_SRGB_SPACE );
		put_zeros ( into, 48 );

	}

	for ( int32_t y = ready.height - 1; y >= 0; y-- ) {

		const uint8_t* line = ready.row ( y );
		int32_t start = into.count ( );

		into.resize ( start + static_cast < int32_t > ( stride ) );

		uint8_t* out = into.data ( ) + start;

		stock::bytes_fill ( out, 0, stride );

		for ( int32_t x = 0; x < ready.width; x++ ) {

			out [ x * step ] = line [ x * step + 2 ];
			out [ x * step + 1 ] = line [ x * step + 1 ];
			out [ x * step + 2 ] = line [ x * step ];

			if ( alpha )
				out [ x * step + 3 ] = line [ x * step + 3 ];

		}

	}

	return true;

}