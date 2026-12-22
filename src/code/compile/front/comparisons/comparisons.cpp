#include "code/compile/front/comparisons/comparisons.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statements/jumps/jumps.h"
#include "code/compile/front/types/types.h"
#include "stock/memory/bytes/bytes.h"

uint32_t code::comparisons_mark ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( ( one.flags & FUNCTION_DEFAULTED ) == 0 || ( one.flags & FUNCTION_OPERATOR ) == 0 )
		return 0;

	const char* marks [ 7 ] = { "==", "!=", "<=>", "<", ">", "<=", ">=" };
	const char* name = names_letters ( t.names, one.name ) + 8;

	for ( const char* mark : marks )
		if ( stock::equal ( name, mark ) )
			return mark_of ( mark );

	return 0;

}

int32_t code::comparisons_category ( const translation& t, const char* name ) {

	int32_t known = t.std_scope < 0 ? -1 : names_find ( t.names, name, stock::length ( name ) );
	int32_t found = known < 0 ? -1 : scopes_find_here ( t, t.std_scope, known );

	return found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE ? t.symbols [ found ].type : 0;

}

int32_t code::comparisons_rank ( translation& t, int32_t type ) {

	const char* names [ 3 ] = { "partial_ordering", "weak_ordering", "strong_ordering" };
	int32_t plain = types_unqualified ( t.types, type );

	for ( int32_t i = 0; i < 3; i++ )
		if ( plain != 0 && comparisons_category ( t, names [ i ] ) == plain )
			return i;

	return -1;

}

bool code::comparisons_truth ( translation& t, const operand& given, int32_t place, int32_t& value ) {

	int32_t known = -1;

	if ( expressions_is_bad ( given ) || !convert_condition ( t, given, place, value, known ) )
		return false;

	if ( known >= 0 )
		value = lower_constant ( t, ir_type::B, known );

	return true;

}

bool code::comparisons_value ( translation& t, int32_t category, const char* name, int64_t& value ) {

	int32_t members = t.records [ types_at ( t.types, category ).entity ].members;
	int32_t found = scopes_find_here ( t, members, names_intern ( t.names, name ) );
	int64_t size = scopes_size ( t, category );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::VARIABLE || size > 8 )
		return false;

	int32_t symbol = t.variables [ t.symbols [ found ].entity ].symbol;

	if ( symbol < 0 || t.module.symbols [ symbol ].bytes.count ( ) < size )
		return false;

	value = 0;
	stock::bytes_copy ( &value, t.module.symbols [ symbol ].bytes.data ( ), size );

	return true;

}

code::operand code::comparisons_pick ( translation& t, int32_t category, int32_t equal, int32_t less, int32_t greater, int32_t place ) {

	const char* names [ 4 ] = { "equivalent", "less", "greater", "unordered" };
	int32_t whether [ 3 ] = { equal, less, greater };
	int32_t last = greater < 0 ? 2 : 3;
	int64_t bits [ 4 ] = { };
	operand made = expressions_temporary ( t, category, place );

	if ( !lower_live ( t ) )
		return made;

	for ( int32_t i = 0; i <= last; i++ ) {

		if ( comparisons_value ( t, category, names [ i ], bits [ i ] ) )
			continue;

		read_problem ( t, place, "the values of this ordering in <compare> are not the ones the standard names" );

		return expressions_bad ( );

	}

	int64_t size = scopes_size ( t, category );
	ir_type width = size == 1 ? ir_type::I8 : size == 2 ? ir_type::I16 : size == 4 ? ir_type::I32 : ir_type::I64;
	int32_t value = lower_constant ( t, width, bits [ last ] );

	for ( int32_t i = last - 1; i >= 0; i-- )
		value = lower_add ( t, ir_op::SELECT, width, whether [ i ], lower_constant ( t, width, bits [ i ] ), value );

	lower_store ( t, made.value, value );

	return made;

}

