#include "image/tiff/tiff.h"
#include "image/jpeg/jpeg.h"
#include "image/runs/runs.h"
#include "image/transfer/transfer.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/half/half.h"

bool image::tiff_is ( const uint8_t* bytes, int64_t size ) {

	if ( !bytes || size < 8 || bytes [ 0 ] != bytes [ 1 ] || ( bytes [ 0 ] != 'I' && bytes [ 0 ] != 'M' ) )
		return false;

	int32_t mark = bytes [ 0 ] == 'M' ? stock::read_be16 ( bytes + 2 ) : stock::read_le16 ( bytes + 2 );

	return mark == 42 || mark == 43;

}

int32_t image::tiff_type_bytes ( int32_t type ) {

	const int32_t sizes [ 19 ] = { 0, 1, 1, 2, 4, 8, 1, 1, 2, 4, 8, 4, 8, 4, 0, 0, 8, 8, 8 };

	return type > 0 && type < 19 ? sizes [ type ] : 0;

}

uint64_t image::tiff_page::number ( const uint8_t* at, int32_t bytes ) const {

	uint64_t value = 0;

	for ( int32_t i = 0; i < bytes; i++ )
		value = value << 8 | at [ big ? i : bytes - 1 - i ];

	return value;

}

int64_t image::tiff_page::value ( const tiff_entry& entry, int64_t index ) const {

	int32_t bytes = tiff_type_bytes ( entry.type );

	if ( !entry.at || index < 0 || index >= entry.count || bytes == 0 )
		return 0;

	uint64_t value = number ( entry.at + index * bytes, bytes );

	return value > 0x7FFFFFFFFFFFull ? 0 : static_cast < int64_t > ( value );

}

int64_t image::tiff_page::samples_together ( ) const {

	return apart ? 1 : samples;

}

int64_t image::tiff_page::row_bytes ( ) const {

	return ( chunk_wide * samples_together ( ) * bits + 7 ) / 8;

}

int64_t image::tiff_page::chunk_bytes ( int64_t rows ) const {

	if ( look == TIFF_YCBCR && packing != TIFF_JPEG && !apart )
		return ( ( chunk_wide + spread_x - 1 ) / spread_x ) * ( ( rows + spread_y - 1 ) / spread_y ) * ( spread_x * spread_y + 2 );

	return row_bytes ( ) * rows;

}

bool image::tiff_page::lab ( ) const {

	return look == TIFF_LAB || look == TIFF_LAB_PLAIN;

}

bool image::tiff_page::faxed ( ) const {

	return packing == TIFF_FAX_ROWS || packing == TIFF_FAX_LINES || packing == TIFF_FAX_SHEET;

}

void image::tiff_tag ( tiff_page& page, int32_t tag, const tiff_entry& entry ) {

	int64_t first = page.value ( entry, 0 );

	switch ( tag ) {

		case 256:
			page.across = first;
			break;

		case 257:
			page.down = first;
			break;

		case 258:
			page.bits = first;

			for ( int64_t i = 1; i < entry.count && i < TIFF_SAMPLES_MOST; i++ )
				page.even = page.even && page.value ( entry, i ) == first;

			break;

		case 259:
			page.packing = first == TIFF_ZLIB_OLD ? TIFF_ZLIB : first;
			break;

		case 262:
			page.look = first;
			break;

		case 266:
			page.turned_bits = first == 2;
			break;

		case 273:
		case 324:
			page.places = entry;
			page.tiled = tag == 324;
			break;

		case 274:
			page.turned = first;
			break;

		case 277:
			page.samples = first;
			break;

		case 278:
			page.chunk_high = page.tiled ? page.chunk_high : first;
			break;

		case 279:
		case 325:
			page.sizes = entry;
			break;

		case 284:
			page.apart = first == 2;
			break;

		case 292:
			page.mixed = first & 1;
			break;

		case 317:
			page.guess = first;
			break;

		case 320:
			page.colors = entry;
			break;

		case 322:
			page.chunk_wide = first;
			page.tiled = true;
			break;

		case 323:
			page.chunk_high = first;
			page.tiled = true;
			break;

		case 338:
			page.alpha = first;
			break;

		case 339:
			page.kind = first;
			break;

		case 347:
			page.tables = entry;
			break;

		case TIFF_PROFILE:
			page.profile = entry;
			break;

		case 530:
			page.spread_x = first;
			page.spread_y = page.value ( entry, 1 );
			break;

		default:
			break;

	}

}

