#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/guessing/guessing.h"
#include "workshop/shell/shell.h"

#define GUESSES_FIELD_WIDTH 90.0f
#define GUESSES_VALUE_WIDTH 56.0f

namespace workshop {

	void views_guesses ( shell& made, bool narrow );

	void views_guesses_fields ( shell& made, const stock::list < guess_row >& rows, int32_t picked );

}