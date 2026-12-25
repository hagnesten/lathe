#include "image/pict/pict.h"
#include "image/convert/convert.h"
#include "image/jpeg/jpeg.h"
#include "image/png/png.h"
#include "image/quick_codes/quick_codes.h"
#include "image/runs/runs.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"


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

int32_t image::pict_file::small ( ) {

	const uint8_t* from = take ( 1 );

	return from ? static_cast < int8_t > ( *from ) : 0;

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

bool image::pict_map ( pict_file& file, bool colored, pict_pixels& out ) {

	int32_t line = file.word ( );

	colored = colored || ( line & 0x8000 ) != 0;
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

	return !file.broken;

}

image::status image::pict_head ( pict_file& file, int32_t code, pict_pixels& out ) {

	bool shaped = code == 0x91 || code == 0x99 || code == 0x9B;

	out.direct = code >= 0x9A;
	out.packed = code >= 0x98;

	if ( out.direct )
		file.take ( 4 );

	pict_map ( file, out.direct, out );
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

	file.found = file.looking;

	if ( fine != status::OK || file.found )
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

image::status image::pict_run ( pict_file& file ) {

	while ( !file.found || !file.looking ) {

		if ( file.second && ( file.at & 1 ) != 0 )
			file.take ( 1 );

		const uint8_t* byte = file.second ? nullptr : file.take ( 1 );
		int32_t code = file.second ? file.word ( ) : byte ? *byte : 0;
		bool pixels = code == 0x90 || code == 0x91 || ( code >= 0x98 && code <= 0x9B );
		status fine = status::OK;

		if ( file.broken )
			return status::TRUNCATED;

		if ( code == 0xFF )
			break;

		if ( pixels )
			fine = pict_draw ( file, code );
		else if ( code == PICT_CODED )
			fine = pict_coded ( file );
		else if ( pict_shape_is ( code ) )
			fine = pict_shape_draw ( file, code );
		else if ( code >= 0x28 && code <= 0x2B )
			fine = pict_words_draw ( file, code );
		else if ( !pict_state ( file, code ) && !pict_type_state ( file, code ) && !pict_skip ( file, code ) )
			fine = status::UNSUPPORTED;

		if ( file.broken )
			return status::TRUNCATED;

		if ( fine != status::OK )
			return fine;

	}

	return status::OK;

}

bool image::pict_state ( pict_file& file, int32_t code ) {

	pict_pen& pen = file.pen;

	if ( code == 0x01 ) {

		int64_t size = file.word ( ) - 2ll;
		const uint8_t* from = file.take ( size );

		pen.clipped = true;
		file.broken = file.broken || !pict_region_read ( from, size, pen.clip );

	} else if ( code == 0x02 || code == 0x09 || code == 0x0A ) {

		pict_pattern& pattern = code == 0x02 ? pen.behind : code == 0x09 ? pen.drawn : pen.filled;

		pattern = pict_pattern ( );

		if ( const uint8_t* bits = file.take ( PICT_PATTERN ) )
			stock::bytes_copy ( pattern.bits, bits, PICT_PATTERN );

	} else if ( code >= 0x12 && code <= 0x14 ) {

		if ( !pict_pattern_read ( file, code == 0x12 ? pen.behind : code == 0x13 ? pen.drawn : pen.filled ) )
			file.broken = true;

	} else if ( code == 0x07 ) {

		pen.high = static_cast < int16_t > ( file.word ( ) );
		pen.wide = static_cast < int16_t > ( file.word ( ) );

	} else if ( code == 0x08 ) {

		pen.mode = file.word ( );

	} else if ( code == 0x0B ) {

		pen.oval_high = static_cast < int16_t > ( file.word ( ) );
		pen.oval_wide = static_cast < int16_t > ( file.word ( ) );

	} else if ( code == 0x0E || code == 0x0F ) {

		pict_color_old ( static_cast < int32_t > ( file.length ( ) & 0xFFFF ), code == 0x0E ? pen.front : pen.back );

	} else if ( code == 0x1A || code == 0x1B ) {

		const uint8_t* color = file.take ( 6 );

		for ( int32_t k = 0; color && k < 3; k++ )
			( code == 0x1A ? pen.front : pen.back ) [ k ] = color [ k * 2 ];

	} else {

		return false;

	}

	return true;

}

bool image::pict_type_state ( pict_file& file, int32_t code ) {

	pict_type& type = file.type;

	if ( code == 0x03 )
		type.font = static_cast < int16_t > ( file.word ( ) );
	else if ( code == 0x04 )
		type.face = file.small ( ) & 127;
	else if ( code == 0x05 )
		type.mode = file.word ( );
	else if ( code == 0x06 )
		type.more = static_cast < int32_t > ( file.length ( ) ) / 65536.0;
	else if ( code == 0x0D )
		type.size = static_cast < int16_t > ( file.word ( ) );
	else if ( code == 0x16 )
		type.gap = static_cast < int16_t > ( file.word ( ) ) / 4096.0;
	else if ( code == 0x10 ) {

		if ( const uint8_t* ratio = file.take ( 8 ) )
			type.place ( ratio );

	} else if ( code == 0x2C || code == 0x2D ) {

		int64_t size = file.word ( );
		const uint8_t* from = file.take ( size );

		if ( from && code == 0x2C )
			type.named ( from, size );
		else if ( from && size >= 4 )
			type.spread = static_cast < int32_t > ( stock::read_be32 ( from ) ) / 65536.0;

	} else
		return false;

	return true;

}

image::status image::pict_words_draw ( pict_file& file, int32_t code ) {

	pict_type& type = file.type;

	if ( code == 0x28 ) {

		type.y = static_cast < int16_t > ( file.word ( ) );
		type.x = static_cast < int16_t > ( file.word ( ) );

	}

	if ( code == 0x29 || code == 0x2B )
		type.x = stock::min ( type.x + ( file.small ( ) & 255 ), 32767 );

	if ( code == 0x2A || code == 0x2B )
		type.y = stock::min ( type.y + ( file.small ( ) & 255 ), 32767 );

	int32_t count = file.small ( ) & 255;
	const uint8_t* letters = file.take ( count );

	if ( !letters || file.looking || ( file.coded && pict_words_excuse ( letters, count ) ) )
		return letters ? status::OK : status::TRUNCATED;

	pict_pixels whole;

	whole.from = file.frame;
	whole.to = file.frame;

	status fine = pict_canvas ( file, whole );

	if ( fine != status::OK )
		return fine;

	file.drawn += pict_words_put ( file.work, file.frame, file.pen, type, letters, count, PICT_MOST_DRAWN - file.drawn );

	return file.drawn > PICT_MOST_DRAWN ? status::TOO_LARGE : status::OK;

}

bool image::pict_pattern_read ( pict_file& file, pict_pattern& out ) {

	int32_t kind = file.word ( );
	const uint8_t* bits = file.take ( PICT_PATTERN );

	out = pict_pattern ( );

	if ( !bits )
		return false;

	stock::bytes_copy ( out.bits, bits, PICT_PATTERN );

	if ( kind == 0 )
		return true;

	if ( kind == 2 ) {

		const uint8_t* color = file.take ( 6 );

		out.wide = 1;
		out.high = 1;

		for ( int32_t k = 0; color && k < 3; k++ )
			out.colors.push ( color [ k * 2 ] );

		return color != nullptr;

	}

	pict_pixels pixels;

	pixels.packed = true;

	if ( kind != 1 || !pict_map ( file, true, pixels ) || pixels.bounds.wide ( ) <= 0 || pixels.bounds.high ( ) <= 0 || pixels.bounds.wide ( ) > PICT_TILE_MOST || pixels.bounds.high ( ) > PICT_TILE_MOST )
		return false;

	if ( ( pixels.bits != 1 && pixels.bits != 2 && pixels.bits != 4 && pixels.bits != 8 ) || pixels.line * 8 < pixels.bounds.wide ( ) * pixels.bits )
		return false;

	out.wide = pixels.bounds.wide ( );
	out.high = pixels.bounds.high ( );

	for ( int32_t y = 0; y < out.high; y++ ) {

		if ( !pict_row ( file, pixels ) )
			return false;

		for ( int32_t x = 0; x < out.wide; x++ ) {

			uint8_t color [ 4 ] = { };

			pict_color ( pixels, x, color );
			out.colors.add ( color, 3 );

		}

	}

	return true;

}

bool image::pict_shape_is ( int32_t code ) {

	return ( code >= 0x20 && code <= 0x23 ) || ( code >= 0x30 && code < 0x90 && ( code & 7 ) <= static_cast < int32_t > ( pict_verb::FILL ) );

}

image::status image::pict_shape_draw ( pict_file& file, int32_t code ) {

	bool line = code < 0x30;
	pict_verb verb = line ? pict_verb::PAINT : static_cast < pict_verb > ( code & 7 );

	if ( line )
		pict_line ( file, code );
	else
		pict_figure ( file, code );

	if ( file.broken || file.looking )
		return file.broken ? status::TRUNCATED : status::OK;

	pict_pixels whole;

	whole.from = file.frame;
	whole.to = file.frame;

	status fine = pict_canvas ( file, whole );

	if ( fine != status::OK )
		return fine;

	file.drawn += pict_paint ( file.work, file.frame, file.pen, line ? file.line : file.last, verb, PICT_MOST_DRAWN - file.drawn );

	return file.drawn > PICT_MOST_DRAWN ? status::TOO_LARGE : status::OK;

}

void image::pict_line ( pict_file& file, int32_t code ) {

	pict_pen& pen = file.pen;

	if ( ( code & 1 ) == 0 ) {

		pen.y = static_cast < int16_t > ( file.word ( ) );
		pen.x = static_cast < int16_t > ( file.word ( ) );

	}

	file.line.kind = pict_kind::LINE;
	file.line.box = pict_box { pen.y, pen.x, pen.y, pen.x };

	if ( code < 0x22 ) {

		pen.y = static_cast < int16_t > ( file.word ( ) );
		pen.x = static_cast < int16_t > ( file.word ( ) );

	} else {

		pen.x = stock::clamp ( pen.x + file.small ( ), -32768, 32767 );
		pen.y = stock::clamp ( pen.y + file.small ( ), -32768, 32767 );

	}

	file.line.box.bottom = pen.y;
	file.line.box.right = pen.x;

}

void image::pict_figure ( pict_file& file, int32_t code ) {

	const pict_kind kinds [ 6 ] = { pict_kind::BOX, pict_kind::ROUND, pict_kind::OVAL, pict_kind::ARC, pict_kind::POLYGON, pict_kind::REGION };
	pict_shape& shape = file.last;
	bool again = ( code & 8 ) != 0;

	shape.kind = kinds [ ( code >> 4 ) - 3 ];
	shape.oval_wide = stock::max ( file.pen.oval_wide, 0 );
	shape.oval_high = stock::max ( file.pen.oval_high, 0 );

	if ( shape.kind == pict_kind::POLYGON || shape.kind == pict_kind::REGION ) {

		if ( again )
			return;

		int64_t size = file.word ( ) - 2ll;
		const uint8_t* from = file.take ( size );

		if ( !from )
			return;

		if ( shape.kind == pict_kind::REGION ) {

			file.broken = !pict_region_read ( from, size, shape.region );

			return;

		}

		shape.points.clear ( );
		shape.outline = pict_box ( );

		for ( int64_t at = 8; at + 4 <= size; at += 4 ) {

			int32_t y = static_cast < int16_t > ( stock::read_be16 ( from + at ) );
			int32_t x = static_cast < int16_t > ( stock::read_be16 ( from + at + 2 ) );
			bool first = shape.points.empty ( );

			shape.outline.top = first ? y : stock::min ( shape.outline.top, y );
			shape.outline.left = first ? x : stock::min ( shape.outline.left, x );
			shape.outline.bottom = first ? y : stock::max ( shape.outline.bottom, y );
			shape.outline.right = first ? x : stock::max ( shape.outline.right, x );
			shape.points.push ( y );
			shape.points.push ( x );

		}

		return;

	}

	if ( !again )
		shape.box = file.box ( );

	if ( shape.kind == pict_kind::ARC ) {

		shape.start = static_cast < int16_t > ( file.word ( ) );
		shape.turn = static_cast < int16_t > ( file.word ( ) );

	}

}

image::status image::pict_coded ( pict_file& file ) {

	int64_t size = file.length ( );
	const uint8_t* from = file.take ( size );

	if ( !from )
		return status::TRUNCATED;

	if ( size < PICT_CODED_HEAD )
		return status::BAD_HEADER;

	int64_t line = PICT_CODED_HEAD + static_cast < int64_t > ( stock::read_be32 ( from + 64 ) );

	if ( stock::read_be32 ( from + 38 ) != 0 || stock::read_be32 ( from + 6 ) != 0 || stock::read_be32 ( from + 14 ) != 0 )
		return status::OK;

	if ( line + PICT_CODED_LINE > size || stock::read_be32 ( from + line ) < PICT_CODED_LINE || stock::read_be32 ( from + line ) > size - line )
		return status::BAD_HEADER;

	int64_t data = line + stock::read_be32 ( from + line );
	bool jpeg = stock::bytes_equal ( from + line + 4, "jpeg", 4 );
	picture coded;
	picture plain;

	bool quick = quick_known ( from + line );

	if ( !jpeg && !quick && !stock::bytes_equal ( from + line + 4, "png ", 4 ) )
		return status::OK;

	status fine = quick ? quick_read ( from + line, data - line, from + data, size - data, coded ) : ( jpeg ? jpeg_read : png_read ) ( from + data, size - data, coded );

	if ( quick && fine == status::UNSUPPORTED )
		return status::OK;

	file.coded = true;

	if ( fine == status::OK && !convert ( coded, layout::RGB8, plain ) )
		fine = status::NO_MEMORY;

	if ( fine != status::OK )
		return fine;

	pict_pixels pixels;
	double across = static_cast < int32_t > ( stock::read_be32 ( from + 2 ) ) / 65536.0;
	double down = static_cast < int32_t > ( stock::read_be32 ( from + 18 ) ) / 65536.0;
	double left = static_cast < int32_t > ( stock::read_be32 ( from + 26 ) ) / 65536.0;
	double top = static_cast < int32_t > ( stock::read_be32 ( from + 30 ) ) / 65536.0;
	const int32_t sides [ 4 ] = { static_cast < int16_t > ( stock::read_be16 ( from + 52 ) ), static_cast < int16_t > ( stock::read_be16 ( from + 54 ) ), static_cast < int16_t > ( stock::read_be16 ( from + 56 ) ), static_cast < int16_t > ( stock::read_be16 ( from + 58 ) ) };

	pixels.direct = true;
	pixels.bits = 32;
	pixels.packing = 2;
	pixels.bounds = pict_box { 0, 0, plain.height, plain.width };
	pixels.from = pict_box { sides [ 0 ], sides [ 1 ], sides [ 2 ], sides [ 3 ] };

	if ( pixels.from.wide ( ) <= 0 || pixels.from.high ( ) <= 0 )
		pixels.from = pixels.bounds;

	pixels.to.left = pict_near ( pixels.from.left * across + left );
	pixels.to.top = pict_near ( pixels.from.top * down + top );
	pixels.to.right = pict_near ( pixels.from.right * across + left );
	pixels.to.bottom = pict_near ( pixels.from.bottom * down + top );

	if ( pixels.to.wide ( ) <= 0 || pixels.to.high ( ) <= 0 )
		return status::BAD_HEADER;

	fine = pict_canvas ( file, pixels );
	file.found = file.looking;
	file.drawn += file.work.bytes ( ) / 4;

	if ( fine != status::OK || file.found )
		return fine;

	if ( file.drawn > PICT_MOST_DRAWN )
		return status::TOO_LARGE;

	for ( int32_t y = 0; y < plain.height; y++ ) {

		pixels.row.clear ( );
		pixels.row.add ( plain.row ( y ), plain.width * 3 );
		pict_put ( file, pixels, y );

	}

	return status::OK;

}

int32_t image::pict_near ( double value ) {

	return static_cast < int32_t > ( stock::floor ( stock::clamp ( value, -PICT_FAR, PICT_FAR ) + 0.5 ) );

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

	int64_t start = file.at;

	file.looking = true;

	status fine = pict_run ( file );

	if ( fine != status::OK )
		return fine;

	file.at = start;
	file.looking = false;
	file.coded = false;
	file.last = pict_shape ( );
	file.pen = pict_pen ( );
	file.type = pict_type ( );
	fine = pict_run ( file );

	if ( fine != status::OK )
		return fine;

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