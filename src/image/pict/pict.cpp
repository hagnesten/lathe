#include "image/pict/pict.h"
#include "image/runs/runs.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

int32_t image::pict_box::wide ( ) const {

	return right - left;

}

int32_t image::pict_box::high ( ) const {

	return bottom - top;

}

const uint8_t* image::pict_file::take ( int64_t bytes ) {

	if ( broken || bytes < 0 || bytes > size - at ) {

		broken = true;

		return nullptr;

	}

	at += bytes;

	return data + at - bytes;

}

int32_t image::pict_file::word ( ) {

	const uint8_t* from = take ( 2 );

	return from ? stock::read_be16 ( from ) : 0;

}

int64_t image::pict_file::length ( ) {

	const uint8_t* from = take ( 4 );

	return from ? stock::read_be32 ( from ) : 0;

}

image::pict_box image::pict_file::box ( ) {

	pict_box made;

	made.top = static_cast < int16_t > ( word ( ) );
	made.left = static_cast < int16_t > ( word ( ) );
	made.bottom = static_cast < int16_t > ( word ( ) );
	made.right = static_cast < int16_t > ( word ( ) );

	return made;

}

int64_t image::pict_place ( const uint8_t* bytes, int64_t size ) {

	const int64_t places [ 2 ] = { PICT_LEAD, 0 };

	for ( int64_t place : places ) {

		if ( !bytes || size < place + PICT_HEAD )
			continue;

		const uint8_t* head = bytes + place + 10;

		if ( stock::read_be32 ( head ) == 0x001102FF || ( stock::read_be16 ( head ) == 0x1101 && place == PICT_LEAD ) )
			return place;

	}

	return -1;

}

bool image::pict_is ( const uint8_t* bytes, int64_t size ) {

	return pict_place ( bytes, size ) >= 0;

}

int32_t image::pict_room ( int32_t code, bool second ) {

	const int32_t fixed [ PICT_FIXED ] = {
		0, PICT_SHAPE, 8, 2, second ? 2 : 1, 2, 4, 4, 2, 8, 8, 4, 4, 2, 4, 4,
		8, 1, -1, -1, -1, 2, 2, 0, 0, 0, 6, 6, 0, 6, 0, 6,
		8, 4, 6, 2, PICT_WORDS, PICT_WORDS, PICT_WORDS, PICT_WORDS, PICT_LETTERS + 4, PICT_LETTERS + 1, PICT_LETTERS + 1, PICT_LETTERS + 2, PICT_WORDS, PICT_WORDS, PICT_WORDS, PICT_WORDS,
		8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0,
		8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0,
		8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0,
		12, 12, 12, 12, 12, 12, 12, 12, 4, 4, 4, 4, 4, 4, 4, 4,
		PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, 0, 0, 0, 0, 0, 0, 0, 0,
		PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, PICT_SHAPE, 0, 0, 0, 0, 0, 0, 0, 0,
		-1, -1, PICT_WORDS, PICT_WORDS, PICT_WORDS, PICT_WORDS, PICT_WORDS, PICT_WORDS, -1, -1, -1, -1, PICT_WORDS, PICT_WORDS, PICT_WORDS, PICT_WORDS
	};

	if ( code < PICT_FIXED )
		return fixed [ code ];

	if ( code == 0xA0 )
		return 2;

	if ( code < 0xB0 )
		return PICT_WORDS;

	if ( code < 0xD0 || ( code >= 0x8000 && code < 0x8100 ) )
		return 0;

	if ( code < 0x100 || code >= 0x8100 )
		return PICT_LONGS;

	return code >> 8 << 1;

}

bool image::pict_skip ( pict_file& file, int32_t code ) {

	int32_t room = pict_room ( code, file.second );

	if ( room < 0 )
		return false;

	if ( code == 0xA1 )
		file.take ( 2 );

	if ( room == PICT_WORDS )
		file.take ( file.word ( ) );
	else if ( room == PICT_LONGS )
		file.take ( file.length ( ) );
	else if ( room == PICT_SHAPE )
		file.take ( file.word ( ) - 2ll );
	else if ( room < PICT_WORDS )
		file.take ( room );

	if ( room > PICT_LETTERS ) {

		file.take ( room - PICT_LETTERS );

		const uint8_t* count = file.take ( 1 );

		file.take ( count ? *count : 0 );

	}

	return !file.broken;

}

void image::pict_colors ( pict_file& file, pict_pixels& out ) {

	file.take ( 4 );

	bool ordered = ( file.word ( ) & 0x8000 ) != 0;
	int32_t count = file.word ( ) + 1;

	if ( count > PICT_COLORS_MOST ) {

		file.broken = true;

		return;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t named = file.word ( );
		int32_t index = ordered ? i : named;
		const uint8_t* color = file.take ( 6 );

		for ( int32_t k = 0; color && index < PICT_COLORS_MOST && k < 3; k++ )
			out.colors [ index * 3 + k ] = color [ k * 2 ];

	}

}

