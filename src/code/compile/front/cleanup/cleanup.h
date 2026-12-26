#pragma once

#include "code/compile/front/unit/unit.h"

#define CLEANUP_LOOP_ELEMENTS 8

namespace code {

	bool cleanup_needed ( translation& t, int32_t type );

	int32_t cleanup_destructor ( translation& t, int32_t record_index );

	void cleanup_destroy ( translation& t, int32_t address, int32_t type, int32_t place );

	void cleanup_destroy_part ( translation& t, int32_t address, int32_t type, int32_t place );

	void cleanup_destroy_as ( translation& t, int32_t address, int32_t type, bool part, int32_t place );

	void cleanup_fields ( translation& t, int32_t address, int32_t record_index, int32_t place );

	bool cleanup_careful ( translation& t, int32_t type );

	void cleanup_next ( translation& t, int32_t mark );

	void cleanup_hold_vbases ( translation& t, int32_t address, int32_t record_index );

	void cleanup_vbases ( translation& t, int32_t address, int32_t record_index, int32_t mark, int32_t place );

	void cleanup_push ( translation& t, int32_t address, int32_t type );

	void cleanup_push_part ( translation& t, int32_t address, int32_t type );

	bool cleanup_holds ( const translation& t );

	void cleanup_hold ( translation& t, int32_t address, int32_t type, bool part, int32_t flag );

	void cleanup_hold_elements ( translation& t, int32_t address, int32_t element, int32_t counter );

	void cleanup_hold_guard ( translation& t, int32_t guard );

	void cleanup_let_go ( translation& t, int32_t depth );

	void cleanup_temporary ( translation& t, int32_t address, int32_t type );

	void cleanup_extend ( translation& t, int32_t mark );

	bool cleanup_release ( translation& t, int32_t address );

	void cleanup_keep ( translation& t, int32_t address, int32_t type );

	int32_t cleanup_mark ( const translation& t );

	void cleanup_run ( translation& t, const cleanup_entry& one, int32_t landing, int32_t place );

	void cleanup_flush ( translation& t, int32_t mark, int32_t place );

	int32_t cleanup_depth ( const translation& t );

	void cleanup_unwind ( translation& t, int32_t depth, int32_t place );

	void cleanup_unwind_list ( translation& t, const stock::list < cleanup_entry >& live, int32_t keep, int32_t skip, int32_t place );

	void cleanup_lift_stack ( translation& t, const stock::list < cleanup_entry >& live, int32_t left );

	void cleanup_leave_scope ( translation& t, int32_t scope, bool pop, int32_t place );

}