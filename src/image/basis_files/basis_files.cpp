#include "image/basis_files/basis_files.h"
#include "image/ktx/ktx.h"
#include "image/texels/texels.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

bool image::basis_files_is ( const uint8_t* data, int64_t size ) {

	return data && size >= BASIS_FILES_HEADER && data [ 0 ] == 's' && data [ 1 ] == 'B' && stock::read_le16 ( data + 4 ) == BASIS_FILES_HEADER;

}

const uint8_t* image::basis_files_part ( const basis_file& from, int64_t start, int64_t length ) {

	return start <= 0 || start > from.size || length <= 0 || length > from.size - start ? nullptr : from.data + start;

}

image::status image::basis_files_open ( const uint8_t* data, int64_t size, basis_file& out ) {

	if ( !basis_files_is ( data, size ) )
		return status::NOT_THIS_FORMAT;

	out.data = data;
	out.size = size;
	out.slice_count = static_cast < int32_t > ( stock::read_le32 ( data + 13 ) >> 8 );
	out.images = static_cast < int32_t > ( stock::read_le32 ( data + 16 ) >> 8 );
	out.uastc = data [ 20 ] == 1;
	out.flags = stock::read_le16 ( data + 21 );
	out.kind = data [ 23 ];
	out.frame_time = static_cast < int32_t > ( stock::read_le32 ( data + 23 ) >> 8 );
	out.slices = stock::read_le32 ( data + 65 );

	if ( data [ 20 ] > 1 )
		return status::UNSUPPORTED;

	if ( out.slice_count == 0 || out.images == 0 )
		return status::BAD_HEADER;

	const uint8_t* first = basis_files_part ( out, out.slices, static_cast < int64_t > ( out.slice_count ) * BASIS_FILES_SLICE );

	if ( !first )
		return status::TRUNCATED;

	out.width = stock::read_le16 ( first + 5 );
	out.height = stock::read_le16 ( first + 7 );

	if ( out.width == 0 || out.height == 0 )
		return status::BAD_HEADER;

	if ( !size_allowed ( out.width, out.height ) )
		return status::TOO_LARGE;

	if ( out.uastc )
		return status::OK;

	int64_t sizes [ 3 ] = { stock::read_le32 ( data + 44 ) >> 8, stock::read_le32 ( data + 53 ) >> 8, stock::read_le32 ( data + 61 ) };
	const uint8_t* ends = basis_files_part ( out, stock::read_le32 ( data + 41 ), sizes [ 0 ] );
	const uint8_t* picks = basis_files_part ( out, stock::read_le32 ( data + 50 ), sizes [ 1 ] );
	const uint8_t* tables = basis_files_part ( out, stock::read_le32 ( data + 57 ), sizes [ 2 ] );
	int32_t end_count = stock::read_le16 ( data + 39 );
	int32_t pick_count = stock::read_le16 ( data + 48 );

	if ( !ends || !picks || !tables )
		return status::TRUNCATED;

	if ( end_count == 0 || pick_count == 0 || !basis_ends_read ( ends, sizes [ 0 ], end_count, out.books ) || !basis_picks_read ( picks, sizes [ 1 ], pick_count, out.books ) || !basis_tables_read ( tables, sizes [ 2 ], out.books ) )
		return status::BAD_DATA;

	return status::OK;

}

int32_t image::basis_files_slice ( const basis_file& from, int32_t image, bool alpha ) {

	int32_t each = !from.uastc && ( from.flags & BASIS_FILES_ALPHA ) ? 2 : 1;
	int32_t guess = image < from.slice_count / each ? image * each : 0;

	for ( int32_t i = 0; i < from.slice_count; i++ ) {

		int32_t at = ( guess + i ) % from.slice_count;
		const uint8_t* told = from.data + from.slices + static_cast < int64_t > ( at ) * BASIS_FILES_SLICE;
		bool other = !from.uastc && ( told [ 4 ] & 1 ) != 0;

		if ( static_cast < int32_t > ( stock::read_le32 ( told ) & 0xFFFFFFu ) == image && told [ 3 ] == 0 && other == alpha )
			return at;

	}

	return -1;

}

