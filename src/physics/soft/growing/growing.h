#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/text/text.h"
#include "physics/soft/filling/filling.h"
#include "physics/soft/forms/forms.h"

#define GROWING_TRIES 8
#define GROWING_POINTS_LEAST 4
#define GROWING_POINTS_MOST 32
#define GROWING_STRANDS_MOST 1024
#define GROWING_LOCKS_MOST 16384
#define GROWING_SHORTEST 0.001f
#define GROWING_STIFF_LEAST 1.0e-12f

namespace physics {

	struct hair_rule {

		int32_t strands = 160;
		int32_t locks = 1600;
		int32_t points = 10;
		int32_t seed = 1;
		float cover = 0.5f;
		float length = 0.3f;
		float uneven = 0.2f;
		float lie = 0.7f;
		stock::vector3 comb;
		float weight = 0.001f;
		float bend = 1.0e-7f;
		float hold = 0.02f;
		float width = 0.003f;

		bool operator== ( const hair_rule& other ) const = default;

	};

	struct hair_root {

		stock::vector3 at;
		stock::vector3 out;

	};

	struct hair_ground {

		stock::list < int32_t > faces;
		stock::list < float > sums;

	};

	bool growing_hair ( const fill_surface& scalp, const hair_rule& how, soft_form& out, stock::text& why );

	void growing_ground ( const fill_surface& scalp, float cover, hair_ground& out );

	hair_root growing_root ( const fill_surface& scalp, const hair_ground& ground, stock::random_state& from );

	hair_root growing_apart ( const fill_surface& scalp, const hair_ground& ground, const stock::list < hair_root >& roots, stock::random_state& from );

	void growing_strand ( const hair_root& root, const hair_rule& how, float length, soft_form& out, stock::list < soft_fold >& folds );

	void growing_bends ( const stock::list < soft_fold >& folds, soft_form& out );

	soft_lock growing_lock ( const stock::list < hair_root >& roots, stock::vector3 at );

}