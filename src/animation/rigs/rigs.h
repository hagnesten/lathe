#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define RIGS_PARTS_MOST 256
#define RIGS_SHORTEST 0.001

namespace animation {

	struct rig_part {

		double left = 0.0;
		double bottom = 0.0;
		double right = 0.0;
		double top = 0.0;
		int32_t parent = -1;
		double joint_x = 0.0;
		double joint_y = 0.0;
		double tip_x = 0.0;
		double tip_y = 0.0;
		double angle = 0.0;
		double length = 0.0;
		int32_t rank = 0;

	};

	bool rigs_plan ( stock::list < rig_part >& parts );

	double rigs_area ( const rig_part& one );

	double rigs_overlap ( const rig_part& a, const rig_part& b );

	double rigs_gap ( const rig_part& a, const rig_part& b );

	void rigs_hang ( rig_part& one, const rig_part& parent );

}