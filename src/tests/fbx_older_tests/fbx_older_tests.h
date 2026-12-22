#pragma once

#include "tests/suite/suite.h"
#include "tests/fbx_tools/fbx_tools.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"

#define FBX_OLDER_TESTS_SECOND 46186158000ll
#define FBX_OLDER_TESTS_ROUNDS 300

namespace tests {

	int32_t fbx_older_thing ( fbx_out& tree, const char* type, const char* name, const char* family, const char* kind );

	void fbx_older_value ( fbx_out& tree, int32_t parent, const char* name, const char* type, const double* values, int32_t count );

	void fbx_older_reals ( fbx_out& tree, int32_t parent, const char* name, const double* values, int32_t count );

	void fbx_older_wholes ( fbx_out& tree, int32_t parent, const char* name, const int64_t* values, int32_t count );

	void fbx_older_join ( fbx_out& tree, const char* child, const char* child_family, const char* parent, const char* parent_family );

	void fbx_older_line ( fbx_out& tree, int32_t channel, const char* axis, double from, double to );

	int32_t fbx_older_plate ( fbx_out& tree, const char* name );

	void fbx_older_leg_tree ( fbx_out& tree );

	void fbx_older_surface_tree ( fbx_out& tree, bool ball, bool flipped );

	void fbx_older_text_reads_with_its_take ( check& report );

	void fbx_older_keys_of_every_kind_are_read ( check& report );

	void fbx_older_rig_reads_in_both_forms ( check& report );

	void fbx_surfaces_are_as_round_as_their_formula ( check& report );

	void fbx_older_survives_damage ( check& report );

	void fbx_older_tests ( suite& into );

}