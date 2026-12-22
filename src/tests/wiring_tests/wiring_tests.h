#pragma once

#include "tests/suite/suite.h"
#include "animation/skeletal/wiring/wiring.h"
#include "animation/skeletal/skeletons/skeletons.h"

namespace tests {

	extern const char* const wiring_test_file;

	bool wiring_open ( check& report, const char* letters, animation::wiring& made );

	void wiring_refused ( check& report, const char* letters, const char* wanted );

	void rig_graphs_read_write_and_refuse ( check& report );

	void rig_graphs_work_out_values_in_order ( check& report );

	void rig_graphs_pose_joints_from_their_controls ( check& report );

	void wiring_tests ( suite& into );

}