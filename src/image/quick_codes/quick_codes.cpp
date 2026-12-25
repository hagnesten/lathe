#include "image/quick_codes/quick_codes.h"
#include "image/runs/runs.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

const uint32_t image::quick_sixteen [ 16 ] = { 0xFFFFFF, 0xFCF305, 0xFF6402, 0xDD0806, 0xF20884, 0x4600A5, 0x0000D4, 0x02ABEA, 0x1FB714, 0x006411, 0x562C05, 0x90713A, 0xC0C0C0, 0x808080, 0x404040, 0x000000 };

const uint8_t* image::quick_file::take ( int64_t bytes ) {

	if ( broken || bytes < 0 || bytes > size - at ) {

		broken = true;

		return nullptr;

	}

	at += bytes;

	return data + at - bytes;

}

int32_t image::quick_file::byte ( ) {

	const uint8_t* from = take ( 1 );

	return from ? *from : 0;

}

int32_t image::quick_file::word ( ) {

	const uint8_t* from = take ( 2 );

	return from ? stock::read_be16 ( from ) : 0;

}

void image::quick_colors ( const uint8_t* head, int64_t size, quick_file& out ) {

	const uint8_t ramp [ QUICK_RAMP ] = { 0xEE, 0xDD, 0xBB, 0xAA, 0x88, 0x77, 0x55, 0x44, 0x22, 0x11 };
	int32_t bits = out.depth & 31;
	int32_t count = bits > 0 && bits <= 8 ? 1 << bits : 0;
	bool gray = out.depth > QUICK_GRAY;

	if ( count == 0 )
		return;

	for ( int32_t i = 0; i < count; i++ ) {

		uint8_t* to = out.colors + i * 3;

		if ( gray || count < 16 )
			for ( int32_t k = 0; k < 3; k++ )
				to [ k ] = static_cast < uint8_t > ( 255 - i * 255 / ( count - 1 ) );
		else if ( count == 16 )
			for ( int32_t k = 0; k < 3; k++ )
				to [ k ] = static_cast < uint8_t > ( quick_sixteen [ i ] >> ( 16 - k * 8 ) );
		else if ( i < QUICK_CUBE )
			for ( int32_t k = 0; k < 3; k++ )
				to [ k ] = static_cast < uint8_t > ( 255 - i / ( k == 0 ? 36 : k == 1 ? 6 : 1 ) % 6 * 51 );
		else if ( i < 255 )
			for ( int32_t k = 0; k < 3; k++ )
				to [ k ] = ( i - QUICK_CUBE ) / QUICK_RAMP == k || i >= QUICK_CUBE + QUICK_RAMP * 3 ? ramp [ ( i - QUICK_CUBE ) % QUICK_RAMP ] : 0;

	}

	if ( gray || stock::read_be16 ( head + 84 ) != 0 || size < QUICK_HEAD + 8 )
		return;

	int32_t given = stock::read_be16 ( head + QUICK_HEAD + 6 ) + 1;
	bool counted = ( stock::read_be16 ( head + QUICK_HEAD + 4 ) & 0x8000 ) != 0;

	for ( int32_t i = 0; i < given && QUICK_HEAD + 8 + ( i + 1 ) * 8ll <= size; i++ ) {

		const uint8_t* from = head + QUICK_HEAD + 8 + i * 8;
		int32_t which = counted ? i : stock::read_be16 ( from );

		for ( int32_t k = 0; which < count && k < 3; k++ )
			out.colors [ which * 3 + k ] = from [ 2 + k * 2 ];

	}

}

void image::quick_five ( int32_t value, uint8_t out [ 3 ] ) {

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = static_cast < uint8_t > ( ( ( value >> ( 10 - k * 5 ) & 31 ) * 255 + 15 ) / 31 );

}

void image::quick_pixel ( const quick_file& file, const uint8_t* from, int32_t x, uint8_t out [ 3 ] ) {

	int32_t bits = file.depth > QUICK_GRAY ? file.depth - QUICK_GRAY : file.depth;

	if ( bits <= 8 ) {

		int32_t place = x * bits;
		int32_t index = from [ place / 8 ] >> ( 8 - bits - place % 8 ) & ( ( 1 << bits ) - 1 );

		stock::bytes_copy ( out, file.colors + index * 3, 3 );

	} else if ( bits == 16 )
		quick_five ( stock::read_be16 ( from + x * 2 ), out );
	else
		stock::bytes_copy ( out, from + x * ( bits / 8 ) + bits / 8 - 3, 3 );

}

