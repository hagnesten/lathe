#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/sized_integers/sized_integers.h"
#include "code/compile/front/attached/attached.h"
#include "code/compile/front/covariant/covariant.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/system_layout/overriding/overriding.h"
#include "code/compile/front/system_layout/placing/placing.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/bases/bases.h"

bool code::scopes_real_named ( const translation& t, int32_t name ) {

	stock::text spelled = names_letters ( t.names, name );

	return name >= KEYWORD_FINAL && ( spelled.starts ( "_Float" ) || spelled.starts ( "__float" ) );

}

void code::scopes_start ( translation& t ) {

	t.scopes.clear ( );
	t.symbols.clear ( );
	stock::lookup_clear ( t.symbol_index );
	scopes_add ( t, scope_kind::NAMESPACE, -1, -1, -1 );

	const char* names [ 3 ] = { "__builtin_va_list", "__int128_t", "__uint128_t" };
	int32_t types [ 3 ] = { t.module.system == os::system_kind::LINUX ? scopes_rest_list ( t ) : types_pointer ( t.types, types_builtin ( type_kind::CHAR ) ), types_builtin ( type_kind::INT128 ), types_builtin ( type_kind::UINT128 ) };

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t made = scopes_declare ( t, ENTITIES_GLOBAL_SCOPE, names_intern ( t.names, names [ i ] ), symbol_kind::TYPE );

		t.symbols [ made ].type = types [ i ];

	}

	const scope_real reals [ SCOPES_REALS ] = {
		{ "__float128", type_kind::FLOAT128, false }, { "__float80", type_kind::LDOUBLE, false }, { "_Float128", type_kind::FLOAT128, true },
		{ "_Float32", type_kind::FLOAT, true }, { "_Float64", type_kind::DOUBLE, true }, { "_Float32x", type_kind::DOUBLE, true }, { "_Float64x", type_kind::LDOUBLE, true }
	};
	bool arm = t.module.processor == os::processor_kind::ARM64;

	for ( const scope_real& one : reals ) {

		if ( t.module.system != os::system_kind::LINUX || ( one.only_c ? t.unit_c_year == 0 : arm ) )
			continue;

		int32_t made = scopes_declare ( t, ENTITIES_GLOBAL_SCOPE, names_intern ( t.names, one.name ), symbol_kind::TYPE );

		t.symbols [ made ].type = types_builtin ( arm && one.kind == type_kind::FLOAT128 ? type_kind::LDOUBLE : one.kind );

	}

	if ( t.unit_c_year >= 2023 && t.module.system == os::system_kind::WINDOWS ) {

		int32_t made = scopes_declare ( t, ENTITIES_GLOBAL_SCOPE, names_intern ( t.names, "nullptr_t" ), symbol_kind::TYPE );

		t.symbols [ made ].type = types_builtin ( type_kind::NULLPTR );

	}

}

int32_t code::scopes_rest_list ( translation& t ) {

	const char* x64_names [ 4 ] = { "gp_offset", "fp_offset", "overflow_arg_area", "reg_save_area" };
	const char* arm_names [ 5 ] = { "__stack", "__gr_top", "__vr_top", "__gr_offs", "__vr_offs" };
	const int32_t x64_offsets [ 4 ] = { 0, 4, 8, 16 };
	const int32_t arm_offsets [ 5 ] = { 0, 8, 16, 24, 28 };
	bool arm = t.module.processor == os::processor_kind::ARM64;
	int32_t size = arm ? 32 : 24;
	int32_t index = t.records.count ( );
	int32_t name = names_intern ( t.names, arm ? "__va_list" : "__va_list_tag" );
	int32_t members = scopes_add ( t, scope_kind::RECORD, ENTITIES_GLOBAL_SCOPE, name, index );
	int32_t type = types_record ( t.types, index );
	record& made = t.records.emplace ( );

	made.name = name;
	made.scope = ENTITIES_GLOBAL_SCOPE;
	made.members = members;
	made.type = type;
	made.complete = true;
	made.data_size = size;
	made.size = size;
	made.nv_size = size;
	made.align = 8;
	made.nv_align = 8;

	for ( int32_t i = 0; i < ( arm ? 5 : 4 ); i++ ) {

		field& one = t.fields.emplace ( );
		int32_t field_name = names_intern ( t.names, arm ? arm_names [ i ] : x64_names [ i ] );
		int32_t declared = scopes_declare ( t, members, field_name, symbol_kind::FIELD );
		bool counter = arm ? i > 2 : i < 2;

		one.name = field_name;
		one.type = counter ? types_builtin ( arm ? type_kind::INT : type_kind::UINT ) : types_pointer ( t.types, types_builtin ( type_kind::VOID ) );
		one.offset = arm ? arm_offsets [ i ] : x64_offsets [ i ];
		one.record = index;
		t.symbols [ declared ].entity = t.fields.count ( ) - 1;
		t.symbols [ declared ].type = one.type;
		made.fields.push ( t.fields.count ( ) - 1 );

	}

	return arm ? type : types_array ( t.types, type, 1 );

}

int32_t code::scopes_add ( translation& t, scope_kind kind, int32_t parent, int32_t name, int32_t entity ) {

	scope& made = t.scopes.emplace ( );

	made.kind = kind;
	made.parent = parent;
	made.name = name;
	made.entity = entity;

	return t.scopes.count ( ) - 1;

}

uint64_t code::scopes_key ( int32_t scope, int32_t name ) {

	return ( static_cast < uint64_t > ( static_cast < uint32_t > ( scope ) ) << 32 ) | static_cast < uint32_t > ( name );

}

int32_t code::scopes_declare ( translation& t, int32_t scope, int32_t name, symbol_kind kind ) {

	symbol& made = t.symbols.emplace ( );
	int32_t index = t.symbols.count ( ) - 1;

	made.kind = kind;
	made.name = name;
	made.scope = scope;
	made.next = name >= 0 ? scopes_head ( t, scope, name ) : -1;
	made.declared = t.scopes.count ( ) > 1 ? t.at : -1;
	made.exported = t.exporting > 0;

	if ( scope >= 0 && t.scopes [ scope ].kind == scope_kind::RECORD )
		made.access = t.records [ t.scopes [ scope ].entity ].access;

	if ( kind == symbol_kind::TEMPLATE && name >= 0 ) {

		while ( t.template_names.count ( ) <= name )
			t.template_names.push ( 0 );

		t.template_names [ name ] = 1;

	}

	if ( name >= 0 )
		stock::lookup_set ( t.symbol_index, scopes_key ( scope, name ), index );

	return index;

}

