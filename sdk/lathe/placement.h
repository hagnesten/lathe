#pragma once

#include "basics.h"

namespace lathe {

	struct position {

		vector3d value;

	};

	struct rotation {

		quaternion value;

	};

	struct scale {

		vector3 value = { 1.0f, 1.0f, 1.0f };

	};

	struct position_2d {

		vector2d value;

	};

	enum follow_turn : uint32_t {

		FOLLOW_KEEP,
		FOLLOW_COPY,
		FOLLOW_FACE

	};

	struct follow {

		entity targets [ LATHE_FOLLOW_TARGETS ];
		float weights [ LATHE_FOLLOW_TARGETS ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float amount = 1.0f;
		uint32_t turn = FOLLOW_KEEP;
		bool place = true;
		bool size = false;
		bool carried = true;
		bool along_x = true;
		bool along_y = true;
		bool along_z = true;
		bool spare [ 6 ] = { };
		vector3 offsets [ LATHE_FOLLOW_TARGETS ];
		quaternion twists [ LATHE_FOLLOW_TARGETS ];
		vector3 sizing = { 1.0f, 1.0f, 1.0f };
		vector3 front = { 0.0f, 0.0f, -1.0f };
		vector3 up = { 0.0f, 1.0f, 0.0f };
		vector3 rest_place;
		quaternion rest_turn;
		vector3 rest_size = { 1.0f, 1.0f, 1.0f };

	};

	struct switched_off { };

	struct resting { };

	struct stays { };

	struct unseen {

		bool spare [ 4 ] = { };

	};

	struct still {

		bool light = true;
		bool paths = true;

	};

	struct built {

		entity by;

	};

	struct placed {

		vector3d position;
		quaternion rotation;
		vector3 scale = { 1.0f, 1.0f, 1.0f };

	};

	struct family_facts {

		entity parent;
		const entity* children = nullptr;
		int32_t count = 0;

		const entity* begin ( ) const {

			return children;

		}

		const entity* end ( ) const {

			return children + count;

		}

	};

	struct rotation_2d {

		float angle = 0.0f;

	};

	struct scale_2d {

		vector2 value = { 1.0f, 1.0f };

	};

	enum shape_2d_kind : uint32_t {

		SHAPE_2D_BOX = 0,
		SHAPE_2D_CIRCLE = 1

	};

}