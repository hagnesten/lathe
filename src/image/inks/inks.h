#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define INKS_COUNT 4
#define INKS_HEAD 128
#define INKS_TAGS_MOST 256
#define INKS_PROFILE_MOST 67108864
#define INKS_SAMPLES 4096

namespace image {

	enum class inks_space : int32_t {

		LAB,
		LAB_OLD,
		XYZ

	};

	struct inks_tag {

		const uint8_t* at = nullptr;
		int64_t size = 0;

	};

	struct inks_profile {

		bool ready = false;
		inks_space space = inks_space::LAB;
		int32_t grid [ INKS_COUNT ] = { };
		stock::list < float > before [ INKS_COUNT ];
		stock::list < float > table;
		stock::list < float > middle [ 3 ];
		float turn [ 12 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f };
		stock::list < float > after [ 3 ];

	};

	bool inks_open ( const uint8_t* bytes, int64_t size, inks_profile& out );

	bool inks_find ( const uint8_t* bytes, int64_t size, const char* name, inks_tag& out );

	bool inks_open_tables ( const inks_tag& tag, bool wide, inks_profile& out );

	bool inks_open_stages ( const inks_tag& tag, inks_profile& out );

	bool inks_grid ( const uint8_t* at, int64_t size, int32_t bytes, inks_profile& out );

	bool inks_curves ( const inks_tag& tag, int64_t from, int32_t count, stock::list < float >* out );

	bool inks_curve ( const inks_tag& tag, int64_t& at, stock::list < float >& out );

	double inks_fixed ( const uint8_t* at );

	float inks_bend ( const stock::list < float >& curve, float value );

	void inks_linear ( const inks_profile& profile, const float* inks, float* linear );

	void inks_lab ( float bright, float across, float along, float* linear );

	void inks_light ( const float* light, float* linear );

	bool inks_gather ( const uint8_t* segment, int32_t size, stock::list < uint8_t >& out, int32_t& parts );

}