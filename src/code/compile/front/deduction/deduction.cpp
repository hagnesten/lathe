#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/constraints/constraints.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/lambdas/lambdas.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/calls/calls.h"
#include "stock/memory/bytes/bytes.h"

bool code::deduction_type ( translation& t, int32_t pattern, int32_t actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	if ( !read_step ( t ) )
		return false;

	const type_entry p = types_at ( t.types, pattern );

	if ( !p.dependent )
		return pattern == actual;

	const type_entry a = types_at ( t.types, actual );

	switch ( p.kind ) {

		case type_kind::PARAM: {

			int32_t index = p.entity;
			int32_t target = actual;

			if ( index < 0 || index >= bound.count ( ) )
				return false;

			if ( p.qualifiers != 0 ) {

				uint8_t held = types_qualifiers ( t.types, actual );

				if ( ( held & p.qualifiers ) != p.qualifiers && ( t.ordering || a.kind != type_kind::PARAM ) )
					return false;

				target = types_qualified ( t.types, types_unqualified ( t.types, actual ), static_cast < uint8_t > ( held & ~p.qualifiers ) );

			}

			if ( known [ index ] )
				return bound [ index ].kind == argument_kind::TYPE && bound [ index ].type == target;

			bound [ index ].kind = argument_kind::TYPE;
			bound [ index ].type = target;
			known [ index ] = 1;

			return true;

		}

		case type_kind::POINTER:
		case type_kind::REFERENCE:
		case type_kind::RVALUE:

			if ( a.kind != p.kind || a.qualifiers != p.qualifiers )
				return false;

			return deduction_type ( t, p.base, a.base, bound, known );

		case type_kind::MEMBER:

			return a.kind == type_kind::MEMBER && a.qualifiers == p.qualifiers && deduction_type ( t, p.entity, a.entity, bound, known ) && deduction_type ( t, p.base, a.base, bound, known );

		case type_kind::ARRAY:

			if ( a.kind != type_kind::ARRAY || !deduction_length ( t.types, p.length, a.length, bound, known ) )
				return false;

			return deduction_type ( t, p.base, a.base, bound, known );

		case type_kind::SIZED:

			return a.kind == type_kind::SIZED && a.count == p.count && deduction_length ( t.types, p.length, a.length, bound, known );

		case type_kind::FUNCTION: {

			uint8_t ignored = p.length != 0 ? TYPES_NOEXCEPT : 0;

			if ( a.kind != type_kind::FUNCTION || a.variadic != p.variadic || ( a.qualifiers & ~ignored ) != ( p.qualifiers & ~ignored ) )
				return false;

			if ( p.length <= TYPES_LENGTH_PARAM ) {

				template_argument holds;

				holds.kind = a.length <= TYPES_LENGTH_PARAM ? argument_kind::VALUE_PARAM : argument_kind::VALUE;
				holds.type = types_builtin ( type_kind::BOOL );
				holds.value = a.length <= TYPES_LENGTH_PARAM ? TYPES_LENGTH_PARAM - a.length : ( a.qualifiers & TYPES_NOEXCEPT ) != 0;

				if ( !deduction_settle_one ( static_cast < int32_t > ( TYPES_LENGTH_PARAM - p.length ), holds, bound, known ) )
					return false;

			}

			if ( !deduction_type ( t, p.base, a.base, bound, known ) )
				return false;

			stock::list < template_argument > wanted;
			stock::list < template_argument > given;

			for ( int32_t i = 0; i < p.count; i++ )
				wanted.emplace ( ).type = t.types.lists [ p.first + i ];

			for ( int32_t i = 0; i < a.count; i++ )
				given.emplace ( ).type = t.types.lists [ a.first + i ];

			if ( !wanted.empty ( ) ) {

				stock::list < int32_t > packs;

				deduction_packs ( t, wanted.back ( ).type, packs );
				wanted.back ( ).expands = !packs.empty ( );

			}

			return deduction_arguments ( t, wanted.data ( ), p.count, given.data ( ), a.count, bound, known );

		}

		case type_kind::TEMPLATE_ID: {

			stock::list < template_argument > pattern_arguments;

			pattern_arguments.add ( t.types.arguments.data ( ) + p.first, p.count );

			if ( t.templates [ p.entity ].parameter >= 0 )
				return a.qualifiers == p.qualifiers && deduction_template ( t, t.templates [ p.entity ].parameter, pattern_arguments, a, bound, known );

			if ( a.kind == type_kind::TEMPLATE_ID ) {

				if ( a.entity != p.entity || a.qualifiers != p.qualifiers )
					return false;

				stock::list < template_argument > actual_arguments;

				actual_arguments.add ( t.types.arguments.data ( ) + a.first, a.count );

				return deduction_arguments ( t, pattern_arguments.data ( ), pattern_arguments.count ( ), actual_arguments.data ( ), actual_arguments.count ( ), bound, known );

			}

			if ( a.kind != type_kind::RECORD || a.qualifiers != p.qualifiers || a.entity < 0 || t.records [ a.entity ].template_index != p.entity )
				return false;

			stock::list < template_argument > actual_arguments;

			actual_arguments.add ( t.types.arguments.data ( ) + t.records [ a.entity ].arguments_first, t.records [ a.entity ].arguments_count );

			return deduction_arguments ( t, pattern_arguments.data ( ), pattern_arguments.count ( ), actual_arguments.data ( ), actual_arguments.count ( ), bound, known );

		}

		case type_kind::DEPENDENT:

			return true;

		default:

			return pattern == actual;

	}

}

