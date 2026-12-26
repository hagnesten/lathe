#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/plain_c/extras/extras.h"
#include "code/compile/front/attached/attached.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/type_of/type_of.h"
#include "code/compile/front/guides/guides.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/plain_c/counted/counted.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/system_names/linked/linked.h"

int32_t code::declarations_constant_type ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return types_array ( t.types, declarations_constant_type ( t, one.base ), one.length );

	return types_qualified ( t.types, type, TYPES_CONST );

}

int32_t code::declarations_deduce ( translation& t, int32_t declared, bool constant ) {

	int32_t listed = lists_auto ( t, declared );

	if ( listed != declared )
		return listed == 0 ? declared : constant ? types_qualified ( t.types, listed, TYPES_CONST ) : listed;

	const char* close = read_mark ( t, "{" ) ? "}" : read_mark ( t, "(" ) ? ")" : ";";

	if ( !read_mark ( t, "=" ) && close [ 0 ] == ';' )
		return declared;

	int32_t start = t.at;
	bool discard = t.discard;
	bool previewing = t.previewing;

	t.discard = true;
	t.previewing = true;
	t.at++;

	operand sample = expressions_settled ( t, expressions_assignment ( t ) );
	int32_t exact = closures_is_exact ( t, declared ) ? expressions_type_of ( t, sample, start + 1, t.at ) : 0;
	bool alone = close [ 0 ] == ';' || read_mark ( t, close );
	t.discard = discard;
	t.previewing = previewing;
	t.at = start;

	if ( exact != 0 )
		return constant ? types_qualified ( t.types, exact, TYPES_CONST ) : exact;

	if ( !alone || expressions_is_bad ( sample ) || types_kind ( t.types, sample.type ) == type_kind::VOID )
		return declared;

	int32_t deduced = closures_deduce ( t, declared, sample );

	if ( deduced == 0 )
		return declared;

	return constant && !types_is_reference ( t.types, deduced ) ? types_qualified ( t.types, deduced, TYPES_CONST ) : deduced;

}

bool code::declarations_same_but_length ( const translation& t, int32_t before, int32_t now ) {

	const type_entry& one = types_at ( t.types, before );
	const type_entry& other = types_at ( t.types, now );

	return one.kind == type_kind::ARRAY && other.kind == type_kind::ARRAY && one.base == other.base && ( one.length < 0 ) != ( other.length < 0 );

}

void code::declarations_learn ( translation& t, int32_t variable_index, bool constant ) {

	int32_t type = types_unqualified ( t.types, t.variables [ variable_index ].type );
	bool floating = constant && types_is_floating ( t.types, type );
	uint8_t held = types_qualifiers ( t.types, t.variables [ variable_index ].type );

	if ( t.pattern || held != TYPES_CONST || !( floating || types_is_integer ( t.types, type ) || types_kind ( t.types, type ) == type_kind::ENUM ) )
		return;

	int32_t start = t.at;
	int32_t failures = t.quiet_failures;
	bool braced = read_take_mark ( t, "=" ) ? read_take_mark ( t, "{" ) : read_take_mark ( t, "{" );
	bool discard = t.discard;
	operand value;

	if ( t.at == start )
		return;

	t.quiet++;
	t.discard = true;

	if ( floating )
		value = expressions_assignment ( t );
	else
		expressions_constant ( t, value );

	if ( braced )
		read_expect ( t, "}" );

	if ( value.kind == operand_kind::CONSTANT && value.global < 0 )
		value = convert_to ( t, value, type, start, false );

	t.quiet--;
	t.discard = discard;
	t.at = start;

	if ( t.quiet_failures == failures && value.kind == operand_kind::CONSTANT && value.global < 0 ) {

		t.variables [ variable_index ].known = true;
		t.variables [ variable_index ].number = value.number;
		t.variables [ variable_index ].real = value.real;
		t.variables [ variable_index ].long_low = value.long_low;
		t.variables [ variable_index ].long_high = value.long_high;

	}

	t.quiet_failures = failures;

}

void code::declarations_alias_align ( translation& t, int32_t symbol, const specifiers& given, const declarator& named ) {

	int32_t type = t.symbols [ symbol ].type;
	int32_t align = stock::max ( given.marks.align, named.marks.align );

	if ( types_kind ( t.types, type ) == type_kind::VECTOR || types_is_dependent ( t.types, type ) )
		return;

	if ( align == 0 && given.alias_align > 0 )
		align = scopes_align_as ( t, type, given.type, given.alias_align );

	t.symbols [ symbol ].align = align;

}

