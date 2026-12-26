#include "code/compile/front/plain_c/compounds/compounds.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/plain_c/filling/filling.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

void code::c_compound_storage ( translation& t, compound_storage& storage ) {

	for ( ;; ) {

		if ( read_take ( t, KEYWORD_STATIC ) )
			storage.lasting = true;
		else if ( read_take ( t, KEYWORD_CONSTEXPR ) )
			storage.constant = true;
		else if ( !read_take ( t, KEYWORD_REGISTER ) )
			return;

	}

}

code::operand code::c_compound ( translation& t, int32_t type, const compound_storage& storage, int32_t place ) {

	operand made;

	if ( types_kind ( t.types, type ) == type_kind::ARRAY && types_at ( t.types, type ).length < 0 )
		type = types_array ( t.types, types_at ( t.types, type ).base, c_fill_length ( t, type ) );

	if ( !scopes_complete ( t, type, place ) )
		return expressions_bad ( );

	if ( storage.constant )
		type = types_qualified ( t.types, type, types_qualifiers ( t.types, type ) | TYPES_CONST );

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = type;
	made.place = place;

	if ( t.emit >= 0 && !storage.lasting && !storage.constant ) {

		init_place at;

		at.address = lower_slot ( t, stock::max ( scopes_size ( t, type ), static_cast < int64_t > ( 1 ) ), scopes_align ( t, type ) );
		made.value = at.address;

		return c_fill ( t, at, type, place ) ? made : expressions_bad ( );

	}

	stock::text name = stock::writer ( ).add ( "@compound_" ).number ( t.strings++ ).take ( );
	int32_t symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::DATA );

	t.module.symbols [ symbol ].local = true;
	made.global = symbol;

	if ( !storage.constant )
		return initialize_global ( t, symbol, type, place ) ? made : expressions_bad ( );

	int32_t index = t.variables.count ( );
	variable& held = t.variables.emplace ( );

	held.type = type;
	held.storage = storage_kind::GLOBAL;
	held.symbol = symbol;
	held.place = place;
	declarations_learn ( t, index, true );

	return initialize_global ( t, symbol, type, place ) ? expressions_variable ( t, index, place ) : expressions_bad ( );

}

code::operand code::c_generic ( translation& t ) {

	int32_t place = t.at++;

	if ( !read_expect ( t, "(" ) )
		return expressions_bad ( );

	int32_t close = read_close_of ( t, t.at - 1 );
	bool discard = t.discard;

	t.discard = true;

	operand asked = expressions_settled ( t, expressions_assignment ( t ) );
	int32_t type = expressions_is_bad ( asked ) ? 0 : types_unqualified ( t.types, types_is_record ( t.types, asked.type ) ? asked.type : convert_value ( t, asked ).type );
	int32_t chosen = -1;
	bool exact = false;

	t.discard = discard;

	while ( type != 0 && read_take_mark ( t, "," ) ) {

		bool otherwise = read_take ( t, KEYWORD_DEFAULT );
		int32_t given = otherwise ? 0 : declarations_type_id ( t );

		if ( ( !otherwise && given == 0 ) || !read_expect ( t, ":" ) )
			return expressions_bad ( );

		bool same = !otherwise && c_types_agree ( t, given, type );

		if ( same || ( otherwise && !exact ) )
			chosen = t.at;

		exact = exact || same;
		t.at = read_element_end ( t, t.at, false );

	}

	if ( type == 0 )
		return expressions_bad ( );

	if ( chosen < 0 ) {

		stock::writer message;

		message.add ( "_Generic has no choice for " );
		scopes_write_type ( t, type, message );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	t.at = chosen;

	operand made = expressions_assignment ( t );

	t.at = close;
	read_expect ( t, ")" );

	return made;

}

code::operand code::c_same_types ( translation& t ) {

	t.at++;

	if ( !read_expect ( t, "(" ) )
		return expressions_bad ( );

	int32_t one = declarations_type_id ( t );
	int32_t other = read_expect ( t, "," ) ? declarations_type_id ( t ) : 0;

	if ( one == 0 || other == 0 || !read_expect ( t, ")" ) )
		return expressions_bad ( );

	return convert_constant ( types_builtin ( type_kind::INT ), c_types_agree ( t, types_unqualified ( t.types, one ), types_unqualified ( t.types, other ) ) );

}

code::operand code::c_choose ( translation& t ) {

	operand chosen;

	t.at++;

	if ( !read_expect ( t, "(" ) || !expressions_constant ( t, chosen ) || !read_expect ( t, "," ) )
		return expressions_bad ( );

	int32_t first = t.at;
	int32_t second = read_element_end ( t, first, false ) + 1;

	t.at = chosen.number != 0 ? first : second;

	operand made = expressions_assignment ( t );

	t.at = read_element_end ( t, second, false );

	return read_expect ( t, ")" ) ? made : expressions_bad ( );

}