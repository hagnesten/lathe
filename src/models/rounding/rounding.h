#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/model/model.h"

#define ROUNDING_TIMES_MOST 3
#define ROUNDING_CORNERS_MOST 8388608
#define ROUNDING_LOOKS 6

namespace models {

	struct round_mesh {

		stock::list < int32_t > starts;
		stock::list < int32_t > corners;
		stock::list < float > looks;
		stock::list < int32_t > parts;
		int32_t points = 0;

	};

	struct round_edge {

		int32_t ends [ 2 ] = { -1, -1 };
		int32_t faces [ 2 ] = { -1, -1 };
		int32_t count = 0;

	};

	struct round_around {

		int32_t faces = 0;
		int32_t edges = 0;
		int32_t borders = 0;
		int32_t next [ 2 ] = { -1, -1 };

	};

	struct round_steps {

		int32_t before = 0;
		int32_t after = 0;
		stock::list < int32_t > targets;
		stock::list < int32_t > starts;
		stock::list < int32_t > sources;
		stock::list < float > shares;

		void begin ( int32_t target );

		void take ( int32_t source, float share );

	};

	struct round_hold {

		int32_t joints [ MODEL_INFLUENCES ] = { 0, 0, 0, 0 };
		float weights [ MODEL_INFLUENCES ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	};

	struct rounding {

		round_mesh mesh;
		stock::list < float > places;
		stock::list < round_hold > holds;
		stock::list < int32_t > vertex_of;
		stock::list < round_steps > steps;

	};

	bool rounding_apply ( model& made, int32_t times );

	void rounding_begin ( const model& from, rounding& out );

	void rounding_face ( const model& from, int32_t part, const stock::list < uint32_t >& ring, const stock::list < int32_t >& points, round_mesh& out );

	void rounding_edges ( const round_mesh& from, stock::list < round_edge >& edges, stock::list < int32_t >& edge_of );

	void rounding_split ( const round_mesh& from, round_mesh& out, round_steps& how );

	void rounding_points ( const round_mesh& from, const stock::list < round_edge >& edges, round_steps& how );

	void rounding_places ( const round_steps& how, stock::list < float >& places );

	void rounding_holds ( const round_steps& how, stock::list < round_hold >& holds );

	void rounding_normals ( const rounding& of, stock::list < stock::vector3 >& out );

	void rounding_build ( const rounding& of, model& made );

	void rounding_morph ( const rounding& of, const model& before, const model_morph& morph, const stock::list < int32_t >& point_of, model_morph& out );

}