image::status image::pict_head ( pict_file& file, int32_t code, pict_pixels& out ) {

	bool shaped = code == 0x91 || code == 0x99 || code == 0x9B;

	out.direct = code >= 0x9A;
	out.packed = code >= 0x98;

	if ( out.direct )
		file.take ( 4 );

	int32_t line = file.word ( );
	bool colored = out.direct || ( line & 0x8000 ) != 0;

	out.line = line & 0x3FFF;
	out.bounds = file.box ( );

	if ( colored ) {

		file.take ( 2 );
		out.packing = file.word ( );
		file.take ( 14 );
		out.bits = file.word ( );
		out.parts = file.word ( );
		file.take ( 14 );

	}

	if ( colored && !out.direct )
		pict_colors ( file, out );

	if ( !colored )
		for ( int32_t k = 0; k < 3; k++ )
			out.colors [ k ] = 255;

	out.from = file.box ( );
	out.to = file.box ( );
	file.take ( 2 );

	if ( shaped )
		file.take ( file.word ( ) - 2ll );

	if ( file.broken )
		return status::TRUNCATED;

	if ( out.bounds.wide ( ) <= 0 || out.bounds.high ( ) <= 0 || out.from.wide ( ) <= 0 || out.from.high ( ) <= 0 || out.to.wide ( ) <= 0 || out.to.high ( ) <= 0 )
		return status::BAD_HEADER;

	bool fine = out.direct ? out.bits == 16 || out.bits == 32 : out.bits == 1 || out.bits == 2 || out.bits == 4 || out.bits == 8;

	if ( !fine || ( out.direct && ( out.packing > 4 || ( out.packing == 3 && out.bits != 16 ) || ( ( out.packing == 2 || out.packing == 4 ) && out.bits != 32 ) ) ) )
		return status::UNSUPPORTED;

	if ( out.direct && out.packing == 0 )
		out.packing = out.bits == 16 ? 3 : 4;

	if ( out.direct && out.line < PICT_THIN )
		out.packing = 1;

	if ( out.packing == 4 && out.direct && out.parts != 3 && out.parts != 4 )
		return status::UNSUPPORTED;

	return static_cast < int64_t > ( out.line ) * 8 < static_cast < int64_t > ( out.bounds.wide ( ) ) * out.bits ? status::BAD_HEADER : status::OK;

}

image::status image::pict_canvas ( pict_file& file, const pict_pixels& pixels ) {

	if ( !file.work.empty ( ) )
		return status::OK;

	int64_t wide = ( static_cast < int64_t > ( file.frame.wide ( ) ) * pixels.from.wide ( ) + pixels.to.wide ( ) / 2 ) / pixels.to.wide ( );
	int64_t high = ( static_cast < int64_t > ( file.frame.high ( ) ) * pixels.from.high ( ) + pixels.to.high ( ) / 2 ) / pixels.to.high ( );

	if ( wide <= 0 || high <= 0 )
		return status::BAD_HEADER;

	if ( wide > PICTURE_MOST_SIDE || high > PICTURE_MOST_SIDE || wide * high > PICT_MOST_PIXELS )
		return status::TOO_LARGE;

	if ( !file.work.create ( static_cast < int32_t > ( wide ), static_cast < int32_t > ( high ), layout::RGBA8 ) )
		return status::NO_MEMORY;

	stock::bytes_fill ( file.work.pixels, 255, file.work.bytes ( ) );

	return status::OK;

}

bool image::pict_row ( pict_file& file, pict_pixels& pixels ) {

	int32_t wide = pixels.bounds.wide ( );
	int64_t wanted = pixels.direct && pixels.packing == 4 ? static_cast < int64_t > ( pixels.parts ) * wide : pixels.direct && pixels.packing == 2 ? 3ll * wide : pixels.line;

	pixels.row.clear ( );

	if ( !pixels.packed || pixels.line < PICT_THIN || ( pixels.direct && pixels.packing < 3 ) ) {

		const uint8_t* from = file.take ( wanted );

		if ( from )
			pixels.row.add ( from, static_cast < int32_t > ( wanted ) );

		return from != nullptr;

	}

	int64_t size = 0;
	int64_t used = 0;

	if ( pixels.line > PICT_SHORT_ROW )
		size = file.word ( );
	else if ( const uint8_t* count = file.take ( 1 ) )
		size = *count;

	const uint8_t* from = file.take ( size );

	return from && runs_unpack ( from, size, wanted, pixels.row, used, pixels.direct && pixels.packing == 3 ? 2 : 1 );

}