int32_t code::scopes_head ( const translation& t, int32_t scope, int32_t name ) {

	return stock::lookup_find ( t.symbol_index, scopes_key ( scope, name ) );

}

int32_t code::scopes_visible ( const translation& t, int32_t symbol ) {

	while ( symbol >= 0 && ( t.symbols [ symbol ].friend_of >= 0 || attached_hidden ( t, symbol ) ) )
		symbol = t.symbols [ symbol ].next;

	if ( symbol < 0 || t.c_year > 0 || t.symbols [ symbol ].kind != symbol_kind::TYPE )
		return symbol;

	for ( int32_t walk = t.symbols [ symbol ].next; walk >= 0; walk = t.symbols [ walk ].next )
		if ( ( t.symbols [ walk ].kind == symbol_kind::FUNCTION || t.symbols [ walk ].kind == symbol_kind::VARIABLE || t.symbols [ walk ].kind == symbol_kind::FIELD ) && t.symbols [ walk ].friend_of < 0 && !attached_hidden ( t, walk ) )
			return walk;

	return symbol;

}

int32_t code::scopes_tag_here ( const translation& t, int32_t scope, int32_t name ) {

	for ( int32_t walk = scopes_head ( t, scope, name ); walk >= 0; walk = t.symbols [ walk ].next )
		if ( ( t.symbols [ walk ].kind == symbol_kind::TYPE || ( t.symbols [ walk ].kind == symbol_kind::TEMPLATE && !t.templates [ t.symbols [ walk ].entity ].is_function ) ) && t.symbols [ walk ].friend_of < 0 && !attached_hidden ( t, walk ) )
			return walk;

	return -1;

}

int32_t code::scopes_tag ( const translation& t, int32_t from, int32_t name ) {

	for ( int32_t walk = from; walk >= 0; walk = t.scopes [ walk ].parent ) {

		int32_t found = t.c_year > 0 && t.scopes [ walk ].kind == scope_kind::RECORD ? -1 : scopes_find_plain ( t, walk, name );
		int32_t tag = found < 0 ? -1 : scopes_tag_here ( t, t.symbols [ found ].scope, name );

		if ( tag >= 0 )
			return tag;

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::PACK )
			return found;

	}

	return -1;

}

int32_t code::scopes_template_home ( const translation& t, int32_t template_index ) {

	const template_entry& one = t.templates [ template_index ];

	return one.home >= 0 ? one.home : one.scope;

}

int32_t code::scopes_find_used ( const translation& t, int32_t scope, int32_t name, int32_t depth ) {

	if ( depth > 16 )
		return -1;

	for ( int32_t used : t.scopes [ scope ].used ) {

		int32_t found = scopes_visible ( t, scopes_head ( t, used, name ) );

		if ( found < 0 )
			found = scopes_find_used ( t, used, name, depth + 1 );

		if ( found >= 0 )
			return found;

	}

	return -1;

}

int32_t code::scopes_find_here ( const translation& t, int32_t scope, int32_t name ) {

	if ( scope < 0 || name < 0 )
		return -1;

	int32_t found = scopes_visible ( t, scopes_head ( t, scope, name ) );

	if ( found >= 0 )
		return found;

	return t.scopes [ scope ].used.empty ( ) ? -1 : scopes_find_used ( t, scope, name, 0 );

}

int32_t code::scopes_find_plain ( const translation& t, int32_t scope, int32_t name ) {

	if ( t.scopes [ scope ].unsure.empty ( ) || name < 0 )
		return scopes_find_here ( t, scope, name );

	int32_t found = scopes_visible ( t, scopes_head ( t, scope, name ) );

	for ( int32_t i = 0; i < t.scopes [ scope ].used.count ( ) && found < 0; i++ )
		if ( !t.scopes [ scope ].unsure.has ( t.scopes [ scope ].used [ i ] ) )
			found = scopes_find_here ( t, t.scopes [ scope ].used [ i ], name );

	return found;

}

int32_t code::scopes_find ( const translation& t, int32_t from, int32_t name ) {

	for ( int32_t walk = from; walk >= 0; walk = t.scopes [ walk ].parent ) {

		int32_t found = t.c_year > 0 && t.scopes [ walk ].kind == scope_kind::RECORD ? -1 : scopes_find_plain ( t, walk, name );

		if ( found >= 0 )
			return found;

	}

	return -1;

}

int32_t code::scopes_find_holder ( const translation& t, int32_t from, int32_t name ) {

	for ( int32_t walk = from; walk >= 0; walk = t.scopes [ walk ].parent ) {

		int32_t first = scopes_find_plain ( t, walk, name );
		int32_t hidden = first >= 0 && t.c_year == 0 ? scopes_tag_here ( t, t.symbols [ first ].scope, name ) : -1;

		for ( int32_t found = first; found >= 0; found = attached_next ( t, found ) ) {

			symbol_kind kind = t.symbols [ found ].kind;

			if ( kind == symbol_kind::TEMPLATE && t.templates [ t.symbols [ found ].entity ].is_function )
				continue;

			if ( kind == symbol_kind::NAMESPACE || kind == symbol_kind::TYPE || kind == symbol_kind::TEMPLATE || kind == symbol_kind::PACK )
				return found;

		}

		if ( hidden >= 0 )
			return hidden;

	}

	return -1;

}

int32_t code::scopes_enclosing_namespace ( const translation& t, int32_t scope ) {

	for ( int32_t walk = scope; walk >= 0; walk = t.scopes [ walk ].parent )
		if ( t.scopes [ walk ].kind == scope_kind::NAMESPACE )
			return walk;

	return ENTITIES_GLOBAL_SCOPE;

}

int32_t code::scopes_record_of ( const translation& t, int32_t scope ) {

	for ( int32_t walk = scope; walk >= 0; walk = t.scopes [ walk ].parent ) {

		if ( t.scopes [ walk ].kind == scope_kind::RECORD )
			return t.scopes [ walk ].entity;

		if ( t.scopes [ walk ].kind == scope_kind::NAMESPACE )
			return -1;

	}

	return -1;

}

