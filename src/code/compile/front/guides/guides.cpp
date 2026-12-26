#include "code/compile/front/guides/guides.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/instances/instances.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/overloads/overloads.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

int32_t code::guides_named ( const translation& t ) {

	int32_t at = t.at;

	if ( t.tokens [ at ].kind == token_kind::NAME && t.tokens [ at ].name == KEYWORD_EXPLICIT )
		at = piece_mark ( t.tokens [ at + 1 ], "(" ) ? read_close_of ( t, at + 1 ) + 1 : at + 1;

	if ( t.tokens [ at ].kind != token_kind::NAME || !piece_mark ( t.tokens [ at + 1 ], "(" ) )
		return -1;

	int32_t found = scopes_find ( t, t.current, t.tokens [ at ].name );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::TEMPLATE )
		return -1;

	return qualify_names_class ( t, t.symbols [ found ].entity ) ? t.symbols [ found ].entity : -1;

}

bool code::guides_from_constructor ( const translation& t, int32_t class_template, int32_t at ) {

	for ( int32_t one : t.templates [ class_template ].built )
		if ( t.templates [ one ].first == at )
			return true;

	return false;

}

bool code::guides_declarator ( translation& t, specifiers& given, declarator& named ) {

	int32_t class_template = guides_named ( t );
	stock::list < int32_t > types;
	bool variadic = false;

	if ( read_is ( t, KEYWORD_EXPLICIT ) && !declarations_explicit ( t, given ) )
		return false;

	named.place = t.at;
	named.name = read_name ( t );
	named.parameters_first = t.at;

	bool lenient = t.lenient;

	int32_t outside = t.current;

	t.lenient = t.instantiating < 0 && t.pattern && guides_from_constructor ( t, class_template, named.place );

	if ( t.lenient )
		guides_aliases ( t, class_template );

	declarations_parameters ( t, named, types, variadic );
	t.current = outside;
	t.lenient = lenient;
	declarations_after_parameters ( t, named );

	int32_t made = types_dependent ( t.types );

	if ( read_take_mark ( t, "->" ) )
		made = declarations_type_id ( t );

	named.type = types_function ( t.types, made, types.data ( ), types.count ( ), variadic );

	return made != 0 && !read_failed ( t );

}

void code::guides_declaration ( translation& t ) {

	if ( t.instantiating < 0 ) {

		guides_add ( t, { }, { } );

		return;

	}

	specifiers given;
	declarator named;

	if ( guides_declarator ( t, given, named ) )
		declarations_function ( t, given, named, -1 );

	read_skip_statement ( t );

}

int32_t code::guides_add ( translation& t, const stock::list < template_parameter >& parameters, const token_span& needs ) {

	int32_t class_template = guides_named ( t );
	int32_t index = t.templates.count ( );
	template_entry& made = t.templates.emplace ( );

	made.is_function = true;
	made.name = t.templates [ class_template ].name;
	made.scope = t.current;
	made.parameters = parameters;
	made.needs = needs;
	made.first = t.at;
	made.place = t.at;
	made.has_body = true;
	t.templates [ class_template ].guides.push ( index );
	read_skip_statement ( t );

	return index;

}

int32_t code::guides_class ( translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, types_unqualified ( t.types, type ) );

	return one.kind == type_kind::AUTO ? one.entity : -1;

}

void code::guides_aliases ( translation& t, int32_t class_template ) {

	const template_entry holder = t.templates [ class_template ];
	int32_t start = t.at;
	int32_t failures = t.quiet_failures;

	t.current = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );

	for ( t.at = holder.first + 1; t.at < holder.end - 1; ) {

		if ( read_is ( t, KEYWORD_USING ) && read_mark ( t, "=", 2 ) ) {

			int32_t name = read_peek ( t, 1 ).name;
			int32_t end = templates_statement_end ( t, t.at );

			t.at += 3;

			int32_t type = declarations_type_id ( t );

			if ( type == 0 || t.quiet_failures > failures )
				type = types_dependent ( t.types );

			t.symbols [ scopes_declare ( t, t.current, name, symbol_kind::TYPE ) ].type = type;
			t.quiet_failures = failures;
			t.at = end;

		}

		if ( read_is ( t, KEYWORD_TYPEDEF ) ) {

			int32_t end = templates_statement_end ( t, t.at );
			specifiers given;
			declarator named;

			if ( declarations_specifiers ( t, given ) && declarations_declarator ( t, given.type, named, false ) && named.name >= 0 )
				t.symbols [ scopes_declare ( t, t.current, named.name, symbol_kind::TYPE ) ].type = named.type;

			t.at = end;

		}

		if ( read_mark ( t, "{" ) || read_mark ( t, "(" ) || read_mark ( t, "[" ) )
			read_skip_balanced ( t );
		else
			t.at++;

	}

	t.at = start;

}

