#include "image/exr/reading/reading.h"
#include "image/exr/chroma/chroma.h"
#include "image/exr/unpacking/unpacking.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

bool image::exr_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 4 && stock::read_le32 ( bytes ) == EXR_MAGIC;

}

image::status image::exr_read ( const uint8_t* bytes, int64_t size, picture& into ) {

	exr_reader in;

	into.reset ( );

	if ( !exr_is ( bytes, size ) )
		return status::NOT_THIS_FORMAT;

	if ( size < EXR_HEAD )
		return status::TRUNCATED;

	in.bytes = bytes;
	in.size = size;
	in.at = EXR_HEAD;
	in.flags = stock::read_le32 ( bytes + 4 );

	if ( ( in.flags & 255 ) != 2 )
		return status::UNSUPPORTED;

	bool several = ( in.flags & EXR_PARTS ) != 0;

	do {

		exr_part part;
		status read = exr_header ( in, part );

		if ( read != status::OK )
			return read;

		in.parts.push ( stock::move ( part ) );

		if ( in.at >= size || in.parts.count ( ) > EXR_PARTS_MOST )
			return in.at >= size ? status::TRUNCATED : status::TOO_LARGE;

	} while ( several && bytes [ in.at ] != 0 );

	int64_t table = in.at + ( several ? 1 : 0 );

	for ( int32_t i = 0; i < in.parts.count ( ); i++ ) {

		const exr_part& part = in.parts [ i ];
		int64_t chunks = part.chunks > 0 ? part.chunks : exr_chunk_count ( part );

		if ( !part.deep )
			return exr_pixels ( in, i, table, into );

		if ( chunks > ( size - table ) / 8 )
			return status::TRUNCATED;

		table += chunks * 8;

	}

	return status::UNSUPPORTED;

}

bool image::exr_word ( exr_reader& in, stock::text& out ) {

	int64_t end = in.at;

	while ( end < in.size && in.bytes [ end ] != 0 && end - in.at <= EXR_NAME_MOST )
		end++;

	if ( end >= in.size || in.bytes [ end ] != 0 )
		return false;

	out = stock::text ( reinterpret_cast < const char* > ( in.bytes + in.at ), static_cast < int32_t > ( end - in.at ) );
	in.at = end + 1;

	return true;

}

image::status image::exr_header ( exr_reader& in, exr_part& out ) {

	out.tiled = ( in.flags & EXR_TILED ) != 0;
	out.deep = ( in.flags & EXR_DEEP ) != 0;

	while ( true ) {

		stock::text name;
		stock::text kind;

		if ( !exr_word ( in, name ) )
			return status::TRUNCATED;

		if ( name.empty ( ) )
			break;

		if ( !exr_word ( in, kind ) || in.size - in.at < 4 )
			return status::TRUNCATED;

		uint32_t length = stock::read_le32 ( in.bytes + in.at );

		in.at += 4;

		if ( length > in.size - in.at )
			return status::TRUNCATED;

		const uint8_t* value = in.bytes + in.at;
		int32_t size = static_cast < int32_t > ( length );
		bool fine = true;

		in.at += length;

		if ( name == "channels" ) {

			status read = exr_channels ( value, size, out );

			if ( read != status::OK )
				return read;

		} else if ( name == "compression" ) {

			fine = size == 1;
			out.packing = fine ? value [ 0 ] : -1;

		} else if ( name == "dataWindow" ) {

			fine = size == 16 && exr_box_read ( value, out.data );

		} else if ( name == "displayWindow" ) {

			fine = size == 16 && exr_box_read ( value, out.shown );

		} else if ( name == "tiles" ) {

			fine = size == 9 && stock::read_le32 ( value ) - 1 < PICTURE_MOST_SIDE && stock::read_le32 ( value + 4 ) - 1 < PICTURE_MOST_SIDE && ( value [ 8 ] & 15 ) <= EXR_LEVELS_BOTH_WAYS;

			if ( fine ) {

				out.tile_width = static_cast < int32_t > ( stock::read_le32 ( value ) );
				out.tile_height = static_cast < int32_t > ( stock::read_le32 ( value + 4 ) );
				out.levels = value [ 8 ] & 15;
				out.rounds_up = value [ 8 ] >> 4 != 0;

			}

		} else if ( name == "chromaticities" && size == 32 ) {

			for ( int32_t i = 0; i < 8; i++ )
				out.primaries [ i ] = load_float ( value + i * 4 );

		} else if ( name == "chunkCount" ) {

			fine = size == 4 && stock::read_le32 ( value ) <= in.size / 8;
			out.chunks = fine ? static_cast < int32_t > ( stock::read_le32 ( value ) ) : 0;

		} else if ( name == "type" && kind == "string" ) {

			stock::text said ( reinterpret_cast < const char* > ( value ), size );

			out.tiled = said == "tiledimage" || said == "deeptile";
			out.deep = said == "deepscanline" || said == "deeptile";

		}

		if ( !fine )
			return status::BAD_HEADER;

	}

	if ( out.channels.empty ( ) || out.packing < 0 || out.data.width == 0 || out.shown.width == 0 || ( out.tiled && out.tile_width == 0 ) )
		return status::BAD_HEADER;

	return status::OK;

}