void image::quick_block ( const quick_file& file, picture& into, int32_t which, const uint8_t colors [ 16 ] ) {

	int32_t across = ( file.width + QUICK_BLOCK - 1 ) / QUICK_BLOCK;
	int32_t left = which % across * QUICK_BLOCK;
	int32_t top = which / across * QUICK_BLOCK;

	for ( int32_t i = 0; i < QUICK_BLOCK * QUICK_BLOCK; i++ ) {

		int32_t x = left + i % QUICK_BLOCK;
		int32_t y = top + i / QUICK_BLOCK;

		if ( x < file.width && y < file.height )
			stock::bytes_copy ( into.row ( y ) + x * 3, file.colors + colors [ i ] * 3, 3 );

	}

}

image::status image::quick_raw ( quick_file& file, picture& into ) {

	int32_t bits = file.depth > QUICK_GRAY ? file.depth - QUICK_GRAY : file.depth;
	int64_t least = ( static_cast < int64_t > ( file.width ) * bits + 7 ) / 8;
	int64_t line = file.size / file.height;

	if ( line < least )
		return status::TRUNCATED;

	line = line == least ? least : line >= ( ( least + 3 ) & ~3ll ) ? ( least + 3 ) & ~3ll : ( least + 1 ) & ~1ll;

	for ( int32_t y = 0; y < file.height; y++ ) {

		const uint8_t* from = file.take ( line );

		if ( !from )
			return status::TRUNCATED;

		for ( int32_t x = 0; x < file.width; x++ )
			quick_pixel ( file, from, x, into.row ( y ) + x * 3 );

	}

	return status::OK;

}

image::status image::quick_rle ( quick_file& file, picture& into ) {

	int32_t bits = file.depth > QUICK_GRAY ? file.depth - QUICK_GRAY : file.depth;
	int32_t unit = bits <= 8 ? 4 : bits / 8;
	int32_t each = bits <= 8 ? 32 / bits : 1;
	int32_t top = 0;
	int32_t rows = file.height;

	if ( bits == 1 )
		return status::UNSUPPORTED;

	file.take ( 4 );

	if ( ( file.word ( ) & 8 ) != 0 ) {

		top = file.word ( );
		file.take ( 2 );
		rows = file.word ( );
		file.take ( 2 );

	}

	for ( int32_t y = top; y < file.height && y < top + rows; y++ ) {

		int64_t x = file.byte ( );

		if ( file.broken )
			return status::TRUNCATED;

		if ( x == 0 )
			break;

		x = ( x - 1 ) * each;

		while ( true ) {

			int32_t code = static_cast < int8_t > ( file.byte ( ) );

			if ( file.broken )
				return status::TRUNCATED;

			if ( code == -1 )
				break;

			if ( code == 0 ) {

				x += ( file.byte ( ) - 1 ) * each;

				if ( x < 0 )
					return status::BAD_DATA;

				continue;

			}

			int32_t count = code < 0 ? -code : code;
			const uint8_t* from = file.take ( static_cast < int64_t > ( code < 0 ? 1 : count ) * unit );

			if ( !from )
				return status::TRUNCATED;

			for ( int32_t i = 0; i < count * each; i++, x++ )
				if ( x < file.width )
					quick_pixel ( file, from + ( code < 0 ? 0 : i / each * unit ), i % each, into.row ( y ) + x * 3 );

		}

	}

	return status::OK;

}

image::status image::quick_planes ( quick_file& file, picture& into ) {

	int32_t planes = file.depth == 8 ? 1 : file.depth == 24 ? 3 : file.depth == 32 ? 4 : 0;
	stock::list < uint8_t > row;

	if ( planes == 0 )
		return status::UNSUPPORTED;

	const uint8_t* sizes = file.take ( static_cast < int64_t > ( planes ) * file.height * 2 );

	if ( !sizes )
		return status::TRUNCATED;

	for ( int32_t i = 0; i < planes * file.height; i++ ) {

		int32_t size = stock::read_be16 ( sizes + i * 2 );
		int32_t plane = i / file.height;
		int32_t y = i % file.height;
		const uint8_t* from = file.take ( size );
		int64_t used = 0;

		row.clear ( );

		if ( !from )
			return status::TRUNCATED;

		if ( plane == 3 )
			break;

		if ( !runs_unpack ( from, size, file.width, row, used, 1 ) )
			return status::BAD_DATA;

		for ( int32_t x = 0; x < file.width; x++ )
			if ( planes == 1 )
				stock::bytes_copy ( into.row ( y ) + x * 3, file.colors + row [ x ] * 3, 3 );
			else
				into.row ( y ) [ x * 3 + plane ] = row [ x ];

	}

	return status::OK;

}

