#include "code/compile/front/types/types.h"

void code::types_start ( type_table& table, int32_t long_size, int32_t wide_size, bool unsigned_letters ) {

	table.long_size = long_size;
	table.wide_size = wide_size;
	table.unsigned_letters = unsigned_letters;
	table.types.clear ( );
	table.lists.clear ( );
	table.arguments.clear ( );
	table.slots.clear ( );
	table.slots.fill ( TYPES_FIRST_SLOTS, -1 );

	for ( int32_t kind = 0; kind <= static_cast < int32_t > ( type_kind::NULLPTR ); kind++ ) {

		type_entry shape;

		shape.kind = static_cast < type_kind > ( kind );
		types_intern ( table, shape, nullptr, nullptr );

	}

}

int32_t code::types_builtin ( type_kind kind ) {

	return static_cast < int32_t > ( kind );

}

int32_t code::types_size_type ( const type_table& table ) {

	return types_builtin ( table.long_size == 8 ? type_kind::ULONG : type_kind::ULLONG );

}

int32_t code::types_distance_type ( const type_table& table ) {

	return types_builtin ( table.long_size == 8 ? type_kind::LONG : type_kind::LLONG );

}

uint32_t code::types_hash_arguments ( const type_table& table, const template_argument* arguments, int32_t count ) {

	uint32_t hash = 2166136261u;

	for ( int32_t i = 0; i < count; i++ ) {

		const template_argument& one = arguments [ i ];

		hash = ( hash ^ static_cast < uint32_t > ( one.kind ) ) * 16777619u;
		hash = ( hash ^ static_cast < uint32_t > ( one.type ) ) * 16777619u;
		hash = ( hash ^ static_cast < uint32_t > ( one.value ) ) * 16777619u;
		hash = ( hash ^ static_cast < uint32_t > ( one.value >> 32 ) ) * 16777619u;
		hash = ( hash ^ ( ( one.pack ? 1u : 0u ) | ( one.expands ? 2u : 0u ) ) ) * 16777619u;

		if ( one.kind == argument_kind::PACK )
			hash = ( hash ^ types_hash_arguments ( table, table.arguments.data ( ) + one.first, one.count ) ) * 16777619u;

	}

	return hash;

}

bool code::types_same_arguments ( const type_table& table, const template_argument* a, int32_t a_count, const template_argument* b, int32_t b_count ) {

	if ( a_count != b_count )
		return false;

	for ( int32_t i = 0; i < a_count; i++ ) {

		if ( a [ i ].kind != b [ i ].kind || a [ i ].type != b [ i ].type || a [ i ].value != b [ i ].value || a [ i ].pack != b [ i ].pack || a [ i ].expands != b [ i ].expands )
			return false;

		if ( a [ i ].kind == argument_kind::PACK && !types_same_arguments ( table, table.arguments.data ( ) + a [ i ].first, a [ i ].count, table.arguments.data ( ) + b [ i ].first, b [ i ].count ) )
			return false;

	}

	return true;

}

uint32_t code::types_hash ( const type_table& table, const type_entry& shape, const int32_t* list, const template_argument* arguments ) {

	uint32_t hash = 2166136261u;
	uint32_t parts [ 7 ] = { static_cast < uint32_t > ( shape.kind ), shape.qualifiers, shape.variadic ? 1u : 0u, static_cast < uint32_t > ( shape.base ), static_cast < uint32_t > ( shape.entity ), static_cast < uint32_t > ( shape.length ), static_cast < uint32_t > ( shape.length >> 32 ) };

	for ( uint32_t part : parts )
		hash = ( hash ^ part ) * 16777619u;

	if ( list )
		for ( int32_t i = 0; i < shape.count; i++ )
			hash = ( hash ^ static_cast < uint32_t > ( list [ i ] ) ) * 16777619u;

	if ( arguments )
		hash = ( hash ^ types_hash_arguments ( table, arguments, shape.count ) ) * 16777619u;

	return hash;

}

