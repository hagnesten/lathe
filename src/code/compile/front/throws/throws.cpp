#include "code/compile/front/throws/throws.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/templates/templates.h"

bool code::throws_function ( translation& t, int32_t function_index ) {

	const function one = t.functions [ function_index ];

	if ( one.flags & FUNCTION_NOEXCEPT )
		return false;

	if ( one.noexcept_first < 0 )
		return ( one.flags & ( FUNCTION_DESTRUCTOR | FUNCTION_DEFAULTED ) ) == 0;

	replay_state before;
	declarator named;
	stock::list < int32_t > types;
	bool variadic = false;
	operand value;
	int32_t failures = t.quiet_failures;

	t.functions [ function_index ].noexcept_first = -1;
	templates_save ( t, before );
	t.current = one.context;
	t.pattern = false;
	t.discard = true;
	t.in_angle = false;
	t.quiet++;
	t.at = one.parameters_first;
	declarations_parameters ( t, named, types, variadic );
	t.current = declarations_show_parameters ( t, named, types );
	t.at = one.noexcept_first + 1;

	bool holds = expressions_constant ( t, value ) && t.quiet_failures == failures && value.number != 0;

	t.quiet--;
	t.quiet_failures = failures;
	templates_restore ( t, before );
	t.functions [ function_index ].noexcept_first = one.noexcept_first;

	if ( holds )
		t.functions [ function_index ].flags |= FUNCTION_NOEXCEPT;

	return !holds;

}

code::operand code::throws_parse ( translation& t, bool& throws ) {

	bool discard = t.discard;
	bool asked = t.asks_throws;
	bool found = t.throws;

	t.discard = true;
	t.asks_throws = true;
	t.throws = false;

	operand value = expressions_parse ( t );

	throws = t.throws;
	t.discard = discard;
	t.asks_throws = asked;
	t.throws = found;

	return value;

}

code::operand code::throws_expression ( translation& t ) {

	bool angle = t.in_angle;
	bool throws = false;

	t.at++;

	if ( !read_expect ( t, "(" ) )
		return operand ( );

	t.in_angle = false;

	operand value = throws_parse ( t, throws );

	t.in_angle = angle;

	return expressions_is_bad ( value ) || !read_expect ( t, ")" ) ? operand ( ) : convert_bool ( !throws );

}