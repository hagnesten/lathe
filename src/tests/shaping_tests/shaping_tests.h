#pragma once

#include "tests/suite/suite.h"
#include "fonts/file/face/face.h"
#include "fonts/text/layout/layout.h"

#define SHAPING_TEST_BEH 1
#define SHAPING_TEST_BEH_FIRST 2
#define SHAPING_TEST_BEH_MIDDLE 3
#define SHAPING_TEST_BEH_LAST 4
#define SHAPING_TEST_LAM 5
#define SHAPING_TEST_ALEF 6
#define SHAPING_TEST_LAM_ALEF 7
#define SHAPING_TEST_MARK 8
#define SHAPING_TEST_GLYPHS 9

namespace tests {

	void shaping_words ( const uint32_t* words, int32_t count, stock::list < uint8_t >& out );

	void shaping_swaps ( stock::list < uint8_t >& out );

	void shaping_marks ( stock::list < uint8_t >& out );

	bool shaping_font ( stock::list < uint8_t >& bytes, fonts::face& font );

	bool shaping_shows ( const fonts::text_layout& made, const uint32_t* glyphs, int32_t count );

	void shaping_joins_letters ( check& report );

	void shaping_makes_joined_pairs ( check& report );

	void shaping_puts_marks_on_letters ( check& report );

	void shaping_survives_damage ( check& report );

	void shaping_works_with_installed_fonts ( check& report );

	void shaping_tests ( suite& into );

}