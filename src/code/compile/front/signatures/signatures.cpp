#include "code/compile/front/signatures/signatures.h"
#include "code/compile/front/abbreviated/abbreviated.h"
#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/expand/expand.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/values/values.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"

bool code::signatures_named ( int32_t name ) {

	return name >= KEYWORD_FUNCTION_PLAIN && name <= KEYWORD_FUNCTION_SIGNATURE;

}

int32_t code::signatures_emission ( const translation& t ) {

	int32_t at = t.emit;

	while ( at >= 0 && t.emissions [ at ].trial )
		at = t.emissions [ at ].within;

	return at;

}

void code::signatures_around ( const stock::writer& around, stock::writer& out ) {

	if ( around.empty ( ) )
		return;

	if ( around.get ( ) [ 0 ] != '[' && around.get ( ) [ 0 ] != '.' )
		out.letter ( ' ' );

	out.add ( around.get ( ), around.size ( ) );

}

void code::signatures_parameter ( const translation& t, int32_t pattern, int64_t index, stock::writer& out ) {

	int32_t name = t.templates [ pattern ].parameters [ static_cast < int32_t > ( index ) ].name;

	if ( name < 0 )
		out.letter ( '$' ).number ( index );
	else if ( stock::text ( names_letters ( t.names, name ) ).starts ( ABBREVIATED_PREFIX ) )
		out.add ( "auto" );
	else
		out.add ( names_letters ( t.names, name ) );

}

void code::signatures_type ( const translation& t, int32_t type, int32_t pattern, const stock::writer& around, stock::writer& out ) {

	const type_entry& one = types_at ( t.types, type );
	stock::writer inner;

	switch ( one.kind ) {

		case type_kind::POINTER:
		case type_kind::REFERENCE:
		case type_kind::RVALUE:
		case type_kind::MEMBER: {

			if ( one.kind == type_kind::MEMBER ) {

				signatures_plain ( t, one.entity, pattern, inner );
				inner.add ( "::" );

			}

			inner.add ( one.kind == type_kind::REFERENCE ? "&" : one.kind == type_kind::RVALUE ? "&&" : "*" );

			if ( one.qualifiers & TYPES_CONST )
				inner.add ( "const" );

			if ( one.qualifiers & TYPES_VOLATILE )
				inner.add ( ( one.qualifiers & TYPES_CONST ) ? " volatile" : "volatile" );

			if ( ( one.qualifiers & ( TYPES_CONST | TYPES_VOLATILE ) ) != 0 )
				signatures_around ( around, inner );
			else
				inner.add ( around.get ( ), around.size ( ) );

			type_kind aimed = types_kind ( t.types, one.base );

			if ( aimed != type_kind::ARRAY && aimed != type_kind::FUNCTION )
				return signatures_type ( t, one.base, pattern, inner, out );

			stock::writer grouped;

			grouped.letter ( '(' ).add ( inner.get ( ), inner.size ( ) ).letter ( ')' );

			return signatures_type ( t, one.base, pattern, grouped, out );

		}

		case type_kind::ARRAY:

			inner.add ( around.get ( ), around.size ( ) ).letter ( '[' );

			if ( one.length >= 0 )
				inner.number ( one.length );
			else if ( one.length <= TYPES_LENGTH_PARAM )
				signatures_parameter ( t, pattern, TYPES_LENGTH_PARAM - one.length, inner );

			inner.letter ( ']' );

			return signatures_type ( t, one.base, pattern, inner, out );

		case type_kind::FUNCTION:

			inner.add ( around.get ( ), around.size ( ) );
			signatures_parameters ( t, type, pattern, -1, inner );
			signatures_qualifiers ( one.qualifiers, inner );

			if ( one.length <= TYPES_LENGTH_PARAM ) {

				inner.add ( " noexcept (" );
				signatures_parameter ( t, pattern, TYPES_LENGTH_PARAM - one.length, inner );
				inner.letter ( ')' );

			}

			return signatures_type ( t, one.base, pattern, inner, out );

		default:
			break;

	}

	if ( one.qualifiers & TYPES_CONST )
		out.add ( "const " );

	if ( one.qualifiers & TYPES_VOLATILE )
		out.add ( "volatile " );

	switch ( one.kind ) {

		case type_kind::RECORD: {

			const record& made = t.records [ one.entity ];

			if ( made.is_lambda ) {

				const piece& at = t.tokens [ made.place ];

				out.add ( "(lambda at " ).add ( expand_file_path ( t.source, at.file ) ).letter ( ':' ).number ( at.line ).letter ( ':' ).number ( at.column ).letter ( ')' );

			} else {

				signatures_scope ( t, made.members, out );

			}

			break;

		}

		case type_kind::ENUM: {

			const enumeration& made = t.enums [ one.entity ];

			signatures_inside ( t, made.scope, out );
			out.add ( made.name >= 0 ? names_letters ( t.names, made.name ) : "(unnamed enum)" );

			break;

		}

		case type_kind::PARAM:

			signatures_parameter ( t, pattern, one.entity, out );

			break;

		case type_kind::TEMPLATE_ID: {

			const template_entry& made = t.templates [ one.entity ];

			if ( made.parameter >= 0 )
				signatures_parameter ( t, pattern, made.parameter, out );
			else
				scopes_write_template ( t, one.entity, out );

			out.letter ( '<' );
			signatures_arguments ( t, t.types.arguments.data ( ) + one.first, one.count, pattern, out );
			out.letter ( '>' );

			break;

		}

		case type_kind::DEPENDENT:

			out.add ( "<dependent type>" );

			break;

		case type_kind::AUTO:

			out.add ( one.entity == TYPES_AUTO_EXACT ? "decltype(auto)" : "auto" );

			break;

		default:

			scopes_write_type ( t, types_builtin ( one.kind ), out );

			break;

	}

	signatures_around ( around, out );

}