image::status image::quick_rpza ( quick_file& file, picture& into ) {

	int32_t across = ( file.width + QUICK_BLOCK - 1 ) / QUICK_BLOCK;
	int32_t whole = across * ( ( file.height + QUICK_BLOCK - 1 ) / QUICK_BLOCK );
	int32_t which = 0;

	file.take ( 4 );

	while ( which < whole ) {

		int32_t code = file.byte ( );
		int32_t count = ( code & 31 ) + 1;
		int32_t kind = code & 0xE0;
		uint8_t colors [ 16 ] [ 3 ] = { };

		if ( file.broken )
			return status::TRUNCATED;

		if ( kind == 0x80 ) {

			which += count;

			continue;

		}

		bool alone = ( code & 0x80 ) == 0;

		if ( !alone && kind == 0xE0 )
			return status::BAD_DATA;

		int32_t first = alone ? code << 8 | file.byte ( ) : file.word ( );
		bool sixteen = alone && ( file.at >= file.size || ( file.data [ file.at ] & 0x80 ) == 0 );

		count = alone ? 1 : count;
		quick_five ( first, colors [ 0 ] );

		if ( !sixteen && kind != 0xA0 ) {

			int32_t second = file.word ( );

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t a = first >> ( 10 - k * 5 ) & 31;
				int32_t b = second >> ( 10 - k * 5 ) & 31;
				const int32_t mixed [ 4 ] = { b, ( 11 * a + 21 * b ) >> 5, ( 21 * a + 11 * b ) >> 5, a };

				for ( int32_t i = 0; i < 4; i++ )
					colors [ i ] [ k ] = static_cast < uint8_t > ( ( mixed [ i ] * 255 + 15 ) / 31 );

			}

		}

		for ( int32_t i = 1; sixteen && i < 16; i++ )
			quick_five ( file.word ( ), colors [ i ] );

		for ( int32_t n = 0; n < count && which < whole; n++, which++ ) {

			const uint8_t* rows = kind == 0xA0 || sixteen ? nullptr : file.take ( 4 );

			if ( file.broken )
				return status::TRUNCATED;

			for ( int32_t i = 0; i < 16; i++ ) {

				int32_t x = which % across * QUICK_BLOCK + i % 4;
				int32_t y = which / across * QUICK_BLOCK + i / 4;
				int32_t pick = sixteen ? i : rows ? rows [ i / 4 ] >> ( 6 - i % 4 * 2 ) & 3 : 0;

				if ( x < file.width && y < file.height )
					stock::bytes_copy ( into.row ( y ) + x * 3, colors [ pick ], 3 );

			}

		}

	}

	return status::OK;

}

