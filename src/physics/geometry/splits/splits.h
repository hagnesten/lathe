#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/hulls/hulls.h"

#define SPLITS_MOST 64
#define SPLITS_PLACES 24
#define SPLITS_EVEN 7
#define SPLITS_SAMPLES 1024
#define SPLITS_THIN 0.00001f
#define SPLITS_FACING 0.0001f
#define SPLITS_GAIN 0.999f
#define SPLITS_SWELL 1.05f
#define SPLITS_WAYS 27
#define SPLITS_NEAR 0.7f

namespace physics {

	struct split_settings {

		int32_t most = 16;
		float slack = 0.02f;

		bool operator== ( const split_settings& other ) const = default;

	};

	struct split_face {

		stock::vector3 corners [ 3 ];
		stock::vector3 normal;
		float weight = 1.0f;

	};

	struct split_part {

		stock::list < split_face > faces;
		hull solid;
		float empty = 0.0f;
		float deepest = 0.0f;

	};

	struct split_cut {

		int32_t axis = -1;
		float place = 0.0f;
		float empty = 0.0f;

	};

	bool splits_build ( const stock::vector3* points, int32_t count, const int32_t* corners, int32_t triangles, const split_settings& how, stock::list < hull >& out, stock::text& why );

	bool splits_measure ( split_part& of, stock::text& why );

	float splits_area ( const split_face& face );

	void splits_sample ( const split_part& of, split_part& out );

	float splits_exit ( const hull& around, stock::vector3 point, stock::vector3 way );

	float splits_depth ( const hull& around, stock::vector3 point, stock::vector3 normal );

	void splits_side ( const stock::list < split_face >& from, int32_t axis, float place, bool above, float thin, stock::list < split_face >& out );

	void splits_places ( const split_part& of, int32_t axis, float slack, stock::list < float >& out );

	split_cut splits_choose ( const split_part& whole, float slack, float thin );

	void splits_join ( stock::list < split_part >& parts, float slack );

}