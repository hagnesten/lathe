#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

namespace tests {

	void pict_put_words ( stock::list < uint8_t >& into, int32_t down, int32_t across, const char* words );

	void pict_put_type ( stock::list < uint8_t >& into, int32_t font, int32_t face, int32_t size );

	double pict_ink_sum ( const image::picture& made, int32_t left, int32_t top, int32_t right, int32_t bottom );

	bool pict_words_shown ( const stock::list < uint8_t >& body, image::picture& made );

	void strokes_draw_every_letter ( check& report );

	void pict_words_stand_where_they_should ( check& report );

	void pict_words_take_every_style ( check& report );

	void pict_words_mix_with_what_is_there ( check& report );

	void pict_words_survive_damage ( check& report );

	void pict_words_tests ( suite& into );

}