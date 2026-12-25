#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"

#define THINNING_TRAITS 12
#define THINNING_TRAIT_TINT 5
#define THINNING_TRAIT_JOINTS 9
#define THINNING_CLOSE 1.5
#define THINNING_LEAST 0.000000000001
#define THINNING_NORMAL 0.02
#define THINNING_UV 0.1
#define THINNING_TINT 0.03
#define THINNING_JOINTS 0.05
#define THINNING_BORDER 10.0
#define THINNING_BEND 0.2
#define THINNING_PART_LEAST 4
#define THINNING_SETTLE_HOLD 0.001
#define THINNING_SETTLE_FAR 0.5
#define THINNING_AROUND_MOST 64
#define THINNING_PASSES 200

namespace models {

	enum class thin_kind : uint8_t {

		FREE,
		BORDER,
		SEAM,
		FIXED

	};

	struct thin_error {

		double squares [ 6 ] = { };
		double slopes [ 3 ] = { };
		double rest = 0.0;

		void add ( const thin_error& other );

		void plane ( const double* normal, double distance, double weight );

		double at ( const double* point ) const;

	};

	struct thin_traits {

		thin_error error;
		double slopes [ THINNING_TRAITS ] [ 4 ] = { };
		double weight = 0.0;

		void add ( const thin_traits& other );

		double at ( const double* point, const double* traits ) const;

	};

	struct thin_move {

		int32_t from = -1;
		int32_t to = -1;
		int32_t wedges [ 2 ] = { -1, -1 };
		int32_t targets [ 2 ] = { -1, -1 };
		double error = 0.0;

	};

	struct thin_edges {

		int32_t out = -1;
		int32_t in = -1;
		int32_t opens = 0;
		int32_t seams = 0;
		int32_t seam [ 2 ] = { -1, -1 };

	};

	struct thinning {

		const model* from = nullptr;
		stock::list < uint32_t > indices;
		stock::list < int32_t > parts;
		stock::list < int32_t > left;
		stock::list < int32_t > groups;
		stock::list < int32_t > firsts;
		stock::list < int32_t > corners;
		stock::list < double > points;
		stock::list < double > traits;
		stock::list < bool > held;
		stock::list < thin_kind > kinds;
		stock::list < thin_edges > edges;
		stock::list < thin_error > shape;
		stock::list < thin_traits > looks;
		stock::list < bool > touched;
		double low [ 3 ] = { };
		double scale = 1.0;
		int32_t count = 0;

	};

	bool thinning_apply ( model& made, float share );

	void thinning_keep ( model& made, const stock::list < uint32_t >& indices );

	void thinning_begin ( thinning& state, const model& from );

	void thinning_hold ( thinning& state );

	void thinning_mix ( const model_bind& bind, double* out );

	void thinning_errors ( thinning& state );

	void thinning_slopes ( thinning& state, int32_t triangle, const double* facing, double area );

	void thinning_around ( thinning& state );

	void thinning_kinds ( thinning& state );

	int32_t thinning_group ( const thinning& state, int32_t corner );

	bool thinning_move ( const thinning& state, int32_t from, int32_t to, thin_move& out );

	double thinning_cost ( const thinning& state, const thin_move& move );

	bool thinning_allowed ( const thinning& state, const thin_move& move );

	void thinning_take ( thinning& state, const thin_move& move );

	int32_t thinning_pass ( thinning& state, model& made, int32_t wanted );

	void thinning_settle ( thinning& state, model& made );

	bool thinning_best ( const thinning& state, int32_t group, const double* now, double* out );

	bool thinning_fits ( const thinning& state, int32_t group, const double* now, const double* wanted );

	void thinning_shift ( thinning& state, int32_t vertex, const double* moved, model_vertex& out );

}