image::status image::tiff_page_read ( tiff_page& page ) {

	page.big = page.data [ 0 ] == 'M';
	page.wide = page.number ( page.data + 2, 2 ) == 43;

	if ( page.wide && page.size < 16 )
		return status::TRUNCATED;

	int32_t step = page.wide ? 8 : 4;
	uint64_t place = page.number ( page.data + ( page.wide ? 8 : 4 ), step );
	int32_t head = page.wide ? 8 : 2;
	int32_t row = page.wide ? 20 : 12;

	if ( place > static_cast < uint64_t > ( page.size ) || page.size - static_cast < int64_t > ( place ) < head )
		return status::TRUNCATED;

	int64_t at = static_cast < int64_t > ( place );
	uint64_t count = page.number ( page.data + at, head );

	if ( count > TIFF_TAGS_MOST || page.size - at - head < static_cast < int64_t > ( count ) * row )
		return status::BAD_HEADER;

	for ( uint64_t i = 0; i < count; i++ ) {

		const uint8_t* line = page.data + at + head + static_cast < int64_t > ( i ) * row;
		tiff_entry entry;

		entry.type = static_cast < int32_t > ( page.number ( line + 2, 2 ) );

		uint64_t items = page.number ( line + 4, step );
		int64_t bytes = tiff_type_bytes ( entry.type );

		if ( bytes == 0 || items > static_cast < uint64_t > ( page.size ) )
			continue;

		entry.count = static_cast < int64_t > ( items );
		entry.at = line + 4 + step;

		if ( entry.count * bytes > step ) {

			uint64_t far = page.number ( entry.at, step );

			if ( far > static_cast < uint64_t > ( page.size ) || entry.count * bytes > page.size - static_cast < int64_t > ( far ) )
				continue;

			entry.at = page.data + far;

		}

		tiff_tag ( page, static_cast < int32_t > ( page.number ( line, 2 ) ), entry );

	}

	if ( !page.tiled ) {

		page.chunk_wide = page.across;
		page.chunk_high = page.chunk_high > 0 ? stock::min ( page.chunk_high, page.down ) : page.down;

	}

	return tiff_check ( page );

}