int32_t code::scopes_function_of ( const translation& t, int32_t scope ) {

	for ( int32_t walk = scope; walk >= 0; walk = t.scopes [ walk ].parent ) {

		if ( t.scopes [ walk ].kind == scope_kind::PARAMETERS )
			return t.scopes [ walk ].entity;

		if ( t.scopes [ walk ].kind == scope_kind::NAMESPACE || t.scopes [ walk ].kind == scope_kind::RECORD )
			return -1;

	}

	return -1;

}

void code::scopes_write_name ( const translation& t, int32_t from, stock::writer& out ) {

	int32_t chain [ 64 ];
	int32_t count = 0;

	for ( int32_t walk = from; walk > 0 && count < 64; walk = t.scopes [ walk ].parent ) {

		scope_kind kind = t.scopes [ walk ].kind;

		if ( ( kind == scope_kind::NAMESPACE || kind == scope_kind::RECORD || kind == scope_kind::ENUM ) && t.scopes [ walk ].name >= 0 )
			chain [ count++ ] = walk;

	}

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		const code::scope& one = t.scopes [ chain [ i ] ];

		if ( i != count - 1 )
			out.add ( "::" );

		out.add ( names_letters ( t.names, one.name ) );

		if ( one.kind == scope_kind::RECORD && one.entity >= 0 && t.records [ one.entity ].template_index >= 0 ) {

			const record& made = t.records [ one.entity ];

			out.letter ( '<' );
			scopes_write_arguments ( t, t.types.arguments.data ( ) + made.arguments_first, made.arguments_count, out );
			out.letter ( '>' );

		}

	}

}

void code::scopes_write_template ( const translation& t, int32_t template_index, stock::writer& out ) {

	if ( template_index < 0 || template_index >= t.templates.count ( ) )
		return;

	int32_t owner = scopes_template_home ( t, template_index );

	if ( owner > 0 ) {

		scopes_write_name ( t, owner, out );
		out.add ( "::" );

	}

	out.add ( names_letters ( t.names, t.templates [ template_index ].name ) );

}

void code::scopes_write_arguments ( const translation& t, const template_argument* arguments, int32_t count, stock::writer& out ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const template_argument& one = arguments [ i ];

		if ( i > 0 )
			out.letter ( ',' );

		if ( one.kind == argument_kind::TYPE )
			scopes_write_type ( t, one.type, out );
		else if ( one.kind == argument_kind::VALUE )
			out.number ( one.value );
		else if ( one.kind == argument_kind::VALUE_PARAM )
			out.letter ( '$' ).number ( one.value );
		else if ( one.kind == argument_kind::EXPRESSION || one.kind == argument_kind::HELD )
			out.add ( "(expression)" );
		else if ( one.kind == argument_kind::OBJECT )
			out.add ( t.fixed_values [ static_cast < int32_t > ( one.value ) ].shown );
		else if ( one.kind == argument_kind::TEMPLATE )
			scopes_write_template ( t, static_cast < int32_t > ( one.value ), out );
		else
			scopes_write_arguments ( t, t.types.arguments.data ( ) + one.first, one.count, out );

	}

}

uint8_t code::scopes_object_qualifiers ( uint32_t flags ) {

	uint8_t qualifiers = 0;

	if ( flags & FUNCTION_CONST )
		qualifiers |= TYPES_CONST;

	if ( flags & FUNCTION_VOLATILE )
		qualifiers |= TYPES_VOLATILE;

	if ( flags & FUNCTION_ON_LVALUE )
		qualifiers |= TYPES_ON_LVALUE;

	if ( flags & FUNCTION_ON_TEMPORARY )
		qualifiers |= TYPES_ON_TEMPORARY;

	return qualifiers;

}

void code::scopes_write_type ( const translation& t, int32_t type, stock::writer& out ) {

	const type_entry& one = types_at ( t.types, type );
	const char* names [ 25 ] = { "?", "void", "bool", "char", "signed char", "unsigned char", "wchar_t", "char8_t", "char16_t", "char32_t", "short", "unsigned short", "int", "unsigned int", "long", "unsigned long", "long long", "unsigned long long", "__int128", "unsigned __int128", "float", "double", "long double", "__float128", "decltype(nullptr)" };
	bool prefix_const = ( one.qualifiers & TYPES_CONST ) && one.kind != type_kind::POINTER && one.kind != type_kind::MEMBER && one.kind != type_kind::FUNCTION;

	if ( prefix_const )
		out.add ( "const " );

	if ( ( one.qualifiers & TYPES_ATOMIC ) && one.kind != type_kind::POINTER )
		out.add ( "_Atomic " );

	switch ( one.kind ) {

		case type_kind::POINTER:

			scopes_write_type ( t, one.base, out );
			out.letter ( '*' );

			if ( one.qualifiers & TYPES_ATOMIC )
				out.add ( " _Atomic" );

			if ( one.qualifiers & TYPES_CONST )
				out.add ( " const" );

			break;

		case type_kind::MEMBER:

			scopes_write_type ( t, one.base, out );
			out.letter ( ' ' );
			scopes_write_type ( t, one.entity, out );
			out.add ( "::*" );

			if ( one.qualifiers & TYPES_CONST )
				out.add ( " const" );

			break;

		case type_kind::REFERENCE:

			scopes_write_type ( t, one.base, out );
			out.letter ( '&' );

			break;

		case type_kind::RVALUE:

			scopes_write_type ( t, one.base, out );
			out.add ( "&&" );

			break;

		case type_kind::ARRAY:

			scopes_write_type ( t, one.base, out );

			if ( one.length <= TYPES_LENGTH_COUNTED )
				out.add ( "[*]" );
			else if ( one.length < 0 )
				out.add ( "[]" );
			else
				out.letter ( '[' ).number ( one.length ).letter ( ']' );

			break;

		case type_kind::SIZED:

			sized_write ( t, type, out );

			break;

		case type_kind::VECTOR:

			scopes_write_type ( t, one.base, out );
			out.add ( " __attribute__((vector_size(" ).number ( types_builtin_size ( t.types, type ) ).add ( ")))" );

			break;

		case type_kind::FUNCTION:

			scopes_write_type ( t, one.base, out );
			out.add ( ( one.qualifiers & TYPES_VECTOR_CALL ) ? " __vectorcall(" : "(" );

			for ( int32_t i = 0; i < one.count; i++ ) {

				if ( i > 0 )
					out.letter ( ',' );

				scopes_write_type ( t, t.types.lists [ one.first + i ], out );

			}

			if ( one.variadic )
				out.add ( one.count > 0 ? ",..." : "..." );

			out.letter ( ')' );

			if ( one.qualifiers & TYPES_CONST )
				out.add ( " const" );

			if ( one.qualifiers & TYPES_VOLATILE )
				out.add ( " volatile" );

			if ( one.qualifiers & ( TYPES_ON_LVALUE | TYPES_ON_TEMPORARY ) )
				out.add ( ( one.qualifiers & TYPES_ON_LVALUE ) ? " &" : " &&" );

			if ( one.qualifiers & TYPES_NOEXCEPT )
				out.add ( " noexcept" );

			break;

		case type_kind::RECORD:

			if ( one.entity >= 0 && one.entity < t.records.count ( ) )
				scopes_write_name ( t, t.records [ one.entity ].members, out );

			break;

		case type_kind::ENUM:

			if ( one.entity >= 0 && one.entity < t.enums.count ( ) ) {

				const enumeration& made = t.enums [ one.entity ];

				if ( made.scope > 0 ) {

					scopes_write_name ( t, made.scope, out );
					out.add ( "::" );

				}

				out.add ( made.name >= 0 ? names_letters ( t.names, made.name ) : "(unnamed enum)" );

			}

			break;

		case type_kind::PARAM:

			out.letter ( '$' ).number ( one.entity );

			break;

		case type_kind::TEMPLATE_ID:

			if ( one.entity >= 0 && one.entity < t.templates.count ( ) )
				out.add ( names_letters ( t.names, t.templates [ one.entity ].name ) );

			out.letter ( '<' );
			scopes_write_arguments ( t, t.types.arguments.data ( ) + one.first, one.count, out );
			out.letter ( '>' );

			break;

		case type_kind::DEPENDENT:

			out.add ( "(dependent)" );

			break;

		case type_kind::AUTO:

			out.add ( "auto" );

			break;

		default:

			out.add ( names [ static_cast < int32_t > ( one.kind ) < 25 ? static_cast < int32_t > ( one.kind ) : 0 ] );

			break;

	}

}

