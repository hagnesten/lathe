#pragma once

#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/unit/unit.h"

#define PERMISSION_NONE 3

namespace code {

	struct permission_view {

		translation& t;
		int32_t current;
		int32_t part_of;

		permission_view ( translation& of, int32_t record_index );

		~permission_view ( );

	};

	void permission_befriend ( translation& t, int32_t record_index, int32_t scope, int32_t name, int32_t type, bool is_class );

	bool permission_is ( const translation& t, int32_t derived, int32_t base );

	bool permission_befriends_class ( const translation& t, int32_t record_index, int32_t other );

	bool permission_befriends_function ( const translation& t, int32_t record_index, int32_t function_index );

	bool permission_inside ( const translation& t, int32_t record_index );

	bool permission_derived ( const translation& t, int32_t record_index, int32_t object );

	bool permission_allows ( const translation& t, int32_t record_index, uint8_t level, int32_t object );

	bool permission_reaches ( const translation& t, int32_t naming, int32_t holder, uint8_t access, int32_t object, uint8_t& level );

	void permission_refuse ( translation& t, const stock::text& name, int32_t naming, int32_t holder, uint8_t access, int32_t place );

	bool permission_symbol ( translation& t, int32_t symbol_index, int32_t naming, int32_t place );

	void permission_type ( translation& t, const resolved& found );

	void permission_settle ( translation& t, int32_t scope, int32_t name );

	bool permission_function ( translation& t, int32_t function_index, int32_t object_type, bool part, int32_t place );

}