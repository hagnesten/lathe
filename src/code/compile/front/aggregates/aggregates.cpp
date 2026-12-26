#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/conversions/conversions.h"
#include "code/compile/front/expressions/packs/packs.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/narrowing/narrowing.h"
#include "code/compile/front/plain_c/filling/filling.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/traits/traits.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

bool code::aggregates_braced ( translation& t, const init_place& at, int32_t type, int32_t place ) {

	if ( t.c_year > 0 )
		return c_fill ( t, at, type, place );

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );

	if ( lists_element ( t, type ) != 0 )
		return lists_build ( t, at, type, place );

	if ( initialize_constructors ( t, type ) >= 0 ) {

		stock::list < operand > arguments;

		if ( !lists_arguments ( t, type, arguments ) )
			return false;

		if ( at.symbol >= 0 ) {

			read_problem ( t, place, "a global of a class with a constructor would need code when the module loads; build it inside a function instead" );

			return false;

		}

		return initialize_construct ( t, initialize_address ( t, at ), type, arguments, false, place );

	}

	if ( !read_enter ( t ) ) {

		read_leave ( t );

		return false;

	}

	bool angle = t.in_angle;
	bool fine = true;
	aggregate_source from;

	t.in_angle = false;
	t.at++;

	if ( one.kind == type_kind::ARRAY && read_peek ( t ).kind == token_kind::STRING && initialize_is_text ( t, types_unqualified ( t.types, type ), 0 ) )
		initialize_from ( t, at, type, expressions_assignment ( t ), place );
	else if ( one.kind == type_kind::ARRAY || one.kind == type_kind::VECTOR )
		fine = aggregates_array ( t, at, type, from, true, place );
	else if ( one.kind == type_kind::RECORD )
		fine = aggregates_record ( t, at, one.entity, from, true, place );
	else
		fine = aggregates_scalar ( t, at, type, place );

	read_take_mark ( t, "," );
	fine = read_expect ( t, "}" ) && fine;
	t.in_angle = angle;
	read_leave ( t );

	return fine;

}

bool code::aggregates_spreads ( translation& t, int32_t type, const stock::list < operand >& given ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );

	if ( given.empty ( ) || ( one.kind == type_kind::ARRAY ? given [ 0 ].kind == operand_kind::BRACED || initialize_is_text ( t, types_unqualified ( t.types, type ), given [ 0 ].type ) : one.kind != type_kind::RECORD || !traits_aggregate ( t, one.entity ) ) )
		return false;

	return given.count ( ) > 1 || ( given [ 0 ].kind != operand_kind::BRACED && !aggregates_takes ( t, type, given [ 0 ] ) );

}

void code::aggregates_values ( translation& t, const init_place& at, int32_t type, const stock::list < operand >& given, int32_t place ) {

	if ( given.empty ( ) ) {

		initialize_value ( t, at, type, place );

		return;

	}

	if ( !aggregates_spreads ( t, type, given ) ) {

		if ( given.count ( ) != 1 )
			read_problem ( t, place, "a type that is neither an aggregate nor a class with constructors takes one value in ( )" );
		else if ( given [ 0 ].kind != operand_kind::BRACED )
			initialize_from ( t, at, type, types_is_record ( t.types, type ) ? initialize_as_class ( t, type, given [ 0 ], true, place ) : given [ 0 ], place );
		else {

			braced_view inside ( t, given [ 0 ] );

			aggregates_braced ( t, at, type, place );

		}

		return;

	}

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );
	const record made = one.kind == type_kind::RECORD ? t.records [ one.entity ] : record ( );
	int64_t bases = made.bases.count ( );
	int64_t limit = one.kind == type_kind::ARRAY ? one.length : made.is_union ? 1 : bases + made.fields.count ( );
	int32_t depth = cleanup_depth ( t );

	if ( given.count ( ) > limit ) {

		read_problem ( t, place, one.kind == type_kind::ARRAY ? "too many values for this array" : "too many values for this class" );

		return;

	}

	for ( int32_t i = 0; i < given.count ( ); i++ ) {

		stock::list < operand > alone;
		init_place inner = one.kind == type_kind::ARRAY ? initialize_at ( at, i * scopes_size ( t, one.base ) ) : i < bases ? initialize_at ( at, made.base_offsets [ i ] ) : initialize_field ( at, t.fields [ made.fields [ i - static_cast < int32_t > ( bases ) ] ] );
		int32_t inside = one.kind == type_kind::ARRAY ? one.base : i < bases ? t.records [ made.bases [ i ] ].type : t.fields [ made.fields [ i - static_cast < int32_t > ( bases ) ] ].type;

		alone.push ( given [ i ] );

		if ( given [ i ].kind == operand_kind::BRACED )
			aggregates_values ( t, inner, inside, alone, place );
		else
			initialize_from ( t, inner, inside, given [ i ], place );

		if ( !made.is_union )
			initialize_hold ( t, inner, inside, one.kind == type_kind::RECORD && i < bases );

	}

	if ( one.kind == type_kind::RECORD )
		aggregates_rest ( t, at, one.entity, static_cast < int32_t > ( bases ), given.count ( ), static_cast < int32_t > ( limit ), place );

	for ( int64_t i = given.count ( ); one.kind == type_kind::ARRAY && i < one.length; i++ ) {

		initialize_value ( t, initialize_at ( at, i * scopes_size ( t, one.base ) ), one.base, place );
		initialize_hold ( t, initialize_at ( at, i * scopes_size ( t, one.base ) ), one.base, false );

	}

	cleanup_let_go ( t, depth );

}

