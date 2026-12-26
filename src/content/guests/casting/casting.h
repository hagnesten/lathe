#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "content/guests/census/census.h"
#include "content/guests/sheets/sheets.h"

#define CASTING_DEEPEST 32
#define CASTING_PARTS_MOST 2000000
#define CASTING_MASK 0x7FFFFFFFFFFFFFFFll
#define CASTING_OBJECT 1
#define CASTING_PLACE 4
#define CASTING_RECTANGLE 224
#define CASTING_INSTANCE 1001
#define CASTING_COATS "m_Materials.Array.data["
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

	struct guest_model {

		int32_t meshes = 0;
		int32_t looks = 0;
		stock::list < guest_link > coats;
		bool fine = false;
		bool single = false;
		stock::transform root;
		stock::transform mesh;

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

	struct guest_company {

		guest_census census;
		stock::list < guest_act > acts;
		stock::group < int32_t > puppets;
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

	void casting_model_coats ( const stock::text& path, stock::list < guest_link >& out );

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

	guest_link casting_points ( const guest_cast& in, const guest_part& part, const char* first );

}