#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/math/positions/positions.h"
#include "animation/molds/molds.h"
#include "animation/skins/skins.h"
#include "play/carving/carving.h"
#include "play/sculpting/sculpting.h"
#include "play/tilework/tilework.h"
#include "sdk/lathe/lathe.h"

#define BRUSHES_NONE 0
#define BRUSHES_PAINT 1
#define BRUSHES_ERASE 2
#define BRUSHES_FILL 3
#define BRUSHES_TAKE 4
#define BRUSHES_WEIGHTS_ADD 0
#define BRUSHES_WEIGHTS_REMOVE 1
#define BRUSHES_WEIGHTS_SMOOTH 2
#define BRUSHES_WEIGHTS_RADIUS 0.5f
#define BRUSHES_WEIGHTS_STRENGTH 0.1f
#define BRUSHES_GRAINS_MOST 256
#define BRUSHES_MOLD_PULL 0
#define BRUSHES_MOLD_SMOOTH 1
#define BRUSHES_MOLD_RESET 2
#define BRUSHES_MOLD_RADIUS 0.5f
#define BRUSHES_MOLD_STRENGTH 0.1f
#define BRUSHES_CELLS_FILL 0
#define BRUSHES_CELLS_CUT 1
#define BRUSHES_CELLS_PAINT 2
#define BRUSHES_CELLS_RADIUS 0.5f
#define BRUSHES_GROUND_RADIUS 8.0f
#define BRUSHES_GROUND_STRENGTH 0.3f

namespace workshop {

	struct weight_brush {

		bool held = false;
		int32_t mode = BRUSHES_WEIGHTS_ADD;
		uint64_t bone = 0;
		float radius = BRUSHES_WEIGHTS_RADIUS;
		float strength = BRUSHES_WEIGHTS_STRENGTH;
		bool stroking = false;
		uint64_t id = 0;
		stock::text before;
		int32_t dabs = 0;

	};

	struct mold_brush {

		bool held = false;
		int32_t mode = BRUSHES_MOLD_PULL;
		stock::text shape;
		float radius = BRUSHES_MOLD_RADIUS;
		uint64_t sized = 0;
		float strength = BRUSHES_MOLD_STRENGTH;
		bool stroking = false;
		uint64_t id = 0;
		stock::text before;
		animation::mold_grab grab;
		double last_x = 0.0;
		double last_y = 0.0;

	};

	struct web_brush {

		bool held = false;
		bool stroking = false;
		bool blocked = false;
		int32_t point = -1;
		uint64_t id = 0;
		stock::text skin_before;
		stock::text shapes_before;
		animation::skin_data from;
		animation::mold_data shapes;
		bool shaped = false;
		bool added = false;
		double from_x = 0.0;
		double from_y = 0.0;
		double last_x = 0.0;
		double last_y = 0.0;

	};

	struct tile_brush {

		int32_t tool = BRUSHES_NONE;
		uint32_t tile = 1;
		play::tilework_stamp stamp;
		bool scatter = false;
		int32_t from_x = 0;
		int32_t from_y = 0;
		int32_t sheet_from = -1;
		int32_t sheet_row = 0;
		bool stroking = false;
		uint64_t id = 0;
		stock::text before;
		int32_t last_x = -1;
		int32_t last_y = -1;
		int32_t painted = 0;

	};

	struct grain_brush {

		bool held = false;
		stock::text kind = stock::text ( "sand" );
		int32_t size = 8;
		bool stroking = false;
		uint64_t id = 0;
		stock::text before;
		double last_x = 0.0;
		double last_y = 0.0;

	};

	struct cell_brush {

		bool held = false;
		int32_t mode = BRUSHES_CELLS_CUT;
		uint32_t shape = lathe::CARVE_BALL;
		uint32_t kind = 1;
		float radius = BRUSHES_CELLS_RADIUS;
		bool stroking = false;
		uint64_t id = 0;
		stock::text before;
		int32_t changed = 0;
		float last_x = 0.0f;
		float last_y = 0.0f;
		bool aimed = false;
		stock::vector3d at;
		uint64_t seen_id = 0;
		uint64_t seen_mark = 0;
		play::carving_volume seen;
		play::carving_volume made;

	};

	struct ground_brush {

		bool held = false;
		play::sculpt_mode mode = play::sculpt_mode::RAISE;
		int32_t layer = 1;
		float radius = BRUSHES_GROUND_RADIUS;
		float strength = BRUSHES_GROUND_STRENGTH;
		bool stroking = false;
		uint64_t id = 0;
		stock::text path;
		stock::text before;
		play::sculpt_ground ground;
		play::sculpt_paint paint;
		float level = 0.0f;
		double last = 0.0;
		double shown = 0.0;
		int32_t changed = 0;
		bool aimed = false;
		stock::vector3d at;

	};

}