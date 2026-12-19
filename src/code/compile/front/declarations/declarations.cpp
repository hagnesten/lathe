#include "code/compile/front/declarations/declarations.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/expressions/expressions.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/mangle/mangle.h"

void code::declarations_unit ( translation& t ) {

	while ( !read_end ( t ) ) {

		int32_t before = t.at;

		declarations_one ( t, false );

		if ( t.at == before )
			t.at++;

	}

}

void code::declarations_one ( translation& t, bool member ) {

	if ( !read_step ( t ) || !read_enter ( t ) ) {

		read_leave ( t );

		return;

	}

	if ( read_take_mark ( t, ";" ) ) {

		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_NAMESPACE ) || ( read_is ( t, KEYWORD_INLINE ) && read_is ( t, KEYWORD_NAMESPACE, 1 ) ) ) {

		declarations_namespace ( t );
		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_TEMPLATE ) ) {

		templates_declaration ( t );
		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_USING ) ) {

		declarations_using ( t );
		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_STATIC_ASSERT ) ) {

		declarations_static_assert ( t );
		read_leave ( t );

		return;

	}

	if ( read_is ( t, KEYWORD_EXTERN ) && read_peek ( t, 1 ).kind == token_kind::STRING ) {

		declarations_linkage ( t );
		read_leave ( t );

		return;

	}

	if ( member && ( read_is ( t, KEYWORD_PUBLIC ) || read_is ( t, KEYWORD_PRIVATE ) || read_is ( t, KEYWORD_PROTECTED ) ) && read_mark ( t, ":", 1 ) ) {

		int32_t holder = scopes_record_of ( t, t.current );

		if ( holder >= 0 )
			t.records [ holder ].access = read_is ( t, KEYWORD_PUBLIC ) ? ENTITIES_PUBLIC : read_is ( t, KEYWORD_PROTECTED ) ? ENTITIES_PROTECTED : ENTITIES_PRIVATE;

		t.at += 2;
		read_leave ( t );

		return;

	}

	int32_t record_index = member ? scopes_record_of ( t, t.current ) : -1;

	if ( member && record_index >= 0 && t.instantiating < 0 ) {

		int32_t name = t.records [ record_index ].name;
		int32_t start = t.at;

		while ( read_is ( t, KEYWORD_EXPLICIT ) || read_is ( t, KEYWORD_CONSTEXPR ) || read_is ( t, KEYWORD_CONSTEVAL ) || read_is ( t, KEYWORD_INLINE ) || read_is ( t, KEYWORD_VIRTUAL ) )
			t.at++;

		bool destructor = read_mark ( t, "~" ) && read_is ( t, name, 1 ) && read_mark ( t, "(", 2 );
		bool constructor = read_is ( t, name ) && read_mark ( t, "(", 1 );

		if ( constructor || destructor ) {

			declarations_special ( t, record_index, -1, destructor, start );
			read_leave ( t );

			return;

		}

		if ( declarations_is_conversion ( t, t.at ) ) {

			declarations_conversion ( t, record_index, -1, start );
			read_leave ( t );

			return;

		}

		t.at = start;

	}

	if ( !member && t.instantiating < 0 ) {

		bool destructor = false;
		int32_t name_at = -1;
		int32_t start = t.at;

		while ( read_is ( t, KEYWORD_CONSTEXPR ) || read_is ( t, KEYWORD_INLINE ) )
			t.at++;

		int32_t owner = declarations_special_owner ( t, destructor, name_at );

		if ( owner >= 0 ) {

			t.at = name_at;

			if ( declarations_is_conversion ( t, name_at ) )
				declarations_conversion ( t, owner, t.records [ owner ].members, start );
			else
				declarations_special ( t, owner, t.records [ owner ].members, destructor, start );

			read_leave ( t );

			return;

		}

		t.at = start;

	}

	specifiers given;
	int32_t start = t.at;

	if ( !declarations_specifiers ( t, given ) ) {

		read_skip_statement ( t );
		read_leave ( t );

		return;

	}

	if ( given.type == 0 ) {

		const piece& here = read_peek ( t );
		stock::writer message;

		if ( here.kind == token_kind::NAME && here.name >= KEYWORD_FINAL ) {

			message.add ( "unknown type name " ).add ( here.letters, here.size );
			read_problem ( t, t.at, message );

		} else {

			read_problem ( t, t.at == start ? t.at : start, "expected a declaration" );

		}

		read_skip_statement ( t );
		read_leave ( t );

		return;

	}

	if ( read_take_mark ( t, ";" ) ) {

		read_leave ( t );

		return;

	}

	for ( ;; ) {

		declarator named;

		if ( !declarations_declarator ( t, given.type, named, false ) || read_failed ( t ) ) {

			read_skip_statement ( t );
			read_leave ( t );

			return;

		}

		if ( named.name < 0 ) {

			read_problem ( t, named.place, "this declaration needs a name" );
			read_skip_statement ( t );
			read_leave ( t );

			return;

		}

		if ( given.is_typedef ) {

			int32_t made = scopes_declare ( t, t.current, named.name, symbol_kind::TYPE );

			t.symbols [ made ].type = named.type;

		} else if ( types_kind ( t.types, named.type ) == type_kind::FUNCTION ) {

			declarations_function ( t, given, named, record_index );

			if ( named.has_body ) {

				read_leave ( t );

				return;

			}

		} else if ( member && record_index >= 0 ) {

			declarations_field ( t, given, named, record_index );

		} else {

			declarations_global ( t, given, named );

		}

		if ( read_take_mark ( t, "," ) )
			continue;

		if ( !read_expect ( t, ";" ) )
			read_skip_statement ( t );

		read_leave ( t );

		return;

	}

}

