#include "image/psd/pixels/pixels.h"
#include "image/blending/blending.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool image::psd_unpack ( const uint8_t* from, int64_t size, int64_t want, stock::list < uint8_t >& out ) {

	int64_t start = out.count ( );
	int64_t at = 0;

	while ( out.count ( ) - start < want && at < size ) {

		int32_t head = static_cast < int8_t > ( from [ at++ ] );

		if ( head >= 0 ) {

			int64_t count = head + 1;

			if ( at + count > size || out.count ( ) - start + count > want )
				return false;

			out.add ( from + at, static_cast < int32_t > ( count ) );
			at += count;

		} else if ( head != -128 ) {

			int64_t count = 1 - head;

			if ( at >= size || out.count ( ) - start + count > want )
				return false;

			uint8_t value = from [ at++ ];

			for ( int64_t i = 0; i < count; i++ )
				out.push ( value );

		}

	}

	return out.count ( ) - start == want;

}

bool image::psd_rows ( const uint8_t* bytes, int64_t at, int64_t end, int32_t compression, int32_t width, int32_t height, int32_t depth, bool wide, const uint8_t* counts, stock::list < uint8_t >& plane, stock::text& why ) {

	int64_t row = static_cast < int64_t > ( width ) * ( depth / 8 );
	int64_t total = row * height;

	plane.clear ( );

	if ( total == 0 )
		return true;

	if ( compression == PSD_RAW ) {

		if ( total > end - at ) {

			why = stock::text ( "raw pixels run past their data" );

			return false;

		}

		plane.add ( bytes + at, static_cast < int32_t > ( total ) );

		return true;

	}

	if ( compression == PSD_RLE ) {

		for ( int32_t y = 0; y < height; y++ ) {

			int64_t size = wide ? stock::read_be32 ( counts + y * 4 ) : stock::read_be16 ( counts + y * 2 );

			if ( size > end - at || !psd_unpack ( bytes + at, size, row, plane ) ) {

				why = stock::text ( stock::writer ( ).add ( "row " ).number ( y ).add ( " of run-length pixels is damaged" ).get ( ) );

				return false;

			}

			at += size;

		}

		return true;

	}

	if ( compression != PSD_ZIP && compression != PSD_ZIP_PREDICTED ) {

		why = stock::text ( stock::writer ( ).add ( "pixels are packed in an unknown way " ).number ( compression ).get ( ) );

		return false;

	}

	stock::inflate_error failed = stock::inflate_zlib ( bytes + at, end - at, plane, stock::min < int64_t > ( total, PSD_ZIP_MOST ) );

	if ( failed != stock::inflate_error::NONE || plane.count ( ) != total ) {

		why = stock::text ( stock::writer ( ).add ( "zipped pixels do not inflate: " ).add ( stock::inflate_error_name ( failed ) ).get ( ) );

		return false;

	}

	if ( compression == PSD_ZIP_PREDICTED ) {

		for ( int32_t y = 0; y < height; y++ ) {

			uint8_t* line = plane.data ( ) + y * row;

			if ( depth == 8 ) {

				for ( int64_t x = 1; x < row; x++ )
					line [ x ] = static_cast < uint8_t > ( line [ x ] + line [ x - 1 ] );

			} else {

				for ( int64_t x = 2; x + 1 < row; x += 2 )
					stock::write_be16 ( line + x, static_cast < uint16_t > ( stock::read_be16 ( line + x ) + stock::read_be16 ( line + x - 2 ) ) );

			}

		}

	}

	return true;

}

void image::psd_narrow ( stock::list < uint8_t >& plane, int32_t depth ) {

	if ( depth != 16 )
		return;

	int32_t count = plane.count ( ) / 2;

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t value = stock::read_be16 ( plane.data ( ) + i * 2 );

		plane [ i ] = static_cast < uint8_t > ( ( value * 255 + 32767 ) / 65535 );

	}

	plane.cut ( count );

}

