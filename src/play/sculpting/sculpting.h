#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "image/picture/picture.h"
#include "play/forming/forming.h"

#define SCULPTING_MODES 7
#define SCULPTING_LAYERS 3
#define SCULPTING_OCTAVES 6
#define SCULPTING_HALVES 24

namespace play {

	enum class sculpt_mode : int32_t {

		RAISE,
		LOWER,
		SMOOTH,
		FLATTEN,
		CUT,
		FILL,
		PAINT

	};

	struct sculpt_ground {

		int32_t width = 0;
		int32_t height = 0;
		stock::list < float > heights;
		stock::list < uint8_t > clear;
		bool srgb = false;

	};

	struct sculpt_paint {

		int32_t width = 0;
		int32_t height = 0;
		stock::list < float > shares;
		bool srgb = false;

	};

	struct sculpt_touch {

		sculpt_mode mode = sculpt_mode::RAISE;
		float x = 0.0f;
		float z = 0.0f;
		float radius = 5.0f;
		float share = 1.0f;
		float level = 0.0f;
		int32_t layer = 0;
		stock::vector3 size = { 100.0f, 10.0f, 100.0f };

	};

	struct sculpt_reach {

		int32_t left = 0;
		int32_t right = -1;
		int32_t top = 0;
		int32_t bottom = -1;

	};

	bool sculpting_ground_read ( const uint8_t* bytes, int64_t size, sculpt_ground& out, stock::text& why );

	bool sculpting_ground_write ( const sculpt_ground& from, stock::text& out );

	bool sculpting_paint_read ( const uint8_t* bytes, int64_t size, sculpt_paint& out, stock::text& why );

	bool sculpting_paint_write ( const sculpt_paint& from, stock::text& out );

	sculpt_reach sculpting_reach ( const sculpt_touch& touch, int32_t width, int32_t height );

	float sculpting_fall ( const sculpt_touch& touch, int32_t x, int32_t z, int32_t width, int32_t height, bool& inside );

	int32_t sculpting_dab ( sculpt_ground& into, const sculpt_touch& touch );

	int32_t sculpting_brush ( sculpt_paint& into, const sculpt_touch& touch );

	forming_relief sculpting_relief ( const sculpt_ground& from );

	float sculpting_height ( const forming_relief& of, stock::vector3 size, float x, float z );

	bool sculpting_ray ( const forming_relief& of, stock::vector3 size, stock::vector3 from, stock::vector3 way, float& distance );

	float sculpting_grain ( int32_t x, int32_t z, uint32_t seed );

	float sculpting_noise ( float x, float z, uint32_t seed );

	void sculpting_hills ( sculpt_ground& into, stock::vector3 size, float level, float amount, float apart, uint32_t seed );

}