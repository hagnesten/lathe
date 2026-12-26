#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/modes/modes.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/plain_c/counted/counted.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

int32_t code::declarations_member_star ( const translation& t, int32_t from ) {

	int32_t at = piece_mark ( t.tokens [ from ], "::" ) ? from + 1 : from;

	for ( ;; ) {

		if ( t.tokens [ at ].kind == token_kind::NAME && t.tokens [ at ].name == KEYWORD_TEMPLATE )
			at++;

		if ( t.tokens [ at ].kind != token_kind::NAME || t.tokens [ at ].name < KEYWORD_FINAL )
			return -1;

		at++;

		if ( piece_mark ( t.tokens [ at ], "<" ) )
			at = read_angle_close ( t, at ) + 1;

		if ( !piece_mark ( t.tokens [ at ], "::" ) )
			return -1;

		at++;

		if ( piece_mark ( t.tokens [ at ], "*" ) )
			return at;

	}

}

uint8_t code::declarations_pointer_qualifiers ( translation& t, int64_t& shortened ) {

	uint8_t qualifiers = 0;
	bool extends_sign = true;

	for ( ;; ) {

		if ( read_take ( t, KEYWORD_CONST ) )
			qualifiers |= TYPES_CONST;
		else if ( read_take ( t, KEYWORD_VOLATILE ) )
			qualifiers |= TYPES_VOLATILE;
		else if ( read_take ( t, KEYWORD_ATOMIC ) )
			qualifiers |= TYPES_ATOMIC;
		else if ( read_take ( t, KEYWORD_SHORT_POINTER ) )
			shortened = TYPES_SHORT_SIGNED;
		else if ( read_take ( t, KEYWORD_UNSIGNED_POINTER ) )
			extends_sign = false;
		else if ( !read_take ( t, KEYWORD_RESTRICT ) && !read_take ( t, KEYWORD_CDECL ) )
			break;

	}

	if ( shortened != 0 && !extends_sign )
		shortened = TYPES_SHORT_UNSIGNED;

	return qualifiers;

}

uint8_t code::declarations_function_qualifiers ( translation& t, const declarator& named ) {

	uint8_t qualifiers = scopes_object_qualifiers ( named.object_flags );

	if ( named.vector_call )
		qualifiers |= TYPES_VECTOR_CALL;

	if ( named.no_throw )
		qualifiers |= TYPES_NOEXCEPT;

	if ( named.noexcept_first >= 0 ) {

		int32_t after = t.at;
		bool holds = false;

		t.at = named.noexcept_first + 1;

		if ( !( t.pattern && templates_dependent ( t, t.at, read_close_of ( t, named.noexcept_first ) ) ) && expressions_truth ( t, holds ) && holds )
			qualifiers |= TYPES_NOEXCEPT;

		t.at = after;

	}

	return qualifiers;

}

int64_t code::declarations_throws_when ( translation& t, const declarator& named ) {

	if ( named.noexcept_first < 0 || !t.pattern )
		return 0;

	int32_t after = t.at;
	int32_t close = read_close_of ( t, named.noexcept_first );

	t.at = named.noexcept_first + 1;

	int64_t made = templates_dependent ( t, t.at, close ) ? templates_length ( t, close ) : 0;

	t.at = after;

	return made;

}

int32_t code::declarations_full_type ( translation& t, const declarator& named ) {

	if ( types_kind ( t.types, named.type ) != type_kind::FUNCTION || named.parameters_first < 0 )
		return named.type;

	int32_t type = types_function_as ( t.types, named.type, declarations_function_qualifiers ( t, named ) );
	int64_t asks = declarations_throws_when ( t, named );

	return asks != 0 ? types_function_asking ( t.types, type, asks ) : type;

}

