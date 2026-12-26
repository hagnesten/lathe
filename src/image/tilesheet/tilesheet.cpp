#include "image/tilesheet/tilesheet.h"
#include "image/aseprite/sheet/sheet.h"
#include "image/psd/pixels/pixels.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool image::tilesheet_read ( const uint8_t* bytes, int64_t size, const char* value, tilesheet& out, stock::text& why ) {

	out = tilesheet ( );

	bool sized = tilesheet_size ( value, out.width, out.height );

	if ( sized && ( out.width < 1 || out.height < 1 || out.width > TILESHEET_TILE_MOST || out.height > TILESHEET_TILE_MOST ) ) {

		why = stock::writer ( ).add ( "a tile is 1 to " ).number ( TILESHEET_TILE_MOST ).add ( " pixels wide and high" ).take ( );

		return false;

	}

	if ( aseprite_is ( bytes, size ) ) {

		aseprite_file file;

		if ( !aseprite_read ( bytes, size, file, why ) )
			return false;

		return sized ? tilesheet_cels ( file, out, why ) : tilesheet_set ( file, value, out, why );

	}

	psd_file file;

	if ( size < 4 || bytes [ 0 ] != '8' || bytes [ 1 ] != 'B' || bytes [ 2 ] != 'P' || bytes [ 3 ] != 'S' ) {

		why = stock::text ( "only the layers of Aseprite and Photoshop files are cut into tiles; for another picture use grid=" );

		return false;

	}

	if ( !sized ) {

		why = stock::text ( "the tiles of a Photoshop file need their size in pixels, as in tiles=16,16" );

		return false;

	}

	return psd_read ( bytes, size, file, why ) && tilesheet_layers ( file, bytes, out, why );

}

bool image::tilesheet_size ( const char* value, int32_t& width, int32_t& height ) {

	int32_t size = value ? stock::length ( value ) : 0;
	stock::scanned across = stock::scan_number ( value, size, width );

	if ( !across.fine || across.used >= size || value [ across.used ] != ',' )
		return false;

	int32_t from = across.used + 1;
	stock::scanned down = stock::scan_number ( value + from, size - from, height );

	return down.fine && down.used == size - from;

}

bool image::tilesheet_room ( tilesheet& out, stock::text& why ) {

	int64_t wide = static_cast < int64_t > ( out.columns ) * out.width;
	int64_t high = static_cast < int64_t > ( out.rows ) * out.height;

	if ( out.columns > TILESHEET_ROWS_MOST || out.rows > TILESHEET_ROWS_MOST || wide > TILESHEET_SIDE_MOST || high > TILESHEET_SIDE_MOST ) {

		why = stock::writer ( ).add ( "the tiles would fill " ).number ( out.columns ).add ( " columns and " ).number ( out.rows ).add ( " rows, more than " ).number ( TILESHEET_ROWS_MOST ).add ( " or than " ).number ( TILESHEET_SIDE_MOST ).add ( " pixels; use larger tiles or fewer layers" ).take ( );

		return false;

	}

	if ( out.columns < 1 || out.rows < 1 || !out.pixels.create ( static_cast < int32_t > ( wide ), static_cast < int32_t > ( high ), layout::RGBA8 ) ) {

		why = stock::text ( "there is no memory for the tiles" );

		return false;

	}

	return true;

}

const image::aseprite_tileset* image::tilesheet_named ( const aseprite_file& file, const char* name ) {

	for ( const aseprite_tileset& one : file.tilesets )
		if ( !name || !name [ 0 ] || one.name == name )
			return &one;

	return nullptr;

}

