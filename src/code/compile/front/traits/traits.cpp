#include "code/compile/front/traits/traits.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/members/members.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/rtti/rtti.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/types/types.h"

constinit const code::trait code::traits_known [ TRAITS_COUNT ] = {

	{ "__is_constructible", trait_kind::CONSTRUCTIBLE },
	{ "__is_nothrow_constructible", trait_kind::CONSTRUCTIBLE, trait_degree::NOTHROW },
	{ "__is_trivially_constructible", trait_kind::CONSTRUCTIBLE, trait_degree::TRIVIAL },
	{ "__is_assignable", trait_kind::ASSIGNABLE },
	{ "__is_nothrow_assignable", trait_kind::ASSIGNABLE, trait_degree::NOTHROW },
	{ "__is_trivially_assignable", trait_kind::ASSIGNABLE, trait_degree::TRIVIAL },
	{ "__is_destructible", trait_kind::DESTRUCTIBLE },
	{ "__is_nothrow_destructible", trait_kind::DESTRUCTIBLE, trait_degree::NOTHROW },
	{ "__is_trivially_destructible", trait_kind::DESTRUCTIBLE, trait_degree::TRIVIAL },
	{ "__has_trivial_destructor", trait_kind::DESTRUCTIBLE, trait_degree::TRIVIAL },
	{ "__has_trivial_constructor", trait_kind::CONSTRUCTIBLE, trait_degree::TRIVIAL },
	{ "__has_nothrow_constructor", trait_kind::CONSTRUCTIBLE, trait_degree::NOTHROW },
	{ "__is_convertible", trait_kind::CONVERTIBLE },
	{ "__is_convertible_to", trait_kind::CONVERTIBLE },
	{ "__is_nothrow_convertible", trait_kind::CONVERTIBLE, trait_degree::NOTHROW },
	{ "__is_base_of", trait_kind::BASE_OF },
	{ "__is_pointer_interconvertible_base_of", trait_kind::ADDRESS_BASE_OF },
	{ "__is_layout_compatible", trait_kind::LAYOUT },
	{ "__is_same", trait_kind::SAME },
	{ "__is_same_as", trait_kind::SAME },
	{ "__is_enum", trait_kind::ENUM },
	{ "__is_scoped_enum", trait_kind::SCOPED_ENUM },
	{ "__is_class", trait_kind::CLASS },
	{ "__is_union", trait_kind::UNION },
	{ "__is_empty", trait_kind::EMPTY },
	{ "__is_final", trait_kind::FINAL },
	{ "__is_aggregate", trait_kind::AGGREGATE },
	{ "__is_polymorphic", trait_kind::POLYMORPHIC },
	{ "__is_abstract", trait_kind::ABSTRACT },
	{ "__has_virtual_destructor", trait_kind::VIRTUAL_DESTRUCTOR },
	{ "__is_standard_layout", trait_kind::STANDARD_LAYOUT },
	{ "__is_trivially_copyable", trait_kind::COPYABLE },
	{ "__is_trivial", trait_kind::TRIVIAL },
	{ "__is_pod", trait_kind::PLAIN },
	{ "__is_literal", trait_kind::LITERAL },
	{ "__is_literal_type", trait_kind::LITERAL },
	{ "__has_unique_object_representations", trait_kind::UNIQUE_BYTES },
	{ "__is_void", trait_kind::VOID },
	{ "__is_integral", trait_kind::INTEGRAL },
	{ "__is_floating_point", trait_kind::FLOATING },
	{ "__is_arithmetic", trait_kind::ARITHMETIC },
	{ "__is_nullptr", trait_kind::NULL_POINTER },
	{ "__is_fundamental", trait_kind::FUNDAMENTAL },
	{ "__is_compound", trait_kind::COMPOUND },
	{ "__is_scalar", trait_kind::SCALAR },
	{ "__is_object", trait_kind::OBJECT },
	{ "__is_pointer", trait_kind::POINTER },
	{ "__is_member_pointer", trait_kind::MEMBER_POINTER },
	{ "__is_member_object_pointer", trait_kind::MEMBER_OBJECT },
	{ "__is_member_function_pointer", trait_kind::MEMBER_FUNCTION },
	{ "__is_lvalue_reference", trait_kind::LVALUE_REFERENCE },
	{ "__is_rvalue_reference", trait_kind::RVALUE_REFERENCE },
	{ "__is_reference", trait_kind::REFERENCE },
	{ "__is_array", trait_kind::ARRAY },
	{ "__is_bounded_array", trait_kind::SIZED_ARRAY },
	{ "__is_unbounded_array", trait_kind::UNSIZED_ARRAY },
	{ "__is_function", trait_kind::FUNCTION },
	{ "__is_const", trait_kind::CONST },
	{ "__is_volatile", trait_kind::VOLATILE },
	{ "__is_signed", trait_kind::SIGNED },
	{ "__is_unsigned", trait_kind::UNSIGNED }

};