image::status image::tiff_check ( const tiff_page& page ) {

	bool whole = page.bits == 1 || page.bits == 2 || page.bits == 4 || page.bits == 8 || page.bits == 16 || page.bits == 32;
	bool real = page.bits == 16 || page.bits == 24 || page.bits == 32 || page.bits == 64;
	int64_t least = page.look == TIFF_RGB || page.look == TIFF_YCBCR || page.lab ( ) ? 3 : page.look == TIFF_CMYK ? 4 : 1;

	if ( page.across <= 0 || page.down <= 0 || page.samples <= 0 || page.chunk_wide <= 0 || page.chunk_high <= 0 )
		return status::BAD_HEADER;

	if ( page.across > PICTURE_MOST_SIDE || page.down > PICTURE_MOST_SIDE || !size_allowed ( static_cast < int32_t > ( page.across ), static_cast < int32_t > ( page.down ) ) || page.chunk_wide > PICTURE_MOST_SIDE || page.chunk_high > PICTURE_MOST_SIDE )
		return status::TOO_LARGE;

	if ( page.packing != TIFF_PLAIN && page.packing != TIFF_LZW && page.packing != TIFF_JPEG && page.packing != TIFF_ZLIB && page.packing != TIFF_RUNS && !page.faxed ( ) )
		return status::UNSUPPORTED;

	if ( !page.even || page.samples > TIFF_SAMPLES_MOST || page.kind < TIFF_UNSIGNED || page.kind > TIFF_FLOAT || ( page.kind == TIFF_FLOAT ? !real : !whole ) )
		return status::UNSUPPORTED;

	if ( ( page.look != TIFF_YCBCR && page.look != TIFF_CMYK && !page.lab ( ) && page.look > TIFF_PALETTE ) || page.samples < least )
		return status::UNSUPPORTED;

	if ( page.lab ( ) && ( ( page.bits != 8 && page.bits != 16 ) || page.kind != TIFF_UNSIGNED || page.packing == TIFF_JPEG ) )
		return status::UNSUPPORTED;

	if ( page.look == TIFF_PALETTE && ( page.bits > 8 || page.colors.type != 3 || page.colors.count < 3ll << page.bits ) )
		return status::BAD_HEADER;

	if ( page.look == TIFF_YCBCR && ( page.bits != 8 || page.guess != 1 || page.apart || page.samples != 3 || page.spread_x < 1 || page.spread_x > 4 || page.spread_y < 1 || page.spread_y > 4 ) )
		return status::UNSUPPORTED;

	if ( page.packing == TIFF_JPEG && ( page.bits != 8 || page.apart || page.look == TIFF_WHITE_ZERO || page.look == TIFF_PALETTE || page.look == TIFF_CMYK || ( page.samples != 1 && page.samples != 3 ) ) )
		return status::UNSUPPORTED;

	if ( page.faxed ( ) && ( page.bits != 1 || ( page.samples != 1 && !page.apart ) || page.guess != 1 ) )
		return status::UNSUPPORTED;

	if ( page.guess < 1 || page.guess > 3 || ( page.guess == 3 && page.kind != TIFF_FLOAT ) || ( page.guess == 2 && page.bits < 8 ) )
		return status::UNSUPPORTED;

	if ( page.apart && page.across * stock::min ( page.chunk_high, page.down ) * page.samples > PICTURE_MOST_PIXELS )
		return status::TOO_LARGE;

	return page.chunk_bytes ( page.chunk_high ) > TIFF_CHUNK_MOST ? status::TOO_LARGE : status::OK;

}