bool code::aggregates_scalar ( translation& t, const init_place& at, int32_t type, int32_t place ) {

	if ( read_mark ( t, "{" ) ) {

		read_problem ( t, t.at, "too many braces around a single value" );
		read_skip_balanced ( t );

		return false;

	}

	int32_t start = t.at;
	bool direct = t.tokens [ start - 2 ].kind == token_kind::NAME && t.tokens [ start - 2 ].name != KEYWORD_RETURN;
	operand value = read_mark ( t, "}" ) ? convert_zero ( t, type ) : narrowing_checked ( t, expressions_assignment ( t ), type, direct, start );

	initialize_from ( t, at, type, value, place );

	return !expressions_is_bad ( value );

}

bool code::aggregates_read ( translation& t, aggregate_source& from ) {

	int32_t start = t.at;
	int32_t end = from.next < from.values.count ( ) ? start : read_element_end ( t, start, false );
	bool expands = end > start && piece_mark ( t.tokens [ end - 1 ], "..." );

	if ( from.next < from.values.count ( ) || ( read_mark ( t, "{" ) && !expands ) )
		return true;

	from.values.clear ( );
	from.next = 0;

	if ( expands ) {

		if ( !expressions_expand ( t, start, end, from.values ) )
			return false;

		t.at = end;

		return true;

	}

	from.start = start;
	from.values.push ( expressions_assignment ( t ) );

	return !expressions_is_bad ( from.values.back ( ) );

}

bool code::aggregates_more ( translation& t, aggregate_source& from, bool braced, bool full ) {

	if ( from.next < from.values.count ( ) )
		return braced || !full;

	if ( !read_mark ( t, "," ) || ( !braced && ( full || read_mark ( t, "}", 1 ) ) ) )
		return false;

	t.at++;

	return !read_end ( t ) && !( braced && read_mark ( t, "}" ) );

}

bool code::aggregates_takes ( translation& t, int32_t type, const operand& value ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );
	int64_t offset = 0;

	if ( one.kind == type_kind::ARRAY )
		return value.kind == operand_kind::ADDRESS && initialize_is_text ( t, types_unqualified ( t.types, type ), value.type );

	if ( one.kind == type_kind::VECTOR )
		return convert_standard_rank ( t, value, type ) != CONVERT_NONE;

	if ( one.kind != type_kind::RECORD || t.records [ one.entity ].complex_part != 0 || initialize_constructors ( t, type ) >= 0 || convert_same_unqualified ( t, value.type, type ) || convert_base_offset ( t, value.type, type, false, offset ) )
		return true;

	return conversions_find ( t, value, type, conversion_result::VALUE, false ) >= 0;

}

bool code::aggregates_element ( translation& t, const init_place& at, int32_t type, aggregate_source& from, int32_t place ) {

	if ( from.next >= from.values.count ( ) )
		return aggregates_braced ( t, at, type, place );

	if ( from.values [ from.next ].kind == operand_kind::BRACED ) {

		braced_view inside ( t, from.values [ from.next++ ] );

		return aggregates_braced ( t, at, type, place );

	}

	if ( aggregates_takes ( t, type, from.values [ from.next ] ) ) {

		initialize_from ( t, at, type, narrowing_checked ( t, from.values [ from.next ], type, false, from.start ), place );
		from.next++;

		return true;

	}

	if ( types_kind ( t.types, type ) == type_kind::ARRAY || vectors_is ( t, type ) )
		return aggregates_array ( t, at, type, from, false, place );

	return aggregates_record ( t, at, types_at ( t.types, types_unqualified ( t.types, type ) ).entity, from, false, place );

}

