#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "fonts/outline/path/path.h"

#define EFFECT_SOURCE -1
#define EFFECT_SHADOW -2
#define EFFECT_NOTHING -3

namespace ink {

	enum class paint_kind : uint8_t {

		NONE,
		FLAT,
		LINE,
		ROUND,
		TURN,
		PICTURE,
		TILE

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
		CLOSE,
		MASK,
		FILTER

	};

	enum class mix_kind : uint8_t {

		NORMAL,
		MULTIPLY,
		SCREEN,
		OVERLAY,
		DARKEN,
		LIGHTEN,
		DODGE,
		BURN,
		HARD_LIGHT,
		SOFT_LIGHT,
		DIFFERENCE,
		EXCLUSION,
		HUE,
		SATURATION,
		COLOR,
		LUMINOSITY

	};

	enum class effect_kind : uint8_t {

		KEEP,
		BLUR,
		MOVE,
		FLOOD,
		COLORS,
		CURVES,
		MIX,
		OVER,
		INSIDE,
		OUTSIDE,
		ATOP,
		EITHER,
		SUM,
		MERGE,
		THIN,
		THICK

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
		int32_t sheet = -1;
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

	struct effect_step {

		effect_kind kind = effect_kind::KEEP;
		mix_kind mix = mix_kind::NORMAL;
		bool light = false;
		int32_t from = EFFECT_SOURCE;
		int32_t under = EFFECT_SOURCE;
		float values [ 20 ] = { };
		stock::list < int32_t > more;
		stock::list < float > curves;

	};

	struct effect {

		stock::list < effect_step > steps;

	};

	struct sheet_level {

		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint8_t > rgba;

	};

	struct sheet {

		stock::list < sheet_level > levels;
		bool sharp = false;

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
		int32_t effect = -1;
		mix_kind mix = mix_kind::NORMAL;
		bool alpha = false;

	};

	struct drawing {

		float width = 0.0f;
		float height = 0.0f;
		stock::list < item > items;
		stock::list < cutout > cuts;
		stock::list < effect > effects;
		stock::list < sheet > sheets;
		stock::list < drawing > tiles;
		float density = 1.0f;
		float reach = 0.0f;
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