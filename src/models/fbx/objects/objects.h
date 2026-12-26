#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "models/fbx/document/document.h"

#define FBX_TICKS_PER_SECOND 46186158000ll
#define FBX_FRAMES_DEFAULT 30.0
#define FBX_INHERIT_LATE 0
#define FBX_INHERIT_ALL 1
#define FBX_INHERIT_UNSIZED 2

namespace models {

	enum class fbx_class : int32_t {

		OTHER,
		MODEL,
		GEOMETRY,
		MATERIAL,
		TEXTURE,
		VIDEO,
		SKIN,
		CLUSTER,
		STACK,
		LAYER,
		CURVE_NODE,
		CURVE,
		BLEND,
		CHANNEL,
		SHAPE,
		SURFACE,
		TRIM,
		BOUNDARY,
		EDGE,
		LIGHT,
		CAMERA,
		LAYERED,
		LEVELS,
		PATCH

	};

	struct fbx_naming {

		const char* element = nullptr;
		const char* sort = nullptr;
		fbx_class kind = fbx_class::OTHER;

	};

	struct fbx_object {

		int64_t id = 0;
		int32_t element = -1;
		fbx_class kind = fbx_class::OTHER;
		int32_t template_properties = -1;
		int32_t first_up = -1;
		int32_t last_up = -1;
		int32_t first_down = -1;
		int32_t last_down = -1;
		int32_t node = -1;
		int32_t image = -2;

	};

	struct fbx_link {

		int32_t child = -1;
		int32_t parent = -1;
		int32_t element = -1;
		int32_t next_up = -1;
		int32_t next_down = -1;

	};

	struct fbx_placing {

		double move [ 3 ] = { 0.0, 0.0, 0.0 };
		double turn [ 3 ] = { 0.0, 0.0, 0.0 };
		double size [ 3 ] = { 1.0, 1.0, 1.0 };
		double pre [ 3 ] = { 0.0, 0.0, 0.0 };
		double post [ 3 ] = { 0.0, 0.0, 0.0 };
		double turn_offset [ 3 ] = { 0.0, 0.0, 0.0 };
		double turn_pivot [ 3 ] = { 0.0, 0.0, 0.0 };
		double size_offset [ 3 ] = { 0.0, 0.0, 0.0 };
		double size_pivot [ 3 ] = { 0.0, 0.0, 0.0 };
		double shape_move [ 3 ] = { 0.0, 0.0, 0.0 };
		double shape_turn [ 3 ] = { 0.0, 0.0, 0.0 };
		double shape_size [ 3 ] = { 1.0, 1.0, 1.0 };
		int32_t order = 0;
		int32_t inherit = FBX_INHERIT_ALL;

	};

	struct fbx_morph_channel {

		int32_t object = -1;
		int32_t node = -1;
		int32_t first = 0;
		double rest = 0.0;
		stock::list < double > stops;

	};

	struct fbx_file {

		fbx_document document;
		stock::list < fbx_object > objects;
		stock::list < fbx_link > links;
		stock::lookup ids;
		stock::list < int32_t > models;
		stock::list < fbx_placing > placings;
		stock::list < stock::matrix4 > worlds;
		stock::list < uint8_t > hidden;
		stock::list < fbx_morph_channel > morphs;
		stock::matrix4 turn;
		stock::matrix4 turn_back;
		double frames = FBX_FRAMES_DEFAULT;
		double unit = 0.01;
		stock::text folder;
		int64_t work = 0;

	};

	bool fbx_objects_read ( fbx_file& file, stock::text& why );

	fbx_class fbx_class_of ( const fbx_document& from, int32_t element );

	void fbx_templates ( fbx_file& file );

	bool fbx_links_read ( fbx_file& file, stock::text& why );

	void fbx_settings ( fbx_file& file );

	stock::matrix4 fbx_axes ( int64_t up, int64_t up_sign, int64_t front, int64_t front_sign, int64_t coord, int64_t coord_sign, double unit );

	double fbx_frame_rate ( int64_t mode, double custom );

	int32_t fbx_object_find ( const fbx_file& file, int64_t id );

	stock::text fbx_object_name ( const fbx_file& file, int32_t object );

	bool fbx_object_subclass ( const fbx_file& file, int32_t object, const char* wanted );

	int32_t fbx_object_property ( const fbx_file& file, int32_t object, const char* name, bool own );

	double fbx_object_real ( const fbx_file& file, int32_t object, const char* name, double fallback );

	int64_t fbx_object_whole ( const fbx_file& file, int32_t object, const char* name, int64_t fallback );

	bool fbx_object_vector ( const fbx_file& file, int32_t object, const char* name, double* out, bool own );

	bool fbx_link_named ( const fbx_file& file, int32_t link, const char* name );

	int32_t fbx_up ( const fbx_file& file, int32_t object, fbx_class kind );

	int32_t fbx_down ( const fbx_file& file, int32_t object, fbx_class kind );

	int32_t fbx_down_named ( const fbx_file& file, int32_t object, fbx_class kind, const char* property );

}