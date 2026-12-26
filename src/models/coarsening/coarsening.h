#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"

#define COARSENING_NONE -1
#define COARSENING_SHARED -2
#define COARSENING_QUADRIC 10
#define COARSENING_KEY 14
#define COARSENING_KEY_REALS 12
#define COARSENING_AROUND_MOST 48
#define COARSENING_EDGE_WEIGHT 10.0
#define COARSENING_TURN_LEAST 0.25f
#define COARSENING_TRIANGLES_LEAST 32
#define COARSENING_WORTH 0.8f
#define COARSENING_ERROR_MOST 0.05f
#define COARSENING_TURNS 0.125f
#define COARSENING_TINT 0.25f
#define COARSENING_TINT_LEAST 0.0001f

namespace models {

	struct coarse_welds {

		stock::list < int32_t > place;
		stock::list < int32_t > twin;
		stock::list < int32_t > owner;
		stock::list < int32_t > local;

	};

	struct coarse_place {

		stock::vector3 at;
		int32_t vertex = 0;
		bool fixed = false;
		bool border = false;
		bool touched = false;
		bool stale = true;
		int32_t toward = COARSENING_NONE;
		float off = 0.0f;
		float apart = -1.0f;
		double cheapest = 0.0;
		double weight = 0.0;
		double quadric [ COARSENING_QUADRIC ] = { };

	};

	struct coarse_mesh {

		const model* whole = nullptr;
		float size = 0.0f;
		float turns = COARSENING_TURNS;
		stock::list < int32_t > indices;
		stock::list < int32_t > vertices;
		stock::list < int32_t > places;
		stock::list < coarse_place > spots;
		stock::list < int32_t > firsts;
		stock::list < int32_t > around;
		stock::list < uint32_t > drawn;

	};

	static_assert ( sizeof ( model_vertex ) == COARSENING_KEY * 4, "a point is compared as twelve floats and its tint" );

	void coarsening_levels ( model& made );

	void coarsening_halve ( coarse_mesh& work, model_part& part );

	void coarsening_weld ( const model& made, coarse_welds& out );

	int32_t coarsening_find ( const model& made, stock::list < int32_t >& slots, int32_t vertex, bool whole );

	int32_t coarsening_key ( const model_vertex& from, bool whole, float* out );

	bool coarsening_same ( const model& made, int32_t a, int32_t b, bool whole );

	void coarsening_begin ( const model& made, const uint32_t* corners, int32_t count, coarse_welds& welds, coarse_mesh& out );

	void coarsening_around ( coarse_mesh& made );

	void coarsening_edges ( coarse_mesh& made );

	void coarsening_plane ( coarse_place& into, stock::vector3 normal, stock::vector3 at, double weight );

	int32_t coarsening_side ( const coarse_mesh& made, int32_t triangle, int32_t place );

	int32_t coarsening_corner ( const coarse_mesh& made, int32_t corner, int32_t to );

	bool coarsening_allowed ( const coarse_mesh& made, int32_t from, int32_t to );

	bool coarsening_meet ( const coarse_mesh& made, int32_t a, int32_t b );

	double coarsening_cost ( const coarse_mesh& made, const coarse_place& from, const coarse_place& to );

	float coarsening_weight ( const model_bind& from, int32_t joint );

	float coarsening_pulled ( const model& made, int32_t vertex, const int32_t* others, const float* shares, int32_t count );

	stock::vector3 coarsening_morphed ( const model_morph& by, int32_t vertex );

	float coarsening_posed ( const coarse_mesh& made, int32_t vertex, const int32_t* corners, const float* shares, float wide );

	float coarsening_apart ( const coarse_mesh& made, int32_t from, int32_t to );

	float coarsening_rim ( const coarse_mesh& made, int32_t from, int32_t to );

	float coarsening_lost ( const coarse_mesh& made, int32_t from, int32_t to );

	stock::vector3 coarsening_nearest ( stock::vector3 at, stock::vector3 a, stock::vector3 b, stock::vector3 c );

	bool coarsening_pass ( coarse_mesh& made, int32_t wanted, float most );

	void coarsening_choose ( coarse_mesh& made, int32_t place );

	void coarsening_stale ( coarse_mesh& made );

	void coarsening_join ( coarse_mesh& made, int32_t from, int32_t to, float off );

	float coarsening_error ( const coarse_mesh& made );

}