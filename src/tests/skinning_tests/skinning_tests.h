#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "models/model/model.h"

#define SKINNING_TEST_SIZE 64
#define SKINNING_TEST_GROUND 7.0f

namespace tests {

	struct skinning_scene {

		stock::text root;
		stock::text file;
		stock::text clip;
		float time = 0.0f;
		bool animated = false;
		bool ground = false;
		stock::list < float > weights;

	};

	bool skinning_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool skinning_draw ( gpu::device on, skinning_scene& scene, stock::list < uint8_t >& pixels, stock::text& why );

	void skinning_posed ( const models::model& arm, const char* clip, float time, stock::list < float >& out );

	int32_t skinning_differ ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b, int32_t step, int32_t& first );

	int32_t skinning_covered ( const stock::list < uint8_t >& pixels );

	void skinning_reads_joints_binds_weights_and_morphs ( check& report );

	void skinning_matches_the_processor_on_the_reference ( check& report );

	void skinning_matches_vulkan ( check& report );

	void skinned_meshes_cast_posed_shadows ( check& report );

	void morph_targets_reshape_skinned_meshes ( check& report );

	void skinning_tests ( suite& into );

}