code::operand code::comparisons_order ( translation& t, const operand& given_left, const operand& given_right, int32_t place ) {

	operand left = convert_value ( t, given_left );
	operand right = convert_value ( t, given_right );
	bool partial = types_is_floating ( t.types, left.type ) || types_is_floating ( t.types, right.type );
	int32_t category = comparisons_category ( t, partial ? "partial_ordering" : "strong_ordering" );
	int32_t equal = -1;
	int32_t less = -1;
	int32_t greater = -1;

	if ( category == 0 ) {

		read_problem ( t, place, partial ? "<=> gives a std::partial_ordering here; include <compare>" : "<=> gives a std::strong_ordering here; include <compare>" );

		return expressions_bad ( );

	}

	if ( !comparisons_truth ( t, expressions_compare ( t, mark_of ( "==" ), left, right, place ), place, equal ) || !comparisons_truth ( t, expressions_compare ( t, mark_of ( "<" ), left, right, place ), place, less ) )
		return expressions_bad ( );

	if ( partial && !comparisons_truth ( t, expressions_compare ( t, mark_of ( ">" ), left, right, place ), place, greater ) )
		return expressions_bad ( );

	return comparisons_pick ( t, category, equal, less, greater, place );

}

code::operand code::comparisons_pair ( translation& t, const comparison& how, const operand& left, const operand& right ) {

	int32_t rank = comparisons_rank ( t, how.result );
	int32_t failures = t.quiet_failures;
	bool discard = t.discard;

	if ( how.mark == mark_of ( "==" ) || rank < 0 )
		return expressions_combine ( t, how.mark, left, right, how.place );

	t.quiet++;
	t.discard = true;

	bool ordered = !expressions_is_bad ( expressions_combine ( t, how.mark, left, right, how.place ) ) && t.quiet_failures == failures;

	t.discard = discard;
	t.quiet--;
	t.quiet_failures = failures;

	if ( ordered )
		return expressions_combine ( t, how.mark, left, right, how.place );

	int32_t equal = -1;
	int32_t less = -1;
	int32_t greater = -1;

	if ( !comparisons_truth ( t, expressions_combine ( t, mark_of ( "==" ), left, right, how.place ), how.place, equal ) || !comparisons_truth ( t, expressions_combine ( t, mark_of ( "<" ), left, right, how.place ), how.place, less ) )
		return expressions_bad ( );

	if ( rank == 0 && !comparisons_truth ( t, expressions_combine ( t, mark_of ( "<" ), right, left, how.place ), how.place, greater ) )
		return expressions_bad ( );

	return comparisons_pick ( t, types_unqualified ( t.types, how.result ), equal, less, greater, how.place );

}

bool code::comparisons_settle ( translation& t, int32_t function_index ) {

	if ( t.functions [ function_index ].settled )
		return t.functions [ function_index ].lacks == 0;

	const function one = t.functions [ function_index ];
	const type_entry shape = types_at ( t.types, one.type );
	int32_t owner = one.record >= 0 ? t.records [ one.record ].type : types_unqualified ( t.types, types_referred ( t.types, t.types.lists [ shape.first ] ) );
	int32_t entity = types_at ( t.types, owner ).entity;
	stock::list < object_part > parts;
	comparison how;
	int32_t rank = 2;
	int32_t lacks = t.records [ entity ].is_union ? owner : 0;
	int32_t failures = t.quiet_failures;
	bool discard = t.discard;

	t.functions [ function_index ].settled = true;
	how.mark = comparisons_mark ( t, function_index );
	how.result = closures_has_auto ( t, shape.base ) ? 0 : shape.base;
	how.place = one.place;
	t.quiet++;
	t.discard = true;

	if ( how.mark == mark_of ( "==" ) || how.mark == mark_of ( "<=>" ) ) {

		initialize_parts ( t, entity, parts );

	} else {

		how.mark = how.mark == mark_of ( "!=" ) ? mark_of ( "==" ) : mark_of ( "<=>" );
		how.result = 0;
		parts.emplace ( ).type = owner;

	}

	for ( int32_t i = 0; i < parts.count ( ) && lacks == 0; i++ ) {

		operand part;

		part.kind = operand_kind::ADDRESS;
		part.lvalue = true;
		part.type = types_qualified ( t.types, parts [ i ].type, TYPES_CONST );
		part.bits = parts [ i ].bits;

		while ( types_kind ( t.types, part.type ) == type_kind::ARRAY )
			part.type = types_at ( t.types, part.type ).base;

		operand made = types_is_reference ( t.types, part.type ) ? expressions_bad ( ) : comparisons_pair ( t, how, part, part );
		bool fine = !expressions_is_bad ( made ) && t.quiet_failures == failures;

		if ( fine && how.mark == mark_of ( "<=>" ) ) {

			int32_t given = comparisons_rank ( t, made.type );

			rank = given < rank ? given : rank;
			fine = how.result != 0 ? overloads_fit ( t, made, how.result ).rank != CONVERT_NONE : given >= 0;

		}

		lacks = fine ? 0 : types_unqualified ( t.types, part.type );

	}

	t.quiet--;
	t.quiet_failures = failures;
	t.discard = discard;
	t.functions [ function_index ].lacks = lacks;

	if ( lacks == 0 && closures_has_auto ( t, shape.base ) ) {

		const char* names [ 3 ] = { "partial_ordering", "weak_ordering", "strong_ordering" };
		stock::list < int32_t > parameters;
		int32_t category = comparisons_category ( t, names [ rank ] );

		parameters.add ( t.types.lists.data ( ) + shape.first, shape.count );
		t.functions [ function_index ].type = types_function ( t.types, category, parameters.data ( ), parameters.count ( ), false, shape.qualifiers );

		if ( category == 0 )
			t.functions [ function_index ].lacks = owner;

	}

	return t.functions [ function_index ].lacks == 0;

}

