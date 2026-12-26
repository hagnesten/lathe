#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define TYPES_CONST 0x01
#define TYPES_VOLATILE 0x02
#define TYPES_ON_LVALUE 0x04
#define TYPES_ON_TEMPORARY 0x08
#define TYPES_NOEXCEPT 0x10
#define TYPES_VECTOR_CALL 0x20
#define TYPES_ATOMIC 0x40
#define TYPES_FIRST_SLOTS 4096
#define TYPES_MOST 8388608
#define TYPES_LENGTH_OPEN -1
#define TYPES_LENGTH_DEPENDENT -2
#define TYPES_LENGTH_PARAM -3
#define TYPES_LENGTH_COUNTED -1099511627776
#define TYPES_AUTO_EXACT -2
#define TYPES_SHORT_SIGNED 1
#define TYPES_SHORT_UNSIGNED 2

namespace code {

	enum class type_kind : uint8_t {

		NONE,
		VOID,
		BOOL,
		CHAR,
		SCHAR,
		UCHAR,
		WCHAR,
		CHAR8,
		CHAR16,
		CHAR32,
		SHORT,
		USHORT,
		INT,
		UINT,
		LONG,
		ULONG,
		LLONG,
		ULLONG,
		INT128,
		UINT128,
		FLOAT,
		DOUBLE,
		LDOUBLE,
		FLOAT128,
		NULLPTR,
		POINTER,
		MEMBER,
		REFERENCE,
		RVALUE,
		ARRAY,
		FUNCTION,
		RECORD,
		ENUM,
		SIZED,
		VECTOR,
		PARAM,
		TEMPLATE_ID,
		DEPENDENT,
		AUTO

	};

	enum class argument_kind : uint8_t {

		TYPE,
		VALUE,
		PACK,
		VALUE_PARAM,
		TEMPLATE,
		EXPRESSION,
		OBJECT,
		HELD

	};

	struct template_argument {

		argument_kind kind = argument_kind::TYPE;
		int32_t type = 0;
		int64_t value = 0;
		int32_t first = 0;
		int32_t count = 0;
		bool pack = false;
		bool expands = false;
		int32_t injected = -1;
		int32_t named = -1;

	};

	struct type_entry {

		type_kind kind = type_kind::NONE;
		uint8_t qualifiers = 0;
		bool variadic = false;
		bool dependent = false;
		int32_t base = 0;
		int32_t entity = -1;
		int32_t first = 0;
		int32_t count = 0;
		int64_t length = 0;
		uint32_t hash = 0;

	};

	struct type_table {

		stock::list < type_entry > types;
		stock::list < int32_t > lists;
		stock::list < template_argument > arguments;
		stock::list < int32_t > slots;
		int32_t long_size = 4;
		int32_t wide_size = 2;
		int32_t long_real_size = 8;
		bool unsigned_letters = false;

	};

	void types_start ( type_table& table, int32_t long_size, int32_t wide_size, bool unsigned_letters );

	int32_t types_builtin ( type_kind kind );

	int32_t types_size_type ( const type_table& table );

	int32_t types_distance_type ( const type_table& table );

	uint32_t types_hash ( const type_table& table, const type_entry& shape, const int32_t* list, const template_argument* arguments );

	uint32_t types_hash_arguments ( const type_table& table, const template_argument* arguments, int32_t count );

	bool types_same_arguments ( const type_table& table, const template_argument* a, int32_t a_count, const template_argument* b, int32_t b_count );

	int32_t types_intern ( type_table& table, const type_entry& shape, const int32_t* list, const template_argument* arguments );

	void types_grow ( type_table& table );

	int32_t types_store_arguments ( type_table& table, const template_argument* arguments, int32_t count );

	int32_t types_pointer ( type_table& table, int32_t base, int64_t shortened = 0 );

	int32_t types_reference ( type_table& table, int32_t base );

	int32_t types_rvalue ( type_table& table, int32_t base );

	int32_t types_array ( type_table& table, int32_t base, int64_t length );

	int32_t types_member ( type_table& table, int32_t holder, int32_t base );
	int32_t types_function ( type_table& table, int32_t result, const int32_t* parameters, int32_t count, bool variadic, uint8_t qualifiers = 0 );
	int32_t types_function_as ( type_table& table, int32_t function, uint8_t qualifiers );

	int32_t types_function_asking ( type_table& table, int32_t function, int64_t asks );
	int32_t types_throwing ( type_table& table, int32_t type );

	int32_t types_qualified ( type_table& table, int32_t base, uint8_t qualifiers );

	int32_t types_unqualified ( type_table& table, int32_t type );

	int32_t types_record ( type_table& table, int32_t record );

	int32_t types_enum ( type_table& table, int32_t enumeration );

	int32_t types_param ( type_table& table, int32_t index, bool pack );

	int32_t types_template_id ( type_table& table, int32_t template_index, const template_argument* arguments, int32_t count );

	int32_t types_dependent ( type_table& table );

	int32_t types_auto ( type_table& table, int32_t class_template = -1 );

	const type_entry& types_at ( const type_table& table, int32_t type );

	type_kind types_kind ( const type_table& table, int32_t type );

	uint8_t types_qualifiers ( const type_table& table, int32_t type );

	bool types_is_const ( const type_table& table, int32_t type );

	bool types_is_integer ( const type_table& table, int32_t type );

	bool types_is_signed ( const type_table& table, int32_t type );

	bool types_is_floating ( const type_table& table, int32_t type );

	bool types_is_arithmetic ( const type_table& table, int32_t type );

	bool types_is_pointer ( const type_table& table, int32_t type );

	bool types_is_short_pointer ( const type_table& table, int32_t type );

	bool types_is_member ( const type_table& table, int32_t type );

	bool types_is_reference ( const type_table& table, int32_t type );

	bool types_is_record ( const type_table& table, int32_t type );

	bool types_is_scalar ( const type_table& table, int32_t type );

	bool types_is_dependent ( const type_table& table, int32_t type );

	int32_t types_referred ( const type_table& table, int32_t type );

	int32_t types_rank ( type_kind kind );

	int32_t types_builtin_size ( const type_table& table, int32_t type );

}