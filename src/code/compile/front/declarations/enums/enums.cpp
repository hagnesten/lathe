#include "code/compile/front/declarations/enums/enums.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::declarations_enum ( translation& t, specifiers& given ) {

	int32_t place = t.at;

	t.at++;

	bool scoped = read_take ( t, KEYWORD_CLASS ) || read_take ( t, KEYWORD_STRUCT );

	attribute_set marks = read_skip_attributes ( t );
	int32_t name = -1;
	int32_t known = -1;

	if ( read_mark ( t, "::" ) || read_mark ( t, "::", 1 ) ) {

		resolved named;

		if ( !qualify_parse ( t, named, false ) )
			return 0;

		qualify_uncover ( t, named );

		if ( named.kind != symbol_kind::TYPE || types_kind ( t.types, named.type ) != type_kind::ENUM ) {

			read_problem ( t, place, "this does not name an enum" );

			return 0;

		}

		place = named.place;
		known = types_at ( t.types, named.type ).entity;
		name = t.enums [ known ].name;

	} else if ( read_peek ( t ).kind == token_kind::NAME && read_peek ( t ).name >= KEYWORD_FINAL ) {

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

	bool defining = read_mark ( t, "{" );
	int32_t home = c_tag_home ( t );
	int32_t tag = c_tag ( t, name );

	if ( name >= 0 && known < 0 ) {

		int32_t found = defining || fixed || scoped ? scopes_tag_here ( t, home, tag ) : scopes_tag ( t, home, tag );

		if ( found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE && types_kind ( t.types, t.symbols [ found ].type ) == type_kind::ENUM )
			known = types_at ( t.types, t.symbols [ found ].type ).entity;

	}

	if ( !defining ) {

		if ( name < 0 ) {

			read_problem ( t, place, "expected an enum name or a body" );

			return 0;

		}

		if ( known >= 0 )
			return t.enums [ known ].type;

		if ( !fixed && !scoped && t.c_year == 0 ) {

			read_problem ( t, place, "an enum declared without a body needs a base type" );

			return 0;

		}

	}

	int32_t before = -1;

	if ( known >= 0 && t.c_year >= 2023 && t.enums [ known ].complete ) {

		before = known;
		known = -1;

	}

	int32_t index = known;

	if ( known < 0 ) {

		index = t.enums.count ( );

		enumeration& made = t.enums.emplace ( );

		made.name = name;
		made.scope = home;
		made.scoped = scoped;
		made.fixed = fixed;
		made.underlying = underlying;
		made.place = place;
		made.tags = marks.tags;
		made.type = types_enum ( t.types, index );
		made.ordinal = linkage_ordinal ( t, home, place );

		int32_t scope = scopes_add ( t, scope_kind::ENUM, home, name, -1 );

		t.enums [ index ].members = scope;

		if ( name >= 0 && before < 0 ) {

			int32_t declared = scopes_declare ( t, home, tag, symbol_kind::TYPE );

			t.symbols [ declared ].type = t.enums [ index ].type;

		}

	} else if ( t.enums [ known ].complete ) {

		read_problem ( t, place, "this enum is defined twice" );
		read_skip_balanced ( t );

		return t.enums [ known ].type;

	} else if ( t.enums [ known ].underlying != underlying ) {

		read_problem ( t, place, "this enum was declared before with another base type" );

	}

	if ( !read_take_mark ( t, "{" ) )
		return t.enums [ index ].type;

	int32_t members = t.enums [ index ].members;
	int32_t around = before < 0 ? t.enums [ index ].scope : members;
	int32_t current = t.current;

	given.defined_type = true;

	int64_t next = 0;
	int64_t lowest = 0;
	uint64_t highest = 0;
	bool grows = !fixed && !scoped && ( t.module.system == os::system_kind::LINUX || t.c_year >= 2023 );
	stock::list < int32_t > listed;

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		int32_t named_place = t.at;
		int32_t named = read_name ( t );

		if ( named < 0 ) {

			read_skip_to ( t, "}" );

			break;

		}

		bool negative = next < 0 && lowest < 0;

		read_skip_attributes ( t );

		if ( read_take_mark ( t, "=" ) ) {

			operand value;
			bool angle = t.in_angle;

			t.in_angle = false;
			t.current = members;

			if ( expressions_constant ( t, value ) )
				next = value.number;

			negative = next < 0 && types_is_signed ( t.types, value.type );

			t.current = current;
			t.in_angle = angle;

		}

		int64_t wrapped = grows ? next : convert_wrap ( t, next, underlying );

		if ( negative )
			lowest = stock::min ( lowest, next );
		else
			highest = stock::max ( highest, static_cast < uint64_t > ( next ) );

		if ( fixed && wrapped != next && !( !types_is_signed ( t.types, underlying ) && types_builtin_size ( t.types, underlying ) == 8 ) )
			read_problem ( t, named_place, "this value does not fit the enum's base type" );

		int32_t member = scopes_declare ( t, members, named, symbol_kind::ENUMERATOR );

		t.enums [ index ].values.push ( member );
		listed.push ( member );
		t.symbols [ member ].type = underlying;
		t.symbols [ member ].value = wrapped;

		if ( !scoped ) {

			int32_t outside = scopes_declare ( t, around, named, symbol_kind::ENUMERATOR );

			listed.push ( outside );
			t.symbols [ outside ].type = underlying;
			t.symbols [ outside ].value = wrapped;

		}

		next = wrapped + 1;

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	read_expect ( t, "}" );
	t.enums [ index ].complete = true;

	attribute_set behind = read_attributes ( t );

	read_join ( given.marks, behind );

	if ( grows )
		declarations_enum_range ( t, index, lowest, highest );

	if ( grows && t.module.system == os::system_kind::LINUX && ( ( marks.flags | behind.flags ) & READ_PACKED ) )
		declarations_enum_packed ( t, index, lowest, highest );

	for ( int32_t member : listed ) {

		bool plain = t.c_year > 0 && !fixed && ( t.c_year < 2023 || ( static_cast < int32_t > ( lowest ) == lowest && highest <= 0x7FFFFFFF ) ) && static_cast < int32_t > ( t.symbols [ member ].value ) == t.symbols [ member ].value;

		t.symbols [ member ].type = plain ? types_builtin ( type_kind::INT ) : t.enums [ index ].type;

	}

	if ( before >= 0 ) {

		if ( !c_enums_agree ( t, before, index ) )
			read_problem ( t, place, "this enum is defined twice, and not the same way" );

		return t.enums [ before ].type;

	}

	return t.enums [ index ].type;

}

