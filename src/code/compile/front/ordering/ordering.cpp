#include "code/compile/front/ordering/ordering.h"
#include "code/compile/front/constraints/constraints.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/outside/outside.h"
#include "code/compile/front/reader/reader.h"

bool code::ordering_pattern ( translation& t, int32_t template_index, function_pattern& out ) {

	int32_t type = 0;

	if ( !deduction_function_pattern ( t, template_index, nullptr, nullptr, type, out.pack ) )
		return false;

	out.shape = types_at ( t.types, type );

	return true;

}

int32_t code::ordering_parameter ( const translation& t, const function_pattern& from, int32_t index ) {

	int32_t at = from.pack >= 0 && index > from.pack ? from.pack : index;

	return at < from.shape.count ? t.types.lists [ from.shape.first + at ] : 0;

}

bool code::ordering_leaves ( const translation& t, int32_t template_index, const stock::list < uint8_t >& known ) {

	const template_entry& one = t.templates [ template_index ];
	stock::list < template_parameter > unknown;

	for ( int32_t i = 0; i < one.parameters.count ( ); i++ )
		if ( !known [ i ] && !one.parameters [ i ].pack )
			unknown.push ( one.parameters [ i ] );

	return one.parameters_first >= 0 && outside_mentions ( t, unknown, one.parameters_first, read_close_of ( t, one.parameters_first ) );

}

bool code::ordering_takes ( translation& t, int32_t template_index, const function_pattern& wide, const function_pattern& narrow, int32_t count ) {

	stock::list < template_argument > bound;
	stock::list < uint8_t > known;

	bound.resize ( t.templates [ template_index ].parameters.count ( ) );
	known.fill ( t.templates [ template_index ].parameters.count ( ), 0 );

	bool vague = false;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t pattern = ordering_parameter ( t, wide, i );
		int32_t actual = ordering_parameter ( t, narrow, i );
		bool in_pack = wide.pack >= 0 && i >= wide.pack;

		if ( pattern == 0 || actual == 0 )
			return pattern == actual;

		if ( narrow.pack >= 0 && i >= narrow.pack && !in_pack )
			return false;

		if ( types_is_reference ( t.types, pattern ) && types_is_reference ( t.types, actual ) ) {

			uint8_t asked = types_qualifiers ( t.types, types_referred ( t.types, pattern ) );
			uint8_t held = types_qualifiers ( t.types, types_referred ( t.types, actual ) );

			if ( ( asked & ~held ) != 0 || ( types_kind ( t.types, pattern ) == type_kind::REFERENCE && types_kind ( t.types, actual ) == type_kind::RVALUE ) )
				return false;

		}

		if ( in_pack )
			known.fill ( known.count ( ), 0 );

		pattern = types_unqualified ( t.types, types_referred ( t.types, pattern ) );
		actual = types_unqualified ( t.types, types_referred ( t.types, actual ) );

		bool before = t.ordering;

		t.ordering = true;

		bool taken = deduction_type ( t, pattern, actual, bound, known );

		t.ordering = before;

		if ( !taken )
			return false;

		vague = vague || deduction_vague ( t, pattern );

	}

	return !vague || !ordering_leaves ( t, template_index, known );

}

int32_t code::ordering_functions ( translation& t, int32_t a, int32_t b, int32_t count ) {

	function_pattern first;
	function_pattern second;

	if ( !ordering_pattern ( t, a, first ) || !ordering_pattern ( t, b, second ) )
		return 0;

	bool first_takes = ordering_takes ( t, a, first, second, count );
	bool second_takes = ordering_takes ( t, b, second, first, count );

	if ( first_takes != second_takes )
		return second_takes ? 1 : -1;

	if ( !first_takes )
		return 0;

	if ( ( first.pack >= 0 ) != ( second.pack >= 0 ) )
		return second.pack >= 0 ? 1 : -1;

	return constraints_order_templates ( t, a, b );

}