void code::comparisons_check ( translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];
	const type_entry shape = types_at ( t.types, one.type );

	if ( comparisons_mark ( t, function_index ) == mark_of ( "<=>" ) || types_kind ( t.types, shape.base ) == type_kind::BOOL )
		return;

	stock::writer message;

	message.add ( "a defaulted " ).add ( names_letters ( t.names, one.name ) ).add ( " returns bool" );
	read_problem ( t, one.place, message );

}

void code::comparisons_refuse ( translation& t, int32_t function_index, int32_t place ) {

	const function& one = t.functions [ function_index ];
	stock::writer message;

	message.add ( names_letters ( t.names, one.name ) ).add ( " is deleted, because values of type " );
	scopes_write_type ( t, one.lacks, message );
	message.add ( " do not compare that way" );
	read_problem ( t, place, message );

}

void code::comparisons_part ( translation& t, const comparison& how, const operand& left, const operand& right ) {

	const type_entry shape = types_at ( t.types, left.type );
	int32_t mark = cleanup_mark ( t );

	if ( shape.kind == type_kind::ARRAY ) {

		int32_t counter = lower_slot ( t, 8, 8 );
		int32_t head = lower_block ( t );
		int32_t body = lower_block ( t );
		int32_t done = lower_block ( t );

		lower_store ( t, counter, lower_constant ( t, ir_type::I64, 0 ) );
		lower_jump ( t, head );
		lower_enter ( t, head );
		lower_branch ( t, lower_add ( t, ir_op::LT_U, ir_type::B, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, shape.length ) ), body, done );
		lower_enter ( t, body );

		int32_t offset = lower_add ( t, ir_op::MUL, ir_type::I64, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, scopes_size ( t, shape.base ) ) );
		operand a = left;
		operand b = right;

		a.type = shape.base;
		a.value = lower_add ( t, ir_op::ADD, ir_type::I64, left.value, offset );
		b.type = shape.base;
		b.value = lower_add ( t, ir_op::ADD, ir_type::I64, right.value, offset );
		comparisons_part ( t, how, a, b );
		lower_store ( t, counter, lower_add ( t, ir_op::ADD, ir_type::I64, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, 1 ) ) );
		lower_jump ( t, head );
		lower_enter ( t, done );

		return;

	}

	bool equals = how.mark == mark_of ( "==" );
	operand made = comparisons_pair ( t, how, left, right );
	operand same = equals ? made : expressions_combine ( t, mark_of ( "==" ), made, convert_constant ( types_builtin ( type_kind::INT ), 0 ), how.place );
	int32_t value = -1;

	if ( !comparisons_truth ( t, same, how.place, value ) )
		return;

	int32_t differ = lower_block ( t );
	int32_t next = lower_block ( t );

	lower_branch ( t, value, next, differ );
	lower_enter ( t, differ );
	statements_return_value ( t, equals ? convert_bool ( false ) : made, -1, mark, how.place );
	lower_enter ( t, next );
	cleanup_flush ( t, mark, how.place );

}

