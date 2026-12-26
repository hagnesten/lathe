#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/reader/reader.h"

#define SCOPES_REALS 7

namespace code {

	struct scope_real {

		const char* name = "";
		type_kind kind = type_kind::NONE;
		bool only_c = false;

	};

	bool scopes_real_named ( const translation& t, int32_t name );

	void scopes_start ( translation& t );

	int32_t scopes_rest_list ( translation& t );

	int32_t scopes_add ( translation& t, scope_kind kind, int32_t parent, int32_t name, int32_t entity );

	uint64_t scopes_key ( int32_t scope, int32_t name );

	int32_t scopes_declare ( translation& t, int32_t scope, int32_t name, symbol_kind kind );

	int32_t scopes_head ( const translation& t, int32_t scope, int32_t name );

	int32_t scopes_visible ( const translation& t, int32_t symbol );

	int32_t scopes_tag_here ( const translation& t, int32_t scope, int32_t name );

	int32_t scopes_tag ( const translation& t, int32_t from, int32_t name );

	int32_t scopes_template_home ( const translation& t, int32_t template_index );

	int32_t scopes_find_here ( const translation& t, int32_t scope, int32_t name );

	int32_t scopes_find_used ( const translation& t, int32_t scope, int32_t name, int32_t depth );

	int32_t scopes_find_plain ( const translation& t, int32_t scope, int32_t name );

	int32_t scopes_find ( const translation& t, int32_t from, int32_t name );

	int32_t scopes_find_holder ( const translation& t, int32_t from, int32_t name );

	int32_t scopes_enclosing_namespace ( const translation& t, int32_t scope );


	int32_t scopes_record_of ( const translation& t, int32_t scope );

	int32_t scopes_function_of ( const translation& t, int32_t scope );

	void scopes_write_name ( const translation& t, int32_t scope, stock::writer& out );

	uint8_t scopes_object_qualifiers ( uint32_t flags );
	void scopes_write_type ( const translation& t, int32_t type, stock::writer& out );

	void scopes_write_template ( const translation& t, int32_t template_index, stock::writer& out );

	void scopes_write_arguments ( const translation& t, const template_argument* arguments, int32_t count, stock::writer& out );

	stock::text scopes_type_text ( const translation& t, int32_t type );

	int64_t scopes_size ( translation& t, int32_t type );

	int32_t scopes_align ( translation& t, int32_t type );

	bool scopes_complete ( translation& t, int32_t type, int32_t place );

	int32_t scopes_align_as ( translation& t, int32_t type, int32_t alias, int32_t align );

	int32_t scopes_field_align ( translation& t, const field& one );

	int32_t scopes_placed_align ( record& holder, int32_t natural, int32_t required );

	bool scopes_holds_offsets ( const translation& t, int32_t record_index );
	void scopes_layout ( translation& t, int32_t record_index, const attribute_set& marks );

	stock::list < int32_t > scopes_own_methods ( const translation& t, int32_t record_index );

	bool scopes_virtuals ( translation& t, int32_t record_index );

	int32_t scopes_first_named ( const translation& t, int32_t scope, int32_t name );

	void scopes_primary_slots ( translation& t, int32_t record_index );

	void scopes_check_override ( translation& t, int32_t function_index, int32_t overridden );

	int32_t scopes_overridden ( const translation& t, int32_t record_index, int32_t function_index );

	int32_t scopes_table_end ( const record& holder, int32_t k );

	void scopes_add_table ( translation& t, int32_t record_index, int64_t offset, int32_t vbase, int32_t holder, const stock::list < int32_t >& slots, const stock::list < int64_t >& adjusts, int32_t first, int32_t end );

	void scopes_secondary_tables ( translation& t, int32_t record_index );

	void scopes_inherit_overrider ( translation& t, int32_t record_index, int32_t k, int32_t e );

	int64_t scopes_copy_size ( translation& t, int32_t type );

	bool scopes_empty ( const translation& t, int32_t record_index );

	bool scopes_base_offset ( const translation& t, int32_t derived, int32_t base, int64_t& offset );

	bool scopes_base_path ( const translation& t, int32_t derived, int32_t base, int32_t& vbase, int64_t& offset );

	bool scopes_templated ( const translation& t, int32_t record_index );

	bool scopes_is_base ( const translation& t, int32_t derived, int32_t base );

	bool scopes_complete_offset ( const translation& t, int32_t record_index, int32_t inner, int64_t& offset );

	int32_t scopes_field_deep ( const translation& t, int32_t record_index, int32_t name );

	int32_t scopes_field ( const translation& t, int32_t record_index, int32_t name );

	bool scopes_trivial_return ( const translation& t, int32_t type );

	bool scopes_open_return ( const translation& t, int32_t type );

	bool scopes_fixed ( const translation& t, int32_t type );

	int32_t scopes_fixed_field ( const translation& t, int32_t type );

	bool scopes_plain ( const translation& t, int32_t type );

}