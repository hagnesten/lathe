#pragma once

#include "tests/suite/suite.h"
#include "models/model/model.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define RETARGET_TEST_DROP 0.8f
#define RETARGET_TEST_SIZE 1.25f
#define RETARGET_TEST_PAIRS 10

namespace tests {

	struct retarget_known_name {

		const char* joint = nullptr;
		const char* part = nullptr;

	};

	stock::text retarget_joint_name ( const stock::text& name );

	bool retarget_other_body ( float legs, animation::skeleton& out, stock::text& why );

	bool retarget_pair ( check& report, float legs, models::model& made, animation::skeleton& from, animation::skeleton& to, animation::anatomy& from_body, animation::anatomy& to_body );

	void joint_names_of_many_rigs_are_read ( check& report );

	void bodies_are_mapped_and_kept_in_files ( check& report );

	void walks_carry_over_to_another_body ( check& report );

	void feet_land_where_longer_legs_put_them ( check& report );

	void bodies_without_a_joint_are_refused_by_name ( check& report );

	void retarget_tests ( suite& into );

}