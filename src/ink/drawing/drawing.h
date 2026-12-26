#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "fonts/outline/path/path.h"

namespace ink {

	enum class paint_kind : uint8_t {

		NONE,
		FLAT,
		LINE,
		ROUND,
		TURN

	};

	enum class paint_spread : uint8_t {

		HOLD,
		MIRROR,
		REPEAT

	};

	enum class pen_cap : uint8_t {

		BUTT,
		ROUND,
		SQUARE

	};

	enum class pen_join : uint8_t {

		MITER,
		ROUND,
		BEVEL

	};

	enum class item_kind : uint8_t {

		SHAPE,
		OPEN,
		CLOSE

	};

	struct paint_stop {

		float at = 0.0f;
		float color [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	};

	struct paint {

		paint_kind kind = paint_kind::NONE;
		paint_spread spread = paint_spread::HOLD;
		float color [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float strength = 1.0f;
		fonts::placement back;
		fonts::point from;
		fonts::point to;
		float radius = 0.0f;
		stock::list < paint_stop > stops;

	};

	struct pen {

		float width = 1.0f;
		float miter = 4.0f;
		pen_cap cap = pen_cap::BUTT;
		pen_join join = pen_join::MITER;
		stock::list < float > dashes;
		float dash_from = 0.0f;

	};

	struct path {

		fonts::outline shape;
		stock::list < uint8_t > closed;

	};

	struct cut_shape {

		path line;
		fonts::placement where;
		bool odd = false;

	};

	struct cutout {

		stock::list < cut_shape > shapes;

	};

	struct item {

		item_kind kind = item_kind::SHAPE;
		path line;
		fonts::placement where;
		paint fill;
		paint stroke;
		pen with;
		bool odd = false;
		float opacity = 1.0f;
		int32_t cut = -1;

	};

	struct drawing {

		float width = 0.0f;
		float height = 0.0f;
		stock::list < item > items;
		stock::list < cutout > cuts;
		stock::list < stock::text > left_out;

	};

	fonts::placement placement_joined ( const fonts::placement& outer, const fonts::placement& inner );

	bool placement_back ( const fonts::placement& of, fonts::placement& out );

	float placement_scale ( const fonts::placement& of );

	void path_move ( path& to, float x, float y );

	void path_close ( path& to );

	void path_box ( path& to, float x, float y, float width, float height, float round_x, float round_y );

	void path_round ( path& to, float x, float y, float radius_x, float radius_y );

	void path_arc ( path& to, fonts::point from, float radius_x, float radius_y, float turn, bool large, bool sweep, fonts::point until );

}