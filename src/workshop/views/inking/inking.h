#pragma once

#include "workshop/shell/shell.h"

#define INKING_SAMPLE_LINES 9
#define INKING_SWATCH 18.0f
#define INKING_FIELD 96.0f
#define INKING_NAME 160.0f

namespace workshop {

	void views_inking ( shell& made, stock::text& wanted );

	void views_inking_sample ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_inking_row ( shell& made, int32_t tone, stock::text& wanted );

	stock::text views_inking_line ( const shell& made, int32_t tone, const stock::text& color );

}