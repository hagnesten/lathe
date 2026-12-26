#include "code/compile/front/declarations/members/members.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/bitfields/bitfields.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/permission/permission.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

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

	if ( kind == type_kind::AUTO || kind == type_kind::VOID ) {

		read_problem ( t, named.place, kind == type_kind::VOID ? "a field cannot be void" : "a field cannot take its type from a value" );

		return;

	}

	if ( t.records [ record_index ].open_ended && !t.records [ record_index ].is_union )
		read_problem ( t, named.place, "no field can follow an array without a size" );

	if ( kind == type_kind::ARRAY && types_at ( t.types, named.type ).length == TYPES_LENGTH_OPEN ) {

		named.type = types_array ( t.types, types_at ( t.types, named.type ).base, 0 );
		t.records [ record_index ].open_ended = true;

	}

	if ( !scopes_complete ( t, named.type, named.place ) )
		return;

	if ( named.name >= 0 && scopes_field ( t, record_index, named.name ) >= 0 )
		declarations_twice ( t, named.name, named.place );

	bool is_bits = read_take_mark ( t, ":" );
	int32_t width = 0;

	if ( is_bits && !bitfields_width ( t, types_unqualified ( t.types, named.type ), named.name >= 0, named.place, width ) )
		return;

	attribute_set marks = given.marks;

	read_join ( marks, named.marks );

	if ( is_bits )
		read_join ( marks, read_attributes ( t ) );

	bool packed = ( marks.flags & READ_PACKED ) != 0;
	bool aliased = given.alias_align > 0;
	bool raised = aliased && t.module.system == os::system_kind::WINDOWS && types_unqualified ( t.types, named.type ) == types_unqualified ( t.types, given.type );
	int32_t kept = scopes_align_as ( t, named.type, given.type, given.alias_align );
	int32_t natural = packed ? 1 : kept;
	int32_t required = stock::max ( marks.align > 0 ? read_asked_align ( t, natural, marks ) : 1, raised ? kept : 1 );
	int32_t index = t.fields.count ( );
	field& made = t.fields.emplace ( );

	made.name = named.name;
	made.type = named.type;
	made.record = record_index;
	made.required = required;
	made.align = packed || ( aliased && !raised ) ? natural : 0;
	made.place = named.place;
	made.access = t.records [ record_index ].access;
	made.is_mutable = given.is_mutable;
	made.is_bits = is_bits;
	made.overlaps = ( marks.flags & READ_OVERLAPS ) != 0;
	made.bits.count = width;
	t.records [ record_index ].placed.push ( index );

	if ( named.name < 0 )
		return;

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

void code::declarations_friend ( translation& t, specifiers& given ) {

	declarator named;
	int32_t members = t.current;
	int32_t record_index = t.scopes [ members ].entity;

	if ( read_take_mark ( t, ";" ) ) {

		if ( types_is_record ( t.types, given.type ) )
			t.records [ record_index ].friends.emplace ( ).record = types_at ( t.types, types_unqualified ( t.types, given.type ) ).entity;

		return;

	}

	if ( !declarations_declarator ( t, given.type, named, false ) || types_kind ( t.types, named.type ) != type_kind::FUNCTION ) {

		read_skip_statement ( t );

		return;

	}

	permission_befriend ( t, record_index, named.scope >= 0 ? named.scope : scopes_enclosing_namespace ( t, members ), named.name, named.has_arguments ? 0 : named.type, false );

	if ( named.scope >= 0 || named.has_arguments ) {

		read_skip_statement ( t );

		return;

	}

	int32_t instantiating = t.instantiating;

	given.friend_scope = members;
	given.is_inline = given.is_inline || read_mark ( t, "{" );
	t.current = scopes_enclosing_namespace ( t, members );
	t.instantiating = -1;
	declarations_function ( t, given, named, -1 );
	t.current = members;
	t.instantiating = instantiating;

	if ( !named.has_body )
		read_expect ( t, ";" );

}

void code::declarations_twice ( translation& t, int32_t name, int32_t place ) {

	stock::writer message;

	message.add ( "the field " ).add ( names_letters ( t.names, name ) ).add ( " is declared twice" );
	read_problem ( t, place, message );

}

void code::declarations_anonymous ( translation& t, int32_t record_index, int32_t type, int32_t place ) {

	const record made = t.records [ types_at ( t.types, types_unqualified ( t.types, type ) ).entity ];
	int32_t holder = t.fields.count ( );
	stock::list < int32_t > named = made.fields;
	field whole;

	named.add ( made.aliases.data ( ), made.aliases.count ( ) );
	whole.type = type;
	whole.record = record_index;
	whole.place = place;
	whole.access = t.records [ record_index ].access;
	t.fields.push ( whole );
	t.records [ record_index ].fields.push ( holder );
	t.records [ record_index ].placed.push ( holder );

	for ( int32_t inner : named ) {

		field alias = t.fields [ inner ];

		if ( alias.name < 0 )
			continue;

		if ( scopes_field ( t, record_index, alias.name ) >= 0 )
			declarations_twice ( t, alias.name, alias.place );

		alias.record = record_index;
		alias.access = whole.access;
		alias.holder = holder;
		alias.inner = inner;

		int32_t declared = scopes_declare ( t, t.records [ record_index ].members, alias.name, symbol_kind::FIELD );

		t.symbols [ declared ].entity = t.fields.count ( );
		t.symbols [ declared ].type = alias.type;
		t.records [ record_index ].aliases.push ( t.fields.count ( ) );
		t.fields.push ( alias );

	}

}