stock::text code::scopes_type_text ( const translation& t, int32_t type ) {

	stock::writer out;

	scopes_write_type ( t, type, out );

	return stock::text ( out.get ( ), out.size ( ) );

}

int64_t code::scopes_size ( translation& t, int32_t type ) {

	instances_finish ( t, type );

	const type_entry one = types_at ( t.types, type );

	switch ( one.kind ) {

		case type_kind::ARRAY: {

			int64_t element = scopes_size ( t, one.base );

			if ( one.length < 0 || ( element > 0 && one.length > UNIT_MOST_OBJECT / element ) )
				return -1;

			return element * one.length;

		}

		case type_kind::RECORD:

			return one.entity >= 0 && t.records [ one.entity ].complete ? t.records [ one.entity ].size : -1;

		case type_kind::ENUM:

			return one.entity >= 0 ? scopes_size ( t, t.enums [ one.entity ].underlying ) : 4;

		case type_kind::MEMBER:

			return member_pointers_shape ( t, type ) == member_shape::UNKNOWN ? -1 : ir_size ( member_pointers_ir ( t, type ) );

		case type_kind::VOID:
		case type_kind::FUNCTION:

			return -1;

		default:

			return types_builtin_size ( t.types, type );

	}

}

int32_t code::scopes_align ( translation& t, int32_t type ) {

	instances_finish ( t, type );

	const type_entry one = types_at ( t.types, type );

	switch ( one.kind ) {

		case type_kind::ARRAY:

			return scopes_align ( t, one.base );

		case type_kind::RECORD:

			return one.entity >= 0 ? t.records [ one.entity ].align : 1;

		case type_kind::ENUM:

			return one.entity >= 0 ? scopes_align ( t, t.enums [ one.entity ].underlying ) : 4;

		case type_kind::MEMBER:

			return member_pointers_calls ( t, type ) || t.module.system == os::system_kind::LINUX ? 8 : 4;

		case type_kind::VECTOR:

			return one.entity > 0 ? one.entity : types_builtin_size ( t.types, type );

		case type_kind::SIZED:

			return stock::min ( types_builtin_size ( t.types, type ), 8 );

		default: {

			int32_t size = types_builtin_size ( t.types, type );

			return size > 0 ? size : 1;

		}

	}

}

bool code::scopes_complete ( translation& t, int32_t type, int32_t place ) {

	instances_finish ( t, type );

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY ) {

		if ( !scopes_complete ( t, one.base, place ) )
			return false;

		if ( one.length <= 0 || scopes_size ( t, type ) >= 0 )
			return true;

		read_problem ( t, place, "this type is too large" );

		return false;

	}

	if ( one.kind == type_kind::MEMBER )
		return member_pointers_known ( t, type, place );

	if ( one.kind == type_kind::VOID ) {

		read_problem ( t, place, "void is not a complete type here" );

		return false;

	}

	if ( one.kind != type_kind::RECORD || t.records [ one.entity ].complete )
		return true;

	stock::writer message;

	message.add ( "the type " );
	scopes_write_type ( t, type, message );
	message.add ( t.records [ one.entity ].defining ? " is used before its definition ends" : " is declared but not defined" );
	read_problem ( t, place, message );

	return false;

}

int64_t code::scopes_copy_size ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );

	if ( one.kind != type_kind::RECORD )
		return scopes_size ( t, type );

	if ( scopes_empty ( t, one.entity ) )
		return 0;

	return t.module.system == os::system_kind::LINUX ? t.records [ one.entity ].data_size : scopes_size ( t, type );

}

bool code::scopes_empty ( const translation& t, int32_t record_index ) {

	if ( !t.records [ record_index ].fields.empty ( ) || t.records [ record_index ].vfptr != ENTITIES_NO_VFPTR || !t.records [ record_index ].vbases.empty ( ) )
		return false;

	for ( int32_t base : t.records [ record_index ].bases )
		if ( !scopes_empty ( t, base ) )
			return false;

	return true;

}

bool code::scopes_base_offset ( const translation& t, int32_t derived, int32_t base, int64_t& offset ) {

	if ( derived == base ) {

		offset = 0;

		return true;

	}

	for ( int32_t i = 0; i < t.records [ derived ].bases.count ( ); i++ ) {

		int64_t inner = 0;

		if ( t.records [ derived ].base_virtual [ i ] || !scopes_base_offset ( t, t.records [ derived ].bases [ i ], base, inner ) )
			continue;

		offset = t.records [ derived ].base_offsets [ i ] + inner;

		return true;

	}

	return false;

}