image::status image::quick_smc ( quick_file& file, picture& into ) {

	int32_t whole = ( file.width + QUICK_BLOCK - 1 ) / QUICK_BLOCK * ( ( file.height + QUICK_BLOCK - 1 ) / QUICK_BLOCK );
	stock::list < uint8_t > drawn;
	quick_paths paths [ 3 ];

	if ( file.depth != 8 && file.depth != QUICK_GRAY + 8 )
		return status::UNSUPPORTED;

	file.take ( 4 );
	drawn.resize ( whole * 16 );
	stock::bytes_fill ( drawn.data ( ), 0, drawn.count ( ) );

	for ( int32_t which = 0; which < whole; ) {

		int32_t code = file.byte ( );
		int32_t kind = code >> 4;
		bool counted = kind < 8 && ( kind & 1 ) != 0;
		int32_t count = ( counted ? file.byte ( ) : code & 15 ) + 1;
		int32_t back = kind == 2 || kind == 3 ? 1 : kind == 4 || kind == 5 ? 2 : 0;
		int32_t table = kind >= 8 && kind < 14 ? ( kind - 8 ) / 2 : -1;
		const uint8_t* colors = nullptr;

		if ( file.broken )
			return status::TRUNCATED;

		if ( kind == 15 || which < back )
			return status::BAD_DATA;

		if ( kind < 2 ) {

			which += count;

			continue;

		}

		if ( kind == 6 || kind == 7 )
			colors = file.take ( 1 );

		if ( table >= 0 ) {

			quick_paths& held = paths [ table ];
			bool fresh = ( kind & 1 ) == 0;
			int32_t slot = fresh ? held.next : file.byte ( );

			if ( const uint8_t* given = fresh ? file.take ( 2ll << table ) : nullptr ) {

				stock::bytes_copy ( held.colors [ slot ], given, 2 << table );
				held.next = ( slot + 1 ) % QUICK_PATHS;

			}

			colors = held.colors [ slot ];

		}

		if ( file.broken )
			return status::TRUNCATED;

		count *= back == 2 ? 2 : 1;

		for ( int32_t n = 0; n < count && which < whole; n++, which++ ) {

			uint8_t* block = drawn.data ( ) + which * 16;
			const uint8_t* bits = table >= 0 || kind == 14 ? file.take ( kind == 14 ? 16 : 2ll * ( table + 1 ) ) : nullptr;

			if ( file.broken )
				return status::TRUNCATED;

			if ( back > 0 )
				stock::bytes_copy ( block, block - back * 16, 16 );
			else if ( kind == 14 )
				stock::bytes_copy ( block, bits, 16 );
			else if ( table < 0 )
				stock::bytes_fill ( block, colors [ 0 ], 16 );
			else if ( table == 0 )
				for ( int32_t i = 0; i < 16; i++ )
					block [ i ] = colors [ bits [ i / 8 ] >> ( 7 - i % 8 ) & 1 ];
			else if ( table == 1 )
				for ( int32_t i = 0; i < 16; i++ )
					block [ i ] = colors [ bits [ i / 4 ] >> ( 6 - i % 4 * 2 ) & 3 ];
			else {

				uint64_t words [ 3 ] = { stock::read_be16 ( bits ), stock::read_be16 ( bits + 2 ), stock::read_be16 ( bits + 4 ) };
				uint64_t all = words [ 0 ] >> 4 << 36 | words [ 1 ] >> 4 << 24 | words [ 2 ] >> 4 << 12 | ( words [ 0 ] & 15 ) << 8 | ( words [ 1 ] & 15 ) << 4 | ( words [ 2 ] & 15 );

				for ( int32_t i = 0; i < 16; i++ )
					block [ i ] = colors [ all >> ( 45 - i * 3 ) & 7 ];

			}

			quick_block ( file, into, which, block );

		}

	}

	return status::OK;

}

image::status image::quick_cinepak ( quick_file& file, picture& into ) {

	quick_books books;
	int32_t top = 0;

	file.take ( 8 );

	int32_t strips = file.word ( );

	for ( int32_t i = 0; i < strips && top < file.height; i++ ) {

		int64_t start = file.at;
		int32_t kind = file.word ( );
		int64_t end = start + file.word ( );
		int32_t from = file.word ( );

		file.take ( 2 );

		int32_t high = file.word ( ) - from;
		int32_t right = file.word ( );

		if ( file.broken )
			return status::TRUNCATED;

		if ( ( kind != 0x1000 && kind != 0x1100 ) || high <= 0 || end < file.at )
			return status::BAD_DATA;

		end = stock::min ( end, file.size );

		while ( end - file.at >= 4 ) {

			int64_t begin = file.at;
			int32_t piece = file.word ( );
			int64_t last = begin + file.word ( );

			if ( last < file.at || last > end )
				return status::BAD_DATA;

			bool fine = piece >= 0x2000 && piece < 0x2800 ? quick_cinepak_book ( file, piece >> 8, last, ( piece & 0x200 ) != 0 ? books.broad : books.fine ) : quick_cinepak_strip ( file, piece >> 8, last, books, top, top + high, stock::min ( right, file.width ), into );

			if ( !fine )
				return status::BAD_DATA;

			file.at = last;

		}

		file.at = end;
		top += high;

	}

	return file.broken ? status::TRUNCATED : status::OK;

}

bool image::quick_cinepak_book ( quick_file& file, int32_t kind, int64_t end, quick_letter book [ QUICK_BOOKS ] ) {

	bool some = ( kind & 1 ) != 0;
	int32_t each = ( kind & 4 ) != 0 ? 4 : 6;
	uint32_t chosen = 0;

	for ( int32_t i = 0; i < QUICK_BOOKS; i++ ) {

		if ( some && i % 32 == 0 ) {

			if ( end - file.at < 4 )
				return true;

			chosen = stock::read_be32 ( file.take ( 4 ) );

		}

		if ( some && ( chosen >> ( 31 - i % 32 ) & 1 ) == 0 )
			continue;

		if ( end - file.at < each )
			return true;

		const uint8_t* from = file.take ( each );
		quick_letter& one = book [ i ];

		if ( !from )
			return false;

		stock::bytes_copy ( one.light, from, 4 );
		one.u = each == 6 ? static_cast < int8_t > ( from [ 4 ] ) : 0;
		one.v = each == 6 ? static_cast < int8_t > ( from [ 5 ] ) : 0;

	}

	return true;

}

