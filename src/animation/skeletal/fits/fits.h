#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "stock/math/vectors/vectors.h"

#define FITS_TRAVEL_MOST 10.0f
#define FITS_MOVE_MOST 10.0f
#define FITS_TURN_MOST 360.0f

namespace animation {

	struct body_fit_part {

		int32_t part = -1;
		float weight = 1.0f;
		stock::vector3 turn;

	};

	struct body_fit {

		stock::text path;
		float travel = 1.0f;
		float rise = 0.0f;
		float apart = 0.0f;
		float touch = 1.0f;
		stock::list < body_fit_part > parts;

	};

	int32_t fits_find ( const stock::list < body_fit >& in, const char* path );

	int32_t fits_part_find ( const body_fit& in, int32_t part );

	bool fits_usual ( const body_fit& of );

	bool fits_right ( const body_fit& of, stock::text& why );

	bool fits_read ( const stock::json_document& json, int32_t node, stock::list < body_fit >& out, stock::text& why );

	bool fits_read_part ( const stock::json_document& json, int32_t node, body_fit_part& out );

	void fits_write ( const stock::list < body_fit >& from, stock::json_writer& to );

}