#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "models/model/model.h"
#include "sdk/lathe/lathe.h"

#define MASONRY_THIN 0.0005f
#define MASONRY_SMALL 1.0e-6f
#define MASONRY_SIDES_LEAST 3
#define MASONRY_SIDES_MOST 32

namespace workshop {

	struct mason_plane {

		stock::vector3 normal = { 0.0f, 1.0f, 0.0f };
		float far = 0.0f;

	};

	struct mason_face {

		stock::list < stock::vector3 > points;
		int32_t plane = 0;

	};

	struct mason_block {

		stock::list < mason_plane > planes;
		stock::list < mason_face > faces;
		stock::vector3 low;
		stock::vector3 high;
		int32_t look = 0;
		bool cut = false;

	};

	struct mason_shape {

		uint32_t shape = 0;
		int32_t sides = 16;
		stock::vector3 at;
		stock::quaternion turn;
		stock::vector3 size = { 1.0f, 1.0f, 1.0f };
		int32_t look = 0;
		bool cut = false;

	};

	void masonry_add ( const mason_shape& from, stock::list < mason_block >& out );

	bool masonry_close ( mason_block& block, stock::vector3 middle, float reach );

	void masonry_split ( const stock::list < stock::vector3 >& from, const mason_plane& by, stock::list < stock::vector3 >& front, stock::list < stock::vector3 >& behind );

	bool masonry_holds ( const mason_block& block, stock::vector3 point );

	bool masonry_inside ( const stock::list < mason_block >& blocks, const stock::list < int32_t >& near, stock::vector3 point );

	void masonry_face ( models::model& into, const stock::list < stock::vector3 >& points, stock::vector3 normal );

	void masonry_build ( const stock::list < mason_block >& blocks, int32_t looks, stock::list < models::model >& out );

}