image::status image::exr_channels ( const uint8_t* bytes, int32_t size, exr_part& out ) {

	exr_reader in;

	in.bytes = bytes;
	in.size = size;
	out.channels.clear ( );

	while ( true ) {

		exr_channel made;

		if ( !exr_word ( in, made.name ) )
			return status::BAD_HEADER;

		if ( made.name.empty ( ) )
			return status::OK;

		if ( in.size - in.at < 16 )
			return status::BAD_HEADER;

		uint32_t kind = stock::read_le32 ( bytes + in.at );
		uint32_t x_step = stock::read_le32 ( bytes + in.at + 8 );
		uint32_t y_step = stock::read_le32 ( bytes + in.at + 12 );

		if ( kind > 2 || x_step - 1 >= PICTURE_MOST_SIDE || y_step - 1 >= PICTURE_MOST_SIDE )
			return status::BAD_HEADER;

		if ( out.channels.count ( ) >= EXR_CHANNELS_MOST )
			return status::TOO_LARGE;

		made.kind = static_cast < exr_sample > ( kind );
		made.logarithmic = bytes [ in.at + 4 ] != 0;
		made.x_step = static_cast < int32_t > ( x_step );
		made.y_step = static_cast < int32_t > ( y_step );
		in.at += 16;
		out.channels.push ( stock::move ( made ) );

	}

}

bool image::exr_box_read ( const uint8_t* bytes, exr_box& out ) {

	int64_t ends [ 4 ];

	for ( int32_t i = 0; i < 4; i++ ) {

		ends [ i ] = static_cast < int32_t > ( stock::read_le32 ( bytes + i * 4 ) );

		if ( ends [ i ] < -EXR_SPAN_MOST || ends [ i ] > EXR_SPAN_MOST )
			return false;

	}

	out.x = static_cast < int32_t > ( ends [ 0 ] );
	out.y = static_cast < int32_t > ( ends [ 1 ] );
	out.width = static_cast < int32_t > ( ends [ 2 ] - ends [ 0 ] + 1 );
	out.height = static_cast < int32_t > ( ends [ 3 ] - ends [ 1 ] + 1 );

	return out.width > 0 && out.height > 0;

}

int32_t image::exr_lines ( int32_t packing ) {

	const int32_t lines [ EXR_PACKINGS ] = { 1, 1, 1, 16, 32, 16, 32, 32, 32, 256 };

	return lines [ packing ];

}

int32_t image::exr_level_side ( int32_t side, int32_t level, bool rounds_up ) {

	int32_t left = rounds_up ? static_cast < int32_t > ( ( static_cast < int64_t > ( side ) + ( 1ll << level ) - 1 ) >> level ) : side >> level;

	return stock::max ( left, 1 );

}

int32_t image::exr_level_count ( int32_t side, bool rounds_up ) {

	int32_t count = 1;

	while ( exr_level_side ( side, count - 1, rounds_up ) > 1 )
		count++;

	return count;

}

int64_t image::exr_chunk_count ( const exr_part& part ) {

	if ( !part.tiled ) {

		int32_t lines = part.packing < EXR_PACKINGS ? exr_lines ( part.packing ) : 1;

		return ( part.data.height + lines - 1 ) / lines;

	}

	int32_t wide_levels = part.levels == EXR_LEVELS_ONE ? 1 : exr_level_count ( part.levels == EXR_LEVELS_BOTH_WAYS ? part.data.width : stock::max ( part.data.width, part.data.height ), part.rounds_up );
	int32_t high_levels = part.levels == EXR_LEVELS_BOTH_WAYS ? exr_level_count ( part.data.height, part.rounds_up ) : 1;
	int64_t total = 0;

	for ( int32_t high = 0; high < high_levels; high++ ) {

		for ( int32_t wide = 0; wide < wide_levels; wide++ ) {

			int64_t across = exr_level_side ( part.data.width, wide, part.rounds_up );
			int64_t down = exr_level_side ( part.data.height, part.levels == EXR_LEVELS_BOTH_WAYS ? high : wide, part.rounds_up );

			total += ( ( across + part.tile_width - 1 ) / part.tile_width ) * ( ( down + part.tile_height - 1 ) / part.tile_height );

		}

	}

	return total;

}

