#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "stock/math/transforms/transforms.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/shelf/shelf.h"

#define STANCES_MOST 256
#define STANCES_SET_MOST 64
#define STANCES_FILE_MOST 4194304
#define STANCES_SAME 0.00005f
#define STANCES_UNIT 0.00001f

namespace animation {

	enum class stance_way : uint8_t {

		ADD,
		HOLD

	};

	struct stance_joint {

		stock::text joint;
		stock::transform by;
		int32_t at = -1;

	};

	struct stance_morph {

		stock::text morph;
		float weight = 0.0f;
		int32_t at = -1;

	};

	struct stance {

		stock::text name;
		uint32_t key = 0;
		stance_way way = stance_way::ADD;
		stock::list < stance_joint > joints;
		stock::list < stance_morph > morphs;

	};

	struct stance_set {

		stock::list < stance > stances;

	};

	struct shelf_stances {

		stock::text path;
		stock::text full;
		const shelf_model* model = nullptr;
		uint64_t stamp = 0;
		bool failed = false;
		stock::text problem;
		stance_set made;

	};

	const char* stances_way_name ( stance_way way );

	bool stances_way_find ( const char* name, stance_way& out );

	bool stances_read ( const char* letters, int32_t size, stance_set& out, stock::text& why );

	bool stances_read_one ( const stock::json_document& json, int32_t node, stance_set& into, stock::text& why );

	bool stances_read_joint ( const stock::json_document& json, int32_t node, stance& into );

	bool stances_read_morph ( const stock::json_document& json, int32_t node, stance& into );

	bool stances_numbers ( const stock::json_document& json, int32_t node, int32_t count, float* out );

	bool stances_name_fine ( const stance_set& in, const char* name, stock::text& why );

	void stances_write ( const stance_set& from, stock::text& out );

	void stances_write_numbers ( stock::json_writer& to, const char* name, const float* values, int32_t count );

	int32_t stances_find ( const stance_set& in, const char* name );

	int32_t stances_joint_find ( const stance& in, const char* joint );

	int32_t stances_morph_find ( const stance& in, const char* morph );

	bool stances_still ( const stock::transform& by );

	bool stances_bind ( stance_set& in, const skeleton& bones, stock::text& why );

	stock::transform stances_added ( const stock::transform& to, const stock::transform& by, float amount );

	void stances_lay ( const stance& one, const skeleton& bones, float amount, pose& posed );

	void stances_take ( const skeleton& bones, const pose& from, const pose& rest, const stock::list < stock::text >& joints, stance& out );

	const shelf_stances* shelf_stances_find ( const shelf_model* model, const char* path );

}