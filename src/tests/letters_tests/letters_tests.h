#pragma once

#include "tests/suite/suite.h"
#include "fonts/file/face/face.h"
#include "fonts/writing/builder/builder.h"
#include "fonts/writing/trimming/trimming.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define LETTERS_ROUNDS 3000

namespace tests {

	void letters_swaps ( stock::list < uint8_t >& out );

	void letters_font ( bool cff, bool swaps, stock::list < uint8_t >& out );

	bool letters_cut ( const stock::list < uint8_t >& from, const char* kept, stock::list < uint8_t >& out, fonts::face& font );

	bool letters_same ( const fonts::face& one, const fonts::face& other, uint32_t glyph );

	bool letters_empty ( const fonts::face& font, uint32_t glyph );

	void letters_keep_their_shapes ( check& report );

	void letters_keep_what_they_turn_into ( check& report );

	void letters_come_in_sets ( check& report );

	void letters_follow_a_font_in_the_game ( check& report );

	void letters_follow_the_languages ( check& report );

	void letters_survive_damage ( check& report );

	void letters_tests ( suite& into );

}