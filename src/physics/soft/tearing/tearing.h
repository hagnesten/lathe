#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/soft/forms/forms.h"
#include "physics/soft/softness/softness.h"

#define TEARING_MOST 8

namespace physics {

	struct soft_tear {

		int32_t corner = 0;
		int32_t point = 0;

		bool operator== ( const soft_tear& other ) const = default;

	};

	struct soft_rips {

		stock::list < int32_t > splits;
		stock::list < soft_tear > tears;

	};

	struct tear_place {

		int32_t link = 0;
		float over = 0.0f;

	};

	bool tearing_run ( const soft_form& form, float strength, soft_state& of, soft_rips& rips );

	bool tearing_split ( const soft_form& form, int32_t point, stock::vector3 along, soft_state& of, soft_rips& rips );

	void tearing_apply ( const soft_form& whole, const soft_rips& rips, soft_form& out );

}