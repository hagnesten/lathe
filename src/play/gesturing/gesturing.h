#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/gestures/gestures.h"
#include "animation/skeletal/shelf/shelf.h"

#define GESTURING_TURNS 32
#define GESTURING_SHORTEST 0.0001f

namespace play {

	struct gesture_place {

		const animation::machine_gesture* gesture = nullptr;
		const animation::machine_section* section = nullptr;
		int32_t clip = -1;
		float end = 0.0f;

	};

	void gesturing_tick ( world::world& in, float step );

	void gesturing_repose ( world::world& in );

	gesture_place gesturing_at ( const animation::shelf_model& model, const animation::machine& made, uint32_t gesture, uint32_t section );

	void gesturing_start ( const animation::machine& made, lathe::gesture_3d& run );

	void gesturing_enter ( lathe::gesture_3d& run, uint32_t gesture, const animation::machine_section& section, float past );

	void gesturing_step ( const animation::shelf_model& model, const animation::machine& made, float step, lathe::gesture_3d& run, animation::animator_output& out );

	void gesturing_advance ( const animation::shelf_model& model, const animation::machine& made, float step, lathe::gesture_3d& run, animation::animator_output& out );

	void gesturing_fade ( const animation::machine_gesture& of, float step, lathe::gesture_3d& run );

	bool gesturing_sample ( const animation::shelf_model& model, const animation::machine& made, uint32_t gesture, uint32_t section, float time, const animation::machine_gesture& over, animation::pose& out );

	void gesturing_pose ( const animation::shelf_model& model, const animation::machine& made, const lathe::gesture_3d& run, animation::animator_scratch& scratch, animation::pose& posed );

}