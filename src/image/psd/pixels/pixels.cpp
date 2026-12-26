#include "image/psd/pixels/pixels.h"
#include "image/psd/stacking/stacking.h"
#include "image/inks/inks.h"
#include "image/runs/runs.h"
#include "image/transfer/transfer.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool image::psd_rows ( const uint8_t* bytes, int64_t at, int64_t end, int32_t compression, int32_t width, int32_t height, int32_t depth, bool wide, const uint8_t* counts, stock::list < uint8_t >& plane, stock::text& why ) {

	int64_t row = psd_row_bytes ( width, depth );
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

			int64_t used = 0;
			int64_t size = wide ? stock::read_be32 ( counts + y * 4 ) : stock::read_be16 ( counts + y * 2 );

			if ( size > end - at || !runs_unpack ( bytes + at, size, row, plane, used ) ) {

				why = stock::writer ( ).add ( "row " ).number ( y ).add ( " of run-length pixels is damaged" ).take ( );

				return false;

			}

			at += size;

		}

		return true;

	}

	if ( compression != PSD_ZIP && compression != PSD_ZIP_PREDICTED ) {

		why = stock::writer ( ).add ( "pixels are packed in an unknown way " ).number ( compression ).take ( );

		return false;

	}

	stock::inflate_error failed = stock::inflate_zlib ( bytes + at, end - at, plane, stock::min < int64_t > ( total, PSD_ZIP_MOST ) );

	if ( failed != stock::inflate_error::NONE || plane.count ( ) != total ) {

		why = stock::writer ( ).add ( "zipped pixels do not inflate: " ).add ( stock::inflate_error_name ( failed ) ).take ( );

		return false;

	}

	if ( compression == PSD_ZIP_PREDICTED ) {

		stock::list < uint8_t > loose;

		for ( int32_t y = 0; y < height; y++ ) {

			uint8_t* line = plane.data ( ) + y * row;

			if ( depth != 16 ) {

				for ( int64_t x = 1; x < row; x++ )
					line [ x ] = static_cast < uint8_t > ( line [ x ] + line [ x - 1 ] );

				if ( depth == 32 )
					psd_unshuffle ( line, width, loose );

			} else {

				for ( int64_t x = 2; x + 1 < row; x += 2 )
					stock::write_be16 ( line + x, static_cast < uint16_t > ( stock::read_be16 ( line + x ) + stock::read_be16 ( line + x - 2 ) ) );

			}

		}

	}

	return true;

}

int64_t image::psd_row_bytes ( int32_t width, int32_t depth ) {

	return ( static_cast < int64_t > ( width ) * depth + 7 ) / 8;

}

void image::psd_unshuffle ( uint8_t* line, int32_t width, stock::list < uint8_t >& loose ) {

	loose.clear ( );
	loose.add ( line, width * 4 );

	for ( int32_t x = 0; x < width; x++ )
		for ( int32_t b = 0; b < 4; b++ )
			line [ x * 4 + b ] = loose [ width * b + x ];

}

void image::psd_narrow ( stock::list < uint8_t >& plane, int32_t depth, bool light ) {

	if ( depth != 16 && depth != 32 )
		return;

	int32_t count = plane.count ( ) / ( depth / 8 );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( depth == 32 ) {

			float value = stock::float_from_bits ( stock::read_be32 ( plane.data ( ) + static_cast < int64_t > ( i ) * 4 ) );

			plane [ i ] = light ? srgb8_from_linear ( value ) : unit_to_8 ( value );

			continue;

		}

		uint32_t value = stock::read_be16 ( plane.data ( ) + i * 2 );

		plane [ i ] = static_cast < uint8_t > ( ( value * 255 + 32767 ) / 65535 );

	}

	plane.cut ( count );

}