void code::declarations_enum_packed ( translation& t, int32_t index, int64_t lowest, uint64_t highest ) {

	const type_kind kinds [ 2 ] [ 2 ] = { { type_kind::UCHAR, type_kind::USHORT }, { type_kind::SCHAR, type_kind::SHORT } };
	int32_t is_signed = lowest < 0;

	for ( int32_t i = 0; i < 2; i++ ) {

		int64_t values = 1ll << ( 8 << i );
		int64_t below = is_signed ? values / 2 : 0;

		if ( lowest < -below || highest >= static_cast < uint64_t > ( values - below ) )
			continue;

		t.enums [ index ].underlying = types_builtin ( kinds [ is_signed ] [ i ] );

		return;

	}

}

void code::declarations_enum_range ( translation& t, int32_t index, int64_t lowest, uint64_t highest ) {

	bool linux = t.module.system == os::system_kind::LINUX;
	type_kind kind = linux ? type_kind::ULONG : type_kind::ULLONG;
	bool narrow = static_cast < int32_t > ( lowest ) == lowest && highest <= 0x7FFFFFFF;

	if ( lowest < 0 )
		kind = narrow ? type_kind::INT : linux ? type_kind::LONG : type_kind::LLONG;
	else if ( narrow && !linux )
		kind = type_kind::INT;
	else if ( highest <= 0xFFFFFFFF )
		kind = type_kind::UINT;

	t.enums [ index ].underlying = types_builtin ( kind );
	t.enums [ index ].promoted = types_builtin ( narrow && t.c_year == 0 ? type_kind::INT : kind );

}