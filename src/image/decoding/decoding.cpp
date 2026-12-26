#include "image/decoding/decoding.h"
#include "image/aseprite/reading/reading.h"
#include "image/atlas/atlas.h"
#include "image/basis_files/basis_files.h"
#include "image/aseprite/sheet/sheet.h"
#include "image/dds/dds.h"
#include "image/exr/reading/reading.h"
#include "image/gif/gif.h"
#include "image/hdr/hdr.h"
#include "image/iff/iff.h"
#include "image/ktx/ktx.h"
#include "image/ktx_older/ktx_older.h"
#include "image/webp/reading/reading.h"
#include "image/pcx/pcx.h"
#include "image/pict/pict.h"
#include "image/pressed/pressed.h"
#include "image/psd/stacking/stacking.h"
#include "image/png/png.h"
#include "image/jpeg/jpeg.h"
#include "image/tga/tga.h"
#include "image/tiff/tiff.h"
#include "image/tilesheet/tilesheet.h"
#include "image/bmp/bmp.h"
#include "image/convert/convert.h"
#include "ink/svg/svg.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

image::decoding_kind image::decoding_sniff ( const uint8_t* bytes, int64_t size ) {

	if ( !bytes || size < 4 )
		return decoding_kind::UNKNOWN;

	if ( png_is ( bytes, size ) )
		return decoding_kind::PNG;

	if ( bytes [ 0 ] == 0xFF && bytes [ 1 ] == 0xD8 )
		return decoding_kind::JPEG;

	if ( bytes [ 0 ] == 'B' && bytes [ 1 ] == 'M' )
		return decoding_kind::BMP;

	if ( bytes [ 0 ] == '#' && bytes [ 1 ] == '?' )
		return decoding_kind::HDR;

	if ( bytes [ 0 ] == '8' && bytes [ 1 ] == 'B' && bytes [ 2 ] == 'P' && bytes [ 3 ] == 'S' )
		return decoding_kind::PSD;

	if ( aseprite_is ( bytes, size ) )
		return decoding_kind::ASEPRITE;

	if ( gif_is ( bytes, size ) )
		return decoding_kind::GIF;

	if ( exr_is ( bytes, size ) )
		return decoding_kind::EXR;

	if ( webp_is ( bytes, size ) )
		return decoding_kind::WEBP;

	if ( dds_is ( bytes, size ) )
		return decoding_kind::DDS;

	if ( ktx_is ( bytes, size ) || ktx_older_is ( bytes, size ) )
		return decoding_kind::KTX;

	if ( basis_files_is ( bytes, size ) )
		return decoding_kind::BASIS;

	if ( tiff_is ( bytes, size ) )
		return decoding_kind::TIFF;

	if ( iff_is ( bytes, size ) )
		return decoding_kind::IFF;

	if ( ink::svg_is ( bytes, size ) )
		return decoding_kind::SVG;

	return decoding_kind::UNKNOWN;

}

bool image::decoding_moves ( const uint8_t* bytes, int64_t size ) {

	return webp_moves ( bytes, size ) || ktx_moves ( bytes, size ) || basis_files_moves ( bytes, size );

}

bool image::decoding_split ( const stock::text& path, stock::text& file, stock::text& part ) {

	int32_t mark = path.find_last ( DECODING_MARK );
	const char* keys [ 6 ] = { "layer=", "slice=", "grid=", "frames=", "tiles=", "rect=" };

	file = path;
	part = stock::text ( );

	if ( mark <= 0 )
		return false;

	stock::text after = path.part ( mark + 1, path.size ( ) - mark - 1 );

	for ( const char* key : keys ) {

		if ( after.starts ( key ) ) {

			file = path.part ( 0, mark );
			part = after;

			return true;

		}

	}

	return false;

}

bool image::decoding_part_read ( const char* part, decoding_part& out, stock::text& why ) {

	out = decoding_part ( );

	if ( !part || !part [ 0 ] )
		return true;

	stock::text whole ( part );
	int32_t equals = whole.find ( "=" );

	if ( equals <= 0 ) {

		why = stock::writer ( ).add ( "the picture part " ).add ( whole ).add ( " is not written as key=value" ).take ( );

		return false;

	}

	out.key = whole.part ( 0, equals );
	out.value = whole.part ( equals + 1, whole.size ( ) - equals - 1 );

	if ( !( out.key == "layer" ) && !( out.key == "slice" ) && !( out.key == "grid" ) && !( out.key == "frames" ) && !( out.key == "tiles" ) && !( out.key == "rect" ) ) {

		why = stock::writer ( ).add ( "a picture part is layer=, slice=, grid=, frames=, tiles= or rect=, not " ).add ( out.key ).letter ( '=' ).take ( );

		return false;

	}

	return true;

}

