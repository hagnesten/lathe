#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/reader/reader.h"

namespace code {

	struct declarator {

		int32_t name = -1;
		int32_t scope = -1;
		int32_t type = 0;
		int32_t place = 0;
		int32_t parameters_first = -1;
		stock::list < int32_t > parameter_names;
		stock::list < int32_t > parameter_types;
		stock::list < int32_t > spelled_types;
		stock::list < int32_t > defaults_first;
		stock::list < int32_t > defaults_end;
		uint32_t object_flags = 0;
		uint32_t virtual_flags = 0;
		bool no_throw = false;
		bool vector_call = false;
		int32_t noexcept_first = -1;
		uint32_t special = 0;
		int32_t inits_first = -1;
		int32_t inits_end = -1;
		bool tried = false;
		bool deleted = false;
		bool defaulted = false;
		bool closure = false;
		bool is_consteval = false;
		bool changes = false;
		bool is_static = false;
		bool has_body = false;
		bool pack_parameter = false;
		stock::list < parameter_pack > packs;
		int32_t deduced_pack = -1;
		token_span needs;
		int32_t template_index = -1;
		bool has_arguments = false;
		stock::list < template_argument > arguments;
		int32_t structured = -1;
		attribute_set marks;
		stock::text label;

	};

	int32_t declarations_member_star ( const translation& t, int32_t from );
	uint8_t declarations_pointer_qualifiers ( translation& t, int64_t& shortened );
	uint8_t declarations_function_qualifiers ( translation& t, const declarator& named );
	int64_t declarations_throws_when ( translation& t, const declarator& named );

	int32_t declarations_full_type ( translation& t, const declarator& named );
	void declarations_check_compound ( translation& t, type_kind made, int32_t of, int32_t place );
	bool declarations_declarator ( translation& t, int32_t base, declarator& out, bool abstract );

	int32_t declarations_parameter_type ( translation& t, int32_t type );

	int32_t declarations_take_parameter ( translation& t, int32_t type, declarator& out );

	int32_t declarations_pack_dots ( const translation& t, int32_t from, int32_t end );

	bool declarations_pack_parameter ( translation& t, declarator& out, stock::list < int32_t >& types );

	void declarations_parameters ( translation& t, declarator& out, stock::list < int32_t >& types, bool& variadic );

	int32_t declarations_parameter_scope ( translation& t, int32_t parameters_first );

	int32_t declarations_show_parameters ( translation& t, const declarator& named );

	bool declarations_in_pack ( const stock::list < parameter_pack >& packs, int32_t parameter );

	void declarations_show_packs ( translation& t, int32_t scope, const stock::list < parameter_pack >& packs, int32_t first );

	void declarations_needs ( translation& t, declarator& out );

	bool declarations_label ( translation& t, declarator& out );

	void declarations_after_parameters ( translation& t, declarator& out );

	int32_t declarations_inside ( translation& t, int32_t scope );

	void declarations_suffixes ( translation& t, int32_t& type, declarator& out, int32_t depth );

	int32_t declarations_type_id ( translation& t );

	int32_t declarations_try_type ( translation& t );

	bool declarations_starts_parameter ( translation& t );

	bool declarations_are_values ( translation& t, bool outside );

	bool declarations_are_parameters ( translation& t );

}