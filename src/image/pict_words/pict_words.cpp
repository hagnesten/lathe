#include "image/pict_words/pict_words.h"
#include "fonts/builtin/strokes/strokes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"

const uint16_t image::pict_roman [ PICT_ROMAN ] = {
	0xC4, 0xC5, 0xC7, 0xC9, 0xD1, 0xD6, 0xDC, 0xE1, 0xE0, 0xE2, 0xE4, 0xE3, 0xE5, 0xE7, 0xE9, 0xE8,
	0xEA, 0xEB, 0xED, 0xEC, 0xEE, 0xEF, 0xF1, 0xF3, 0xF2, 0xF4, 0xF6, 0xF5, 0xFA, 0xF9, 0xFB, 0xFC,
	0x2020, 0xB0, 0xA2, 0xA3, 0xA7, 0x2022, 0xB6, 0xDF, 0xAE, 0xA9, 0x2122, 0xB4, 0xA8, 0x2260, 0xC6, 0xD8,
	0x221E, 0xB1, 0x2264, 0x2265, 0xA5, 0xB5, 0x2202, 0x2211, 0x220F, 0x3C0, 0x222B, 0xAA, 0xBA, 0x3A9, 0xE6, 0xF8,
	0xBF, 0xA1, 0xAC, 0x221A, 0x192, 0x2248, 0x2206, 0xAB, 0xBB, 0x2026, 0xA0, 0xC0, 0xC3, 0xD5, 0x152, 0x153,
	0x2013, 0x2014, 0x201C, 0x201D, 0x2018, 0x2019, 0xF7, 0x25CA, 0xFF, 0x178, 0x2044, 0x20AC, 0x2039, 0x203A, 0xFB01, 0xFB02,
	0x2021, 0xB7, 0x201A, 0x201E, 0x2030, 0xC2, 0xCA, 0xC1, 0xCB, 0xC8, 0xCD, 0xCE, 0xCF, 0xCC, 0xD3, 0xD4,
	0xF8FF, 0xD2, 0xDA, 0xDB, 0xD9, 0x131, 0x2C6, 0x2DC, 0xAF, 0x2D8, 0x2D9, 0x2DA, 0xB8, 0x2DD, 0x2DB, 0x2C7
};

bool image::pict_type::mono ( ) const {

	return font == PICT_FONT_MONACO || font == PICT_FONT_COURIER || even.find ( font ) >= 0;

}

void image::pict_type::place ( const uint8_t* ratio ) {

	const int32_t sides [ 4 ] = { static_cast < int16_t > ( stock::read_be16 ( ratio ) ), static_cast < int16_t > ( stock::read_be16 ( ratio + 2 ) ), static_cast < int16_t > ( stock::read_be16 ( ratio + 4 ) ), static_cast < int16_t > ( stock::read_be16 ( ratio + 6 ) ) };

	down = sides [ 0 ] > 0 && sides [ 2 ] > 0 ? static_cast < double > ( sides [ 0 ] ) / sides [ 2 ] : 1.0;
	across = sides [ 1 ] > 0 && sides [ 3 ] > 0 ? static_cast < double > ( sides [ 1 ] ) / sides [ 3 ] : 1.0;

}

void image::pict_type::named ( const uint8_t* from, int64_t size ) {

	const char* const names [ PICT_WORDS_EVEN_NAMES ] = { "monaco", "courier", "mono", "menlo", "consolas" };

	if ( !from || size < 3 || from [ 2 ] > size - 3 )
		return;

	stock::text name ( reinterpret_cast < const char* > ( from + 3 ), from [ 2 ] );
	int32_t number = static_cast < int16_t > ( stock::read_be16 ( from ) );

	for ( const char* one : names )
		if ( stock::contains_folded ( name.get ( ), one ) && even.find ( number ) < 0 )
			even.push ( number );

}

bool image::pict_words_excuse ( const uint8_t* letters, int32_t count ) {

	stock::text said ( reinterpret_cast < const char* > ( letters ), count );

	return stock::contains_folded ( said.get ( ), "quicktime" ) || stock::contains_folded ( said.get ( ), "decompressor" ) || stock::contains_folded ( said.get ( ), "to see this picture" );

}