int32_t code::types_intern ( type_table& table, const type_entry& shape, const int32_t* list, const template_argument* arguments ) {

	if ( table.slots.empty ( ) )
		table.slots.fill ( TYPES_FIRST_SLOTS, -1 );

	uint32_t hash = types_hash ( table, shape, list, arguments );
	int32_t mask = table.slots.count ( ) - 1;
	bool listed = shape.kind == type_kind::FUNCTION;
	bool argued = shape.kind == type_kind::TEMPLATE_ID;

	for ( int32_t at = static_cast < int32_t > ( hash & static_cast < uint32_t > ( mask ) ); ; at = ( at + 1 ) & mask ) {

		int32_t entry = table.slots [ at ];

		if ( entry < 0 )
			break;

		const type_entry& one = table.types [ entry ];

		if ( one.hash != hash || one.kind != shape.kind || one.qualifiers != shape.qualifiers || one.variadic != shape.variadic || one.base != shape.base || one.entity != shape.entity || one.length != shape.length || one.count != shape.count )
			continue;

		bool same = true;

		for ( int32_t i = 0; listed && same && i < shape.count; i++ )
			same = table.lists [ one.first + i ] == list [ i ];

		if ( argued && same )
			same = types_same_arguments ( table, table.arguments.data ( ) + one.first, one.count, arguments, shape.count );

		if ( same )
			return entry;

	}

	if ( table.types.count ( ) >= TYPES_MOST )
		return 0;

	type_entry made = shape;

	made.hash = hash;
	made.dependent = ( ( shape.kind == type_kind::ARRAY || shape.kind == type_kind::SIZED || shape.kind == type_kind::FUNCTION ) && shape.length <= TYPES_LENGTH_DEPENDENT && shape.length > TYPES_LENGTH_COUNTED ) || shape.kind == type_kind::PARAM || shape.kind == type_kind::TEMPLATE_ID || shape.kind == type_kind::DEPENDENT || shape.kind == type_kind::AUTO;

	if ( shape.base > 0 && shape.base < table.types.count ( ) && table.types [ shape.base ].dependent )
		made.dependent = true;
	if ( shape.kind == type_kind::MEMBER && table.types [ shape.entity ].dependent )
		made.dependent = true;

	if ( listed ) {

		made.first = table.lists.count ( );

		for ( int32_t i = 0; i < shape.count; i++ ) {

			table.lists.push ( list [ i ] );

			if ( list [ i ] > 0 && list [ i ] < table.types.count ( ) && table.types [ list [ i ] ].dependent )
				made.dependent = true;

		}

	}

	if ( argued )
		made.first = types_store_arguments ( table, arguments, shape.count );

	table.types.push ( made );

	int32_t index = table.types.count ( ) - 1;

	if ( table.types.count ( ) * 2 > table.slots.count ( ) )
		types_grow ( table );
	else {

		int32_t at = static_cast < int32_t > ( hash & static_cast < uint32_t > ( mask ) );

		while ( table.slots [ at ] >= 0 )
			at = ( at + 1 ) & mask;

		table.slots [ at ] = index;

	}

	return index;

}

void code::types_grow ( type_table& table ) {

	int32_t size = table.slots.count ( ) * 2;
	int32_t mask = size - 1;

	table.slots.fill ( size, -1 );

	for ( int32_t i = 0; i < table.types.count ( ); i++ ) {

		int32_t at = static_cast < int32_t > ( table.types [ i ].hash & static_cast < uint32_t > ( mask ) );

		while ( table.slots [ at ] >= 0 )
			at = ( at + 1 ) & mask;

		table.slots [ at ] = i;

	}

}

int32_t code::types_store_arguments ( type_table& table, const template_argument* arguments, int32_t count ) {

	stock::list < template_argument > copied;

	copied.add ( arguments, count );

	int32_t first = table.arguments.count ( );

	table.arguments.add ( copied.data ( ), count );

	return first;

}

int32_t code::types_pointer ( type_table& table, int32_t base, int64_t shortened ) {

	type_entry shape;

	shape.kind = type_kind::POINTER;
	shape.base = base;
	shape.length = shortened;

	return types_intern ( table, shape, nullptr, nullptr );

}

