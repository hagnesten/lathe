#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/plain_c/extras/extras.h"
#include "code/compile/front/attached/attached.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/comparisons/comparisons.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/templated/templated.h"
#include "code/compile/front/declarations/units/units.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/plain_c/rules/rules.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::declarations_borrowed ( translation& t, int32_t scope, int32_t name, int32_t type, uint32_t object_flags ) {

	for ( int32_t walk = scopes_head ( t, scope, name ); walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol& one = t.symbols [ walk ];

		if ( one.kind != symbol_kind::FUNCTION || one.scope != scope )
			continue;

		const function& made = t.functions [ one.entity ];

		if ( made.record != t.scopes [ scope ].entity && made.type == type && ( made.flags & FUNCTION_OBJECT ) == object_flags )
			return walk;

	}

	return -1;

}

void code::declarations_check_object ( translation& t, const specifiers& given, const declarator& named, int32_t record ) {

	if ( named.object_flags == 0 )
		return;

	if ( ( named.object_flags & FUNCTION_SELF ) == 0 ) {

		if ( record < 0 )
			read_problem ( t, named.place, "only member functions can be followed by const, volatile, & or &&" );

		return;

	}

	if ( record < 0 )
		read_problem ( t, named.place, "only a member function can take its object as a parameter" );
	else if ( given.is_static || given.is_virtual || named.is_static )
		read_problem ( t, named.place, "a function that takes its object as a parameter cannot be static or virtual" );
	else if ( named.object_flags != FUNCTION_SELF || named.changes )
		read_problem ( t, named.place, "const, volatile, &, && and mutable belong to the object parameter of this function" );

}

int32_t code::declarations_find_function ( translation& t, int32_t scope, int32_t name, int32_t type, uint32_t object_flags, const token_span& needs ) {

	for ( int32_t walk = scopes_head ( t, scope, name ); walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol& one = t.symbols [ walk ];

		if ( one.kind != symbol_kind::FUNCTION || one.scope != scope || !attached_joins ( t, walk ) )
			continue;

		const function& made = t.functions [ one.entity ];

		if ( t.scopes [ scope ].kind == scope_kind::RECORD && made.record != t.scopes [ scope ].entity )
			continue;

		if ( made.type == type && ( made.flags & FUNCTION_OBJECT ) == object_flags && concepts_same ( t, made.needs, needs ) )
			return one.entity;

	}

	return -1;

}

bool code::declarations_copies_own ( translation& t, int32_t record, const declarator& named ) {

	const type_entry shape = types_at ( t.types, named.type );

	return ( named.special == FUNCTION_CONSTRUCTOR || named.name == names_intern ( t.names, "operator=" ) ) && shape.count == 1 && convert_same_unqualified ( t, types_referred ( t.types, t.types.lists [ shape.first ] ), t.records [ record ].type );

}