bool image::psd_plane ( const psd_file& file, const uint8_t* bytes, const psd_channel& channel, int32_t width, int32_t height, stock::list < uint8_t >& plane, stock::text& why ) {

	int64_t at = channel.at;
	int64_t end = channel.at + channel.length;

	if ( channel.length < 2 ) {

		why = stock::text ( "a channel has no compression mark" );

		return false;

	}

	int32_t compression = stock::read_be16 ( bytes + at );
	const uint8_t* counts = nullptr;

	at += 2;

	if ( compression == PSD_RLE ) {

		int64_t table = static_cast < int64_t > ( height ) * ( file.version == 2 ? 4 : 2 );

		if ( table > end - at ) {

			why = stock::text ( "a channel's row lengths run past its data" );

			return false;

		}

		counts = bytes + at;
		at += table;

	}

	if ( !psd_rows ( bytes, at, end, compression, width, height, file.depth, file.version == 2, counts, plane, why ) )
		return false;

	psd_narrow ( plane, file.depth );

	return true;

}

void image::psd_color ( const psd_file& file, const uint8_t* const* planes, int64_t at, bool alpha, uint8_t* out ) {

	if ( file.mode == PSD_MODE_RGB ) {

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = planes [ c ] ? planes [ c ] [ at ] : 0;

	} else if ( file.mode == PSD_MODE_GRAY ) {

		uint8_t value = planes [ 0 ] ? planes [ 0 ] [ at ] : 0;

		out [ 0 ] = value;
		out [ 1 ] = value;
		out [ 2 ] = value;

	} else {

		uint8_t index = planes [ 0 ] ? planes [ 0 ] [ at ] : 0;

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = file.palette [ index ] [ c ];

		if ( index == file.transparent ) {

			out [ 3 ] = 0;

			return;

		}

	}

	out [ 3 ] = alpha && planes [ 3 ] ? planes [ 3 ] [ at ] : 255;

}

bool image::psd_layer_picture ( const psd_file& file, const uint8_t* bytes, int32_t layer, picture& out, stock::text& why ) {

	out.reset ( );

	if ( layer < 0 || layer >= file.layers.count ( ) ) {

		why = stock::text ( "there is no such layer" );

		return false;

	}

	const psd_layer& one = file.layers [ layer ];
	int32_t width = one.right - one.left;
	int32_t height = one.bottom - one.top;

	if ( width <= 0 || height <= 0 || static_cast < int64_t > ( width ) * height > PSD_PIXELS_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "layer " ).add ( one.name ).add ( " holds no pixels" ).get ( ) );

		return false;

	}

	stock::list < uint8_t > planes [ 4 ];
	const uint8_t* found [ 4 ] = { nullptr, nullptr, nullptr, nullptr };
	int32_t colors = file.mode == PSD_MODE_RGB ? 3 : 1;

	for ( const psd_channel& channel : one.channels ) {

		int32_t slot = channel.id == -1 ? 3 : channel.id >= 0 && channel.id < colors ? channel.id : -1;

		if ( slot < 0 || found [ slot ] )
			continue;

		if ( !psd_plane ( file, bytes, channel, width, height, planes [ slot ], why ) ) {

			why = stock::text ( stock::writer ( ).add ( "layer " ).add ( one.name ).add ( ": " ).add ( why ).get ( ) );

			return false;

		}

		found [ slot ] = planes [ slot ].data ( );

	}

	if ( !out.create ( width, height, layout::RGBA8 ) ) {

		why = stock::text ( "there is no memory for the layer" );

		return false;

	}

	int64_t count = static_cast < int64_t > ( width ) * height;

	for ( int64_t i = 0; i < count; i++ )
		psd_color ( file, found, i, true, out.pixels + i * 4 );

	return true;

}