int64_t code::aggregates_length ( translation& t, int32_t element, int64_t alike ) {

	int32_t start = t.at;
	int32_t failures = t.quiet_failures;
	bool discard = t.discard;
	bool angle = t.in_angle;
	aggregate_source from;
	int64_t count = 0;

	t.quiet++;
	t.discard = true;
	t.in_angle = false;
	t.at++;

	bool more = !read_mark ( t, "}" );

	while ( more && aggregates_read ( t, from ) ) {

		if ( from.next < from.values.count ( ) || read_mark ( t, "{" ) ) {

			if ( alike > 0 && aggregates_takes ( t, element, from.values [ from.next ] ) ) {

				count = alike;

				break;

			}

			alike = -1;
			count++;

			if ( !aggregates_element ( t, init_place ( ), element, from, start ) )
				break;

		}

		more = aggregates_more ( t, from, true, false );

	}

	t.quiet--;
	t.quiet_failures = failures;
	t.discard = discard;
	t.in_angle = angle;
	t.at = start;

	return count;

}

bool code::aggregates_array ( translation& t, const init_place& at, int32_t type, aggregate_source& from, bool braced, int32_t place ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );
	int64_t size = scopes_size ( t, one.base );
	int64_t count = 0;
	int32_t depth = cleanup_depth ( t );
	bool more = !( braced && read_mark ( t, "}" ) );

	while ( more ) {

		int32_t start = t.at;

		if ( !aggregates_read ( t, from ) )
			return false;

		if ( from.next < from.values.count ( ) || read_mark ( t, "{" ) ) {

			if ( count >= one.length ) {

				read_problem ( t, start, "too many initializers for this array" );
				read_skip_to ( t, "}" );

				return false;

			}

			if ( !aggregates_element ( t, initialize_at ( at, count * size ), one.base, from, place ) )
				return false;

			initialize_hold ( t, initialize_at ( at, count * size ), one.base, false );
			count++;

		}

		more = aggregates_more ( t, from, braced, count >= one.length );

	}

	if ( count < one.length )
		initialize_zero ( t, initialize_at ( at, count * size ), one.base, ( one.length - count ) * size );

	for ( int64_t i = count; i < one.length && initialize_needs_code ( t, one.base ); i++ ) {

		initialize_default ( t, initialize_at ( at, i * size ), one.base, place );
		initialize_hold ( t, initialize_at ( at, i * size ), one.base, false );

	}

	cleanup_let_go ( t, depth );

	return true;

}

int32_t code::aggregates_named_field ( translation& t, int32_t record_index, int32_t next, int32_t& alias ) {

	const stock::list < int32_t > fields = t.records [ record_index ].fields;
	int32_t name = read_peek ( t, 1 ).name;
	int32_t found = scopes_field ( t, record_index, name );
	int32_t chosen = 0;
	stock::writer message;

	alias = found >= 0 && t.fields [ found ].holder >= 0 ? found : -1;

	while ( chosen < fields.count ( ) && fields [ chosen ] != ( alias >= 0 ? t.fields [ alias ].holder : found ) )
		chosen++;

	if ( chosen < fields.count ( ) && chosen >= ( alias >= 0 ? next - 1 : next ) ) {

		t.at += 2;
		read_take_mark ( t, "=" );

		return chosen;

	}

	if ( chosen < fields.count ( ) )
		message.add ( "designators must name members in the order they are declared; " ).add ( names_letters ( t.names, name ) ).add ( " comes before a member already set" );
	else {

		scopes_write_type ( t, t.records [ record_index ].type, message );
		message.add ( " has no member named " ).add ( names_letters ( t.names, name ) );

	}

	read_problem ( t, t.at + 1, message );
	read_skip_to ( t, "}" );

	return -1;

}

void code::aggregates_rest ( translation& t, const init_place& at, int32_t record_index, int32_t bases, int32_t first, int32_t end, int32_t place ) {

	for ( int32_t i = first; i < bases && i < end; i++ ) {

		int32_t base = t.records [ record_index ].bases [ i ];
		init_place part = initialize_at ( at, t.records [ record_index ].base_offsets [ i ] );

		initialize_zero ( t, part, t.records [ base ].type, t.records [ base ].nv_size );

		if ( initialize_needs_code ( t, t.records [ base ].type ) )
			initialize_part ( t, part, t.records [ base ].type, place );

		initialize_hold ( t, part, t.records [ base ].type, true );

	}

	if ( end > bases )
		initialize_fields_between ( t, at, record_index, first > bases ? first - bases : 0, end - bases, true, place );

}

