#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"
#include "gpu/resources/resources.h"

#define PICTURE_KINDS_SIZE 32
#define PICTURE_KINDS_BYTES ( PICTURE_KINDS_SIZE * PICTURE_KINDS_SIZE * 16 )

namespace tests {

	extern const char* const picture_kinds_source;

	gpu::texture picture_kinds_make ( gpu::device on, gpu::commands list, gpu::texture_kind kind, int32_t layers, int32_t depth, const char* name );

	bool picture_kinds_run ( check& report, gpu::device on, float* out );

	void picture_kinds_read_arrays_volumes_and_cubes ( check& report );

	void picture_kinds_join_the_faces_of_a_cube ( check& report );

	void picture_kinds_match_on_the_graphics_card ( check& report );

	void picture_kinds_tests ( suite& into );

}