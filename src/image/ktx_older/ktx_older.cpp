#include "image/ktx_older/ktx_older.h"
#include "image/ktx/ktx.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

uint32_t image::ktx_older_reader::number ( int64_t at ) const {

	return at < 0 || at + 4 > size ? 0 : turned ? stock::read_be32 ( data + at ) : stock::read_le32 ( data + at );

}

bool image::ktx_older_is ( const uint8_t* data, int64_t size ) {

	const uint8_t mark [ 12 ] = { 0xab, 'K', 'T', 'X', ' ', '1', '1', 0xbb, '\r', '\n', 0x1a, '\n' };

	return data && size >= 12 && stock::bytes_equal ( data, mark, 12 );

}

image::surface_kind image::ktx_older_blocks ( uint32_t number ) {

	switch ( number ) {

		case 0x83F0: case 0x83F1: case 0x8C4C: case 0x8C4D: return surface_kind::BC1;
		case 0x83F2: case 0x8C4E: return surface_kind::BC2;
		case 0x83F3: case 0x8C4F: return surface_kind::BC3;
		case 0x8DBB: return surface_kind::BC4;
		case 0x8DBC: return surface_kind::BC4_SIGNED;
		case 0x8DBD: return surface_kind::BC5;
		case 0x8DBE: return surface_kind::BC5_SIGNED;
		case 0x8E8C: case 0x8E8D: return surface_kind::BC7;
		case 0x8E8E: return surface_kind::BC6_SIGNED;
		case 0x8E8F: return surface_kind::BC6;
		case 0x8D64: case 0x9274: case 0x9275: return surface_kind::ETC;
		case 0x9276: case 0x9277: return surface_kind::ETC_HOLES;
		case 0x9278: case 0x9279: return surface_kind::ETC_ALPHA;
		case 0x9270: return surface_kind::ETC_ONE;
		case 0x9271: return surface_kind::ETC_ONE_SIGNED;
		case 0x9272: return surface_kind::ETC_TWO;
		case 0x9273: return surface_kind::ETC_TWO_SIGNED;
		default: return surface_kind::NONE;

	}

}

image::texel_form image::ktx_older_packed ( uint32_t type, bool blue_first ) {

	texel_form made;
	uint32_t red = blue_first ? 2 : 0;
	uint32_t blue = 2 - red;

	if ( type == 0x8363 )
		made = texels_masks ( 2, 0xF800u, 0x07E0u, 0x001Fu, 0 );
	else if ( type == 0x8364 )
		made = texels_masks ( 2, 0x001Fu, 0x07E0u, 0xF800u, 0 );
	else if ( type == 0x8033 )
		made = texels_masks ( 2, 0xF000u, 0x0F00u, 0x00F0u, 0x000Fu );
	else if ( type == 0x8034 )
		made = texels_masks ( 2, 0xF800u, 0x07C0u, 0x003Eu, 0x0001u );
	else if ( type == 0x8365 )
		made = texels_masks ( 2, 0x000Fu, 0x00F0u, 0x0F00u, 0xF000u );
	else if ( type == 0x8366 )
		made = texels_masks ( 2, 0x001Fu, 0x03E0u, 0x7C00u, 0x8000u );
	else if ( type == 0x8035 )
		made = texels_masks ( 4, 0xFF000000u, 0x00FF0000u, 0x0000FF00u, 0x000000FFu );
	else if ( type == 0x8367 )
		made = texels_masks ( 4, 0x000000FFu, 0x0000FF00u, 0x00FF0000u, 0xFF000000u );
	else if ( type == 0x8368 )
		made = texels_masks ( 4, 0x000003FFu, 0x000FFC00u, 0x3FF00000u, 0xC0000000u );
	else if ( type == 0x8C3B )
		made.kind = texel_kind::SMALL_FLOATS;
	else if ( type == 0x8C3E )
		made.kind = texel_kind::SHARED_EXPONENT;

	if ( made.kind != texel_kind::MASKS )
		return made;

	uint32_t kept [ 3 ] = { made.masks [ red ], made.masks [ 1 ], made.masks [ blue ] };

	for ( int32_t i = 0; i < 3; i++ )
		made.masks [ i ] = kept [ i ];

	return made;

}

