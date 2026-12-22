#include "code/compile/front/expressions/type_of/type_of.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"

bool code::expressions_names_entity ( const translation& t, int32_t first, int32_t end ) {

	int32_t at = first;

	if ( piece_mark ( t.tokens [ end - 1 ], ")" ) || piece_mark ( t.tokens [ end - 1 ], "]" ) )
		return false;

	while ( at < end ) {

		const piece& one = t.tokens [ at ];
		bool named = at > first && ( t.tokens [ at - 1 ].kind == token_kind::NAME || piece_mark ( t.tokens [ at - 1 ], ")" ) );

		if ( one.kind == token_kind::NAME && !named ) {

			at++;

		} else if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) ) {

			at = read_close_of ( t, at ) + 1;

		} else if ( piece_mark ( one, "<" ) && at > first && t.tokens [ at - 1 ].kind == token_kind::NAME ) {

			at = read_angle_close ( t, at ) + 1;

		} else if ( piece_mark ( one, "." ) || piece_mark ( one, "->" ) || piece_mark ( one, "::" ) ) {

			at++;

		} else {

			return false;

		}

	}

	return at == end;

}

int32_t code::expressions_value_type ( translation& t, const operand& value ) {

	if ( value.lvalue || types_kind ( t.types, value.type ) == type_kind::FUNCTION )
		return types_reference ( t.types, value.type );

	return value.kind == operand_kind::ADDRESS && !value.fresh ? types_rvalue ( t.types, value.type ) : value.type;

}

int32_t code::expressions_named_type ( translation& t, int32_t end ) {

	resolved found;

	if ( !qualify_parse ( t, found, true ) || t.at != end )
		return 0;

	if ( found.kind == symbol_kind::FIELD )
		return t.fields [ t.symbols [ found.symbol ].entity ].type;

	return found.kind == symbol_kind::VALUE || found.kind == symbol_kind::ENUMERATOR ? found.type : 0;

}

int32_t code::expressions_type_of ( translation& t, const operand& value, int32_t first, int32_t end ) {

	if ( value.kind == operand_kind::NONE && value.type == 0 )
		return 0;

	if ( value.kind == operand_kind::OVERLOADS ) {

		operand only = calls_only ( t, value );

		if ( only.kind == operand_kind::OVERLOADS )
			return 0;

		int32_t function = types_at ( t.types, only.type ).base;

		return piece_mark ( t.tokens [ first ], "&" ) ? only.type : expressions_names_entity ( t, first, end ) ? function : types_reference ( t.types, function );

	}

	return expressions_names_entity ( t, first, end ) && t.declared != 0 ? t.declared : expressions_value_type ( t, value );

}

int32_t code::expressions_asked_type ( translation& t ) {

	int32_t place = t.at;
	int32_t first = t.at + 1;
	int32_t end = read_close_of ( t, t.at );
	bool discard = t.discard;
	bool asked = t.asks_throws;
	bool angle = t.in_angle;
	int32_t type = 0;

	t.at = first;

	if ( expressions_names_entity ( t, first, end ) )
		type = expressions_named_type ( t, end );

	if ( type == 0 ) {

		t.at = first;
		t.discard = true;
		t.asks_throws = false;
		t.in_angle = false;
		t.declared = 0;

		operand value = expressions_parse ( t );

		t.discard = discard;
		t.asks_throws = asked;
		t.in_angle = angle;
		type = t.at == end ? expressions_type_of ( t, value, first, end ) : 0;

	}

	if ( type == 0 )
		read_problem ( t, place, "decltype needs an expression with a type" );

	t.at = end + 1;

	return type;

}