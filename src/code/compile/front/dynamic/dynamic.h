#pragma once

#include "code/compile/front/unit/unit.h"

#define DYNAMIC_DEFAULT_ALIGN 16
#define DYNAMIC_COOKIE 8
#define DYNAMIC_DELETE_MEMORY 1
#define DYNAMIC_DELETE_ARRAY 2

namespace code {

	bool dynamic_is_allocation ( translation& t, int32_t name );

	int32_t dynamic_name ( translation& t, bool allocating, bool array );

	void dynamic_implicit ( translation& t );

	void dynamic_declare ( translation& t, const char* name, int32_t result, const int32_t* parameters, int32_t count, uint32_t flags );

	int32_t dynamic_lookup ( translation& t, int32_t record_index, int32_t name, bool global );

	int32_t dynamic_align_type ( translation& t );

	operand dynamic_value ( int32_t type, int32_t value );

	int32_t dynamic_record ( translation& t, int32_t type );

	bool dynamic_counts_array ( translation& t, int32_t type );

	int64_t dynamic_cookie ( translation& t, int32_t type );

	bool dynamic_abstract ( const translation& t, int32_t record_index );

	int32_t dynamic_new_type ( translation& t, operand& count, bool& counted );

	operand dynamic_new ( translation& t, bool global, int32_t place );

	int32_t dynamic_allocate ( translation& t, int32_t found, int32_t size, int32_t align, stock::list < operand >& placement, int32_t& chosen, int32_t place );

	ir_memory dynamic_memory ( translation& t, int32_t function_index );

	bool dynamic_reserved_placement ( translation& t, int32_t function_index );

	void dynamic_initialize ( translation& t, int32_t object, int32_t type, int32_t place );

	void dynamic_initialize_array ( translation& t, int32_t object, int32_t element, const operand& count, int32_t count_value, int32_t place );

	void dynamic_each ( translation& t, int32_t object, int32_t element, int32_t count, int64_t first, bool value, int32_t place );

	void dynamic_hold_memory ( translation& t, int32_t allocator, const memory_release& given, const stock::list < operand >& placement );

	void dynamic_give_back ( translation& t, const memory_release given, int32_t place );

	void dynamic_destroy_each ( translation& t, int32_t object, int32_t element, int32_t count, int32_t place );

	operand dynamic_delete ( translation& t, bool global, int32_t place );

	int32_t dynamic_usual ( translation& t, int32_t found, bool sized, int32_t align_type );

	void dynamic_hold_release ( translation& t, int32_t type, const memory_release& given );

	int32_t dynamic_destroying ( translation& t, int32_t record_index );

	void dynamic_destroy_itself ( translation& t, int32_t record_index, int32_t address, int32_t place );

	int32_t dynamic_trap ( translation& t );

	void dynamic_release ( translation& t, int32_t record_index, bool array, bool global, int32_t pointer, int32_t size, int32_t align, int32_t place );

	void dynamic_release_from ( translation& t, int32_t record_index, bool array, bool global, int32_t pointer, int32_t size, int32_t align, bool soft, int32_t place );

	int32_t dynamic_destructor_slot ( translation& t, int32_t record_index, int32_t& table );

	int32_t dynamic_destructor_base ( translation& t, int32_t record_index );

	int32_t dynamic_call_deleting ( translation& t, int32_t address, int32_t record_index, int32_t table, int32_t slot, int32_t flags );

	int32_t dynamic_deleting ( translation& t, int32_t record_index );

	int32_t dynamic_secondary_vtable ( translation& t, int32_t record_index, int32_t k );

	int32_t dynamic_entry_symbol ( translation& t, int32_t entry, int64_t adjust, const hidden_reach& hidden );

	int32_t dynamic_thunk ( translation& t, int32_t entry, int64_t adjust, const hidden_reach& hidden );

	int32_t dynamic_thunk_add ( translation& t, int32_t target, const stock::writer& name, const stock::writer& shown, function_made made, int64_t adjust );

	void dynamic_forward ( translation& t, int32_t function_index );

	void dynamic_free_if ( translation& t, int32_t flags, int32_t record_index, bool array, int32_t pointer, int32_t size, int32_t align, int32_t place );

	void dynamic_emit_deleting ( translation& t, int32_t function_index );

}