bool code::deduction_template ( translation& t, int32_t parameter, const stock::list < template_argument >& pattern, const type_entry& actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	bool of_class = actual.kind == type_kind::RECORD && t.records [ actual.entity ].template_index >= 0;

	if ( ( !of_class && actual.kind != type_kind::TEMPLATE_ID ) || parameter >= bound.count ( ) )
		return false;

	int32_t chosen = of_class ? t.records [ actual.entity ].template_index : actual.entity;
	int32_t first = of_class ? t.records [ actual.entity ].arguments_first : actual.first;
	int32_t count = of_class ? t.records [ actual.entity ].arguments_count : actual.count;
	stock::list < template_argument > given;

	if ( known [ parameter ] && ( bound [ parameter ].kind != argument_kind::TEMPLATE || bound [ parameter ].value != chosen ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		const template_argument& one = t.types.arguments [ first + i ];

		if ( one.kind == argument_kind::PACK )
			given.add ( t.types.arguments.data ( ) + one.first, one.count );
		else
			given.push ( one );

	}

	bound [ parameter ] = template_argument ( );
	bound [ parameter ].kind = argument_kind::TEMPLATE;
	bound [ parameter ].value = chosen;
	known [ parameter ] = 1;

	return deduction_arguments ( t, pattern.data ( ), pattern.count ( ), given.data ( ), given.count ( ), bound, known );

}

bool code::deduction_length ( const type_table& table, int64_t pattern, int64_t actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	if ( pattern > TYPES_LENGTH_PARAM )
		return pattern == actual || pattern == TYPES_LENGTH_DEPENDENT;

	int32_t index = static_cast < int32_t > ( TYPES_LENGTH_PARAM - pattern );

	if ( index >= bound.count ( ) || actual == TYPES_LENGTH_OPEN )
		return false;

	if ( known [ index ] )
		return bound [ index ].value == actual;

	bound [ index ].kind = actual < 0 ? argument_kind::VALUE_PARAM : argument_kind::VALUE;
	bound [ index ].type = types_size_type ( table );
	bound [ index ].value = actual < 0 ? TYPES_LENGTH_PARAM - actual : actual;
	known [ index ] = 1;

	return true;

}

bool code::deduction_settle ( translation& t, int32_t template_index, stock::list < template_argument >& bound ) {

	for ( int32_t i = 0; i < bound.count ( ); i++ ) {

		if ( templates_unsettled ( bound [ i ].kind ) && !templates_settle_value ( t, template_index, i, bound, bound [ i ], t.at ) )
			return false;

	}

	return true;

}

bool code::deduction_settle_one ( int32_t parameter, const template_argument& actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	if ( parameter < 0 || parameter >= bound.count ( ) )
		return false;

	if ( known [ parameter ] && ( bound [ parameter ].kind != actual.kind || bound [ parameter ].value != actual.value ) )
		return false;

	bound [ parameter ] = actual;
	known [ parameter ] = 1;

	return true;

}

bool code::deduction_arguments ( translation& t, const template_argument* pattern, int32_t pattern_count, const template_argument* actual, int32_t actual_count, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	bool expands = pattern_count > 0 && pattern [ pattern_count - 1 ].expands;
	int32_t fixed = expands ? pattern_count - 1 : pattern_count;

	if ( expands ? actual_count < fixed : actual_count != fixed )
		return false;

	for ( int32_t i = 0; i < fixed; i++ ) {

		const template_argument& p = pattern [ i ];
		const template_argument& a = actual [ i ];

		if ( a.expands )
			return false;

		if ( p.kind == argument_kind::TYPE ) {

			if ( a.kind != argument_kind::TYPE || !deduction_type ( t, p.type, a.type, bound, known ) )
				return false;

		} else if ( p.kind == argument_kind::VALUE || p.kind == argument_kind::OBJECT ) {

			if ( a.kind != p.kind || a.value != p.value )
				return false;

		} else if ( p.kind == argument_kind::VALUE_PARAM ) {

			bool value = a.kind == argument_kind::VALUE || a.kind == argument_kind::OBJECT || a.kind == argument_kind::VALUE_PARAM || a.kind == argument_kind::EXPRESSION;

			if ( !value || !deduction_settle_one ( static_cast < int32_t > ( p.value ), a, bound, known ) )
				return false;

			if ( a.kind != argument_kind::EXPRESSION && types_is_dependent ( t.types, p.type ) && !closures_has_auto ( t, p.type ) && !deduction_type ( t, p.type, a.type, bound, known ) )
				return false;

		} else if ( p.kind == argument_kind::TEMPLATE ) {

			int32_t parameter = t.templates [ static_cast < int32_t > ( p.value ) ].parameter;

			if ( a.kind != argument_kind::TEMPLATE || ( parameter < 0 ? a.value != p.value : !deduction_settle_one ( parameter, a, bound, known ) ) )
				return false;

		} else if ( p.kind == argument_kind::PACK ) {

			if ( a.kind != argument_kind::PACK )
				return false;

			stock::list < template_argument > inner_pattern;
			stock::list < template_argument > inner_actual;

			inner_pattern.add ( t.types.arguments.data ( ) + p.first, p.count );
			inner_actual.add ( t.types.arguments.data ( ) + a.first, a.count );

			if ( !deduction_arguments ( t, inner_pattern.data ( ), inner_pattern.count ( ), inner_actual.data ( ), inner_actual.count ( ), bound, known ) )
				return false;

		}

	}

	if ( !expands )
		return true;

	template_argument each = pattern [ fixed ];
	deduced_packs gathered;

	each.expands = false;
	deduction_packs_of ( t, each, gathered.packs );

	for ( int32_t i = fixed; i < actual_count; i++ ) {

		stock::list < template_argument > local = bound;
		stock::list < uint8_t > local_known = known;
		template_argument one = actual [ i ];

		one.expands = false;

		for ( int32_t pack : gathered.packs )
			local_known [ pack ] = 0;

		if ( !deduction_arguments ( t, &each, 1, &one, 1, local, local_known ) || !deduction_element ( gathered, local, local_known, bound, known ) )
			return false;

	}

	return deduction_gather ( t, gathered, bound, known );

}

bool code::deduction_pattern ( translation& t, int32_t partial, stock::list < template_argument >& out ) {

	replay_state before;
	stock::list < template_argument > raw;

	templates_save ( t, before );
	t.current = templates_bind_placeholders ( t, partial, nullptr, nullptr );
	t.at = t.templates [ partial ].pattern_first - 1;
	t.pattern = true;
	t.discard = true;

	bool fine = templates_argument_list ( t, raw ) && templates_normalize ( t, t.templates [ partial ].primary, raw, out, t.templates [ partial ].place );

	templates_restore ( t, before );

	return fine;

}

bool code::deduction_more_special ( translation& t, int32_t a, int32_t b ) {

	stock::list < template_argument > pattern_a;
	stock::list < template_argument > pattern_b;

	if ( !deduction_pattern ( t, a, pattern_a ) || !deduction_pattern ( t, b, pattern_b ) )
		return false;

	stock::list < template_argument > bound;
	stock::list < uint8_t > known;

	bound.resize ( t.templates [ b ].parameters.count ( ) );
	known.fill ( t.templates [ b ].parameters.count ( ), 0 );

	bool b_takes_a = deduction_arguments ( t, pattern_b.data ( ), pattern_b.count ( ), pattern_a.data ( ), pattern_a.count ( ), bound, known );

	bound.clear ( );
	bound.resize ( t.templates [ a ].parameters.count ( ) );
	known.fill ( t.templates [ a ].parameters.count ( ), 0 );

	bool a_takes_b = deduction_arguments ( t, pattern_a.data ( ), pattern_a.count ( ), pattern_b.data ( ), pattern_b.count ( ), bound, known );

	if ( b_takes_a != a_takes_b )
		return b_takes_a;

	return b_takes_a && constraints_order_templates ( t, a, b ) > 0;

}

int32_t code::deduction_choose_partial ( translation& t, int32_t primary, const template_argument* arguments, int32_t count, stock::list < template_argument >& bound ) {

	int32_t best = -1;
	stock::list < int32_t > partials = t.templates [ primary ].partials;

	for ( int32_t partial : partials ) {

		stock::list < template_argument > pattern;
		stock::list < template_argument > found;
		stock::list < uint8_t > known;
		int32_t wanted = t.templates [ partial ].parameters.count ( );

		if ( !deduction_pattern ( t, partial, pattern ) )
			continue;

		found.resize ( wanted );
		known.fill ( wanted, 0 );

		if ( !deduction_arguments ( t, pattern.data ( ), pattern.count ( ), arguments, count, found, known ) )
			continue;

		bool complete = true;

		for ( uint8_t one : known )
			complete = complete && one != 0;

		if ( !complete )
			continue;

		int32_t failures = t.quiet_failures;

		t.quiet++;

		bool settled = deduction_settle ( t, partial, found );

		t.quiet--;
		t.quiet_failures = failures;

		if ( !settled )
			continue;

		if ( t.templates [ partial ].checks && !deduction_fits ( t, partial, found, arguments, count ) )
			continue;

		if ( !concepts_template_holds ( t, partial, found.data ( ), found.count ( ), t.templates [ partial ].place ) )
			continue;

		if ( best >= 0 && !deduction_more_special ( t, partial, best ) )
			continue;

		best = partial;
		bound = stock::move ( found );

	}

	return best;

}

bool code::deduction_fits ( translation& t, int32_t partial, const stock::list < template_argument >& bound, const template_argument* arguments, int32_t count ) {

	replay_state before;
	stock::list < template_argument > raw;
	stock::list < template_argument > made;
	int32_t failures = t.quiet_failures;
	templates_save ( t, before );
	t.current = templates_bind ( t, partial, bound.data ( ), bound.count ( ) );
	t.at = t.templates [ partial ].pattern_first - 1;
	t.pattern = false;
	t.discard = true;
	t.quiet++;
	bool fine = templates_argument_list ( t, raw ) && templates_normalize ( t, t.templates [ partial ].primary, raw, made, t.templates [ partial ].place ) && t.quiet_failures == failures;
	t.quiet--;
	t.quiet_failures = failures;
	templates_restore ( t, before );

	return fine && types_same_arguments ( t.types, made.data ( ), made.count ( ), arguments, count );

}

void code::deduction_packs ( translation& t, int32_t type, stock::list < int32_t >& out ) {

	const type_entry one = types_at ( t.types, type );

	if ( !one.dependent )
		return;

	if ( one.kind == type_kind::PARAM ) {

		if ( one.variadic && !out.has ( one.entity ) )
			out.push ( one.entity );

	} else if ( one.kind == type_kind::TEMPLATE_ID ) {

		if ( t.templates [ one.entity ].variadic && !out.has ( t.templates [ one.entity ].parameter ) )
			out.push ( t.templates [ one.entity ].parameter );

		for ( int32_t i = 0; i < one.count; i++ )
			deduction_packs_of ( t, t.types.arguments [ one.first + i ], out );

	} else if ( one.kind != type_kind::DEPENDENT ) {

		deduction_packs ( t, one.base, out );

		if ( one.kind == type_kind::MEMBER )
			deduction_packs ( t, one.entity, out );

		for ( int32_t i = 0; one.kind == type_kind::FUNCTION && i < one.count - 1; i++ )
			deduction_packs ( t, t.types.lists [ one.first + i ], out );

	}

}

void code::deduction_packs_of ( translation& t, const template_argument& argument, stock::list < int32_t >& out ) {

	if ( argument.expands )
		return;

	if ( argument.kind == argument_kind::TYPE ) {

		deduction_packs ( t, argument.type, out );

	} else if ( argument.kind == argument_kind::PACK ) {

		for ( int32_t i = 0; i < argument.count; i++ )
			deduction_packs_of ( t, t.types.arguments [ argument.first + i ], out );

	} else if ( argument.kind == argument_kind::TEMPLATE ) {

		const template_entry& named = t.templates [ static_cast < int32_t > ( argument.value ) ];

		if ( named.variadic && !out.has ( named.parameter ) )
			out.push ( named.parameter );

	} else if ( argument.pack && argument.kind == argument_kind::VALUE_PARAM && !out.has ( static_cast < int32_t > ( argument.value ) ) ) {

		out.push ( static_cast < int32_t > ( argument.value ) );

	}

}

bool code::deduction_element ( deduced_packs& gathered, const stock::list < template_argument >& local, const stock::list < uint8_t >& local_known, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	for ( int32_t pack : gathered.packs ) {

		if ( !local_known [ pack ] )
			return false;

		gathered.elements.push ( local [ pack ] );

	}

	for ( int32_t i = 0; i < bound.count ( ); i++ ) {

		if ( known [ i ] || !local_known [ i ] || gathered.packs.has ( i ) )
			continue;

		bound [ i ] = local [ i ];
		known [ i ] = 1;

	}

	return true;

}

bool code::deduction_gather ( translation& t, const deduced_packs& gathered, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	int32_t packs = gathered.packs.count ( );

	for ( int32_t i = 0; i < packs; i++ ) {

		int32_t index = gathered.packs [ i ];
		stock::list < template_argument > elements;

		for ( int32_t k = i; k < gathered.elements.count ( ); k += packs )
			elements.push ( gathered.elements [ k ] );

		if ( known [ index ] && !types_same_arguments ( t.types, t.types.arguments.data ( ) + bound [ index ].first, bound [ index ].count, elements.data ( ), elements.count ( ) ) )
			return false;

		bound [ index ] = template_argument ( );
		bound [ index ].kind = argument_kind::PACK;
		bound [ index ].first = types_store_arguments ( t.types, elements.data ( ), elements.count ( ) );
		bound [ index ].count = elements.count ( );
		known [ index ] = 1;

	}

	return true;

}

int32_t code::deduction_widened ( translation& t, int32_t pattern, int32_t actual ) {

	const type_entry p = types_at ( t.types, pattern );
	const type_entry a = types_at ( t.types, actual );

	if ( p.kind != type_kind::POINTER || a.kind != type_kind::POINTER )
		return actual;

	int32_t inner = types_qualified ( t.types, deduction_widened ( t, p.base, a.base ), types_qualifiers ( t.types, p.base ) );

	return types_qualified ( t.types, types_pointer ( t.types, inner ), a.qualifiers );

}

bool code::deduction_class ( translation& t, int32_t pattern, int32_t actual, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	stock::list < template_argument > bound_before = bound;
	stock::list < uint8_t > known_before = known;

	if ( deduction_type ( t, pattern, actual, bound, known ) )
		return true;

	if ( types_is_pointer ( t.types, pattern ) && types_is_pointer ( t.types, actual ) ) {

		pattern = types_at ( t.types, pattern ).base;
		actual = types_at ( t.types, actual ).base;

	}

	if ( types_kind ( t.types, pattern ) != type_kind::TEMPLATE_ID || !types_is_record ( t.types, actual ) )
		return false;

	uint8_t qualifiers = types_qualifiers ( t.types, actual );
	stock::list < int32_t > classes;
	int32_t found = 0;

	instances_finish ( t, types_unqualified ( t.types, actual ) );
	classes.push ( types_at ( t.types, actual ).entity );

	for ( int32_t i = 0; i < classes.count ( ); i++ ) {

		for ( int32_t base : t.records [ classes [ i ] ].bases ) {

			int32_t type = t.records [ base ].type;
			stock::list < template_argument > bound_here = bound_before;
			stock::list < uint8_t > known_here = known_before;

			classes.push ( base );

			if ( type == found || !deduction_type ( t, pattern, types_qualified ( t.types, type, qualifiers ), bound_here, known_here ) )
				continue;

			if ( found != 0 )
				return false;

			found = type;
			bound = bound_here;
			known = known_here;

		}

	}

	return found != 0;

}

bool code::deduction_argument ( translation& t, int32_t pattern, const operand& argument, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	if ( !deduction_reaches ( t, pattern ) )
		return true;

	if ( argument.kind == operand_kind::BRACED )
		return lists_deduce ( t, pattern, argument, bound, known );

	if ( argument.kind == operand_kind::OVERLOADS ) {

		operand only = expressions_settled ( t, argument );

		return only.kind == operand_kind::OVERLOADS || deduction_argument ( t, pattern, only, bound, known );

	}

	int32_t actual = argument.type;
	bool converts = !types_is_reference ( t.types, pattern ) || types_is_const ( t.types, types_referred ( t.types, pattern ) );

	if ( types_is_reference ( t.types, pattern ) ) {

		int32_t inner = types_at ( t.types, pattern ).base;

		if ( types_kind ( t.types, pattern ) == type_kind::RVALUE && types_kind ( t.types, inner ) == type_kind::PARAM && types_at ( t.types, inner ).qualifiers == 0 && argument.lvalue )
			actual = types_reference ( t.types, actual );

		uint8_t stripped = types_qualifiers ( t.types, inner );

		if ( stripped != 0 && !types_is_reference ( t.types, actual ) )
			actual = types_qualified ( t.types, types_unqualified ( t.types, actual ), static_cast < uint8_t > ( types_qualifiers ( t.types, actual ) & ~stripped ) );

		pattern = types_unqualified ( t.types, inner );

	} else {

		const type_entry given = types_at ( t.types, actual );

		if ( given.kind == type_kind::ARRAY )
			actual = types_pointer ( t.types, given.base );
		else if ( given.kind == type_kind::FUNCTION )
			actual = types_pointer ( t.types, actual );
		else
			actual = types_unqualified ( t.types, actual );

		pattern = types_unqualified ( t.types, pattern );

	}

	const type_entry wanted = types_at ( t.types, pattern );

	if ( ( wanted.kind == type_kind::POINTER || wanted.kind == type_kind::MEMBER ) && types_kind ( t.types, wanted.base ) == type_kind::FUNCTION && types_at ( t.types, wanted.base ).length == 0 && types_throwing ( t.types, pattern ) == pattern )
		actual = types_throwing ( t.types, actual );

	return deduction_class ( t, pattern, converts ? deduction_widened ( t, pattern, actual ) : actual, bound, known );

}

bool code::deduction_function_pattern ( translation& t, int32_t template_index, const template_argument* known, const uint8_t* is_known, int32_t& type, int32_t& pack_position, int32_t* needed ) {

	replay_state before;
	specifiers given;
	declarator named;

	templates_save ( t, before );
	t.current = templates_bind_placeholders ( t, template_index, known, is_known );
	t.at = t.templates [ template_index ].first;
	t.pattern = true;
	t.discard = true;

	if ( t.templates [ template_index ].is_lambda )
		t.packs = t.records [ t.templates [ template_index ].record ].packs;

	bool fine = t.templates [ template_index ].is_lambda ? lambdas_signature ( t, given, named ) : declarations_signature ( t, given, named );

	type = named.type;
	pack_position = named.deduced_pack;

	for ( int32_t i = 0; needed && i < named.parameter_types.count ( ); i++ )
		if ( i != pack_position && ( i >= named.defaults_first.count ( ) || named.defaults_first [ i ] < 0 ) )
			*needed = i + 1;

	templates_restore ( t, before );

	return fine && types_kind ( t.types, type ) == type_kind::FUNCTION;

}

int32_t code::deduction_function ( translation& t, int32_t template_index, const template_argument* explicit_arguments, int32_t explicit_count, const operand* arguments, int32_t count, int32_t place ) {

	stock::list < template_argument > bound;

	if ( !deduction_bind ( t, template_index, explicit_arguments, explicit_count, arguments, count, bound ) || !concepts_template_holds ( t, template_index, bound.data ( ), bound.count ( ), place ) )
		return -1;

	return instances_function ( t, template_index, bound.data ( ), bound.count ( ), place );

}

int32_t code::deduction_by_type ( translation& t, int32_t template_index, const template_argument* explicit_arguments, int32_t explicit_count, const operand* arguments, int32_t count, int32_t function_type, int32_t place ) {

	stock::list < template_argument > bound;
	stock::list < uint8_t > known;
	int32_t failures = t.quiet_failures;
	int32_t type = 0;
	int32_t pack_position = -1;
	int32_t made = -1;

	t.quiet++;

	bool fine = deduction_match ( t, template_index, explicit_arguments, explicit_count, arguments, count, bound, known ) && deduction_function_pattern ( t, template_index, bound.data ( ), known.data ( ), type, pack_position );

	fine = fine && deduction_type ( t, types_at ( t.types, type ).base, types_at ( t.types, function_type ).base, bound, known ) && deduction_defaults ( t, template_index, bound, known );

	if ( fine && concepts_template_holds ( t, template_index, bound.data ( ), bound.count ( ), place ) )
		made = instances_function ( t, template_index, bound.data ( ), bound.count ( ), place );

	t.quiet--;
	fine = t.quiet_failures == failures;
	t.quiet_failures = failures;

	return fine ? made : -1;

}

int32_t code::deduction_conversion ( translation& t, int32_t template_index, int32_t target ) {

	stock::list < template_argument > bound;
	stock::list < uint8_t > known;
	int32_t wanted = t.templates [ template_index ].parameters.count ( );
	int32_t type = 0;
	int32_t pack_position = -1;

	bound.resize ( wanted );
	known.fill ( wanted, 0 );

	if ( !deduction_function_pattern ( t, template_index, nullptr, nullptr, type, pack_position ) )
		return -1;

	int32_t pattern = types_unqualified ( t.types, types_referred ( t.types, types_at ( t.types, type ).base ) );

	if ( !deduction_type ( t, pattern, target, bound, known ) || !deduction_defaults ( t, template_index, bound, known ) || !concepts_template_holds ( t, template_index, bound.data ( ), wanted, t.at ) )
		return -1;

	return instances_function ( t, template_index, bound.data ( ), wanted, t.at );

}

bool code::deduction_defaults ( translation& t, int32_t template_index, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	stock::list < template_parameter > parameters = t.templates [ template_index ].parameters;

	for ( int32_t i = 0; i < parameters.count ( ); i++ ) {

		if ( known [ i ] )
			continue;

		if ( parameters [ i ].pack ) {

			bound [ i ].kind = argument_kind::PACK;
			bound [ i ].first = 0;
			bound [ i ].count = 0;
			known [ i ] = 1;

			continue;

		}

		if ( parameters [ i ].default_first < 0 )
			return false;

		replay_state before;
		template_argument made;

		templates_save ( t, before );
		t.current = templates_bind ( t, parameters [ i ].default_names < 0 ? template_index : parameters [ i ].default_names, bound.data ( ), i );
		t.at = parameters [ i ].default_first;

		bool fine = templates_one_argument ( t, made );

		templates_restore ( t, before );

		if ( !fine )
			return false;

		bound [ i ] = made;
		known [ i ] = 1;

	}

	return deduction_settle ( t, template_index, bound );

}

bool code::deduction_spread ( translation& t, int32_t pattern, const operand* arguments, int32_t count, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	deduced_packs gathered;

	deduction_packs ( t, pattern, gathered.packs );

	if ( gathered.packs.empty ( ) )
		return true;

	for ( int32_t i = 0; i < count; i++ ) {

		stock::list < template_argument > local = bound;
		stock::list < uint8_t > local_known = known;

		for ( int32_t pack : gathered.packs )
			local_known [ pack ] = 0;

		if ( !deduction_argument ( t, pattern, arguments [ i ], local, local_known ) || !deduction_element ( gathered, local, local_known, bound, known ) )
			return false;

	}

	return deduction_gather ( t, gathered, bound, known );

}

bool code::deduction_match ( translation& t, int32_t template_index, const template_argument* explicit_arguments, int32_t explicit_count, const operand* arguments, int32_t count, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	stock::list < template_parameter > parameters = t.templates [ template_index ].parameters;
	int32_t wanted = parameters.count ( );
	int32_t used = 0;

	bound.resize ( wanted );
	known.fill ( wanted, 0 );

	for ( int32_t i = 0; i < wanted && used < explicit_count; i++ ) {

		if ( parameters [ i ].pack ) {

			stock::list < template_argument > held;

			for ( ; used < explicit_count; used++ ) {

				template_argument& given = held.emplace ( );

				given = templates_as_wanted ( t, parameters [ i ], explicit_arguments [ used ] );

				if ( templates_unsettled ( given.kind ) && !templates_settle_value ( t, template_index, i, bound, given, t.at ) )
					return false;

			}

			bound [ i ].kind = argument_kind::PACK;
			bound [ i ].first = types_store_arguments ( t.types, held.data ( ), held.count ( ) );
			bound [ i ].count = held.count ( );
			known [ i ] = 1;

			break;

		}

		template_argument given = templates_as_wanted ( t, parameters [ i ], explicit_arguments [ used++ ] );

		if ( ( given.kind == argument_kind::TYPE ) != parameters [ i ].is_type )
			return false;

		if ( templates_unsettled ( given.kind ) && !templates_settle_value ( t, template_index, i, bound, given, t.at ) )
			return false;

		bound [ i ] = given;
		known [ i ] = 1;

	}

	if ( used < explicit_count )
		return false;

	bool complete = true;

	for ( uint8_t one : known )
		complete = complete && one != 0;

	if ( !complete && arguments ) {

		int32_t type = 0;
		int32_t pack_position = -1;
		int32_t needed = 0;

		if ( !deduction_function_pattern ( t, template_index, bound.data ( ), known.data ( ), type, pack_position, &needed ) || count < needed )
			return false;

		const type_entry function_type = types_at ( t.types, type );

		if ( count > function_type.count && pack_position < 0 && !function_type.variadic )
			return false;

		for ( int32_t i = 0; i < function_type.count && i < count; i++ ) {

			if ( i == pack_position )
				break;

			if ( !deduction_argument ( t, t.types.lists [ function_type.first + i ], arguments [ i ], bound, known ) )
				return false;

		}

		if ( pack_position >= 0 && pack_position < function_type.count && !deduction_spread ( t, t.types.lists [ function_type.first + pack_position ], arguments + pack_position, count - pack_position, bound, known ) )
			return false;

	}

	return true;

}

bool code::deduction_bind ( translation& t, int32_t template_index, const template_argument* explicit_arguments, int32_t explicit_count, const operand* arguments, int32_t count, stock::list < template_argument >& bound ) {

	stock::list < uint8_t > known;

	return deduction_match ( t, template_index, explicit_arguments, explicit_count, arguments, count, bound, known ) && deduction_defaults ( t, template_index, bound, known );

}

bool code::deduction_vague ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( !one.dependent )
		return false;

	if ( one.kind == type_kind::DEPENDENT )
		return true;

	if ( one.kind == type_kind::TEMPLATE_ID ) {

		for ( int32_t i = 0; i < one.count; i++ )
			if ( t.types.arguments [ one.first + i ].kind == argument_kind::TYPE && deduction_vague ( t, t.types.arguments [ one.first + i ].type ) )
				return true;

		return false;

	}

	if ( one.kind == type_kind::FUNCTION )
		for ( int32_t i = 0; i < one.count; i++ )
			if ( deduction_vague ( t, t.types.lists [ one.first + i ] ) )
				return true;

	return one.base > 0 && deduction_vague ( t, one.base );

}

