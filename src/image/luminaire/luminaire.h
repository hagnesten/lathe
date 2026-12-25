#pragma once

#include "image/picture/picture.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define LUMINAIRE_ANGLES_MOST 2048
#define LUMINAIRE_NUMBERS 13
#define LUMINAIRE_DOWN 1
#define LUMINAIRE_ACROSS 2
#define LUMINAIRE_UPRIGHT 3

namespace image {

	struct luminaire {

		stock::list < float > down;
		stock::list < float > around;
		stock::list < float > candelas;
		stock::list < float > tilts;
		stock::list < float > shares;
		int32_t kind = LUMINAIRE_DOWN;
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

	bool luminaire_spans ( const luminaire& from );

	bool luminaire_tilts ( luminaire_reader& from, luminaire& out );

	bool luminaire_read ( const char* letters, int32_t size, luminaire& out );

	float luminaire_between ( const stock::list < float >& angles, float angle, int32_t& below );

	float luminaire_measured ( const luminaire& from, float row, float turn );

	float luminaire_candelas ( const luminaire& from, float down, float around );

	float luminaire_aimed ( const luminaire& from, float down, float around );

	float luminaire_tilted ( const stock::list < float >& tilts, const stock::list < float >& shares, float degrees );

	bool luminaire_picture ( const luminaire& from, int32_t side, picture& out );

	float luminaire_mean ( const picture& from, bool ahead = false );

}