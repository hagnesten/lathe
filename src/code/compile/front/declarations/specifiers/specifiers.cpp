#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/sized_integers/sized_integers.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/abbreviated/abbreviated.h"
#include "code/compile/front/builtin_types/builtin_types.h"
#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/declarations/enums/enums.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/type_of/type_of.h"
#include "code/compile/front/modes/modes.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

bool code::declarations_explicit ( translation& t, specifiers& out ) {

	t.at++;
	out.is_explicit = true;

	if ( !read_mark ( t, "(" ) )
		return true;

	if ( t.pattern && templates_dependent ( t, t.at, read_close_of ( t, t.at ) ) ) {

		read_skip_balanced ( t );

		return true;

	}

	bool angle = t.in_angle;

	t.at++;
	t.in_angle = false;

	bool fine = expressions_truth ( t, out.is_explicit );

	t.in_angle = angle;

	return fine && read_expect ( t, ")" );

}

bool code::declarations_specifiers ( translation& t, specifiers& out ) {

	int32_t shorts = 0;
	int32_t longs = 0;
	bool is_signed = false;
	bool is_unsigned = false;
	bool saw_int = false;
	bool is_complex = false;
	int64_t bits = 0;
	keyword base = KEYWORD_COUNT;
	bool named = false;
	int32_t constraint = 0;

	out.place = t.at;

	if ( t.extern_c > 0 && t.scopes [ t.current ].kind != scope_kind::RECORD )
		out.is_extern_c = true;

	out.is_extern = t.linked;
	t.linked = false;

	for ( ;; ) {

		if ( !read_step ( t ) )
			return false;

		read_join ( out.marks, read_attributes ( t ) );

		const piece& one = read_peek ( t );

		bool any = named || base != KEYWORD_COUNT || shorts > 0 || longs > 0 || is_signed || is_unsigned || saw_int || is_complex;

		if ( piece_mark ( one, "::" ) && !any && qualify_type ( t, out.type ) ) {

			named = true;

			continue;

		}

		if ( one.kind != token_kind::NAME )
			break;
		int32_t word = one.name;

		if ( word == KEYWORD_CONST ) { out.qualifiers |= TYPES_CONST; t.at++; continue; }
		if ( word == KEYWORD_VOLATILE ) { out.qualifiers |= TYPES_VOLATILE; t.at++; continue; }
		if ( word == KEYWORD_ATOMIC ) {

			out.qualifiers |= TYPES_ATOMIC;
			t.at++;

			if ( !read_take_mark ( t, "(" ) )
				continue;

			out.type = declarations_type_id ( t );
			named = true;

			if ( out.type == 0 || !read_expect ( t, ")" ) )
				return false;

			continue;

		}

		if ( word == KEYWORD_TYPEDEF ) { out.is_typedef = true; t.at++; continue; }
		if ( word == KEYWORD_INLINE ) { out.is_inline = true; t.at++; continue; }
		if ( word == KEYWORD_CONSTEXPR || word == KEYWORD_CONSTEVAL ) { out.is_constexpr = true; out.is_consteval = word == KEYWORD_CONSTEVAL; t.at++; continue; }
		if ( word == KEYWORD_CONSTINIT ) { out.is_constinit = true; t.at++; continue; }
		if ( word == KEYWORD_REGISTER || ( word == KEYWORD_AUTO && t.c_year > 0 && t.c_year < 2023 && piece_is ( one, "auto" ) ) ) { t.at++; continue; }
		if ( word == KEYWORD_MUTABLE ) { out.is_mutable = true; t.at++; continue; }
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
		if ( word == KEYWORD_BIT_INT && !named && base == KEYWORD_COUNT ) {

			base = KEYWORD_BIT_INT;

			if ( !sized_read ( t, bits ) )
				return false;

			continue;

		}

		if ( word == KEYWORD_COMPLEX ) { is_complex = true; t.at++; continue; }
		if ( word == KEYWORD_INT ) { saw_int = true; t.at++; continue; }

		if ( word == KEYWORD_VOID || word == KEYWORD_BOOL || word == KEYWORD_CHAR || word == KEYWORD_WCHAR_T || word == KEYWORD_CHAR8_T || word == KEYWORD_CHAR16_T || word == KEYWORD_CHAR32_T || word == KEYWORD_FLOAT || word == KEYWORD_DOUBLE || word == KEYWORD_INT128 || word == KEYWORD_AUTO ) {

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

		if ( word == KEYWORD_DECLTYPE && !qualify_decltype_head ( t ) ) {

			t.at++;

			if ( read_mark ( t, "(" ) && read_is ( t, KEYWORD_AUTO, 1 ) && read_mark ( t, ")", 2 ) ) {

				t.at += 3;
				out.type = types_auto ( t.types, TYPES_AUTO_EXACT );
				named = true;

				continue;

			}

			if ( !read_mark ( t, "(" ) )
				return read_expect ( t, "(" );

			out.type = qualify_decltype ( t );
			named = true;

			if ( out.type == 0 )
				return false;

			continue;

		}

		bool part = is_complex && !named && base == KEYWORD_COUNT && shorts == 0 && longs == 0 && !is_signed && !is_unsigned && !saw_int && scopes_real_named ( t, word );

		if ( any && !part )
			break;

		int32_t constrained = word >= KEYWORD_FINAL ? abbreviated_constrained ( t ) : -1;

		if ( constrained >= 0 ) {

			constraint = t.at;
			t.at = constrained;

			continue;

		}

		if ( word >= KEYWORD_FINAL || builtin_types_named ( t ) || qualify_decltype_head ( t ) ) {

			int32_t type = 0;

			if ( qualify_type ( t, type ) ) {

				out.type = type;
				out.alias_align = t.alias_align;
				named = true;

				continue;

			}

		}

		break;

	}

	if ( !named ) {

		type_kind kind = is_complex ? type_kind::DOUBLE : type_kind::NONE;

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
			case KEYWORD_INT128: kind = is_unsigned ? type_kind::UINT128 : type_kind::INT128; break;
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
			shape.length = constraint;
			out.type = types_intern ( t.types, shape, nullptr, nullptr );

		} else if ( base == KEYWORD_BIT_INT ) {

			out.type = sized_type ( t, bits, is_unsigned, out.place );

			if ( out.type == 0 )
				return false;

		} else if ( kind != type_kind::NONE ) {

			out.type = types_builtin ( kind );

		}

	}

	if ( is_complex )
		out.type = complex_type ( t, out.type, out.place );

	if ( out.type != 0 )
		out.type = modes_of ( t, out.type, out.marks.mode, out.place );

	if ( out.type != 0 )
		out.type = vectors_of ( t, types_qualified ( t.types, out.type, out.qualifiers ), out.marks.vector, out.place );

	return true;

}