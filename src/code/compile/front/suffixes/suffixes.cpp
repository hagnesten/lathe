#include "code/compile/front/suffixes/suffixes.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/values/values.h"
#include "code/compile/front/fixed/values/values.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

stock::text code::suffixes_of ( const piece& literal ) {

	int32_t end = literal.size;

	while ( literal.letters [ end - 1 ] != '"' && literal.letters [ end - 1 ] != '\'' )
		end--;

	return stock::text ( literal.letters + end, literal.size - end );

}

int32_t code::suffixes_operator_name ( translation& t ) {

	int32_t place = t.at;
	const piece quotes = read_peek ( t );
	stock::text suffix = suffixes_of ( quotes );

	t.at++;

	if ( quotes.letters [ 0 ] != '"' || quotes.letters [ 1 ] != '"' ) {

		read_problem ( t, place, "a literal operator is named by \"\" and a suffix" );

		return -1;

	}

	if ( suffix.empty ( ) && read_peek ( t ).kind == token_kind::NAME ) {

		suffix = stock::text ( read_peek ( t ).letters, read_peek ( t ).size );
		t.at++;

	}

	if ( suffix.empty ( ) ) {

		read_problem ( t, place, "a literal operator needs a suffix after \"\"" );

		return -1;

	}

	stock::writer spelled;

	spelled.add ( SUFFIXES_OPERATOR ).add ( suffix );

	return names_intern ( t.names, spelled.get ( ), spelled.size ( ) );

}

bool code::suffixes_takes ( const translation& t, int32_t symbol, type_kind kind ) {

	for ( int32_t walk = symbol; walk >= 0; walk = t.symbols [ walk ].next ) {

		if ( t.symbols [ walk ].kind != symbol_kind::FUNCTION )
			continue;

		const type_entry& type = types_at ( t.types, t.functions [ t.symbols [ walk ].entity ].type );

		if ( type.count == 1 && types_kind ( t.types, t.types.lists [ type.first ] ) == kind )
			return true;

	}

	return false;

}

bool code::suffixes_takes_text ( translation& t, int32_t symbol, const template_argument& text, int32_t place ) {

	int32_t failures = t.quiet_failures;
	bool taken = false;

	t.quiet++;

	for ( int32_t walk = symbol; walk >= 0 && !taken; walk = t.symbols [ walk ].next ) {

		if ( t.symbols [ walk ].kind != symbol_kind::TEMPLATE )
			continue;

		int32_t template_index = t.symbols [ walk ].entity;
		const template_parameter first = t.templates [ template_index ].parameters [ 0 ];
		template_argument given = text;

		taken = !first.is_type && !first.is_template && !first.pack && templates_settle_value ( t, template_index, 0, { }, given, place );

	}

	t.quiet--;
	t.quiet_failures = failures;

	return taken;

}

code::operand code::suffixes_overloads ( translation& t, const stock::text& suffix, int32_t place ) {

	stock::writer spelled;
	operand callee;

	spelled.add ( SUFFIXES_OPERATOR ).add ( suffix );
	callee.kind = operand_kind::OVERLOADS;
	callee.name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );
	callee.symbol = scopes_find ( t, t.current, callee.name );
	callee.type = types_builtin ( type_kind::VOID );
	callee.place = place;

	return callee;

}

code::type_kind code::suffixes_real ( const translation& t, const stock::text& suffix ) {

	const suffix_kind known [ SUFFIXES_REAL_COUNT ] = {
		{ "f32", type_kind::FLOAT }, { "f64", type_kind::DOUBLE }, { "f32x", type_kind::DOUBLE }, { "f64x", type_kind::LDOUBLE }, { "f128", type_kind::FLOAT128 },
		{ "w", type_kind::LDOUBLE }, { "q", type_kind::FLOAT128 }
	};
	stock::writer small;

	for ( int32_t i = 0; i < suffix.size ( ); i++ )
		small.letter ( stock::lower ( suffix [ i ] ) );

	for ( const suffix_kind& one : known )
		if ( t.module.system == os::system_kind::LINUX && stock::equal ( small.get ( ), one.suffix ) )
			return one.kind == type_kind::FLOAT128 && t.module.processor == os::processor_kind::ARM64 ? type_kind::LDOUBLE : one.kind;

	return type_kind::NONE;

}

