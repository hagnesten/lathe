#pragma once
#include "stock/essentials/integers/integers.h"
#include "models/model/model.h"
#include "models/fbx/materials/materials.h"
#include "models/fbx/objects/objects.h"
#include "models/weaving/weaving.h"
#define FBX_MODERN_VALUES 26
#define FBX_MODERN_PICTURES 41

namespace models {

	enum class fbx_modern : int32_t {

		COLOR,
		COLOR_WEIGHT,
		METAL,
		ROUGH,
		GLOW,
		GLOW_WEIGHT,
		BUMPS,
		SHADE,
		CLEAR

	};

	struct fbx_modern_name {

		fbx_modern use = fbx_modern::COLOR;
		const char* name = nullptr;
		const char* gate = nullptr;
		bool over = false;

	};

	extern const fbx_modern_name fbx_modern_values [ FBX_MODERN_VALUES ];
	extern const fbx_modern_name fbx_modern_pictures [ FBX_MODERN_PICTURES ];

	int32_t fbx_modern_value ( const fbx_file& file, int32_t material, fbx_modern use, bool& over );

	int32_t fbx_modern_picture ( const fbx_file& file, int32_t material, fbx_modern use, bool& over );

	bool fbx_modern_vector ( const fbx_file& file, int32_t material, fbx_modern use, double* out );

	double fbx_modern_real ( const fbx_file& file, int32_t material, fbx_modern use, double fallback );

	void fbx_modern_read ( fbx_file& file, int32_t material, bool blender, model& made, fbx_look& out );

	void fbx_modern_weave ( fbx_file& file, int32_t material, bool blender, model& made, fbx_look& out );

}