bool image::tilesheet_set ( const aseprite_file& file, const char* name, tilesheet& out, stock::text& why ) {

	const aseprite_tileset* set = tilesheet_named ( file, name );
	aseprite_cel plain;

	if ( !set ) {

		if ( file.tilesets.empty ( ) )
			why = stock::text ( "the file has no tileset; to cut its layers write the size of a tile, as in tiles=16,16" );
		else
			why = stock::writer ( ).add ( "the file has no tileset named " ).add ( name ).take ( );

		return false;

	}

	if ( set->count < 2 || set->width < 1 || set->height < 1 || set->data.empty ( ) ) {

		why = stock::writer ( ).add ( "the tileset " ).add ( set->name ).add ( " holds no tiles" ).take ( );

		return false;

	}

	out.width = set->width;
	out.height = set->height;
	out.columns = TILESHEET_ACROSS;
	out.rows = ( set->count - 2 ) / TILESHEET_ACROSS + 1;

	if ( !tilesheet_room ( out, why ) )
		return false;

	for ( int32_t i = 1; i < set->count; i++ )
		aseprite_tile_draw ( file, *set, static_cast < uint32_t > ( i ), plain, out.pixels, ( i - 1 ) % TILESHEET_ACROSS * out.width, ( i - 1 ) / TILESHEET_ACROSS * out.height );

	return true;

}

bool image::tilesheet_blocks ( int32_t canvas_width, int32_t canvas_height, int32_t layers, tilesheet& out, int32_t& block, stock::text& why ) {

	int32_t down = ( canvas_height - 1 ) / out.height + 1;

	if ( layers < 1 || canvas_width < 1 || canvas_height < 1 ) {

		why = stock::text ( "the file has no layers with pixels to cut into tiles" );

		return false;

	}

	block = down * out.height;
	out.columns = ( canvas_width - 1 ) / out.width + 1;
	out.rows = static_cast < int32_t > ( stock::min < int64_t > ( static_cast < int64_t > ( down ) * layers, 0x7FFFFFFF ) );

	return tilesheet_room ( out, why );

}

bool image::tilesheet_cels ( const aseprite_file& file, tilesheet& out, stock::text& why ) {

	stock::list < int32_t > layers;
	int32_t block = 0;

	for ( int32_t i = 0; i < file.layers.count ( ); i++ )
		if ( file.layers [ i ].kind != ASEPRITE_KIND_GROUP && ( file.layers [ i ].flags & ASEPRITE_LAYER_REFERENCE ) == 0 )
			layers.push ( i );

	if ( !tilesheet_blocks ( file.width, file.height, file.frames.empty ( ) ? 0 : layers.count ( ), out, block, why ) )
		return false;

	for ( int32_t i = 0; i < layers.count ( ); i++ ) {

		picture canvas;

		if ( !canvas.create ( file.width, file.height, layout::RGBA8 ) ) {

			why = stock::text ( "there is no memory for the canvas" );

			return false;

		}

		aseprite_draw_layer ( file, layers [ i ], 0, 0, canvas );
		tilesheet_lay ( canvas, 0, 0, i * block, block, out.pixels );

	}

	return true;

}

bool image::tilesheet_layers ( const psd_file& file, const uint8_t* bytes, tilesheet& out, stock::text& why ) {

	stock::list < int32_t > layers;
	int32_t block = 0;

	for ( int32_t i = 0; i < file.layers.count ( ); i++ )
		if ( psd_pixel_layer ( file.layers [ i ] ) )
			layers.push ( i );

	if ( !tilesheet_blocks ( file.width, file.height, layers.count ( ), out, block, why ) )
		return false;

	for ( int32_t i = 0; i < layers.count ( ); i++ ) {

		const psd_layer& one = file.layers [ layers [ i ] ];
		picture pixels;

		if ( one.right <= one.left || one.bottom <= one.top )
			continue;

		if ( !psd_layer_picture ( file, bytes, layers [ i ], pixels, why ) )
			return false;

		tilesheet_lay ( pixels, one.left, one.top, i * block, block, out.pixels );

	}

	return true;

}

void image::tilesheet_lay ( const picture& from, int32_t left, int32_t top, int32_t first, int32_t high, picture& onto ) {

	int64_t start = stock::max < int64_t > ( 0, -static_cast < int64_t > ( left ) );
	int64_t end = stock::min < int64_t > ( from.width, static_cast < int64_t > ( onto.width ) - left );

	for ( int32_t y = 0; y < from.height && start < end; y++ ) {

		int64_t row = static_cast < int64_t > ( top ) + y;

		if ( row >= 0 && row < high )
			stock::bytes_copy ( onto.row ( first + static_cast < int32_t > ( row ) ) + ( left + start ) * 4, from.row ( y ) + start * 4, ( end - start ) * 4 );

	}

}