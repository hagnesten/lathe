#include "code/compile/front/identity/identity.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/literals/literals.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

constinit const uint8_t code::identity_order [ IDENTITY_BYTES ] = { 3, 2, 1, 0, 5, 4, 7, 6, 8, 9, 10, 11, 12, 13, 14, 15 };

bool code::identity_read ( const stock::text& given, uint8_t* out ) {

	bool wrapped = given.size ( ) == IDENTITY_LETTERS + 2 && given [ 0 ] == '{' && given [ IDENTITY_LETTERS + 1 ] == '}';
	stock::text letters = wrapped ? given.part ( 1, IDENTITY_LETTERS ) : given;
	int32_t digits = 0;

	if ( letters.size ( ) != IDENTITY_LETTERS )
		return false;

	for ( int32_t i = 0; i < IDENTITY_LETTERS; i++ ) {

		char letter = letters [ i ];

		if ( i == 8 || i == 13 || i == 18 || i == 23 ) {

			if ( letter != '-' )
				return false;

			continue;

		}

		char small = static_cast < char > ( letter | 0x20 );
		bool decimal = letter >= '0' && letter <= '9';

		if ( !decimal && ( small < 'a' || small > 'f' ) )
			return false;

		uint8_t& byte = out [ identity_order [ digits / 2 ] ];

		byte = static_cast < uint8_t > ( ( digits % 2 == 0 ? 0 : byte << 4 ) | ( decimal ? letter - '0' : small - 'a' + 10 ) );
		digits++;

	}

	return true;

}

int32_t code::identity_token ( const translation& t, int32_t type ) {

	int32_t inside = type;

	while ( types_is_pointer ( t.types, inside ) || types_is_reference ( t.types, inside ) || types_kind ( t.types, inside ) == type_kind::ARRAY )
		inside = types_at ( t.types, inside ).base;

	if ( !types_is_record ( t.types, inside ) )
		return -1;

	const record& holder = t.records [ types_at ( t.types, inside ).entity ];

	if ( holder.uuid >= 0 )
		return holder.uuid;

	int32_t found = -1;

	for ( int32_t i = 0; i < holder.arguments_count; i++ ) {

		const template_argument& argument = t.types.arguments [ holder.arguments_first + i ];
		int32_t given = argument.kind == argument_kind::TYPE ? identity_token ( t, argument.type ) : -1;

		if ( given >= 0 && found >= 0 && given != found )
			return -1;

		if ( given >= 0 )
			found = given;

	}

	return found;

}

int32_t code::identity_type ( translation& t, int32_t place ) {

	int32_t found = scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, names_intern ( t.names, "_GUID" ) );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TYPE || !types_is_record ( t.types, t.symbols [ found ].type ) || scopes_size ( t, t.symbols [ found ].type ) != IDENTITY_BYTES ) {

		read_problem ( t, place, "__uuidof needs struct _GUID; include <guiddef.h>" );

		return 0;

	}

	return types_qualified ( t.types, t.symbols [ found ].type, TYPES_CONST );

}

int32_t code::identity_variable ( translation& t, const uint8_t* bytes, int32_t type ) {

	const char* digits = "0123456789abcdef";
	stock::writer name;

	name.add ( "_GUID_" );

	for ( int32_t i = 0; i < IDENTITY_BYTES; i++ ) {

		uint8_t byte = bytes [ identity_order [ i ] ];

		if ( i == 4 || i == 6 || i == 8 || i == 10 )
			name.letter ( '_' );

		name.letter ( digits [ byte >> 4 ] ).letter ( digits [ byte & 15 ] );

	}

	int32_t known = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( known >= 0 )
		return known;

	int32_t symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
	ir_symbol& made = t.module.symbols [ symbol ];

	made.defined = true;
	made.shared = true;
	made.size = IDENTITY_BYTES;
	made.align = scopes_align ( t, type );
	made.bytes.add ( bytes, IDENTITY_BYTES );

	variable& declared = t.variables.emplace ( );

	declared.name = names_intern ( t.names, name.get ( ), name.size ( ) );
	declared.type = type;
	declared.declared = type;
	declared.storage = storage_kind::GLOBAL;
	declared.symbol = symbol;
	declared.identity = true;

	return symbol;

}

code::operand code::identity_expression ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( !read_expect ( t, "(" ) )
		return expressions_bad ( );

	int32_t guid = identity_type ( t, place );
	int32_t start = t.at;
	bool angle = t.in_angle;
	bool null = false;

	t.in_angle = false;

	int32_t type = declarations_try_type ( t );

	if ( type == 0 || !read_mark ( t, ")" ) ) {

		t.at = start;

		operand value = expressions_parse ( t );

		if ( expressions_is_bad ( value ) ) {

			t.in_angle = angle;

			return value;

		}

		type = value.type;
		null = value.kind == operand_kind::CONSTANT && value.global < 0 && value.number == 0;

	}

	t.in_angle = angle;

	if ( !read_expect ( t, ")" ) || guid == 0 )
		return expressions_bad ( );

	int32_t token = identity_token ( t, type );

	if ( token < 0 && !null ) {

		stock::writer message;

		scopes_write_type ( t, type, message );
		message.add ( " was not given a uuid by __declspec" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	uint8_t bytes [ IDENTITY_BYTES ] = { };
	stock::text given;

	if ( token >= 0 && !( string_value ( t.tokens [ token ].letters, t.tokens [ token ].size, given ) && identity_read ( given, bytes ) ) ) {

		read_problem ( t, token, "a uuid is written as 8, 4, 4, 4 and 12 hexadecimal digits with - between them" );

		return expressions_bad ( );

	}

	operand made;

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = guid;
	made.place = place;
	made.global = identity_variable ( t, bytes, guid );
	made.value = lower_live ( t ) ? lower_symbol ( t, made.global ) : -1;

	return made;

}