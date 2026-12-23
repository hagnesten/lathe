#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/codecs/packing/packing.h"
#include "stock/math/quaternions/quaternions.h"
#include "models/model/model.h"

#define FLESH_ENDING ".flesh"
#define FLESH_MARK 0x48534c46u
#define FLESH_VERSION 1u
#define FLESH_REGIONS_MOST 256
#define FLESH_SHAPES_MOST 12
#define FLESH_HIDDEN_MOST 32
#define FLESH_INPUTS 3

namespace models {

	struct flesh_shape {

		float scale = 0.0f;
		float turning = 0.0f;
		stock::list < int16_t > moves;
		stock::list < int16_t > turns;

	};

	struct flesh_region {

		stock::text joint;
		stock::list < int32_t > points;
		stock::list < flesh_shape > shapes;
		int32_t hidden = 0;
		stock::list < float > values;
		float most = 0.0f;
		float left = 0.0f;
		float wide = 0.0f;

	};

	struct flesh {

		uint64_t fits = 0;
		stock::list < flesh_region > regions;

	};

	uint64_t flesh_fits ( const model& of );

	int32_t flesh_values ( int32_t hidden, int32_t shapes );

	float flesh_bend ( float value );

	stock::quaternion flesh_turn ( stock::quaternion local, stock::quaternion rest );

	void flesh_inputs ( stock::quaternion turn, float wide, float* out );

	void flesh_answer ( const float* values, int32_t hidden, int32_t shapes, const float* inputs, float* out );

	int32_t flesh_shapes ( const flesh& of );

	void flesh_weights ( const flesh& of, const stock::list < int32_t >& joints, const stock::list < model_node >& nodes, const stock::list < stock::transform >& locals, stock::list < float >& out );

	void flesh_joints ( const flesh& of, const stock::list < model_node >& nodes, stock::list < int32_t >& out );

	void flesh_morphs ( const flesh& of, int32_t node, stock::list < model_morph >& out );

	void flesh_write ( const flesh& from, stock::pack_writer& to );

	bool flesh_read ( stock::pack_reader& from, int32_t vertices, flesh& out, stock::text& why );

	bool flesh_read_region ( stock::pack_reader& from, int32_t vertices, flesh_region& out );

	stock::text flesh_path ( const stock::text& model );

	bool flesh_load ( const uint8_t* bytes, int32_t size, const model& of, flesh& out, stock::text& why );

}