#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"

#define CLOUD_DOTS_MOST 16777216
#define CLOUD_BANDS_MOST 3
#define CLOUD_TERMS_MOST 15
#define CLOUD_TERM_BYTES_MOST 48
#define CLOUD_DOT_BYTES 32
#define CLOUD_BASE 0.28209479177387814f
#define CLOUD_FAINT 0.00196f
#define CLOUD_SIZE_LEAST 1.0e-7f
#define CLOUD_SIZE_MOST 60000.0f
#define CLOUD_COLOR_MOST 1000.0f
#define CLOUD_PLACE_MOST 1.0e15
#define CLOUD_SAMPLES 65536
#define CLOUD_EDGE 200
#define CLOUD_STEPS 65535.0f
#define CLOUD_SPREAD 2.399963f

namespace models {

	enum class cloud_kind : int32_t {

		SPLATS,
		POINTS

	};

	struct cloud_dot {

		float place [ 3 ] = { };
		uint32_t turn = 0;
		uint16_t size [ 3 ] = { };
		uint16_t alpha = 0;
		uint16_t color [ 3 ] = { };
		uint16_t spare = 0;

	};

	static_assert ( sizeof ( cloud_dot ) == CLOUD_DOT_BYTES, "the shaders read two uint4 of a splat" );

	struct cloud_raw {

		double place [ 3 ] = { };
		stock::quaternion turn;
		float size [ 3 ] = { };
		float alpha = 1.0f;
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float terms [ CLOUD_TERMS_MOST * 3 ] = { };

	};

	struct cloud_frame {

		stock::vector3 across = { 1.0f, 0.0f, 0.0f };
		stock::vector3 up = { 0.0f, 1.0f, 0.0f };
		stock::vector3 forward = { 0.0f, 0.0f, 1.0f };
		stock::quaternion turn;
		float bands [ CLOUD_BANDS_MOST ] [ 49 ] = { };
		bool plain = true;

	};

	struct splat_cloud {

		cloud_kind kind = cloud_kind::SPLATS;
		stock::list < cloud_dot > dots;
		stock::list < uint8_t > terms;
		int32_t bands = 0;
		float terms_most = 1.0f;
		stock::vector3 low;
		stock::vector3 high;
		stock::vector3 whole_low;
		stock::vector3 whole_high;
		double origin [ 3 ] = { };
		bool moved = false;
		float spacing = 0.0f;
		int64_t told = 0;
		int64_t left_out = 0;

	};

	int32_t cloud_terms ( int32_t bands );

	int32_t cloud_term_bytes ( int32_t bands );

	cloud_frame cloud_frame_make ( stock::vector3 across, stock::vector3 up, stock::vector3 forward );

	stock::vector3 cloud_framed ( const cloud_frame& frame, stock::vector3 from );

	void cloud_waves ( int32_t band, stock::vector3 toward, float* out );

	void cloud_band_turn ( cloud_frame& frame, int32_t band );

	float cloud_reach ( const cloud_frame& frame );

	void cloud_push ( splat_cloud& cloud, const cloud_frame& frame, const cloud_raw& raw );

	uint32_t cloud_turn_pack ( stock::quaternion turn );

	stock::quaternion cloud_turn_open ( uint32_t bits );

	float cloud_logistic ( float value );

	bool cloud_finish ( splat_cloud& cloud, stock::text& why );

	void cloud_edges ( splat_cloud& cloud );

	bool cloud_below ( const float& a, const float& b );

	void cloud_order ( splat_cloud& cloud );

	uint64_t cloud_key ( const splat_cloud& cloud, const cloud_dot& dot );

	void cloud_space ( splat_cloud& cloud );

	stock::text cloud_words ( const splat_cloud& cloud );

}