#pragma once

#include "code/compile/front/unit/unit.h"

#define DECLARATIONS_NAMELESS "(nameless)"
#define DECLARATIONS_CONSTRUCTOR "(constructor)"
#define DECLARATIONS_DESTRUCTOR "(destructor)"

namespace code {

	struct specifiers {

		int32_t type = 0;
		uint8_t qualifiers = 0;
		uint8_t attributes = 0;
		bool is_typedef = false;
		bool is_inline = false;
		bool is_constexpr = false;
		bool is_static = false;
		bool is_extern = false;
		bool is_extern_c = false;
		bool is_friend = false;
		bool is_virtual = false;
		bool is_member = false;
		bool is_thread_local = false;
		bool defined_type = false;
		int32_t place = 0;

	};

	struct declarator {

		int32_t name = -1;
		int32_t scope = -1;
		int32_t type = 0;
		int32_t place = 0;
		int32_t parameters_first = -1;
		stock::list < int32_t > parameter_names;
		stock::list < int32_t > defaults_first;
		stock::list < int32_t > defaults_end;
		bool member_const = false;
		bool no_throw = false;
		bool deleted = false;
		bool defaulted = false;
		bool has_body = false;
		bool pack_parameter = false;
		int32_t pack_first = -1;
		int32_t pack_count = 0;
		int32_t pack_name = -1;
		int32_t requires_first = -1;
		int32_t requires_end = -1;
		int32_t template_index = -1;
		bool has_arguments = false;
		stock::list < template_argument > arguments;
		int32_t structured = -1;

	};

	void declarations_unit ( translation& t );

	void declarations_one ( translation& t, bool member );

	bool declarations_specifiers ( translation& t, specifiers& out );

	bool declarations_declarator ( translation& t, int32_t base, declarator& out, bool abstract );

	int32_t declarations_parameter_type ( translation& t, int32_t type );

	bool declarations_pack_parameter ( translation& t, declarator& out, stock::list < int32_t >& types );

	void declarations_parameters ( translation& t, declarator& out, stock::list < int32_t >& types, bool& variadic );

	void declarations_suffixes ( translation& t, int32_t& type, declarator& out, int32_t depth );

	int32_t declarations_type_id ( translation& t );

	bool declarations_starts_type ( translation& t );

	int32_t declarations_record ( translation& t, specifiers& given );

	void declarations_record_body ( translation& t, int32_t record_index );

	bool declarations_bases ( translation& t, int32_t record_index );

	void declarations_member ( translation& t, int32_t record_index );

	int32_t declarations_special ( translation& t, int32_t record_index, int32_t qualified_scope, bool destructor, int32_t start );

	int32_t declarations_special_owner ( translation& t, bool& destructor, int32_t& name_at );

	bool declarations_is_conversion ( const translation& t, int32_t at );

	int32_t declarations_conversion_type ( translation& t );

	int32_t declarations_conversion_name ( translation& t, int32_t type );

	int32_t declarations_conversion ( translation& t, int32_t record_index, int32_t qualified_scope, int32_t start );

	void declarations_skip_initializers ( translation& t );

	int32_t declarations_enum ( translation& t, specifiers& given );

	void declarations_namespace ( translation& t );

	void declarations_using ( translation& t );

	void declarations_static_assert ( translation& t );

	void declarations_linkage ( translation& t );

	int32_t declarations_function ( translation& t, const specifiers& given, declarator& named, int32_t record_index );

	int32_t declarations_constant_type ( translation& t, int32_t type );

	int32_t declarations_deduce ( translation& t, int32_t declared, bool constant );

	void declarations_global ( translation& t, const specifiers& given, declarator& named );

	void declarations_field ( translation& t, const specifiers& given, declarator& named, int32_t record_index );

	int32_t declarations_find_function ( translation& t, int32_t scope, int32_t name, int32_t type, bool member_const );

	void declarations_skip_body ( translation& t, int32_t& first, int32_t& end );

	int32_t declarations_lambda_record ( translation& t );

}