void code::declarations_check_compound ( translation& t, type_kind made, int32_t of, int32_t place ) {

	type_kind kind = types_kind ( t.types, of );
	bool reference = kind == type_kind::REFERENCE || kind == type_kind::RVALUE;

	if ( made == type_kind::POINTER && reference )
		read_problem ( t, place, "there are no pointers to references" );
	else if ( made == type_kind::REFERENCE && kind == type_kind::VOID )
		read_problem ( t, place, "there are no references to void" );
	else if ( made == type_kind::ARRAY && ( reference || kind == type_kind::FUNCTION || kind == type_kind::VOID ) )
		read_problem ( t, place, "an array holds objects, not references, functions or void" );

}

bool code::declarations_declarator ( translation& t, int32_t base, declarator& out, bool abstract ) {

	int32_t type = base;

	out.place = t.at;

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return false;

	}

	for ( ;; ) {

		read_join ( out.marks, read_attributes ( t ) );

		if ( read_take ( t, KEYWORD_VECTORCALL ) ) {

			out.vector_call = true;

			continue;

		}

		if ( read_take_mark ( t, "*" ) ) {

			declarations_check_compound ( t, type_kind::POINTER, type, t.at - 1 );

			int64_t shortened = 0;
			uint8_t qualifiers = declarations_pointer_qualifiers ( t, shortened );
			int32_t pointer = types_pointer ( t.types, type, shortened );

			type = types_qualified ( t.types, pointer, qualifiers );

			continue;

		}

		int32_t star = declarations_member_star ( t, t.at );

		if ( star >= 0 ) {

			int32_t place = t.at;
			int32_t holder = 0;

			if ( !qualify_type ( t, holder ) || t.at + 1 != star || !( types_is_record ( t.types, holder ) || types_is_dependent ( t.types, holder ) ) ) {

				read_problem ( t, place, "expected a class before ::*" );
				read_leave ( t );

				return false;

			}

			t.at = star + 1;

			int32_t pointer = types_member ( t.types, holder, type );
			int64_t shortened = 0;
			uint8_t qualifiers = declarations_pointer_qualifiers ( t, shortened );

			if ( shortened != 0 )
				read_problem ( t, star + 2, "a pointer to a member cannot be made shorter" );

			type = types_qualified ( t.types, pointer, qualifiers );

			continue;

		}

		if ( read_take_mark ( t, "&" ) ) {

			declarations_check_compound ( t, type_kind::REFERENCE, type, t.at - 1 );
			type = types_reference ( t.types, type );

			while ( read_take ( t, KEYWORD_RESTRICT ) )
				continue;

			continue;

		}

		if ( read_take_mark ( t, "&&" ) ) {

			declarations_check_compound ( t, type_kind::REFERENCE, type, t.at - 1 );
			type = types_rvalue ( t.types, type );

			while ( read_take ( t, KEYWORD_RESTRICT ) )
				continue;

			continue;

		}

		break;

	}

	bool wrapped = !abstract && read_mark ( t, "(" ) && read_peek ( t, 1 ).kind == token_kind::NAME && read_peek ( t, 1 ).name >= KEYWORD_FINAL && read_mark ( t, ")", 2 );

	if ( !wrapped && ( read_mark ( t, "(" ) && ( read_mark ( t, "*", 1 ) || read_mark ( t, "&", 1 ) || read_mark ( t, "&&", 1 ) || read_is ( t, KEYWORD_CDECL, 1 ) || read_is ( t, KEYWORD_STDCALL, 1 ) || read_is ( t, KEYWORD_VECTORCALL, 1 ) || declarations_member_star ( t, t.at + 1 ) >= 0 ) ) ) {

		int32_t open = t.at;
		int32_t close = read_close_of ( t, open );

		t.at = open + 1;

		bool vector = read_take ( t, KEYWORD_VECTORCALL );
		int32_t inside = t.at;

		t.at = close + 1;
		declarations_suffixes ( t, type, out, 1 );

		if ( vector && types_kind ( t.types, type ) == type_kind::FUNCTION )
			type = types_function_as ( t.types, type, types_at ( t.types, type ).qualifiers | TYPES_VECTOR_CALL );

		int32_t after = t.at;

		t.at = inside;
		read_skip_attributes ( t );

		bool fine = declarations_declarator ( t, type, out, abstract );

		if ( fine && t.at != close )
			read_problem ( t, t.at, "expected ) in this declarator" );

		t.at = after;
		read_leave ( t );

		return fine;

	}

	if ( read_take_mark ( t, "..." ) )
		out.pack_parameter = true;

	if ( wrapped ) {

		out.name = read_peek ( t, 1 ).name;
		out.place = t.at + 1;
		t.at += 3;

	}

	bool closes = !abstract && !wrapped && read_mark ( t, "(" ) && read_is ( t, KEYWORD_OPERATOR, 1 );

	if ( closes )
		t.at++;

	const piece& here = read_peek ( t );
	bool has_name = ( here.kind == token_kind::NAME && here.name >= KEYWORD_FINAL ) || read_is ( t, KEYWORD_OPERATOR ) || ( read_mark ( t, "::" ) && !abstract ) || ( read_mark ( t, "~" ) && read_peek ( t, 1 ).kind == token_kind::NAME && !abstract );

	if ( has_name && !wrapped ) {

		resolved named;
		int32_t place = t.at;

		if ( read_peek ( t ).kind == token_kind::NAME && !read_mark ( t, "::", 1 ) && ( !read_mark ( t, "<", 1 ) || t.at == t.bare_name_at ) && !read_is ( t, KEYWORD_OPERATOR ) ) {

			out.name = read_peek ( t ).name;
			out.place = place;
			t.at++;

			if ( read_mark ( t, "<" ) )
				t.at = read_angle_close ( t, t.at ) + 1;

		} else {

			named.declares = true;

			if ( !qualify_parse ( t, named, false ) ) {

				read_leave ( t );

				return false;

			}

			out.name = named.name;
			out.place = named.place;
			out.scope = named.qualified ? named.scope : -1;

			if ( named.kind == symbol_kind::TEMPLATE && named.has_arguments ) {

				out.template_index = templates_function_from ( t, named.symbol );
				out.has_arguments = true;
				out.arguments = stock::move ( named.arguments );

			}

		}

	} else if ( !abstract && !wrapped && !t.pattern ) {

		read_problem ( t, t.at, "expected a name in this declaration" );
		read_leave ( t );

		return false;

	}

	if ( closes )
		read_expect ( t, ")" );

	int32_t saved = t.current;

	if ( out.scope >= 0 )
		t.current = declarations_inside ( t, out.scope );

	out.type = type;
	read_join ( out.marks, read_attributes ( t ) );
	declarations_suffixes ( t, out.type, out, 0 );
	declarations_label ( t, out );
	read_join ( out.marks, read_attributes ( t ) );
	out.type = modes_of ( t, out.type, out.marks.mode, out.place );
	out.type = vectors_of ( t, out.type, out.marks.vector, out.place );
	t.current = saved;
	read_leave ( t );

	return !t.stopped;

}

