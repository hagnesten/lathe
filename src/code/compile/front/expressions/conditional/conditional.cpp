#include "code/compile/front/expressions/conditional/conditional.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/bitfields/bitfields.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/types/types.h"

code::operand code::expressions_conditional ( translation& t ) {

	operand condition = expressions_binary ( t, 3 );

	if ( !read_mark ( t, "?" ) )
		return condition;

	if ( read_mark ( t, ":", 1 ) && !types_is_record ( t.types, condition.type ) )
		condition = convert_value ( t, condition );

	int32_t place = t.at;
	int32_t value = -1;
	int32_t known = -1;

	t.at++;

	if ( broad_vectors_any ( t, condition.type ) ) {

		operand first = expressions_middle ( t, condition );

		read_expect ( t, ":" );

		operand second = expressions_assignment ( t );

		return expressions_is_bad ( first ) || expressions_is_bad ( second ) ? expressions_bad ( ) : broad_vectors_choose ( t, condition, first, second, place );

	}

	if ( !convert_condition ( t, condition, place, value, known ) )
		return expressions_bad ( );

	if ( known >= 0 )
		return expressions_chosen ( t, condition, known == 1, place );

	int32_t yes_block = lower_block ( t );
	int32_t no_block = lower_block ( t );
	int32_t done = lower_block ( t );
	bool angle = t.in_angle;

	lower_branch ( t, value, yes_block, no_block );
	lower_enter ( t, yes_block );
	expressions_uncertain ( t, 1 );
	t.in_angle = false;

	operand yes = expressions_middle ( t, condition );
	int32_t yes_end = lower_here ( t );

	t.in_angle = angle;
	read_expect ( t, ":" );
	lower_enter ( t, no_block );

	operand no = expressions_assignment ( t );
	int32_t type = expressions_shared_type ( t, yes, no, place );

	if ( type == 0 ) {

		expressions_uncertain ( t, -1 );

		return expressions_bad ( );

	}

	bool object = expressions_share_object ( t, yes, no, type );
	int32_t no_value = expressions_side ( t, no, type, object, place );
	int32_t no_end = lower_here ( t );

	lower_jump ( t, done );
	lower_enter ( t, yes_end );

	int32_t yes_value = expressions_side ( t, yes, type, object, place );

	yes_end = lower_here ( t );
	lower_jump ( t, done );
	lower_enter ( t, done );
	expressions_uncertain ( t, -1 );

	bool in_memory = object || types_is_record ( t.types, type );
	operand made;

	made.type = object ? type : types_unqualified ( t.types, type );

	if ( types_kind ( t.types, type ) == type_kind::VOID )
		return made;

	made.kind = in_memory ? operand_kind::ADDRESS : operand_kind::VALUE;
	made.lvalue = object;
	made.fresh = in_memory && !object;
	made.value = lower_phi ( t, in_memory ? ir_type::I64 : lower_type ( t, type ) );
	lower_phi_add ( t, made.value, yes_end, yes_value );
	lower_phi_add ( t, made.value, no_end, no_value );

	if ( made.fresh )
		cleanup_temporary ( t, made.value, made.type );

	return made;

}

code::operand code::expressions_chosen ( translation& t, const operand& condition, bool first, int32_t place ) {

	bool discard = t.discard;
	bool angle = t.in_angle;

	t.discard = discard || !first;
	t.in_angle = false;

	operand yes = expressions_middle ( t, condition );

	t.in_angle = angle;
	read_expect ( t, ":" );
	t.discard = discard || first;

	operand no = expressions_assignment ( t );

	t.discard = discard;

	const operand& chosen = first ? yes : no;
	int32_t type = expressions_shared_type ( t, yes, no, place );

	if ( type == 0 )
		return expressions_bad ( );

	if ( chosen.thrown || expressions_share_object ( t, yes, no, type ) || ( convert_same_unqualified ( t, chosen.type, type ) && !chosen.lvalue ) )
		return chosen;

	if ( !types_is_record ( t.types, type ) )
		return convert_to ( t, chosen, type, place, false );

	operand made = expressions_temporary ( t, type, place );
	init_place at;

	at.address = made.value;
	initialize_from ( t, at, type, chosen, place );
	cleanup_temporary ( t, made.value, made.type );

	return made;

}

