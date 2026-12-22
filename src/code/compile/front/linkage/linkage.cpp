#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/fixed/values/values.h"

bool code::linkage_internal_scope ( const translation& t, int32_t scope ) {

	for ( int32_t walk = scope; walk >= 0; walk = t.scopes [ walk ].parent ) {

		const code::scope& one = t.scopes [ walk ];

		if ( one.internal )
			return true;

		if ( one.kind == scope_kind::PARAMETERS )
			return ( t.functions [ one.entity ].flags & FUNCTION_INTERNAL ) != 0;

		if ( one.kind == scope_kind::RECORD && linkage_internal_record ( t, one.entity ) )
			return true;

	}

	return false;

}

bool code::linkage_internal_record ( const translation& t, int32_t record_index ) {

	const record& one = t.records [ record_index ];

	bool unnamed = one.name < 0 || ( one.is_lambda && t.module.system == os::system_kind::LINUX );

	if ( unnamed && t.scopes [ one.scope ].kind == scope_kind::NAMESPACE )
		return true;

	return one.internal || linkage_internal_scope ( t, one.scope );

}

bool code::linkage_internal_type ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind == type_kind::RECORD )
		return linkage_internal_record ( t, one.entity );

	if ( one.kind == type_kind::ENUM ) {

		const enumeration& holder = t.enums [ one.entity ];

		return ( holder.name < 0 && t.scopes [ holder.scope ].kind == scope_kind::NAMESPACE ) || linkage_internal_scope ( t, holder.scope );

	}

	if ( one.kind == type_kind::FUNCTION )
		for ( int32_t i = 0; i < one.count; i++ )
			if ( linkage_internal_type ( t, t.types.lists [ one.first + i ] ) )
				return true;

	if ( one.kind == type_kind::MEMBER && linkage_internal_type ( t, one.entity ) )
		return true;

	return one.base != 0 && linkage_internal_type ( t, one.base );

}

bool code::linkage_internal_arguments ( const translation& t, const template_argument* arguments, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const template_argument& one = arguments [ i ];

		if ( one.kind == argument_kind::TYPE && linkage_internal_type ( t, one.type ) )
			return true;

		if ( one.kind == argument_kind::OBJECT && fixed_values_internal ( t, static_cast < int32_t > ( one.value ) ) )
			return true;

		if ( one.kind == argument_kind::TEMPLATE && linkage_internal_scope ( t, t.templates [ one.value ].scope ) )
			return true;

		if ( one.kind == argument_kind::PACK && linkage_internal_arguments ( t, t.types.arguments.data ( ) + one.first, one.count ) )
			return true;

	}

	return false;

}

int32_t code::linkage_function ( const translation& t, int32_t scope ) {

	int32_t walk = scope;

	while ( walk >= 0 && t.scopes [ walk ].kind == scope_kind::BLOCK )
		walk = t.scopes [ walk ].parent;

	return walk >= 0 && t.scopes [ walk ].kind == scope_kind::PARAMETERS ? t.scopes [ walk ].entity : -1;

}

int32_t code::linkage_ordinal ( translation& t, int32_t scope, int32_t place ) {

	int32_t function_index = linkage_function ( t, scope );

	if ( function_index < 0 )
		return 0;

	uint64_t key = static_cast < uint64_t > ( function_index ) << 32 | static_cast < uint32_t > ( place );
	int32_t before = stock::lookup_find ( t.local_types, key );
	int32_t ordinal = before < 0 ? 0 : before + 1;

	stock::lookup_set ( t.local_types, key, ordinal );

	return ordinal;

}

void code::linkage_name_type ( translation& t, int32_t type, int32_t name ) {

	const type_entry& one = types_at ( t.types, type );

	if ( one.kind == type_kind::RECORD && t.records [ one.entity ].name < 0 ) {

		t.records [ one.entity ].name = name;
		t.scopes [ t.records [ one.entity ].members ].name = name;

	} else if ( one.kind == type_kind::ENUM && t.enums [ one.entity ].name < 0 ) {

		t.enums [ one.entity ].name = name;
		t.scopes [ t.enums [ one.entity ].members ].name = name;

	}

}