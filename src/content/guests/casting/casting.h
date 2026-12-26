#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "content/guests/census/census.h"
#include "content/guests/sheets/sheets.h"
#include "models/model/model.h"

#define CASTING_DEEPEST 32
#define CASTING_PARTS_MOST 2000000
#define CASTING_MASK 0x7FFFFFFFFFFFFFFFll
#define CASTING_OBJECT 1
#define CASTING_PLACE 4
#define CASTING_RECTANGLE 224
#define CASTING_INSTANCE 1001
#define CASTING_COATS "m_Materials.Array.data["
#define CASTING_COAT_FILE 2100000
#define CASTING_TOP "//RootNode"
#define CASTING_KIND_STEP 100000
#define CASTING_KINDS 1000
#define CASTING_DRAWN 23
#define CASTING_SKINNED 137
#define CASTING_MESH 43
#define CASTING_MACHINE "m_Controller"

namespace content {

	struct guest_link {

		int64_t file = 0;
		guest_id id;

		bool operator == ( const guest_link& other ) const = default;

	};

	struct guest_change {

		stock::text path;
		stock::text value;
		guest_link link;
		int64_t target = 0;

	};

	struct guest_part {

		int64_t id = 0;
		int64_t mask = 0;
		int64_t owner = 0;
		int64_t father = 0;
		const sheet* from = nullptr;
		int32_t node = SHEETS_NONE;
		int32_t type = 0;
		int32_t model = CENSUS_NONE;
		bool gone = false;
		stock::list < guest_change > changes;

	};

	struct guest_cast {

		stock::list < guest_part > parts;
		stock::table < int64_t, int32_t > known;
		stock::table < int64_t, int64_t > same;
		stock::text wrong;
		int64_t root = 0;
		bool ready = false;
		bool busy = false;

	};

	struct guest_dress {

		stock::text name;
		guest_link link;

	};

	struct guest_shape {

		stock::text name;
		stock::transform place;
		stock::list < stock::text > looks;
		stock::list < int64_t > ids;
		stock::list < int64_t > drawn;

	};

	struct guest_model {

		stock::list < guest_shape > shapes;
		stock::list < stock::text > looks;
		stock::list < guest_dress > coats;
		stock::text file;
		bool fine = false;
		bool single = false;
		stock::transform root;

	};

	struct guest_stamp {

		stock::text name;
		int64_t id = 0;
		int32_t from [ 2 ] = { };
		int32_t size [ 2 ] = { };
		double pivot [ 2 ] = { 0.5, 0.5 };
		double border [ 4 ] = { };
		stock::list < stock::vector2 > shape;

	};

	struct guest_plate {

		int32_t width = 0;
		int32_t height = 0;
		double pixels = 100.0;
		bool fine = false;
		bool smooth = true;
		guest_stamp whole;
		stock::list < guest_stamp > stamps;

	};

	struct guest_act {

		int32_t model = CENSUS_NONE;
		int32_t machine = CENSUS_NONE;

		bool operator == ( const guest_act& other ) const = default;

	};

	struct guest_mold {

		int32_t file = CENSUS_NONE;
		stock::text to;
		stock::list < uint8_t > bytes;

	};

	struct guest_company {

		guest_census census;
		stock::list < guest_act > acts;
		stock::group < int32_t > puppets;
		stock::group < int32_t > lands;
		stock::list < guest_mold > molds;
		stock::table < int32_t, int32_t > cast_at;
		stock::table < stock::text, int32_t > sheet_at;
		stock::table < int32_t, guest_model > models;
		stock::table < int32_t, guest_plate > plates;
		stock::list < guest_cast* > casts;
		stock::list < sheet* > sheets;

		~guest_company ( );

	};

	uint64_t hash_of ( const guest_link& link );

	const guest_cast& casting_of ( guest_company& company, int32_t file, int32_t depth );

	bool casting_sheet ( guest_company& company, const guest_file& file, sheet*& out, stock::text& why );

	void casting_fill ( guest_company& company, const sheet& from, guest_cast& out, int32_t depth );

	void casting_model ( guest_company& company, int32_t file, guest_cast& out );

	const guest_model& casting_model_look ( guest_company& company, int32_t file );

	bool casting_marks ( const stock::text& path, sheet& out );

	void casting_model_shapes ( const models::model& from, guest_model& out );

	int64_t casting_hash ( const char* kind, const stock::text& name, int32_t before );

	void casting_shape_drawn ( const models::model& from, int32_t node, guest_shape& out );

	void casting_model_marks ( const guest_census& census, const guest_file& file, guest_model& out );

	void casting_shape_named ( const stock::text& name, int64_t id, guest_model& out );

	void casting_model_coats ( const sheet& held, int32_t top, guest_model& out );

	void casting_model_search ( const guest_census& census, const guest_file& file, guest_model& out );

	int32_t casting_shape ( const guest_model& in, int64_t id );

	int32_t casting_shape_of ( const guest_model& in, int64_t drawn );

	void casting_dress ( stock::list < guest_dress >& to, const stock::text& name, const guest_link& link );

	void casting_instance ( guest_company& company, const sheet& from, const sheet_page& page, guest_cast& out, int32_t depth );

	void casting_changes ( const sheet& from, int32_t list, int64_t instance, bool model, guest_cast& out );

	void casting_drop ( const sheet& from, int32_t list, int64_t instance, guest_cast& out );

	void casting_drop_under ( guest_cast& out );

	guest_link casting_link ( const sheet& from, int32_t node );

	int64_t casting_masked ( int64_t id, int64_t mask );

	int64_t casting_same ( const guest_cast& in, int64_t id );

	guest_part* casting_part ( guest_cast& in, int64_t id );

	const guest_part* casting_part ( const guest_cast& in, int64_t id );

	const guest_change* casting_change ( const guest_part& part, const char* first, const char* second );

	double casting_real ( const guest_part& part, const char* first, const char* second, double otherwise );

	int64_t casting_whole ( const guest_part& part, const char* first, const char* second, int64_t otherwise );

	stock::text casting_text ( const guest_part& part, const char* first );

	bool casting_bytes ( const sheet& held, int32_t node, stock::list < uint8_t >& out );

	guest_link casting_points ( const guest_cast& in, const guest_part& part, const char* first );

}