code::operand code::suffixes_number ( translation& t, const piece& literal, const number_form& form, int32_t place ) {

	operand callee = suffixes_overloads ( t, stock::text ( literal.letters + form.suffix_at, literal.size - form.suffix_at ), place );
	stock::list < operand > arguments;

	if ( suffixes_takes ( t, callee.symbol, form.floating ? type_kind::LDOUBLE : type_kind::ULLONG ) ) {

		if ( form.overflow ) {

			read_problem ( t, place, "this number is too large for any integer type" );

			return expressions_bad ( );

		}

		arguments.push ( form.floating ? expressions_real ( t, literal, form, type_kind::LDOUBLE, place ) : convert_constant ( types_builtin ( type_kind::ULLONG ), static_cast < int64_t > ( form.value ) ) );

	} else if ( suffixes_takes ( t, callee.symbol, type_kind::POINTER ) ) {

		stock::list < char > letters;

		letters.add ( literal.letters, form.suffix_at );
		letters.push ( 0 );
		arguments.push ( expressions_text ( t, letters.data ( ), letters.count ( ), type_kind::CHAR, place ) );

	} else {

		stock::list < template_argument > letters;

		for ( int32_t i = 0; i < form.suffix_at; i++ ) {

			template_argument one;

			one.kind = argument_kind::VALUE;
			one.type = types_builtin ( type_kind::CHAR );
			one.value = literal.letters [ i ];
			letters.push ( one );

		}

		callee.explicit_first = types_store_arguments ( t.types, letters.data ( ), letters.count ( ) );
		callee.explicit_count = letters.count ( );

	}

	return calls_invoke ( t, callee, arguments, place );

}

code::operand code::suffixes_string ( translation& t ) {

	int32_t place = t.at;
	stock::text suffix;

	for ( int32_t k = t.at; k < t.token_count && t.tokens [ k ].kind == token_kind::STRING; k++ ) {

		stock::text one = suffixes_of ( t.tokens [ k ] );

		if ( !one.empty ( ) && !suffix.empty ( ) && one != suffix )
			read_problem ( t, k, "strings with different suffixes cannot be joined" );

		if ( !one.empty ( ) )
			suffix = one;

	}

	operand made = expressions_string ( t );

	if ( suffix.empty ( ) || expressions_is_bad ( made ) )
		return made;

	operand callee = suffixes_overloads ( t, suffix, place );
	stock::list < operand > arguments;
	template_argument whole;

	whole.kind = argument_kind::HELD;
	whole.value = fixed_values_hold ( t, made );

	if ( suffixes_takes_text ( t, callee.symbol, whole, place ) ) {

		callee.explicit_first = types_store_arguments ( t.types, &whole, 1 );
		callee.explicit_count = 1;

		return calls_invoke ( t, callee, arguments, place );

	}

	arguments.push ( made );
	arguments.push ( convert_constant ( types_size_type ( t.types ), types_at ( t.types, made.type ).length - 1 ) );

	return calls_invoke ( t, callee, arguments, place );

}

code::operand code::suffixes_character ( translation& t ) {

	int32_t place = t.at;
	stock::text suffix = suffixes_of ( read_peek ( t ) );
	operand made = expressions_character ( t );

	if ( suffix.empty ( ) || expressions_is_bad ( made ) )
		return made;

	stock::list < operand > arguments;

	arguments.push ( made );

	return calls_invoke ( t, suffixes_overloads ( t, suffix, place ), arguments, place );

}