#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "models/polygons/polygons.h"
#include "models/weaving/weaving.h"

#define GATHER_FILE_MOST 1073741824ll
#define GATHER_INDEX_BITS 21
#define GATHER_TINTS_TRIED 64
#define GATHER_LOOKS_MOST 4096
#define GATHER_INDICES_MOST 536870912

namespace models {

	struct gathered_corner {

		int32_t position = -1;
		int32_t uv = -1;
		int32_t normal = -1;
		int32_t flat = -1;
		int32_t tint = -1;

	};

	struct gathered_thread {

		stock::text file;
		weave_part part = weave_part::GRAY;
		bool over = false;

	};

	struct gathered_look {

		stock::text name;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float glow [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float rough = 0.5f;
		float metal = 0.0f;
		float bump_scale = 1.0f;
		stock::text image;
		stock::text bumps;
		stock::text glow_image;
		stock::text finish;
		stock::text shade_image;
		gathered_thread rough_image;
		gathered_thread metal_image;
		gathered_thread clear_image;
		float shade_strength = 1.0f;
		float cutout = 0.0f;

	};

	struct gathering {

		stock::list < float > positions;
		stock::list < float > uvs;
		stock::list < float > normals;
		stock::list < float > flats;
		stock::list < stock::vector4 > tints;
		stock::list < gathered_look > looks;
		stock::list < stock::list < gathered_corner > > groups;
		stock::list < stock::list < int32_t > > faces;
		stock::list < gathered_corner > face;
		stock::list < float > outline;
		stock::list < int32_t > point_of;
		polygon_cut cut;
		int32_t look = 0;
		bool smooth = false;
		bool smoothed = false;

	};

	bool gather_file ( const stock::text& path, stock::list < uint8_t >& out );

	int32_t gather_look ( gathering& state, const stock::text& name );

	void gather_flat ( gathering& state );

	void gather_face ( gathering& state );

	void gather_smooth ( model& made, int32_t base, int32_t first_index, const stock::list < bool >& smoothed );

	stock::text gather_name ( const stock::text& file );

	bool gather_place ( const stock::text& folder, const stock::text& file, stock::text& name, stock::text& path );

	int32_t gather_image ( const stock::text& folder, const stock::text& file, model& made );

	void gather_weave ( const gathered_look& look, const stock::text& folder, model& made, model_part& part );

	void gather_sides ( const gathering& state, const stock::text& folder, stock::list < stock::text >& out );

	void gather_tint ( const gathering& state, const gathered_corner& corner, uint16_t* out );

	bool gather_build ( gathering& state, const stock::text& folder, int32_t node, int32_t skin, model& out, stock::text& why );

	void gather_turn_over ( model& out, int32_t first_index );

	bool gather_finish ( model& out, stock::text& why );

}