void code::comparisons_write ( translation& t, int32_t function_index ) {

	const function one = t.functions [ function_index ];
	uint32_t mark = comparisons_mark ( t, function_index );
	int32_t last = t.variables.count ( ) - 1;
	operand right = expressions_variable ( t, last, one.place );
	operand left;
	comparison how;

	if ( calls_is_member ( t, function_index ) ) {

		left.kind = operand_kind::ADDRESS;
		left.lvalue = true;
		left.type = types_at ( t.types, t.emissions [ t.emit ].this_type ).base;
		left.value = t.emissions [ t.emit ].this_value;
		left.place = one.place;

	} else {

		left = expressions_variable ( t, last - 1, one.place );

	}

	how.result = t.emissions [ t.emit ].result_type;
	how.place = one.place;
	how.mark = mark;

	if ( mark != mark_of ( "==" ) && mark != mark_of ( "<=>" ) ) {

		operand made = expressions_combine ( t, mark == mark_of ( "!=" ) ? mark_of ( "==" ) : mark_of ( "<=>" ), left, right, one.place );

		made = mark == mark_of ( "!=" ) ? expressions_unary_operation ( t, mark_of ( "!" ), made, one.place ) : expressions_combine ( t, mark, made, convert_constant ( types_builtin ( type_kind::INT ), 0 ), one.place );
		statements_return_value ( t, made, -1, 0, one.place );

		return;

	}

	stock::list < object_part > parts;

	initialize_parts ( t, types_at ( t.types, types_unqualified ( t.types, left.type ) ).entity, parts );

	for ( const object_part& part : parts ) {

		operand a = left;

		a.type = types_qualified ( t.types, part.type, TYPES_CONST );
		a.value = lower_offset ( t, left.value, part.offset );
		a.bits = part.bits;

		operand b = a;

		b.value = lower_offset ( t, right.value, part.offset );
		comparisons_part ( t, how, a, b );

	}

	if ( mark == mark_of ( "==" ) ) {

		statements_return_value ( t, convert_bool ( true ), -1, 0, one.place );

		return;

	}

	int32_t category = comparisons_rank ( t, how.result ) >= 0 ? types_unqualified ( t.types, how.result ) : comparisons_category ( t, "strong_ordering" );
	int32_t yes = lower_constant ( t, ir_type::B, 1 );

	statements_return_value ( t, comparisons_pick ( t, category, yes, yes, -1, one.place ), -1, 0, one.place );

}

void code::comparisons_imply_equal ( translation& t, int32_t record_index ) {

	int32_t name = names_intern ( t.names, "operator==" );
	int32_t order = names_intern ( t.names, "operator<=>" );
	int32_t homes [ 2 ] = { t.records [ record_index ].members, scopes_enclosing_namespace ( t, t.records [ record_index ].scope ) };
	stock::list < int32_t > orders;

	for ( int32_t home : homes ) {

		for ( int32_t walk = scopes_head ( t, home, name ); walk >= 0; walk = t.symbols [ walk ].next )
			if ( home == homes [ 0 ] || t.symbols [ walk ].friend_of == record_index )
				return;

		for ( int32_t walk = scopes_head ( t, home, order ); walk >= 0; walk = t.symbols [ walk ].next )
			if ( t.symbols [ walk ].kind == symbol_kind::FUNCTION && ( home == homes [ 0 ] || t.symbols [ walk ].friend_of == record_index ) && comparisons_mark ( t, t.symbols [ walk ].entity ) != 0 )
				orders.push ( walk );

	}

	for ( int32_t from : orders ) {

		const symbol shown = t.symbols [ from ];
		function made = t.functions [ shown.entity ];
		const type_entry shape = types_at ( t.types, made.type );
		stock::list < int32_t > parameters;

		parameters.add ( t.types.lists.data ( ) + shape.first, shape.count );
		made.name = name;
		made.spelled_result = types_builtin ( type_kind::BOOL );
		made.type = types_function ( t.types, types_builtin ( type_kind::BOOL ), parameters.data ( ), parameters.count ( ), false, shape.qualifiers );
		t.functions.push ( made );

		int32_t declared = scopes_declare ( t, shown.scope, name, symbol_kind::FUNCTION );

		t.symbols [ declared ].entity = t.functions.count ( ) - 1;
		t.symbols [ declared ].type = made.type;
		t.symbols [ declared ].friend_of = shown.friend_of;

	}

}