int32_t code::declarations_function ( translation& t, const specifiers& given, declarator& named, int32_t record_index ) {

	attribute_set marks = given.marks;
	int32_t scope = t.current;
	int32_t record = record_index;
	int32_t context = t.current;
	bool instantiating = t.instantiating >= 0;
	uint8_t qualifiers = types_at ( t.types, named.type ).qualifiers;

	read_join ( marks, named.marks );

	if ( qualifiers != 0 ) {

		named.object_flags |= ( qualifiers & TYPES_CONST ? FUNCTION_CONST : 0 ) | ( qualifiers & TYPES_VOLATILE ? FUNCTION_VOLATILE : 0 ) | ( qualifiers & TYPES_ON_LVALUE ? FUNCTION_ON_LVALUE : 0 ) | ( qualifiers & TYPES_ON_TEMPORARY ? FUNCTION_ON_TEMPORARY : 0 );
		named.no_throw = named.no_throw || ( qualifiers & TYPES_NOEXCEPT );
		named.type = types_function_as ( t.types, named.type, qualifiers & TYPES_VECTOR_CALL );

	}

	int32_t matched = t.replaces_member && !instantiating ? templated_matching ( t, named ) : -1;

	if ( matched >= 0 ) {

		const function& chosen = t.functions [ matched ];

		named.template_index = chosen.template_index;
		named.has_arguments = true;
		named.arguments.clear ( );
		named.arguments.add ( t.types.arguments.data ( ) + chosen.arguments_first, chosen.arguments_count );

	}

	bool specializing = named.template_index >= 0 && named.has_arguments;

	if ( instantiating ) {

		record = t.templates [ t.instantiating ].record;
		scope = scopes_template_home ( t, t.instantiating );
		context = t.current;

	} else if ( named.scope >= 0 ) {

		scope = named.scope;
		record = t.scopes [ scope ].kind == scope_kind::RECORD ? t.scopes [ scope ].entity : -1;
		context = scope;

	}

	uint32_t flags = 0;

	if ( given.is_inline || given.is_constexpr || ( marks.flags & READ_INLINE ) || ( record >= 0 && scopes_templated ( t, record ) ) )
		flags |= FUNCTION_INLINE;

	if ( given.is_constexpr || ( marks.flags & READ_ALLOCATOR ) )
		flags |= FUNCTION_CONSTEXPR;

	if ( given.is_consteval || named.is_consteval )
		flags |= FUNCTION_CONSTEVAL;

	if ( given.is_extern_c )
		flags |= FUNCTION_EXTERN_C;

	if ( marks.flags & READ_EXPORT )
		flags |= FUNCTION_EXPORT;

	if ( marks.flags & READ_IMPORT )
		flags |= FUNCTION_IMPORT;

	if ( ( marks.flags & READ_USED ) || ( t.c_year > 0 && given.is_inline && given.is_extern ) )
		flags |= FUNCTION_USED;

	if ( marks.flags & READ_NAKED )
		flags |= FUNCTION_NAKED;

	if ( marks.flags & READ_NO_BUILTIN )
		flags |= FUNCTION_NO_BUILTIN;

	if ( ( given.is_static && record < 0 ) || ( !given.is_extern_c && ( linkage_internal_scope ( t, record >= 0 ? t.records [ record ].members : scope ) || linkage_internal_type ( t, named.type ) ) ) )
		flags |= FUNCTION_INTERNAL;

	if ( instantiating && linkage_internal_arguments ( t, t.types.arguments.data ( ) + t.instantiating_first, t.instantiating_count ) )
		flags |= FUNCTION_INTERNAL;

	if ( specializing && linkage_internal_arguments ( t, named.arguments.data ( ), named.arguments.count ( ) ) )
		flags |= FUNCTION_INTERNAL;

	if ( ( given.is_static || ( specializing && t.templates [ named.template_index ].is_static ) || ( named.object_flags & FUNCTION_SELF ) || dynamic_is_allocation ( t, named.name ) ) && record >= 0 )
		flags |= FUNCTION_STATIC;

	if ( named.no_throw )
		flags |= FUNCTION_NOEXCEPT;

	if ( given.is_virtual && record >= 0 )
		flags |= FUNCTION_VIRTUAL;

	if ( record >= 0 && t.records [ record ].is_interface ) {

		if ( ( flags & FUNCTION_STATIC ) || named.special != 0 )
			read_problem ( t, named.place, "an __interface holds no static functions, constructors or destructor" );

		flags |= FUNCTION_VIRTUAL | FUNCTION_PURE;

	}

	if ( given.is_virtual && record < 0 )
		read_problem ( t, named.place, "only member functions can be virtual" );

	flags |= ( record >= 0 ? named.object_flags : 0 ) | named.virtual_flags;

	if ( names_letters ( t.names, named.name ) [ 0 ] == 'o' && stock::starts ( names_letters ( t.names, named.name ), "operator" ) && names_size ( t.names, named.name ) > 8 && !( names_letters ( t.names, named.name ) [ 8 ] == '_' || ( names_letters ( t.names, named.name ) [ 8 ] >= 'a' && names_letters ( t.names, named.name ) [ 8 ] <= 'z' ) ) )
		flags |= FUNCTION_OPERATOR;

	declarations_check_object ( t, given, named, record );

	if ( instantiating || specializing )
		flags |= FUNCTION_INLINE;

	if ( specializing && !instantiating )
		flags = ( flags & ~FUNCTION_INLINE ) | FUNCTION_SPECIALIZED | ( given.is_inline || given.is_constexpr ? FUNCTION_INLINE : 0u );

	int32_t existing = -1;
	stock::list < template_argument > arguments;

	if ( specializing ) {

		if ( !t.templates [ named.template_index ].is_function ) {

			read_problem ( t, named.place, "expected a function template here" );

			return -1;

		}

		arguments = named.arguments;

		for ( int32_t i = 0; i < arguments.count ( ); i++ )
			if ( templates_unsettled ( arguments [ i ].kind ) && !templates_settle_value ( t, named.template_index, i, arguments, arguments [ i ], named.place ) )
				return -1;

		int32_t key = types_template_id ( t.types, named.template_index, arguments.data ( ), arguments.count ( ) );

		existing = stock::lookup_find ( t.instances, static_cast < uint64_t > ( key ) );

		if ( existing < 0 ) {

			existing = t.functions.count ( );
			t.functions.emplace ( );
			stock::lookup_set ( t.instances, static_cast < uint64_t > ( key ), existing );

		}

		scope = scopes_template_home ( t, named.template_index );
		record = t.templates [ named.template_index ].record;

	} else if ( instantiating ) {

		existing = t.instantiated;

	} else {

		existing = t.c_year > 0 ? c_find_function ( t, scope, named.name ) : declarations_find_function ( t, scope, named.name, named.type, named.object_flags, named.needs );

		if ( existing >= 0 && t.c_year > 0 && !c_declare_again ( t, existing, given, named ) )
			return -1;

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

	bool fresh = existing < 0 || ( specializing && ( t.functions [ existing ].flags & FUNCTION_SPECIALIZED ) == 0 );
	int32_t index = existing >= 0 ? existing : t.functions.count ( );

	if ( existing < 0 )
		t.functions.emplace ( );

	if ( !named.label.empty ( ) )
		t.functions [ index ].label = named.label;

	if ( fresh ) {

		function& made = t.functions [ index ];

		made.name = named.name;
		made.scope = scope;
		made.context = record >= 0 && !instantiating && !specializing ? t.records [ record ].members : context;
		made.defaults_context = made.context;
		made.record = record;
		made.type = named.type;
		made.flags = flags;
		made.place = named.place;
		made.parameters_first = named.parameters_first;
		made.noexcept_first = named.noexcept_first;
		made.needs = instantiating || specializing ? token_span ( ) : named.needs;
		made.parameter_names = named.parameter_names;
		made.parameter_types = named.parameter_types;
		made.spelled_types = named.spelled_types;
		made.spelled_result = types_at ( t.types, named.type ).base;
		made.defaults_first = named.defaults_first;
		made.defaults_end = named.defaults_end;
		made.packs = named.packs;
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

			int32_t declared = record >= 0 ? declarations_borrowed ( t, scope, named.name, named.type, named.object_flags ) : -1;

			if ( declared < 0 )
				declared = scopes_declare ( t, scope, named.name, symbol_kind::FUNCTION );

			t.symbols [ declared ].entity = index;
			t.symbols [ declared ].type = named.type;
			t.symbols [ declared ].friend_of = given.is_friend ? scopes_record_of ( t, given.friend_scope ) : -1;

			if ( record >= 0 && named.special == 0 && declarations_copies_own ( t, record, named ) && !( read_mark ( t, "=" ) && read_is ( t, KEYWORD_DEFAULT, 1 ) ) )
				t.records [ record ].user_assign = true;

		}

	} else {

		function& made = t.functions [ index ];

		bool outside = t.c_year > 0 && ( made.flags & ( FUNCTION_INLINE | FUNCTION_INTERNAL ) ) == 0;

		made.flags |= flags & ( FUNCTION_EXPORT | FUNCTION_USED | FUNCTION_NAKED | FUNCTION_NO_BUILTIN | FUNCTION_NOEXCEPT | ( outside ? 0u : FUNCTION_INLINE ) );
		made.flags &= ~FUNCTION_IMPLICIT;

		for ( int32_t walk = instantiating || given.is_friend ? -1 : scopes_head ( t, scope, named.name ); walk >= 0; walk = t.symbols [ walk ].next )
			if ( t.symbols [ walk ].kind == symbol_kind::FUNCTION && t.symbols [ walk ].entity == index ) {

				t.symbols [ walk ].friend_of = -1;
				attached_again ( t, walk );

			}

		if ( ( flags & FUNCTION_EXTERN_C ) && ( made.flags & FUNCTION_EXTERN_C ) == 0 )
			read_problem ( t, named.place, "this function was declared before without extern \"C\"" );

		for ( int32_t i = 0; i < named.defaults_first.count ( ) && i < made.defaults_first.count ( ); i++ ) {

			if ( named.defaults_first [ i ] < 0 )
				continue;

			if ( made.defaults_first [ i ] >= 0 )
				read_problem ( t, named.defaults_first [ i ], "a default argument is given twice" );

			made.defaults_first [ i ] = named.defaults_first [ i ];
			made.defaults_end [ i ] = named.defaults_end [ i ];

		}

	}

	if ( marks.flags & READ_NO_INLINE )
		t.functions [ index ].apart = true;

	if ( marks.tags >= 0 )
		t.functions [ index ].tags = marks.tags;

	if ( instantiating )
		t.instantiated = index;

	if ( read_take_mark ( t, "=" ) ) {

		if ( read_take ( t, KEYWORD_DELETE ) ) {

			t.functions [ index ].flags |= FUNCTION_DELETED;

			if ( read_take_mark ( t, "(" ) ) {

				t.functions [ index ].reason = declarations_message ( t );
				read_expect ( t, ")" );

			}

		} else if ( read_take ( t, KEYWORD_DEFAULT ) ) {

			bool earlier = ( t.functions [ index ].flags & FUNCTION_DEFAULTED ) != 0;

			t.functions [ index ].flags |= FUNCTION_DEFAULTED;

			if ( comparisons_mark ( t, index ) == 0 && named.scope >= 0 && !earlier && t.functions [ index ].record >= 0 ) {

				t.functions [ index ].flags = ( t.functions [ index ].flags & ~FUNCTION_DEFAULTED ) | FUNCTION_DEFINED;
				t.functions [ index ].completed = true;
				t.functions [ index ].place = named.place;

				if ( ( t.functions [ index ].flags & FUNCTION_INLINE ) == 0 && !t.pattern )
					calls_request ( t, index, named.place );

			}

			if ( comparisons_mark ( t, index ) != 0 ) {

				t.functions [ index ].flags |= FUNCTION_CONSTEXPR | ( named.scope < 0 ? FUNCTION_INLINE : 0u );
				comparisons_check ( t, index );

			}

		}
		else if ( read_peek ( t ).kind == token_kind::NUMBER && read_peek ( t ).size == 1 && read_peek ( t ).letters [ 0 ] == '0' && ( ( t.functions [ index ].flags & FUNCTION_VIRTUAL ) || ( t.functions [ index ].record >= 0 && !t.records [ t.functions [ index ].record ].bases.empty ( ) ) ) ) {

			t.at++;
			t.functions [ index ].flags |= FUNCTION_PURE;

		} else
			read_problem ( t, t.at, "only = delete, = default and = 0 on a virtual function can follow a function here" );

		return index;

	}

	bool tried = named.tried || read_take ( t, KEYWORD_TRY );

	extras_function ( t, index, marks );

	if ( !read_mark ( t, "{" ) )
		return index;

	bool inside = record >= 0 && named.scope < 0 && !attached_member ( t, record );
	bool elsewhere = attached_elsewhere ( t, t.at ) && !t.pattern && !instantiating && !inside && !( record >= 0 && scopes_templated ( t, record ) );

	if ( elsewhere && closures_has_auto ( t, types_at ( t.types, t.functions [ index ].type ).base ) )
		t.functions [ index ].flags |= FUNCTION_INTERNAL;

	if ( elsewhere && ( t.functions [ index ].flags & ( FUNCTION_INLINE | FUNCTION_INTERNAL ) ) == 0 ) {

		read_skip_body ( t );
		named.has_body = true;

		return index;

	}

	if ( ( t.functions [ index ].flags & FUNCTION_DEFINED ) && !( t.replaces_member && !t.functions [ index ].emitted ) ) {

		stock::writer message;

		message.add ( names_letters ( t.names, named.name ) ).add ( " is defined twice" );
		read_problem ( t, named.place, message );

	}

	function& made = t.functions [ index ];

	made.body_first = t.at;
	made.flags = ( made.flags & ~FUNCTION_IMPORT ) | FUNCTION_DEFINED | ( tried ? FUNCTION_TRY : 0u );

	if ( inside )
		made.flags |= FUNCTION_INLINE;

	made.parameter_names = named.parameter_names;
	made.parameter_types = named.parameter_types;
	made.packs = named.packs;
	made.place = named.place;

	if ( instantiating )
		made.context = context;
	else if ( given.is_friend )
		made.context = given.friend_scope;
	else
		made.context = named.scope >= 0 ? declarations_inside ( t, named.scope ) : made.context;

	if ( !marks.section.empty ( ) )
		made.section = marks.section;

	if ( specializing )
		made.context = record >= 0 ? t.records [ record ].members : scope;

	read_skip_body ( t );
	t.functions [ index ].body_end = t.at;
	named.has_body = true;

	if ( ( ( t.functions [ index ].flags & FUNCTION_INLINE ) == 0 || ( t.functions [ index ].flags & ( FUNCTION_EXPORT | FUNCTION_USED ) ) != 0 ) && !t.pattern && !elsewhere )
		calls_request ( t, index, t.functions [ index ].place );

	return index;

}