double image::pict_letter ( const pict_type& type, uint8_t letter, double x, fonts::flat& work, fonts::flat& out ) {

	bool foreign = type.font >= PICT_FONT_FOREIGN && letter >= PICT_ROMAN;
	uint32_t code = foreign ? 0 : letter < PICT_ROMAN ? letter : pict_roman [ letter - PICT_ROMAN ];
	double size = type.size > 0 ? stock::min ( type.size, PICT_WORDS_MOST_SIZE ) : PICT_WORDS_SIZE;
	double broad = ( type.face & PICT_FACE_NARROW ) != 0 ? PICT_WORDS_NARROW : ( type.face & PICT_FACE_BROAD ) != 0 ? PICT_WORDS_BROAD : 1.0f;
	double lean = ( type.face & PICT_FACE_LEANING ) != 0 ? PICT_WORDS_LEAN : 0.0f;
	double start = 0.0;
	float wide = 0.0f;
	bool even = type.mono ( );
	bool pair = code == 0xFB01 || code == 0xFB02;

	out.clear ( );

	if ( code < ' ' && !foreign )
		return 0.0;

	for ( int32_t i = 0; i < ( pair ? 2 : 1 ); i++ ) {

		if ( !fonts::strokes_letter ( pair ? i == 0 ? 'f' : code == 0xFB01 ? 'i' : 'l' : code, work, wide ) )
			fonts::strokes_letter ( 0x25A1, work, wide );

		double narrow = even && wide > PICT_WORDS_MONO ? PICT_WORDS_MONO / wide : 1.0;
		double shift = start + ( even ? ( PICT_WORDS_MONO - wide * narrow ) * 0.5 : 0.0 );
		int32_t began = out.points.count ( );

		for ( const fonts::point& one : work.points )
			out.points.push ( { static_cast < float > ( x + ( shift + one.x * narrow + one.y * lean ) * size * broad * type.across ), static_cast < float > ( type.y - one.y * size * type.down ) } );

		for ( int32_t end : work.ends )
			out.ends.push ( began + end );

		start += even ? PICT_WORDS_MONO : wide;

	}

	double step = start * size * broad + type.spread + ( code == ' ' ? type.more : type.gap * size );

	step = stock::max ( 0.0, step + ( ( type.face & PICT_FACE_BOLD ) != 0 ? size * ( PICT_WORDS_THICK - PICT_WORDS_THIN ) : 0.0 ) ) * type.across;

	if ( ( type.face & PICT_FACE_LINED ) != 0 ) {

		float under = static_cast < float > ( type.y + PICT_WORDS_UNDER * size * type.down );

		out.points.push ( { static_cast < float > ( x ), under } );
		out.points.push ( { static_cast < float > ( x + step ), under } );
		out.ends.push ( out.points.count ( ) );

	}

	return step;

}

double image::pict_letter_apart ( const fonts::flat& lines, double x, double y ) {

	double least = PICT_WORDS_FAR;
	int32_t at = 0;

	for ( int32_t end : lines.ends ) {

		for ( int32_t i = at; i < end; i++ ) {

			const fonts::point& from = lines.points [ i ];
			const fonts::point& to = lines.points [ i + 1 < end ? i + 1 : i ];
			double wide = to.x - from.x;
			double high = to.y - from.y;
			double whole = wide * wide + high * high;
			double along = whole > 0.0 ? stock::clamp ( ( ( x - from.x ) * wide + ( y - from.y ) * high ) / whole, 0.0, 1.0 ) : 0.0;
			double across = from.x + wide * along - x;
			double down = from.y + high * along - y;

			least = stock::min ( least, across * across + down * down );

		}

		at = end;

	}

	return stock::sqrt ( least );

}

double image::pict_letter_cover ( const pict_type& type, const fonts::flat& lines, double x, double y, double half, double fine ) {

	bool shaded = ( type.face & PICT_FACE_SHADED ) != 0;
	double apart = pict_letter_apart ( lines, x, y );

	if ( !shaded && ( type.face & PICT_FACE_OUTLINED ) == 0 )
		return stock::clamp ( ( half - apart ) * fine + 0.5, 0.0, 1.0 );

	double edge = stock::max ( half * 0.35, PICT_WORDS_LEAST / fine );
	double cover = stock::clamp ( ( edge - stock::abs ( apart - half ) ) * fine + 0.5, 0.0, 1.0 );

	if ( shaded && apart > half )
		cover = stock::max ( cover, stock::clamp ( ( half + edge - pict_letter_apart ( lines, x - half, y - half ) ) * fine + 0.5, 0.0, 1.0 ) );

	return cover;

}

