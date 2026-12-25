#pragma once

#include "tests/suite/suite.h"
#include "fonts/file/face/face.h"
#include "fonts/text/spares/spares.h"

namespace tests {

	bool spares_font ( uint32_t code, int32_t advance, int32_t units, stock::list < uint8_t >& bytes, fonts::face& font );

	void spares_draw_what_a_font_lacks ( check& report );

	void spares_keep_marks_with_their_letters ( check& report );

	void spares_come_from_a_style_sheet ( check& report );

	void spares_come_in_order ( check& report );

	void spares_skip_what_cannot_be_read ( check& report );

	void spares_find_installed_fonts ( check& report );

	void spares_tests ( suite& into );

}