bool code::declarations_specifiers ( translation& t, specifiers& out ) {

	int32_t shorts = 0;
	int32_t longs = 0;
	bool is_signed = false;
	bool is_unsigned = false;
	bool saw_int = false;
	keyword base = KEYWORD_COUNT;
	bool named = false;

	out.place = t.at;

	if ( t.extern_c > 0 )
		out.is_extern_c = true;

	for ( ;; ) {

		if ( !read_step ( t ) )
			return false;

		out.attributes |= read_attributes ( t );

		const piece& one = read_peek ( t );

		if ( one.kind != token_kind::NAME )
			break;

		bool any = named || base != KEYWORD_COUNT || shorts > 0 || longs > 0 || is_signed || is_unsigned || saw_int;
		int32_t word = one.name;

		if ( word == KEYWORD_CONST ) { out.qualifiers |= TYPES_CONST; t.at++; continue; }
		if ( word == KEYWORD_VOLATILE ) { out.qualifiers |= TYPES_VOLATILE; t.at++; continue; }
		if ( word == KEYWORD_TYPEDEF ) { out.is_typedef = true; t.at++; continue; }
		if ( word == KEYWORD_INLINE ) { out.is_inline = true; t.at++; continue; }
		if ( word == KEYWORD_CONSTEXPR || word == KEYWORD_CONSTEVAL ) { out.is_constexpr = true; out.is_inline = true; t.at++; continue; }
		if ( word == KEYWORD_CONSTINIT || word == KEYWORD_REGISTER || word == KEYWORD_EXPLICIT || word == KEYWORD_MUTABLE ) { t.at++; continue; }
		if ( word == KEYWORD_STATIC ) { out.is_static = true; t.at++; continue; }
		if ( word == KEYWORD_FRIEND ) { out.is_friend = true; t.at++; continue; }

		if ( word == KEYWORD_EXTERN ) {

			out.is_extern = true;
			t.at++;

			if ( read_peek ( t ).kind == token_kind::STRING ) {

				out.is_extern_c = true;
				t.at++;

			}

			continue;

		}

		if ( word == KEYWORD_VIRTUAL ) {

			out.is_virtual = true;
			t.at++;

			continue;

		}

		if ( word == KEYWORD_THREAD_LOCAL ) {

			out.is_thread_local = true;
			t.at++;

			continue;

		}

		if ( word == KEYWORD_SHORT ) { shorts++; t.at++; continue; }
		if ( word == KEYWORD_LONG ) { longs++; t.at++; continue; }
		if ( word == KEYWORD_INT64 ) { longs += 2; t.at++; continue; }
		if ( word == KEYWORD_SIGNED ) { is_signed = true; t.at++; continue; }
		if ( word == KEYWORD_UNSIGNED ) { is_unsigned = true; t.at++; continue; }
		if ( word == KEYWORD_INT ) { saw_int = true; t.at++; continue; }

		if ( word == KEYWORD_VOID || word == KEYWORD_BOOL || word == KEYWORD_CHAR || word == KEYWORD_WCHAR_T || word == KEYWORD_CHAR8_T || word == KEYWORD_CHAR16_T || word == KEYWORD_CHAR32_T || word == KEYWORD_FLOAT || word == KEYWORD_DOUBLE || word == KEYWORD_AUTO ) {

			if ( base != KEYWORD_COUNT || named ) {

				read_problem ( t, t.at, "two types in one declaration" );

				return false;

			}

			base = static_cast < keyword > ( word );
			t.at++;

			continue;

		}

		if ( word == KEYWORD_STRUCT || word == KEYWORD_CLASS || word == KEYWORD_UNION ) {

			if ( any ) {

				read_problem ( t, t.at, "two types in one declaration" );

				return false;

			}

			out.type = declarations_record ( t, out );

			if ( out.type == 0 )
				return false;

			named = true;

			continue;

		}

		if ( word == KEYWORD_ENUM ) {

			if ( any ) {

				read_problem ( t, t.at, "two types in one declaration" );

				return false;

			}

			out.type = declarations_enum ( t, out );

			if ( out.type == 0 )
				return false;

			named = true;

			continue;

		}

		if ( word == KEYWORD_TYPENAME ) {

			t.at++;

			int32_t type = 0;

			if ( !qualify_type ( t, type ) ) {

				read_problem ( t, t.at, "expected a type after typename" );

				return false;

			}

			out.type = type;
			named = true;

			continue;

		}

		if ( word == KEYWORD_DECLTYPE ) {

			int32_t place = t.at;

			t.at++;

			if ( !read_expect ( t, "(" ) )
				return false;

			operand value;
			bool discard = t.discard;
			bool angle = t.in_angle;

			t.discard = true;
			t.in_angle = false;
			value = expressions_parse ( t );
			t.discard = discard;
			t.in_angle = angle;

			if ( !read_expect ( t, ")" ) )
				return false;

			if ( value.kind == operand_kind::NONE && value.type == 0 ) {

				read_problem ( t, place, "decltype needs an expression with a type" );

				return false;

			}

			out.type = value.type;
			named = true;

			continue;

		}

		if ( any )
			break;

		if ( word >= KEYWORD_FINAL ) {

			int32_t type = 0;

			if ( qualify_type ( t, type ) ) {

				out.type = type;
				named = true;

				continue;

			}

		}

		break;

	}

	if ( !named && read_mark ( t, "::" ) && base == KEYWORD_COUNT && shorts + longs == 0 && !is_signed && !is_unsigned && !saw_int ) {

		int32_t type = 0;

		if ( qualify_type ( t, type ) ) {

			out.type = type;
			named = true;

		}

	}

	if ( !named ) {

		type_kind kind = type_kind::NONE;

		switch ( base ) {

			case KEYWORD_VOID: kind = type_kind::VOID; break;
			case KEYWORD_BOOL: kind = type_kind::BOOL; break;
			case KEYWORD_CHAR: kind = is_unsigned ? type_kind::UCHAR : is_signed ? type_kind::SCHAR : type_kind::CHAR; break;
			case KEYWORD_WCHAR_T: kind = type_kind::WCHAR; break;
			case KEYWORD_CHAR8_T: kind = type_kind::CHAR8; break;
			case KEYWORD_CHAR16_T: kind = type_kind::CHAR16; break;
			case KEYWORD_CHAR32_T: kind = type_kind::CHAR32; break;
			case KEYWORD_FLOAT: kind = type_kind::FLOAT; break;
			case KEYWORD_DOUBLE: kind = longs > 0 ? type_kind::LDOUBLE : type_kind::DOUBLE; break;
			case KEYWORD_AUTO: kind = type_kind::AUTO; break;

			default:

				if ( shorts > 0 )
					kind = is_unsigned ? type_kind::USHORT : type_kind::SHORT;
				else if ( longs >= 2 )
					kind = is_unsigned ? type_kind::ULLONG : type_kind::LLONG;
				else if ( longs == 1 )
					kind = is_unsigned ? type_kind::ULONG : type_kind::LONG;
				else if ( saw_int || is_signed || is_unsigned )
					kind = is_unsigned ? type_kind::UINT : type_kind::INT;

				break;

		}

		if ( kind == type_kind::AUTO ) {

			type_entry shape;

			shape.kind = type_kind::AUTO;
			out.type = types_intern ( t.types, shape, nullptr, nullptr );

		} else if ( kind != type_kind::NONE ) {

			out.type = types_builtin ( kind );

		}

	}

	if ( out.type != 0 )
		out.type = types_qualified ( t.types, out.type, out.qualifiers );

	return true;

}

bool code::declarations_declarator ( translation& t, int32_t base, declarator& out, bool abstract ) {

	int32_t type = base;

	out.place = t.at;

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return false;

	}

	for ( ;; ) {

		read_attributes ( t );

		if ( read_take_mark ( t, "*" ) ) {

			uint8_t qualifiers = 0;

			for ( ;; ) {

				if ( read_take ( t, KEYWORD_CONST ) )
					qualifiers |= TYPES_CONST;
				else if ( read_take ( t, KEYWORD_VOLATILE ) )
					qualifiers |= TYPES_VOLATILE;
				else if ( !read_take ( t, KEYWORD_RESTRICT ) )
					break;

			}

			type = types_qualified ( t.types, types_pointer ( t.types, type ), qualifiers );

			continue;

		}

		if ( read_take_mark ( t, "&" ) ) {

			type = types_reference ( t.types, type );

			continue;

		}

		if ( read_take_mark ( t, "&&" ) ) {

			type = types_rvalue ( t.types, type );

			continue;

		}

		break;

	}

	if ( read_mark ( t, "(" ) && ( read_mark ( t, "*", 1 ) || read_mark ( t, "&", 1 ) || read_mark ( t, "&&", 1 ) || read_is ( t, KEYWORD_CDECL, 1 ) || read_is ( t, KEYWORD_STDCALL, 1 ) ) ) {

		int32_t open = t.at;
		int32_t close = read_close_of ( t, open );

		t.at = close + 1;
		declarations_suffixes ( t, type, out, 1 );

		int32_t after = t.at;

		t.at = open + 1;
		read_attributes ( t );

		bool fine = declarations_declarator ( t, type, out, abstract );

		if ( fine && t.at != close )
			read_problem ( t, t.at, "expected ) in this declarator" );

		t.at = after;
		read_leave ( t );

		return fine;

	}

	if ( read_take_mark ( t, "..." ) )
		out.pack_parameter = true;

	const piece& here = read_peek ( t );
	bool has_name = ( here.kind == token_kind::NAME && here.name >= KEYWORD_FINAL ) || read_is ( t, KEYWORD_OPERATOR ) || ( read_mark ( t, "::" ) && !abstract ) || ( read_mark ( t, "~" ) && read_peek ( t, 1 ).kind == token_kind::NAME && !abstract );

	if ( has_name ) {

		resolved named;
		int32_t place = t.at;

		if ( read_peek ( t ).kind == token_kind::NAME && !read_mark ( t, "::", 1 ) && !read_mark ( t, "<", 1 ) && !read_is ( t, KEYWORD_OPERATOR ) ) {

			out.name = read_peek ( t ).name;
			out.place = place;
			t.at++;

		} else {

			if ( !qualify_parse ( t, named, false ) ) {

				read_leave ( t );

				return false;

			}

			out.name = named.name;
			out.place = named.place;
			out.scope = named.qualified ? named.scope : -1;

			if ( named.kind == symbol_kind::TEMPLATE && named.has_arguments ) {

				out.template_index = t.symbols [ named.symbol ].entity;
				out.has_arguments = true;
				out.arguments = stock::move ( named.arguments );

			}

		}

	} else if ( !abstract && !t.pattern ) {

		read_problem ( t, t.at, "expected a name in this declaration" );
		read_leave ( t );

		return false;

	}

	int32_t saved = t.current;

	if ( out.scope >= 0 )
		t.current = out.scope;

	out.type = type;
	declarations_suffixes ( t, out.type, out, 0 );
	t.current = saved;
	read_leave ( t );

	return !t.stopped;

}

