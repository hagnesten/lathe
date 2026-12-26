#include "gui/languages/flags/flags.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/text/text.h"

constinit const gui::flag_part gui::flags_parts [ FLAGS_PARTS ] = {

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 2.0f, 0.0f, 0xB22234u },
	{ flag_kind::BOX, 0.0f, 0.153846f, 3.0f, 0.153846f, 0.0f, 0xFFFFFFu },
	{ flag_kind::BOX, 0.0f, 0.461538f, 3.0f, 0.153846f, 0.0f, 0xFFFFFFu },
	{ flag_kind::BOX, 0.0f, 0.769231f, 3.0f, 0.153846f, 0.0f, 0xFFFFFFu },
	{ flag_kind::BOX, 0.0f, 1.076923f, 3.0f, 0.153846f, 0.0f, 0xFFFFFFu },
	{ flag_kind::BOX, 0.0f, 1.384615f, 3.0f, 0.153846f, 0.0f, 0xFFFFFFu },
	{ flag_kind::BOX, 0.0f, 1.692308f, 3.0f, 0.153846f, 0.0f, 0xFFFFFFu },
	{ flag_kind::BOX, 0.0f, 0.0f, 1.2f, 1.076923f, 0.0f, 0x3C3B6Eu },
	{ flag_kind::STAR, 0.24f, 0.24f, 0.13f, 0.0f, -90.0f, 0xFFFFFFu },
	{ flag_kind::STAR, 0.6f, 0.24f, 0.13f, 0.0f, -90.0f, 0xFFFFFFu },
	{ flag_kind::STAR, 0.96f, 0.24f, 0.13f, 0.0f, -90.0f, 0xFFFFFFu },
	{ flag_kind::STAR, 0.42f, 0.54f, 0.13f, 0.0f, -90.0f, 0xFFFFFFu },
	{ flag_kind::STAR, 0.78f, 0.54f, 0.13f, 0.0f, -90.0f, 0xFFFFFFu },
	{ flag_kind::STAR, 0.24f, 0.84f, 0.13f, 0.0f, -90.0f, 0xFFFFFFu },
	{ flag_kind::STAR, 0.6f, 0.84f, 0.13f, 0.0f, -90.0f, 0xFFFFFFu },
	{ flag_kind::STAR, 0.96f, 0.84f, 0.13f, 0.0f, -90.0f, 0xFFFFFFu },

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 2.0f, 0.0f, 0xAA151Bu },
	{ flag_kind::BOX, 0.0f, 0.5f, 3.0f, 1.0f, 0.0f, 0xF1BF00u },

	{ flag_kind::BOX, 0.0f, 0.0f, 1.0f, 2.0f, 0.0f, 0x0055A4u },
	{ flag_kind::BOX, 1.0f, 0.0f, 1.0f, 2.0f, 0.0f, 0xFFFFFFu },
	{ flag_kind::BOX, 2.0f, 0.0f, 1.0f, 2.0f, 0.0f, 0xEF4135u },

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 0.666667f, 0.0f, 0x000000u },
	{ flag_kind::BOX, 0.0f, 0.666667f, 3.0f, 0.666667f, 0.0f, 0xDD0000u },
	{ flag_kind::BOX, 0.0f, 1.333333f, 3.0f, 0.666667f, 0.0f, 0xFFCE00u },

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 2.0f, 0.0f, 0x006AA7u },
	{ flag_kind::BOX, 0.9375f, 0.0f, 0.375f, 2.0f, 0.0f, 0xFECC02u },
	{ flag_kind::BOX, 0.0f, 0.8f, 3.0f, 0.4f, 0.0f, 0xFECC02u },

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 2.0f, 0.0f, 0xE30A17u },
	{ flag_kind::DISC, 1.0f, 1.0f, 0.5f, 0.0f, 0.0f, 0xFFFFFFu },
	{ flag_kind::DISC, 1.125f, 1.0f, 0.4f, 0.0f, 0.0f, 0xE30A17u },
	{ flag_kind::STAR, 1.641667f, 1.0f, 0.25f, 0.0f, 180.0f, 0xFFFFFFu },

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 0.666667f, 0.0f, 0xFFFFFFu },
	{ flag_kind::BOX, 0.0f, 0.666667f, 3.0f, 0.666667f, 0.0f, 0x0039A6u },
	{ flag_kind::BOX, 0.0f, 1.333333f, 3.0f, 0.666667f, 0.0f, 0xD52B1Eu },

	{ flag_kind::BOX, 0.0f, 0.0f, 1.0f, 2.0f, 0.0f, 0x009246u },
	{ flag_kind::BOX, 1.0f, 0.0f, 1.0f, 2.0f, 0.0f, 0xFFFFFFu },
	{ flag_kind::BOX, 2.0f, 0.0f, 1.0f, 2.0f, 0.0f, 0xCE2B37u },

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 2.0f, 0.0f, 0x009B3Au },
	{ flag_kind::DIAMOND, 1.5f, 1.0f, 1.25f, 0.83f, 0.0f, 0xFEDF00u },
	{ flag_kind::DISC, 1.5f, 1.0f, 0.5f, 0.0f, 0.0f, 0x002776u },
	{ flag_kind::BAND, 1.5f, 0.97f, 0.49f, 0.055f, 14.0f, 0xFFFFFFu },

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 1.0f, 0.0f, 0xFFFFFFu },
	{ flag_kind::BOX, 0.0f, 1.0f, 3.0f, 1.0f, 0.0f, 0xDC143Cu },

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 1.0f, 0.0f, 0x0057B7u },
	{ flag_kind::BOX, 0.0f, 1.0f, 3.0f, 1.0f, 0.0f, 0xFFD700u },

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 2.0f, 0.0f, 0xFFFFFFu },
	{ flag_kind::DISC, 1.5f, 1.0f, 0.6f, 0.0f, 0.0f, 0xBC002Du },

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 2.0f, 0.0f, 0xFFFFFFu },
	{ flag_kind::DISC, 1.5f, 1.0f, 0.5f, 0.0f, 0.0f, 0x0047A0u },
	{ flag_kind::HALF, 1.5f, 1.0f, 0.5f, 0.0f, -56.31f, 0xCD2E3Au },
	{ flag_kind::DISC, 1.292f, 0.8613f, 0.25f, 0.0f, 0.0f, 0xCD2E3Au },
	{ flag_kind::DISC, 1.708f, 1.1387f, 0.25f, 0.0f, 0.0f, 0x0047A0u },
	{ flag_kind::BAND, 0.8427f, 0.5618f, 0.25f, 0.0417f, -56.31f, 0x000000u },
	{ flag_kind::BAND, 0.737f, 0.4913f, 0.25f, 0.0417f, -56.31f, 0x000000u },
	{ flag_kind::BAND, 0.6322f, 0.4214f, 0.25f, 0.0417f, -56.31f, 0x000000u },
	{ flag_kind::BAND, 2.1573f, 1.4382f, 0.25f, 0.0417f, -56.31f, 0x000000u },
	{ flag_kind::BAND, 2.263f, 1.5087f, 0.25f, 0.0417f, -56.31f, 0x000000u },
	{ flag_kind::BAND, 2.3678f, 1.5786f, 0.25f, 0.0417f, -56.31f, 0x000000u },
	{ flag_kind::BAND, 2.263f, 1.5087f, 0.19f, 0.0208f, 33.69f, 0xFFFFFFu },
	{ flag_kind::BAND, 2.1573f, 0.5618f, 0.25f, 0.0417f, 56.31f, 0x000000u },
	{ flag_kind::BAND, 2.263f, 0.4913f, 0.25f, 0.0417f, 56.31f, 0x000000u },
	{ flag_kind::BAND, 2.3678f, 0.4214f, 0.25f, 0.0417f, 56.31f, 0x000000u },
	{ flag_kind::BAND, 2.1573f, 0.5618f, 0.05f, 0.0208f, -33.69f, 0xFFFFFFu },
	{ flag_kind::BAND, 2.3678f, 0.4214f, 0.05f, 0.0208f, -33.69f, 0xFFFFFFu },
	{ flag_kind::BAND, 0.8427f, 1.4382f, 0.25f, 0.0417f, 56.31f, 0x000000u },
	{ flag_kind::BAND, 0.737f, 1.5087f, 0.25f, 0.0417f, 56.31f, 0x000000u },
	{ flag_kind::BAND, 0.6322f, 1.5786f, 0.25f, 0.0417f, 56.31f, 0x000000u },
	{ flag_kind::BAND, 0.737f, 1.5087f, 0.05f, 0.0208f, -33.69f, 0xFFFFFFu },

	{ flag_kind::BOX, 0.0f, 0.0f, 3.0f, 2.0f, 0.0f, 0xDE2910u },
	{ flag_kind::STAR, 0.5f, 0.5f, 0.3f, 0.0f, -90.0f, 0xFFDE00u },
	{ flag_kind::STAR, 1.0f, 0.2f, 0.1f, 0.0f, 149.04f, 0xFFDE00u },
	{ flag_kind::STAR, 1.2f, 0.4f, 0.1f, 0.0f, 171.87f, 0xFFDE00u },
	{ flag_kind::STAR, 1.2f, 0.7f, 0.1f, 0.0f, -164.05f, 0xFFDE00u },
	{ flag_kind::STAR, 1.0f, 0.9f, 0.1f, 0.0f, -141.34f, 0xFFDE00u }

};