void code::guides_scan ( translation& t, int32_t class_template ) {

	const template_entry holder = t.templates [ class_template ];
	replay_state before;
	int32_t heads = -1;

	if ( holder.scanned || !holder.has_body )
		return;

	t.templates [ class_template ].scanned = true;
	templates_save ( t, before );
	t.split_at = -1;

	for ( t.at = holder.first + 1; t.at < holder.end - 1; ) {

		if ( read_is ( t, KEYWORD_TEMPLATE ) && read_mark ( t, "<", 1 ) ) {

			heads = t.at + 2;
			t.at = read_angle_close ( t, t.at + 1 ) + 1;

			continue;

		}

		if ( read_is ( t, holder.name ) && read_mark ( t, "(", 1 ) ) {

			int32_t at = t.at;
			int32_t failures = t.quiet_failures;
			stock::list < template_parameter > parameters = holder.parameters;

			t.current = templates_bind_placeholders ( t, class_template, nullptr, nullptr );
			t.at = heads;
			t.quiet++;

			bool fine = heads < 0 || templates_parameters ( t, parameters );

			t.quiet--;
			t.quiet_failures = failures;

			if ( fine ) {

				t.current = holder.scope;
				t.at = at;

				int32_t made = guides_add ( t, parameters, holder.needs );

				t.templates [ class_template ].built.push ( made );
				t.templates [ class_template ].guides.pop ( );

			}

			t.at = at + 1;

		}

		if ( read_mark ( t, ";" ) || read_mark ( t, "{" ) || read_mark ( t, ":" ) )
			heads = -1;

		if ( read_mark ( t, "{" ) || read_mark ( t, "(" ) || read_mark ( t, "[" ) )
			read_skip_balanced ( t );
		else
			t.at++;

	}

	templates_restore ( t, before );

}

void code::guides_arguments ( const translation& t, int32_t type, int32_t& class_template, stock::list < template_argument >& out ) {

	const type_entry& held = types_at ( t.types, type );
	int32_t first = held.first;
	int32_t count = held.count;

	class_template = held.kind == type_kind::TEMPLATE_ID ? held.entity : -1;

	if ( held.kind == type_kind::RECORD ) {

		class_template = t.records [ held.entity ].template_index;
		first = t.records [ held.entity ].arguments_first;
		count = t.records [ held.entity ].arguments_count;

	}

	if ( class_template >= 0 )
		out.add ( t.types.arguments.data ( ) + first, count );

}

int32_t code::guides_aliased ( translation& t, int32_t alias, stock::list < template_argument >& pattern ) {

	replay_state before;
	int32_t class_template = -1;

	templates_save ( t, before );
	t.current = templates_bind_placeholders ( t, alias, nullptr, nullptr );
	t.at = t.templates [ alias ].first;
	t.pattern = true;

	int32_t type = declarations_type_id ( t );

	templates_restore ( t, before );
	guides_arguments ( t, type, class_template, pattern );

	return class_template;

}

int32_t code::guides_through ( translation& t, int32_t alias, const stock::list < template_argument >& pattern, const stock::list < template_argument >& bound, const stock::list < uint8_t >& known, int32_t place ) {

	stock::list < template_argument > own;
	stock::list < uint8_t > own_known;

	own.resize ( t.templates [ alias ].parameters.count ( ) );
	own_known.fill ( own.count ( ), 0 );

	for ( int32_t i = 0; i < pattern.count ( ) && i < bound.count ( ); i++ ) {

		stock::list < template_argument > next = own;
		stock::list < uint8_t > next_known = own_known;

		if ( known [ i ] == 0 || !deduction_arguments ( t, &pattern [ i ], 1, &bound [ i ], 1, next, next_known ) )
			continue;

		own = next;
		own_known = next_known;

	}

	return deduction_defaults ( t, alias, own, own_known ) ? instances_alias ( t, alias, own.data ( ), own.count ( ), place ) : 0;

}

int32_t code::guides_whole ( translation& t, const guides_wanted& wanted, stock::list < template_argument >& bound, stock::list < uint8_t >& known, int32_t place ) {

	if ( wanted.alias >= 0 )
		return guides_through ( t, wanted.alias, wanted.pattern, bound, known, place );

	return deduction_defaults ( t, wanted.class_template, bound, known ) ? instances_class ( t, wanted.class_template, bound.data ( ), bound.count ( ), place ) : 0;

}