int32_t code::declarations_inside ( translation& t, int32_t scope ) {

	stock::list < int32_t > bindings;

	for ( int32_t walk = t.current; walk >= 0 && t.scopes [ walk ].kind == scope_kind::BINDINGS; walk = t.scopes [ walk ].parent )
		bindings.push ( walk );

	if ( bindings.empty ( ) )
		return scope;

	int32_t made = scopes_add ( t, scope_kind::BINDINGS, scope, -1, t.scopes [ t.current ].entity );

	t.scopes [ made ].used = bindings;

	return made;

}

int32_t code::declarations_parameter_scope ( translation& t, int32_t parameters_first ) {

	declarator named;
	stock::list < int32_t > types;
	bool variadic = false;

	t.at = parameters_first;
	declarations_parameters ( t, named, types, variadic );

	return declarations_show_parameters ( t, named );

}

int32_t code::declarations_show_parameters ( translation& t, const declarator& named ) {

	int32_t scope = scopes_add ( t, scope_kind::BLOCK, t.current, -1, -1 );
	int32_t first = t.pack_variables.count ( );

	for ( int32_t i = 0; i < named.parameter_types.count ( ); i++ ) {

		bool in_pack = declarations_in_pack ( named.packs, i );

		if ( named.parameter_names [ i ] < 0 && !in_pack )
			continue;

		int32_t index = t.variables.count ( );
		variable& made = t.variables.emplace ( );

		made.name = named.parameter_names [ i ];
		made.type = named.parameter_types [ i ];
		made.storage = storage_kind::GLOBAL;

		if ( in_pack ) {

			t.pack_variables.push ( index );

			continue;

		}

		int32_t declared = scopes_declare ( t, scope, named.parameter_names [ i ], symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = index;
		t.symbols [ declared ].type = named.parameter_types [ i ];

	}

	declarations_show_packs ( t, scope, named.packs, first );

	return scope;

}

bool code::declarations_in_pack ( const stock::list < parameter_pack >& packs, int32_t parameter ) {

	for ( const parameter_pack& pack : packs )
		if ( pack.name >= 0 && parameter >= pack.first && parameter < pack.first + pack.count )
			return true;

	return false;

}

void code::declarations_show_packs ( translation& t, int32_t scope, const stock::list < parameter_pack >& packs, int32_t first ) {

	for ( const parameter_pack& pack : packs ) {

		if ( pack.name < 0 )
			continue;

		int32_t declared = scopes_declare ( t, scope, pack.name, symbol_kind::PARAMETER_PACK );

		t.symbols [ declared ].first = first;
		t.symbols [ declared ].count = pack.count;
		first += pack.count;

	}

}

void code::declarations_needs ( translation& t, declarator& out ) {

	if ( !read_take ( t, KEYWORD_REQUIRES ) )
		return;

	out.needs.first = t.at;
	t.at = concepts_skip_constraint ( t, t.at );
	out.needs.end = t.at;

}

bool code::declarations_label ( translation& t, declarator& out ) {

	if ( !read_is ( t, KEYWORD_ASM ) || !read_mark ( t, "(", 1 ) || read_peek ( t, 2 ).kind != token_kind::STRING )
		return false;

	stock::writer label;

	for ( t.at += 2; read_peek ( t ).kind == token_kind::STRING; t.at++ ) {

		stock::text part;

		string_value ( read_peek ( t ).letters, read_peek ( t ).size, part );
		label.add ( part );

	}

	out.label = stock::text ( label.get ( ), label.size ( ) );
	read_expect ( t, ")" );

	return true;

}

void code::declarations_after_parameters ( translation& t, declarator& out ) {

	for ( ;; ) {

		read_join ( out.marks, read_attributes ( t ) );

		if ( declarations_label ( t, out ) )
			continue;

		if ( read_take ( t, KEYWORD_CONST ) ) {

			out.object_flags |= FUNCTION_CONST;

		} else if ( read_mark ( t, "&" ) || read_mark ( t, "&&" ) ) {

			out.object_flags |= read_mark ( t, "&" ) ? FUNCTION_ON_LVALUE : FUNCTION_ON_TEMPORARY;
			t.at++;

		} else if ( read_take ( t, KEYWORD_NOEXCEPT ) ) {

			out.no_throw = !read_mark ( t, "(" );
			out.noexcept_first = out.no_throw ? -1 : t.at;

			if ( !out.no_throw )
				read_skip_balanced ( t );

		} else if ( read_is ( t, KEYWORD_THROW ) && read_mark ( t, "(", 1 ) ) {

			t.at++;
			out.no_throw = read_mark ( t, ")", 1 );
			read_skip_balanced ( t );

		} else if ( read_take ( t, KEYWORD_VOLATILE ) ) {

			out.object_flags |= FUNCTION_VOLATILE;

		} else if ( read_take ( t, KEYWORD_OVERRIDE ) ) {

			out.virtual_flags |= FUNCTION_OVERRIDE;

		} else if ( read_take ( t, KEYWORD_FINAL ) ) {

			out.virtual_flags |= FUNCTION_FINAL;

		} else if ( out.closure && read_take ( t, KEYWORD_MUTABLE ) ) {

			out.changes = true;

		} else if ( out.closure && read_take ( t, KEYWORD_STATIC ) ) {

			out.is_static = true;

		} else if ( out.closure && ( read_is ( t, KEYWORD_CONSTEXPR ) || read_is ( t, KEYWORD_CONSTEVAL ) ) ) {

			out.is_consteval = out.is_consteval || read_is ( t, KEYWORD_CONSTEVAL );
			t.at++;

		} else {

			return;

		}

	}

}

void code::declarations_suffixes ( translation& t, int32_t& type, declarator& out, int32_t depth ) {

	int64_t lengths [ 16 ];
	int32_t count = 0;
	bool function = false;
	stock::list < int32_t > parameters;
	bool variadic = false;
	uint8_t qualifiers = 0;
	int64_t asks = 0;

	for ( ;; ) {
		if ( read_mark ( t, "[" ) && !read_mark ( t, "[", 1 ) ) {

			int32_t place = t.at;

			t.at++;

			int64_t length = TYPES_LENGTH_OPEN;
			int32_t close = read_close_of ( t, place );

			if ( t.pattern && templates_dependent ( t, t.at, close ) ) {

				length = templates_length ( t, close );

			} else if ( ( t.c_year == 0 || !counted_reads ( t, length ) ) && !read_mark ( t, "]" ) ) {

				operand value;
				bool angle = t.in_angle;

				t.in_angle = false;

				if ( expressions_constant ( t, value ) ) {

					bool fits = value.number >= ( t.quiet > 0 ? 1 : 0 ) && value.number <= UNIT_MOST_OBJECT;

					if ( !fits )
						read_problem ( t, place, "an array needs a positive size" );

					length = fits ? value.number : 1;

				}

				t.in_angle = angle;

			}

			read_expect ( t, "]" );

			if ( function || count >= 16 ) {

				read_problem ( t, place, function ? "a function cannot return an array" : "too many array sizes" );

				continue;

			}

			lengths [ count++ ] = length;

			continue;

		}

		if ( read_mark ( t, "(" ) && !function && count == 0 && depth == 0 && out.name >= 0 && declarations_are_values ( t, out.scope >= 0 ) )
			break;

		if ( ( read_mark ( t, "(" ) || out.closure ) && !function && count == 0 ) {

			bool record = depth == 0 && out.parameters_first < 0;

			if ( record )
				out.parameters_first = t.at;

			declarator names;
			declarator& holder = record ? out : names;

			if ( read_mark ( t, "(" ) )
				declarations_parameters ( t, holder, parameters, variadic );

			declarations_after_parameters ( t, holder );
			qualifiers = record ? 0 : declarations_function_qualifiers ( t, holder );
			asks = record ? 0 : declarations_throws_when ( t, holder );
			function = true;

			if ( read_take_mark ( t, "->" ) ) {

				int32_t around = t.current;

				int32_t said = t.said_this;
				int32_t owner = record && !out.closure ? scopes_record_of ( t, out.scope >= 0 ? out.scope : t.current ) : -1;

				if ( owner >= 0 )
					t.said_this = types_pointer ( t.types, types_qualified ( t.types, t.records [ owner ].type, scopes_object_qualifiers ( out.object_flags ) & ( TYPES_CONST | TYPES_VOLATILE ) ) );

				t.current = declarations_show_parameters ( t, holder );

				int32_t trailing = declarations_type_id ( t );

				t.current = around;
				t.said_this = said;

				if ( types_kind ( t.types, type ) != type_kind::AUTO )
					read_problem ( t, t.at, "a trailing return type needs auto in front" );
				else if ( trailing != 0 )
					type = trailing;

			}

			declarations_needs ( t, holder );

			continue;

		}

		break;

	}

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		if ( lengths [ i ] == TYPES_LENGTH_OPEN && i != 0 )
			read_problem ( t, out.place, "only the first array size may be left out" );

		declarations_check_compound ( t, type_kind::ARRAY, type, out.place );
		type = types_array ( t.types, type, lengths [ i ] );

	}

	if ( function ) {

		type_kind result = types_kind ( t.types, type );

		if ( result == type_kind::ARRAY || result == type_kind::FUNCTION )
			read_problem ( t, out.place, "a function cannot return an array or a function" );

		if ( out.vector_call && depth == 0 )
			qualifiers |= TYPES_VECTOR_CALL;

		type = types_function ( t.types, type, parameters.data ( ), parameters.count ( ), variadic, qualifiers );

		if ( asks != 0 )
			type = types_function_asking ( t.types, type, asks );

	}

}