image::texel_form image::ktx_older_form ( uint32_t type, uint32_t channels, uint32_t inside ) {

	bool gray = channels == 0x1909 || channels == 0x190A || channels == 0x1906;
	bool blue_first = channels == 0x80E0 || channels == 0x80E1;
	int32_t count = channels == 0x1903 ? 1 : channels == 0x8227 ? 2 : channels == 0x1907 || channels == 0x80E0 ? 3 : channels == 0x1908 || channels == 0x80E1 ? 4 : 0;

	if ( type == 0 ) {

		uint32_t first = inside >= KTX_OLDER_ASTC_SCREEN ? KTX_OLDER_ASTC_SCREEN : KTX_OLDER_ASTC;

		if ( inside >= first && inside < first + KTX_OLDER_ASTC_SHAPES )
			return ktx_numbered ( KTX_ASTC_FIRST + ( inside - first ) * 2 + ( first == KTX_OLDER_ASTC_SCREEN ? 1 : 0 ) );

		surface_kind kind = ktx_older_blocks ( inside );

		return kind == surface_kind::NONE ? texel_form ( ) : texels_blocks ( kind );

	}

	if ( gray && type == 0x1401 )
		return channels == 0x1909 ? texels_masks ( 1, 0xFFu, 0xFFu, 0xFFu, 0 ) : channels == 0x190A ? texels_masks ( 2, 0xFFu, 0xFFu, 0xFFu, 0xFF00u ) : texels_masks ( 1, 0, 0, 0, 0xFFu );

	if ( type == 0x1401 && count > 0 )
		return texels_plain ( count, 1, blue_first );

	if ( type == 0x1403 && count > 0 && !blue_first )
		return texels_plain ( count, 2 );

	if ( type == 0x1406 && count > 0 && !blue_first )
		return texels_plain ( count, 4 );

	if ( ( type == 0x140B || type == 0x8D61 ) && count > 0 && !blue_first )
		return texels_halves ( count );

	return ktx_older_packed ( type, blue_first );

}

bool image::ktx_older_from_bottom ( const ktx_older_reader& from ) {

	const char name [ ] = "KTXorientation";
	int64_t at = KTX_OLDER_HEADER;
	int64_t end = stock::min ( at + from.number ( 60 ), from.size );

	while ( end - at >= 4 ) {

		int64_t whole = from.number ( at );

		at += 4;

		if ( whole > end - at )
			return false;

		if ( whole > static_cast < int64_t > ( sizeof ( name ) ) && stock::bytes_equal ( from.data + at, name, sizeof ( name ) ) ) {

			for ( int64_t i = at + static_cast < int64_t > ( sizeof ( name ) ); i + 2 < at + whole; i++ )
				if ( from.data [ i ] == 'T' && from.data [ i + 1 ] == '=' )
					return from.data [ i + 2 ] == 'u';

		}

		at += ( whole + 3 ) & ~3ll;

	}

	return false;

}

image::status image::ktx_older_read ( const uint8_t* data, int64_t size, picture& into ) {

	into.reset ( );

	if ( !ktx_older_is ( data, size ) )
		return status::NOT_THIS_FORMAT;

	if ( size < KTX_OLDER_HEADER + 4 )
		return status::TRUNCATED;

	ktx_older_reader from { data, size, stock::read_le32 ( data + 12 ) != KTX_OLDER_SAME };

	if ( from.number ( 12 ) != KTX_OLDER_SAME )
		return status::BAD_HEADER;

	uint32_t type = from.number ( 16 );
	uint32_t word = from.number ( 20 );
	uint32_t width = from.number ( 36 );
	uint32_t height = stock::max ( from.number ( 40 ), 1u );
	int64_t start = KTX_OLDER_HEADER + static_cast < int64_t > ( from.number ( 60 ) ) + 4;
	texel_form form = ktx_older_form ( type, from.number ( 24 ), from.number ( 28 ) );

	if ( width == 0 )
		return status::BAD_HEADER;

	if ( form.kind == texel_kind::NONE )
		return status::UNSUPPORTED;

	if ( !size_allowed ( width, height ) )
		return status::TOO_LARGE;

	int32_t across = static_cast < int32_t > ( width );
	int32_t down = static_cast < int32_t > ( height );
	int64_t held = stock::min ( static_cast < int64_t > ( from.number ( start - 4 ) ), size - start );

	if ( start >= size || held <= 0 )
		return status::TRUNCATED;

	stock::list < uint8_t > plain;
	const uint8_t* pixels = data + start;

	if ( form.kind != texel_kind::BLOCKS ) {

		int64_t row = texels_bytes ( form, across, 1 );
		int64_t padded = ( row + 3 ) & ~3ll;

		if ( padded * ( down - 1 ) + row > held )
			return status::TRUNCATED;

		for ( int32_t y = 0; y < down; y++ )
			plain.add ( pixels + padded * y, static_cast < int32_t > ( row ) );

		for ( int32_t i = 0; from.turned && ( word == 2 || word == 4 ) && i + static_cast < int32_t > ( word ) <= plain.count ( ); i += static_cast < int32_t > ( word ) )
			for ( uint32_t k = 0; k < word / 2; k++ )
				stock::swap ( plain [ i + static_cast < int32_t > ( k ) ], plain [ i + static_cast < int32_t > ( word - 1 - k ) ] );

		pixels = plain.data ( );
		held = plain.count ( );

	}

	status read = texels_read ( pixels, held, form, across, down, into );

	if ( read == status::OK && ktx_older_from_bottom ( from ) )
		ktx_turn_over ( into );

	return read;

}