void code::declarations_suffixes ( translation& t, int32_t& type, declarator& out, int32_t depth ) {

	int64_t lengths [ 16 ];
	int32_t count = 0;
	bool function = false;
	stock::list < int32_t > parameters;
	bool variadic = false;

	for ( ;; ) {

		if ( read_mark ( t, "[" ) && !read_mark ( t, "[", 1 ) ) {

			int32_t place = t.at;

			t.at++;

			int64_t length = -1;

			if ( !read_mark ( t, "]" ) ) {

				operand value;
				bool angle = t.in_angle;

				t.in_angle = false;

				if ( expressions_constant ( t, value ) ) {

					if ( value.number <= 0 || value.number > UNIT_MOST_OBJECT )
						read_problem ( t, place, "an array needs a positive size" );

					length = value.number > 0 && value.number <= UNIT_MOST_OBJECT ? value.number : 1;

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

		if ( read_mark ( t, "(" ) && !function && count == 0 && depth == 0 && t.emit >= 0 && out.name >= 0 && !read_mark ( t, ")", 1 ) && !( read_is ( t, KEYWORD_VOID, 1 ) && read_mark ( t, ")", 2 ) ) ) {

			int32_t start = t.at;

			t.at++;

			bool parameters = qualify_starts_type ( t ) || read_mark ( t, "..." );

			t.at = start;

			if ( !parameters )
				break;

		}

		if ( read_mark ( t, "(" ) && !function && count == 0 ) {

			bool record = depth == 0 && out.parameters_first < 0;

			if ( record )
				out.parameters_first = t.at;

			declarator names;

			declarations_parameters ( t, record ? out : names, parameters, variadic );
			function = true;

			for ( ;; ) {

				read_attributes ( t );

				if ( read_take ( t, KEYWORD_CONST ) ) {

					if ( record )
						out.member_const = true;

					continue;

				}

				if ( read_take ( t, KEYWORD_VOLATILE ) || read_take_mark ( t, "&" ) || read_take_mark ( t, "&&" ) || read_take ( t, KEYWORD_OVERRIDE ) || read_take ( t, KEYWORD_FINAL ) )
					continue;

				if ( read_take ( t, KEYWORD_NOEXCEPT ) ) {

					bool no_throw = !( read_mark ( t, "(" ) && read_is ( t, KEYWORD_FALSE, 1 ) && read_mark ( t, ")", 2 ) );

					if ( read_mark ( t, "(" ) )
						read_skip_balanced ( t );

					if ( record )
						out.no_throw = no_throw;

					continue;

				}

				if ( read_is ( t, KEYWORD_THROW ) && read_mark ( t, "(", 1 ) ) {

					t.at++;

					if ( record )
						out.no_throw = read_mark ( t, ")", 1 );

					read_skip_balanced ( t );

					continue;

				}

				break;

			}

			if ( read_take_mark ( t, "->" ) ) {

				int32_t trailing = declarations_type_id ( t );

				if ( types_kind ( t.types, type ) != type_kind::AUTO )
					read_problem ( t, t.at, "a trailing return type needs auto in front" );
				else if ( trailing != 0 )
					type = trailing;

			}

			if ( read_take ( t, KEYWORD_REQUIRES ) ) {

				int32_t first = t.at;

				t.at = concepts_skip_constraint ( t, t.at );

				if ( record ) {

					out.requires_first = first;
					out.requires_end = t.at;

				}

			}

			continue;

		}

		break;

	}

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		if ( lengths [ i ] < 0 && i != 0 )
			read_problem ( t, out.place, "only the first array size may be left out" );

		type = types_array ( t.types, type, lengths [ i ] );

	}

	if ( function ) {

		type_kind result = types_kind ( t.types, type );

		if ( result == type_kind::ARRAY || result == type_kind::FUNCTION )
			read_problem ( t, out.place, "a function cannot return an array or a function" );

		type = types_function ( t.types, type, parameters.data ( ), parameters.count ( ), variadic );

	}

}

int32_t code::declarations_parameter_type ( translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return types_pointer ( t.types, one.base );

	if ( one.kind == type_kind::FUNCTION )
		return types_pointer ( t.types, type );

	if ( one.kind != type_kind::REFERENCE && one.kind != type_kind::RVALUE )
		return types_unqualified ( t.types, type );

	return type;

}

bool code::declarations_pack_parameter ( translation& t, declarator& out, stock::list < int32_t >& types ) {

	int32_t place = t.at;
	int32_t end = read_element_end ( t, place, true );
	bool dots = false;

	for ( int32_t i = place; i < end && !dots; i++ ) {

		if ( piece_mark ( t.tokens [ i ], "=" ) )
			break;

		dots = piece_mark ( t.tokens [ i ], "..." );

	}

	int32_t pack = -1;
	int32_t length = 0;

	if ( !dots || !templates_expansion ( t, place, end + 1, pack, length ) )
		return false;

	out.pack_first = types.count ( );
	out.pack_count = length;
	out.pack_name = end > place && t.tokens [ end - 1 ].kind == token_kind::NAME && t.tokens [ end - 1 ].name >= KEYWORD_FINAL ? t.tokens [ end - 1 ].name : -1;

	for ( int32_t k = 0; k < length; k++ ) {

		specifiers element_given;
		declarator element;
		pack_index index;

		index.symbol = pack;
		index.index = k;
		t.packs.push ( index );
		t.at = place;

		bool fine = declarations_specifiers ( t, element_given ) && element_given.type != 0 && declarations_declarator ( t, element_given.type, element, true );

		t.packs.pop ( );

		if ( !fine ) {

			read_problem ( t, place, "this parameter pack does not expand to parameter types" );
			t.at = end;

			return true;

		}

		types.push ( declarations_parameter_type ( t, element.type ) );
		out.parameter_names.push ( -1 );
		out.defaults_first.push ( -1 );
		out.defaults_end.push ( -1 );

	}

	t.at = end;

	return true;

}

void code::declarations_parameters ( translation& t, declarator& out, stock::list < int32_t >& types, bool& variadic ) {

	t.at++;

	if ( read_take_mark ( t, ")" ) )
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

		if ( !t.pattern && out.pack_first < 0 && declarations_pack_parameter ( t, out, types ) ) {

			if ( read_failed ( t ) )
				return;

			if ( read_take_mark ( t, "," ) )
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

		if ( named.pack_parameter && out.pack_first < 0 ) {

			out.pack_first = types.count ( );
			out.pack_count = 1;
			out.pack_name = named.name;

		}

		int32_t type = named.type;
		const type_entry& one = types_at ( t.types, type );

		if ( one.kind == type_kind::ARRAY )
			type = types_pointer ( t.types, one.base );
		else if ( one.kind == type_kind::FUNCTION )
			type = types_pointer ( t.types, type );
		else if ( one.kind != type_kind::REFERENCE && one.kind != type_kind::RVALUE )
			type = types_unqualified ( t.types, type );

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

		if ( read_take_mark ( t, "," ) )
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

	return named.type;

}

bool code::declarations_starts_type ( translation& t ) {

	return qualify_starts_type ( t );

}

int32_t code::declarations_record ( translation& t, specifiers& given ) {

	bool is_union = read_is ( t, KEYWORD_UNION );
	bool is_class = read_is ( t, KEYWORD_CLASS );
	int32_t place = t.at;

	t.at++;
	read_attributes ( t );

	int32_t name = -1;

	if ( read_peek ( t ).kind == token_kind::NAME && read_peek ( t ).name >= KEYWORD_FINAL ) {

		name = read_peek ( t ).name;
		place = t.at;
		t.at++;

		if ( read_mark ( t, "::" ) ) {

			read_problem ( t, place, "a qualified class name here is not supported yet" );

			return 0;

		}

	}

	read_attributes ( t );

	bool defining = read_mark ( t, "{" ) || read_mark ( t, ":" );

	if ( !defining ) {

		if ( name < 0 ) {

			read_problem ( t, place, "expected a class name or a body" );

			return 0;

		}

		int32_t found = scopes_find ( t, t.current, name );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_kind ( t.types, t.symbols [ found ].type ) == type_kind::RECORD )
			return t.symbols [ found ].type;

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TEMPLATE ) {

			read_problem ( t, place, "a class template needs its arguments here" );

			return 0;

		}

	}

	int32_t index = -1;

	if ( name >= 0 ) {

		int32_t found = scopes_find_here ( t, t.current, name );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_kind ( t.types, t.symbols [ found ].type ) == type_kind::RECORD ) {

			index = types_at ( t.types, t.symbols [ found ].type ).entity;

			if ( defining && ( t.records [ index ].complete || t.records [ index ].defining ) ) {

				read_problem ( t, place, "this class is defined twice" );

				return 0;

			}

		}

	}

	if ( index < 0 ) {

		index = t.records.count ( );

		record& made = t.records.emplace ( );

		made.name = name;
		made.scope = t.current;
		made.is_union = is_union;
		made.is_class = is_class;
		made.place = place;
		made.type = types_record ( t.types, index );

		int32_t members = scopes_add ( t, scope_kind::RECORD, t.current, name, index );

		t.records [ index ].members = members;

		if ( name >= 0 ) {

			int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::TYPE );
			int32_t injected = scopes_declare ( t, members, name, symbol_kind::TYPE );

			t.symbols [ declared ].type = t.records [ index ].type;
			t.symbols [ injected ].type = t.records [ index ].type;

		}

	}

	if ( !defining )
		return t.records [ index ].type;

	if ( read_take_mark ( t, ":" ) && !declarations_bases ( t, index ) )
		return 0;

	given.defined_type = true;
	declarations_record_body ( t, index );

	return t.records [ index ].type;

}

