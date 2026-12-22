#include "code/compile/front/declarations/enums/enums.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::declarations_enum ( translation& t, specifiers& given ) {

	int32_t place = t.at;

	t.at++;

	bool scoped = read_take ( t, KEYWORD_CLASS ) || read_take ( t, KEYWORD_STRUCT );

	read_skip_attributes ( t );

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
	made.ordinal = linkage_ordinal ( t, t.current, place );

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
	stock::list < int32_t > listed;

	while ( !read_end ( t ) && !read_mark ( t, "}" ) ) {

		int32_t named_place = t.at;
		int32_t named = read_name ( t );

		if ( named < 0 ) {

			read_skip_to ( t, "}" );

			break;

		}

		read_skip_attributes ( t );

		if ( read_take_mark ( t, "=" ) ) {

			operand value;
			bool angle = t.in_angle;

			t.in_angle = false;
			t.current = members;

			if ( expressions_constant ( t, value ) )
				next = value.number;

			t.current = t.enums [ index ].scope;
			t.in_angle = angle;

		}

		int64_t wrapped = convert_wrap ( t, next, underlying );

		if ( fixed && wrapped != next && !( !types_is_signed ( t.types, underlying ) && types_builtin_size ( types_kind ( t.types, underlying ) ) == 8 ) )
			read_problem ( t, named_place, "this value does not fit the enum's base type" );

		int32_t member = scopes_declare ( t, members, named, symbol_kind::ENUMERATOR );

		listed.push ( member );
		t.symbols [ member ].type = underlying;
		t.symbols [ member ].value = wrapped;

		if ( !scoped ) {

			int32_t outside = scopes_declare ( t, t.current, named, symbol_kind::ENUMERATOR );

			listed.push ( outside );
			t.symbols [ outside ].type = underlying;
			t.symbols [ outside ].value = wrapped;

		}

		next = wrapped + 1;

		if ( !read_take_mark ( t, "," ) )
			break;

	}

	for ( int32_t member : listed )
		t.symbols [ member ].type = t.enums [ index ].type;

	read_expect ( t, "}" );
	t.enums [ index ].complete = true;

	return t.enums [ index ].type;

}