image::status image::exr_pixels ( exr_reader& in, int32_t which, int64_t table, picture& into ) {

	const exr_part& part = in.parts [ which ];

	if ( part.packing >= EXR_PACKINGS )
		return status::UNSUPPORTED;

	if ( !size_allowed ( part.data.width, part.data.height ) || !size_allowed ( part.shown.width, part.shown.height ) )
		return status::TOO_LARGE;

	int64_t most = in.size * ( part.packing >= static_cast < int32_t > ( exr_packing::DWAA ) ? EXR_PIXELS_A_BYTE_WAVES : EXR_PIXELS_A_BYTE );
	int64_t chunks = exr_chunk_count ( part );

	if ( static_cast < int64_t > ( part.data.width ) * part.data.height > most || static_cast < int64_t > ( part.shown.width ) * part.shown.height > most || chunks > ( in.size - table ) / 8 )
		return status::TRUNCATED;

	int32_t chosen [ 4 ];
	int32_t shown = exr_pick ( part, chosen );
	int32_t head = ( ( in.flags & EXR_PARTS ) != 0 ? 4 : 0 ) + ( part.tiled ? 16 : 4 );
	picture work;
	stock::list < uint8_t > lines;
	stock::list < uint16_t > curve;
	exr_chroma chroma;
	bool full = part.data.x <= part.shown.x && part.data.y <= part.shown.y && part.data.x + part.data.width >= part.shown.x + part.shown.width && part.data.y + part.data.height >= part.shown.y + part.shown.height;

	if ( shown == 0 )
		return status::UNSUPPORTED;

	bool colored = chroma_find ( part, chroma, chosen, shown );

	if ( !work.create ( part.shown.width, part.shown.height, layout_make ( shown == 3 && !full ? 4 : shown, sample::FLOAT32 ) ) )
		return status::NO_MEMORY;

	work.srgb = false;
	work.premultiplied = layout_has_alpha ( work.form );

	for ( int64_t i = 0; i < chunks; i++ ) {

		uint64_t at = stock::read_le64 ( in.bytes + table + i * 8 );

		if ( at > static_cast < uint64_t > ( in.size ) || in.size - static_cast < int64_t > ( at ) < head + 4 )
			return status::TRUNCATED;

		const uint8_t* chunk = in.bytes + at;
		int64_t left = in.size - static_cast < int64_t > ( at ) - head - 4;
		uint32_t packed = stock::read_le32 ( chunk + head );
		exr_box box;
		bool wanted = true;

		if ( ( in.flags & EXR_PARTS ) != 0 && stock::read_le32 ( chunk ) != static_cast < uint32_t > ( which ) )
			return status::BAD_DATA;

		if ( packed > left )
			return status::TRUNCATED;

		if ( !exr_chunk_box ( part, chunk + head - ( part.tiled ? 16 : 4 ), box, wanted ) )
			return status::BAD_DATA;

		if ( !wanted )
			continue;

		int64_t whole = exr_box_bytes ( part, box );

		if ( whole > EXR_BLOCK_MOST )
			return status::TOO_LARGE;

		if ( packed > whole || ( packed < whole && !exr_unpack ( part, box, chunk + head + 4, static_cast < int32_t > ( packed ), static_cast < int32_t > ( whole ), curve, lines ) ) )
			return status::BAD_DATA;

		const uint8_t* samples = packed == whole ? chunk + head + 4 : lines.data ( );

		exr_place ( part, box, chosen, shown, samples, work );

		if ( colored )
			chroma_place ( part, box, samples, chroma );

	}

	if ( colored )
		chroma_settle ( part, chroma, work );

	into = stock::move ( work );

	return status::OK;

}

bool image::exr_chunk_box ( const exr_part& part, const uint8_t* place, exr_box& out, bool& wanted ) {

	int64_t first = static_cast < int32_t > ( stock::read_le32 ( place ) );

	if ( !part.tiled ) {

		int32_t lines = exr_lines ( part.packing );
		int64_t down = first - part.data.y;

		if ( down < 0 || down >= part.data.height || down % lines != 0 )
			return false;

		out.x = part.data.x;
		out.y = static_cast < int32_t > ( first );
		out.width = part.data.width;
		out.height = stock::min ( lines, part.data.height - static_cast < int32_t > ( down ) );

		return true;

	}

	int64_t across = first * part.tile_width;
	int64_t down = static_cast < int64_t > ( static_cast < int32_t > ( stock::read_le32 ( place + 4 ) ) ) * part.tile_height;

	wanted = stock::read_le32 ( place + 8 ) == 0 && stock::read_le32 ( place + 12 ) == 0;

	if ( !wanted )
		return true;

	if ( across < 0 || down < 0 || across >= part.data.width || down >= part.data.height )
		return false;

	out.x = part.data.x + static_cast < int32_t > ( across );
	out.y = part.data.y + static_cast < int32_t > ( down );
	out.width = stock::min ( part.tile_width, part.data.width - static_cast < int32_t > ( across ) );
	out.height = stock::min ( part.tile_height, part.data.height - static_cast < int32_t > ( down ) );

	return true;

}