bool code::declarations_bases ( translation& t, int32_t record_index ) {

	for ( ;; ) {

		bool is_virtual = false;
		uint8_t access = t.records [ record_index ].is_class ? ENTITIES_PRIVATE : ENTITIES_PUBLIC;

		while ( read_is ( t, KEYWORD_PUBLIC ) || read_is ( t, KEYWORD_PROTECTED ) || read_is ( t, KEYWORD_PRIVATE ) || read_is ( t, KEYWORD_VIRTUAL ) ) {

			is_virtual = is_virtual || read_is ( t, KEYWORD_VIRTUAL );

			if ( !read_is ( t, KEYWORD_VIRTUAL ) )
				access = read_is ( t, KEYWORD_PUBLIC ) ? ENTITIES_PUBLIC : read_is ( t, KEYWORD_PROTECTED ) ? ENTITIES_PROTECTED : ENTITIES_PRIVATE;

			t.at++;

		}

		int32_t type = 0;
		int32_t named = t.at;

		if ( !qualify_type ( t, type ) || type == 0 ) {

			read_problem ( t, named, "expected the name of a base class" );

			return false;

		}

		if ( !types_is_record ( t.types, type ) || !scopes_complete ( t, type, named ) ) {

			if ( !types_is_record ( t.types, type ) )
				read_problem ( t, named, "a base must be a class" );

			return false;

		}

		int32_t base = types_at ( t.types, types_unqualified ( t.types, type ) ).entity;

		if ( base == record_index || t.records [ record_index ].bases.has ( base ) ) {

			read_problem ( t, named, "a class cannot be its own base or name the same base twice" );

			return false;

		}

		t.records [ record_index ].bases.push ( base );
		t.records [ record_index ].base_offsets.push ( 0 );
		t.records [ record_index ].base_virtual.push ( is_virtual ? 1 : 0 );
		t.records [ record_index ].base_access.push ( access );
		t.scopes [ t.records [ record_index ].members ].used.push ( t.records [ base ].members );
		read_take_mark ( t, "..." );

		if ( !read_take_mark ( t, "," ) )
			return true;

	}

}

void code::declarations_record_body ( translation& t, int32_t record_index ) {

	int32_t saved = t.current;

	t.records [ record_index ].defining = true;
	t.records [ record_index ].access = t.records [ record_index ].is_class ? ENTITIES_PRIVATE : ENTITIES_PUBLIC;
	t.current = t.records [ record_index ].members;

	if ( !read_expect ( t, "{" ) ) {

		t.current = saved;

		return;

	}

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		int32_t before = t.at;

		declarations_member ( t, record_index );

		if ( t.at == before )
			t.at++;

	}

	read_expect ( t, "}" );
	scopes_layout ( t, record_index );
	t.current = saved;

}

void code::declarations_member ( translation& t, int32_t record_index ) {

	declarations_one ( t, true );

}

int32_t code::declarations_special_owner ( translation& t, bool& destructor, int32_t& name_at ) {

	int32_t at = t.at;
	int32_t scope = t.current;
	int32_t record_index = -1;
	bool first = true;

	destructor = false;
	name_at = -1;

	if ( at < t.token_count && piece_mark ( t.tokens [ at ], "::" ) ) {

		scope = ENTITIES_GLOBAL_SCOPE;
		first = false;
		at++;

	}

	for ( int32_t step = 0; step < 64 && at + 2 < t.token_count; step++ ) {

		const piece& one = t.tokens [ at ];

		if ( one.kind != token_kind::NAME || one.name < KEYWORD_FINAL )
			return -1;

		if ( record_index >= 0 && one.name == t.records [ record_index ].name && piece_mark ( t.tokens [ at + 1 ], "(" ) ) {

			name_at = at;

			return record_index;

		}

		int32_t found = first ? scopes_find ( t, scope, one.name ) : scopes_find_here ( t, scope, one.name );

		first = false;

		if ( found < 0 || !piece_mark ( t.tokens [ at + 1 ], "::" ) )
			return -1;

		at += 2;

		const symbol& named = t.symbols [ found ];

		if ( named.kind == symbol_kind::NAMESPACE ) {

			scope = named.entity;
			record_index = -1;

			continue;

		}

		if ( named.kind != symbol_kind::TYPE || !types_is_record ( t.types, named.type ) )
			return -1;

		record_index = types_at ( t.types, types_unqualified ( t.types, named.type ) ).entity;
		scope = t.records [ record_index ].members;

		if ( declarations_is_conversion ( t, at ) ) {

			name_at = at;

			return record_index;

		}

		if ( at + 2 < t.token_count && piece_mark ( t.tokens [ at ], "~" ) && t.tokens [ at + 1 ].kind == token_kind::NAME && t.tokens [ at + 1 ].name == t.records [ record_index ].name && piece_mark ( t.tokens [ at + 2 ], "(" ) ) {

			destructor = true;
			name_at = at;

			return record_index;

		}

	}

	return -1;

}

void code::declarations_skip_initializers ( translation& t ) {

	for ( int32_t step = 0; step < 100000 && !read_end ( t ); step++ ) {

		while ( !read_end ( t ) && !read_mark ( t, "(" ) && !read_mark ( t, "{" ) && !read_mark ( t, ";" ) ) {

			if ( read_mark ( t, "<" ) ) {

				t.at = read_angle_close ( t, t.at ) + 1;

				continue;

			}

			t.at++;

		}

		if ( !read_mark ( t, "(" ) && !read_mark ( t, "{" ) )
			return;

		read_skip_balanced ( t );
		read_take_mark ( t, "..." );

		if ( !read_take_mark ( t, "," ) )
			return;

	}

}

bool code::declarations_is_conversion ( const translation& t, int32_t at ) {

	if ( at + 1 >= t.token_count || t.tokens [ at ].kind != token_kind::NAME || t.tokens [ at ].name != KEYWORD_OPERATOR )
		return false;

	const piece& next = t.tokens [ at + 1 ];

	return next.kind == token_kind::NAME && next.name != KEYWORD_NEW && next.name != KEYWORD_DELETE;

}

int32_t code::declarations_conversion_type ( translation& t ) {

	specifiers given;
	int32_t place = t.at;

	if ( !declarations_specifiers ( t, given ) || given.type == 0 ) {

		read_problem ( t, place, "expected the type a conversion function makes" );

		return 0;

	}

	int32_t type = given.type;

	for ( ;; ) {

		if ( read_take_mark ( t, "*" ) ) {

			type = types_pointer ( t.types, type );

			while ( read_is ( t, KEYWORD_CONST ) || read_is ( t, KEYWORD_VOLATILE ) ) {

				type = types_qualified ( t.types, type, read_is ( t, KEYWORD_CONST ) ? TYPES_CONST : TYPES_VOLATILE );
				t.at++;

			}

			continue;

		}

		if ( read_take_mark ( t, "&" ) ) {

			type = types_reference ( t.types, type );

			continue;

		}

		if ( read_take_mark ( t, "&&" ) ) {

			type = types_rvalue ( t.types, type );

			continue;

		}

		break;

	}

	return type;

}

int32_t code::declarations_conversion_name ( translation& t, int32_t type ) {

	stock::writer spelled;

	spelled.add ( "operator " );
	scopes_write_type ( t, type, spelled );

	return names_intern ( t.names, spelled.get ( ), spelled.size ( ) );

}