void code::declarations_anonymous_local ( translation& t, int32_t type ) {

	const record made = t.records [ types_at ( t.types, types_unqualified ( t.types, type ) ).entity ];
	int32_t whole = lower_slot ( t, made.size, made.align );
	stock::list < int32_t > named = made.fields;

	named.add ( made.aliases.data ( ), made.aliases.count ( ) );

	for ( int32_t index : named ) {

		const field member = t.fields [ index ];
		variable one;

		if ( member.name < 0 )
			continue;

		one.name = member.name;
		one.type = member.type;
		one.emission = t.emit;
		one.place = member.place;
		one.bits = member.bits;
		one.address = lower_offset ( t, whole, member.offset );

		int32_t declared = scopes_declare ( t, t.current, member.name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = t.variables.count ( );
		t.symbols [ declared ].type = member.type;
		t.variables.push ( one );

	}

}

bool code::declarations_is_anonymous ( translation& t, const specifiers& given ) {

	return given.defined_type && types_is_record ( t.types, given.type ) && t.records [ types_at ( t.types, types_unqualified ( t.types, given.type ) ).entity ].name < 0;

}

void code::declarations_anonymous_static ( translation& t, const specifiers& given, void ( *declare ) ( translation& t, const specifiers& given, declarator& named ) ) {

	const record made = t.records [ types_at ( t.types, types_unqualified ( t.types, given.type ) ).entity ];
	stock::list < int32_t > held = made.fields;
	stock::writer whole;
	declarator named;

	held.add ( made.aliases.data ( ), made.aliases.count ( ) );

	for ( int32_t index : held )
		if ( whole.size ( ) == 0 && t.fields [ index ].name >= 0 )
			whole.add ( names_letters ( t.names, t.fields [ index ].name ) ).add ( ".whole" );

	if ( whole.size ( ) == 0 )
		return;

	named.name = names_intern ( t.names, whole.get ( ), whole.size ( ) );
	named.type = given.type;
	named.place = t.at;
	declare ( t, given, named );

	int32_t found = scopes_head ( t, t.current, named.name );

	if ( found < 0 || t.symbols [ found ].kind != symbol_kind::VARIABLE )
		return;

	for ( int32_t index : held ) {

		const field member = t.fields [ index ];
		variable one = t.variables [ t.symbols [ found ].entity ];

		if ( member.name < 0 )
			continue;

		one.name = member.name;
		one.type = member.type;
		one.place = member.place;
		one.within = t.symbols [ found ].entity;
		one.within_field = index;

		int32_t declared = scopes_declare ( t, t.current, member.name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = t.variables.count ( );
		t.symbols [ declared ].type = member.type;
		t.variables.push ( one );

	}

}

bool code::declarations_each ( translation& t, int32_t holder, bool ( *read_one ) ( translation& t, int32_t holder ) ) {

	for ( ;; ) {

		int32_t start = t.at;
		int32_t end = start;
		pack_expansion packs;

		while ( !piece_mark ( t.tokens [ end ], "," ) && !piece_mark ( t.tokens [ end ], "{" ) && !piece_mark ( t.tokens [ end ], ")" ) && !piece_mark ( t.tokens [ end ], ";" ) && ( !piece_mark ( t.tokens [ end ], "..." ) || templates_indexed ( t, end ) ) && t.tokens [ end ].kind != token_kind::END )
			end = ( piece_mark ( t.tokens [ end ], "<" ) ? read_angle_close ( t, end ) : piece_mark ( t.tokens [ end ], "(" ) || piece_mark ( t.tokens [ end ], "[" ) ? read_close_of ( t, end ) : end ) + 1;

		if ( !piece_mark ( t.tokens [ end ], "..." ) ) {

			if ( !read_one ( t, holder ) )
				return false;

		} else if ( !templates_expansion ( t, start, end, end, packs ) ) {

			read_problem ( t, start, "... needs a parameter pack to expand" );

			return false;

		} else {

			for ( int32_t k = 0; k < packs.length; k++ ) {

				templates_element_begin ( t, packs, k );
				t.at = start;

				bool fine = read_one ( t, holder );

				templates_element_end ( t, packs );

				if ( !fine )
					return false;

			}

			t.at = end + 1;

		}

		if ( !read_take_mark ( t, "," ) )
			return true;

	}

}

bool code::declarations_unsure ( const translation& t, int32_t first, int32_t end ) {

	for ( int32_t i = first; i < end; i++ ) {

		if ( t.tokens [ i ].kind != token_kind::NAME || ( i > first && piece_mark ( t.tokens [ i - 1 ], "::" ) ) )
			continue;

		int32_t found = scopes_find ( t, t.current, t.tokens [ i ].name );

		if ( found >= 0 && t.symbols [ found ].scope >= 0 && t.scopes [ t.symbols [ found ].scope ].kind == scope_kind::BINDINGS )
			return true;

	}

	return false;

}

bool code::declarations_base ( translation& t, int32_t record_index ) {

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

	if ( t.records [ base ].is_final ) {

		read_problem ( t, named, "this class is final, so nothing can derive from it" );

		return false;

	}

	t.records [ record_index ].bases.push ( base );
	t.records [ record_index ].base_offsets.push ( 0 );
	t.records [ record_index ].base_virtual.push ( is_virtual ? 1 : 0 );
	t.records [ record_index ].base_access.push ( access );
	t.scopes [ t.records [ record_index ].members ].used.push ( t.records [ base ].members );

	if ( declarations_unsure ( t, named, t.at ) )
		t.scopes [ t.records [ record_index ].members ].unsure.push ( t.records [ base ].members );

	return true;

}