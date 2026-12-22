#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "physics/soft/forms/forms.h"
#include "physics/soft/tearing/tearing.h"

#define WEAVING_PULL 100.0f
#define WEAVING_GIVE_LEAST 1.0e-6f
#define WEAVING_BEND_LEAST 1.0e-9f
#define WEAVING_SLANT 0.05f
#define WEAVING_AREA_LEAST 1.0e-12f

namespace physics {

	struct fabric {

		float weight = 0.2f;
		float stretch = 0.005f;
		float shear = 0.05f;
		float bend = 0.00005f;

		bool operator== ( const fabric& other ) const = default;

	};

	struct weaving_side {

		uint64_t key = 0;
		int32_t face = 0;
		int32_t far = 0;

	};

	struct weaving_edge {

		int32_t ends [ 2 ] = { };
		int32_t far [ 2 ] = { -1, -1 };
		float area = 0.0f;

	};

	void weaving_sheet ( stock::vector2 size, int32_t columns, int32_t rows, const fabric& how, soft_form& out );

	bool weaving_model ( const stock::vector3* points, const stock::vector2* pictures, int32_t count, const int32_t* corners, int32_t triangles, const fabric& how, soft_form& out, stock::text& why );

	void weaving_torn ( const soft_form& whole, const soft_rips& rips, const fabric& how, bool woven, soft_form& out );

	void weaving_finish ( const fabric& how, bool woven, soft_form& of );

	void weaving_edges ( const soft_form& of, stock::list < weaving_edge >& out );

	float weaving_area ( const soft_form& of, const soft_face& face );

	soft_fold weaving_fold ( const soft_form& of, const weaving_edge& edge, float bend );

	float weaving_cotangent ( stock::vector3 a, stock::vector3 b );

}