int32_t code::declarations_conversion ( translation& t, int32_t record_index, int32_t qualified_scope, int32_t start ) {

	specifiers given;
	declarator named;
	stock::list < int32_t > types;
	bool variadic = false;
	bool explicit_given = false;

	given.is_inline = false;
	given.place = start;

	for ( int32_t k = start; k < t.at; k++ ) {

		if ( t.tokens [ k ].kind != token_kind::NAME )
			continue;

		if ( t.tokens [ k ].name == KEYWORD_INLINE || t.tokens [ k ].name == KEYWORD_CONSTEXPR || t.tokens [ k ].name == KEYWORD_CONSTEVAL )
			given.is_inline = true;

		if ( t.tokens [ k ].name == KEYWORD_CONSTEXPR || t.tokens [ k ].name == KEYWORD_CONSTEVAL )
			given.is_constexpr = true;

		if ( t.tokens [ k ].name == KEYWORD_EXPLICIT )
			explicit_given = true;

		if ( t.tokens [ k ].name == KEYWORD_VIRTUAL )
			given.is_virtual = true;

	}

	named.place = t.at;
	named.scope = qualified_scope;
	t.at++;

	int32_t result = declarations_conversion_type ( t );

	if ( result == 0 ) {

		read_skip_statement ( t );

		return -1;

	}

	named.name = declarations_conversion_name ( t, result );

	if ( !read_mark ( t, "(" ) ) {

		read_problem ( t, t.at, "expected ( ) after the conversion function's type" );
		read_skip_statement ( t );

		return -1;

	}

	declarations_parameters ( t, named, types, variadic );

	if ( !types.empty ( ) || variadic )
		read_problem ( t, named.place, "a conversion function takes no parameters" );

	for ( ;; ) {

		read_attributes ( t );

		if ( read_take ( t, KEYWORD_CONST ) ) {

			named.member_const = true;

			continue;

		}

		if ( read_take ( t, KEYWORD_NOEXCEPT ) ) {

			named.no_throw = !( read_mark ( t, "(" ) && read_is ( t, KEYWORD_FALSE, 1 ) );

			if ( read_mark ( t, "(" ) )
				read_skip_balanced ( t );

			continue;

		}

		if ( read_take ( t, KEYWORD_VOLATILE ) || read_take_mark ( t, "&" ) || read_take_mark ( t, "&&" ) || read_take ( t, KEYWORD_OVERRIDE ) || read_take ( t, KEYWORD_FINAL ) )
			continue;

		break;

	}

	named.type = types_function ( t.types, result, nullptr, 0, false );

	int32_t index = declarations_function ( t, given, named, record_index );

	if ( index >= 0 ) {

		t.functions [ index ].flags |= FUNCTION_CONVERSION | ( explicit_given ? FUNCTION_EXPLICIT : 0u );

		if ( t.records [ record_index ].conversions.find ( index ) < 0 )
			t.records [ record_index ].conversions.push ( index );

	}

	if ( !named.has_body && !read_expect ( t, ";" ) )
		read_skip_statement ( t );

	return index;

}

int32_t code::declarations_special ( translation& t, int32_t record_index, int32_t qualified_scope, bool destructor, int32_t start ) {

	specifiers given;
	declarator named;
	stock::list < int32_t > types;
	bool variadic = false;
	int32_t inits_first = -1;
	int32_t inits_end = -1;
	bool explicit_given = false;

	given.is_inline = false;
	given.place = start;

	for ( int32_t k = start; k < t.at; k++ ) {

		if ( t.tokens [ k ].kind != token_kind::NAME )
			continue;

		if ( t.tokens [ k ].name == KEYWORD_INLINE || t.tokens [ k ].name == KEYWORD_CONSTEXPR || t.tokens [ k ].name == KEYWORD_CONSTEVAL )
			given.is_inline = true;

		if ( t.tokens [ k ].name == KEYWORD_CONSTEXPR || t.tokens [ k ].name == KEYWORD_CONSTEVAL )
			given.is_constexpr = true;

		if ( t.tokens [ k ].name == KEYWORD_EXPLICIT )
			explicit_given = true;

		if ( t.tokens [ k ].name == KEYWORD_VIRTUAL )
			given.is_virtual = true;

	}

	if ( given.is_virtual && !destructor ) {

		read_problem ( t, start, "a constructor cannot be virtual" );
		given.is_virtual = false;

	}

	named.place = t.at;
	named.scope = qualified_scope;
	named.name = names_intern ( t.names, destructor ? DECLARATIONS_DESTRUCTOR : DECLARATIONS_CONSTRUCTOR );
	t.at += destructor ? 2 : 1;
	declarations_parameters ( t, named, types, variadic );

	while ( read_is ( t, KEYWORD_NOEXCEPT ) ) {

		t.at++;

		if ( read_mark ( t, "(" ) )
			read_skip_balanced ( t );

	}

	if ( destructor && !types.empty ( ) )
		read_problem ( t, named.place, "a destructor takes no parameters" );

	named.type = types_function ( t.types, types_builtin ( type_kind::VOID ), types.data ( ), types.count ( ), variadic );

	if ( !destructor && read_mark ( t, ":" ) ) {

		t.at++;
		inits_first = t.at;
		declarations_skip_initializers ( t );
		inits_end = t.at;

		if ( !read_mark ( t, "{" ) )
			read_problem ( t, t.at, "expected the constructor's body after its initializers" );

	}

	int32_t index = declarations_function ( t, given, named, record_index );

	if ( index >= 0 ) {

		function& made = t.functions [ index ];
		record& owner = t.records [ record_index ];

		made.flags |= ( destructor ? FUNCTION_DESTRUCTOR : FUNCTION_CONSTRUCTOR ) | ( explicit_given ? FUNCTION_EXPLICIT : 0u );

		if ( inits_first >= 0 ) {

			made.inits_first = inits_first;
			made.inits_end = inits_end;

		}

		if ( destructor ) {

			owner.user_destructor = true;

		} else {

			owner.user_constructor = true;

			if ( types.count ( ) == 1 && types_is_reference ( t.types, types [ 0 ] ) && convert_same_unqualified ( t, types_at ( t.types, types [ 0 ] ).base, owner.type ) )
				owner.user_copy = true;

		}

	}

	if ( !named.has_body && !read_expect ( t, ";" ) )
		read_skip_statement ( t );

	return index;

}

int32_t code::declarations_enum ( translation& t, specifiers& given ) {

	int32_t place = t.at;

	t.at++;

	bool scoped = read_take ( t, KEYWORD_CLASS ) || read_take ( t, KEYWORD_STRUCT );

	read_attributes ( t );

	int32_t name = -1;

	if ( read_peek ( t ).kind == token_kind::NAME && read_peek ( t ).name >= KEYWORD_FINAL ) {

		name = read_peek ( t ).name;
		place = t.at;
		t.at++;

	}

	int32_t underlying = types_builtin ( type_kind::INT );
	bool fixed = false;

	if ( read_take_mark ( t, ":" ) ) {

		specifiers base;

		if ( !declarations_specifiers ( t, base ) || !types_is_integer ( t.types, base.type ) ) {

			read_problem ( t, t.at, "an enum's base must be an integer type" );

			return 0;

		}

		underlying = types_unqualified ( t.types, base.type );
		fixed = true;

	}

	if ( !read_mark ( t, "{" ) ) {

		if ( name < 0 ) {

			read_problem ( t, place, "expected an enum name or a body" );

			return 0;

		}

		int32_t found = scopes_find ( t, t.current, name );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_kind ( t.types, t.symbols [ found ].type ) == type_kind::ENUM )
			return t.symbols [ found ].type;

		if ( !fixed && !scoped ) {

			read_problem ( t, place, "an enum declared without a body needs a base type" );

			return 0;

		}

	}

	int32_t index = t.enums.count ( );
	enumeration& made = t.enums.emplace ( );

	made.name = name;
	made.scope = t.current;
	made.scoped = scoped;
	made.fixed = fixed;
	made.underlying = underlying;
	made.place = place;
	made.type = types_enum ( t.types, index );

	int32_t members = scopes_add ( t, scope_kind::ENUM, t.current, name, -1 );

	t.enums [ index ].members = members;

	if ( name >= 0 ) {

		int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::TYPE );

		t.symbols [ declared ].type = t.enums [ index ].type;

	}

	if ( !read_take_mark ( t, "{" ) )
		return t.enums [ index ].type;

	given.defined_type = true;

	int64_t next = 0;

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		int32_t named_place = t.at;
		int32_t named = read_name ( t );

		if ( named < 0 ) {

			read_skip_to ( t, "}" );

			break;

		}

		read_attributes ( t );

		if ( read_take_mark ( t, "=" ) ) {

			operand value;
			bool angle = t.in_angle;

			t.in_angle = false;

			if ( expressions_constant ( t, value ) )
				next = value.number;

			t.in_angle = angle;

		}

		int64_t wrapped = convert_wrap ( t, next, underlying );

		if ( fixed && wrapped != next && !( !types_is_signed ( t.types, underlying ) && types_builtin_size ( types_kind ( t.types, underlying ) ) == 8 ) )
			read_problem ( t, named_place, "this value does not fit the enum's base type" );

		int32_t member = scopes_declare ( t, members, named, symbol_kind::ENUMERATOR );

		t.symbols [ member ].type = t.enums [ index ].type;
		t.symbols [ member ].value = wrapped;

		if ( !scoped ) {

			int32_t outside = scopes_declare ( t, t.current, named, symbol_kind::ENUMERATOR );

			t.symbols [ outside ].type = t.enums [ index ].type;
			t.symbols [ outside ].value = wrapped;

		}

		next = wrapped + 1;

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	read_expect ( t, "}" );
	t.enums [ index ].complete = true;

	return t.enums [ index ].type;

}