code::operand code::expressions_middle ( translation& t, const operand& condition ) {

	return read_mark ( t, ":" ) ? condition : expressions_parse ( t );

}

void code::expressions_uncertain ( translation& t, int32_t step ) {

	if ( t.emit >= 0 )
		t.emissions [ t.emit ].uncertain += step;

}

int32_t code::expressions_shared_type ( translation& t, const operand& yes, const operand& no, int32_t place ) {

	if ( expressions_is_bad ( yes ) || expressions_is_bad ( no ) )
		return 0;

	int32_t shared = 0;

	if ( yes.thrown != no.thrown )
		return yes.thrown ? no.type : yes.type;

	if ( convert_same_unqualified ( t, yes.type, no.type ) && yes.kind != operand_kind::OVERLOADS && no.kind != operand_kind::OVERLOADS && ( types_kind ( t.types, yes.type ) != type_kind::ARRAY || ( yes.lvalue && no.lvalue && t.unit_c_year == 0 ) ) )
		return types_qualified ( t.types, types_unqualified ( t.types, yes.type ), types_qualifiers ( t.types, yes.type ) | types_qualifiers ( t.types, no.type ) );

	if ( complex_part ( t, yes.type ) != 0 || complex_part ( t, no.type ) != 0 ) {

		int32_t part = complex_shared ( t, yes.type, no.type, place );

		return part != 0 ? complex_type ( t, part, place ) : 0;

	}

	if ( types_is_record ( t.types, yes.type ) || types_is_record ( t.types, no.type ) ) {

		bool to_yes = overloads_fit ( t, no, types_unqualified ( t.types, yes.type ) ).rank != CONVERT_NONE;
		bool to_no = overloads_fit ( t, yes, types_unqualified ( t.types, no.type ) ).rank != CONVERT_NONE;

		if ( to_yes != to_no )
			shared = types_unqualified ( t.types, to_yes ? yes.type : no.type );

	} else {

		bool discard = t.discard;

		t.discard = true;

		operand first = bitfields_promoted ( t, yes );
		operand second = bitfields_promoted ( t, no );

		shared = expressions_shared_scalar ( t, first, second );
		t.discard = discard;

	}

	if ( shared != 0 )
		return shared;

	if ( t.unit_c_year > 0 && ( types_kind ( t.types, yes.type ) == type_kind::VOID || types_kind ( t.types, no.type ) == type_kind::VOID ) )
		return types_builtin ( type_kind::VOID );

	stock::writer message;

	message.add ( "the two sides of ?: have types that do not mix: " );
	overloads_write_arguments ( t, &yes, 1, message );
	message.add ( " and " );
	overloads_write_arguments ( t, &no, 1, message );
	read_problem ( t, place, message );

	return 0;

}

int32_t code::expressions_shared_scalar ( translation& t, const operand& yes, const operand& no ) {

	bool yes_pointer = types_is_pointer ( t.types, yes.type ) || types_is_member ( t.types, yes.type );
	bool no_pointer = types_is_pointer ( t.types, no.type ) || types_is_member ( t.types, no.type );

	if ( c_is_null ( t, yes ) && no_pointer )
		return types_unqualified ( t.types, no.type );

	if ( c_is_null ( t, no ) && yes_pointer )
		return types_unqualified ( t.types, yes.type );

	if ( types_is_pointer ( t.types, yes.type ) && types_is_pointer ( t.types, no.type ) )
		return expressions_shared_pointer ( t, yes.type, no.type );

	if ( yes_pointer && convert_standard_rank ( t, no, yes.type ) != CONVERT_NONE )
		return types_unqualified ( t.types, yes.type );

	if ( no_pointer && convert_standard_rank ( t, yes, no.type ) != CONVERT_NONE )
		return types_unqualified ( t.types, no.type );

	if ( yes_pointer || no_pointer || yes.kind == operand_kind::OVERLOADS || no.kind == operand_kind::OVERLOADS || !convert_counts ( t, yes.type ) || !convert_counts ( t, no.type ) )
		return 0;

	return convert_common ( t, yes.type, no.type );

}

