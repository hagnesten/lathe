#pragma once

#include "tests/suite/suite.h"
#include "animation/skeletal/motions/motions.h"

namespace tests {

	void motions_turn ( float degrees, float time, uint32_t curve, animation::motion_key& out );

	float motions_angle ( const models::model_channel& channel, float time );

	void motion_files_read_write_and_refuse ( check& report );

	void motion_curves_step_ease_and_run_smoothly ( check& report );

	void motion_tracks_lay_over_the_models_clip ( check& report );

	void motion_tracks_copy_the_models_keys ( check& report );

	void motion_tracks_thin_within_an_error ( check& report );

	void motions_tests ( suite& into );

}