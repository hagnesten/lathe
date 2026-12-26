#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/shared/shared.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"

#define SURVEY_CELLS_MOST 16384

namespace models {

	struct land_survey {

		stock::text path;
		int64_t size = 0;
		int64_t changed = 0;
		int32_t columns = 0;
		int32_t rows = 0;
		float cell [ 2 ] = { };
		float low = 0.0f;
		float high = 0.0f;
		stock::list < float > heights;
		stock::list < uint8_t > holes;

	};

	struct survey_shelf {

		stock::spin guard;
		stock::shared < land_survey >* kept = nullptr;

	};

	extern survey_shelf surveys_now;

	bool surveys_find ( const stock::text& path, stock::shared < land_survey >& out, stock::text& why );

	void surveys_close ( );

	bool surveys_read ( const stock::text& path, land_survey& out, stock::text& why );

	bool surveys_decode ( const stock::text& path, const stock::list < uint8_t >& bytes, land_survey& out, stock::text& why );

	void surveys_take ( land_survey& out, const int32_t ( &sides ) [ 2 ], stock::list < float >& heights, const stock::list < uint8_t >& clear );

	bool surveys_open ( const land_survey& in, int32_t column, int32_t row );

	float surveys_height ( const land_survey& in, float across, float down );

}