bool image::psd_merged_picture ( const psd_file& file, const uint8_t* bytes, picture& out, stock::text& why ) {

	bool layered = false;

	for ( const psd_layer& one : file.layers )
		layered = layered || ( psd_pixel_layer ( one ) && one.right > one.left && one.bottom > one.top );

	if ( !file.merged_real && layered )
		return psd_compose ( file, bytes, -1, out, why );

	int64_t at = file.merged_at;
	int64_t end = file.end;
	int32_t compression = stock::read_be16 ( bytes + at );
	int32_t colors = file.mode == PSD_MODE_RGB ? 3 : 1;
	bool alpha = file.merged_alpha && file.channels > colors;
	int32_t wanted = alpha ? colors + 1 : colors;
	int64_t row = static_cast < int64_t > ( file.width ) * ( file.depth / 8 );
	int32_t entry = file.version == 2 ? 4 : 2;
	stock::list < uint8_t > planes [ 4 ];
	const uint8_t* found [ 4 ] = { nullptr, nullptr, nullptr, nullptr };

	at += 2;

	if ( compression == PSD_RLE ) {

		int64_t table = static_cast < int64_t > ( file.channels ) * file.height * entry;

		if ( table > end - at )
			return psd_fail ( at, "the merged image's row lengths run past the end of the file", why );

		const uint8_t* counts = bytes + at;
		int64_t data = at + table;

		for ( int32_t c = 0; c < wanted; c++ ) {

			if ( !psd_rows ( bytes, data, end, PSD_RLE, file.width, file.height, file.depth, file.version == 2, counts + static_cast < int64_t > ( c ) * file.height * entry, planes [ c ], why ) )
				return psd_fail ( data, stock::writer ( ).add ( "the merged image is damaged: " ).add ( why ).get ( ), why );

			for ( int32_t y = 0; y < file.height; y++ )
				data += entry == 4 ? stock::read_be32 ( counts + ( static_cast < int64_t > ( c ) * file.height + y ) * 4 ) : stock::read_be16 ( counts + ( static_cast < int64_t > ( c ) * file.height + y ) * 2 );

		}

	} else if ( compression == PSD_RAW ) {

		for ( int32_t c = 0; c < wanted; c++ )
			if ( !psd_rows ( bytes, at + c * row * file.height, end, PSD_RAW, file.width, file.height, file.depth, false, nullptr, planes [ c ], why ) )
				return psd_fail ( at, "the merged image's raw pixels run past the end of the file", why );

	} else {

		stock::list < uint8_t > all;

		if ( !psd_rows ( bytes, at, end, compression, file.width, file.height * file.channels, file.depth, false, nullptr, all, why ) )
			return psd_fail ( at, stock::writer ( ).add ( "the merged image is damaged: " ).add ( why ).get ( ), why );

		for ( int32_t c = 0; c < wanted; c++ )
			planes [ c ].add ( all.data ( ) + c * row * file.height, static_cast < int32_t > ( row * file.height ) );

	}

	for ( int32_t c = 0; c < wanted; c++ ) {

		psd_narrow ( planes [ c ], file.depth );
		found [ c == colors ? 3 : c ] = planes [ c ].data ( );

	}

	if ( !out.create ( file.width, file.height, layout::RGBA8 ) ) {

		why = stock::text ( "there is no memory for the merged image" );

		return false;

	}

	int64_t count = static_cast < int64_t > ( file.width ) * file.height;

	for ( int64_t i = 0; i < count; i++ )
		psd_color ( file, found, i, alpha, out.pixels + i * 4 );

	return true;

}

bool image::psd_inside ( const psd_file& file, int32_t layer, int32_t group ) {

	if ( group < 0 )
		return true;

	for ( int32_t hops = 0; layer >= 0 && layer < file.layers.count ( ) && hops < PSD_LAYERS_MOST; hops++ ) {

		layer = file.layers [ layer ].parent;

		if ( layer == group )
			return true;

	}

	return false;

}

