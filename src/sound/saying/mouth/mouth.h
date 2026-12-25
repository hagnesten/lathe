#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/saying/phones/phones.h"

#define MOUTH_TUBES 5
#define MOUTH_STEP 0.002
#define MOUTH_GLIDE 0.014
#define MOUTH_CLOSED 0.6
#define MOUTH_BURST 0.018
#define MOUTH_OPEN 0.62
#define MOUTH_PEAK 0.7f
#define MOUTH_SECONDS_MOST 120.0
#define MOUTH_RATE_LEAST 8000
#define MOUTH_RATE_MOST 192000

namespace sound {

	struct spoken_phone {

		phone which = phone::REST;
		float seconds = 0.0f;
		float pitch = 1.0f;
		float weight = 1.0f;

	};

	struct mouth_voice {

		float pitch = 115.0f;
		float size = 1.0f;
		float breath = 0.03f;
		float shake = 0.012f;

	};

	struct mouth_tube {

		double a = 1.0;
		double b = 0.0;
		double c = 0.0;
		double first = 0.0;
		double second = 0.0;

		void tune ( double frequency, double width, double rate );

		double pass ( double value );

	};

	struct mouth_pose {

		double formants [ PHONES_FORMANTS ] = { 500.0, 1500.0, 2500.0 };
		double voice = 0.0;
		double breath = 0.0;
		double hiss = 0.0;
		double hiss_at = 3000.0;
		double hiss_wide = 1000.0;
		double pitch = 1.0;

	};

	mouth_pose mouth_aim ( const spoken_phone& one, double at );

	void mouth_near ( mouth_pose& now, const mouth_pose& aim, double share, bool sharp );

	double mouth_pulse ( double phase );

	bool mouth_say ( const stock::list < spoken_phone >& line, const mouth_voice& voice, int32_t rate, stock::list < float >& out );

}