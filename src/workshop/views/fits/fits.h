#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/fits/fits.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/shell/shell.h"

#define FITS_TITLE_WIDTH 100.0f

namespace workshop {

	struct fit_field {

		const char* title = nullptr;
		const char* name = nullptr;
		const char* tip = nullptr;
		float value = 0.0f;

	};

	void views_fits_field ( shell& made, const fit_field& field, int32_t index, const stock::text& line, stock::text& wanted );

	void views_fits ( shell& made, uint64_t id, const animation::shelf_model& model, stock::text& wanted );

}