int32_t code::guides_built ( translation& t, int32_t template_index, const guides_wanted& wanted, const stock::list < operand >& arguments, int32_t place ) {

	stock::list < template_argument > bound;
	stock::list < uint8_t > known;

	if ( !deduction_match ( t, template_index, nullptr, 0, arguments.data ( ), arguments.count ( ), bound, known ) )
		return 0;

	if ( wanted.alias >= 0 )
		return guides_through ( t, wanted.alias, wanted.pattern, bound, known, place );

	return deduction_defaults ( t, template_index, bound, known ) ? instances_class ( t, wanted.class_template, bound.data ( ), t.templates [ wanted.class_template ].parameters.count ( ), place ) : 0;

}

bool code::guides_bases ( translation& t, int32_t first, const stock::list < operand >& arguments, int32_t& next, stock::list < template_argument >& bound, stock::list < uint8_t >& known ) {

	for ( t.at = first; next < arguments.count ( ); next++ ) {

		int32_t type = 0;

		while ( read_is ( t, KEYWORD_PUBLIC ) || read_is ( t, KEYWORD_PROTECTED ) || read_is ( t, KEYWORD_PRIVATE ) || read_is ( t, KEYWORD_VIRTUAL ) )
			t.at++;

		if ( !qualify_type ( t, type ) )
			return false;

		if ( read_take_mark ( t, "..." ) ) {

			int32_t from = next;

			next = arguments.count ( );

			return deduction_spread ( t, type, arguments.data ( ) + from, next - from, bound, known );

		}

		if ( !deduction_argument ( t, type, arguments [ next ], bound, known ) )
			return false;

		if ( !read_take_mark ( t, "," ) ) {

			next++;

			return true;

		}

	}

	return true;

}

int32_t code::guides_fields ( translation& t, const guides_wanted& wanted, const stock::list < operand >& arguments, int32_t place ) {

	int32_t class_template = wanted.class_template;
	const template_entry holder = t.templates [ class_template ];
	stock::list < template_argument > bound;
	stock::list < uint8_t > known;
	replay_state before;
	int32_t next = 0;
	bool fine = true;

	bound.resize ( holder.parameters.count ( ) );
	known.fill ( holder.parameters.count ( ), 0 );
	templates_save ( t, before );
	t.current = templates_bind_placeholders ( t, class_template, nullptr, nullptr );
	t.pattern = true;
	t.lenient = true;

	if ( holder.bases_first >= 0 )
		fine = guides_bases ( t, holder.bases_first, arguments, next, bound, known );

	for ( t.at = holder.first + 1; fine && next < arguments.count ( ) && t.at < holder.end - 1; ) {

		int32_t end = templates_statement_end ( t, t.at );
		specifiers given;

		if ( !read_is ( t, KEYWORD_USING ) && !read_is ( t, KEYWORD_STATIC ) && !read_is ( t, KEYWORD_TEMPLATE ) && declarations_specifiers ( t, given ) && given.type != 0 ) {

			do {

				declarator named;

				fine = declarations_declarator ( t, given.type, named, false );

				if ( !fine || types_kind ( t.types, named.type ) == type_kind::FUNCTION )
					break;

				fine = next < arguments.count ( ) && deduction_argument ( t, named.type, arguments [ next++ ], bound, known );

			} while ( fine && read_take_mark ( t, "," ) );

		}

		t.at = end + 1;

	}

	t.lenient = false;
	templates_restore ( t, before );

	return fine && next == arguments.count ( ) ? guides_whole ( t, wanted, bound, known, place ) : 0;

}

bool code::guides_copies ( translation& t, int32_t class_template, const stock::list < operand >& arguments ) {

	return arguments.count ( ) == 1 && types_is_record ( t.types, arguments [ 0 ].type ) && t.records [ types_at ( t.types, types_unqualified ( t.types, arguments [ 0 ].type ) ).entity ].template_index == class_template;

}

int32_t code::guides_result ( translation& t, const guides_wanted& wanted, int32_t type, int32_t place ) {

	stock::list < template_argument > bound;
	stock::list < uint8_t > known;
	int32_t class_template = -1;

	if ( wanted.alias < 0 )
		return type;

	guides_arguments ( t, type, class_template, bound );
	known.fill ( bound.count ( ), 1 );

	return class_template == wanted.class_template ? guides_through ( t, wanted.alias, wanted.pattern, bound, known, place ) : 0;

}

