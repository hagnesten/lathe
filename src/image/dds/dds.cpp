#include "image/dds/dds.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

bool image::dds_is ( const uint8_t* data, int64_t size ) {

	return data && size >= 4 && stock::read_le32 ( data ) == dds_code ( "DDS " );

}

image::texel_form image::dds_numbered ( uint32_t number ) {

	switch ( number ) {

		case 2: return texels_plain ( 4, 4 );
		case 6: return texels_plain ( 3, 4 );
		case 10: return texels_halves ( 4 );
		case 11: return texels_plain ( 4, 2 );
		case 16: return texels_plain ( 2, 4 );
		case 24: return texels_masks ( 4, 0x3ffu, 0xffc00u, 0x3ff00000u, 0xc0000000u );
		case 27: case 28: case 29: return texels_plain ( 4, 1 );
		case 34: return texels_halves ( 2 );
		case 35: return texels_plain ( 2, 2 );
		case 41: return texels_plain ( 1, 4 );
		case 49: return texels_plain ( 2, 1 );
		case 54: return texels_halves ( 1 );
		case 56: return texels_plain ( 1, 2 );
		case 61: return texels_plain ( 1, 1 );
		case 70: case 71: case 72: return texels_blocks ( surface_kind::BC1 );
		case 73: case 74: case 75: return texels_blocks ( surface_kind::BC2 );
		case 76: case 77: case 78: return texels_blocks ( surface_kind::BC3 );
		case 79: case 80: return texels_blocks ( surface_kind::BC4 );
		case 81: return texels_blocks ( surface_kind::BC4_SIGNED );
		case 82: case 83: return texels_blocks ( surface_kind::BC5 );
		case 84: return texels_blocks ( surface_kind::BC5_SIGNED );
		case 85: return texels_masks ( 2, 0xf800u, 0x7e0u, 0x1fu, 0 );
		case 86: return texels_masks ( 2, 0x7c00u, 0x3e0u, 0x1fu, 0x8000u );
		case 87: case 90: case 91: return texels_plain ( 4, 1, true );
		case 88: case 92: case 93: return texels_plain ( 4, 1, true, true );
		case 94: case 95: return texels_blocks ( surface_kind::BC6 );
		case 96: return texels_blocks ( surface_kind::BC6_SIGNED );
		case 97: case 98: case 99: return texels_blocks ( surface_kind::BC7 );
		case 115: return texels_masks ( 2, 0xf00u, 0xf0u, 0xfu, 0xf000u );
		default: break;

	}

	texel_form made;

	if ( number == 26 )
		made.kind = texel_kind::SMALL_FLOATS;
	else if ( number == 67 )
		made.kind = texel_kind::SHARED_EXPONENT;

	return made;

}

image::texel_form image::dds_coded ( uint32_t code ) {

	switch ( code ) {

		case dds_code ( "DXT1" ): return dds_numbered ( 71 );
		case dds_code ( "DXT2" ): case dds_code ( "DXT3" ): return dds_numbered ( 74 );
		case dds_code ( "DXT4" ): case dds_code ( "DXT5" ): return dds_numbered ( 77 );
		case dds_code ( "ATI1" ): case dds_code ( "BC4U" ): return dds_numbered ( 80 );
		case dds_code ( "BC4S" ): return dds_numbered ( 81 );
		case dds_code ( "ATI2" ): case dds_code ( "BC5U" ): return dds_numbered ( 83 );
		case dds_code ( "BC5S" ): return dds_numbered ( 84 );
		case 36: return dds_numbered ( 11 );
		case 111: return dds_numbered ( 54 );
		case 112: return dds_numbered ( 34 );
		case 113: return dds_numbered ( 10 );
		case 114: return dds_numbered ( 41 );
		case 115: return dds_numbered ( 16 );
		case 116: return dds_numbered ( 2 );
		default: return texel_form ( );

	}

}