bool image::psd_compose ( const psd_file& file, const uint8_t* bytes, int32_t group, picture& out, stock::text& why ) {

	picture base;
	int32_t base_left = 0;
	int32_t base_top = 0;
	bool base_shown = false;

	if ( !out.create ( file.width, file.height, layout::RGBA8 ) ) {

		why = stock::text ( "there is no memory for the canvas" );

		return false;

	}

	for ( int32_t i = 0; i < file.layers.count ( ); i++ ) {

		const psd_layer& one = file.layers [ i ];

		if ( !psd_pixel_layer ( one ) || !psd_inside ( file, i, group ) )
			continue;

		bool shown = psd_shown ( file, i );
		bool empty = one.right <= one.left || one.bottom <= one.top;
		picture pixels;

		if ( !empty && ( shown || one.clipping == 0 ) && !psd_layer_picture ( file, bytes, i, pixels, why ) )
			return false;

		if ( one.clipping == 0 ) {

			base = pixels;
			base_left = one.left;
			base_top = one.top;
			base_shown = shown && !empty;

		} else {

			if ( !base_shown || !shown || empty )
				continue;

			for ( int32_t y = 0; y < pixels.height; y++ ) {

				for ( int32_t x = 0; x < pixels.width; x++ ) {

					int64_t bx = static_cast < int64_t > ( x ) + one.left - base_left;
					int64_t by = static_cast < int64_t > ( y ) + one.top - base_top;
					uint32_t under = bx >= 0 && by >= 0 && bx < base.width && by < base.height ? base.row ( static_cast < int32_t > ( by ) ) [ bx * 4 + 3 ] : 0;
					uint8_t* alpha = pixels.row ( y ) + x * 4 + 3;

					*alpha = static_cast < uint8_t > ( ( *alpha * under + 127 ) / 255 );

				}

			}

		}

		if ( !shown || empty )
			continue;

		float opacity = static_cast < float > ( one.opacity ) / 255.0f;

		for ( int32_t up = one.parent, hops = 0; up >= 0 && up < file.layers.count ( ) && hops < PSD_LAYERS_MOST; up = file.layers [ up ].parent, hops++ )
			opacity *= static_cast < float > ( file.layers [ up ].opacity ) / 255.0f;

		blending_draw ( out, pixels, one.left, one.top, one.blend, opacity );

	}

	return true;

}

bool image::psd_part_picture ( const psd_file& file, const uint8_t* bytes, int32_t layer, picture& out, stock::text& why ) {

	if ( layer < 0 || layer >= file.layers.count ( ) ) {

		why = stock::text ( "there is no such layer" );

		return false;

	}

	if ( psd_pixel_layer ( file.layers [ layer ] ) )
		return psd_layer_picture ( file, bytes, layer, out, why );

	int64_t left = file.width;
	int64_t top = file.height;
	int64_t right = 0;
	int64_t bottom = 0;

	for ( int32_t i = 0; i < file.layers.count ( ); i++ ) {

		const psd_layer& one = file.layers [ i ];

		if ( !psd_pixel_layer ( one ) || !psd_inside ( file, i, layer ) || one.right <= one.left || one.bottom <= one.top )
			continue;

		left = stock::min < int64_t > ( left, stock::max ( 0, one.left ) );
		top = stock::min < int64_t > ( top, stock::max ( 0, one.top ) );
		right = stock::max < int64_t > ( right, stock::min ( file.width, one.right ) );
		bottom = stock::max < int64_t > ( bottom, stock::min ( file.height, one.bottom ) );

	}

	picture canvas;

	if ( right <= left || bottom <= top ) {

		why = stock::text ( stock::writer ( ).add ( "group " ).add ( file.layers [ layer ].name ).add ( " holds no pixels on the canvas" ).get ( ) );

		return false;

	}

	if ( !psd_compose ( file, bytes, layer, canvas, why ) || !out.create ( static_cast < int32_t > ( right - left ), static_cast < int32_t > ( bottom - top ), layout::RGBA8 ) )
		return false;

	for ( int32_t y = 0; y < out.height; y++ )
		stock::bytes_copy ( out.row ( y ), canvas.row ( static_cast < int32_t > ( top ) + y ) + left * 4, static_cast < int64_t > ( out.width ) * 4 );

	return true;

}

bool image::psd_picture ( const uint8_t* bytes, int64_t size, const char* layer, picture& out, stock::text& why ) {

	psd_file file;

	if ( !psd_read ( bytes, size, file, why ) )
		return false;

	if ( !layer || !layer [ 0 ] )
		return psd_merged_picture ( file, bytes, out, why );

	int32_t found = psd_layer_named ( file, layer );

	if ( found < 0 ) {

		why = stock::text ( stock::writer ( ).add ( "the file has no layer named " ).add ( layer ).get ( ) );

		return false;

	}

	return psd_part_picture ( file, bytes, found, out, why );

}