image::status image::tiff_read ( const uint8_t* bytes, int64_t size, picture& into ) {

	tiff_page page;
	picture work;

	into.reset ( );

	if ( !tiff_is ( bytes, size ) )
		return status::NOT_THIS_FORMAT;

	page.data = bytes;
	page.size = size;

	status fine = tiff_page_read ( page );

	if ( fine != status::OK )
		return fine;

	if ( page.look == TIFF_CMYK && tiff_type_bytes ( page.profile.type ) == 1 )
		inks_open ( page.profile.at, page.profile.count, page.inks );

	bool gray = page.look <= TIFF_BLACK_ZERO;
	int64_t plain = gray || page.look == TIFF_PALETTE ? 1 : page.look == TIFF_CMYK ? 4 : 3;
	bool clear = page.samples > plain && ( page.alpha > 0 || ( page.alpha < 0 && page.samples == plain + 1 ) );
	int32_t channels = ( gray ? 1 : 3 ) + ( clear ? 1 : 0 );
	int64_t columns = ( page.across + page.chunk_wide - 1 ) / page.chunk_wide;
	int64_t rows = ( page.down + page.chunk_high - 1 ) / page.chunk_high;
	int64_t planes = page.apart ? page.samples : 1;
	int64_t together = page.samples_together ( );
	stock::list < float > samples;
	stock::list < float > line;
	stock::list < uint8_t > chunk;
	stock::list < uint8_t > loose;

	if ( page.places.count < columns * rows * planes || ( page.sizes.count < columns * rows * planes && page.packing != TIFF_PLAIN ) )
		return status::TRUNCATED;

	if ( !work.create ( static_cast < int32_t > ( page.across ), static_cast < int32_t > ( page.down ), layout_make ( channels, page.kind == TIFF_FLOAT ? sample::FLOAT32 : page.bits > 8 ? sample::BITS16 : sample::BITS8 ) ) )
		return status::NO_MEMORY;

	work.srgb = page.kind != TIFF_FLOAT;
	work.premultiplied = clear && page.alpha == TIFF_ALPHA_TIMES;
	line.fill ( static_cast < int32_t > ( page.chunk_wide * together ), 0.0f );

	for ( int64_t row = 0; row < rows; row++ ) {

		int64_t top = row * page.chunk_high;
		int64_t shown = stock::min ( page.chunk_high, page.down - top );
		int64_t stored = page.tiled ? page.chunk_high : shown;

		if ( planes > 1 )
			samples.fill ( static_cast < int32_t > ( page.across * shown * page.samples ), 0.0f );
		else
			samples.fill ( static_cast < int32_t > ( page.chunk_wide * page.samples ), 0.0f );

		for ( int64_t each = 0; each < columns * planes; each++ ) {

			int64_t plane = each / columns;
			int64_t left = each % columns * page.chunk_wide;
			int64_t across = stock::min ( page.chunk_wide, page.across - left );
			int64_t index = plane * columns * rows + row * columns + each % columns;
			int64_t place = page.value ( page.places, index );
			int64_t wanted = page.chunk_bytes ( stored );
			int64_t length = page.sizes.count > index ? page.value ( page.sizes, index ) : wanted;
			picture seen;

			if ( place > size || length > size - place )
				return status::TRUNCATED;

			if ( page.packing == TIFF_JPEG ) {

				fine = tiff_jpeg ( page, bytes + place, length, seen );

				if ( fine != status::OK )
					return fine;

				if ( seen.width < across || seen.height < shown )
					return status::BAD_DATA;

			} else if ( !tiff_unpack ( page, bytes + place, length, wanted, chunk ) ) {

				return status::BAD_DATA;

			}

			for ( int64_t y = 0; y < shown; y++ ) {

				uint8_t* from = chunk.data ( ) + y * page.row_bytes ( );

				if ( page.packing == TIFF_JPEG ) {

					for ( int64_t x = 0; x < across; x++ ) {

						float color [ 4 ] = { };

						seen.read ( static_cast < int32_t > ( x ), static_cast < int32_t > ( y ), color );
						work.write ( static_cast < int32_t > ( left + x ), static_cast < int32_t > ( top + y ), color );

					}

					continue;

				}

				if ( page.look == TIFF_YCBCR ) {

					tiff_unspread ( page, chunk.data ( ), y, line.data ( ) );

				} else {

					if ( page.guess == 2 )
						tiff_unguess ( page, from );

					if ( page.guess == 3 )
						tiff_unguess_floats ( page, from, loose );

					tiff_row ( page, from, line.data ( ) );

				}

				for ( int64_t x = 0; x < across; x++ ) {

					float color [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

					if ( planes > 1 ) {

						samples [ static_cast < int32_t > ( ( y * page.across + left + x ) * page.samples + plane ) ] = line [ static_cast < int32_t > ( x ) ];

						continue;

					}

					tiff_colors ( page, line.data ( ) + x * together, color );
					work.write ( static_cast < int32_t > ( left + x ), static_cast < int32_t > ( top + y ), color );

				}

			}

		}

		for ( int64_t i = 0; planes > 1 && i < page.across * shown; i++ ) {

			float color [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

			tiff_colors ( page, samples.data ( ) + i * page.samples, color );
			work.write ( static_cast < int32_t > ( i % page.across ), static_cast < int32_t > ( top + i / page.across ), color );

		}

	}

	if ( page.turned > 1 && page.turned < 9 && !jpeg_turn ( static_cast < int32_t > ( page.turned ), work ) )
		return status::NO_MEMORY;

	into = stock::move ( work );

	return status::OK;

}

bool image::tiff_unpack ( const tiff_page& page, const uint8_t* from, int64_t size, int64_t wanted, stock::list < uint8_t >& out ) {

	int64_t used = 0;

	out.clear ( );

	if ( page.packing == TIFF_LZW )
		return tiff_unpack_codes ( from, size, wanted, out );

	if ( page.faxed ( ) )
		return tiff_unpack_fax ( page, from, size, wanted, out );

	if ( page.packing == TIFF_RUNS )
		return runs_unpack ( from, size, wanted, out, used );

	if ( page.packing == TIFF_ZLIB ) {

		stock::inflate_error error = stock::inflate_zlib ( from, size, out, wanted );

		return ( error == stock::inflate_error::NONE || error == stock::inflate_error::TOO_LARGE ) && out.count ( ) >= wanted;

	}

	if ( size < wanted )
		return false;

	out.add ( from, static_cast < int32_t > ( wanted ) );

	return true;

}

bool image::tiff_unpack_fax ( const tiff_page& page, const uint8_t* from, int64_t size, int64_t wanted, stock::list < uint8_t >& out ) {

	fax_form form = page.packing == TIFF_FAX_SHEET ? fax_form::SHEET : page.packing == TIFF_FAX_ROWS ? fax_form::ROWS : page.mixed != 0 ? fax_form::LINES_MIXED : fax_form::LINES;

	return fax_unpack ( from, size, static_cast < int32_t > ( page.chunk_wide ), wanted / page.row_bytes ( ), form, page.turned_bits, out );

}

bool image::tiff_unpack_codes ( const uint8_t* from, int64_t size, int64_t wanted, stock::list < uint8_t >& out ) {

	int32_t starts [ TIFF_CODES ] = { };
	int32_t lengths [ TIFF_CODES ] = { };
	int32_t next = TIFF_CODE_END + 1;
	int32_t width = 9;
	int32_t before = -1;
	uint32_t held = 0;
	int32_t room = 0;
	int64_t at = 0;

	while ( out.count ( ) < wanted ) {

		while ( room < width && at < size ) {

			held = held << 8 | from [ at++ ];
			room += 8;

		}

		if ( room < width )
			return false;

		int32_t code = static_cast < int32_t > ( held >> ( room - width ) & ( ( 1u << width ) - 1 ) );

		room -= width;

		if ( code == TIFF_CODE_END )
			return false;

		if ( code == TIFF_CODE_CLEAR ) {

			next = TIFF_CODE_END + 1;
			width = 9;
			before = -1;

			continue;

		}

		int32_t start = out.count ( );

		if ( code > next || ( code == next && before < 0 ) || ( code >= next && next >= TIFF_CODES ) )
			return false;

		if ( before >= 0 && next < TIFF_CODES ) {

			lengths [ next ] = ( before < TIFF_CODE_CLEAR ? 1 : lengths [ before ] ) + 1;
			starts [ next ] = start - lengths [ next ] + 1;
			next++;

		}

		if ( code < TIFF_CODE_CLEAR )
			out.push ( static_cast < uint8_t > ( code ) );
		else
			for ( int32_t i = 0; i < lengths [ code ]; i++ )
				out.push ( uint8_t { out [ starts [ code ] + i ] } );

		before = code;

		if ( next + 1 >= 1 << width && width < 12 )
			width++;

	}

	return true;

}

void image::tiff_unguess ( const tiff_page& page, uint8_t* row ) {

	int32_t bytes = static_cast < int32_t > ( page.bits / 8 );
	int64_t count = page.chunk_wide * page.samples_together ( );

	for ( int64_t i = page.samples_together ( ); i < count; i++ ) {

		uint64_t value = page.number ( row + i * bytes, bytes ) + page.number ( row + ( i - page.samples_together ( ) ) * bytes, bytes );

		for ( int32_t b = 0; b < bytes; b++ )
			row [ i * bytes + ( page.big ? bytes - 1 - b : b ) ] = static_cast < uint8_t > ( value >> ( b * 8 ) );

	}

}

void image::tiff_unguess_floats ( const tiff_page& page, uint8_t* row, stock::list < uint8_t >& loose ) {

	int32_t bytes = static_cast < int32_t > ( page.bits / 8 );
	int64_t count = page.chunk_wide * page.samples_together ( );

	for ( int64_t i = page.samples_together ( ); i < count * bytes; i++ )
		row [ i ] = static_cast < uint8_t > ( row [ i ] + row [ i - page.samples_together ( ) ] );

	loose.clear ( );
	loose.add ( row, static_cast < int32_t > ( count * bytes ) );

	for ( int64_t i = 0; i < count; i++ )
		for ( int32_t b = 0; b < bytes; b++ )
			row [ i * bytes + ( page.big ? b : bytes - 1 - b ) ] = loose [ static_cast < int32_t > ( b * count + i ) ];

}

void image::tiff_row ( const tiff_page& page, const uint8_t* row, float* out ) {

	int64_t count = page.chunk_wide * page.samples_together ( );
	int32_t bits = static_cast < int32_t > ( page.bits );
	int32_t bytes = bits / 8;
	double most = static_cast < double > ( ( 1ull << bits ) - 1 );

	if ( page.look == TIFF_PALETTE )
		most = 1.0;

	for ( int64_t i = 0; i < count; i++ ) {

		if ( bits < 8 ) {

			int64_t place = i * bits;

			out [ i ] = static_cast < float > ( ( row [ place / 8 ] >> ( 8 - bits - place % 8 ) & ( ( 1 << bits ) - 1 ) ) / most );

			continue;

		}

		uint64_t value = page.number ( row + i * bytes, bytes );

		if ( page.kind == TIFF_SIGNED )
			value ^= 1ull << ( bits - 1 );

		if ( page.kind != TIFF_FLOAT )
			out [ i ] = static_cast < float > ( static_cast < double > ( value ) / most );
		else if ( bits == 16 )
			out [ i ] = stock::half_to_float ( static_cast < uint16_t > ( value ) );
		else if ( bits == 64 )
			out [ i ] = static_cast < float > ( stock::double_from_bits ( value ) );
		else if ( bits == 32 )
			out [ i ] = stock::float_from_bits ( static_cast < uint32_t > ( value ) );
		else
			out [ i ] = tiff_short_float ( static_cast < uint32_t > ( value ) );

	}

}

float image::tiff_short_float ( uint32_t value ) {

	uint32_t sign = value >> 23 << 31;
	int32_t power = static_cast < int32_t > ( value >> 16 & 0x7F );
	uint32_t rest = value & 0xFFFF;

	if ( power == 0x7F )
		return stock::float_from_bits ( sign | 0x7F800000u | rest << 7 );

	if ( power == 0 ) {

		float small = static_cast < float > ( rest ) * stock::float_from_bits ( 0x18800000u );

		return sign ? -small : small;

	}

	return stock::float_from_bits ( sign | static_cast < uint32_t > ( power + 64 ) << 23 | rest << 7 );

}

void image::tiff_unspread ( const tiff_page& page, const uint8_t* chunk, int64_t y, float* out ) {

	int64_t unit = page.spread_x * page.spread_y + 2;
	int64_t line = ( page.chunk_wide + page.spread_x - 1 ) / page.spread_x * unit;
	const uint8_t* row = chunk + y / page.spread_y * line;

	for ( int64_t x = 0; x < page.chunk_wide; x++ ) {

		const uint8_t* from = row + x / page.spread_x * unit;

		out [ x * 3 ] = from [ y % page.spread_y * page.spread_x + x % page.spread_x ] / 255.0f;
		out [ x * 3 + 1 ] = from [ unit - 2 ] / 255.0f;
		out [ x * 3 + 2 ] = from [ unit - 1 ] / 255.0f;

	}

}

image::status image::tiff_jpeg ( const tiff_page& page, const uint8_t* from, int64_t size, picture& out ) {

	const uint8_t plain [ 16 ] = { 0xFF, 0xEE, 0, 14, 'A', 'd', 'o', 'b', 'e', 0, 100, 0, 0, 0, 0, 0 };
	stock::list < uint8_t > whole;
	int64_t tables = page.tables.count;

	if ( size < 4 || size > 0x40000000 || from [ 0 ] != 0xFF || from [ 1 ] != 0xD8 )
		return status::BAD_DATA;

	whole.add ( from, 2 );

	if ( page.look == TIFF_RGB )
		whole.add ( plain, 16 );

	if ( tables > 4 && tables < 65536 && tiff_type_bytes ( page.tables.type ) == 1 )
		whole.add ( page.tables.at + 2, static_cast < int32_t > ( tables - 4 ) );

	whole.add ( from + 2, static_cast < int32_t > ( size - 2 ) );

	return jpeg_read ( whole.data ( ), whole.count ( ), out );

}

void image::tiff_lab ( const tiff_page& page, const float* samples, float* out ) {

	float linear [ 3 ];
	float sides [ 2 ];
	float most = page.bits == 8 ? 255.0f : 65535.0f / 256.0f;

	for ( int32_t k = 0; k < 2; k++ ) {

		float value = samples [ k + 1 ] * most;

		sides [ k ] = page.look == TIFF_LAB_PLAIN ? value - 128.0f : value >= 128.0f ? value - 256.0f : value;

	}

	inks_lab ( samples [ 0 ] * 100.0f, sides [ 0 ], sides [ 1 ], linear );

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = static_cast < float > ( linear_to_srgb ( static_cast < double > ( linear [ k ] ) ) );

}

void image::tiff_colors ( const tiff_page& page, const float* samples, float* out ) {

	int64_t plain = page.look <= TIFF_BLACK_ZERO || page.look == TIFF_PALETTE ? 1 : page.look == TIFF_CMYK ? 4 : 3;

	if ( page.look <= TIFF_BLACK_ZERO ) {

		out [ 0 ] = page.look == TIFF_WHITE_ZERO ? 1.0f - samples [ 0 ] : samples [ 0 ];
		out [ 1 ] = out [ 0 ];
		out [ 2 ] = out [ 0 ];

	} else if ( page.look == TIFF_PALETTE ) {

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = static_cast < float > ( page.value ( page.colors, ( static_cast < int64_t > ( k ) << page.bits ) + static_cast < int64_t > ( samples [ 0 ] ) ) / 257 ) / 255.0f;

	} else if ( page.look == TIFF_CMYK && page.inks.ready ) {

		inks_linear ( page.inks, samples, out );

		for ( int32_t k = 0; page.kind != TIFF_FLOAT && k < 3; k++ )
			out [ k ] = static_cast < float > ( linear_to_srgb ( static_cast < double > ( out [ k ] ) ) );

	} else if ( page.look == TIFF_CMYK ) {

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = ( 1.0f - samples [ k ] ) * ( 1.0f - samples [ 3 ] );

	} else if ( page.lab ( ) ) {

		tiff_lab ( page, samples, out );

	} else if ( page.look == TIFF_YCBCR ) {

		float blue = samples [ 1 ] - 128.0f / 255.0f;
		float red = samples [ 2 ] - 128.0f / 255.0f;

		out [ 0 ] = stock::clamp ( samples [ 0 ] + 1.402f * red, 0.0f, 1.0f );
		out [ 1 ] = stock::clamp ( samples [ 0 ] - 0.344136f * blue - 0.714136f * red, 0.0f, 1.0f );
		out [ 2 ] = stock::clamp ( samples [ 0 ] + 1.772f * blue, 0.0f, 1.0f );

	} else {

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = samples [ k ];

	}

	if ( page.samples > plain )
		out [ 3 ] = samples [ plain ];

}