int32_t code::types_member ( type_table& table, int32_t holder, int32_t base ) {

	type_entry shape;

	shape.kind = type_kind::MEMBER;
	shape.base = base;
	shape.entity = types_unqualified ( table, holder );

	return types_intern ( table, shape, nullptr, nullptr );

}

int32_t code::types_reference ( type_table& table, int32_t base ) {

	type_kind inner = types_kind ( table, base );

	if ( inner == type_kind::REFERENCE || inner == type_kind::RVALUE )
		return inner == type_kind::REFERENCE ? base : types_reference ( table, table.types [ base ].base );

	type_entry shape;

	shape.kind = type_kind::REFERENCE;
	shape.base = base;

	return types_intern ( table, shape, nullptr, nullptr );

}

int32_t code::types_rvalue ( type_table& table, int32_t base ) {

	type_kind inner = types_kind ( table, base );

	if ( inner == type_kind::REFERENCE || inner == type_kind::RVALUE )
		return base;

	type_entry shape;

	shape.kind = type_kind::RVALUE;
	shape.base = base;

	return types_intern ( table, shape, nullptr, nullptr );

}

int32_t code::types_array ( type_table& table, int32_t base, int64_t length ) {

	type_entry shape;

	shape.kind = type_kind::ARRAY;
	shape.base = base;
	shape.length = length;

	return types_intern ( table, shape, nullptr, nullptr );

}

int32_t code::types_function ( type_table& table, int32_t result, const int32_t* parameters, int32_t count, bool variadic, uint8_t qualifiers ) {

	type_entry shape;

	shape.kind = type_kind::FUNCTION;
	shape.base = result;
	shape.count = count;
	shape.variadic = variadic;
	shape.qualifiers = qualifiers;

	return types_intern ( table, shape, parameters, nullptr );

}

int32_t code::types_function_as ( type_table& table, int32_t function, uint8_t qualifiers ) {

	const type_entry shape = table.types [ function ];
	stock::list < int32_t > parameters;

	parameters.add ( table.lists.data ( ) + shape.first, shape.count );

	return types_function ( table, shape.base, parameters.data ( ), shape.count, shape.variadic, qualifiers );

}

int32_t code::types_function_asking ( type_table& table, int32_t function, int64_t asks ) {

	type_entry shape = table.types [ function ];
	stock::list < int32_t > parameters;

	parameters.add ( table.lists.data ( ) + shape.first, shape.count );
	shape.length = asks;

	return types_intern ( table, shape, parameters.data ( ), nullptr );

}

int32_t code::types_throwing ( type_table& table, int32_t type ) {

	const type_entry shape = types_at ( table, type );

	switch ( shape.kind ) {

		case type_kind::FUNCTION:

			return types_function_as ( table, type, static_cast < uint8_t > ( shape.qualifiers & ~TYPES_NOEXCEPT ) );

		case type_kind::POINTER:

			return types_qualified ( table, types_pointer ( table, types_throwing ( table, shape.base ), shape.length ), shape.qualifiers );

		case type_kind::MEMBER:

			return types_qualified ( table, types_member ( table, shape.entity, types_throwing ( table, shape.base ) ), shape.qualifiers );

		default:

			return type;

	}

}

int32_t code::types_qualified ( type_table& table, int32_t base, uint8_t qualifiers ) {

	if ( qualifiers == 0 )
		return base;

	type_entry shape = table.types [ base ];

	if ( shape.kind == type_kind::REFERENCE || shape.kind == type_kind::RVALUE || shape.kind == type_kind::FUNCTION )
		return base;

	if ( shape.kind == type_kind::ARRAY )
		return types_array ( table, types_qualified ( table, shape.base, qualifiers ), shape.length );

	if ( ( shape.qualifiers | qualifiers ) == shape.qualifiers )
		return base;

	shape.qualifiers |= qualifiers;

	stock::list < int32_t > list;
	stock::list < template_argument > arguments;

	if ( shape.kind == type_kind::TEMPLATE_ID )
		arguments.add ( table.arguments.data ( ) + shape.first, shape.count );

	return types_intern ( table, shape, nullptr, shape.kind == type_kind::TEMPLATE_ID ? arguments.data ( ) : nullptr );

}

