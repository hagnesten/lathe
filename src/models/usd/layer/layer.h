#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"

#define USD_NUMBERS_MOST 268435456
#define USD_SPECS_MOST 4194304
#define USD_FIELDS_MOST 8388608
#define USD_PATH_MOST 4096
#define USD_NEST_MOST 32
#define USD_ITEMS 6

namespace models {

	enum class usd_type : uint8_t {

		NONE = 0,
		BOOL = 1,
		UCHAR = 2,
		INT = 3,
		UINT = 4,
		INT64 = 5,
		UINT64 = 6,
		HALF = 7,
		FLOAT = 8,
		DOUBLE = 9,
		STRING = 10,
		TOKEN = 11,
		ASSET = 12,
		MATRIX2 = 13,
		MATRIX3 = 14,
		MATRIX4 = 15,
		QUATERNION_DOUBLE = 16,
		QUATERNION_FLOAT = 17,
		QUATERNION_HALF = 18,
		DOUBLE2 = 19,
		INT4 = 30,
		DICTIONARY = 31,
		TOKEN_LIST = 32,
		STRING_LIST = 33,
		PATH_LIST = 34,
		REFERENCE_LIST = 35,
		INT_LIST = 36,
		UINT64_LIST = 39,
		PATHS = 40,
		TOKENS = 41,
		SPECIFIER = 42,
		PERMISSION = 43,
		VARIABILITY = 44,
		SELECTIONS = 45,
		TIMES = 46,
		PAYLOAD = 47,
		DOUBLES = 48,
		OFFSETS = 49,
		STRINGS = 50,
		BLOCK = 51,
		VALUE = 52,
		PAYLOAD_LIST = 55,
		TIMECODE = 56

	};

	enum class usd_form : uint8_t {

		NONE = 0,
		ATTRIBUTE = 1,
		PRIM = 6,
		LAYER = 7,
		RELATION = 8,
		VARIANT = 10,
		VARIANT_SET = 11

	};

	enum class usd_items : uint8_t {

		WHOLE,
		ADDED,
		FRONT,
		BACK,
		GONE,
		ORDER

	};

	struct usd_shape {

		usd_type base = usd_type::NONE;
		int32_t width = 1;
		int32_t bytes = 0;

	};

	struct usd_value {

		usd_type type = usd_type::NONE;
		bool array = false;
		bool blocked = false;
		int32_t width = 1;
		stock::list < double > numbers;
		stock::list < stock::text > words;

	};

	struct usd_item {

		stock::text path;
		stock::text asset;
		double offset = 0.0;
		double scale = 1.0;

	};

	struct usd_listing {

		bool whole = false;
		stock::list < usd_item > items [ USD_ITEMS ];

	};

	struct usd_field {

		int32_t name = -1;
		uint64_t packed = 0;
		int32_t held = -1;

	};

	struct usd_spec {

		usd_form form = usd_form::NONE;
		stock::list < usd_field > fields;
		stock::list < stock::text > children;
		stock::list < stock::text > properties;

	};

	struct usd_held {

		usd_value value;
		stock::list < double > times;
		stock::list < int32_t > samples;
		int32_t listing = -1;

	};

	struct usd_layer {

		stock::text place;
		stock::list < uint8_t > bytes;
		stock::list < stock::text > tokens;
		stock::table < stock::text, int32_t > words;
		stock::list < int32_t > strings;
		stock::list < stock::text > paths;
		stock::list < usd_held > held;
		stock::list < usd_listing > listings;
		stock::list < usd_spec > specs;
		stock::table < stock::text, int32_t > places;
		int32_t version = 0;

	};

	usd_shape usd_shape_of ( usd_type type );

	bool usd_type_named ( const stock::text& name, usd_type& type, bool& array );

	const usd_spec* usd_spec_at ( const usd_layer& layer, const stock::text& path );

	usd_spec* usd_spec_make ( usd_layer& layer, const stock::text& path, usd_form form );

	int32_t usd_token ( usd_layer& layer, const stock::text& word );

	const usd_field* usd_field_of ( const usd_layer& layer, const usd_spec& spec, const char* name );

	stock::text usd_child ( const stock::text& path, const stock::text& name );

	bool usd_value_of ( const usd_layer& layer, const usd_field& field, usd_value& out );

	bool usd_times_of ( const usd_layer& layer, const usd_field& field, stock::list < double >& times, stock::list < usd_field >& samples );

	bool usd_listing_of ( const usd_layer& layer, const usd_field& field, usd_listing& out );

	void usd_listing_apply ( const usd_listing& change, stock::list < usd_item >& items );

	bool usd_same ( const usd_item& a, const usd_item& b );

	int32_t usd_item_at ( const stock::list < usd_item >& items, const usd_item& one );

	stock::text usd_word ( const usd_layer& layer, const usd_spec& spec, const char* name );

}