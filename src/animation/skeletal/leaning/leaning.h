#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/transforms/transforms.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/limbs/limbs.h"

#define LEANING_GOALS_MOST 16
#define LEANING_ROWS_MOST ( LEANING_GOALS_MOST * 3 + 2 )
#define LEANING_ROUNDS 40
#define LEANING_STRAIN 0.5f
#define LEANING_CLOSE 0.05f
#define LEANING_NEAR 0.00002f
#define LEANING_COMFORT 0.95f
#define LEANING_STAND 0.985f
#define LEANING_FOLD 0.15f
#define LEANING_STEP 0.2f
#define LEANING_MOVE 0.06f
#define LEANING_EASE 0.7f
#define LEANING_SWEEPS 64
#define LEANING_STIFF 0.00005f
#define LEANING_PULL_MOST 20.0f
#define LEANING_HOLD_MOST 1000.0f
#define LEANING_BALANCE 0.02f
#define LEANING_ROOM_LEAST 0.02f
#define LEANING_HIPS_TURN 0.25f
#define LEANING_HIPS_ACROSS 0.12f
#define LEANING_HIPS_DOWN 0.12f
#define LEANING_SIDE_TURN 0.35f
#define LEANING_LIMIT 0.6f
#define LEANING_SIDE_LIMIT 0.4f
#define LEANING_BENT 0.02f

namespace animation {

	struct leaning_reach {

		int32_t end = -1;
		int32_t top = -1;
		bool limb = false;
		bool held = false;
		stock::vector3 target;
		stock::vector3 pole;
		stock::quaternion turn;
		float least = 0.0f;
		float most = 0.0f;

	};

	struct leaning_joint {

		int32_t joint = -1;
		int32_t under = 0;
		float give = 1.0f;
		float limit = LEANING_LIMIT;
		stock::quaternion before;

	};

	struct leaning_row {

		int32_t reach = -1;
		stock::vector3 along;
		float wrong = 0.0f;
		float soft = LEANING_STIFF;
		float least = 0.0f;
		float most = LEANING_PULL_MOST;

	};

	bool leaning_solve ( const skeleton& bones, pose& posed, int32_t hips, const stock::list < limb_goal >& goals );

	bool leaning_limb ( const skeleton& bones, int32_t hips, int32_t end );

	stock::vector3 leaning_bend ( const skeleton& bones, const stock::list < stock::transform >& places, int32_t end, stock::vector3 otherwise );

	void leaning_gather ( const skeleton& bones, const stock::list < stock::transform >& places, int32_t hips, const stock::list < limb_goal >& goals, stock::list < leaning_reach >& out );

	void leaning_trunk ( const skeleton& bones, const pose& posed, int32_t hips, const stock::list < limb_goal >& goals, const stock::list < leaning_reach >& reaches, stock::list < leaning_joint >& out );

	stock::vector3 leaning_middle ( const stock::list < stock::transform >& places, int32_t hips, const stock::list < leaning_reach >& reaches );

	void leaning_rows ( const stock::list < stock::transform >& places, stock::vector3 off, const stock::list < leaning_reach >& reaches, stock::list < leaning_row >& out );

	stock::vector3 leaning_lever ( const skeleton& bones, const stock::list < stock::transform >& places, const stock::list < leaning_reach >& reaches, const leaning_row& row, int32_t hips, int32_t joint );

	void leaning_settle ( const float* sums, const stock::list < leaning_row >& rows, float* pulls );

	float leaning_strain ( const skeleton& bones, const stock::list < stock::transform >& places, const stock::list < leaning_reach >& reaches, const stock::list < leaning_row >& rows, const float* pulls, int32_t hips, int32_t joint );

	bool leaning_round ( const skeleton& bones, pose& posed, int32_t hips, stock::vector3 start, stock::vector3 middle, const stock::list < leaning_joint >& trunk, const stock::list < leaning_reach >& reaches, float* pulls );

}