void image::psd_spread_bits ( stock::list < uint8_t >& plane, int32_t width, int32_t height ) {

	stock::list < uint8_t > loose;
	int64_t row = psd_row_bytes ( width, 1 );

	loose.resize ( width * height );

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ )
			loose [ y * width + x ] = ( plane.data ( ) [ y * row + x / 8 ] >> ( 7 - x % 8 ) & 1 ) != 0 ? 0 : 255;

	plane = stock::move ( loose );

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

	psd_narrow ( plane, file.depth, channel.id >= 0 );

	return true;

}

void image::psd_color ( const psd_file& file, const uint8_t* const* planes, int64_t at, uint8_t* out ) {

	uint8_t given [ PSD_COLORS_MOST ] = { };
	float linear [ 3 ] = { };

	for ( int32_t c = 0; c < psd_colors ( file ); c++ )
		given [ c ] = planes [ c ] ? planes [ c ] [ at ] : 0;

	out [ 3 ] = planes [ PSD_COLORS_MOST ] ? planes [ PSD_COLORS_MOST ] [ at ] : 255;

	if ( file.mode == PSD_MODE_RGB ) {

		stock::bytes_copy ( out, given, 3 );

	} else if ( file.mode == PSD_MODE_INDEXED ) {

		stock::bytes_copy ( out, file.palette [ given [ 0 ] ], 3 );

		if ( given [ 0 ] == file.transparent )
			out [ 3 ] = 0;

	} else if ( file.mode == PSD_MODE_LAB ) {

		inks_lab ( static_cast < float > ( given [ 0 ] ) * 100.0f / 255.0f, static_cast < float > ( given [ 1 ] ) - 128.0f, static_cast < float > ( given [ 2 ] ) - 128.0f, linear );

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = srgb8_from_linear ( linear [ c ] );

	} else if ( file.mode == PSD_MODE_CMYK && file.inks.ready ) {

		const float inks [ INKS_COUNT ] = { static_cast < float > ( 255 - given [ 0 ] ) / 255.0f, static_cast < float > ( 255 - given [ 1 ] ) / 255.0f, static_cast < float > ( 255 - given [ 2 ] ) / 255.0f, static_cast < float > ( 255 - given [ 3 ] ) / 255.0f };

		inks_linear ( file.inks, inks, linear );

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = srgb8_from_linear ( linear [ c ] );

	} else if ( file.mode == PSD_MODE_CMYK ) {

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = static_cast < uint8_t > ( ( given [ c ] * given [ 3 ] + 127 ) / 255 );

	} else {

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = given [ 0 ];

	}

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

		why = stock::writer ( ).add ( "layer " ).add ( one.name ).add ( " holds no pixels" ).take ( );

		return false;

	}

	stock::list < uint8_t > planes [ PSD_COLORS_MOST + 1 ];
	const uint8_t* found [ PSD_COLORS_MOST + 1 ] = { };
	int32_t colors = psd_colors ( file );

	for ( const psd_channel& channel : one.channels ) {

		int32_t slot = channel.id == PSD_ALPHA ? PSD_COLORS_MOST : channel.id >= 0 && channel.id < colors ? channel.id : -1;

		if ( slot < 0 || found [ slot ] )
			continue;

		if ( !psd_plane ( file, bytes, channel, width, height, planes [ slot ], why ) ) {

			why = stock::writer ( ).add ( "layer " ).add ( one.name ).add ( ": " ).add ( why ).take ( );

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
		psd_color ( file, found, i, out.pixels + i * 4 );

	return psd_masked ( file, bytes, layer, one.left, one.top, out, why );

}

bool image::psd_masked ( const psd_file& file, const uint8_t* bytes, int32_t layer, int32_t left, int32_t top, picture& onto, stock::text& why ) {

	const psd_layer& one = file.layers [ layer ];
	const psd_mask& mask = one.mask;
	int32_t width = mask.right - mask.left;
	int32_t height = mask.bottom - mask.top;
	stock::list < uint8_t > plane;

	if ( !mask.given || mask.off )
		return true;

	if ( static_cast < int64_t > ( width ) * height > PSD_PIXELS_MOST ) {

		why = stock::writer ( ).add ( "the mask of layer " ).add ( one.name ).add ( " is larger than Lathe reads" ).take ( );

		return false;

	}

	for ( const psd_channel& channel : one.channels ) {

		if ( channel.id != PSD_MASK || width == 0 || height == 0 || !plane.empty ( ) )
			continue;

		if ( !psd_plane ( file, bytes, channel, width, height, plane, why ) ) {

			why = stock::writer ( ).add ( "the mask of layer " ).add ( one.name ).add ( ": " ).add ( why ).take ( );

			return false;

		}

	}

	if ( plane.empty ( ) && width > 0 && height > 0 )
		return true;

	for ( int32_t y = 0; y < onto.height; y++ ) {

		int64_t row = static_cast < int64_t > ( y ) + top - mask.top;
		uint8_t* to = onto.row ( y );

		for ( int32_t x = 0; x < onto.width; x++ ) {

			int64_t column = static_cast < int64_t > ( x ) + left - mask.left;
			int32_t shown = row >= 0 && row < height && column >= 0 && column < width ? plane.data ( ) [ row * width + column ] : mask.outside;

			shown = 255 - ( ( 255 - shown ) * mask.density + 127 ) / 255;
			to [ x * 4 + 3 ] = static_cast < uint8_t > ( ( to [ x * 4 + 3 ] * shown + 127 ) / 255 );

		}

	}

	return true;

}

int32_t image::psd_merged_alpha ( const psd_file& file ) {

	int32_t colors = psd_colors ( file );

	if ( file.merged_alpha )
		return file.channels > colors ? colors : -1;

	for ( int32_t c = colors; c < file.channels; c++ )
		if ( ( file.spots >> ( c - colors ) & 1 ) == 0 )
			return c;

	return -1;

}

bool image::psd_merged_planes ( const psd_file& file, const uint8_t* bytes, int32_t alpha, stock::list < uint8_t >* planes, stock::text& why ) {

	int64_t at = file.merged_at;
	int64_t end = file.end;
	int32_t compression = stock::read_be16 ( bytes + at );
	int32_t colors = psd_colors ( file );
	int64_t whole = psd_row_bytes ( file.width, file.depth ) * file.height;
	int64_t entry = file.version == 2 ? 4 : 2;
	stock::list < uint8_t > all;

	at += 2;

	const uint8_t* counts = bytes + at;
	int64_t data = at;

	if ( compression == PSD_RLE ) {

		data += static_cast < int64_t > ( file.channels ) * file.height * entry;

		if ( data > end )
			return psd_fail ( at, "the merged image's row lengths run past the end of the file", why );

	} else if ( compression != PSD_RAW && !psd_rows ( bytes, at, end, compression, file.width, file.height * file.channels, file.depth, false, nullptr, all, why ) ) {

		return psd_fail ( at, stock::writer ( ).add ( "the merged image is damaged: " ).add ( why ).get ( ), why );

	}

	for ( int32_t c = 0; c < file.channels; c++ ) {

		stock::list < uint8_t >* into = c < colors ? planes + c : c == alpha ? planes + PSD_COLORS_MOST : nullptr;

		if ( compression == PSD_RLE ) {

			if ( into && !psd_rows ( bytes, data, end, PSD_RLE, file.width, file.height, file.depth, file.version == 2, counts, *into, why ) )
				return psd_fail ( data, stock::writer ( ).add ( "the merged image is damaged: " ).add ( why ).get ( ), why );

			for ( int32_t y = 0; y < file.height; y++, counts += entry )
				data += entry == 4 ? stock::read_be32 ( counts ) : stock::read_be16 ( counts );

			data = stock::min ( data, end );

		} else if ( compression == PSD_RAW ) {

			if ( into && ( at + c * whole > end || !psd_rows ( bytes, at + c * whole, end, PSD_RAW, file.width, file.height, file.depth, false, nullptr, *into, why ) ) )
				return psd_fail ( at, "the merged image's raw pixels run past the end of the file", why );

		} else if ( into ) {

			into->add ( all.data ( ) + c * whole, static_cast < int32_t > ( whole ) );

		}

	}

	return true;

}

bool image::psd_merged_picture ( const psd_file& file, const uint8_t* bytes, picture& out, stock::text& why ) {

	bool layered = false;
	int32_t alpha = psd_merged_alpha ( file );
	stock::list < uint8_t > planes [ PSD_COLORS_MOST + 1 ];
	const uint8_t* found [ PSD_COLORS_MOST + 1 ] = { };

	for ( const psd_layer& one : file.layers )
		layered = layered || ( psd_pixel_layer ( one ) && !psd_empty ( one ) );

	if ( !file.merged_real && layered )
		return psd_compose ( file, bytes, out, why );

	if ( !psd_merged_planes ( file, bytes, alpha, planes, why ) )
		return false;

	if ( file.depth == 32 )
		return psd_merged_light ( file, planes, alpha >= 0, out, why );

	for ( int32_t c = 0; c <= PSD_COLORS_MOST; c++ ) {

		if ( planes [ c ].empty ( ) )
			continue;

		if ( file.depth == 1 )
			psd_spread_bits ( planes [ c ], file.width, file.height );

		psd_narrow ( planes [ c ], file.depth, false );
		found [ c ] = planes [ c ].data ( );

	}

	if ( !out.create ( file.width, file.height, layout::RGBA8 ) ) {

		why = stock::text ( "there is no memory for the merged image" );

		return false;

	}

	int64_t count = static_cast < int64_t > ( file.width ) * file.height;

	for ( int64_t i = 0; i < count; i++ )
		psd_color ( file, found, i, out.pixels + i * 4 );

	if ( file.merged_alpha && alpha >= 0 && ( file.mode == PSD_MODE_RGB || file.mode == PSD_MODE_GRAY ) )
		psd_unwhite ( out );

	return true;

}

bool image::psd_merged_light ( const psd_file& file, const stock::list < uint8_t >* planes, bool alpha, picture& out, stock::text& why ) {

	int32_t colors = psd_colors ( file );

	if ( !out.create ( file.width, file.height, layout::RGBA32F ) ) {

		why = stock::text ( "there is no memory for the merged image" );

		return false;

	}

	out.srgb = false;

	int64_t count = static_cast < int64_t > ( file.width ) * file.height;

	for ( int64_t i = 0; i < count; i++ ) {

		for ( int32_t c = 0; c < 4; c++ ) {

			const stock::list < uint8_t >& plane = planes [ c == 3 ? PSD_COLORS_MOST : colors == 1 ? 0 : c ];
			float value = c == 3 && !alpha ? 1.0f : stock::float_from_bits ( stock::read_be32 ( plane.data ( ) + i * 4 ) );

			store_float ( out.pixels + i * 16 + c * 4, value );

		}

	}

	return true;

}

void image::psd_unwhite ( picture& of ) {

	int64_t count = static_cast < int64_t > ( of.width ) * of.height;

	for ( int64_t i = 0; i < count; i++ ) {

		const uint8_t* pixel = of.pixels + i * 4;

		if ( stock::min ( stock::min ( pixel [ 0 ], pixel [ 1 ] ), pixel [ 2 ] ) + PSD_WHITE_ROOM < 255 - pixel [ 3 ] )
			return;

	}

	for ( int64_t i = 0; i < count; i++ ) {

		uint8_t* pixel = of.pixels + i * 4;
		int32_t alpha = pixel [ 3 ];

		if ( alpha == 0 || alpha == 255 )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = static_cast < uint8_t > ( stock::clamp ( ( ( pixel [ c ] + alpha - 255 ) * 255 + alpha / 2 ) / alpha, 0, 255 ) );

	}

}