const code::trait* code::traits_named ( int32_t name ) {

	int32_t first = KEYWORD_COUNT + SUPPLIED_COUNT;

	return name >= first && name < first + TRAITS_COUNT ? &traits_known [ name - first ] : nullptr;

}

bool code::traits_read_type ( translation& t, int32_t ) {

	int32_t type = declarations_type_id ( t );

	t.asked_types.push ( type );

	return type != 0;

}

code::operand code::traits_ask ( translation& t, const trait& asked ) {

	int32_t place = t.at;
	int32_t before = t.asked_types.count ( );
	bool angle = t.in_angle;
	bool pairs = asked.kind == trait_kind::ASSIGNABLE || asked.kind == trait_kind::CONVERTIBLE || asked.kind == trait_kind::BASE_OF || asked.kind == trait_kind::ADDRESS_BASE_OF || asked.kind == trait_kind::LAYOUT || asked.kind == trait_kind::SAME;

	t.at += 2;
	t.in_angle = false;

	bool fine = declarations_each ( t, -1, traits_read_type );
	stock::list < int32_t > types;

	types.add ( t.asked_types.data ( ) + before, t.asked_types.count ( ) - before );
	t.asked_types.cut ( before );
	t.in_angle = angle;

	if ( !fine ) {

		read_skip_to ( t, ")" );
		read_expect ( t, ")" );

		return expressions_bad ( );

	}

	if ( !read_expect ( t, ")" ) )
		return expressions_bad ( );

	if ( asked.kind == trait_kind::CONSTRUCTIBLE ? types.empty ( ) : types.count ( ) != ( pairs ? 2 : 1 ) ) {

		stock::writer message;

		message.add ( asked.name ).add ( pairs ? " takes two types" : asked.kind == trait_kind::CONSTRUCTIBLE ? " takes a type and those of its arguments" : " takes one type" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	bool answer = false;

	if ( pairs || asked.kind == trait_kind::CONSTRUCTIBLE ) {

		answer = traits_pair ( t, asked, types.data ( ), types.count ( ), place );

	} else if ( asked.kind == trait_kind::DESTRUCTIBLE ) {

		answer = traits_degree ( possible_destroy ( t, types [ 0 ] ), asked.degree );

	} else if ( asked.kind >= trait_kind::VOID ) {

		answer = traits_category ( t, asked.kind, types [ 0 ] );

	} else {

		answer = traits_class ( t, asked.kind, types [ 0 ], place );

	}

	return convert_bool ( answer );

}

bool code::traits_degree ( const possible_answer& found, trait_degree degree ) {

	return found.holds && ( degree != trait_degree::NOTHROW || !found.throws ) && ( degree != trait_degree::TRIVIAL || found.trivial );

}

bool code::traits_pair ( translation& t, const trait& asked, const int32_t* types, int32_t count, int32_t place ) {

	const type_entry first = types_at ( t.types, types [ 0 ] );

	if ( asked.kind == trait_kind::SAME )
		return types [ 0 ] == types [ 1 ];

	if ( asked.kind == trait_kind::LAYOUT )
		return traits_same_layout ( t, types [ 0 ], types [ 1 ] );

	if ( asked.kind == trait_kind::BASE_OF || asked.kind == trait_kind::ADDRESS_BASE_OF ) {

		const type_entry second = types_at ( t.types, types [ 1 ] );

		if ( first.kind != type_kind::RECORD || second.kind != type_kind::RECORD || t.records [ first.entity ].is_union || t.records [ second.entity ].is_union )
			return false;

		if ( first.entity == second.entity )
			return true;

		return scopes_complete ( t, types [ 1 ], place ) && scopes_is_base ( t, second.entity, first.entity ) && ( asked.kind == trait_kind::BASE_OF || traits_standard_layout ( t, types [ 1 ] ) );

	}

	stock::list < operand > values;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( i > 0 && types_kind ( t.types, types [ i ] ) == type_kind::VOID )
			return first.kind == type_kind::VOID && asked.kind == trait_kind::CONVERTIBLE;

		if ( types_is_record ( t.types, types_referred ( t.types, types [ i ] ) ) && !scopes_complete ( t, types_referred ( t.types, types [ i ] ), place ) )
			return false;

		values.push ( possible_value ( t, types [ i ] ) );

	}

	if ( asked.kind == trait_kind::CONSTRUCTIBLE )
		return traits_degree ( possible_construct ( t, types [ 0 ], values.data ( ) + 1, count - 1, place ), asked.degree );

	if ( asked.kind == trait_kind::ASSIGNABLE )
		return traits_degree ( possible_assign ( t, values [ 0 ], values [ 1 ], place ), asked.degree );

	return first.kind != type_kind::VOID && traits_degree ( possible_convert ( t, values [ 0 ], types [ 1 ], place ), asked.degree );

}

bool code::traits_class ( translation& t, trait_kind kind, int32_t type, int32_t place ) {

	const type_entry one = types_at ( t.types, type );
	bool is_record = one.kind == type_kind::RECORD;

	if ( kind == trait_kind::ENUM )
		return one.kind == type_kind::ENUM;

	if ( kind == trait_kind::SCOPED_ENUM )
		return one.kind == type_kind::ENUM && t.enums [ one.entity ].scoped;

	if ( kind == trait_kind::CLASS || kind == trait_kind::UNION )
		return is_record && !broad_vectors_as_value ( t, type ) && t.records [ one.entity ].is_union == ( kind == trait_kind::UNION );

	if ( is_record && !scopes_complete ( t, type, place ) )
		return false;

	switch ( kind ) {

		case trait_kind::EMPTY: return is_record && !t.records [ one.entity ].is_union && scopes_empty ( t, one.entity );
		case trait_kind::FINAL: return is_record && t.records [ one.entity ].is_final;
		case trait_kind::AGGREGATE: return one.kind == type_kind::ARRAY || ( is_record && traits_aggregate ( t, one.entity ) );
		case trait_kind::POLYMORPHIC: return is_record && rtti_polymorphic ( t, one.entity );
		case trait_kind::ABSTRACT: return is_record && dynamic_abstract ( t, one.entity );
		case trait_kind::STANDARD_LAYOUT: return traits_standard_layout ( t, type );
		case trait_kind::LITERAL: return traits_literal ( t, type );
		case trait_kind::UNIQUE_BYTES: return traits_unique_bytes ( t, type );

		case trait_kind::VIRTUAL_DESTRUCTOR: return is_record && traits_virtual_destructor ( t, one.entity );
		case trait_kind::COPYABLE: return traits_copyable ( t, type, place );

		default: {

			possible_answer made = possible_default ( t, types_unqualified ( t.types, type ), place );

			return made.holds && made.trivial && traits_copyable ( t, type, place ) && ( kind == trait_kind::TRIVIAL || traits_standard_layout ( t, type ) );

		}

	}

}

bool code::traits_virtual_destructor ( translation& t, int32_t record_index ) {

	int32_t destructor = cleanup_destructor ( t, record_index );

	if ( destructor >= 0 && ( t.functions [ destructor ].flags & FUNCTION_VIRTUAL ) )
		return true;

	for ( int32_t base : t.records [ record_index ].bases )
		if ( traits_virtual_destructor ( t, base ) )
			return true;

	return false;

}

bool code::traits_copyable ( translation& t, int32_t type, int32_t place ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return traits_copyable ( t, one.base, place );

	if ( one.kind != type_kind::RECORD )
		return one.kind != type_kind::VOID && one.kind != type_kind::FUNCTION && !types_is_reference ( t.types, type );

	bool any = false;
	int32_t plain = types_unqualified ( t.types, type );
	operand given = possible_value ( t, plain );

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t declared = i == 0 ? initialize_constructors ( t, plain ) : scopes_head ( t, t.records [ one.entity ].members, names_intern ( t.names, "operator=" ) );
		own_kinds own = possible_declared ( t, one.entity, declared );

		given.lvalue = true;
		given.type = types_qualified ( t.types, plain, TYPES_CONST );

		possible_answer copied = possible_copy ( t, plain, given, i == 1, place );

		given.type = plain;

		if ( !copied.holds )
			copied = possible_copy ( t, plain, given, i == 1, place );

		given.lvalue = false;

		possible_answer moved = own.copies && !own.moves ? copied : possible_copy ( t, plain, given, i == 1, place );

		if ( ( copied.holds && !copied.trivial ) || ( moved.holds && !moved.trivial ) )
			return false;

		any = any || copied.holds || moved.holds;

	}

	possible_answer destroyed = possible_destroy ( t, plain );

	return any && destroyed.holds && destroyed.trivial;

}

