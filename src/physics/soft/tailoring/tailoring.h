#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/soft/forms/forms.h"

#define TAILORING_STEPS_MOST 64
#define TAILORING_WAYS 8
#define TAILORING_MOST 1000.0f
#define TAILORING_HALF 0.5f
#define TAILORING_NEAR 1.0e-4f
#define TAILORING_FACING 0.7071068f
#define TAILORING_FINER_MOST 4

namespace physics {

	inline constexpr const char* tailoring_ways [ TAILORING_WAYS ] = { "hold", "free", "firm", "bend", "weigh", "strong", "cut", "finer" };

	enum class tailor_way : uint32_t {

		HOLD = 0,
		FREE = 1,
		FIRM = 2,
		BEND = 3,
		WEIGH = 4,
		STRONG = 5,
		CUT = 6,
		FINER = 7

	};

	struct tailor_step {

		tailor_way way = tailor_way::HOLD;
		stock::vector3 from;
		stock::vector3 to = { 1.0f, 1.0f, 1.0f };
		stock::vector3 facing;
		float amount = 2.0f;
		float fade = 0.0f;
		bool rim = false;

		bool operator== ( const tailor_step& other ) const = default;

	};

	struct tailor_base {

		bounds box;
		stock::list < uint8_t > rims;
		stock::list < stock::vector3 > normals;

	};

	bool tailoring_read ( const char* from, stock::list < tailor_step >& out, stock::text& why );

	bool tailoring_read_step ( const stock::text& from, tailor_step& out, stock::text& why );

	bool tailoring_word ( const stock::text& name, const stock::text& value, tailor_step& out );

	bool tailoring_fits ( const tailor_step& step, stock::text& why );

	bool tailoring_suits ( const stock::list < tailor_step >& steps, bool cloth, bool model, stock::text& why );

	stock::text tailoring_write ( const stock::list < tailor_step >& steps );

	void tailoring_write_step ( const tailor_step& step, stock::writer& out );

	bool tailoring_scales ( tailor_way way );

	stock::vector3 tailoring_inside ( const bounds& of, stock::vector3 at );

	float tailoring_share ( const tailor_step& step, stock::vector3 inside, stock::vector3 normal, bool rim );

	void tailoring_rim ( const soft_form& of, stock::list < uint8_t >& out );

	void tailoring_normals ( const soft_form& of, stock::list < stock::vector3 >& out );

	void tailoring_measure ( const soft_form& of, tailor_base& out );

	float tailoring_reach ( const tailor_step& step, const tailor_base& base, const soft_form& of, int32_t point );

	void tailoring_apply ( const stock::list < tailor_step >& steps, soft_form& of );

	void tailoring_cut ( const stock::list < uint8_t >& gone, soft_form& of );

	int32_t tailoring_finer ( const stock::list < tailor_step >& steps );

	void tailoring_split ( stock::list < stock::vector3 >& points, stock::list < stock::vector2 >& pictures, stock::list < int32_t >& corners );

}