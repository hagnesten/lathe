#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define LIGHTING_FLAT_KEY "lathe light surface"
#define LIGHTING_WHITE_KEY "lathe light white"
#define LIGHTING_NORMALS 1u
#define LIGHTING_FLIP_X 2u
#define LIGHTING_FLIP_Y 4u
#define LIGHTING_HELD 0.5f

namespace graphics {

	extern const char* const lighting_normal_source;

	enum class flat_light_kind : int32_t {

		POINT,
		SPOT,
		AREA,
		SUN

	};

	struct flat_light {

		flat_light_kind kind = flat_light_kind::POINT;
		float center [ 2 ] = { 0.0f, 0.0f };
		float direction [ 2 ] = { 1.0f, 0.0f };
		float half [ 2 ] = { 0.0f, 0.0f };
		float radius = 1.0f;
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float height = 0.0f;
		float inner = 1.0f;
		float outer = 0.0f;
		float soft = 0.0f;
		bool shadows = false;
		const char* picture = nullptr;
		const char* code = nullptr;
		float own [ 4 ] = { };
		float time = 0.0f;
		float unit = 1.0f;
		float across [ 2 ] = { 0.0f, 0.0f };

	};

	struct flat_glow {

		const char* picture = nullptr;
		bool round = false;
		float center [ 2 ] = { 0.0f, 0.0f };
		float size [ 2 ] = { 1.0f, 1.0f };
		float angle = 0.0f;
		float window [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
		bool flip_x = false;
		bool flip_y = false;
		float tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float shine [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float bounce = 0.0f;

	};

	struct flat_flood {

		float strength = 0.0f;
		float sky [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float depth = 0.0f;
		int32_t pixels = 2;
		int32_t bounces = 1;

	};

	struct flat_lighting {

		float ambient [ 3 ] = { 0.0f, 0.0f, 0.0f };
		const flat_light* lights = nullptr;
		int32_t light_count = 0;
		const flat_glow* glows = nullptr;
		int32_t glow_count = 0;
		flat_flood flood;
		const float* points = nullptr;
		const int32_t* casters = nullptr;
		int32_t caster_count = 0;

	};

	struct light_layer {

		float ambient [ 3 ] = { 0.0f, 0.0f, 0.0f };
		int32_t target = -1;
		int32_t surface = -1;
		int32_t span_first = 0;
		int32_t span_count = 0;
		int32_t normal_first = 0;
		int32_t normal_count = 0;
		float corner [ 2 ] = { 0.0f, 0.0f };
		int32_t solid_first = 0;
		int32_t solid_count = 0;
		flat_flood flood;
		int32_t glow_first = 0;
		int32_t glow_count = 0;

	};

	bool lighting_flat ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

	bool lighting_white ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

	float lighting_strength ( float distance, float radius );

	void lighting_normal_tint ( float angle, bool normals, bool flip_x, bool flip_y, float* tint );

}