bool code::traits_category ( const translation& t, trait_kind kind, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );
	bool is_member = one.kind == type_kind::MEMBER;
	bool is_function = is_member && types_kind ( t.types, one.base ) == type_kind::FUNCTION;
	bool fundamental = types_is_arithmetic ( t.types, type ) || one.kind == type_kind::VOID || one.kind == type_kind::NULLPTR;

	switch ( kind ) {

		case trait_kind::VOID: return one.kind == type_kind::VOID;
		case trait_kind::INTEGRAL: return types_is_integer ( t.types, type );
		case trait_kind::FLOATING: return types_is_floating ( t.types, type );
		case trait_kind::ARITHMETIC: return types_is_arithmetic ( t.types, type );
		case trait_kind::NULL_POINTER: return one.kind == type_kind::NULLPTR;
		case trait_kind::FUNDAMENTAL: return fundamental;
		case trait_kind::COMPOUND: return !fundamental;
		case trait_kind::SCALAR: return types_is_scalar ( t.types, type );
		case trait_kind::OBJECT: return one.kind != type_kind::FUNCTION && one.kind != type_kind::VOID && !types_is_reference ( t.types, type );
		case trait_kind::POINTER: return one.kind == type_kind::POINTER;
		case trait_kind::MEMBER_POINTER: return is_member;
		case trait_kind::MEMBER_OBJECT: return is_member && !is_function;
		case trait_kind::MEMBER_FUNCTION: return is_function;
		case trait_kind::LVALUE_REFERENCE: return one.kind == type_kind::REFERENCE;
		case trait_kind::RVALUE_REFERENCE: return one.kind == type_kind::RVALUE;
		case trait_kind::REFERENCE: return types_is_reference ( t.types, type );
		case trait_kind::ARRAY: return one.kind == type_kind::ARRAY;
		case trait_kind::SIZED_ARRAY: return one.kind == type_kind::ARRAY && one.length >= 0;
		case trait_kind::UNSIZED_ARRAY: return one.kind == type_kind::ARRAY && one.length < 0;
		case trait_kind::FUNCTION: return one.kind == type_kind::FUNCTION;
		case trait_kind::CONST: return types_is_const ( t.types, type );
		case trait_kind::VOLATILE: return ( types_qualifiers ( t.types, type ) & TYPES_VOLATILE ) != 0;
		case trait_kind::SIGNED: return types_is_floating ( t.types, type ) || ( types_is_integer ( t.types, type ) && types_is_signed ( t.types, type ) );
		default: return types_is_integer ( t.types, type ) && !types_is_signed ( t.types, type );

	}

}