int32_t code::declarations_parameter_type ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return types_pointer ( t.types, one.base );

	if ( one.kind == type_kind::FUNCTION )
		return types_pointer ( t.types, type );

	if ( one.kind != type_kind::REFERENCE && one.kind != type_kind::RVALUE )
		return types_unqualified ( t.types, type );

	return type;

}

int32_t code::declarations_pack_dots ( const translation& t, int32_t from, int32_t end ) {

	int32_t depth = 0;
	int32_t angles = 0;

	for ( int32_t i = from; i < end; i++ ) {

		const piece& one = t.tokens [ i ];

		if ( piece_mark ( one, "(" ) || piece_mark ( one, "[" ) || piece_mark ( one, "{" ) )
			depth++;
		else if ( piece_mark ( one, ")" ) || piece_mark ( one, "]" ) || piece_mark ( one, "}" ) )
			depth--;
		else if ( piece_mark ( one, "<" ) && t.tokens [ i - 1 ].kind == token_kind::NAME )
			angles++;
		else if ( piece_mark ( one, ">" ) || piece_mark ( one, ">>" ) )
			angles -= piece_mark ( one, ">" ) ? 1 : 2;
		else if ( piece_mark ( one, "=" ) && depth == 0 )
			return -1;
		else if ( piece_mark ( one, "..." ) && !templates_indexed ( t, i ) && angles == 0 && ( depth == 0 || ( piece_mark ( t.tokens [ i - 2 ], "(" ) && ( piece_mark ( t.tokens [ i - 1 ], "&" ) || piece_mark ( t.tokens [ i - 1 ], "&&" ) || piece_mark ( t.tokens [ i - 1 ], "*" ) ) ) ) )
			return i;

	}

	return -1;

}