bool code::scopes_base_path ( const translation& t, int32_t derived, int32_t base, int32_t& vbase, int64_t& offset ) {

	vbase = -1;

	if ( scopes_base_offset ( t, derived, base, offset ) )
		return true;

	for ( int32_t one : t.records [ derived ].vbases ) {

		int64_t inner = 0;

		if ( !scopes_base_offset ( t, one, base, inner ) )
			continue;

		vbase = one;
		offset = inner;

		return true;

	}

	return false;

}

bool code::scopes_templated ( const translation& t, int32_t record_index ) {

	for ( int32_t walk = t.records [ record_index ].members; walk > ENTITIES_GLOBAL_SCOPE; walk = t.scopes [ walk ].parent ) {

		const code::scope& one = t.scopes [ walk ];

		if ( one.kind == scope_kind::RECORD && one.entity >= 0 && ( t.records [ one.entity ].template_index >= 0 || t.records [ one.entity ].is_lambda ) )
			return true;

		if ( one.kind == scope_kind::PARAMETERS || one.kind == scope_kind::BLOCK || one.kind == scope_kind::BINDINGS )
			return true;

	}

	return false;

}

bool code::scopes_is_base ( const translation& t, int32_t derived, int32_t base ) {

	int32_t vbase = -1;
	int64_t offset = 0;

	return scopes_base_path ( t, derived, base, vbase, offset );

}

bool code::scopes_complete_offset ( const translation& t, int32_t record_index, int32_t inner, int64_t& offset ) {

	int32_t vbase = -1;

	if ( !scopes_base_path ( t, record_index, inner, vbase, offset ) )
		return false;

	if ( vbase >= 0 )
		offset += t.records [ record_index ].vbase_offsets [ t.records [ record_index ].vbases.find ( vbase ) ];

	return true;

}

int32_t code::scopes_field_deep ( const translation& t, int32_t record_index, int32_t name ) {

	int32_t found = scopes_field ( t, record_index, name );

	for ( int32_t i = 0; found < 0 && i < t.records [ record_index ].bases.count ( ); i++ )
		found = scopes_field_deep ( t, t.records [ record_index ].bases [ i ], name );

	return found;

}

stock::list < int32_t > code::scopes_own_methods ( const translation& t, int32_t record_index ) {

	stock::list < int32_t > own;

	for ( int32_t f = 0; f < t.functions.count ( ); f++ ) {

		const function& one = t.functions [ f ];

		if ( one.record == record_index && ( one.flags & ( FUNCTION_STATIC | FUNCTION_CONSTRUCTOR ) ) == 0 && one.made == function_made::WRITTEN )
			own.push ( f );

	}

	return own;

}

bool code::scopes_virtuals ( translation& t, int32_t record_index ) {

	bool adds = false;
	int32_t primary = -1;

	for ( int32_t b = 0; b < t.records [ record_index ].bases.count ( ) && primary < 0; b++ ) {

		int32_t base = t.records [ record_index ].bases [ b ];

		if ( t.records [ base ].vfptr == ENTITIES_NO_VFPTR || t.records [ record_index ].base_virtual [ b ] )
			continue;

		primary = b;

	}

	t.records [ record_index ].primary = primary;

	for ( int32_t f : scopes_own_methods ( t, record_index ) ) {

		int32_t overridden = scopes_overridden ( t, record_index, f );
		returned_move moved;

		if ( overridden >= 0 )
			t.functions [ f ].flags |= FUNCTION_VIRTUAL;
		else if ( t.functions [ f ].flags & FUNCTION_VIRTUAL )
			adds = true;

		scopes_check_override ( t, f, overridden );

		if ( overridden >= 0 && !overriding_returns ( t, f, overridden, moved ) )
			read_problem ( t, t.functions [ f ].place, OVERRIDING_REFUSED );

	}

	t.records [ record_index ].vfptr = primary >= 0 || adds ? 0 : ENTITIES_NO_VFPTR;

	return primary < 0 && adds;

}

int32_t code::scopes_first_named ( const translation& t, int32_t scope, int32_t name ) {

	int32_t first = -1;

	for ( int32_t walk = scopes_head ( t, scope, name ); walk >= 0; walk = t.symbols [ walk ].next )
		if ( t.symbols [ walk ].scope == scope )
			first = walk;

	return first;

}

void code::scopes_primary_slots ( translation& t, int32_t record_index ) {

	int32_t primary = t.records [ record_index ].primary;
	int32_t members = t.records [ record_index ].members;
	stock::list < int32_t > slots;
	stock::list < int32_t > added;
	stock::list < int32_t > homes;

	if ( primary >= 0 )
		slots = t.records [ t.records [ record_index ].bases [ primary ] ].slots;

	for ( int32_t f : scopes_own_methods ( t, record_index ) ) {

		int32_t inherited = slots.count ( );
		bool placed = covariant_place ( t, f, slots );
		bool moved = slots.count ( ) > inherited;

		if ( moved )
			slots.pop ( );
		else if ( placed || ( t.functions [ f ].flags & FUNCTION_VIRTUAL ) == 0 || scopes_overridden ( t, record_index, f ) >= 0 )
			continue;

		int32_t home = scopes_first_named ( t, members, t.functions [ f ].name );
		int32_t at = 0;

		while ( at < added.count ( ) && homes [ at ] < home )
			at++;

		added.insert ( at, f );
		homes.insert ( at, home );

	}

	for ( int32_t f : added )
		slots.push ( f );

	t.records [ record_index ].slots = slots;

}

int32_t code::scopes_align_as ( translation& t, int32_t type, int32_t alias, int32_t align ) {

	int32_t wanted = types_unqualified ( t.types, alias );
	int32_t element = types_unqualified ( t.types, type );

	while ( align > 0 && element != wanted && types_kind ( t.types, element ) == type_kind::ARRAY )
		element = types_unqualified ( t.types, types_at ( t.types, element ).base );

	return align > 0 && element == wanted ? align : scopes_align ( t, type );

}

int32_t code::scopes_field_align ( translation& t, const field& one ) {

	return one.align > 0 ? one.align : scopes_align ( t, one.type );

}

int32_t code::scopes_placed_align ( record& holder, int32_t natural, int32_t required ) {

	holder.required = stock::max ( holder.required, required );

	return stock::max ( holder.pack > 0 ? stock::min ( holder.pack, natural ) : natural, required );

}