void code::traits_fields ( const translation& t, int32_t record_index, stock::list < int32_t >& out ) {

	for ( int32_t base : t.records [ record_index ].bases )
		traits_fields ( t, base, out );

	for ( int32_t index : t.records [ record_index ].fields )
		out.push ( index );

}

int32_t code::traits_field_holders ( const translation& t, int32_t record_index ) {

	int32_t found = t.records [ record_index ].fields.empty ( ) ? 0 : 1;

	for ( int32_t base : t.records [ record_index ].bases )
		found += traits_field_holders ( t, base );

	return found;

}

bool code::traits_same_layout ( translation& t, int32_t a, int32_t b ) {

	int32_t left = types_unqualified ( t.types, a );
	int32_t right = types_unqualified ( t.types, b );
	const type_entry first = types_at ( t.types, left );
	const type_entry second = types_at ( t.types, right );

	if ( left == right )
		return true;

	if ( first.kind != second.kind || ( first.kind != type_kind::ENUM && first.kind != type_kind::RECORD ) )
		return false;

	if ( first.kind == type_kind::ENUM )
		return t.enums [ first.entity ].underlying == t.enums [ second.entity ].underlying;

	if ( t.records [ first.entity ].is_union != t.records [ second.entity ].is_union || !traits_standard_layout ( t, left ) || !traits_standard_layout ( t, right ) )
		return false;

	stock::list < int32_t > ours;
	stock::list < int32_t > theirs;

	traits_fields ( t, first.entity, ours );
	traits_fields ( t, second.entity, theirs );

	if ( ours.count ( ) != theirs.count ( ) )
		return false;

	for ( int32_t index : ours ) {

		const field one = t.fields [ index ];
		int32_t candidates = t.records [ first.entity ].is_union ? theirs.count ( ) : 1;
		int32_t at = 0;

		while ( at < candidates && ( one.bits.count != t.fields [ theirs [ at ] ].bits.count || !traits_same_layout ( t, one.type, t.fields [ theirs [ at ] ].type ) ) )
			at++;

		if ( at == candidates )
			return false;

		theirs.remove ( at );

	}

	return true;

}