void code::signatures_plain ( const translation& t, int32_t type, int32_t pattern, stock::writer& out ) {

	stock::writer nothing;

	signatures_type ( t, type, pattern, nothing, out );

}

void code::signatures_parameters ( const translation& t, int32_t type, int32_t pattern, int32_t pack, stock::writer& out ) {

	const type_entry& one = types_at ( t.types, type );

	out.letter ( '(' );

	for ( int32_t i = 0; i < one.count; i++ ) {

		stock::writer dots;

		if ( i > 0 )
			out.add ( ", " );

		if ( i == pack )
			dots.add ( "..." );

		signatures_type ( t, t.types.lists [ one.first + i ], pattern, dots, out );

	}

	if ( one.variadic )
		out.add ( one.count > 0 ? ", ..." : "..." );

	out.letter ( ')' );

}

void code::signatures_qualifiers ( uint8_t qualifiers, stock::writer& out ) {

	if ( qualifiers & TYPES_CONST )
		out.add ( " const" );

	if ( qualifiers & TYPES_VOLATILE )
		out.add ( " volatile" );

	if ( qualifiers & TYPES_ON_LVALUE )
		out.add ( " &" );

	if ( qualifiers & TYPES_ON_TEMPORARY )
		out.add ( " &&" );

	if ( qualifiers & TYPES_NOEXCEPT )
		out.add ( " noexcept" );

}