void code::declarations_mark ( translation& t, int32_t symbol, const specifiers& given, const declarator& named ) {

	attribute_set marks = given.marks;

	read_join ( marks, named.marks );

	ir_symbol& data = t.module.symbols [ symbol ];

	if ( given.alias_align > 0 )
		data.align = scopes_align_as ( t, named.type, given.type, given.alias_align );

	data.align = read_asked_align ( t, data.align, marks );
	data.section = marks.section;

}

void code::declarations_global ( translation& t, const specifiers& given, declarator& named ) {

	int32_t scope = named.scope >= 0 ? named.scope : t.current;
	int32_t type = guides_ahead ( t, named.type, named.place );
	type_kind kind = types_kind ( t.types, type );
	attribute_set marks = given.marks;

	read_join ( marks, named.marks );

	if ( type == 0 ) {

		read_skip_to ( t, ";" );

		return;

	}

	named.type = type;

	lambda_owner owner;

	if ( given.is_inline || given.is_member || attached_module ( t, named.place ) >= 0 ) {

		owner.kind = owner_kind::VARIABLE;
		owner.scope = scope;
		owner.name = named.name;

	}

	owner_view holding ( t, owner );

	if ( closures_has_auto ( t, type ) ) {

		type = declarations_deduce ( t, type, given.is_constexpr );
		named.type = type;
		kind = types_kind ( t.types, type );

	} else if ( given.is_constexpr && kind != type_kind::REFERENCE && kind != type_kind::RVALUE ) {

		type = declarations_constant_type ( t, type );
		named.type = type;

	}

	if ( kind == type_kind::ARRAY && types_at ( t.types, type ).length < 0 ) {

		int32_t outer = t.current;

		t.current = named.scope >= 0 ? declarations_inside ( t, named.scope ) : outer;

		int64_t length = initialize_unsized_length ( t, type );

		t.current = outer;

		if ( length > 0 ) {

			type = types_array ( t.types, types_at ( t.types, type ).base, length );
			named.type = type;

		}

	}

	if ( counted_is ( t, type ) ) {

		read_problem ( t, named.place, "an array that outlives its function needs a constant size" );

		return;

	}

	if ( kind == type_kind::VOID || kind == type_kind::AUTO ) {

		read_problem ( t, named.place, kind == type_kind::VOID ? "a variable cannot be void" : "auto needs one value to take its type from" );

		if ( read_take_mark ( t, "=" ) )
			read_skip_to ( t, ";" );

		return;

	}

	int32_t existing = -1;

	for ( int32_t walk = scopes_head ( t, scope, named.name ); walk >= 0; walk = t.symbols [ walk ].next )
		if ( t.symbols [ walk ].kind == symbol_kind::VARIABLE && t.symbols [ walk ].scope == scope && attached_joins ( t, walk ) ) {

			existing = t.symbols [ walk ].entity;
			attached_again ( t, walk );

		}

	if ( existing < 0 && named.scope >= 0 ) {

		stock::writer message;

		message.add ( names_letters ( t.names, named.name ) ).add ( " is not declared in " );
		scopes_write_name ( t, scope, message );
		read_problem ( t, named.place, message );

		if ( read_take_mark ( t, "=" ) )
			read_skip_to ( t, ";" );

		return;

	}

	bool has_initializer = read_mark ( t, "=" ) || read_mark ( t, "{" ) || read_mark ( t, "(" );
	bool defining = has_initializer || !given.is_extern;
	bool internal = ( ( given.is_static || ( types_is_const ( t.types, type ) && !given.is_extern && !given.is_inline && ( !given.is_extern_c || given.is_constexpr ) ) ) && named.scope < 0 && !given.is_member ) || ( !given.is_extern_c && ( linkage_internal_scope ( t, scope ) || linkage_internal_type ( t, type ) ) );
	int32_t index = existing;

	if ( t.exporting > 0 && !given.is_static && !attached_elsewhere ( t, named.place ) && attached_module ( t, named.place ) >= 0 )
		internal = false;

	if ( index < 0 ) {

		index = t.variables.count ( );

		variable& made = t.variables.emplace ( );

		made.name = named.name;
		made.type = type;
		made.storage = storage_kind::GLOBAL;
		made.scope = scope;
		made.place = named.place;
		made.tags = marks.tags;
		made.extern_c = given.is_extern_c && !internal;
		made.imported = ( ( marks.flags & READ_IMPORT ) != 0 || ( scopes_record_of ( t, scope ) >= 0 && t.records [ scopes_record_of ( t, scope ) ].imported ) ) && !defining;
		made.access = given.is_member && scopes_record_of ( t, scope ) >= 0 ? t.records [ scopes_record_of ( t, scope ) ].access : ENTITIES_PUBLIC;

		stock::writer spelled;
		stock::writer shown;

		if ( given.is_extern_c && !internal && named.label.empty ( ) ) {

			spelled.add ( names_letters ( t.names, named.name ) );
			shown.add ( names_letters ( t.names, named.name ) );

		} else {

			if ( scope > 0 ) {

				scopes_write_name ( t, scope, shown );
				shown.add ( "::" );

			}

			shown.add ( names_letters ( t.names, named.name ) );

			if ( internal )
				shown.add ( "@" ).number ( t.strings++ );

			if ( !named.label.empty ( ) )
				spelled.add ( named.label );
			else if ( internal )
				spelled.add ( shown.get ( ), shown.size ( ) );
			else if ( t.module.system == os::system_kind::LINUX )
				linked_variable ( t, index, "_Z", spelled );
			else
				mangle_variable ( t, named.name, scope, type, given.is_member, t.variables [ index ].access, spelled );

			if ( named.label.empty ( ) && !internal && t.module.system == os::system_kind::WINDOWS )
				attached_ending ( t, attached_module ( t, given.is_member ? t.records [ scopes_record_of ( t, scope ) ].place : named.place ), spelled );

		}

		int32_t symbol = ir_symbol_find ( t.module, spelled.get ( ), spelled.size ( ) );

		if ( symbol < 0 ) {

			symbol = ir_symbol_add ( t.module, spelled.get ( ), spelled.size ( ), ir_symbol_kind::DATA );
			t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );

		}

		t.module.symbols [ symbol ].local = internal;
		t.module.symbols [ symbol ].shared = !internal && ( given.is_inline || ( given.is_member && ( !given.is_extern || scopes_templated ( t, scopes_record_of ( t, scope ) ) ) ) );

		if ( given.is_thread_local ) {

			t.module.symbols [ symbol ].kind = ir_symbol_kind::THREAD;
			t.variables [ index ].thread_unsure = t.c_year == 0 && !given.is_constinit;

		}

		t.module.symbols [ symbol ].file = t.tokens [ named.place ].file;
		t.module.symbols [ symbol ].line = t.tokens [ named.place ].line;
		t.variables [ index ].symbol = symbol;

		int32_t declared = scopes_declare ( t, scope, named.name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = index;
		t.symbols [ declared ].type = type;

	} else if ( declarations_same_but_length ( t, t.variables [ index ].type, type ) ) {

		if ( types_at ( t.types, type ).length >= 0 )
			t.variables [ index ].type = type;

	} else if ( t.variables [ index ].type != type ) {

		read_problem ( t, named.place, "this variable was declared before with another type" );

		return;

	}

	if ( marks.flags & READ_EXPORT )
		t.module.symbols [ t.variables [ index ].symbol ].exported = true;

	if ( ( marks.flags & READ_ANY_COPY ) || ( given.is_inline && !t.module.symbols [ t.variables [ index ].symbol ].local ) )
		t.module.symbols [ t.variables [ index ].symbol ].shared = true;

	if ( marks.flags & ( READ_ANY_COPY | READ_USED ) )
		t.module.symbols [ t.variables [ index ].symbol ].kept = true;

	extras_symbol ( t, t.variables [ index ].symbol, marks, named.place );

	if ( !defining )
		return;

	if ( attached_elsewhere ( t, named.place ) && !given.is_inline && !given.is_constexpr && !types_is_const ( t.types, type ) && !given.is_member && !( named.scope >= 0 && scopes_templated ( t, scopes_record_of ( t, scope ) ) ) )
		return attached_skip ( t );

	int32_t symbol = t.variables [ index ].symbol;
	ir_symbol& data = t.module.symbols [ symbol ];

	if ( data.defined && has_initializer ) {

		stock::writer message;

		message.add ( names_letters ( t.names, named.name ) ).add ( " is defined twice" );
		read_problem ( t, named.place, message );

		return;

	}

	if ( data.defined && named.scope >= 0 )
		return;

	if ( t.c_year > 0 && !has_initializer && !given.is_thread_local )
		return c_leave_open ( t, index, given, named );

	int32_t outside = t.current;

	if ( named.scope >= 0 )
		t.current = declarations_inside ( t, named.scope );

	if ( !marks.weak )
		declarations_learn ( t, index, given.is_constexpr );

	bool starts = t.starts_globals && t.c_year == 0 && !given.is_constexpr && !given.is_constinit;

	if ( scopes_complete ( t, type, named.place ) && ( starts ? statics_global ( t, index, type, has_initializer, named.place ) : initialize_global ( t, symbol, type, named.place ) ) )
		declarations_mark ( t, symbol, given, named );

	t.current = outside;

	if ( given.is_thread_local ) {

		statics_make_thread ( t, symbol );
		t.variables [ index ].thread_unsure = false;

	}

}