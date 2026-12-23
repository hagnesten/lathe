#pragma once

#include "code/compile/front/possible/possible.h"
#include "code/compile/front/unit/unit.h"

#define TRAITS_COUNT 61

namespace code {

	enum class trait_kind : uint8_t {

		CONSTRUCTIBLE,
		ASSIGNABLE,
		DESTRUCTIBLE,
		CONVERTIBLE,
		BASE_OF,
		ADDRESS_BASE_OF,
		LAYOUT,
		SAME,
		ENUM,
		SCOPED_ENUM,
		CLASS,
		UNION,
		EMPTY,
		FINAL,
		AGGREGATE,
		POLYMORPHIC,
		ABSTRACT,
		VIRTUAL_DESTRUCTOR,
		STANDARD_LAYOUT,
		COPYABLE,
		TRIVIAL,
		PLAIN,
		LITERAL,
		UNIQUE_BYTES,
		VOID,
		INTEGRAL,
		FLOATING,
		ARITHMETIC,
		NULL_POINTER,
		FUNDAMENTAL,
		COMPOUND,
		SCALAR,
		OBJECT,
		POINTER,
		MEMBER_POINTER,
		MEMBER_OBJECT,
		MEMBER_FUNCTION,
		LVALUE_REFERENCE,
		RVALUE_REFERENCE,
		REFERENCE,
		ARRAY,
		SIZED_ARRAY,
		UNSIZED_ARRAY,
		FUNCTION,
		CONST,
		VOLATILE,
		SIGNED,
		UNSIGNED

	};

	enum class trait_degree : uint8_t {

		PLAIN,
		NOTHROW,
		TRIVIAL

	};

	struct trait {

		const char* name = "";
		trait_kind kind = trait_kind::SAME;
		trait_degree degree = trait_degree::PLAIN;

	};

	extern const trait traits_known [ TRAITS_COUNT ];

	const trait* traits_named ( int32_t name );

	bool traits_read_type ( translation& t, int32_t );

	operand traits_ask ( translation& t, const trait& asked );

	bool traits_pair ( translation& t, const trait& asked, const int32_t* types, int32_t count, int32_t place );

	bool traits_degree ( const possible_answer& found, trait_degree degree );

	bool traits_class ( translation& t, trait_kind kind, int32_t type, int32_t place );

	bool traits_virtual_destructor ( translation& t, int32_t record_index );

	bool traits_copyable ( translation& t, int32_t type, int32_t place );

	bool traits_category ( const translation& t, trait_kind kind, int32_t type );

	void traits_fields ( const translation& t, int32_t record_index, stock::list < int32_t >& out );

	int32_t traits_field_holders ( const translation& t, int32_t record_index );

	bool traits_same_layout ( translation& t, int32_t a, int32_t b );

	bool traits_standard_layout ( translation& t, int32_t type );

	bool traits_unique_bytes ( translation& t, int32_t type );

	bool traits_aggregate ( const translation& t, int32_t record_index );

	bool traits_literal ( translation& t, int32_t type );

}