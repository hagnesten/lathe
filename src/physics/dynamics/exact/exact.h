#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "physics/dynamics/bodies/bodies.h"
#include "physics/dynamics/joints/joints.h"

#define EXACT_ROWS 6
#define EXACT_AXIS 5
#define EXACT_STOP 1.0e-5f
#define EXACT_GIVE 1.0e-10
#define EXACT_HEAVY 0.5f

namespace physics {

	struct space;

	struct exact_link {

		int32_t joint = -1;
		int32_t near = 0;
		int32_t far = -1;
		int32_t rows = 0;
		bool flipped = false;
		double sides [ 2 ] [ EXACT_ROWS ] [ 6 ] = { };
		double reach [ EXACT_ROWS ] [ 6 ] = { };
		double inverse [ EXACT_ROWS ] [ EXACT_ROWS ] = { };
		double wanted [ EXACT_ROWS ] = { };
		double loose [ EXACT_ROWS ] = { };
		double push [ EXACT_ROWS ] = { };

	};

	struct exact_body {

		int32_t motion = BODIES_FIXED;
		bool steadied = false;
		float pull = 0.0f;
		stock::matrix3 stiff = stock::diagonal ( stock::vector3 ( ) );
		stock::matrix3 keep;
		double give [ 6 ] [ 6 ] = { };
		double moved [ 6 ] = { };
		double pushed [ 6 ] = { };

	};

	struct exact_group {

		int32_t first_link = 0;
		int32_t links = 0;
		int32_t first_body = 0;
		int32_t bodies = 0;

	};

	struct exact_room {

		stock::list < exact_link > links;
		stock::list < exact_body > bodies;
		stock::list < exact_group > groups;
		stock::list < int32_t > waiting;
		stock::list < int32_t > next;
		stock::list < int32_t > heads;
		stock::list < int32_t > places;
		stock::list < uint8_t > beyond;
		bool settles = false;

	};

	bool exact_fits ( const joint& one );

	bool exact_moves ( const space& in, int32_t motion );

	void exact_plan ( space& in );

	void exact_grow ( space& in, int32_t root );

	void exact_drive ( space& in, const exact_group& of, int32_t at );

	void exact_pull ( space& in, const exact_group& of, float step );

	void exact_solve ( space& in, const exact_group& of, float step, bool use_bias );

	void exact_fold_all ( space& in, const exact_group& of, float step, bool use_bias );

	void exact_spread ( space& in, const exact_group& of );

	bool exact_unsettled ( space& in, const exact_group& of, float step );

	bool exact_axis_unsettled ( joint& one, const joint_frame& now, motion& a, motion& b, float step );

	void exact_axis_give ( const joint& one, const joint_frame& now, float impulse, motion& a, motion& b );

	float exact_axis_rate ( const joint& one, const joint_frame& now, const motion& a, const motion& b );

	float exact_axis_place ( const joint& one, const joint_frame& now );

	void exact_axis_keep ( joint& one, float impulse );

	bool exact_turns_or_slides ( const joint& one );

	void exact_settle ( space& in, const exact_group& of );

	void exact_settle_link ( space& in, const exact_link& link );

	void exact_body_ready ( const motion& from, exact_body& out );

	stock::vector3 exact_along ( const joint_frame& now );

	float exact_move_ease ( const motion& one );

	float exact_turn_ease ( const motion& one );

	float exact_steady ( float needed, float ease );

	void exact_rows ( const joint& one, const joint_frame& now, const motion& a, const motion& b, float step, bool use_bias, exact_link& out );

	void exact_slide ( const joint& one, const joint_frame& now, const motion& a, const motion& b, float pull, exact_link& out );

	void exact_axis ( const joint& one, const joint_frame& now, const motion& a, const motion& b, float step, bool use_bias, exact_link& out );

	void exact_row ( exact_link& out, float error, stock::vector3 offset_a, stock::vector3 offset_b, stock::vector3 linear, stock::vector3 angular );

	void exact_fold ( exact_link& link, exact_body& near, const exact_body* far );

	void exact_invert ( double ( &m ) [ EXACT_ROWS ] [ EXACT_ROWS ], int32_t rows );

	void exact_give ( joint& one, const joint_frame& now, const double* push, motion& a, motion& b );

}