image::status image::basis_files_image ( basis_file& from, int32_t image, picture& into ) {

	const uint8_t* parts [ 2 ] = { nullptr, nullptr };
	int64_t sizes [ 2 ] = { 0, 0 };
	bool moving = false;
	bool alpha = !from.uastc && ( from.flags & BASIS_FILES_ALPHA ) != 0;

	for ( int32_t i = 0; i < ( alpha ? 2 : 1 ); i++ ) {

		int32_t at = basis_files_slice ( from, image, i == 1 );

		if ( at < 0 )
			return status::BAD_DATA;

		const uint8_t* told = from.data + from.slices + static_cast < int64_t > ( at ) * BASIS_FILES_SLICE;

		if ( stock::read_le16 ( told + 5 ) != from.width || stock::read_le16 ( told + 7 ) != from.height )
			return status::BAD_DATA;

		sizes [ i ] = stock::read_le32 ( told + 17 );
		parts [ i ] = basis_files_part ( from, stock::read_le32 ( told + 13 ), sizes [ i ] );
		moving = from.kind == BASIS_FILES_VIDEO && !( told [ 4 ] & 2 );

		if ( !parts [ i ] )
			return status::TRUNCATED;

	}

	status read = status::OK;

	if ( from.uastc ) {

		read = texels_read ( parts [ 0 ], sizes [ 0 ], texels_blocks ( surface_kind::UASTC ), from.width, from.height, into );

	} else {

		if ( !into.create ( from.width, from.height, alpha ? layout::RGBA8 : layout::RGB8 ) )
			return status::NO_MEMORY;

		if ( !basis_slice ( parts [ 0 ], sizes [ 0 ], from.books, false, moving, from.before [ 0 ], into ) || ( alpha && !basis_slice ( parts [ 1 ], sizes [ 1 ], from.books, true, moving, from.before [ 1 ], into ) ) ) {

			into.reset ( );

			return status::BAD_DATA;

		}

	}

	if ( read == status::OK && ( from.flags & BASIS_FILES_BOTTOM_FIRST ) )
		ktx_turn_over ( into );

	return read;

}

image::status image::basis_files_read ( const uint8_t* data, int64_t size, picture& into ) {

	basis_file opened;

	into.reset ( );

	status read = basis_files_open ( data, size, opened );

	return read == status::OK ? basis_files_image ( opened, 0, into ) : read;

}

bool image::basis_files_moves ( const uint8_t* data, int64_t size ) {

	return basis_files_is ( data, size ) && data [ 23 ] == BASIS_FILES_VIDEO && stock::read_le32 ( data + 16 ) >> 8 > 1;

}

bool image::basis_files_frames ( const uint8_t* data, int64_t size, aseprite_file& out, stock::text& why ) {

	basis_file opened;

	out = aseprite_file ( );

	if ( !basis_files_moves ( data, size ) )
		return aseprite_fail ( 0, "this Basis file is not an animation", why );

	status read = basis_files_open ( data, size, opened );

	if ( read != status::OK )
		return aseprite_fail ( 0, status_name ( read ), why );

	if ( !ktx_frames_start ( opened.width, opened.height, opened.images, out, why ) )
		return false;

	int64_t gone = 0;

	for ( int32_t i = 0; i < opened.images; i++ ) {

		int64_t until = opened.frame_time == 0 ? static_cast < int64_t > ( i + 1 ) * KTX_FRAME_USUAL : ( static_cast < int64_t > ( i + 1 ) * opened.frame_time + BASIS_FILES_MICROSECONDS / 2 ) / BASIS_FILES_MICROSECONDS;
		picture made;

		read = basis_files_image ( opened, i, made );

		if ( read != status::OK )
			return aseprite_fail ( 0, status_name ( read ), why );

		if ( !ktx_frames_add ( made, until - gone, out, why ) )
			return false;

		gone = until;

	}

	return true;

}