void image::pict_color ( const pict_pixels& pixels, int32_t x, uint8_t out [ 4 ] ) {

	const uint8_t* row = pixels.row.data ( );
	int32_t wide = pixels.bounds.wide ( );

	out [ 3 ] = 255;

	if ( !pixels.direct ) {

		int32_t place = x * pixels.bits;
		int32_t index = row [ place / 8 ] >> ( 8 - pixels.bits - place % 8 ) & ( ( 1 << pixels.bits ) - 1 );

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = pixels.colors [ index * 3 + k ];

		return;

	}

	if ( pixels.bits == 16 ) {

		int32_t value = stock::read_be16 ( row + x * 2 );

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = static_cast < uint8_t > ( ( ( value >> ( 10 - k * 5 ) & 31 ) * 255 + 15 ) / 31 );

		return;

	}

	int32_t lead = pixels.packing == 4 ? pixels.parts - 3 : pixels.packing == 2 ? 0 : 1;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = pixels.packing == 4 ? row [ ( lead + k ) * wide + x ] : row [ x * ( 3 + lead ) + lead + k ];

	if ( pixels.packing == 4 && lead == 1 )
		out [ 3 ] = row [ x ];

}

void image::pict_put ( pict_file& file, const pict_pixels& pixels, int32_t y ) {

	picture& work = file.work;
	int64_t wide = file.frame.wide ( );
	int64_t high = file.frame.high ( );
	int64_t left = ( pixels.to.left - file.frame.left ) * static_cast < int64_t > ( work.width ) / wide;
	int64_t right = ( pixels.to.right - file.frame.left ) * static_cast < int64_t > ( work.width ) / wide;
	int64_t top = ( pixels.to.top - file.frame.top ) * static_cast < int64_t > ( work.height ) / high;
	int64_t bottom = ( pixels.to.bottom - file.frame.top ) * static_cast < int64_t > ( work.height ) / high;
	int64_t row = y - ( pixels.from.top - pixels.bounds.top );
	int64_t rows = pixels.from.high ( );
	int64_t first = top + ( row * ( bottom - top ) + rows - 1 ) / rows;
	int64_t last = top + ( ( row + 1 ) * ( bottom - top ) + rows - 1 ) / rows;

	if ( row < 0 || row >= rows || right <= left || bottom <= top )
		return;

	for ( int64_t v = stock::max < int64_t > ( first, 0 ); v < stock::min < int64_t > ( last, work.height ); v++ ) {

		for ( int64_t u = stock::max < int64_t > ( left, 0 ); u < stock::min < int64_t > ( right, work.width ); u++ ) {

			int64_t x = pixels.from.left - pixels.bounds.left + ( u - left ) * pixels.from.wide ( ) / ( right - left );

			if ( x >= 0 && x < pixels.bounds.wide ( ) )
				pict_color ( pixels, static_cast < int32_t > ( x ), work.row ( static_cast < int32_t > ( v ) ) + u * 4 );

		}

	}

}

image::status image::pict_draw ( pict_file& file, int32_t code ) {

	pict_pixels pixels;
	status fine = pict_head ( file, code, pixels );

	if ( fine == status::OK )
		fine = pict_canvas ( file, pixels );

	if ( fine != status::OK )
		return fine;

	file.drawn += file.work.bytes ( ) / 4;

	if ( file.drawn > PICT_MOST_DRAWN )
		return status::TOO_LARGE;

	for ( int32_t y = 0; y < pixels.bounds.high ( ); y++ ) {

		if ( !pict_row ( file, pixels ) )
			return file.broken ? status::TRUNCATED : status::BAD_DATA;

		pict_put ( file, pixels, y );

	}

	return status::OK;

}

image::status image::pict_read ( const uint8_t* bytes, int64_t size, picture& into ) {

	pict_file file;
	int64_t place = pict_place ( bytes, size );

	into.reset ( );

	if ( place < 0 )
		return status::NOT_THIS_FORMAT;

	file.data = bytes + place;
	file.size = size - place;
	file.at = 2;
	file.frame = file.box ( );
	file.second = file.word ( ) == 0x0011;

	if ( file.second )
		file.take ( 2 );

	if ( file.frame.wide ( ) <= 0 || file.frame.high ( ) <= 0 )
		return status::BAD_HEADER;

	for ( ; ; ) {

		if ( file.second && ( file.at & 1 ) != 0 )
			file.take ( 1 );

		const uint8_t* byte = file.second ? nullptr : file.take ( 1 );
		int32_t code = file.second ? file.word ( ) : byte ? *byte : 0;

		if ( file.broken )
			return status::TRUNCATED;

		if ( code == 0xFF )
			break;

		bool pixels = code == 0x90 || code == 0x91 || ( code >= 0x98 && code <= 0x9B );
		status fine = pixels ? pict_draw ( file, code ) : pict_skip ( file, code ) ? status::OK : file.broken ? status::TRUNCATED : status::UNSUPPORTED;

		if ( fine != status::OK )
			return fine;

	}

	if ( file.work.empty ( ) )
		return status::UNSUPPORTED;

	bool hidden = true;

	for ( int64_t i = 3; hidden && i < file.work.bytes ( ); i += 4 )
		hidden = file.work.pixels [ i ] == 0;

	for ( int64_t i = 3; hidden && i < file.work.bytes ( ); i += 4 )
		file.work.pixels [ i ] = 255;

	into = stock::move ( file.work );

	return status::OK;

}