constinit const gui::flag_row gui::flags_rows [ FLAGS_COUNT ] = {

	{ "en", "flag en", 0, 16, flags_made < 0 > },
	{ "es", "flag es", 16, 2, flags_made < 1 > },
	{ "fr", "flag fr", 18, 3, flags_made < 2 > },
	{ "de", "flag de", 21, 3, flags_made < 3 > },
	{ "sv", "flag sv", 24, 3, flags_made < 4 > },
	{ "tr", "flag tr", 27, 4, flags_made < 5 > },
	{ "ru", "flag ru", 31, 3, flags_made < 6 > },
	{ "it", "flag it", 34, 3, flags_made < 7 > },
	{ "pt-BR", "flag pt-BR", 37, 4, flags_made < 8 > },
	{ "pl", "flag pl", 41, 2, flags_made < 9 > },
	{ "uk", "flag uk", 43, 2, flags_made < 10 > },
	{ "ja", "flag ja", 45, 2, flags_made < 11 > },
	{ "ko", "flag ko", 47, 21, flags_made < 12 > },
	{ "zh-CN", "flag zh-CN", 68, 6, flags_made < 13 > }

};

int32_t gui::flags_find ( const char* code ) {

	for ( int32_t i = 0; code && i < FLAGS_COUNT; i++ )
		if ( stock::equal ( flags_rows [ i ].code, code ) )
			return i + 1;

	return FLAGS_NONE;

}