int32_t code::declarations_take_parameter ( translation& t, int32_t type, declarator& out ) {

	const type_entry one = types_at ( t.types, type );
	int32_t taken = declarations_parameter_type ( t, type );
	int32_t held = types_qualified ( t.types, taken, one.kind == type_kind::ARRAY || one.kind == type_kind::FUNCTION ? 0 : one.qualifiers );

	out.parameter_types.push ( held );
	out.spelled_types.push ( one.kind == type_kind::ARRAY ? types_array ( t.types, one.base, one.length <= TYPES_LENGTH_COUNTED ? one.length : TYPES_LENGTH_OPEN ) : held );

	return taken;

}

bool code::declarations_pack_parameter ( translation& t, declarator& out, stock::list < int32_t >& types ) {

	int32_t place = t.at;
	int32_t end = read_element_end ( t, place, true );
	int32_t dots = declarations_pack_dots ( t, place, end );
	pack_expansion packs;

	if ( dots >= 0 && end - 1 > dots && piece_mark ( t.tokens [ end - 1 ], "..." ) )
		end--;

	if ( dots < 0 || !templates_expansion ( t, place, end, dots, packs ) || packs.placeholder )
		return false;

	parameter_pack& added = out.packs.emplace ( );

	added.first = types.count ( );
	added.count = packs.length;
	added.name = end > place && t.tokens [ end - 1 ].kind == token_kind::NAME && t.tokens [ end - 1 ].name >= KEYWORD_FINAL ? t.tokens [ end - 1 ].name : -1;

	for ( int32_t k = 0; k < packs.length; k++ ) {

		specifiers element_given;
		declarator element;

		templates_element_begin ( t, packs, k );
		t.at = place;

		bool fine = declarations_specifiers ( t, element_given ) && element_given.type != 0 && declarations_declarator ( t, element_given.type, element, true );

		templates_element_end ( t, packs );

		if ( !fine ) {

			read_problem ( t, place, "this parameter pack does not expand to parameter types" );
			t.at = end;

			return true;

		}

		types.push ( declarations_take_parameter ( t, element.type, out ) );
		out.parameter_names.push ( -1 );
		out.defaults_first.push ( -1 );
		out.defaults_end.push ( -1 );

	}

	t.at = end;

	return true;

}

