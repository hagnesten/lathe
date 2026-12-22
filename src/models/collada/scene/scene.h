#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "models/collada/document/document.h"
#include "models/collada/shapes/shapes.h"
#include "models/binding/binding.h"
#include "models/gathering/gathering.h"
#include "models/model/model.h"

#define COLLADA_NODES_MOST 65536
#define COLLADA_STEP_NUMBERS 16
#define COLLADA_WORK_MOST 1073741824ll

namespace models {

	enum class collada_step_kind : uint8_t {

		MATRIX,
		MOVE,
		TURN,
		SIZE,
		SKEW,
		LOOK

	};

	struct collada_step {

		collada_step_kind kind = collada_step_kind::MATRIX;
		stock::text sid;
		float numbers [ COLLADA_STEP_NUMBERS ] = { };

	};

	struct collada_placing {

		int32_t node = XML_NO_NODE;
		stock::list < collada_step > steps;

	};

	struct collada_instance {

		int32_t node = -1;
		int32_t instance = XML_NO_NODE;
		bool bound = false;

	};

	struct collada_morph_target {

		int32_t controller = XML_NO_NODE;
		int32_t weights = XML_NO_NODE;
		int32_t node = -1;

	};

	struct collada_scene {

		collada_file file;
		gathering shape;
		stock::list < collada_shape > shapes;
		stock::list < collada_placing > placings;
		stock::list < collada_instance > instances;
		stock::list < collada_morph_target > morphs;
		stock::list < int32_t > materials;
		int64_t work = 0;

	};

	int32_t collada_step_of ( const collada_file& file, int32_t node, collada_step& out );

	stock::matrix4 collada_step_matrix ( const collada_step& step );

	stock::matrix4 collada_local ( const collada_file& file, const stock::list < collada_step >& steps );

	bool collada_nodes ( collada_scene& in, model& out, stock::text& why );

	bool collada_node ( collada_scene& in, int32_t node, int32_t parent, int32_t depth, model& out, stock::text& why );

	bool collada_node_child ( collada_scene& in, int32_t child, int32_t made, int32_t depth, model& out, stock::text& why );

	void collada_lamp ( const collada_file& file, int32_t instance, int32_t node, model& out );

	void collada_camera ( const collada_file& file, int32_t instance, int32_t node, model& out );

	int32_t collada_shape_of ( collada_scene& in, int32_t geometry, stock::text& why );

	int32_t collada_look_of ( collada_scene& in, int32_t instance, const stock::text& symbol );

	bool collada_work ( collada_scene& in, int64_t amount, stock::text& why );

	bool collada_instance_build ( collada_scene& in, const collada_instance& one, model& out, stock::text& why );

	int32_t collada_joint ( const collada_scene& in, int32_t instance, const stock::text& name, int32_t holder );

	bool collada_under ( const collada_file& file, int32_t node, int32_t above );

	bool collada_skin ( collada_scene& in, int32_t instance, int32_t skin, int32_t node, int32_t points, model& out, binding& made, stock::text& why );

	bool collada_morph ( collada_scene& in, int32_t controller, int32_t node, int32_t base, int32_t shape, const stock::matrix4& placed, bool bound, model& out, stock::text& why );

}