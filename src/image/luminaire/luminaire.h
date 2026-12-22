#pragma once

#include "image/picture/picture.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define LUMINAIRE_ANGLES_MOST 2048
#define LUMINAIRE_NUMBERS 13

namespace image {

	struct luminaire {

		stock::list < float > down;
		stock::list < float > around;
		stock::list < float > candelas;
		float peak = 0.0f;
		stock::text problem;

	};

	struct luminaire_reader {

		const char* letters = nullptr;
		int32_t size = 0;
		int32_t at = 0;

	};

	bool luminaire_fail ( luminaire& out, const char* why );

	stock::text luminaire_line ( luminaire_reader& from );

	bool luminaire_numbers ( luminaire_reader& from, int32_t count, stock::list < float >& out );

	bool luminaire_rises ( const stock::list < float >& angles );

	bool luminaire_read ( const char* letters, int32_t size, luminaire& out );

	float luminaire_between ( const stock::list < float >& angles, float angle, int32_t& below );

	float luminaire_candelas ( const luminaire& from, float down, float around );

	bool luminaire_picture ( const luminaire& from, int32_t side, picture& out );

	float luminaire_mean ( const picture& from );

}