void image::pict_letter_ink ( const pict_pen& pen, int32_t mode, double cover, uint8_t* pixel ) {

	int32_t way = mode < 32 ? mode & 3 : 1;
	const uint8_t* color = way == 3 ? pen.back : pen.front;

	if ( way == 2 ) {

		for ( int32_t k = 0; cover >= 0.5 && k < 3; k++ )
			pixel [ k ] = static_cast < uint8_t > ( 255 - pixel [ k ] );

	} else {

		double share = mode == PICT_WORDS_GRAY ? cover * 0.5 : cover;

		for ( int32_t k = 0; k < 3; k++ )
			pixel [ k ] = static_cast < uint8_t > ( pixel [ k ] + ( color [ k ] - pixel [ k ] ) * share + 0.5 );

	}

	pixel [ 3 ] = 255;

}

int64_t image::pict_words_put ( picture& work, const pict_box& frame, const pict_pen& pen, const pict_type& type, const uint8_t* letters, int32_t count, int64_t room ) {

	fonts::flat lines;
	fonts::flat spare;
	double size = type.size > 0 ? stock::min ( type.size, PICT_WORDS_MOST_SIZE ) : PICT_WORDS_SIZE;
	double across = static_cast < double > ( work.width ) / frame.wide ( );
	double down = static_cast < double > ( work.height ) / frame.high ( );
	double fine = stock::min ( across, down );
	double half = stock::max ( ( ( type.face & PICT_FACE_BOLD ) != 0 ? PICT_WORDS_THICK : PICT_WORDS_THIN ) * size * type.down * 0.5, PICT_WORDS_LEAST / fine );
	double x = type.x;
	int64_t drawn = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		double step = pict_letter ( type, letters [ i ], x, spare, lines );
		bool whole = type.mode == 0;
		double box [ 4 ] = { whole ? x : PICT_WORDS_FAR, whole ? type.y - PICT_WORDS_ASCENT * size * type.down : PICT_WORDS_FAR, whole ? x + step : -PICT_WORDS_FAR, whole ? type.y + PICT_WORDS_DESCENT * size * type.down : -PICT_WORDS_FAR };
		double reach = half * 2.5 + 1.0 / fine;

		for ( const fonts::point& one : lines.points ) {

			box [ 0 ] = stock::min ( box [ 0 ], one.x - reach );
			box [ 1 ] = stock::min ( box [ 1 ], one.y - reach );
			box [ 2 ] = stock::max ( box [ 2 ], one.x + reach );
			box [ 3 ] = stock::max ( box [ 3 ], one.y + reach );

		}

		int32_t first_u = static_cast < int32_t > ( stock::clamp ( ( box [ 0 ] - frame.left ) * across, 0.0, static_cast < double > ( work.width ) ) );
		int32_t first_v = static_cast < int32_t > ( stock::clamp ( ( box [ 1 ] - frame.top ) * down, 0.0, static_cast < double > ( work.height ) ) );
		int32_t last_u = static_cast < int32_t > ( stock::clamp ( ( box [ 2 ] - frame.left ) * across + 1.0, 0.0, static_cast < double > ( work.width ) ) );
		int32_t last_v = static_cast < int32_t > ( stock::clamp ( ( box [ 3 ] - frame.top ) * down + 1.0, 0.0, static_cast < double > ( work.height ) ) );

		drawn += 64 + static_cast < int64_t > ( stock::max ( last_u - first_u, 0 ) ) * stock::max ( last_v - first_v, 0 ) * ( 1 + lines.points.count ( ) );

		if ( drawn > room )
			return drawn;

		for ( int32_t v = first_v; v < last_v; v++ )
			for ( int32_t u = first_u; u < last_u; u++ ) {

				double at_x = frame.left + ( u + 0.5 ) / across;
				double at_y = frame.top + ( v + 0.5 ) / down;
				uint8_t* pixel = work.row ( v ) + u * 4;

				if ( pen.clipped && !pen.clip.has ( at_x, at_y ) )
					continue;

				if ( whole && at_x >= x && at_x < x + step && at_y >= type.y - PICT_WORDS_ASCENT * size * type.down && at_y < type.y + PICT_WORDS_DESCENT * size * type.down )
					pict_letter_ink ( pen, 3, 1.0, pixel );

				double cover = pict_letter_cover ( type, lines, at_x, at_y, half, fine );

				if ( cover > 0.0 )
					pict_letter_ink ( pen, type.mode, cover, pixel );

			}

		x += step;

	}

	return drawn;

}