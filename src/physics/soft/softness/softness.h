#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/matrices/matrices.h"
#include "physics/geometry/frames/frames.h"
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/zones/zones.h"
#include "physics/soft/forms/forms.h"

#define SOFTNESS_TINY 1.0e-9f
#define SOFTNESS_PRESS_ROOM 0.01f
#define SOFTNESS_FACES 6.0f
#define SOFTNESS_ROUND 1.2f
#define SOFTNESS_FAR 8.0f
#define SOFTNESS_STILL 0.0001f
#define SOFTNESS_UNEVEN 0.005f
#define SOFTNESS_TURN 2.3999632f

namespace physics {

	struct soft_guard {

		stock::vector3 a;
		stock::vector3 b;
		float radius = 0.0f;

	};

	struct soft_rule {

		float damping = 0.2f;
		float air = 1.2f;
		double time = 0.0;
		float thickness = 0.01f;
		float friction = 0.4f;
		float gravity_scale = 1.0f;
		float rate = 480.0f;
		uint32_t layer = 0;
		bool collide = true;
		bool folds = false;
		int32_t frame = 0;
		stock::vector3 block;
		pose from;
		pose to;
		stock::list < soft_guard > guards;

	};

	struct soft_pin {

		int32_t point = 0;
		stock::vector3 block;
		stock::vector3 to;

	};

	struct soft_state {

		stock::vector3 from;
		stock::list < stock::vector3 > points;
		stock::list < stock::vector3 > before;
		stock::list < stock::vector3 > velocities;
		float quiet = 0.0f;

	};

	struct soft_body {

		int32_t index = SPACE_NONE;
		pose place;
		stock::vector3 velocity;
		stock::vector3 spin;
		stock::vector3 local_center;
		float light = 0.0f;
		stock::matrix3 inertia;
		stock::vector3 push;
		stock::vector3 twist;
		float gravity = 0.0f;
		bool touched = false;

	};

	struct press_piece {

		int32_t body = 0;
		const shape* form = nullptr;
		const hull* solid = nullptr;
		const mesh* ground = nullptr;
		float friction = 0.0f;

	};

	struct press_spot {

		int32_t piece = 0;
		int32_t touch = 0;
		stock::vector3 normal;
		float offset = 0.0f;

	};

	struct fold_spot {

		int32_t point = 0;
		int32_t face = 0;
		float side = 1.0f;

	};

	struct soft_air {

		stock::vector3 wind;
		float density = 0.0f;

	};

	struct chain_step {

		stock::wide_vector3 way;
		stock::wide_float held = { 1.0f, 1.0f, 1.0f, 1.0f };
		stock::wide_float pull = { };
		stock::wide_float back = { };

	};

	struct bend_step {

		stock::wide_vector3 at;
		stock::wide_float light = { };
		stock::wide_float held = { };
		stock::wide_float near = { };
		stock::wide_float far = { };
		stock::wide_vector3 pull;

	};

	struct soft_run {

		stock::list < soft_point > points;
		stock::list < soft_point > start;
		stock::list < soft_pin > pins;
		stock::list < stock::vector3 > from;
		stock::list < soft_air > airs;
		stock::list < stock::vector3 > pulls;
		stock::list < soft_body > bodies;
		stock::list < press_piece > pieces;
		stock::list < press_spot > spots;
		stock::list < fold_spot > folds;
		stock::list < chain_step > chain;
		stock::list < bend_step > bends;
		stock::vector3 gravity;
		stock::vector3 pull;
		int32_t slices = 1;
		float slice = 0.0f;
		bool gusty = false;
		bool calm = true;

	};

	void softness_start ( const soft_form& form, const pose& at, stock::vector3 block, soft_state& of );

	stock::vector3 softness_origin ( stock::vector3 near );

	void softness_settle ( soft_state& of );

	soft_state softness_placed ( const soft_state& of );

	void softness_ruffle ( const soft_form& form, soft_state& of );

	void softness_solve ( const space& in, const soft_form& form, const soft_rule& rule, const stock::list < zone >& zones, const stock::list < soft_pin >& pins, soft_state& of, float step, soft_run& run );

	void softness_open ( soft_state& of, soft_run& run );

	void softness_ready ( const space& in, const soft_form& form, const soft_rule& rule, const stock::list < zone >& zones, const stock::list < soft_pin >& pins, const soft_state& of, float step, float rate, soft_run& run );

	void softness_slide ( const space& in, const soft_form& form, const soft_rule& rule, soft_state& of, soft_run& run, int32_t slice );

	void softness_speed ( soft_state& of, const soft_run& run );

	void softness_finish ( space& in, const soft_run& run, float step );

	bool softness_asleep ( const space& in, const soft_state& of, const stock::list < soft_pin >& pins, const soft_rule& rule );

	bounds softness_box ( const soft_state& of, float step );

	void softness_load ( const soft_form& form, const soft_state& of, const stock::list < soft_pin >& pins, soft_run& run );

	void softness_blow ( const soft_form& form, soft_state& of, const soft_run& run );

	void softness_blow_hair ( const soft_form& form, soft_state& of, const soft_run& run );

	void softness_hold ( const soft_form& form, const soft_rule& rule, stock::vector3 from, soft_run& run, int32_t slice );

	void softness_guard ( const soft_form& form, const soft_rule& rule, stock::vector3 from, soft_run& run, int32_t slice );

	pose softness_ride ( const soft_rule& rule, stock::vector3 from, const soft_run& run, int32_t slice );

	void softness_move ( const soft_rule& rule, const soft_state& of, soft_run& run, int32_t slice );

	void softness_carry ( soft_run& run );

	void softness_links ( const soft_form& form, soft_run& run );

	void softness_bends ( const soft_form& form, soft_run& run );

	void softness_folds ( const stock::list < fold_lanes >& rows, soft_run& run );

	void softness_keep ( const space_settings& settings, soft_state& of, soft_run& run, float step );

}