bool code::traits_standard_layout ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return traits_standard_layout ( t, one.base );

	if ( one.kind != type_kind::RECORD )
		return one.kind != type_kind::VOID && one.kind != type_kind::FUNCTION && !types_is_reference ( t.types, type );

	const record made = t.records [ one.entity ];

	if ( made.vfptr != ENTITIES_NO_VFPTR || !made.vbases.empty ( ) || traits_field_holders ( t, one.entity ) > 1 )
		return false;

	for ( int32_t base : made.bases )
		if ( !traits_standard_layout ( t, t.records [ base ].type ) )
			return false;

	for ( int32_t index : made.fields )
		if ( t.fields [ index ].access != t.fields [ made.fields [ 0 ] ].access || !traits_standard_layout ( t, t.fields [ index ].type ) )
			return false;

	int32_t first = made.fields.empty ( ) ? -1 : types_unqualified ( t.types, t.fields [ made.fields [ 0 ] ].type );

	return first < 0 || !types_is_record ( t.types, first ) || !scopes_is_base ( t, one.entity, types_at ( t.types, first ).entity );

}

bool code::traits_unique_bytes ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return traits_unique_bytes ( t, one.base );

	if ( one.kind != type_kind::RECORD )
		return types_is_scalar ( t.types, type ) && !types_is_floating ( t.types, type ) && one.kind != type_kind::NULLPTR;

	const record made = t.records [ one.entity ];
	int64_t used = 0;

	if ( !traits_copyable ( t, type, t.at ) )
		return false;

	for ( int32_t base : made.bases ) {

		if ( scopes_empty ( t, base ) )
			continue;

		used += t.records [ base ].size;

		if ( !traits_unique_bytes ( t, t.records [ base ].type ) )
			return false;

	}

	int64_t bits = 0;

	for ( int32_t index : made.fields ) {

		const field member = t.fields [ index ];
		int64_t size = scopes_size ( t, member.type );

		if ( !traits_unique_bytes ( t, member.type ) || ( made.is_union && size != made.size ) )
			return false;

		bits += member.is_bits ? member.bits.count : size * 8;

	}

	return made.is_union ? !made.fields.empty ( ) : used * 8 + bits == made.size * 8 && bits + used > 0;

}

bool code::traits_aggregate ( const translation& t, int32_t record_index ) {

	const record& made = t.records [ record_index ];

	if ( made.user_constructor || made.is_lambda || made.vfptr != ENTITIES_NO_VFPTR || !made.vbases.empty ( ) || !made.table_slots.empty ( ) )
		return false;

	for ( uint8_t access : made.base_access )
		if ( access != ENTITIES_PUBLIC )
			return false;

	for ( int32_t index : made.fields )
		if ( t.fields [ index ].access != ENTITIES_PUBLIC )
			return false;

	return true;

}

bool code::traits_literal ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::ARRAY )
		return traits_literal ( t, one.base );

	if ( one.kind != type_kind::RECORD )
		return one.kind != type_kind::FUNCTION;

	const record made = t.records [ one.entity ];
	int32_t destructor = cleanup_destructor ( t, one.entity );
	bool built = made.is_lambda || !made.user_constructor;
	possible_answer destroyed = possible_destroy ( t, type );

	if ( !made.vbases.empty ( ) || !destroyed.holds || ( !destroyed.trivial && destructor >= 0 && ( t.functions [ destructor ].flags & ( FUNCTION_CONSTEXPR | FUNCTION_DEFAULTED ) ) == 0 ) )
		return false;

	for ( int32_t walk = initialize_constructors ( t, type ); walk >= 0; walk = t.symbols [ walk ].next ) {

		int32_t entity = t.symbols [ walk ].entity;

		if ( t.symbols [ walk ].kind == symbol_kind::TEMPLATE )
			for ( int32_t k = t.templates [ entity ].first; k < t.templates [ entity ].place; k++ )
				built = built || t.tokens [ k ].name == KEYWORD_CONSTEXPR;
		else if ( t.functions [ entity ].flags & FUNCTION_CONSTEXPR )
			built = true;
		else if ( t.functions [ entity ].flags & FUNCTION_DEFAULTED )
			built = built || types_at ( t.types, t.functions [ entity ].type ).count == 0;

	}

	bool any = made.fields.empty ( );

	for ( int32_t base : made.bases )
		built = built && traits_literal ( t, t.records [ base ].type );

	for ( int32_t index : made.fields ) {

		bool fine = traits_literal ( t, t.fields [ index ].type );

		any = any || fine;
		built = built && ( fine || made.is_union );

	}

	return built && any;

}