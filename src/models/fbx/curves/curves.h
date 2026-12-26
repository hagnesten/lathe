#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/fbx/objects/objects.h"

#define FBX_KEY_CONSTANT 0x00000002
#define FBX_KEY_LINEAR 0x00000004
#define FBX_KEY_CUBIC 0x00000008
#define FBX_KEY_NEXT 0x00000100
#define FBX_KEY_TENSION 0x00000200
#define FBX_KEY_HEAVY_RIGHT 0x01000000
#define FBX_KEY_HEAVY_LEFT 0x02000000
#define FBX_KEY_WEIGHT 9999.0
#define FBX_KEY_HALVINGS 48

namespace models {

	struct fbx_curve {

		const fbx_value* times = nullptr;
		const fbx_value* values = nullptr;
		const fbx_value* flags = nullptr;
		const fbx_value* data = nullptr;
		stock::list < int32_t > attrs;
		int32_t keys = 0;
		bool cubic = false;
		bool stepped = true;

	};

	struct fbx_range {

		int64_t first = 0;
		int64_t last = 0;
		bool keyed = false;

	};

	void fbx_range_add ( const fbx_document& from, const fbx_curve& curve, fbx_range& range );

	bool fbx_curve_load ( const fbx_file& file, int32_t curve, fbx_curve& out, stock::text& why );

	int32_t fbx_curve_flags ( const fbx_document& from, const fbx_curve& curve, int32_t key );

	double fbx_curve_datum ( const fbx_document& from, const fbx_curve& curve, int32_t key, int32_t part );

	double fbx_curve_share ( const fbx_document& from, const fbx_curve& curve, int32_t key, bool left );

	double fbx_curve_tension ( const fbx_document& from, const fbx_curve& curve, int32_t key, bool left );

	double fbx_curve_bend ( double near, double far, double part );

	double fbx_curve_value ( const fbx_document& from, const fbx_curve& curve, int64_t time );

}