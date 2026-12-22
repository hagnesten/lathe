#pragma once

namespace workshop {

	struct scene_orbit {

		double pivot [ 3 ] = { 0.0, 0.0, 0.0 };
		float yaw = 0.6f;
		float pitch = 0.45f;
		float distance = 12.0f;
		bool framed = false;

	};

}