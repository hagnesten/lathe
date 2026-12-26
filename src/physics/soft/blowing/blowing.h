#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/zones/zones.h"
#include "physics/soft/forms/forms.h"
#include "physics/soft/softness/softness.h"

#define BLOWING_LONG 2.3f
#define BLOWING_SHORT 0.9f
#define BLOWING_SHARE 0.5f
#define BLOWING_CALM 0.1f

namespace physics {

	void blowing_gather ( const space& in, const soft_form& form, const soft_rule& rule, const stock::list < zone >& zones, const soft_state& of, float step, soft_run& run );

	stock::vector3 blowing_wind ( const zone& from, stock::vector3 flow, stock::vector3 at, double time );

	stock::vector3 blowing_around ( const zone& from, stock::vector3 flow, stock::vector3 at, double time );

	float blowing_wave ( stock::vector3 flow, float speed, stock::vector3 at, double gone, float length );

	bool blowing_inside ( const space& in, const zone& of, stock::vector3 at );

	void blowing_sink ( const space& in, const soft_form& form, const zone& from, const soft_state& of, float step, soft_run& run );

	void blowing_pull ( const space& in, const soft_form& form, const soft_rule& rule, const zone& from, const soft_state& of, float step, soft_run& run );

	int32_t blowing_parts ( const soft_form& form );

	stock::vector3 blowing_middle ( const soft_form& form, int32_t part, const stock::list < stock::vector3 >& points );

}