void code::declarations_namespace ( translation& t ) {

	bool is_inline = read_take ( t, KEYWORD_INLINE );

	t.at++;

	if ( !read_mark ( t, "{" ) && read_peek ( t ).kind != token_kind::NAME ) {

		read_problem ( t, t.at, "expected a namespace name" );
		read_skip_statement ( t );

		return;

	}

	int32_t saved = t.current;

	if ( read_mark ( t, "{" ) ) {

		int32_t name = names_intern ( t.names, DECLARATIONS_NAMELESS );
		int32_t found = scopes_find_here ( t, t.current, name );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::NAMESPACE && t.symbols [ found ].scope == t.current ) {

			t.current = t.symbols [ found ].entity;

		} else {

			int32_t inner = scopes_add ( t, scope_kind::NAMESPACE, t.current, name, -1 );
			int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::NAMESPACE );

			t.symbols [ declared ].entity = inner;
			t.scopes [ inner ].internal = true;
			t.scopes [ inner ].inline_namespace = is_inline;
			t.scopes [ t.current ].used.push ( inner );
			t.current = inner;

		}

	}

	for ( bool named = t.current == saved; named; ) {

		int32_t name = read_name ( t );

		if ( name < 0 )
			break;

		int32_t found = scopes_find_here ( t, t.current, name );
		int32_t inner = -1;

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::NAMESPACE && t.symbols [ found ].scope == t.current ) {

			inner = t.symbols [ found ].entity;

		} else {

			inner = scopes_add ( t, scope_kind::NAMESPACE, t.current, name, -1 );

			int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::NAMESPACE );

			t.symbols [ declared ].entity = inner;

			if ( is_inline ) {

				t.scopes [ inner ].inline_namespace = true;
				t.scopes [ t.current ].used.push ( inner );

			}

			if ( t.current == ENTITIES_GLOBAL_SCOPE && names_is ( t.names, name, "std" ) )
				t.std_scope = inner;

		}

		t.current = inner;

		if ( !read_take_mark ( t, "::" ) )
			break;

	}

	if ( read_expect ( t, "{" ) ) {

		while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

			int32_t before = t.at;

			declarations_one ( t, false );

			if ( t.at == before )
				t.at++;

		}

		read_expect ( t, "}" );

	}

	t.current = saved;

}

void code::declarations_using ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( read_take ( t, KEYWORD_NAMESPACE ) ) {

		resolved named;

		if ( !qualify_parse ( t, named, false ) || named.kind != symbol_kind::NAMESPACE ) {

			read_problem ( t, place, "using namespace needs a namespace" );
			read_skip_statement ( t );

			return;

		}

		t.scopes [ t.current ].used.push ( t.symbols [ named.symbol ].entity );
		read_expect ( t, ";" );

		return;

	}

	if ( read_take ( t, KEYWORD_ENUM ) ) {

		int32_t type = 0;
		int32_t named_place = t.at;

		if ( !qualify_type ( t, type ) || types_kind ( t.types, type ) != type_kind::ENUM || types_at ( t.types, type ).entity < 0 ) {

			read_problem ( t, named_place, "using enum needs an enumeration" );
			read_skip_statement ( t );

			return;

		}

		t.scopes [ t.current ].used.push ( t.enums [ types_at ( t.types, type ).entity ].members );
		read_expect ( t, ";" );

		return;

	}

	if ( read_peek ( t ).kind == token_kind::NAME && read_mark ( t, "=", 1 ) ) {

		int32_t name = read_peek ( t ).name;

		t.at += 2;

		int32_t type = declarations_type_id ( t );

		if ( type != 0 ) {

			int32_t made = scopes_declare ( t, t.current, name, symbol_kind::TYPE );

			t.symbols [ made ].type = type;

		}

		read_expect ( t, ";" );

		return;

	}

	resolved named;

	if ( !qualify_parse ( t, named, false ) || named.symbol < 0 || !named.qualified ) {

		read_problem ( t, place, "using needs a qualified name" );
		read_skip_statement ( t );

		return;

	}

	for ( int32_t walk = named.symbol; walk >= 0; walk = t.symbols [ walk ].next ) {

		symbol copied = t.symbols [ walk ];

		if ( copied.name != named.name )
			continue;

		int32_t made = scopes_declare ( t, t.current, copied.name, copied.kind );
		int32_t next = t.symbols [ made ].next;

		t.symbols [ made ] = copied;
		t.symbols [ made ].scope = t.current;
		t.symbols [ made ].next = next;

		if ( copied.kind != symbol_kind::FUNCTION && copied.kind != symbol_kind::TEMPLATE )
			break;

	}

	read_expect ( t, ";" );

}

void code::declarations_static_assert ( translation& t ) {

	int32_t place = t.at;

	t.at++;

	if ( !read_expect ( t, "(" ) ) {

		read_skip_statement ( t );

		return;

	}

	operand value;

	if ( !expressions_constant ( t, value ) ) {

		read_skip_statement ( t );

		return;

	}

	stock::text said;

	if ( read_take_mark ( t, "," ) ) {

		const piece& message = read_peek ( t );

		if ( message.kind == token_kind::STRING )
			string_value ( message.letters, message.size, said );

		t.at++;

	}

	read_expect ( t, ")" );
	read_expect ( t, ";" );

	if ( value.number == 0 ) {

		stock::writer message;

		message.add ( "static_assert failed" );

		if ( !said.empty ( ) )
			message.add ( ": " ).add ( said );

		read_problem ( t, place, message );

	}

}

void code::declarations_linkage ( translation& t ) {

	t.at++;

	const piece& language = read_peek ( t );
	stock::text named;

	string_value ( language.letters, language.size, named );

	if ( named != "C" && named != "C++" )
		read_problem ( t, t.at, "only extern \"C\" and extern \"C++\" are known" );

	bool c = named == "C";

	t.at++;

	if ( c )
		t.extern_c++;

	if ( read_take_mark ( t, "{" ) ) {

		while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

			int32_t before = t.at;

			declarations_one ( t, false );

			if ( t.at == before )
				t.at++;

		}

		read_expect ( t, "}" );

	} else {

		declarations_one ( t, false );

	}

	if ( c )
		t.extern_c--;

}

int32_t code::declarations_find_function ( translation& t, int32_t scope, int32_t name, int32_t type, bool member_const ) {

	for ( int32_t walk = scopes_head ( t, scope, name ); walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol& one = t.symbols [ walk ];

		if ( one.kind != symbol_kind::FUNCTION || one.scope != scope )
			continue;

		const function& made = t.functions [ one.entity ];

		if ( made.type == type && ( ( made.flags & FUNCTION_CONST ) != 0 ) == member_const )
			return one.entity;

	}

	return -1;

}