bool gui::flags_inside ( const flag_part& part, float x, float y ) {

	float dx = x - part.x;
	float dy = y - part.y;

	if ( part.kind == flag_kind::BOX )
		return dx >= 0.0f && dy >= 0.0f && dx < part.a && dy < part.b;

	if ( part.kind == flag_kind::DISC )
		return dx * dx + dy * dy <= part.a * part.a;

	if ( part.kind == flag_kind::DIAMOND )
		return stock::abs ( dx ) / part.a + stock::abs ( dy ) / part.b <= 1.0f;

	float turn = stock::radians ( part.angle );
	float along = dx * stock::cos ( turn ) + dy * stock::sin ( turn );
	float across = dy * stock::cos ( turn ) - dx * stock::sin ( turn );

	if ( part.kind == flag_kind::BAND )
		return stock::abs ( along ) <= part.a && stock::abs ( across ) <= part.b;

	if ( part.kind == flag_kind::HALF )
		return along >= 0.0f && dx * dx + dy * dy <= part.a * part.a;

	int32_t within = 0;

	for ( int32_t i = 0; i < 5; i++ ) {

		float side = turn + stock::radians ( 180.0f + 72.0f * static_cast < float > ( i ) );

		if ( dx * stock::cos ( side ) + dy * stock::sin ( side ) <= part.a * FLAGS_PENTAGRAM )
			within++;

	}

	return within >= 4;

}

uint32_t gui::flags_color ( const flag_row& row, float x, float y ) {

	for ( int32_t i = row.count - 1; i >= 0; i-- )
		if ( flags_inside ( flags_parts [ row.first + i ], x, y ) )
			return flags_parts [ row.first + i ].color;

	return 0u;

}

bool gui::flags_covers ( float x, float y ) {

	float dx = stock::max ( FLAGS_ROUND - stock::min ( x, FLAGS_ACROSS - x ), 0.0f );
	float dy = stock::max ( FLAGS_ROUND - stock::min ( y, FLAGS_DOWN - y ), 0.0f );

	return dx * dx + dy * dy <= FLAGS_ROUND * FLAGS_ROUND;

}

bool gui::flags_pixels ( const flag_row& row, int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba ) {

	if ( side <= 0 )
		return false;

	width = side;
	height = stock::max ( 1, static_cast < int32_t > ( static_cast < float > ( side ) * FLAGS_DOWN / FLAGS_ACROSS + 0.5f ) );
	rgba.clear ( );

	float step_x = FLAGS_ACROSS / static_cast < float > ( width * FLAGS_SAMPLES );
	float step_y = FLAGS_DOWN / static_cast < float > ( height * FLAGS_SAMPLES );

	for ( int32_t i = 0; i < width * height; i++ ) {

		int32_t column = i % width;
		int32_t line = i / width;
		bool edge = column == 0 || line == 0 || column == width - 1 || line == height - 1;
		float sum [ 3 ] = { 0.0f, 0.0f, 0.0f };
		int32_t covered = 0;

		for ( int32_t j = 0; j < FLAGS_SAMPLES * FLAGS_SAMPLES; j++ ) {

			float x = ( static_cast < float > ( column * FLAGS_SAMPLES + j % FLAGS_SAMPLES ) + 0.5f ) * step_x;
			float y = ( static_cast < float > ( line * FLAGS_SAMPLES + j / FLAGS_SAMPLES ) + 0.5f ) * step_y;

			if ( !flags_covers ( x, y ) )
				continue;

			uint32_t color = flags_color ( row, x, y );

			covered++;

			for ( int32_t k = 0; k < 3; k++ )
				sum [ k ] += static_cast < float > ( ( color >> ( 16 - k * 8 ) ) & 0xFFu );

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			float mean = covered > 0 ? sum [ k ] / static_cast < float > ( covered ) : 0.0f;

			if ( edge )
				mean += ( 128.0f - mean ) * FLAGS_EDGE;

			rgba.push ( static_cast < uint8_t > ( mean + 0.5f ) );

		}

		rgba.push ( static_cast < uint8_t > ( covered * 255 / ( FLAGS_SAMPLES * FLAGS_SAMPLES ) ) );

	}

	return true;

}