void code::declarations_parameters ( translation& t, declarator& out, stock::list < int32_t >& types, bool& variadic ) {

	t.at++;

	if ( read_take_mark ( t, ")" ) ) {

		variadic = t.c_year > 0 && t.c_year < 2023;

		return;

	}

	if ( c_named_parameters ( t, out, types ) )
		return;

	if ( read_is ( t, KEYWORD_VOID ) && read_mark ( t, ")", 1 ) ) {

		t.at += 2;

		return;

	}

	for ( ;; ) {

		if ( !read_step ( t ) )
			return;

		if ( read_take_mark ( t, "..." ) ) {

			variadic = true;
			read_expect ( t, ")" );

			return;

		}

		specifiers given;
		int32_t place = t.at;

		if ( types.empty ( ) && read_take ( t, KEYWORD_THIS ) )
			out.object_flags |= FUNCTION_SELF;

		if ( declarations_pack_parameter ( t, out, types ) ) {

			if ( read_failed ( t ) )
				return;

			if ( read_take_mark ( t, "," ) || read_mark ( t, "..." ) )
				continue;

			read_expect ( t, ")" );

			return;

		}

		if ( !declarations_specifiers ( t, given ) || given.type == 0 ) {

			read_problem ( t, place, "expected a parameter type" );
			t.at = read_close_of ( t, out.parameters_first >= 0 ? out.parameters_first : t.at ) + 1;

			return;

		}

		declarator named;

		if ( !declarations_declarator ( t, given.type, named, true ) )
			return;

		if ( named.pack_parameter )
			out.deduced_pack = types.count ( );

		if ( types.empty ( ) && named.name < 0 && !out.pack_parameter && named.type == types_builtin ( type_kind::VOID ) && read_take_mark ( t, ")" ) )
			return;

		int32_t type = declarations_take_parameter ( t, named.type, out );

		if ( types_kind ( t.types, type ) == type_kind::VOID )
			read_problem ( t, place, "a parameter cannot be void" );

		types.push ( type );
		out.parameter_names.push ( named.name );

		if ( read_take_mark ( t, "=" ) ) {

			int32_t first = t.at;
			int32_t end = read_element_end ( t, first, false );

			out.defaults_first.push ( first );
			out.defaults_end.push ( end );
			t.at = end;

		} else {

			out.defaults_first.push ( -1 );
			out.defaults_end.push ( -1 );

		}

		if ( read_take_mark ( t, "," ) || read_mark ( t, "..." ) )
			continue;

		read_expect ( t, ")" );

		return;

	}

}

