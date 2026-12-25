#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "models/gathering/gathering.h"

#define STRANDS_SIDES 8
#define STRANDS_SIDES_FINE 5
#define STRANDS_SIDES_MANY 3
#define STRANDS_STEPS 8
#define STRANDS_STEPS_FINE 4
#define STRANDS_STEPS_MANY 2
#define STRANDS_FINE 20000
#define STRANDS_MANY 200000
#define STRANDS_SAMPLES_MOST 2097152
#define STRANDS_THIN 0.002f
#define STRANDS_GRAIN 0.005f
#define STRANDS_BALL 12
#define STRANDS_BALL_FACES 20
#define STRANDS_BALL_SHORT 0.5257311f
#define STRANDS_BALL_LONG 0.8506508f
#define STRANDS_NEAR 1.0e-12f

namespace models {

	enum class strand_shape : uint8_t {

		STRAIGHT,
		BEZIER,
		SPLINE,
		THROUGH,
		KNOTTED,
		LOOSE

	};

	enum class strand_ends : uint8_t {

		OPEN,
		PINNED,
		CLOSED

	};

	struct strand_set {

		stock::list < int32_t > counts;
		stock::list < int32_t > orders;
		stock::list < double > knots;
		stock::list < double > weights;
		int32_t points = 0;
		strand_shape shape = strand_shape::STRAIGHT;
		strand_ends ends = strand_ends::OPEN;

	};

	struct strand_line {

		int32_t curve = 0;
		int32_t first = 0;
		int32_t count = 0;
		int32_t lean = -1;
		bool closed = false;

	};

	struct strand_sample {

		int32_t first = 0;
		int32_t curve = 0;
		int32_t low = 0;
		int32_t high = 0;
		float part = 0.0f;

	};

	struct strand_plan {

		stock::list < strand_line > lines;
		stock::list < strand_sample > samples;
		stock::list < int32_t > from;
		stock::list < float > shares;
		int32_t points = 0;
		int32_t curves = 0;
		int32_t ends = 0;
		int32_t sides = STRANDS_SIDES;
		int32_t steps = STRANDS_STEPS;
		float wide = 0.0f;
		bool loose = false;

	};

	int32_t strands_order ( const strand_set& set, int32_t curve );

	int32_t strands_spans ( const strand_set& set, int32_t curve );

	bool strands_plan ( const strand_set& set, strand_plan& out, stock::text& why );

	bool strands_knots ( const strand_set& set, int32_t curve, int64_t& at, stock::list < double >& out, stock::text& why );

	void strands_share ( strand_plan& plan, int32_t point, float share );

	void strands_sample ( const strand_set& set, strand_plan& plan, int32_t first, int32_t count, int32_t span, float part );

	void strands_knotted ( const strand_set& set, strand_plan& plan, const stock::list < double >& knots, int32_t first, int32_t count, int32_t span, float part );

	bool strands_spread ( const strand_plan& plan, const stock::list < float >& values, int32_t width, stock::list < float >& out );

	void strands_place ( strand_plan& plan, const stock::list < float >& points, const stock::list < float >& widths, stock::list < float >& out );

	stock::vector3 strands_side ( strand_line& line, const stock::vector3& along );

	stock::vector3 strands_along ( const strand_line& line, const stock::list < float >& spots, int32_t at, const stock::vector3& before );

	void strands_tube ( const strand_plan& plan, strand_line& line, const stock::list < float >& spots, const stock::list < float >& thick, stock::list < float >& out );

	void strands_ball ( const stock::vector3& at, float around, stock::list < float >& out );

	void strands_faces ( const strand_plan& plan, const stock::list < int32_t >& tints, gathering& shape );

	void strands_face ( gathering& shape, const int32_t* corners, const int32_t* tints, int32_t count );

}