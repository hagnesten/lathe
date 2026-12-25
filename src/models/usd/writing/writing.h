#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/transforms/transforms.h"
#include "models/model/model.h"
#include "models/shelling/shelling.h"
#include "models/usd/layer/layer.h"

#define USD_WRITE_RATE 60.0
#define USD_WRITE_PARTS 1000.0
#define USD_WRITE_FILM 24.0
#define USD_WRITE_WIDE 1920.0
#define USD_WRITE_HIGH 1080.0
#define USD_WRITE_EVEN 0.0001f
#define USD_WRITE_HOLD 0.0001f
#define USD_WRITE_FOLDERS_MOST 1000

namespace models {

	enum class usd_file : uint8_t {
		NONE,
		LETTERS,
		CRATE,
		PACKAGE
	};

	struct usd_rig {

		int32_t skin = -1;
		stock::list < int32_t > joints;
		stock::text place;
		stock::list < int32_t > nodes;
		stock::list < int32_t > slot_of;
		stock::list < stock::text > names;
		stock::list < stock::vector3 > sizes;
		stock::list < stock::text > shape_names;
		stock::list < int32_t > shape_nodes;
		stock::list < int32_t > shape_targets;

	};

	struct usd_writing {

		shell_plan plan;
		usd_layer layer;
		const model_clip* clip = nullptr;
		stock::text root;
		stock::text folder;
		stock::list < uint8_t > drawn;
		stock::list < stock::text > places;
		stock::list < stock::text > materials;
		stock::list < usd_rig > rigs;
		stock::list < int32_t > picture_of;
		stock::list < stock::text > names;
		stock::list < stock::list < uint8_t > > files;

	};

	usd_file usd_file_of ( const stock::text& path );

	bool usd_save ( const model& from, const stock::text& path, const stock::text& motion, stock::text& why );

	bool usd_write ( const model& from, usd_file kind, const stock::text& folder, const stock::text& motion, stock::list < uint8_t >& out, stock::list < stock::text >& names, stock::list < stock::list < uint8_t > >& files, stock::text& why );

	stock::text usd_named ( const stock::text& name, const char* fallback );

	stock::text usd_prim ( usd_writing& to, const stock::text& above, const stock::text& name, const char* fallback, const char* type );

	void usd_put ( usd_writing& to, const stock::text& path, const char* name, const usd_value& value );

	void usd_put_number ( usd_writing& to, const stock::text& path, const char* name, double number );

	void usd_put_word ( usd_writing& to, const stock::text& path, const char* name, const stock::text& word );

	void usd_put_items ( usd_writing& to, const stock::text& path, const char* name, const char* const* words, int32_t count );

	stock::text usd_property ( usd_writing& to, const stock::text& prim, const char* type, const char* name, usd_form form );

	stock::text usd_attribute ( usd_writing& to, const stock::text& prim, const char* type, const char* name, const usd_value& value );

	void usd_fixed ( usd_writing& to, const stock::text& prim, const char* type, const char* name, const usd_value& value );

	void usd_link ( usd_writing& to, const stock::text& prim, const char* type, const char* name, const stock::list < stock::text >& targets );

	void usd_link_one ( usd_writing& to, const stock::text& prim, const char* type, const char* name, const stock::text& target );

	void usd_moving ( usd_writing& to, const stock::text& prim, const char* type, const char* name, const stock::list < float >& times, const stock::list < double >& values, int32_t each );

	usd_value usd_numbers ( const double* numbers, int32_t count );

	usd_value usd_words ( const char* const* words, int32_t count );

	bool usd_still ( const double* first, const stock::list < double >& values, int32_t each );

	double usd_time ( float seconds );

	bool usd_rigged ( const usd_writing& to, const shell_group& group );

	void usd_push_matrix ( const stock::matrix4& matrix, stock::list < double >& out );

	void usd_write_plan ( usd_writing& to );

	void usd_write_head ( usd_writing& to );

	void usd_write_steps ( usd_writing& to, const stock::text& prim, int32_t node, const stock::transform& rest );

	void usd_write_nodes ( usd_writing& to );

	void usd_write_fixtures ( usd_writing& to );

	void usd_write_lamp ( usd_writing& to, const model_lamp& lamp, const stock::text& place );

	void usd_write_materials ( usd_writing& to );

	int32_t usd_write_picture ( usd_writing& to, int32_t image );

	stock::text usd_write_reader ( usd_writing& to, const stock::text& material, int32_t image, const char* name, bool colored, const double* scale, const double* bias );

	void usd_rig_sizes ( const model& from, usd_rig& rig );

	void usd_write_rigs ( usd_writing& to );

	void usd_rig_joints ( usd_writing& to, usd_rig& rig );

	void usd_joint_at ( const usd_writing& to, const usd_rig& rig, int32_t slot, const float* time, stock::transform& out );

	void usd_write_motion ( usd_writing& to, usd_rig& rig, bool spare );

	void usd_joint_times ( const usd_writing& to, int32_t node, stock::list < float >& out );

	void usd_node_at ( const usd_writing& to, int32_t node, const float* time, stock::transform& out );

	void usd_times_settle ( stock::list < float >& times );

	void usd_write_groups ( usd_writing& to );

	void usd_write_mesh ( usd_writing& to, const shell_group& group );

	void usd_write_corners ( usd_writing& to, const shell_group& group, const shell& made, const stock::text& place );

	void usd_write_skin ( usd_writing& to, const shell_group& group, const shell& made, const stock::text& place );

	void usd_write_shapes ( usd_writing& to, const shell_group& group, const shell& made, const stock::text& place );

}