void code::signatures_character ( const type_table& table, type_kind kind, int64_t value, stock::writer& out ) {

	const char* escapes = "abtnvfr";
	int32_t size = types_builtin_size ( table, types_builtin ( kind ) );

	switch ( kind ) {

		case type_kind::SCHAR: out.add ( "(signed char)" ); break;
		case type_kind::UCHAR: out.add ( "(unsigned char)" ); break;
		case type_kind::WCHAR: out.letter ( 'L' ); break;
		case type_kind::CHAR8: out.add ( "u8" ); break;
		case type_kind::CHAR16: out.letter ( 'u' ); break;
		case type_kind::CHAR32: out.letter ( 'U' ); break;
		default: break;

	}

	out.letter ( '\'' );

	if ( value == '\'' || value == '\\' )
		out.letter ( '\\' ).letter ( static_cast < char > ( value ) );
	else if ( value >= ' ' && value <= '~' )
		out.letter ( static_cast < char > ( value ) );
	else if ( value >= '\a' && value <= '\r' )
		out.letter ( '\\' ).letter ( escapes [ value - '\a' ] );
	else
		out.add ( "\\x" ).hex ( static_cast < uint64_t > ( value ) & ( size == 1 ? 0xffu : 0xffffffffu ), size * 2 );

	out.letter ( '\'' );

}

void code::signatures_digits ( bool negatives, int64_t value, stock::writer& out ) {

	if ( negatives )
		out.number ( value );
	else
		out.natural ( static_cast < uint64_t > ( value ) );

}

void code::signatures_enumerator ( const translation& t, int32_t type, int64_t value, stock::writer& out ) {

	const enumeration& made = t.enums [ types_at ( t.types, type ).entity ];

	for ( int32_t one : made.values ) {

		if ( t.symbols [ one ].value != value )
			continue;

		signatures_inside ( t, made.scope, out );

		if ( made.scoped )
			out.add ( names_letters ( t.names, made.name ) ).add ( "::" );

		out.add ( names_letters ( t.names, t.symbols [ one ].name ) );

		return;

	}

	out.letter ( '(' );
	signatures_plain ( t, made.type, -1, out );
	out.letter ( ')' );
	signatures_digits ( types_is_signed ( t.types, made.underlying ), value, out );

}

void code::signatures_member ( const translation& t, int32_t type, int64_t value, stock::writer& out ) {

	int32_t record_index = types_at ( t.types, types_at ( t.types, type ).entity ).entity;
	int32_t wanted = types_at ( t.types, type ).base;
	int64_t start = member_pointers_shape ( t, type ) == member_shape::SHARED ? member_pointers_table_start ( t, record_index ) : 0;
	int64_t offset = start == 0 ? value : member_pointers_adjust ( t, value ) + start;

	for ( int32_t index : t.records [ record_index ].fields ) {

		if ( t.fields [ index ].offset != offset || t.fields [ index ].type != wanted || types_kind ( t.types, wanted ) == type_kind::FUNCTION )
			continue;

		out.letter ( '&' );
		signatures_inside ( t, t.records [ record_index ].members, out );
		out.add ( names_letters ( t.names, t.fields [ index ].name ) );

		return;

	}

	out.add ( "nullptr" );

}

void code::signatures_value ( const translation& t, int32_t type, int64_t value, stock::writer& out ) {

	type_kind kind = types_kind ( t.types, type );

	switch ( kind ) {

		case type_kind::BOOL: out.add ( value != 0 ? "true" : "false" ); return;
		case type_kind::NULLPTR:
		case type_kind::POINTER: out.add ( "nullptr" ); return;
		case type_kind::MEMBER: return signatures_member ( t, type, value, out );
		case type_kind::ENUM: return signatures_enumerator ( t, type, value, out );

		case type_kind::CHAR:
		case type_kind::SCHAR:
		case type_kind::UCHAR:
		case type_kind::WCHAR:
		case type_kind::CHAR8:
		case type_kind::CHAR16:
		case type_kind::CHAR32:
			return signatures_character ( t.types, kind, value, out );

		case type_kind::SHORT: out.add ( "(short)" ); break;
		case type_kind::USHORT: out.add ( "(unsigned short)" ); break;
		default: break;

	}

	signatures_digits ( types_is_signed ( t.types, type ), value, out );

	switch ( kind ) {

		case type_kind::UINT: out.letter ( 'U' ); break;
		case type_kind::LONG: out.letter ( 'L' ); break;
		case type_kind::ULONG: out.add ( "UL" ); break;
		case type_kind::LLONG: out.add ( "LL" ); break;
		case type_kind::ULLONG: out.add ( "ULL" ); break;
		default: break;

	}

}

