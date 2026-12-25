#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "stock/threading/atomic/atomic.h"
#include "image/picture/picture.h"
#include "image/silhouette/silhouette.h"
#include "play/drawing/drawing.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"

#define CASTING_POINTS_MOST 64
#define CASTING_COARSER 1.5f
#define CASTING_TOLERANCE_LEAST 0.25f
#define CASTING_TOLERANCE_MOST 64.0f
#define CASTING_FRAMES_MOST 4096

namespace play {

	struct casting_frame {

		int32_t frame = 0;
		float tolerance = 0.0f;
		stock::list < stock::vector2 > corners;
		stock::list < int32_t > counts;

	};

	struct casting_sheet {

		stock::text full;
		stock::text part;
		int32_t columns = 1;
		int32_t rows = 1;
		bool usable = false;
		image::picture pixels;
		stock::list < casting_frame > frames;

	};

	struct casting_shelf {

		stock::list < casting_sheet* > sheets;

	};

	struct casting_hold {

		casting_shelf* open = nullptr;
		stock::spin guard;

	};

	extern casting_hold casting_now;

	casting_sheet* casting_open ( const char* picture, int32_t columns, int32_t rows );

	bool casting_fit ( const stock::list < stock::vector2 >& traced, float tolerance, float coarsest, stock::list < stock::vector2 >& out );

	void casting_trace ( const casting_sheet& sheet, casting_frame& out );

	bool casting_shape ( const char* picture, int32_t columns, int32_t rows, int32_t frame, float tolerance, stock::list < stock::vector2 >& corners, stock::list < int32_t >& counts );

	bool casting_sprite ( const world::world& in, world::entity one, const world::placed_transform& placed, stock::list < stock::vector2 >& corners, stock::list < int32_t >& counts );

	void casting_shadow ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < float >& points, stock::list < int32_t >& out );

	bool casting_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	void casting_forget ( const stock::text& full );

	void casting_close ( );

}