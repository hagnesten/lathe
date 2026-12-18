#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define PATH_PIECES_MOST 256

namespace fonts {

	enum class outline_step : uint8_t {

		MOVE,
		LINE,
		QUAD,
		CUBIC

	};

	struct point {

		float x = 0.0f;
		float y = 0.0f;

	};

	struct extent {

		float x_least = 0.0f;
		float y_least = 0.0f;
		float x_most = 0.0f;
		float y_most = 0.0f;
		bool any = false;

	};

	struct placement {

		float xx = 1.0f;
		float xy = 0.0f;
		float yx = 0.0f;
		float yy = 1.0f;
		float dx = 0.0f;
		float dy = 0.0f;

	};

	struct outline {

		stock::list < outline_step > steps;
		stock::list < point > points;

		void clear ( );

		bool empty ( ) const;

		void move ( float x, float y );

		void line ( float x, float y );

		void quad ( float bend_x, float bend_y, float x, float y );

		void cubic ( float first_x, float first_y, float second_x, float second_y, float x, float y );

	};

	struct flat {

		stock::list < point > points;
		stock::list < uint8_t > joints;
		stock::list < int32_t > ends;

		void clear ( );

	};

	placement placement_glyph ( float scale, float shift_x, float shift_y );

	point placement_apply ( const placement& where, float x, float y );

	int32_t outline_step_points ( outline_step step );

	point outline_curve_at ( const point* ends, int32_t count, float along );

	void outline_add ( outline& to, const outline& from );

	void outline_transform ( outline& shape, const placement& by );

	void extent_add ( extent& into, float x, float y );

	void extent_add_curve ( extent& into, const point* ends, int32_t count );

	extent outline_extent ( const outline& shape );

	double outline_area ( const outline& shape );

	void flat_add ( flat& into, point at, bool joint, int32_t began );

	void flat_end ( flat& into, int32_t began );

	void outline_flatten ( const outline& shape, const placement& where, float tolerance, flat& out );

	double flat_area ( const flat& shape );

}