bool code::aggregates_copy ( translation& t, const init_place& at, int32_t type, aggregate_source& from, int32_t place ) {

	int32_t start = t.at;

	if ( !read_mark ( t, "." ) && !aggregates_read ( t, from ) )
		return false;

	if ( from.next < from.values.count ( ) && aggregates_takes ( t, type, from.values [ from.next ] ) ) {

		initialize_from ( t, at, type, from.values [ from.next ], place );
		from.next++;

		return true;

	}

	stock::writer message;

	scopes_write_type ( t, type, message );
	message.add ( " has no constructor for these values, and its fields cannot be set in braces: it has virtual functions, or bases or fields that are not public" );
	read_problem ( t, start, message );

	return false;

}

bool code::aggregates_record ( translation& t, const init_place& at, int32_t record_index, aggregate_source& from, bool braced, int32_t place ) {

	const record made = t.records [ record_index ];
	bool plain = made.vbases.empty ( ) && made.vfptr == ENTITIES_NO_VFPTR;
	int32_t bases = plain ? made.bases.count ( ) : 0;
	int32_t limit = bases + ( made.is_union && !made.fields.empty ( ) ? 1 : made.fields.count ( ) );
	int32_t count = 0;
	int32_t depth = cleanup_depth ( t );
	bool more = !( braced && read_mark ( t, "}" ) );

	if ( more && !traits_aggregate ( t, record_index ) )
		return aggregates_copy ( t, at, made.type, from, place );

	if ( more && braced && !read_mark ( t, "{" ) && !read_mark ( t, "." ) ) {

		int32_t start = t.at;

		if ( !aggregates_read ( t, from ) )
			return false;

		if ( from.values.count ( ) == 1 && read_mark ( t, "}" ) ) {

			const operand& only = from.values [ 0 ];
			int64_t offset = 0;

			if ( types_is_record ( t.types, only.type ) && ( convert_same_unqualified ( t, only.type, made.type ) || convert_base_offset ( t, only.type, made.type, false, offset ) ) ) {

				initialize_from ( t, at, made.type, only, start );

				return true;

			}

		}

	}

	if ( !plain ) {

		initialize_zero ( t, at, made.type, made.size );
		initialize_virtual_bases ( t, at, record_index, place );
		initialize_bases ( t, at, record_index, place );
		initialize_vfptr ( t, at, made.type, true );

	}

	while ( more ) {

		int32_t start = t.at;
		int32_t member = count;
		int32_t alias = -1;

		if ( braced && read_mark ( t, "." ) && read_peek ( t, 1 ).kind == token_kind::NAME ) {

			member = bases + aggregates_named_field ( t, record_index, count > bases ? count - bases : 0, alias );

			if ( member < bases )
				return false;

			if ( !made.is_union && ( alias < 0 || count <= member ) ) {

				aggregates_rest ( t, at, record_index, bases, count, alias < 0 ? member : member + 1, place );
				count = member;

			}

			if ( alias >= 0 )
				count = made.is_union ? 0 : member;

		}

		if ( !aggregates_read ( t, from ) )
			return false;

		if ( from.next < from.values.count ( ) || read_mark ( t, "{" ) ) {

			if ( count >= limit ) {

				read_problem ( t, start, "too many initializers for this class" );
				read_skip_to ( t, "}" );

				return false;

			}

			bool in_base = member < bases;
			const field target = in_base ? field ( ) : t.fields [ alias >= 0 ? alias : made.fields [ member - bases ] ];
			init_place inner = in_base ? initialize_at ( at, made.base_offsets [ member ] ) : initialize_field ( at, target );

			if ( !aggregates_element ( t, inner, in_base ? t.records [ made.bases [ member ] ].type : target.type, from, place ) )
				return false;

			if ( !made.is_union && alias < 0 )
				initialize_hold ( t, inner, in_base ? t.records [ made.bases [ member ] ].type : target.type, in_base );

			count++;

		}

		more = aggregates_more ( t, from, braced, count >= limit );

	}

	aggregates_rest ( t, at, record_index, bases, count, limit, place );
	cleanup_let_go ( t, depth );

	return true;

}