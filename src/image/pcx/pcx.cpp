#include "image/pcx/pcx.h"
#include "stock/essentials/endian/endian.h"

bool image::pcx_is ( const uint8_t* bytes, int64_t size ) {

	if ( !bytes || size < PCX_HEAD || bytes [ 0 ] != 10 || bytes [ 1 ] > 5 || bytes [ 1 ] == 1 || bytes [ 2 ] > 1 || bytes [ 64 ] != 0 )
		return false;

	int32_t bits = bytes [ 3 ];

	return bits == 1 || bits == 2 || bits == 4 || bits == 8;

}

image::status image::pcx_read ( const uint8_t* bytes, int64_t size, picture& into ) {

	into.reset ( );

	if ( !pcx_is ( bytes, size ) )
		return status::NOT_THIS_FORMAT;

	int32_t bits = bytes [ 3 ];
	int32_t planes = bytes [ 65 ];
	int32_t width = stock::read_le16 ( bytes + 8 ) - stock::read_le16 ( bytes + 4 ) + 1;
	int32_t height = stock::read_le16 ( bytes + 10 ) - stock::read_le16 ( bytes + 6 ) + 1;
	int32_t line = stock::read_le16 ( bytes + 66 );
	bool real = bits == 8 && planes >= 3;
	const uint8_t* colors = bytes + 16;
	int64_t end = size;
	stock::list < uint8_t > lines;
	picture work;

	if ( width <= 0 || height <= 0 || planes == 0 )
		return status::BAD_HEADER;

	if ( !size_allowed ( width, height ) )
		return status::TOO_LARGE;

	if ( planes > 4 || ( bits == 8 && planes == 2 ) || ( bits != 8 && bits * planes > 4 ) )
		return status::UNSUPPORTED;

	if ( line * 8 < width * bits )
		return status::BAD_HEADER;

	if ( bits == 8 && planes == 1 ) {

		if ( size < PCX_HEAD + PCX_COLORS_TAIL || bytes [ size - PCX_COLORS_TAIL ] != PCX_COLORS_MARK )
			return status::TRUNCATED;

		end = size - PCX_COLORS_TAIL;
		colors = bytes + end + 1;

	}

	int64_t wanted = static_cast < int64_t > ( line ) * planes * height;

	if ( wanted > PICTURE_MOST_PIXELS * 4 - 1 )
		return status::TOO_LARGE;

	if ( bytes [ 2 ] == 0 && wanted <= end - PCX_HEAD )
		lines.add ( bytes + PCX_HEAD, static_cast < int32_t > ( wanted ) );
	else if ( bytes [ 2 ] == 0 || !pcx_unpack ( bytes + PCX_HEAD, end - PCX_HEAD, wanted, lines ) )
		return status::TRUNCATED;

	if ( !work.create ( width, height, planes == 4 && real ? layout::RGBA8 : layout::RGB8 ) )
		return status::NO_MEMORY;

	for ( int32_t y = 0; y < height; y++ ) {

		const uint8_t* row = lines.data ( ) + static_cast < int64_t > ( y ) * line * planes;
		uint8_t* out = work.row ( y );

		for ( int32_t x = 0; x < width; x++ ) {

			int32_t index = 0;

			for ( int32_t p = 0; p < planes; p++ ) {

				int32_t value = row [ p * line + x * bits / 8 ] >> ( 8 - bits - x * bits % 8 ) & ( ( 1 << bits ) - 1 );

				if ( real )
					*out++ = static_cast < uint8_t > ( value );
				else
					index |= value << ( p * bits );

			}

			for ( int32_t k = 0; !real && k < 3; k++ )
				*out++ = bits * planes == 1 ? static_cast < uint8_t > ( index * 255 ) : colors [ index * 3 + k ];

		}

	}

	into = stock::move ( work );

	return status::OK;

}

bool image::pcx_unpack ( const uint8_t* from, int64_t size, int64_t wanted, stock::list < uint8_t >& out ) {

	int64_t at = 0;

	while ( out.count ( ) < wanted ) {

		if ( at >= size )
			return false;

		uint8_t value = from [ at++ ];
		int32_t times = 1;

		if ( ( value & PCX_RUN ) == PCX_RUN ) {

			if ( at >= size )
				return false;

			times = value & 63;
			value = from [ at++ ];

		}

		for ( int32_t i = 0; i < times && out.count ( ) < wanted; i++ )
			out.push ( value );

	}

	return true;

}