int32_t code::types_unqualified ( type_table& table, int32_t type ) {

	type_entry shape = table.types [ type ];

	if ( shape.kind == type_kind::ARRAY )
		return types_array ( table, types_unqualified ( table, shape.base ), shape.length );

	if ( shape.qualifiers == 0 || shape.kind == type_kind::FUNCTION )
		return type;

	shape.qualifiers = 0;

	stock::list < template_argument > arguments;

	if ( shape.kind == type_kind::TEMPLATE_ID )
		arguments.add ( table.arguments.data ( ) + shape.first, shape.count );

	return types_intern ( table, shape, nullptr, shape.kind == type_kind::TEMPLATE_ID ? arguments.data ( ) : nullptr );

}

int32_t code::types_record ( type_table& table, int32_t record ) {

	type_entry shape;

	shape.kind = type_kind::RECORD;
	shape.entity = record;

	return types_intern ( table, shape, nullptr, nullptr );

}

int32_t code::types_enum ( type_table& table, int32_t enumeration ) {

	type_entry shape;

	shape.kind = type_kind::ENUM;
	shape.entity = enumeration;

	return types_intern ( table, shape, nullptr, nullptr );

}

int32_t code::types_param ( type_table& table, int32_t index, bool pack ) {

	type_entry shape;

	shape.kind = type_kind::PARAM;
	shape.entity = index;
	shape.variadic = pack;

	return types_intern ( table, shape, nullptr, nullptr );

}

int32_t code::types_template_id ( type_table& table, int32_t template_index, const template_argument* arguments, int32_t count ) {

	type_entry shape;
	stock::list < template_argument > copied;

	copied.add ( arguments, count );
	shape.kind = type_kind::TEMPLATE_ID;
	shape.entity = template_index;
	shape.count = count;

	return types_intern ( table, shape, nullptr, copied.data ( ) );

}

int32_t code::types_auto ( type_table& table, int32_t class_template ) {

	type_entry shape;

	shape.kind = type_kind::AUTO;
	shape.entity = class_template;

	return types_intern ( table, shape, nullptr, nullptr );

}

int32_t code::types_dependent ( type_table& table ) {

	type_entry shape;

	shape.kind = type_kind::DEPENDENT;

	return types_intern ( table, shape, nullptr, nullptr );

}

const code::type_entry& code::types_at ( const type_table& table, int32_t type ) {

	return table.types [ type >= 0 && type < table.types.count ( ) ? type : 0 ];

}

code::type_kind code::types_kind ( const type_table& table, int32_t type ) {

	return types_at ( table, type ).kind;

}

uint8_t code::types_qualifiers ( const type_table& table, int32_t type ) {

	const type_entry& one = types_at ( table, type );

	return one.kind == type_kind::ARRAY ? types_qualifiers ( table, one.base ) : one.kind == type_kind::FUNCTION ? static_cast < uint8_t > ( 0 ) : one.qualifiers;

}

bool code::types_is_const ( const type_table& table, int32_t type ) {

	return ( types_qualifiers ( table, type ) & TYPES_CONST ) != 0;

}

bool code::types_is_integer ( const type_table& table, int32_t type ) {

	type_kind kind = types_kind ( table, type );

	return ( kind >= type_kind::BOOL && kind <= type_kind::UINT128 ) || kind == type_kind::SIZED;

}

bool code::types_is_signed ( const type_table& table, int32_t type ) {

	type_kind kind = types_kind ( table, type );

	return ( kind == type_kind::CHAR && !table.unsigned_letters ) || kind == type_kind::SCHAR || kind == type_kind::SHORT || kind == type_kind::INT || kind == type_kind::LONG || kind == type_kind::LLONG || kind == type_kind::INT128 || kind == type_kind::FLOAT || kind == type_kind::DOUBLE || kind == type_kind::LDOUBLE || kind == type_kind::FLOAT128 || ( kind == type_kind::WCHAR && table.wide_size == 4 && !table.unsigned_letters ) || ( kind == type_kind::SIZED && types_at ( table, type ).count == 0 );

}

