#include "graphics/slices/slices.h"
#include "image/decoding/decoding.h"
#include "image/convert/convert.h"
#include "image/arrange/arrange.h"
#include "content/packs/mounting/mounting.h"
#include "stock/containers/list/list.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text graphics::slices_name ( const char* picture, uint32_t index, uint32_t columns, uint32_t rows, uint32_t layer, uint32_t layers, const char* height ) {

	stock::writer made;

	made.add ( picture ? picture : "" ).add ( SLICES_MARK ).natural ( index ).letter ( ',' ).natural ( columns ).letter ( ',' ).natural ( rows ).letter ( ',' ).natural ( layer ).letter ( ',' ).natural ( layers );

	if ( height && height [ 0 ] )
		made.letter ( ',' ).add ( height );

	return stock::text ( made.get ( ) );

}

bool graphics::slices_number ( const stock::text& from, int32_t& at, uint32_t& out ) {

	int32_t began = at;

	out = 0;

	while ( at < from.size ( ) && from [ at ] >= '0' && from [ at ] <= '9' ) {

		out = out * 10u + static_cast < uint32_t > ( from [ at ] - '0' );

		if ( out > 1000000u )
			return false;

		at++;

	}

	if ( at == began )
		return false;

	if ( at < from.size ( ) && from [ at ] == ',' )
		at++;

	return true;

}

bool graphics::slices_spec ( const stock::text& path, slice_spec& out ) {

	int32_t mark = path.find ( SLICES_MARK );

	out = slice_spec ( );

	if ( mark <= 0 )
		return false;

	int32_t at = mark + 6;
	uint32_t* numbers [ 5 ] = { &out.index, &out.columns, &out.rows, &out.layer, &out.layers };

	out.file = path.part ( 0, mark );

	for ( uint32_t* one : numbers )
		if ( !slices_number ( path, at, *one ) )
			return false;

	if ( at < path.size ( ) )
		out.height = path.part ( at, path.size ( ) - at );

	return out.columns > 0 && out.rows > 0 && out.layers > 0 && out.index < out.columns * out.rows && out.layer < out.layers;

}

bool graphics::slices_read ( const stock::text& root, const stock::text& file, uint32_t index, uint32_t columns, uint32_t rows, image::picture& out, stock::text& why ) {

	bool rooted = file.find ( ":" ) >= 0 || file.starts ( "/" ) || root.empty ( );
	stock::text full = rooted ? file : stock::path_join ( root, file );
	stock::list < uint8_t > bytes;
	int64_t size = 0;
	image::picture read;
	image::picture plain;

	if ( content::mounting_size ( full, size ) != os::file_error::NONE || size <= 0 || size > SLICES_FILE_MOST || content::mounting_load ( full, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "the picture " ).add ( file ).add ( " cannot be read" ).get ( ) );

		return false;

	}

	if ( !image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, read, why ) || read.empty ( ) || !image::convert_for_file ( read, image::layout::RGBA8, plain ) )
		return false;

	int32_t wide = plain.width / static_cast < int32_t > ( columns );
	int32_t high = plain.height / static_cast < int32_t > ( rows );

	if ( wide <= 0 || high <= 0 ) {

		why = stock::text ( stock::writer ( ).add ( "the picture " ).add ( file ).add ( " is too small for its cells" ).get ( ) );

		return false;

	}

	int32_t x = static_cast < int32_t > ( index % columns ) * wide;
	int32_t y = static_cast < int32_t > ( index / columns ) * high;

	return image::crop ( plain, x, y, wide, high, out );

}

void graphics::slices_carve ( image::picture& color, const image::picture& height, uint32_t layer, uint32_t layers ) {

	if ( layer == 0 || layers <= 1 || color.width <= 0 || color.height <= 0 || height.width <= 0 || height.height <= 0 )
		return;

	for ( int32_t y = 0; y < color.height; y++ ) {

		int32_t hy = y * height.height / color.height;

		for ( int32_t x = 0; x < color.width; x++ ) {

			int32_t hx = x * height.width / color.width;
			const uint8_t* level = height.pixels + static_cast < int64_t > ( hy ) * height.row_bytes ( ) + hx * 4;
			uint32_t luma = ( level [ 0 ] * 77u + level [ 1 ] * 150u + level [ 2 ] * 29u ) >> 8;
			uint8_t* spot = color.pixels + static_cast < int64_t > ( y ) * color.row_bytes ( ) + x * 4;

			if ( luma * layers <= layer * 255u )
				spot [ 3 ] = 0;

		}

	}

}

bool graphics::slices_make ( const stock::text& root, const slice_spec& spec, image::picture& out, stock::text& why ) {

	if ( !slices_read ( root, spec.file, spec.index, spec.columns, spec.rows, out, why ) )
		return false;

	if ( spec.height.empty ( ) || spec.layer == 0 )
		return true;

	image::picture height;

	if ( !slices_read ( root, spec.height, spec.index, spec.columns, spec.rows, height, why ) )
		return false;

	slices_carve ( out, height, spec.layer, spec.layers );

	return true;

}