stock::text image::decoding_side ( const stock::text& file, const stock::text& part ) {

	if ( !part.starts ( "frames=" ) )
		return stock::text ( );

	int32_t comma = part.find ( "," );
	int32_t end = comma < 0 ? part.size ( ) : comma;

	return stock::path_normalize ( stock::path_join ( stock::path_parent ( file ), part.part ( 7, end - 7 ) ) );

}

void image::decoding_wanted ( const stock::text& file, const stock::text& part, const stock::list < decoding_file >& held, stock::list < stock::text >& out ) {

	stock::text side = decoding_side ( file, part );
	const decoding_file* first = decoding_held ( held, side );
	atlas cuts;
	stock::text why;

	out.clear ( );

	if ( side.empty ( ) )
		return;

	if ( !first ) {

		out.push ( side );

		return;

	}

	if ( !atlas_read ( reinterpret_cast < const char* > ( first->bytes.data ( ) ), first->bytes.count ( ), cuts, why ) )
		return;

	for ( int32_t i = 0; cuts.pages.count ( ) > 1 && i < cuts.pages.count ( ); i++ )
		decoding_want ( file, held, stock::path_join ( stock::path_parent ( side ), cuts.pages [ i ] ), out );

	for ( const stock::text& one : cuts.more ) {

		stock::text path = stock::path_normalize ( stock::path_join ( stock::path_parent ( side ), one ) );
		const decoding_file* next = decoding_held ( held, path );
		atlas more;

		if ( !next )
			decoding_want ( file, held, path, out );
		else if ( !( path == side ) && atlas_read ( reinterpret_cast < const char* > ( next->bytes.data ( ) ), next->bytes.count ( ), more, why ) )
			for ( const stock::text& picture : more.pages )
				decoding_want ( file, held, stock::path_join ( stock::path_parent ( path ), picture ), out );

	}

}

void image::decoding_want ( const stock::text& file, const stock::list < decoding_file >& held, const stock::text& path, stock::list < stock::text >& out ) {

	stock::text wanted = stock::path_normalize ( path );

	if ( held.count ( ) + out.count ( ) < DECODING_PAGES_MOST && !( wanted == stock::path_normalize ( file ) ) && !decoding_held ( held, wanted ) && out.find ( wanted ) < 0 )
		out.push ( wanted );

}

const image::decoding_file* image::decoding_held ( const stock::list < decoding_file >& held, const stock::text& path ) {

	for ( const decoding_file& one : held )
		if ( one.path == path )
			return &one;

	return nullptr;

}

bool image::decoding_read ( const uint8_t* bytes, int64_t size, const char* part, picture& out, stock::text& why, const stock::list < decoding_file >* held ) {

	decoding_part asked;

	out.reset ( );

	if ( !decoding_part_read ( part, asked, why ) )
		return false;

	decoding_kind kind = decoding_sniff ( bytes, size );
	bool fine = false;

	if ( asked.key == "tiles" ) {

		tilesheet sheet;

		if ( !tilesheet_read ( bytes, size, asked.value.get ( ), sheet, why ) )
			return false;

		out = stock::move ( sheet.pixels );

		return true;

	}

	if ( kind == decoding_kind::ASEPRITE || kind == decoding_kind::GIF || decoding_moves ( bytes, size ) ) {

		fine = decoding_sheet ( bytes, size, asked, out, why );

	} else if ( kind == decoding_kind::PSD ) {

		if ( asked.key == "slice" ) {

			why = stock::text ( "only Aseprite files have slices to pick" );

			return false;

		}

		fine = psd_picture ( bytes, size, asked.key == "layer" ? asked.value.get ( ) : nullptr, out, why );

	} else {

		if ( asked.key == "layer" || asked.key == "slice" ) {

			why = stock::writer ( ).add ( "only Aseprite and Photoshop files have " ).add ( asked.key ).add ( "s to pick" ).take ( );

			return false;

		}

		fine = decoding_plain ( bytes, size, out, why );

	}

	if ( !fine || ( !( asked.key == "grid" ) && !( asked.key == "frames" ) && !( asked.key == "rect" ) ) )
		return fine;

	picture loose;

	if ( !convert ( out, layout::RGBA8, loose ) ) {

		why = stock::text ( "the picture cannot be turned into RGBA to cut it" );

		return false;

	}

	if ( asked.key == "rect" )
		return decoding_rect ( loose, asked.value.get ( ), out, why );

	return asked.key == "grid" ? decoding_grid ( loose, asked.value.get ( ), out, why ) : decoding_atlas ( loose, asked.value.get ( ), held, out, why );

}