bool code::scopes_holds_offsets ( const translation& t, int32_t record_index ) {

	const record& holder = t.records [ record_index ];

	for ( int32_t base : holder.bases )
		if ( t.records [ base ].holds_offsets )
			return true;

	for ( int32_t f = 0; f < holder.fields.count ( ) && ( f == 0 || !holder.is_union ); f++ )
		if ( !member_pointers_null_zero ( t, t.fields [ holder.fields [ f ] ].type ) )
			return true;

	return false;

}

void code::scopes_layout ( translation& t, int32_t record_index, const attribute_set& marks ) {

	int64_t offset = 0;
	int64_t size = 0;
	int32_t align = 1;
	int32_t previous = -1;
	int64_t site = 0;
	int64_t unit_size = 0;
	int32_t unit_left = 0;

	if ( t.module.system == os::system_kind::LINUX ) {

		placing_record ( t, record_index, marks );

		return;

	}

	bases_collect ( t, record_index );

	bool own = scopes_virtuals ( t, record_index );
	bool has_vbptr = !t.records [ record_index ].vbases.empty ( );
	int32_t shared = t.records [ record_index ].vbptr_base;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t b = 0; b < t.records [ record_index ].bases.count ( ); b++ ) {

			int32_t base = t.records [ record_index ].bases [ b ];
			int32_t base_align = scopes_placed_align ( t.records [ record_index ], t.records [ base ].align, t.records [ base ].required );

			if ( t.records [ record_index ].base_virtual [ b ] || ( t.records [ base ].vfptr != ENTITIES_NO_VFPTR ) != ( pass == 0 ) )
				continue;

			if ( previous < 0 )
				t.records [ record_index ].leads_zero = t.records [ base ].leads_zero;
			else if ( t.records [ previous ].ends_zero && t.records [ base ].leads_zero )
				offset++;

			if ( base_align > align )
				align = base_align;

			offset = ( offset + base_align - 1 ) / base_align * base_align;
			t.records [ record_index ].base_offsets [ b ] = offset;
			offset += t.records [ base ].nv_size;
			t.records [ record_index ].ends_zero = t.records [ base ].ends_zero;
			previous = base;

		}

	}

	for ( int32_t b = 0; b < t.records [ record_index ].bases.count ( ); b++ )
		if ( !t.records [ record_index ].base_virtual [ b ] )
			site = t.records [ record_index ].base_offsets [ b ] + t.records [ t.records [ record_index ].bases [ b ] ].nv_size;

	for ( int32_t i = 0; i < t.records [ record_index ].placed.count ( ); i++ ) {

		int32_t index = t.records [ record_index ].placed [ i ];
		int32_t type = t.fields [ index ].type;
		int64_t field_size = scopes_size ( t, type );
		int32_t required = t.fields [ index ].required;
		int32_t element = types_unqualified ( t.types, type );

		while ( types_kind ( t.types, element ) == type_kind::ARRAY )
			element = types_unqualified ( t.types, types_at ( t.types, element ).base );

		if ( types_is_record ( t.types, element ) && types_at ( t.types, element ).entity >= 0 ) {

			const record& inner = t.records [ types_at ( t.types, element ).entity ];

			t.records [ record_index ].ends_zero = inner.ends_zero;
			required = stock::max ( required, inner.required );

		}

		int32_t field_align = scopes_placed_align ( t.records [ record_index ], scopes_field_align ( t, field ( t.fields [ index ] ) ), required );

		if ( field_size < 0 ) {

			read_problem ( t, t.fields [ index ].place, "a field needs a complete type" );
			field_size = 0;

		}

		if ( t.fields [ index ].is_bits ) {

			int32_t width = t.fields [ index ].bits.count;

			if ( width == 0 ? unit_size == 0 : unit_size == field_size && width <= unit_left && !t.records [ record_index ].is_union ) {

				t.fields [ index ].offset = offset - unit_size;
				t.fields [ index ].bits.first = static_cast < int32_t > ( unit_size * 8 ) - unit_left;
				t.fields [ index ].bits.bytes = static_cast < int32_t > ( field_size );
				unit_left -= width;

				continue;

			}

			t.fields [ index ].bits.bytes = static_cast < int32_t > ( field_size );
			unit_size = width == 0 ? 0 : field_size;
			unit_left = static_cast < int32_t > ( field_size * 8 ) - width;

			if ( width == 0 && !t.records [ record_index ].is_union )
				field_size = 0;

		} else {

			unit_size = 0;

		}

		if ( field_align > align )
			align = field_align;

		if ( t.records [ record_index ].is_union ) {

			t.fields [ index ].offset = 0;

			if ( field_size > size )
				size = field_size;

			continue;

		}

		offset = ( offset + field_align - 1 ) / field_align * field_align;
		t.fields [ index ].offset = offset;
		offset += field_size;

		if ( offset > UNIT_MOST_OBJECT ) {

			read_problem ( t, t.fields [ index ].place, "this type is too large" );
			offset = 0;

		}

	}

	if ( !t.records [ record_index ].is_union )
		size = offset;

	int64_t vbptr = ENTITIES_NO_VFPTR;

	if ( has_vbptr && shared >= 0 ) {

		vbptr = t.records [ record_index ].base_offsets [ shared ] + t.records [ t.records [ record_index ].bases [ shared ] ].vbptr;

	} else if ( has_vbptr ) {

		vbptr = ( site + 7 ) / 8 * 8;

		int64_t shift = ( vbptr + 8 - site + align - 1 ) / align * align;

		for ( int32_t b = 0; b < t.records [ record_index ].base_offsets.count ( ); b++ )
			if ( !t.records [ record_index ].base_virtual [ b ] && t.records [ record_index ].base_offsets [ b ] >= site )
				t.records [ record_index ].base_offsets [ b ] += shift;

		for ( int32_t index : t.records [ record_index ].fields )
			t.fields [ index ].offset += shift;

		size += shift;

	}

	if ( own ) {

		int64_t shift = ( 8 + align - 1 ) / align * align;

		for ( int32_t b = 0; b < t.records [ record_index ].base_offsets.count ( ); b++ )
			if ( !t.records [ record_index ].base_virtual [ b ] )
				t.records [ record_index ].base_offsets [ b ] += shift;

		for ( int32_t index : t.records [ record_index ].fields )
			t.fields [ index ].offset += shift;

		if ( vbptr != ENTITIES_NO_VFPTR )
			vbptr += shift;

		size += shift;

	}

	if ( own || ( has_vbptr && shared < 0 ) )
		align = stock::max ( align, scopes_placed_align ( t.records [ record_index ], 8, 1 ) );

	for ( int32_t index : t.records [ record_index ].aliases )
		t.fields [ index ].offset = t.fields [ t.fields [ index ].holder ].offset + t.fields [ t.fields [ index ].inner ].offset;

	size = ( size + align - 1 ) / align * align;
	t.records [ record_index ].nv_size = size;
	t.records [ record_index ].nv_align = align;
	t.records [ record_index ].vbptr = vbptr;
	t.records [ record_index ].required = stock::max ( t.records [ record_index ].required, marks.align );

	if ( has_vbptr )
		bases_place ( t, record_index, size, align );

	align = read_asked_align ( t, align, marks );
	size = ( size + align - 1 ) / align * align;
	if ( size == 0 ) {

		t.records [ record_index ].leads_zero = true;
		t.records [ record_index ].ends_zero = true;
		size = stock::max ( 1, marks.align );

	}

	t.records [ record_index ].size = size;
	t.records [ record_index ].align = align;
	t.records [ record_index ].holds_offsets = scopes_holds_offsets ( t, record_index );
	t.records [ record_index ].complete = true;
	t.records [ record_index ].defining = false;

	if ( has_vbptr ) {

		bases_find_vbptrs ( t, record_index, record_index, 0 );

		for ( int32_t i = 0; i < t.records [ record_index ].vbases.count ( ); i++ )
			bases_find_vbptrs ( t, record_index, t.records [ record_index ].vbases [ i ], t.records [ record_index ].vbase_offsets [ i ] );

	}

	scopes_primary_slots ( t, record_index );
	scopes_secondary_tables ( t, record_index );

}