bool image::quick_cinepak_strip ( quick_file& file, int32_t kind, int64_t end, const quick_books& books, int32_t top, int32_t bottom, int32_t right, picture& into ) {

	uint32_t bits = 0;
	int32_t left = 0;

	if ( kind < 0x30 || kind > 0x32 )
		return true;

	for ( int32_t y = top; y < bottom && y < file.height; y += QUICK_BLOCK )
		for ( int32_t x = 0; x < right; x += QUICK_BLOCK ) {

			bool fine = false;
			bool kept = false;

			for ( int32_t ask = 0; ask < ( kind == 0x32 ? 0 : kind == 0x31 ? 2 : 1 ) && !kept; ask++ ) {

				if ( left == 0 ) {

					if ( end - file.at < 4 )
						return false;

					bits = stock::read_be32 ( file.take ( 4 ) );
					left = 32;

				}

				bool set = ( bits >> --left & 1 ) != 0;

				if ( kind == 0x31 && ask == 0 )
					kept = !set;
				else
					fine = set;

			}

			if ( kept )
				continue;

			if ( end - file.at < ( fine ? 4 : 1 ) )
				return false;

			const uint8_t* from = file.take ( fine ? 4 : 1 );

			for ( int32_t i = 0; i < 4; i++ )
				quick_cinepak_square ( fine ? books.fine [ from [ i ] ] : books.broad [ *from ], i, !fine, x + i % 2 * 2, y + i / 2 * 2, into );

		}

	return true;

}

void image::quick_cinepak_square ( const quick_letter& one, int32_t which, bool broad, int32_t x, int32_t y, picture& into ) {

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t across = x + i % 2;
		int32_t down = y + i / 2;
		int32_t light = one.light [ broad ? which : i ];
		const int32_t color [ 3 ] = { light + 2 * one.v, light - ( one.u >> 1 ) - one.v, light + 2 * one.u };

		if ( across >= into.width || down >= into.height )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			into.row ( down ) [ across * 3 + k ] = static_cast < uint8_t > ( stock::clamp ( color [ k ], 0, 255 ) );

	}

}

bool image::quick_known ( const uint8_t* head ) {

	const char* const names [ 6 ] = { "raw ", "rle ", "8BPS", "rpza", "smc ", "cvid" };

	for ( const char* name : names )
		if ( stock::bytes_equal ( head + 4, name, 4 ) )
			return true;

	return false;

}

image::status image::quick_read ( const uint8_t* head, int64_t head_size, const uint8_t* data, int64_t size, picture& into ) {

	quick_file file;

	if ( head_size < QUICK_HEAD )
		return status::BAD_HEADER;

	file.data = data;
	file.size = size;
	file.width = stock::read_be16 ( head + 32 );
	file.height = stock::read_be16 ( head + 34 );
	file.depth = stock::read_be16 ( head + 82 );

	int32_t bits = file.depth > QUICK_GRAY ? file.depth - QUICK_GRAY : file.depth;

	if ( file.width <= 0 || file.height <= 0 || file.width > PICTURE_MOST_SIDE || file.height > PICTURE_MOST_SIDE )
		return status::BAD_HEADER;

	if ( static_cast < int64_t > ( file.width ) * file.height > QUICK_MOST_PIXELS )
		return status::TOO_LARGE;

	bool blocks = head [ 4 ] == 'c' || stock::bytes_equal ( head + 4, "rpza", 4 );
	bool sound = bits == 1 || bits == 2 || bits == 4 || bits == 8 || ( file.depth <= QUICK_GRAY && ( bits == 16 || bits == 24 || bits == 32 ) );

	if ( !blocks && !sound )
		return status::BAD_HEADER;

	if ( size < static_cast < int64_t > ( file.width ) * file.height / 8192 )
		return status::TRUNCATED;

	if ( !into.create ( file.width, file.height, layout::RGB8 ) )
		return status::NO_MEMORY;

	stock::bytes_fill ( into.pixels, 255, into.bytes ( ) );
	quick_colors ( head, head_size, file );

	switch ( head [ 4 ] == 'r' ? head [ 5 ] : head [ 4 ] ) {

		case 'a': return quick_raw ( file, into );
		case 'l': return quick_rle ( file, into );
		case 'p': return quick_rpza ( file, into );
		case '8': return quick_planes ( file, into );
		case 's': return quick_smc ( file, into );
		case 'c': return quick_cinepak ( file, into );
		default: return status::UNSUPPORTED;

	}

}