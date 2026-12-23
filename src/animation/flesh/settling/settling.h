#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"

#define SETTLING_ROUNDS 40
#define SETTLING_SPREAD 3
#define SETTLING_LEAST 8
#define SETTLING_WELD 0.00001f
#define SETTLING_LOOSE 0.02f
#define SETTLING_STRETCH 0.7f
#define SETTLING_GIVE 0.3f
#define SETTLING_FOLD 0.12f
#define SETTLING_VOLUME 0.5f
#define SETTLING_STEP 0.02f
#define SETTLING_HOME 0.02f
#define SETTLING_SMOOTH 0.7f
#define SETTLING_COARSE 8.0f
#define SETTLING_FINE 12.0f
#define SETTLING_FINISH 0.5f
#define SETTLING_FINISHES 3
#define SETTLING_LEANS 2
#define SETTLING_DAMPING 0.01f
#define SETTLING_SMALL 0.0000001f

namespace animation {

	struct settling_skin {

		stock::list < stock::vector3 > spots;
		stock::list < int32_t > spot_of;
		stock::list < int32_t > vertex_of;
		stock::list < int32_t > corners;

	};

	struct settling_edge {

		int32_t a = 0;
		int32_t b = 0;
		float length = 0.0f;
		float hold = 0.0f;

	};

	struct settling_region {

		int32_t joint = -1;
		stock::vector3 pivot;
		stock::vector3 along;
		stock::quaternion parent;
		float reach = 0.0f;
		float volume = 0.0f;
		float fine = 0.0f;
		int32_t moving = 0;
		stock::list < int32_t > spots;
		stock::list < stock::vector3 > rest;
		stock::list < stock::vector3 > facing;
		stock::list < stock::matrix3 > unbound;
		stock::list < float > shares;
		stock::list < float > loose;
		stock::list < int32_t > corners;
		stock::list < settling_edge > edges;

	};

	void settling_open ( const models::model& from, settling_skin& out );

	void settling_shares ( const models::model& from, const settling_skin& skin, int32_t joint, stock::list < float >& out );

	void settling_loosen ( const settling_skin& skin, const stock::list < float >& shares, stock::list < float >& out );

	bool settling_region_open ( const models::model& from, const settling_skin& skin, int32_t joint, settling_region& out );

	bool settling_unbind ( const models::model& from, const models::model_bind& bind, stock::matrix3& out );

	void settling_edges ( settling_region& of );

	stock::matrix3 settling_turn ( const settling_region& of, stock::quaternion turn );

	void settling_bend ( const settling_region& of, const stock::matrix3& turned, stock::list < stock::vector3 >& out );

	void settling_run ( const settling_region& of, const stock::matrix3& turned, int32_t rounds, stock::list < stock::vector3 >& at );

	void settling_lengths ( const settling_region& of, stock::list < stock::vector3 >& at );

	void settling_fill ( const settling_region& of, stock::list < stock::vector3 >& pushes, stock::list < stock::vector3 >& at );

	void settling_crease ( const settling_region& of, stock::vector3 across, stock::list < stock::vector3 >& at );

	float settling_fineness ( const settling_region& of );

	void settling_smooth ( const settling_region& of, const stock::list < stock::vector3 >& home, float share, stock::list < stock::vector3 >& sums, stock::list < float >& counts, stock::list < stock::vector3 >& at );

	float settling_volume ( const settling_region& of, const stock::list < stock::vector3 >& at );

	void settling_facing ( const settling_region& of, const stock::list < stock::vector3 >& at, stock::list < stock::vector3 >& out );

	stock::matrix3 settling_blend ( const settling_region& of, const stock::matrix3& turned, int32_t spot );

	stock::matrix3 settling_unblend ( const settling_region& of, const stock::matrix3& turned, int32_t spot );

	void settling_moves ( const settling_region& of, stock::quaternion turn, int32_t rounds, stock::list < float >& moves, stock::list < float >& turns, stock::list < stock::vector3 >& shown );

}