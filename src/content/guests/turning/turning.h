#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/transforms/transforms.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "content/guests/casting/casting.h"

#define TURNING_DEEPEST 256
#define TURNING_SLOTS 8
#define TURNING_ORDER_LATE 1000000ll
#define TURNING_FLAT 0.02
#define TURNING_WHOLE_MOST 16000000.0f
#define TURNING_QUARTER 0.70710678118654752
#define TURNING_CUBE 10202
#define TURNING_CYLINDER 10206
#define TURNING_BALL 10207
#define TURNING_CAPSULE 10208
#define TURNING_PLANE 10209
#define TURNING_CARD 10210
#define TURNING_LEAD 95
#define TURNING_EAR 81
#define TURNING_SKIN 137
#define TURNING_BUILT_IN 0xE000000000000000ull

namespace content {

	struct guest_script {

		int32_t file = CENSUS_NONE;
		int32_t uses = 0;
		stock::list < stock::text > values;
		stock::list < stock::text > places;

	};

	struct guest_side {

		stock::text from;
		stock::text to;
		stock::text letters;
		stock::list < uint8_t > bytes;

	};

	struct guest_tally {

		stock::table < stock::text, int32_t > left;
		stock::table < stock::text, int32_t > plainer;
		stock::table < int32_t, int32_t > script_at;
		stock::list < guest_script > scripts;
		stock::list < guest_side > sides;
		int32_t entities = 0;

	};

	struct guest_stand {

		int32_t object = CENSUS_NONE;
		int32_t place = CENSUS_NONE;
		int32_t above = CENSUS_NONE;
		int32_t skin = CENSUS_NONE;
		guest_link machine;
		guest_link puppet;
		int64_t order = 0;
		stock::list < int32_t > others;
		stock::list < int32_t > kids;

	};

	struct guest_skin {

		int32_t file = CENSUS_NONE;
		int32_t led = CENSUS_NONE;
		int32_t under = CENSUS_NONE;
		int32_t next = CENSUS_NONE;
		guest_link machine;
		stock::list < guest_dress > looks;
		stock::list < int32_t > shapes;

	};

	struct guest_turn {

		guest_company& company;
		const guest_cast& cast;
		stock::text prefix;
		stock::text source;
		guest_tally& tally;
		stock::lines_writer& out;
		uint64_t salt = 0;
		int32_t depth = 0;
		int32_t shown_file = CENSUS_NONE;
		int32_t shown_shape = CENSUS_NONE;
		uint64_t shown_key = 0;
		int64_t order = 0;
		stock::group < int64_t > hidden;
		bool flat = false;
		bool shaded = false;
		bool shadeless = false;
		bool mirrored = false;
		stock::list < guest_stand > stands;
		stock::list < guest_skin > skins;
		stock::table < int64_t, int32_t > stand_at;

	};

	bool turning_scene ( guest_company& company, int32_t file, const stock::text& prefix, guest_tally& tally, stock::lines_writer& out, stock::text& why );

	void turning_gather ( guest_turn& turn, stock::list < int32_t >& roots );

	void turning_leads ( guest_turn& turn );

	const guest_part* turning_lead ( const guest_turn& turn, int32_t stand );

	bool turning_lend ( guest_turn& turn, int32_t stand, const guest_link& machine, int32_t depth );

	bool turning_skin ( guest_turn& turn, int32_t stand, const guest_part& part );

	void turning_act ( guest_turn& turn, uint64_t key, int32_t model, const guest_link& machine );

	bool turning_stands ( const guest_turn& turn, int64_t object );

	void turning_sort ( guest_turn& turn, stock::list < int32_t >& list );

	int64_t turning_order ( const guest_turn& turn, const guest_part& place );

	void turning_stand ( guest_turn& turn, int32_t stand, uint64_t above, int32_t order, bool moved );

	bool turning_body ( guest_turn& turn, const guest_stand& stand, uint64_t key );