int32_t code::declarations_type_id ( translation& t ) {

	specifiers given;
	declarator named;
	int32_t place = t.at;

	if ( !declarations_specifiers ( t, given ) || given.type == 0 ) {

		read_problem ( t, place, "expected a type" );

		return 0;

	}

	if ( !declarations_declarator ( t, given.type, named, true ) )
		return 0;

	if ( named.name >= 0 )
		read_problem ( t, named.place, "a type here cannot name anything" );

	return declarations_full_type ( t, named );

}

int32_t code::declarations_try_type ( translation& t ) {

	int32_t start = t.at;
	int32_t failures = t.quiet_failures;

	t.quiet++;

	int32_t type = declarations_type_id ( t );

	t.quiet--;

	if ( type != 0 && t.quiet_failures == failures )
		return type;

	t.quiet_failures = failures;
	t.at = start;

	return 0;

}

bool code::declarations_starts_parameter ( translation& t ) {

	if ( read_is ( t, KEYWORD_THIS ) ) {

		t.at++;

		bool starts = qualify_starts_type ( t );

		t.at--;

		return starts;

	}

	int32_t end = read_element_end ( t, t.at, true );
	int32_t dots = declarations_pack_dots ( t, t.at, end );
	int32_t failures = t.quiet_failures;
	pack_expansion packs;

	if ( dots <= t.at )
		return dots == t.at || qualify_starts_type ( t );

	t.quiet++;

	bool expands = templates_expansion ( t, t.at, end, dots, packs ) && !packs.symbols.empty ( );

	t.quiet--;
	t.quiet_failures = failures;

	if ( !expands )
		return qualify_starts_type ( t );

	if ( packs.length == 0 ) {

		bool values = false;

		for ( int32_t symbol : packs.symbols )
			values = values || t.symbols [ symbol ].kind == symbol_kind::PARAMETER_PACK;

		return !values;

	}

	templates_element_begin ( t, packs, 0 );

	bool starts = qualify_starts_type ( t );

	templates_element_end ( t, packs );

	return starts;

}

