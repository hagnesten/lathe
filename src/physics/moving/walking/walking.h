#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "physics/geometry/shapes/shapes.h"
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/queries/queries.h"
#include "physics/moving/arcs/arcs.h"

#define WALKING_PIECES 256
#define WALKING_HALVINGS 24
#define WALKING_PLANES 3
#define WALKING_STILL 0.000001
#define WALKING_MOMENT 0.000000001
#define WALKING_NEVER 1000.0
#define WALKING_THIN 0.05f
#define WALKING_DEEP 0.005
#define WALKING_BUMP 0.05
#define WALKING_NARROW 0.01
#define WALKING_UPWARD 0.1f
#define WALKING_REACH 0.15
#define WALKING_SLIDE 0.02
#define WALKING_ROUND 0.004
#define WALKING_SAME 0.000001
#define WALKING_AFLOAT 0.02
#define WALKING_DIP 0.01
#define WALKING_MEANT 0.1
#define WALKING_BELOW 0.1
#define WALKING_TOP 0.05

namespace physics {

	enum class walk_happening : uint32_t {

		LEFT,
		JUMPED,
		LANDED,
		BUMPED,
		SWIM_BEGAN,
		SWIM_ENDED,
		CLIMB_BEGAN,
		CLIMB_ENDED

	};

	struct walk_ladder {

		int32_t body = SPACE_NONE;
		stock::vector3d up;
		stock::vector3d side;
		stock::vector3d out;
		stock::vector3d flow;

	};

	struct walk_water {

		int32_t body = SPACE_NONE;
		double level = 0.0;
		stock::vector3d flow;

	};

	struct walk_settings {

		double radius = 0.35;
		double height = 1.8;
		double crouch_height = 1.2;
		double step = 0.35;
		double slope = 0.64;
		double speed = 5.0;
		double crouch_speed = 2.5;
		double quicken = 50.0;
		double slow = 50.0;
		double air_quicken = 10.0;
		double gravity = 9.81;
		double jump_height = 1.0;
		double late_jump = 0.1;
		double early_jump = 0.1;
		double swim_speed = 2.0;
		double swim_quicken = 8.0;
		double swim_slow = 10.0;
		double swim_rise = 0.6;
		double swim_depth = 0.75;
		double swim_jump_height = 1.6;
		double climb_speed = 2.5;
		double climb_quicken = 25.0;
		double climb_jump_speed = 3.0;
		stock::vector3d carry;
		double carried = 0.0;
		const walk_water* waters = nullptr;
		int32_t water_count = 0;
		const walk_ladder* ladders = nullptr;
		int32_t ladder_count = 0;
		query_filter filter;

	};

	struct walk_order {

		double time = 0.0;
		stock::vector3d wish;
		bool jump = false;
		bool crouch = false;
		bool drop = false;

	};

	struct walk_state {

		stock::vector3d place;
		stock::vector3d velocity;
		stock::vector3 ground;
		double in_air = 0.0;
		double jump_asked = WALKING_NEVER;
		uint64_t stands_on = 0;
		stock::vector3 stands_at;
		bool grounded = false;
		bool crouched = false;
		bool jumped = false;
		bool swimming = false;
		bool climbing = false;

	};

	struct walk_event {

		walk_happening kind = walk_happening::LEFT;
		double time = 0.0;
		uint64_t key = 0;
		stock::vector3 point;
		stock::vector3 normal;
		double speed = 0.0;
		stock::vector3 block;

	};

	struct walk_footing {

		bool found = false;
		int32_t body = SPACE_NONE;
		uint64_t source = 0;
		double height = 0.0;
		stock::vector3 point;
		stock::vector3 normal;

	};

	struct walk_run {

		space& in;
		walk_settings how;
		walk_state& state;
		stock::list < walk_event >& events;
		walk_order order;
		double time = 0.0;
		stock::vector3d planes [ WALKING_PLANES + 1 ];
		int32_t plane_count = 0;
		double slid = 0.0;
		double hold = WALKING_ROUND;
		stock::vector3d last;

	};

	shape walking_shape ( const walk_settings& how, bool crouched, double lifted );

	void walking_step ( space& in, const walk_settings& how, const walk_order* orders, int32_t count, double step, walk_state& state, stock::list < walk_event >& events );

	void walking_order ( walk_run& run, const walk_order& now );

	void walking_until ( walk_run& run, double end );

	double walking_wish ( const walk_run& run, double most, arc& out );

	void walking_ground ( walk_run& run, double left );

	void walking_air ( walk_run& run, double left );

	bool walking_land ( walk_run& run, const arc& path, double left, double& time );

	const walk_water* walking_water ( const walk_run& run, stock::vector3d place, double slack );

	double walking_shore ( const walk_run& run, const arc& path, double low, double high, bool wet, double slack );

	void walking_swim ( walk_run& run, double left );

	void walking_swim_begin ( walk_run& run );

	void walking_swim_end ( walk_run& run );

	shape walking_grasp ( const walk_run& run, double lifted );

	bool walking_touches ( const walk_run& run, const walk_ladder& one, const shape& form, stock::vector3d place );

	bool walking_takes ( const walk_run& run, const walk_ladder& one, stock::vector3d place, stock::vector3d velocity );

	const walk_ladder* walking_ladder ( const walk_run& run, stock::vector3d place, stock::vector3d velocity );

	const walk_ladder* walking_held ( const walk_run& run );

	bool walking_catch ( const walk_run& run, const arc& path, double& time );

	void walking_climb ( walk_run& run, double left );

	void walking_climb_begin ( walk_run& run );

	void walking_climb_end ( walk_run& run );

	void walking_leave ( walk_run& run );

	void walking_jump ( walk_run& run );

	void walking_meet ( walk_run& run, stock::vector3d normal, uint64_t key, stock::vector3 point );

	double walking_reach ( const arc& path, double time, double most );

	void walking_slide ( walk_run& run, double far );

	stock::vector3d walking_along ( const walk_run& run, stock::vector3d way );

	walk_footing walking_footing ( const space& in, const walk_settings& how, stock::vector3d place );

	bool walking_fits ( const space& in, const walk_settings& how, bool crouched, stock::vector3d place );

	stock::vector3d walking_belt ( space& in, const walk_settings& how, const walk_state& state, double time );

	void walking_ride ( space& in, stock::vector3 block, walk_state& state );

	void walking_hold ( space& in, stock::vector3 block, walk_state& state );

	stock::vector3d walking_carried ( space& in, const walk_settings& how, const walk_state& state );

	void walking_clear ( const space& in, const walk_settings& how, walk_state& state );

	void walking_settle ( const space& in, const walk_settings& how, walk_state& state );

}