void code::signatures_arguments ( const translation& t, const template_argument* arguments, int32_t count, int32_t pattern, stock::writer& out ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const template_argument& one = arguments [ i ];

		if ( i > 0 && ( one.kind != argument_kind::PACK || one.count > 0 ) )
			out.add ( ", " );

		switch ( one.kind ) {

			case argument_kind::TYPE: signatures_plain ( t, one.type, pattern, out ); break;
			case argument_kind::VALUE: signatures_value ( t, one.type, one.value, out ); break;
			case argument_kind::OBJECT: out.add ( t.fixed_values [ static_cast < int32_t > ( one.value ) ].shown ); break;
			case argument_kind::VALUE_PARAM: signatures_parameter ( t, pattern, one.value, out ); break;
			case argument_kind::TEMPLATE: scopes_write_template ( t, static_cast < int32_t > ( one.value ), out ); break;
			case argument_kind::PACK: signatures_arguments ( t, t.types.arguments.data ( ) + one.first, one.count, pattern, out ); break;
			default: out.add ( "<dependent value>" ); break;

		}

	}

}

void code::signatures_scope ( const translation& t, int32_t index, stock::writer& out ) {

	if ( index <= ENTITIES_GLOBAL_SCOPE )
		return;

	const scope& one = t.scopes [ index ];

	if ( one.kind == scope_kind::PARAMETERS && t.functions [ one.entity ].body_first >= 0 ) {

		signatures_function ( t, one.entity, out );
		signatures_parameters ( t, t.functions [ one.entity ].type, -1, -1, out );

		return;

	}

	if ( ( one.kind != scope_kind::NAMESPACE && one.kind != scope_kind::RECORD ) || one.inline_namespace )
		return signatures_scope ( t, one.parent, out );

	signatures_inside ( t, one.parent, out );

	if ( one.kind == scope_kind::NAMESPACE ) {

		out.add ( stock::equal ( names_letters ( t.names, one.name ), DECLARATIONS_NAMELESS ) ? "(anonymous namespace)" : names_letters ( t.names, one.name ) );

		return;

	}

	const record& made = t.records [ one.entity ];

	if ( made.name >= 0 && !made.is_lambda )
		out.add ( names_letters ( t.names, made.name ) );
	else
		out.add ( made.is_union ? "(anonymous union)" : made.is_class || made.is_lambda ? "(anonymous class)" : "(anonymous struct)" );

	if ( made.template_index >= 0 ) {

		out.letter ( '<' );
		signatures_arguments ( t, t.types.arguments.data ( ) + made.arguments_first, made.arguments_count, -1, out );
		out.letter ( '>' );

	}

}

void code::signatures_inside ( const translation& t, int32_t scope, stock::writer& out ) {

	int32_t before = out.size ( );

	signatures_scope ( t, scope, out );

	if ( out.size ( ) > before )
		out.add ( "::" );

}

void code::signatures_name ( const translation& t, int32_t function_index, stock::writer& out ) {

	const function& one = t.functions [ function_index ];

	if ( one.flags & FUNCTION_DESTRUCTOR )
		out.letter ( '~' );

	out.add ( names_letters ( t.names, ( one.flags & ( FUNCTION_CONSTRUCTOR | FUNCTION_DESTRUCTOR ) ) ? t.records [ one.record ].name : one.name ) );

}

void code::signatures_function ( const translation& t, int32_t function_index, stock::writer& out ) {

	const function& one = t.functions [ function_index ];

	signatures_inside ( t, one.record >= 0 ? t.records [ one.record ].members : one.scope, out );
	signatures_name ( t, function_index, out );

}