void code::scopes_check_override ( translation& t, int32_t function_index, int32_t overridden ) {

	const function& one = t.functions [ function_index ];
	const char* fault = nullptr;

	if ( overridden >= 0 && ( t.functions [ overridden ].flags & FUNCTION_FINAL ) )
		fault = " is final in a base, so it cannot be overridden";
	else if ( overridden < 0 && ( one.flags & FUNCTION_OVERRIDE ) )
		fault = " is marked override, but no base has a virtual function with this name and type";
	else if ( ( one.flags & FUNCTION_FINAL ) && ( one.flags & FUNCTION_VIRTUAL ) == 0 )
		fault = " is marked final, but it is not virtual";
	else if ( overridden < 0 && ( one.flags & FUNCTION_PURE ) && ( one.flags & FUNCTION_VIRTUAL ) == 0 )
		fault = " is marked = 0, but it is not virtual";

	if ( !fault )
		return;

	stock::writer message;

	message.add ( names_letters ( t.names, one.name ) ).add ( fault );
	read_problem ( t, one.place, message );

}

int32_t code::scopes_overridden ( const translation& t, int32_t record_index, int32_t function_index ) {

	for ( int32_t index : t.records [ record_index ].bases ) {

		const record& base = t.records [ index ];

		for ( int32_t one : base.slots )
			if ( overriding_same ( t, one, function_index ) )
				return one;

		for ( int32_t one : base.table_slots )
			if ( overriding_same ( t, one, function_index ) )
				return one;

	}

	return -1;

}

int32_t code::scopes_table_end ( const record& holder, int32_t k ) {

	return k + 1 < holder.table_firsts.count ( ) ? holder.table_firsts [ k + 1 ] : holder.table_slots.count ( );

}

void code::scopes_add_table ( translation& t, int32_t record_index, int64_t offset, int32_t vbase, int32_t holder, const stock::list < int32_t >& slots, const stock::list < int64_t >& adjusts, int32_t first, int32_t end ) {

	record& made = t.records [ record_index ];

	made.table_offsets.push ( offset );
	made.table_vbases.push ( vbase );
	made.table_classes.push ( holder );
	made.table_firsts.push ( made.table_slots.count ( ) );
	made.table_symbols.push ( -1 );

	for ( int32_t i = first; i < end; i++ ) {

		made.table_slots.push ( slots [ i ] );
		made.table_adjusts.push ( adjusts.empty ( ) ? 0 : adjusts [ i ] );

	}

}

void code::scopes_secondary_tables ( translation& t, int32_t record_index ) {

	stock::list < int32_t > bases = t.records [ record_index ].bases;
	stock::list < int64_t > offsets = t.records [ record_index ].base_offsets;
	stock::list < uint8_t > virtuals = t.records [ record_index ].base_virtual;
	stock::list < int32_t > vbases = t.records [ record_index ].vbases;
	stock::list < int64_t > vbase_offsets = t.records [ record_index ].vbase_offsets;
	stock::list < int64_t > none;

	for ( int32_t b = 0; b < bases.count ( ); b++ ) {

		if ( virtuals [ b ] )
			continue;

		const record base = t.records [ bases [ b ] ];

		if ( base.vfptr != ENTITIES_NO_VFPTR && b != t.records [ record_index ].primary )
			scopes_add_table ( t, record_index, offsets [ b ] + base.vfptr, -1, bases [ b ], base.slots, none, 0, base.slots.count ( ) );

		for ( int32_t k = 0; k < base.table_offsets.count ( ); k++ )
			if ( base.table_vbases [ k ] < 0 )
				scopes_add_table ( t, record_index, offsets [ b ] + base.table_offsets [ k ], -1, base.table_classes [ k ], base.table_slots, base.table_adjusts, base.table_firsts [ k ], scopes_table_end ( base, k ) );

	}

	int32_t plain_tables = t.records [ record_index ].table_offsets.count ( );

	for ( int32_t i = 0; i < vbases.count ( ); i++ ) {

		const record base = t.records [ vbases [ i ] ];

		if ( base.vfptr != ENTITIES_NO_VFPTR )
			scopes_add_table ( t, record_index, vbase_offsets [ i ] + base.vfptr, vbases [ i ], vbases [ i ], base.slots, none, 0, base.slots.count ( ) );

		for ( int32_t k = 0; k < base.table_offsets.count ( ); k++ )
			if ( base.table_vbases [ k ] < 0 )
				scopes_add_table ( t, record_index, vbase_offsets [ i ] + base.table_offsets [ k ], vbases [ i ], base.table_classes [ k ], base.table_slots, base.table_adjusts, base.table_firsts [ k ], scopes_table_end ( base, k ) );

	}

	if ( t.records [ record_index ].table_slots.empty ( ) )
		return;

	for ( int32_t k = plain_tables; k < t.records [ record_index ].table_offsets.count ( ); k++ )
		for ( int32_t e = t.records [ record_index ].table_firsts [ k ]; e < scopes_table_end ( t.records [ record_index ], k ); e++ )
			scopes_inherit_overrider ( t, record_index, k, e );

	stock::list < int32_t > own = scopes_own_methods ( t, record_index );
	stock::list < int32_t > reported;
	stock::list < int32_t > slots;
	stock::list < int32_t > firsts;
	stock::list < int64_t > adjusts;
	record& made = t.records [ record_index ];

	for ( int32_t k = 0; k < made.table_offsets.count ( ); k++ ) {

		stock::list < int32_t > entries;
		int32_t first = made.table_firsts [ k ];
		int32_t count = scopes_table_end ( made, k ) - first;

		for ( int32_t e = 0; e < count; e++ )
			entries.push ( made.table_slots [ first + e ] );

		for ( int32_t f : own ) {

			if ( !covariant_place ( t, f, entries ) )
				continue;

			if ( made.table_vbases [ k ] >= 0 && entries.count ( ) > count && !reported.has ( f ) ) {

				read_problem ( t, t.functions [ f ].place, "a function of a virtual base cannot be overridden by one whose result has to be moved yet: the Windows class layout needs another entry in the table of that base, which is not made" );
				reported.push ( f );

			}

			if ( t.functions [ f ].this_table < 0 && !made.slots.has ( f ) && ( t.functions [ f ].flags & FUNCTION_DESTRUCTOR ) == 0 )
				t.functions [ f ].this_table = k;

		}

		firsts.push ( slots.count ( ) );

		for ( int32_t e = 0; e < entries.count ( ); e++ ) {

			bool kept = e < count && entries [ e ] == made.table_slots [ first + e ];

			slots.push ( entries [ e ] );
			adjusts.push ( kept ? made.table_adjusts [ first + e ] : made.table_offsets [ k ] );

		}

	}

	made.table_firsts = firsts;
	made.table_slots = slots;
	made.table_adjusts = adjusts;

	for ( int32_t f : own )
		if ( t.functions [ f ].flags & FUNCTION_DESTRUCTOR )
			t.functions [ f ].this_table = dynamic_destructor_base ( t, record_index );

}

