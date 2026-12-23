#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "models/model/model.h"

#define SHELL_FRAMES 60
#define SHELL_KEYS_MOST 1048576

namespace models {

	struct shell_group {

		int32_t node = -1;
		int32_t skin = -1;
		stock::list < int32_t > parts;
		stock::list < int32_t > looks;

	};

	struct shell_point {

		float place [ 3 ] = { 0.0f, 0.0f, 0.0f };
		int32_t joints [ MODEL_INFLUENCES ] = { 0, 0, 0, 0 };
		float weights [ MODEL_INFLUENCES ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		uint32_t shape_low = 0;
		uint32_t shape_high = 0;

	};

	struct shell {

		stock::list < shell_point > points;
		stock::list < int32_t > point_of;
		stock::list < int32_t > used;
		stock::list < int32_t > corners;
		stock::list < int32_t > faces;
		stock::list < int32_t > slots;

	};

	struct shell_shape {

		stock::list < int32_t > points;
		stock::list < double > moves;
		stock::list < double > bends;

	};

	struct shell_plan {

		const model* from = nullptr;
		stock::list < stock::matrix4 > worlds;
		stock::list < stock::matrix4 > backs;
		stock::list < shell_group > groups;
		stock::list < int32_t > looks;
		stock::list < uint64_t > shapes;

	};

	bool shell_check ( const model& from, stock::text& why );

	bool shell_bent ( const model& from, int32_t skin );

	void shell_plan_make ( const model& from, shell_plan& out );

	void shell_make ( const shell_plan& plan, const shell_group& group, shell& out );

	void shell_shape_make ( const shell_plan& plan, const shell& made, int32_t space, int32_t node, int32_t target, shell_shape& out );

	void shell_times ( const model_channel& channel, bool turns_bend, stock::list < float >& out );

}