void code::signatures_bound ( const translation& t, int32_t template_index, int32_t first, int32_t count, stock::writer& out ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const template_argument& given = t.types.arguments [ first + i ];

		if ( t.templates [ template_index ].parameters [ i ].name < 0 )
			continue;

		out.add ( out.empty ( ) ? "" : ", " );
		signatures_parameter ( t, template_index, i, out );
		out.add ( " = " );

		if ( given.kind == argument_kind::PACK )
			out.letter ( '<' );

		signatures_arguments ( t, &given, 1, -1, out );

		if ( given.kind == argument_kind::PACK )
			out.letter ( '>' );

	}

}

void code::signatures_bindings ( const translation& t, int32_t index, stock::writer& out ) {

	if ( index <= ENTITIES_GLOBAL_SCOPE )
		return;

	const scope& one = t.scopes [ index ];

	signatures_bindings ( t, one.parent, out );

	if ( one.kind != scope_kind::RECORD || t.scopes [ one.parent ].kind != scope_kind::BINDINGS )
		return;

	const record& made = t.records [ one.entity ];

	if ( made.template_index >= 0 )
		signatures_bound ( t, made.template_index, made.arguments_first, made.arguments_count, out );

}

void code::signatures_whole ( translation& t, int32_t emission, bool conventions, stock::writer& out ) {

	int32_t function_index = t.emissions [ emission ].function;
	const function one = t.functions [ function_index ];
	bool made_from_template = one.template_index >= 0 && ( one.flags & FUNCTION_SPECIALIZED ) == 0;
	int32_t type = one.type;
	int32_t result = t.emissions [ emission ].written_result;
	int32_t pack = -1;
	int32_t pattern = -1;

	if ( made_from_template && deduction_function_pattern ( t, one.template_index, nullptr, nullptr, type, pack ) ) {

		pattern = one.template_index;
		result = types_at ( t.types, type ).base;

	}

	stock::writer named;
	stock::writer bound;

	if ( conventions )
		named.add ( ( types_at ( t.types, one.type ).qualifiers & TYPES_VECTOR_CALL ) ? "__vectorcall " : "__cdecl " );

	signatures_function ( t, function_index, named );

	if ( conventions && types_at ( t.types, type ).count == 0 && !types_at ( t.types, type ).variadic )
		named.add ( "(void)" );
	else
		signatures_parameters ( t, type, pattern, pack, named );

	signatures_qualifiers ( scopes_object_qualifiers ( one.flags ), named );

	if ( one.flags & FUNCTION_VIRTUAL )
		out.add ( "virtual " );

	if ( one.record >= 0 && ( one.flags & ( FUNCTION_STATIC | FUNCTION_SELF ) ) == FUNCTION_STATIC )
		out.add ( "static " );

	if ( one.flags & ( FUNCTION_CONSTRUCTOR | FUNCTION_DESTRUCTOR ) )
		out.add ( named.get ( ), named.size ( ) );
	else
		signatures_type ( t, result, pattern, named, out );

	if ( one.record >= 0 )
		signatures_bindings ( t, t.records [ one.record ].members, bound );

	if ( made_from_template )
		signatures_bound ( t, one.template_index, one.arguments_first, one.arguments_count, bound );

	if ( !bound.empty ( ) )
		out.add ( " [" ).add ( bound.get ( ), bound.size ( ) ).letter ( ']' );

}

code::operand code::signatures_read ( translation& t ) {

	int32_t place = t.at;
	int32_t word = read_peek ( t ).name;
	int32_t emission = signatures_emission ( t );
	stock::writer text;

	t.at++;

	if ( emission < 0 ) {

		stock::writer message;

		message.add ( names_letters ( t.names, word ) ).add ( " names the function it is written in, and there is none here" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	if ( word == KEYWORD_FUNCTION_PLAIN )
		signatures_name ( t, t.emissions [ emission ].function, text );
	else if ( word == KEYWORD_FUNCTION_QUALIFIED )
		signatures_function ( t, t.emissions [ emission ].function, text );
	else
		signatures_whole ( t, emission, word == KEYWORD_FUNCTION_SIGNATURE, text );

	return expressions_text ( t, text.get ( ), text.size ( ) + 1, type_kind::CHAR, place );

}