bool code::types_is_floating ( const type_table& table, int32_t type ) {

	type_kind kind = types_kind ( table, type );

	return kind == type_kind::FLOAT || kind == type_kind::DOUBLE || kind == type_kind::LDOUBLE || kind == type_kind::FLOAT128;

}

bool code::types_is_arithmetic ( const type_table& table, int32_t type ) {

	return types_is_integer ( table, type ) || types_is_floating ( table, type );

}

bool code::types_is_pointer ( const type_table& table, int32_t type ) {

	return types_kind ( table, type ) == type_kind::POINTER;

}

bool code::types_is_short_pointer ( const type_table& table, int32_t type ) {

	return types_kind ( table, type ) == type_kind::POINTER && types_at ( table, type ).length != 0;

}

bool code::types_is_member ( const type_table& table, int32_t type ) {

	return types_kind ( table, type ) == type_kind::MEMBER;

}

bool code::types_is_reference ( const type_table& table, int32_t type ) {

	type_kind kind = types_kind ( table, type );

	return kind == type_kind::REFERENCE || kind == type_kind::RVALUE;

}

bool code::types_is_record ( const type_table& table, int32_t type ) {

	return types_kind ( table, type ) == type_kind::RECORD;

}

bool code::types_is_scalar ( const type_table& table, int32_t type ) {

	type_kind kind = types_kind ( table, type );

	return types_is_arithmetic ( table, type ) || kind == type_kind::POINTER || kind == type_kind::MEMBER || kind == type_kind::ENUM || kind == type_kind::NULLPTR;

}

bool code::types_is_dependent ( const type_table& table, int32_t type ) {

	return types_at ( table, type ).dependent;

}

int32_t code::types_referred ( const type_table& table, int32_t type ) {

	return types_is_reference ( table, type ) ? types_at ( table, type ).base : type;

}

int32_t code::types_rank ( type_kind kind ) {

	switch ( kind ) {

		case type_kind::BOOL: return 1;
		case type_kind::CHAR: case type_kind::SCHAR: case type_kind::UCHAR: case type_kind::CHAR8: return 2;
		case type_kind::SHORT: case type_kind::USHORT: case type_kind::WCHAR: case type_kind::CHAR16: return 3;
		case type_kind::INT: case type_kind::UINT: case type_kind::CHAR32: return 4;
		case type_kind::LONG: case type_kind::ULONG: return 5;
		case type_kind::LLONG: case type_kind::ULLONG: return 6;
		case type_kind::INT128: case type_kind::UINT128: return 7;
		default: return 0;

	}

}

int32_t code::types_builtin_size ( const type_table& table, int32_t type ) {

	if ( types_kind ( table, type ) == type_kind::VECTOR )
		return static_cast < int32_t > ( types_at ( table, type ).length ) * types_builtin_size ( table, types_at ( table, type ).base );

	switch ( types_kind ( table, type ) ) {

		case type_kind::BOOL: case type_kind::CHAR: case type_kind::SCHAR: case type_kind::UCHAR: case type_kind::CHAR8: return 1;
		case type_kind::SHORT: case type_kind::USHORT: case type_kind::CHAR16: return 2;
		case type_kind::INT: case type_kind::UINT: case type_kind::CHAR32: case type_kind::FLOAT: return 4;
		case type_kind::LONG: case type_kind::ULONG: return table.long_size;
		case type_kind::WCHAR: return table.wide_size;
		case type_kind::LLONG: case type_kind::ULLONG: case type_kind::DOUBLE: case type_kind::NULLPTR: case type_kind::REFERENCE: case type_kind::RVALUE: return 8;
		case type_kind::POINTER: return types_is_short_pointer ( table, type ) ? 4 : 8;
		case type_kind::LDOUBLE: return table.long_real_size;
		case type_kind::INT128: case type_kind::UINT128: case type_kind::FLOAT128: return 16;

		case type_kind::SIZED: {

			int64_t bits = types_at ( table, type ).length;

			return bits <= 8 ? 1 : bits <= 16 ? 2 : bits <= 32 ? 4 : bits <= 64 ? 8 : 16;

		}

		default: return 0;

	}

}