bool code::deduction_reaches ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( !one.dependent || one.kind == type_kind::DEPENDENT )
		return false;

	if ( one.kind == type_kind::PARAM || ( ( one.kind == type_kind::ARRAY || one.kind == type_kind::SIZED || one.kind == type_kind::FUNCTION ) && one.length <= TYPES_LENGTH_PARAM ) )
		return true;

	if ( one.kind == type_kind::TEMPLATE_ID ) {

		bool reaches = t.templates [ one.entity ].parameter >= 0;

		for ( int32_t i = 0; i < one.count && !reaches; i++ )
			reaches = deduction_reaches_argument ( t, t.types.arguments [ one.first + i ] );

		return reaches;

	}

	for ( int32_t i = 0; one.kind == type_kind::FUNCTION && i < one.count; i++ )
		if ( deduction_reaches ( t, t.types.lists [ one.first + i ] ) )
			return true;

	return ( one.base > 0 && deduction_reaches ( t, one.base ) ) || ( one.kind == type_kind::MEMBER && deduction_reaches ( t, one.entity ) );

}

bool code::deduction_reaches_argument ( const translation& t, const template_argument& argument ) {

	if ( argument.kind == argument_kind::TYPE )
		return deduction_reaches ( t, argument.type );

	if ( argument.kind == argument_kind::TEMPLATE )
		return t.templates [ static_cast < int32_t > ( argument.value ) ].parameter >= 0;

	for ( int32_t i = 0; argument.kind == argument_kind::PACK && i < argument.count; i++ )
		if ( deduction_reaches_argument ( t, t.types.arguments [ argument.first + i ] ) )
			return true;

	return argument.kind == argument_kind::VALUE_PARAM;

}