	void turning_shown ( guest_turn& turn, const guest_stand& stand, uint64_t key, const stock::text& name );

	void turning_still ( guest_turn& turn, uint64_t key, const stock::text& name, const guest_part& part );

	void turning_solid ( guest_turn& turn, uint64_t key, const stock::text& name, int64_t mesh, const guest_part& drawn );

	void turning_mesh ( guest_turn& turn, uint64_t key, const stock::text& name, int32_t file, int64_t mesh, const guest_part& drawn );

	stock::text turning_picked ( guest_turn& turn, int32_t file, const stock::list < int32_t >& shapes, stock::list < stock::text >& worn );

	void turning_dress ( guest_turn& turn, const guest_model& look, int32_t shape, const stock::list < guest_link >& links, stock::list < guest_dress >& out );

	void turning_changed ( guest_turn& turn, const guest_model& look, const guest_part& object, stock::list < guest_dress >& out );

	uint64_t turning_model ( guest_turn& turn, uint64_t key, const stock::text& name, int32_t file, const stock::transform& taken );

	uint64_t turning_model_at ( guest_turn& turn, uint64_t key, uint64_t seed, const stock::text& name, const stock::text& path, const stock::transform& taken );

	uint64_t turning_frame ( guest_turn& turn, uint64_t key, uint64_t seed, const stock::text& outside, const stock::text& inside, const stock::transform& taken );

	void turning_coat ( guest_turn& turn, uint64_t key, const stock::list < guest_dress >& coats, const stock::list < stock::text >& worn );

	void turning_looks ( const guest_turn& turn, const guest_part& part, stock::list < guest_link >& out );

	void turning_solids ( guest_turn& turn, const guest_stand& stand, uint64_t key, const stock::text& name, bool body, bool moved );

	bool turning_is_collider ( const guest_part& part );

	int32_t turning_collider_mesh ( const guest_turn& turn, const guest_stand& stand, const guest_part& part, guest_link& mesh );

	bool turning_collider ( guest_turn& turn, const guest_stand& stand, const guest_part& part, uint64_t key, bool part_of );

	bool turning_collider_model ( guest_turn& turn, int32_t file, const guest_link& mesh, const guest_part& part, uint64_t key, const stock::text& name, bool part_of );

	void turning_collider_ends ( guest_turn& turn, const guest_part& part, uint64_t key, bool part_of );

	void turning_light ( guest_turn& turn, const guest_part& part, uint64_t key );

	void turning_camera ( guest_turn& turn, const guest_part& part, uint64_t key );

	void turning_sound ( guest_turn& turn, const guest_part& part, uint64_t key );

	void turning_script ( guest_turn& turn, const guest_part& part, const stock::text& name );

	guest_link turning_material_link ( const guest_turn& turn, const guest_part& part );

	stock::transform turning_place ( const guest_turn& turn, const guest_part& place );

	void turning_entity ( guest_turn& turn, uint64_t key, const stock::text& name, uint64_t above, int32_t order );

	void turning_transform ( guest_turn& turn, uint64_t key, const stock::transform& at );

	void turning_field ( guest_turn& turn, uint64_t key, const char* field );

	void turning_numbers ( guest_turn& turn, uint64_t key, const char* field, const double* values, int32_t count );

	void turning_value ( stock::writer& to, double value );

	void turning_number ( guest_turn& turn, uint64_t key, const char* field, double value );

	stock::text turning_name ( const char* kind, const char* field );

	void turning_truth ( guest_turn& turn, uint64_t key, const char* field, bool value );

	void turning_words ( guest_turn& turn, uint64_t key, const char* field, const stock::text& value );

	void turning_left ( guest_tally& tally, const stock::text& what );

	void turning_count ( stock::table < stock::text, int32_t >& into, const stock::text& what );

	uint64_t turning_key ( const guest_turn& turn, int64_t id, int32_t salt );

}