int32_t code::guides_choose ( translation& t, int32_t type, const stock::list < operand >& arguments, guides_form form, int32_t place ) {

	guides_wanted wanted;
	int32_t named = guides_class ( t, type );
	uint8_t qualifiers = types_qualifiers ( t.types, type );
	int32_t failures = t.quiet_failures;
	operand callee;
	overload_set found;
	stock::list < int32_t > results;
	stock::list < int32_t > wholes;

	for ( const operand& one : arguments )
		if ( expressions_is_bad ( one ) )
			return 0;

	wanted.class_template = named;

	if ( t.templates [ named ].is_alias ) {

		wanted.alias = named;
		wanted.class_template = guides_aliased ( t, named, wanted.pattern );

		if ( wanted.class_template < 0 ) {

			read_problem ( t, place, stock::writer ( ).add ( names_letters ( t.names, t.templates [ named ].name ) ).add ( " needs its template arguments here, as it does not stand for a class template" ) );

			return 0;

		}

	}

	int32_t class_template = wanted.class_template;

	if ( guides_copies ( t, class_template, arguments ) ) {

		int32_t same = types_unqualified ( t.types, arguments [ 0 ].type );

		if ( guides_result ( t, wanted, same, place ) == same )
			return types_qualified ( t.types, same, qualifiers );

	}

	guides_scan ( t, class_template );

	const stock::list < int32_t > guides = t.templates [ class_template ].guides;
	const stock::list < int32_t > built = t.templates [ class_template ].built;

	t.quiet++;

	for ( int32_t guide : guides ) {

		overload_candidate made;

		made.template_index = guide;
		made.function = overloads_from_template ( t, guide, callee, arguments.data ( ), arguments.count ( ), place );

		if ( made.function < 0 || ( form == guides_form::LIST && lists_taken ( t, made.function ) == 0 ) || !overloads_viable ( t, made.function, nullptr, arguments.data ( ), arguments.count ( ), made.fits ) )
			continue;

		int32_t whole = guides_result ( t, wanted, types_at ( t.types, t.functions [ made.function ].type ).base, place );

		if ( whole == 0 )
			continue;

		results.push ( whole );
		found.candidates.push ( stock::move ( made ) );

	}

	for ( int32_t one : built ) {

		int32_t whole = guides_built ( t, one, wanted, arguments, place );

		if ( whole == 0 || wholes.find ( whole ) >= 0 )
			continue;

		wholes.push ( whole );

		overload_set constructors;

		callee.symbol = initialize_constructors ( t, whole );
		overloads_gather ( t, callee, nullptr, arguments.data ( ), arguments.count ( ), place, { }, constructors );

		int32_t best = overloads_best ( t, constructors );

		if ( best < 0 || ( form == guides_form::LIST && lists_taken ( t, constructors.candidates [ best ].function ) == 0 ) )
			continue;

		constructors.candidates [ best ].template_index = one;
		results.push ( whole );
		found.candidates.push ( stock::move ( constructors.candidates [ best ] ) );

	}

	int32_t made = overloads_best ( t, found );

	for ( int32_t i = 0; made == OVERLOADS_TIE && i < found.candidates.count ( ); i++ )
		if ( guides.find ( found.candidates [ i ].template_index ) >= 0 )
			made = i;

	int32_t result = made >= 0 ? results [ made ] : 0;

	if ( result == 0 && built.empty ( ) && form == guides_form::BRACED )
		result = guides_fields ( t, wanted, arguments, place );



	t.quiet--;
	t.quiet_failures = failures;

	if ( result != 0 )
		return types_qualified ( t.types, result, qualifiers );

	if ( form == guides_form::LIST )
		return 0;

	stock::writer message;

	message.add ( "the template arguments of " ).add ( names_letters ( t.names, t.templates [ named ].name ) ).add ( " cannot be worked out from these values: (" );
	overloads_write_arguments ( t, arguments.data ( ), arguments.count ( ), message );
	message.letter ( ')' );
	read_problem ( t, place, message );

	return 0;

}

int32_t code::guides_ahead ( translation& t, int32_t type, int32_t place ) {

	if ( guides_class ( t, type ) < 0 )
		return type;

	stock::list < template_argument > pattern;
	int32_t class_template = guides_class ( t, type );

	if ( t.templates [ class_template ].is_alias )
		class_template = guides_aliased ( t, class_template, pattern );

	int32_t start = t.at;
	bool discard = t.discard;
	bool previewing = t.previewing;
	bool assigned = read_take_mark ( t, "=" );
	bool braced = read_mark ( t, "{" );
	stock::list < operand > arguments;
	stock::list < operand > whole;
	operand given;

	given.kind = operand_kind::BRACED;
	given.number = t.at;
	given.place = t.at;
	whole.push ( given );

	t.discard = true;
	t.previewing = true;

	if ( braced )
		initialize_braced_arguments ( t, arguments );
	else if ( assigned )
		arguments.push ( expressions_assignment ( t ) );
	else if ( read_mark ( t, "(" ) )
		expressions_arguments ( t, arguments );

	t.discard = discard;
	t.previewing = previewing;
	t.at = start;

	int32_t listed = braced && !guides_copies ( t, class_template, arguments ) ? guides_choose ( t, type, whole, guides_form::LIST, place ) : 0;

	return listed != 0 ? listed : guides_choose ( t, type, arguments, braced ? guides_form::BRACED : guides_form::VALUES, place );

}