int32_t image::exr_pick ( const exr_part& part, int32_t* chosen ) {

	const char* names [ 5 ] = { "R", "G", "B", "A", "Y" };
	stock::text layer;
	bool layered = true;
	int32_t found [ 5 ] = { -1, -1, -1, -1, -1 };

	for ( const exr_channel& one : part.channels )
		if ( one.name == "R" || one.name == "Y" )
			layered = false;

	for ( int32_t i = 0; layered && i < part.channels.count ( ) && layer.empty ( ); i++ )
		if ( part.channels [ i ].name.ends ( ".R" ) || part.channels [ i ].name.ends ( ".Y" ) )
			layer = part.channels [ i ].name.part ( 0, part.channels [ i ].name.size ( ) - 1 );

	for ( int32_t i = 0; i < part.channels.count ( ); i++ ) {

		const exr_channel& one = part.channels [ i ];

		if ( one.x_step != 1 || one.y_step != 1 || !one.name.starts ( layer.get ( ) ) )
			continue;

		for ( int32_t k = 0; k < 5; k++ )
			if ( one.name.part ( layer.size ( ), one.name.size ( ) - layer.size ( ) ) == names [ k ] )
				found [ k ] = i;

	}

	if ( found [ 0 ] >= 0 && found [ 1 ] >= 0 && found [ 2 ] >= 0 ) {

		for ( int32_t i = 0; i < 4; i++ )
			chosen [ i ] = found [ i ];

		return found [ 3 ] >= 0 ? 4 : 3;

	}

	chosen [ 0 ] = found [ 4 ];
	chosen [ 1 ] = found [ 3 ];

	for ( int32_t i = 0; i < part.channels.count ( ) && chosen [ 0 ] < 0; i++ )
		if ( part.channels [ i ].x_step == 1 && part.channels [ i ].y_step == 1 )
			chosen [ 0 ] = i;

	return chosen [ 0 ] < 0 ? 0 : found [ 4 ] >= 0 && found [ 3 ] >= 0 ? 2 : 1;

}

void image::exr_place ( const exr_part& part, const exr_box& box, const int32_t* chosen, int32_t shown, const uint8_t* from, picture& into ) {

	int32_t channels = into.channels ( );

	for ( int32_t y = box.y; y < box.y + box.height; y++ ) {

		int32_t row = y - part.shown.y;

		for ( int32_t c = 0; c < part.channels.count ( ); c++ ) {

			const exr_channel& one = part.channels [ c ];
			int32_t bytes = exr_sample_bytes ( one.kind );
			int32_t target = -1;

			if ( exr_samples ( y, 1, one.y_step ) == 0 )
				continue;

			for ( int32_t i = 0; i < shown; i++ )
				if ( chosen [ i ] == c )
					target = i;

			for ( int32_t x = 0; target >= 0 && row >= 0 && row < into.height && x < box.width; x++ ) {

				int32_t column = box.x + x - part.shown.x;
				const uint8_t* sample = from + static_cast < int64_t > ( x ) * bytes;

				if ( column < 0 || column >= into.width )
					continue;

				float value = exr_value ( sample, one.kind );
				uint8_t* pixel = into.row ( row ) + static_cast < int64_t > ( column ) * channels * 4;

				store_float ( pixel + target * 4, value );

				if ( shown == 3 && channels == 4 )
					store_float ( pixel + 12, 1.0f );

			}

			from += static_cast < int64_t > ( exr_samples ( box.x, box.width, one.x_step ) ) * bytes;

		}

	}

}

int32_t image::exr_samples ( int32_t from, int32_t count, int32_t step ) {

	int32_t before = from % step;

	if ( before < 0 )
		before += step;

	int32_t first = before == 0 ? 0 : step - before;

	return first >= count ? 0 : ( count - first - 1 ) / step + 1;

}

int32_t image::exr_sample_bytes ( exr_sample kind ) {

	return kind == exr_sample::HALF ? 2 : 4;

}

int64_t image::exr_box_bytes ( const exr_part& part, const exr_box& box ) {

	int64_t total = 0;

	for ( const exr_channel& one : part.channels )
		total += static_cast < int64_t > ( exr_samples ( box.x, box.width, one.x_step ) ) * exr_samples ( box.y, box.height, one.y_step ) * exr_sample_bytes ( one.kind );

	return total;

}