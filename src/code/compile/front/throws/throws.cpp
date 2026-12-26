#include "code/compile/front/throws/throws.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/possible/possible.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/templates/templates.h"

bool code::throws_function ( translation& t, int32_t function_index ) {

	const function one = t.functions [ function_index ];

	if ( one.flags & FUNCTION_NOEXCEPT )
		return false;

	if ( one.noexcept_first == ENTITIES_NOEXCEPT_ASKED ) {

		t.throws_circular = true;

		return true;

	}

	if ( one.noexcept_first < 0 && ( one.flags & FUNCTION_DESTRUCTOR ) == 0 )
		return ( one.flags & FUNCTION_DEFAULTED ) == 0;

	if ( one.noexcept_first < 0 ) {

		bool throws = throws_ending ( t, one.record );

		if ( !throws && t.records [ one.record ].complete )
			t.functions [ function_index ].flags |= FUNCTION_NOEXCEPT;

		return throws;

	}

	replay_state before;
	bool holds = false;
	bool circular = t.throws_circular;
	int32_t failures = t.quiet_failures;

	t.throws_circular = false;
	t.functions [ function_index ].noexcept_first = ENTITIES_NOEXCEPT_ASKED;
	templates_save ( t, before );
	t.current = one.context;
	t.pattern = false;
	t.discard = true;
	t.in_angle = false;
	t.quiet++;
	t.current = declarations_parameter_scope ( t, one.parameters_first );
	t.at = one.noexcept_first + 1;

	if ( one.record >= 0 )
		t.said_this = types_pointer ( t.types, types_qualified ( t.types, t.records [ one.record ].type, scopes_object_qualifiers ( one.flags ) & ( TYPES_CONST | TYPES_VOLATILE ) ) );

	bool known = expressions_truth ( t, holds ) && t.quiet_failures == failures;

	holds = known && holds;

	t.quiet--;
	t.quiet_failures = failures;
	templates_restore ( t, before );
	t.functions [ function_index ].noexcept_first = known && !t.throws_circular && ( one.flags & ( FUNCTION_DEFAULTED | FUNCTION_DESTRUCTOR ) ) == 0 ? -1 : one.noexcept_first;
	t.throws_circular = t.throws_circular || circular;

	if ( holds )
		t.functions [ function_index ].flags |= FUNCTION_NOEXCEPT;

	return !holds;

}

bool code::throws_ending ( translation& t, int32_t record_index ) {

	const stock::list < int32_t > bases = t.records [ record_index ].bases;
	const stock::list < int32_t > fields = t.records [ record_index ].fields;

	for ( int32_t base : bases )
		if ( possible_destroy ( t, t.records [ base ].type ).throws )
			return true;

	for ( int32_t index : fields )
		if ( possible_destroy ( t, t.fields [ index ].type ).throws )
			return true;

	return false;

}

void code::throws_ended ( translation& t, int32_t type ) {

	t.throws = t.throws || ( t.asks_throws && possible_destroy ( t, type ).throws );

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