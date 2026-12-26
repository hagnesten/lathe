#pragma once

#include "basics.h"
#include "placement.h"

namespace lathe {

	enum class sketch_kind : uint8_t {

		LINE,
		ARROW,
		BOX,
		SPHERE,
		WORDS,
		GRAPH

	};

	struct sketch_point {

		vector3d value;
		bool flat = false;

		constexpr sketch_point ( const vector3d& at ) : value ( at ) {

		}

		constexpr sketch_point ( const vector3& at ) : value { at.x, at.y, at.z } {

		}

		constexpr sketch_point ( const position& at ) : value ( at.value ) {

		}

		constexpr sketch_point ( const vector2d& at ) : value { at.x, at.y, 0.0 }, flat ( true ) {

		}

		constexpr sketch_point ( const vector2& at ) : value { at.x, at.y, 0.0 }, flat ( true ) {

		}

		constexpr sketch_point ( const position_2d& at ) : value { at.value.x, at.value.y, 0.0 }, flat ( true ) {

		}

	};

	struct sketch_shape {

		sketch_kind kind = sketch_kind::LINE;
		bool flat = false;
		bool over = false;
		int32_t count = 0;
		const char* name = "";
		entity who;
		float seconds = 0.0f;
		vector3d from;
		vector3d to;
		quaternion turn;
		vector4 color;
		const char* words = nullptr;
		const float* values = nullptr;
		float least = 0.0f;
		float most = 0.0f;

	};

}