bool code::declarations_are_values ( translation& t, bool outside ) {

	if ( read_mark ( t, ")", 1 ) || ( read_mark ( t, "[", 1 ) && read_mark ( t, "[", 2 ) ) || ( read_is ( t, KEYWORD_VOID, 1 ) && read_mark ( t, ")", 2 ) ) )
		return false;

	if ( t.emit < 0 ) {

		if ( t.instantiating >= 0 || ( !outside && scopes_record_of ( t, t.current ) >= 0 ) )
			return false;

		int32_t start = t.at;

		t.at++;

		const piece& first = read_peek ( t );
		bool named = first.kind == token_kind::NAME && first.name >= KEYWORD_FINAL;
		int32_t found = named ? scopes_find ( t, t.current, first.name ) : -1;
		bool unknown = named && ( found < 0 || t.symbols [ found ].kind == symbol_kind::PACK );
		bool type = declarations_starts_parameter ( t );

		if ( read_is ( t, KEYWORD_DECLTYPE ) )
			t.at = read_close_of ( t, t.at + 1 );

		type = type && !read_mark ( t, "(", 1 ) && !read_mark ( t, "{", 1 );
		t.at = start;

		if ( unknown || type )
			return false;

	}

	return !declarations_are_parameters ( t );

}

bool code::declarations_are_parameters ( translation& t ) {

	int32_t start = t.at;
	int32_t close = read_close_of ( t, start );
	int32_t failures = t.quiet_failures;
	stock::list < int32_t > types;
	declarator names;
	bool variadic = false;

	t.at++;

	bool fine = declarations_starts_parameter ( t );

	if ( fine ) {

		t.at = start;
		t.quiet++;
		declarations_parameters ( t, names, types, variadic );
		t.quiet--;
		fine = t.quiet_failures == failures && t.at == close + 1;
		t.quiet_failures = failures;

	}

	t.at = start;

	return fine;

}