int32_t code::expressions_joined ( translation& t, int32_t a, int32_t b, bool& differs ) {

	uint8_t joined = types_qualifiers ( t.types, a ) | types_qualifiers ( t.types, b );
	int32_t plain = types_unqualified ( t.types, a );
	bool deeper = false;

	if ( types_is_pointer ( t.types, a ) && types_is_pointer ( t.types, b ) ) {

		int32_t inner = expressions_joined ( t, types_at ( t.types, a ).base, types_at ( t.types, b ).base, deeper );

		if ( inner == 0 )
			return 0;

		plain = types_pointer ( t.types, inner );
		joined |= deeper ? TYPES_CONST : 0;

	} else if ( !convert_same_unqualified ( t, a, b ) ) {

		return 0;

	}

	differs = deeper || joined != types_qualifiers ( t.types, a ) || joined != types_qualifiers ( t.types, b );

	return types_qualified ( t.types, plain, joined );

}

int32_t code::expressions_shared_pointer ( translation& t, int32_t yes, int32_t no ) {

	int32_t yes_to = types_at ( t.types, yes ).base;
	int32_t no_to = types_at ( t.types, no ).base;
	uint8_t qualifiers = types_qualifiers ( t.types, yes_to ) | types_qualifiers ( t.types, no_to );
	int64_t offset = 0;
	bool differs = false;
	int32_t shared = expressions_joined ( t, yes_to, no_to, differs );

	if ( shared != 0 )
		return types_pointer ( t.types, shared );

	if ( types_kind ( t.types, yes_to ) == type_kind::VOID || convert_base_offset ( t, no_to, yes_to, false, offset ) )
		shared = yes_to;
	else if ( types_kind ( t.types, no_to ) == type_kind::VOID || convert_base_offset ( t, yes_to, no_to, false, offset ) )
		shared = no_to;
	else if ( t.c_year > 0 && convert_as_c_does ( t, yes_to, no_to ) )
		shared = yes_to;
	else
		return 0;

	return types_pointer ( t.types, types_qualified ( t.types, types_unqualified ( t.types, shared ), qualifiers ) );

}

bool code::expressions_has_place ( const translation& t, const operand& value ) {

	return t.c_year == 0 && value.lvalue && value.bits.count == 0 && ( value.kind == operand_kind::ADDRESS || value.named >= 0 );

}

bool code::expressions_share_object ( translation& t, const operand& yes, const operand& no, int32_t type ) {

	if ( yes.thrown != no.thrown )
		return expressions_has_place ( t, yes.thrown ? no : yes );

	return expressions_has_place ( t, yes ) && expressions_has_place ( t, no ) && convert_same_unqualified ( t, yes.type, type ) && convert_same_unqualified ( t, no.type, type );

}

int32_t code::expressions_side ( translation& t, const operand& given, int32_t type, bool object, int32_t place ) {

	if ( given.thrown && ( object || types_kind ( t.types, type ) != type_kind::VOID ) )
		return types_is_floating ( t.types, type ) && !object ? lower_real ( t, lower_type ( t, type ), 0.0 ) : lower_constant ( t, object || types_is_record ( t.types, type ) ? ir_type::I64 : lower_type ( t, type ), 0 );

	if ( object )
		return given.kind == operand_kind::ADDRESS ? given.value : expressions_variable_place ( t, given.named, place ).value;

	if ( types_kind ( t.types, type ) == type_kind::VOID )
		return -1;

	if ( !types_is_record ( t.types, type ) )
		return convert_materialize ( t, convert_to ( t, given, type, place, false ) );

	operand made = given;

	if ( !given.fresh || !convert_same_unqualified ( t, given.type, type ) ) {

		init_place at;

		made = expressions_temporary ( t, type, place );
		at.address = made.value;
		initialize_from ( t, at, type, given, place );

	}

	cleanup_release ( t, made.value );

	return made.value;

}