void code::scopes_inherit_overrider ( translation& t, int32_t record_index, int32_t k, int32_t e ) {

	const record& holder = t.records [ record_index ];
	int32_t vbase = holder.table_vbases [ k ];
	int64_t inner = holder.table_offsets [ k ] - holder.vbase_offsets [ holder.vbases.find ( vbase ) ];
	int32_t index = e - holder.table_firsts [ k ];
	int32_t original = holder.table_slots [ e ];

	if ( t.functions [ original ].flags & FUNCTION_DESTRUCTOR )
		return;

	for ( int32_t b = 0; b < holder.bases.count ( ); b++ ) {

		const record& base = t.records [ holder.bases [ b ] ];
		int32_t at = base.vbases.find ( vbase );

		if ( holder.bases [ b ] == vbase || at < 0 )
			continue;

		for ( int32_t j = 0; j < base.table_offsets.count ( ); j++ ) {

			if ( base.table_vbases [ j ] != vbase || base.table_offsets [ j ] - base.vbase_offsets [ at ] != inner )
				continue;

			int32_t found = base.table_slots [ base.table_firsts [ j ] + index ];
			int64_t offset = 0;

			if ( found == original || !scopes_complete_offset ( t, record_index, t.functions [ found ].record, offset ) )
				continue;

			t.records [ record_index ].table_slots [ e ] = found;
			t.records [ record_index ].table_adjusts [ e ] = t.records [ record_index ].table_offsets [ k ] - offset;

			return;

		}

	}

}

int32_t code::scopes_field ( const translation& t, int32_t record_index, int32_t name ) {

	for ( int32_t index : t.records [ record_index ].fields )
		if ( t.fields [ index ].name == name )
			return index;

	for ( int32_t index : t.records [ record_index ].aliases )
		if ( t.fields [ index ].name == name )
			return index;

	return -1;

}

bool code::scopes_trivial_return ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind != type_kind::RECORD )
		return true;

	const record& made = t.records [ one.entity ];

	return ( made.size == 1 || made.size == 2 || made.size == 4 || made.size == 8 ) && scopes_open_return ( t, type );

}

bool code::scopes_open_return ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind != type_kind::RECORD )
		return true;

	const record& made = t.records [ one.entity ];

	if ( made.provided_constructor || !made.bases.empty ( ) )
		return false;

	for ( int32_t index : made.fields )
		if ( t.fields [ index ].access != ENTITIES_PUBLIC )
			return false;

	return scopes_plain ( t, type );

}

bool code::scopes_plain ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return scopes_plain ( t, one.base );

	if ( one.kind != type_kind::RECORD || one.entity < 0 )
		return true;

	const record& made = t.records [ one.entity ];

	if ( made.user_destructor || made.user_copy || made.user_assign || !made.vbases.empty ( ) || made.vfptr != ENTITIES_NO_VFPTR )
		return false;

	for ( int32_t base : made.bases )
		if ( !scopes_plain ( t, t.records [ base ].type ) )
			return false;

	for ( int32_t index : made.fields )
		if ( scopes_fixed ( t, t.fields [ index ].type ) || !scopes_plain ( t, t.fields [ index ].type ) )
			return false;

	return true;

}

bool code::scopes_fixed ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	return one.kind == type_kind::ARRAY ? scopes_fixed ( t, one.base ) : types_is_reference ( t.types, type ) || types_is_const ( t.types, type );

}

int32_t code::scopes_fixed_field ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return scopes_fixed_field ( t, one.base );

	if ( one.kind != type_kind::RECORD || one.entity < 0 || t.records [ one.entity ].user_assign )
		return -1;

	const record& made = t.records [ one.entity ];

	for ( int32_t index : made.fields )
		if ( scopes_fixed ( t, t.fields [ index ].type ) )
			return index;

	int32_t found = -1;

	for ( int32_t i = 0; i < made.bases.count ( ) && found < 0; i++ )
		found = scopes_fixed_field ( t, t.records [ made.bases [ i ] ].type );

	for ( int32_t i = 0; i < made.fields.count ( ) && found < 0; i++ )
		found = scopes_fixed_field ( t, t.fields [ made.fields [ i ] ].type );

	return found;

}