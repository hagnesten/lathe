#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/numbers/random/random.h"
#include "stock/math/quaternions/quaternions.h"
#include "models/model/model.h"
#include "models/flesh/flesh.h"
#include "jobs/pool/pool.h"
#include "animation/flesh/settling/settling.h"
#include "animation/flesh/shapes/shapes.h"

#define GROWING_POSES 256
#define GROWING_POSES_LEAST 16
#define GROWING_POSES_MOST 512
#define GROWING_CLIP_LOOKS 16
#define GROWING_CLIP_TURNS_READ 8192
#define GROWING_CLIP_TURNS_MOST 64
#define GROWING_HELD_BACK 4
#define GROWING_WIDE 1.0f
#define GROWING_WIDE_CLIPS 0.8f
#define GROWING_AROUND 0.35f
#define GROWING_BEFORE -0.15f
#define GROWING_BEYOND 1.1f
#define GROWING_STILL 0.0005f
#define GROWING_ALIKE 0.02f

namespace animation {

	struct growing_choice {

		int32_t poses = GROWING_POSES;
		int32_t shapes = 8;
		int32_t hidden = 16;
		int32_t settle = SETTLING_ROUNDS;
		int32_t rounds = 1500;

	};

	bool growing_make ( const models::model& from, const growing_choice& with, jobs::pool* on, models::flesh& out, stock::text& why );

	void growing_joints ( const models::model& from, stock::list < int32_t >& out );

	void growing_clip_turns ( const models::model& from, int32_t joint, stock::list < stock::quaternion >& out );

	void growing_spread ( stock::list < stock::quaternion >& turns, int32_t most );

	void growing_turns ( const models::model& from, int32_t joint, int32_t count, stock::list < stock::quaternion >& out );

	stock::quaternion growing_scaled ( stock::quaternion turn, float amount );

	stock::vector3 growing_axis ( stock::random_state& random );

	void growing_joint ( const models::model& from, const settling_skin& skin, int32_t joint, const growing_choice& with, models::flesh_region& out );

	void growing_learn ( const stock::list < stock::quaternion >& turns, const stock::list < stock::list < float > >& moves, const shapes_found& found, const growing_choice& with, uint64_t seed, models::flesh_region& out );

	void growing_measure ( const settling_region& of, const stock::list < stock::quaternion >& turns, const stock::list < stock::list < stock::vector3 > >& shown, const shapes_found& found, models::flesh_region& out );

	void growing_steps ( const stock::list < float >& values, const stock::list < int32_t >& from, float& scale, stock::list < int16_t >& out );

	void growing_pack ( const settling_skin& skin, const settling_region& region, const shapes_found& found, models::flesh_region& out );

}