bool image::decoding_page ( const decoding_file& file, stock::list < picture >& sheets, stock::text& why ) {

	picture read;
	picture plain;

	if ( !decoding_plain ( file.bytes.data ( ), file.bytes.count ( ), read, why ) )
		return false;

	if ( !convert ( read, layout::RGBA8, plain ) ) {

		why = stock::writer ( ).add ( "the sprite sheet's picture " ).add ( stock::path_name ( file.path ) ).add ( " cannot be turned into RGBA" ).take ( );

		return false;

	}

	sheets.push ( stock::move ( plain ) );

	return true;

}

bool image::decoding_pages ( const picture& from, const stock::list < decoding_file >& held, atlas& cuts, stock::list < picture >& sheets, stock::text& why ) {

	stock::list < stock::text > files;
	const decoding_file& side = held [ 0 ];
	stock::text folder = stock::path_parent ( side.path );

	if ( !atlas_read ( reinterpret_cast < const char* > ( side.bytes.data ( ) ), side.bytes.count ( ), cuts, why ) )
		return false;

	files.push ( side.path );

	for ( const stock::text& one : cuts.more ) {

		stock::text path = stock::path_normalize ( stock::path_join ( folder, one ) );

		if ( files.find ( path ) < 0 )
			files.push ( path );

	}

	for ( int32_t i = 0; i < files.count ( ); i++ ) {

		const decoding_file* file = decoding_held ( held, files [ i ] );
		atlas more;

		if ( !file ) {

			why = stock::writer ( ).add ( "the sprite sheet's file " ).add ( stock::path_name ( files [ i ] ) ).add ( " is not there" ).take ( );

			return false;

		}

		if ( i > 0 && !atlas_read ( reinterpret_cast < const char* > ( file->bytes.data ( ) ), file->bytes.count ( ), more, why ) )
			return false;

		for ( const stock::text& name : i > 0 ? more.pages : cuts.pages ) {

			const decoding_file* page = decoding_held ( held, stock::path_normalize ( stock::path_join ( stock::path_parent ( files [ i ] ), name ) ) );

			if ( !page )
				sheets.push ( from );
			else if ( !decoding_page ( *page, sheets, why ) )
				return false;

		}

		if ( i > 0 && !atlas_join ( cuts, more, why ) )
			return false;

	}

	return true;

}

bool image::decoding_atlas ( const picture& from, const char* value, const stock::list < decoding_file >* held, picture& out, stock::text& why ) {

	stock::text named ( value );
	int32_t comma = named.find ( "," );
	atlas cuts;
	stock::list < picture > sheets;
	aseprite_file file;
	aseprite_sheet sheet;

	if ( !held || held->empty ( ) || held->data ( ) [ 0 ].bytes.empty ( ) ) {

		why = stock::writer ( ).add ( "there is no sprite sheet file " ).add ( named.part ( 0, comma < 0 ? named.size ( ) : comma ) ).add ( " beside the picture" ).take ( );

		return false;

	}

	if ( !decoding_pages ( from, *held, cuts, sheets, why ) )
		return false;

	if ( comma >= 0 )
		return atlas_picture ( cuts, sheets.data ( ), sheets.count ( ), named.part ( comma + 1, named.size ( ) - comma - 1 ).get ( ), out, why );

	if ( !atlas_frames ( cuts, sheets.data ( ), sheets.count ( ), file, why ) || !aseprite_sheet_make ( file, -1, sheet, why ) )
		return false;

	out = stock::move ( sheet.pixels );

	return true;

}

bool image::decoding_frames ( const uint8_t* bytes, int64_t size, aseprite_file& out, stock::text& why ) {

	if ( gif_is ( bytes, size ) )
		return gif_read ( bytes, size, out, why );

	if ( webp_is ( bytes, size ) )
		return webp_frames ( bytes, size, out, why );

	if ( ktx_is ( bytes, size ) )
		return ktx_frames ( bytes, size, out, why );

	if ( basis_files_is ( bytes, size ) )
		return basis_files_frames ( bytes, size, out, why );

	return aseprite_read ( bytes, size, out, why );

}

bool image::decoding_sheet ( const uint8_t* bytes, int64_t size, const decoding_part& part, picture& out, stock::text& why ) {

	aseprite_file file;

	if ( !decoding_frames ( bytes, size, file, why ) )
		return false;

	int32_t only = -1;

	if ( part.key == "layer" ) {

		only = aseprite_layer_named ( file, part.value.get ( ) );

		if ( only < 0 ) {

			why = stock::writer ( ).add ( "the file has no layer named " ).add ( part.value ).take ( );

			return false;

		}

	}

	if ( part.key == "slice" )
		return aseprite_slice_picture ( file, part.value.get ( ), only, out, why );

	aseprite_sheet sheet;

	if ( !aseprite_sheet_make ( file, only, sheet, why ) )
		return false;

	out = stock::move ( sheet.pixels );

	return true;

}

