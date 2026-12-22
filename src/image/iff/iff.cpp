#include "image/iff/iff.h"
#include "image/runs/runs.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

bool image::iff_named ( const uint8_t* at, const char* letters ) {

	return stock::bytes_equal ( at, letters, 4 );

}

bool image::iff_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= IFF_HEAD && iff_named ( bytes, "FORM" ) && ( iff_named ( bytes + 8, "ILBM" ) || iff_named ( bytes + 8, "PBM " ) );

}

image::status image::iff_chunks ( const uint8_t* bytes, int64_t size, iff_file& out ) {

	int64_t end = stock::min ( size, stock::read_be32 ( bytes + 4 ) + 8ll );
	int64_t at = IFF_HEAD;

	out.chunky = iff_named ( bytes + 8, "PBM " );

	while ( end - at >= 8 && !out.body ) {

		const uint8_t* head = bytes + at;
		int64_t length = stock::read_be32 ( head + 4 );

		at += 8;

		if ( length > end - at )
			return status::TRUNCATED;

		const uint8_t* data = bytes + at;

		if ( iff_named ( head, "BMHD" ) ) {

			if ( length < 20 )
				return status::BAD_HEADER;

			out.width = stock::read_be16 ( data );
			out.height = stock::read_be16 ( data + 2 );
			out.planes = data [ 8 ];
			out.mask = data [ 9 ];
			out.packing = data [ 10 ];
			out.clear = stock::read_be16 ( data + 12 );

		} else if ( iff_named ( head, "CMAP" ) ) {

			out.colors = data;
			out.colors_count = static_cast < int32_t > ( stock::min < int64_t > ( length / 3, 256 ) );

		} else if ( iff_named ( head, "CAMG" ) && length >= 4 ) {

			out.mode = stock::read_be32 ( data );

		} else if ( iff_named ( head, "BODY" ) ) {

			out.body = data;
			out.body_size = length;

		}

		at += length + ( length & 1 );

	}

	return out.body ? status::OK : status::TRUNCATED;

}

void image::iff_color ( const iff_file& file, uint32_t value, uint8_t held [ 3 ] ) {

	bool deep = file.planes >= 24;
	bool holds = !file.chunky && ( file.mode & IFF_HOLDS ) != 0 && ( file.planes == 6 || file.planes == 8 );
	bool halves = !file.chunky && !holds && ( file.mode & IFF_HALVES ) != 0 && file.planes == 6;
	int32_t low = file.planes - 2;

	if ( deep ) {

		for ( int32_t k = 0; k < 3; k++ )
			held [ k ] = static_cast < uint8_t > ( value >> ( k * 8 ) );

		return;

	}

	if ( holds && value >> low != 0 ) {

		const int32_t places [ 4 ] = { 0, 2, 0, 1 };
		uint32_t part = value & ( ( 1u << low ) - 1 );

		held [ places [ value >> low ] ] = static_cast < uint8_t > ( low == 4 ? part * 17 : part << 2 | part >> 4 );

		return;

	}

	int32_t index = static_cast < int32_t > ( halves ? value & 31 : value );
	bool half = halves && value > 31;

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t level = file.colors ? ( index < file.colors_count ? file.colors [ index * 3 + k ] : 0 ) : static_cast < int32_t > ( value * 255 / ( ( 1u << file.planes ) - 1 ) );

		held [ k ] = static_cast < uint8_t > ( half ? level / 2 : level );

	}

}

image::status image::iff_read ( const uint8_t* bytes, int64_t size, picture& into ) {

	iff_file file;
	picture work;
	stock::list < uint8_t > line;

	into.reset ( );

	if ( !iff_is ( bytes, size ) )
		return status::NOT_THIS_FORMAT;

	status fine = iff_chunks ( bytes, size, file );

	if ( fine != status::OK )
		return fine;

	if ( file.width <= 0 || file.height <= 0 || file.planes == 0 )
		return status::BAD_HEADER;

	if ( !size_allowed ( file.width, file.height ) )
		return status::TOO_LARGE;

	if ( ( file.planes > 8 && file.planes != 24 && file.planes != 32 ) || ( file.chunky && file.planes != 8 ) || file.packing > 1 || file.mask > IFF_MASK_LASSO )
		return status::UNSUPPORTED;

	bool cut = file.mask == IFF_MASK_PLANE && !file.chunky;
	bool keyed = file.mask == IFF_MASK_COLOR && file.planes <= 8;
	int32_t planes = file.planes + ( cut ? 1 : 0 );
	int64_t plane = file.chunky ? file.width + ( file.width & 1 ) : ( file.width + 15 ) / 16 * 2;
	int64_t wanted = file.chunky ? plane : plane * planes;
	int64_t at = 0;

	if ( !work.create ( file.width, file.height, cut || keyed || file.planes == 32 ? layout::RGBA8 : layout::RGB8 ) )
		return status::NO_MEMORY;

	for ( int32_t y = 0; y < file.height; y++ ) {

		uint8_t held [ 3 ] = { };
		uint8_t* out = work.row ( y );

		line.clear ( );

		if ( file.packing == 1 ) {

			for ( int64_t p = 0; p < wanted / plane; p++ ) {

				int64_t used = 0;

				if ( !runs_unpack ( file.body + at, file.body_size - at, plane, line, used ) )
					return status::BAD_DATA;

				at += used;

			}

		} else {

			if ( wanted > file.body_size - at )
				return status::TRUNCATED;

			line.add ( file.body + at, static_cast < int32_t > ( wanted ) );
			at += wanted;

		}

		if ( file.colors_count > 0 )
			stock::bytes_copy ( held, file.colors, 3 );

		for ( int32_t x = 0; x < file.width; x++ ) {

			uint32_t value = 0;
			bool shown = true;

			if ( file.chunky ) {

				value = line [ x ];

			} else {

				for ( int32_t p = 0; p < file.planes; p++ )
					value |= static_cast < uint32_t > ( line [ static_cast < int32_t > ( p * plane + x / 8 ) ] >> ( 7 - x % 8 ) & 1 ) << p;

				shown = !cut || ( line [ static_cast < int32_t > ( file.planes * plane + x / 8 ) ] >> ( 7 - x % 8 ) & 1 ) != 0;

			}

			iff_color ( file, value, held );
			stock::bytes_copy ( out, held, 3 );
			out += 3;

			if ( cut || keyed )
				*out++ = shown && !( keyed && value == static_cast < uint32_t > ( file.clear ) ) ? 255 : 0;
			else if ( file.planes == 32 )
				*out++ = static_cast < uint8_t > ( value >> 24 );

		}

	}

	into = stock::move ( work );

	return status::OK;

}