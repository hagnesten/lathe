#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "stock/containers/list/list.h"
#include "animation/rigs/rigs.h"

#define RIGS_TESTS_WIDTH 40
#define RIGS_TESTS_HEIGHT 60

namespace tests {

	struct rigs_layer {

		const char* name = "";
		int32_t left = 0;
		int32_t top = 0;
		int32_t right = 0;
		int32_t bottom = 0;
		uint8_t color [ 3 ] = { 0, 0, 0 };

	};

	void rigs_put ( stock::list < uint8_t >& out, uint64_t value, int32_t size );

	void rigs_psd ( const rigs_layer* layers, int32_t count, int32_t width, int32_t height, stock::list < uint8_t >& out );

	int32_t rigs_body ( rigs_layer* out );

	animation::rig_part rigs_box ( double left, double bottom, double right, double top );

	void rigs_plan_hangs_parts_from_their_joints ( check& report );

	void rigs_create_rigs_layered_art ( check& report );

	void rigs_weights_paint_by_action_and_brush ( check& report );

	void rigs_tests ( suite& into );

}