image::texel_form image::dds_masked ( const uint8_t* format ) {

	uint32_t flags = stock::read_le32 ( format + 4 );
	uint32_t bits = stock::read_le32 ( format + 12 );
	uint32_t masks [ 4 ];

	for ( int32_t i = 0; i < 4; i++ )
		masks [ i ] = stock::read_le32 ( format + 16 + i * 4 );

	if ( ( bits != 8 && bits != 16 && bits != 24 && bits != 32 ) || !( flags & ( DDS_COLOR | DDS_GRAY | DDS_ALPHA_ONLY ) ) )
		return texel_form ( );

	bool gray = !( flags & DDS_COLOR );

	if ( flags & DDS_ALPHA_ONLY )
		return texels_masks ( static_cast < int32_t > ( bits / 8 ), 0, 0, 0, masks [ 3 ] );

	return texels_masks ( static_cast < int32_t > ( bits / 8 ), masks [ 0 ], gray ? masks [ 0 ] : masks [ 1 ], gray ? masks [ 0 ] : masks [ 2 ], flags & DDS_ALPHA ? masks [ 3 ] : 0 );

}

image::status image::dds_indexed ( const uint8_t* data, int64_t size, int32_t width, int32_t height, picture& into ) {

	uint32_t flags = stock::read_le32 ( data + 80 );
	int64_t bits = stock::read_le32 ( data + 88 );
	bool small = ( flags & DDS_SIXTEEN ) != 0;
	int64_t row = small ? ( static_cast < int64_t > ( width ) + 1 ) / 2 : bits == 16 ? static_cast < int64_t > ( width ) * 2 : width;
	int64_t colors = small ? 16 : 256;
	const uint8_t* pixels = data + DDS_HEADER + colors * 4;

	if ( bits != ( small ? 4 : 8 ) && ( small || bits != 16 ) )
		return status::UNSUPPORTED;

	if ( !size_allowed ( width, height ) )
		return status::TOO_LARGE;

	if ( size < DDS_HEADER + colors * 4 + row * height )
		return status::TRUNCATED;

	bool alpha = ( flags & DDS_ALPHA ) != 0;

	if ( !into.create ( width, height, alpha ? layout::RGBA8 : layout::RGB8 ) )
		return status::NO_MEMORY;

	for ( int32_t y = 0; y < height; y++ ) {

		const uint8_t* from = pixels + row * y;
		uint8_t* to = into.row ( y );

		for ( int32_t x = 0; x < width; x++ ) {

			int32_t place = small ? from [ x / 2 ] >> ( x % 2 * 4 ) & 15 : bits == 16 ? from [ x * 2 ] : from [ x ];
			const uint8_t* color = data + DDS_HEADER + place * 4;

			for ( int32_t i = 0; i < 3; i++ )
				*to++ = color [ i ];

			if ( alpha )
				*to++ = bits == 16 ? from [ x * 2 + 1 ] : color [ 3 ];

		}

	}

	return status::OK;

}

image::status image::dds_read ( const uint8_t* data, int64_t size, picture& into ) {

	into.reset ( );

	if ( !dds_is ( data, size ) )
		return status::NOT_THIS_FORMAT;

	if ( size < DDS_HEADER )
		return status::TRUNCATED;

	if ( stock::read_le32 ( data + 4 ) != 124 || stock::read_le32 ( data + 76 ) != 32 )
		return status::BAD_HEADER;

	uint32_t height = stock::read_le32 ( data + 12 );
	uint32_t width = stock::read_le32 ( data + 16 );
	uint32_t code = stock::read_le32 ( data + 84 );
	bool coded = ( stock::read_le32 ( data + 80 ) & DDS_CODE ) != 0;
	bool numbered = coded && code == dds_code ( "DX10" );
	int64_t head = numbered ? DDS_LONG_HEADER : DDS_HEADER;

	if ( size < head )
		return status::TRUNCATED;

	if ( width == 0 || height == 0 )
		return status::BAD_HEADER;

	if ( width > PICTURE_MOST_SIDE || height > PICTURE_MOST_SIDE )
		return status::TOO_LARGE;

	if ( !coded && ( stock::read_le32 ( data + 80 ) & ( DDS_INDEXED | DDS_SIXTEEN ) ) )
		return dds_indexed ( data, size, static_cast < int32_t > ( width ), static_cast < int32_t > ( height ), into );

	texel_form form = numbered ? dds_numbered ( stock::read_le32 ( data + 128 ) ) : coded ? dds_coded ( code ) : dds_masked ( data + 76 );
	status read = texels_read ( data + head, size - head, form, static_cast < int32_t > ( width ), static_cast < int32_t > ( height ), into );

	if ( read == status::OK )
		into.premultiplied = numbered ? ( stock::read_le32 ( data + 144 ) & 7 ) == 2 : coded && ( code == dds_code ( "DXT2" ) || code == dds_code ( "DXT4" ) );

	return read;

}