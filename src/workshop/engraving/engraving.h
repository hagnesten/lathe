#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/outline/path/path.h"
#include "models/model/model.h"

#define ENGRAVING_GRID 8192.0
#define ENGRAVING_FINE 0.002f
#define ENGRAVING_SMOOTH 0.8f
#define ENGRAVING_MITER 2.0f

namespace workshop {

	struct engraved_edge {

		double low_x = 0.0;
		double low_y = 0.0;
		double high_x = 0.0;
		double high_y = 0.0;
		int32_t way = 0;

	};

	struct engraved_span {

		double low_left = 0.0;
		double low_right = 0.0;
		double high_left = 0.0;
		double high_right = 0.0;

	};

	struct engraved_crossing {

		double low = 0.0;
		double high = 0.0;
		int32_t way = 0;

	};

	struct engraved_line {

		double y = 0.0;
		int32_t first = 0;
		stock::list < double > places;
		stock::list < engraved_span > spans;

	};

	struct engraved_point {

		float x = 0.0f;
		float y = 0.0f;
		float out_x = 0.0f;
		float out_y = 0.0f;
		int32_t from = -1;
		int32_t to = -1;

	};

	struct engraved_side {

		int32_t from = 0;
		int32_t to = 0;
		float x = 0.0f;
		float y = 0.0f;

	};

	struct engraved_form {

		stock::list < engraved_point > points;
		stock::list < int32_t > corners;
		stock::list < engraved_side > sides;

	};

	struct engraved_place {

		float x = 0.0f;
		float y = 0.0f;
		float size = 1.0f;
		float depth = 0.2f;
		float edge = 0.0f;

	};

	double engraving_snap ( double value );

	double engraving_across ( const engraved_edge& one, double y );

	void engraving_edges ( const fonts::flat& from, stock::list < engraved_edge >& out );

	void engraving_heights ( const stock::list < engraved_edge >& edges, stock::list < double >& out );

	void engraving_spans ( const stock::list < engraved_edge >& edges, stock::list < engraved_line >& lines );

	void engraving_places ( stock::list < engraved_line >& lines, engraved_form& out );

	int32_t engraving_point ( const engraved_line& line, double x );

	void engraving_side ( engraved_form& out, int32_t from, int32_t to );

	void engraving_fill ( const stock::list < engraved_line >& lines, engraved_form& out );

	void engraving_rims ( const stock::list < engraved_line >& lines, engraved_form& out );

	void engraving_corners ( engraved_form& out );

	void engraving_form ( const fonts::outline& from, float scale, engraved_form& out );

	void engraving_normal ( const engraved_form& form, const engraved_side& side, bool end, float& x, float& y );

	void engraving_add ( const engraved_form& form, const engraved_place& where, models::model& faces, models::model& sides );

}