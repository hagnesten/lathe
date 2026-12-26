#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "fonts/text/layout/layout.h"
#include "sdk/lathe/lathe.h"
#include "workshop/actions/actions.h"
#include "workshop/engraving/engraving.h"

#define LETTERING_MOST 1000
#define LETTERING_CORNERS_MOST 600000

namespace workshop {

	struct lettering_glyph {

		uint32_t glyph = 0;
		engraved_form form;

	};

	struct lettering_line {

		int32_t first = 0;
		int32_t count = 0;
		float width = 0.0f;
		float y = 0.0f;

	};

	void lettering_register ( action_registry& registry );

	stock::text lettering_words ( const char* from );

	bool lettering_font ( const char* path, stock::list < uint8_t >& bytes, fonts::face& out );

	const engraved_form& lettering_form ( const fonts::face& font, uint32_t glyph, stock::list < lettering_glyph >& known );

	void lettering_lines ( const fonts::face& font, const lathe::text_3d& rule, fonts::text_layout& made, stock::list < lettering_glyph >& known, stock::list < lettering_line >& out );

	void lettering_finish ( models::model& made );

	void lettering_build ( lathe::desk& at, const void* const* parts );

	bool lettering_make ( action_context& at, const action_values& given, action_result& out );

}