int32_t code::declarations_function ( translation& t, const specifiers& given, declarator& named, int32_t record_index ) {

	int32_t scope = t.current;
	int32_t record = record_index;
	int32_t context = t.current;
	bool instantiating = t.instantiating >= 0;
	bool specializing = named.template_index >= 0 && named.has_arguments;

	if ( instantiating ) {

		record = t.templates [ t.instantiating ].record;
		scope = t.templates [ t.instantiating ].scope;
		context = t.current;

	} else if ( named.scope >= 0 ) {

		scope = named.scope;
		record = t.scopes [ scope ].kind == scope_kind::RECORD ? t.scopes [ scope ].entity : -1;
		context = scope;

	}

	uint32_t flags = 0;

	if ( given.is_inline || given.is_constexpr || ( record >= 0 && scopes_templated ( t, record ) ) )
		flags |= FUNCTION_INLINE;

	if ( given.is_constexpr )
		flags |= FUNCTION_CONSTEXPR;

	if ( given.is_extern_c )
		flags |= FUNCTION_EXTERN_C;

	if ( given.attributes & READ_EXPORT )
		flags |= FUNCTION_EXPORT;

	if ( given.attributes & READ_NO_BUILTIN )
		flags |= FUNCTION_NO_BUILTIN;

	if ( ( given.is_static && record < 0 ) || ( !given.is_extern_c && scopes_internal ( t, record >= 0 ? t.records [ record ].scope : named.scope >= 0 ? named.scope : t.current ) ) )
		flags |= FUNCTION_INTERNAL;

	if ( ( given.is_static || dynamic_is_allocation ( t, named.name ) ) && record >= 0 )
		flags |= FUNCTION_STATIC;

	if ( named.no_throw )
		flags |= FUNCTION_NOEXCEPT;

	if ( given.is_virtual && record >= 0 )
		flags |= FUNCTION_VIRTUAL;

	if ( given.is_virtual && record < 0 )
		read_problem ( t, named.place, "only member functions can be virtual" );

	if ( named.member_const )
		flags |= FUNCTION_CONST;

	if ( names_letters ( t.names, named.name ) [ 0 ] == 'o' && stock::starts ( names_letters ( t.names, named.name ), "operator" ) && names_size ( t.names, named.name ) > 8 && !( names_letters ( t.names, named.name ) [ 8 ] == '_' || ( names_letters ( t.names, named.name ) [ 8 ] >= 'a' && names_letters ( t.names, named.name ) [ 8 ] <= 'z' ) ) )
		flags |= FUNCTION_OPERATOR;

	if ( named.member_const && record < 0 )
		read_problem ( t, named.place, "only member functions can be const" );

	if ( instantiating || specializing )
		flags |= FUNCTION_INLINE;

	if ( specializing && !instantiating )
		flags = ( flags & ~FUNCTION_INLINE ) | FUNCTION_SPECIALIZED | ( given.is_inline ? FUNCTION_INLINE : 0u );

	int32_t existing = -1;
	stock::list < template_argument > arguments;

	if ( specializing ) {

		if ( !t.templates [ named.template_index ].is_function ) {

			read_problem ( t, named.place, "expected a function template here" );

			return -1;

		}

		arguments = named.arguments;

		stock::list < template_parameter > parameters = t.templates [ named.template_index ].parameters;

		for ( int32_t i = 0; i < arguments.count ( ) && i < parameters.count ( ); i++ ) {

			if ( arguments [ i ].kind == argument_kind::VALUE ) {

				arguments [ i ].value = convert_wrap ( t, arguments [ i ].value, parameters [ i ].value_type );
				arguments [ i ].type = parameters [ i ].value_type;

			}

		}

		int32_t key = types_template_id ( t.types, named.template_index, arguments.data ( ), arguments.count ( ) );

		existing = stock::lookup_find ( t.instances, static_cast < uint64_t > ( key ) );

		if ( existing < 0 ) {

			existing = t.functions.count ( );
			t.functions.emplace ( );
			stock::lookup_set ( t.instances, static_cast < uint64_t > ( key ), existing );

		}

		scope = t.templates [ named.template_index ].scope;
		record = t.templates [ named.template_index ].record;

	} else if ( !instantiating ) {

		existing = declarations_find_function ( t, scope, named.name, named.type, named.member_const );

		if ( existing < 0 && named.scope >= 0 ) {

			stock::writer message;

			message.add ( names_letters ( t.names, named.name ) ).add ( " with this type is not declared in " );
			scopes_write_name ( t, scope, message );
			read_problem ( t, named.place, message );

			if ( read_mark ( t, "{" ) ) {

				read_skip_balanced ( t );
				named.has_body = true;

			}

			return -1;

		}

	}

	bool fresh = existing < 0 || ( specializing && t.functions [ existing ].name < 0 );
	int32_t index = existing >= 0 ? existing : t.functions.count ( );

	if ( existing < 0 )
		t.functions.emplace ( );

	if ( fresh ) {

		function& made = t.functions [ index ];

		made.name = named.name;
		made.scope = scope;
		made.context = record >= 0 && !instantiating && !specializing ? t.records [ record ].members : context;
		made.record = record;
		made.type = named.type;
		made.flags = flags;
		made.place = named.place;
		made.parameter_names = named.parameter_names;
		made.defaults_first = named.defaults_first;
		made.defaults_end = named.defaults_end;
		made.pack_first = named.pack_first;
		made.pack_count = named.pack_count;
		made.pack_name = named.pack_name;
		made.access = record >= 0 ? t.records [ record ].access : ENTITIES_PUBLIC;

		if ( instantiating ) {

			made.template_index = t.instantiating;
			made.arguments_first = t.instantiating_first;
			made.arguments_count = t.instantiating_count;
			made.access = t.templates [ t.instantiating ].access;

		} else if ( specializing ) {

			made.template_index = named.template_index;
			made.arguments_first = types_store_arguments ( t.types, arguments.data ( ), arguments.count ( ) );
			made.arguments_count = arguments.count ( );
			made.context = context;

		} else {

			int32_t declared = scopes_declare ( t, scope, named.name, symbol_kind::FUNCTION );

			t.symbols [ declared ].entity = index;
			t.symbols [ declared ].type = named.type;

		}

	} else {

		function& made = t.functions [ index ];

		made.flags |= flags & ( FUNCTION_EXPORT | FUNCTION_NO_BUILTIN | FUNCTION_INLINE | FUNCTION_NOEXCEPT );
		made.flags &= ~FUNCTION_IMPLICIT;

		if ( ( made.flags & FUNCTION_EXTERN_C ) != ( flags & FUNCTION_EXTERN_C ) && named.scope < 0 && !specializing )
			read_problem ( t, named.place, "this declaration's linkage differs from the first one" );

		for ( int32_t i = 0; i < named.defaults_first.count ( ) && i < made.defaults_first.count ( ); i++ ) {

			if ( named.defaults_first [ i ] < 0 )
				continue;

			if ( made.defaults_first [ i ] >= 0 )
				read_problem ( t, named.defaults_first [ i ], "a default argument is given twice" );

			made.defaults_first [ i ] = named.defaults_first [ i ];
			made.defaults_end [ i ] = named.defaults_end [ i ];

		}

	}

	if ( instantiating )
		t.instantiated = index;

	if ( read_take_mark ( t, "=" ) ) {

		if ( read_take ( t, KEYWORD_DELETE ) )
			t.functions [ index ].flags |= FUNCTION_DELETED;
		else if ( read_take ( t, KEYWORD_DEFAULT ) )
			t.functions [ index ].flags |= FUNCTION_DEFAULTED;
		else if ( read_peek ( t ).kind == token_kind::NUMBER && read_peek ( t ).size == 1 && read_peek ( t ).letters [ 0 ] == '0' && ( t.functions [ index ].flags & FUNCTION_VIRTUAL ) ) {

			t.at++;
			t.functions [ index ].flags |= FUNCTION_PURE;

		} else
			read_problem ( t, t.at, "only = delete, = default and = 0 on a virtual function can follow a function here" );

		return index;

	}

	if ( !read_mark ( t, "{" ) )
		return index;

	if ( t.functions [ index ].flags & FUNCTION_DEFINED ) {

		stock::writer message;

		message.add ( names_letters ( t.names, named.name ) ).add ( " is defined twice" );
		read_problem ( t, named.place, message );

	}

	function& made = t.functions [ index ];

	made.body_first = t.at;
	made.flags |= FUNCTION_DEFINED;

	if ( record >= 0 && named.scope < 0 )
		made.flags |= FUNCTION_INLINE;

	made.parameter_names = named.parameter_names;
	made.pack_first = named.pack_first;
	made.pack_count = named.pack_count;
	made.pack_name = named.pack_name;
	made.place = named.place;

	if ( !instantiating )
		made.context = named.scope >= 0 ? ( record >= 0 ? t.records [ record ].members : named.scope ) : made.context;

	if ( specializing )
		made.context = record >= 0 ? t.records [ record ].members : scope;

	read_skip_balanced ( t );
	t.functions [ index ].body_end = t.at;
	named.has_body = true;

	if ( ( t.functions [ index ].flags & FUNCTION_INLINE ) == 0 && !t.pattern )
		calls_request ( t, index );

	return index;

}

int32_t code::declarations_constant_type ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return types_array ( t.types, declarations_constant_type ( t, one.base ), one.length );

	return types_qualified ( t.types, type, TYPES_CONST );

}

int32_t code::declarations_deduce ( translation& t, int32_t declared, bool constant ) {

	if ( !read_mark ( t, "=" ) )
		return declared;

	int32_t start = t.at;
	bool discard = t.discard;

	t.discard = true;
	t.at++;

	operand sample = expressions_assignment ( t );

	t.discard = discard;
	t.at = start;

	if ( expressions_is_bad ( sample ) || types_kind ( t.types, sample.type ) == type_kind::VOID )
		return declared;

	int32_t deduced = types_unqualified ( t.types, sample.type );

	if ( types_kind ( t.types, deduced ) == type_kind::ARRAY )
		deduced = types_pointer ( t.types, types_at ( t.types, deduced ).base );
	else if ( types_kind ( t.types, deduced ) == type_kind::FUNCTION )
		deduced = types_pointer ( t.types, deduced );

	if ( types_is_const ( t.types, declared ) || constant )
		deduced = types_qualified ( t.types, deduced, TYPES_CONST );

	return deduced;

}

