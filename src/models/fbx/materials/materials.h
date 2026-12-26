#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "models/fbx/objects/objects.h"

#define FBX_IMAGE_MOST 1073741824ll

namespace models {

	struct fbx_look {

		stock::text name;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float glow [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float rough = 0.5f;
		float metal = 0.0f;
		float bump_scale = 1.0f;
		int32_t image = -1;
		int32_t bumps = -1;
		int32_t glow_image = -1;
		int32_t finish = -1;
		int32_t shade_image = -1;
		float cutout = 0.0f;

	};

	void fbx_look_read ( fbx_file& file, int32_t material, model& made, fbx_look& out );

	void fbx_look_apply ( const fbx_look& look, model_part& part );

	float fbx_unit ( double value );

	int32_t fbx_texture_for ( const fbx_file& file, int32_t material, const char* slot );

	int32_t fbx_image ( fbx_file& file, int32_t texture, model& made );

	bool fbx_embedded ( const fbx_file& file, int32_t video, stock::list < uint8_t >& out );

	void fbx_file_names ( const fbx_file& file, int32_t object, stock::text& relative, stock::text& named );

	stock::text fbx_slashes ( const stock::text& path );

	bool fbx_texture_place ( const fbx_file& file, int32_t texture, bool inside, stock::text& relative, stock::text& path );

	bool fbx_bytes_read ( const stock::text& path, stock::list < uint8_t >& out );

}