bool image::decoding_plain ( const uint8_t* bytes, int64_t size, picture& out, stock::text& why ) {

	const decoding_reader readers [ ] = { png_read, jpeg_read, webp_read, hdr_read, exr_read, dds_read, ktx_read, ktx_older_read, basis_files_read, pressed_read, bmp_read, tiff_read, iff_read, pcx_read, tga_read, pict_read };
	status read = status::NOT_THIS_FORMAT;

	if ( ink::svg_is ( bytes, size ) )
		return ink::svg_picture ( bytes, size, 0, out, why );

	for ( decoding_reader one : readers )
		if ( read == status::NOT_THIS_FORMAT )
			read = one ( bytes, size, out );

	if ( read == status::OK && !out.empty ( ) )
		return true;

	why = stock::text ( read == status::NOT_THIS_FORMAT ? "the file is not a picture Lathe reads" : stock::writer ( ).add ( "the picture cannot be read: " ).add ( status_name ( read ) ).get ( ) );

	return false;

}

bool image::decoding_numbers ( const char* letters, int32_t* out, int32_t most, int32_t& count ) {

	stock::text all ( letters ? letters : "" );
	int32_t from = 0;

	count = 0;

	for ( int32_t at = 0; at <= all.size ( ); at++ ) {

		if ( at < all.size ( ) && all [ at ] != ',' )
			continue;

		int32_t value = 0;
		stock::scanned got = stock::scan_number ( all.get ( ) + from, at - from, value );

		if ( !got.fine || got.used != at - from || count >= most )
			return false;

		out [ count++ ] = value;
		from = at + 1;

	}

	return count > 0;

}

bool image::decoding_rect ( const picture& from, const char* value, picture& out, stock::text& why ) {

	int32_t numbers [ 4 ] = { 0, 0, 0, 0 };
	int32_t count = 0;

	if ( !decoding_numbers ( value, numbers, 4, count ) || count != 4 ) {

		why = stock::text ( "a rectangle is written as rect=left,top,width,height" );

		return false;

	}

	int32_t left = numbers [ 0 ];
	int32_t top = numbers [ 1 ];
	int32_t wide = numbers [ 2 ];
	int32_t high = numbers [ 3 ];

	if ( left < 0 || top < 0 || wide <= 0 || high <= 0 || left > from.width || top > from.height || wide > from.width - left || high > from.height - top || !out.create ( wide, high, layout::RGBA8 ) ) {

		why = stock::writer ( ).add ( "the rectangle " ).add ( value ).add ( " does not lie inside the " ).number ( from.width ).letter ( 'x' ).number ( from.height ).add ( " picture" ).take ( );

		return false;

	}

	for ( int32_t line = 0; line < high; line++ )
		stock::bytes_copy ( out.row ( line ), from.row ( top + line ) + left * 4, static_cast < int64_t > ( wide ) * 4 );

	return true;

}

bool image::decoding_grid ( const picture& from, const char* value, picture& out, stock::text& why ) {

	int32_t numbers [ 4 ] = { 0, 0, 0, 0 };
	int32_t count = 0;

	if ( !decoding_numbers ( value, numbers, 4, count ) || count < 2 ) {

		why = stock::text ( "a grid is written as grid=tile width,tile height,margin,spacing" );

		return false;

	}

	int32_t wide = numbers [ 0 ];
	int32_t high = numbers [ 1 ];
	int32_t margin = numbers [ 2 ];
	int32_t spacing = numbers [ 3 ];

	if ( wide <= 0 || high <= 0 || margin < 0 || spacing < 0 || wide > DECODING_GRID_MOST || high > DECODING_GRID_MOST || margin > from.width || spacing > from.width ) {

		why = stock::writer ( ).add ( "a grid's tiles must be 1 to " ).number ( DECODING_GRID_MOST ).add ( " pixels with a margin and spacing of 0 or more" ).take ( );

		return false;

	}

	int32_t columns = ( from.width - 2 * margin + spacing ) / ( wide + spacing );
	int32_t rows = ( from.height - 2 * margin + spacing ) / ( high + spacing );

	if ( columns <= 0 || rows <= 0 || !out.create ( columns * wide, rows * high, layout::RGBA8 ) ) {

		why = stock::writer ( ).add ( "a " ).number ( from.width ).letter ( 'x' ).number ( from.height ).add ( " picture holds no " ).number ( wide ).letter ( 'x' ).number ( high ).add ( " tiles" ).take ( );

		return false;

	}

	for ( int32_t row = 0; row < rows; row++ ) {

		for ( int32_t column = 0; column < columns; column++ ) {

			int32_t sx = margin + column * ( wide + spacing );
			int32_t sy = margin + row * ( high + spacing );

			for ( int32_t line = 0; line < high; line++ )
				stock::bytes_copy ( out.row ( row * high + line ) + column * wide * 4, from.row ( sy + line ) + sx * 4, static_cast < int64_t > ( wide ) * 4 );

		}

	}

	return true;

}