void code::declarations_global ( translation& t, const specifiers& given, declarator& named ) {

	int32_t scope = named.scope >= 0 ? named.scope : t.current;
	int32_t type = named.type;
	type_kind kind = types_kind ( t.types, type );

	if ( kind == type_kind::AUTO ) {

		type = declarations_deduce ( t, type, given.is_constexpr );
		named.type = type;
		kind = types_kind ( t.types, type );

	} else if ( given.is_constexpr && kind != type_kind::REFERENCE && kind != type_kind::RVALUE ) {

		type = declarations_constant_type ( t, type );
		named.type = type;

	}

	if ( kind == type_kind::ARRAY && types_at ( t.types, type ).length < 0 ) {

		int64_t length = initialize_unsized_length ( t );

		if ( length > 0 ) {

			type = types_array ( t.types, types_at ( t.types, type ).base, length );
			named.type = type;

		}

	}

	if ( kind == type_kind::VOID || kind == type_kind::AUTO ) {

		read_problem ( t, named.place, kind == type_kind::VOID ? "a variable cannot be void" : "a global declared auto needs = and a value to take its type from" );

		if ( read_take_mark ( t, "=" ) )
			read_skip_to ( t, ";" );

		return;

	}

	if ( kind == type_kind::REFERENCE || kind == type_kind::RVALUE ) {

		read_problem ( t, named.place, "global references are not supported yet" );

		if ( read_take_mark ( t, "=" ) )
			read_skip_to ( t, ";" );

		return;

	}

	int32_t existing = -1;

	for ( int32_t walk = scopes_head ( t, scope, named.name ); walk >= 0; walk = t.symbols [ walk ].next )
		if ( t.symbols [ walk ].kind == symbol_kind::VARIABLE && t.symbols [ walk ].scope == scope )
			existing = t.symbols [ walk ].entity;

	if ( existing < 0 && named.scope >= 0 ) {

		stock::writer message;

		message.add ( names_letters ( t.names, named.name ) ).add ( " is not declared in " );
		scopes_write_name ( t, scope, message );
		read_problem ( t, named.place, message );

		if ( read_take_mark ( t, "=" ) )
			read_skip_to ( t, ";" );

		return;

	}

	bool has_initializer = read_mark ( t, "=" ) || read_mark ( t, "{" );
	bool defining = has_initializer || !given.is_extern;
	bool internal = ( ( given.is_static || ( types_is_const ( t.types, type ) && !given.is_extern && !given.is_inline ) ) && !given.is_extern_c && named.scope < 0 && !given.is_member ) || ( !given.is_extern_c && scopes_internal ( t, scope ) );
	int32_t index = existing;

	if ( index < 0 ) {

		index = t.variables.count ( );

		variable& made = t.variables.emplace ( );

		made.name = named.name;
		made.type = type;
		made.storage = storage_kind::GLOBAL;
		made.place = named.place;
		made.extern_c = given.is_extern_c;
		made.access = given.is_member && scopes_record_of ( t, scope ) >= 0 ? t.records [ scopes_record_of ( t, scope ) ].access : ENTITIES_PUBLIC;

		stock::writer spelled;
		stock::writer shown;

		if ( given.is_extern_c ) {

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

			if ( internal )
				spelled.add ( shown.get ( ), shown.size ( ) );
			else
				mangle_variable ( t, named.name, scope, type, given.is_member, t.variables [ index ].access, spelled );

		}

		int32_t symbol = ir_symbol_find ( t.module, spelled.get ( ), spelled.size ( ) );

		if ( symbol < 0 ) {

			symbol = ir_symbol_add ( t.module, spelled.get ( ), spelled.size ( ), ir_symbol_kind::DATA );
			t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );

		}

		t.module.symbols [ symbol ].local = internal;
		t.module.symbols [ symbol ].shared = !internal && ( given.is_inline || ( given.is_member && !given.is_extern ) );

		if ( given.is_thread_local )
			t.module.symbols [ symbol ].kind = ir_symbol_kind::THREAD;

		t.module.symbols [ symbol ].file = t.tokens [ named.place ].file;
		t.module.symbols [ symbol ].line = t.tokens [ named.place ].line;
		t.variables [ index ].symbol = symbol;

		int32_t declared = scopes_declare ( t, scope, named.name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = index;
		t.symbols [ declared ].type = type;

	} else if ( t.variables [ index ].type != type ) {

		read_problem ( t, named.place, "this variable was declared before with another type" );

		return;

	}

	if ( !defining )
		return;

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

	if ( has_initializer && types_is_integer ( t.types, type ) && types_is_const ( t.types, type ) && read_mark ( t, "=" ) ) {

		int32_t start = t.at;
		operand value;

		t.at++;
		t.quiet++;

		int32_t failures = t.quiet_failures;
		bool known = expressions_constant ( t, value ) && t.quiet_failures == failures;

		t.quiet--;
		t.quiet_failures = failures;

		if ( known ) {

			t.variables [ index ].known = true;
			t.variables [ index ].number = convert_wrap ( t, value.number, type );

		}

		t.at = start;

	}

	if ( !scopes_complete ( t, type, named.place ) )
		return;

	initialize_global ( t, symbol, type, named.place );

	if ( given.is_thread_local )
		statics_make_thread ( t, symbol );

}

void code::declarations_field ( translation& t, const specifiers& given, declarator& named, int32_t record_index ) {

	if ( given.is_static ) {

		specifiers member = given;

		member.is_static = false;
		member.is_member = true;
		member.is_extern = !( given.is_inline || given.is_constexpr || read_mark ( t, "=" ) || read_mark ( t, "{" ) );

		if ( t.records [ record_index ].is_lambda || t.records [ record_index ].name < 0 ) {

			read_problem ( t, named.place, "a class without a name cannot have static data members" );

			if ( read_take_mark ( t, "=" ) )
				read_skip_to ( t, ";" );

			return;

		}

		declarations_global ( t, member, named );

		return;

	}

	type_kind kind = types_kind ( t.types, named.type );

	if ( kind == type_kind::REFERENCE || kind == type_kind::RVALUE || kind == type_kind::AUTO || kind == type_kind::VOID ) {

		read_problem ( t, named.place, "this field type is not supported" );

		return;

	}

	if ( kind == type_kind::ARRAY && types_at ( t.types, named.type ).length < 0 ) {

		read_problem ( t, named.place, "a field array needs a size" );

		return;

	}

	if ( !scopes_complete ( t, named.type, named.place ) )
		return;

	if ( scopes_field ( t, record_index, named.name ) >= 0 ) {

		stock::writer message;

		message.add ( "the field " ).add ( names_letters ( t.names, named.name ) ).add ( " is declared twice" );
		read_problem ( t, named.place, message );

	}

	int32_t index = t.fields.count ( );
	field& made = t.fields.emplace ( );

	made.name = named.name;
	made.type = named.type;
	made.record = record_index;
	made.place = named.place;

	if ( read_take_mark ( t, "=" ) ) {

		t.fields [ index ].init_first = t.at;
		t.fields [ index ].init_end = read_element_end ( t, t.at, false );
		t.at = t.fields [ index ].init_end;

	} else if ( read_mark ( t, "{" ) ) {

		t.fields [ index ].init_first = t.at;
		read_skip_balanced ( t );
		t.fields [ index ].init_end = t.at;

	}

	t.records [ record_index ].fields.push ( index );

	int32_t declared = scopes_declare ( t, t.records [ record_index ].members, named.name, symbol_kind::FIELD );

	t.symbols [ declared ].entity = index;
	t.symbols [ declared ].type = named.type;

}

void code::declarations_skip_body ( translation& t, int32_t& first, int32_t& end ) {

	first = t.at;
	read_skip_balanced ( t );
	end = t.at;

}

int32_t code::declarations_lambda_record ( translation& t ) {

	int32_t index = t.records.count ( );
	record& made = t.records.emplace ( );
	stock::writer spelled;

	spelled.add ( "lambda_" ).number ( t.lambdas++ );
	made.name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );
	made.scope = t.current;
	made.is_lambda = true;
	made.defining = true;
	made.place = t.at;
	made.type = types_record ( t.types, index );
	t.records [ index ].members = scopes_add ( t, scope_kind::RECORD, t.current, t.records [ index ].name, index );

	return index;

}