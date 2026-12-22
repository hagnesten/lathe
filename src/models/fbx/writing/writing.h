#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"
#include "models/shelling/shelling.h"
#include "models/fbx/records/records.h"

#define FBX_WRITE_KINDS 14
#define FBX_WRITE_ID_FIRST 1000000ll
#define FBX_WRITE_SHUTTER 24.0
#define FBX_WRITE_WIDE 1920.0
#define FBX_WRITE_HIGH 1080.0
#define FBX_WRITE_POLE 0.000001

namespace models {

	struct fbx_tie {

		int64_t child = 0;
		int64_t parent = 0;
		const char* property = nullptr;

	};

	struct fbx_group : shell_group {

		int64_t object = 0;
		int64_t geometry = 0;
		stock::list < int64_t > channels;

	};

	struct fbx_writing {

		shell_plan plan;
		fbx_records out;
		stock::list < fbx_tie > ties;
		int64_t next = FBX_WRITE_ID_FIRST;
		int32_t counts [ FBX_WRITE_KINDS ] = { };
		int32_t places [ FBX_WRITE_KINDS ] = { };
		stock::list < int64_t > nodes;
		stock::list < fbx_group > groups;
		stock::list < int64_t > materials;
		stock::list < int64_t > videos;
		stock::text why;

	};

	bool fbx_save ( const model& from, const stock::text& path, stock::text& why );

	bool fbx_write ( const model& from, stock::list < uint8_t >& out, stock::text& why );

	void fbx_write_plan ( fbx_writing& to );

	void fbx_write_head ( fbx_writing& to );

	void fbx_write_definitions ( fbx_writing& to );

	void fbx_write_ties ( fbx_writing& to );

	int64_t fbx_object_begin ( fbx_writing& to, const char* kind, int64_t id, const stock::text& name, const char* label, const char* sort );

	void fbx_tie_add ( fbx_writing& to, int64_t child, int64_t parent, const char* property );

	void fbx_write_nodes ( fbx_writing& to );

	void fbx_write_node ( fbx_writing& to, int64_t id, const stock::text& name, const char* sort, const stock::transform& place, int64_t parent );

	void fbx_write_fixtures ( fbx_writing& to );

	void fbx_write_light ( fbx_writing& to, const model_lamp& lamp, int64_t object );

	void fbx_write_camera ( fbx_writing& to, const model_camera& camera, int64_t object );

	void fbx_write_materials ( fbx_writing& to );

	void fbx_write_texture ( fbx_writing& to, int64_t material, int32_t image, const char* slot );

	int64_t fbx_write_video ( fbx_writing& to, int32_t image );

	void fbx_write_groups ( fbx_writing& to );

	void fbx_write_mesh ( fbx_writing& to, fbx_group& group );

	void fbx_write_layer ( fbx_writing& to, const char* layer, const char* data, const stock::list < double >& values );

	void fbx_write_corners ( fbx_writing& to, const fbx_group& group, const shell& body );

	void fbx_write_skin ( fbx_writing& to, const fbx_group& group, const shell& body );

	void fbx_write_matrix ( fbx_writing& to, const char* name, const stock::matrix4& matrix );

	void fbx_write_shapes ( fbx_writing& to, fbx_group& group, const shell& body );

	void fbx_write_clips ( fbx_writing& to );

	void fbx_write_channel ( fbx_writing& to, int64_t layer, const model_clip& clip, const model_channel& channel );

	void fbx_write_curves ( fbx_writing& to, int64_t layer, int64_t object, const char* name, const char* property, const char* const* parts, int32_t count, const stock::list < float >& times, const stock::list < float >& values, int32_t flags );

	void fbx_turn_degrees ( stock::quaternion turn, const double* before, double* out );

	int64_t fbx_ticks ( double seconds );

}