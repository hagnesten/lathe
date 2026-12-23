#include "code/compile/front/system_names/ranks/ranks.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

code::ranked code::rank_of ( const translation& t, int32_t scope, int32_t name, int32_t place, int32_t index ) {

	ranked made;

	made.function = linkage_function ( t, scope );
	made.record = made.function < 0 ? scopes_record_of ( t, scope ) : -1;
	made.name = name;
	made.place = place;
	made.index = index;

	return made;

}

bool code::rank_before ( const ranked& one, const ranked& other ) {

	if ( one.function != other.function || one.record != other.record || one.name != other.name )
		return false;

	return one.place != other.place ? one.place < other.place : one.index < other.index;

}

int32_t code::rank_variable ( const translation& t, int32_t variable_index ) {

	const variable& one = t.variables [ variable_index ];
	ranked own = rank_of ( t, one.scope, one.name, one.place, variable_index );
	int32_t before = 0;

	for ( int32_t i = 0; i < t.variables.count ( ); i++ ) {

		const variable& other = t.variables [ i ];

		if ( other.storage == storage_kind::GLOBAL && other.name == one.name && rank_before ( rank_of ( t, other.scope, other.name, other.place, i ), own ) )
			before++;

	}

	return before;

}

int32_t code::rank_type ( const translation& t, const ranked& one ) {

	int32_t before = 0;

	for ( int32_t i = 0; i < t.records.count ( ); i++ ) {

		const record& other = t.records [ i ];

		if ( other.name == one.name && !other.is_lambda && rank_before ( rank_of ( t, other.scope, other.name, other.place, i ), one ) )
			before++;

	}

	for ( int32_t i = 0; i < t.enums.count ( ); i++ ) {

		const enumeration& other = t.enums [ i ];

		if ( other.name == one.name && rank_before ( rank_of ( t, other.scope, other.name, other.place, i ), one ) )
			before++;

	}

	return before;

}

int32_t code::rank_lambda ( translation& t, int32_t record_index ) {

	const record& one = t.records [ record_index ];
	ranked own = rank_of ( t, one.scope, -1, one.place, record_index );
	const type_entry shape = types_at ( t.types, rank_lambda_type ( t, record_index ) );
	int32_t before = 0;

	for ( int32_t i = 0; i < t.records.count ( ); i++ ) {

		if ( !t.records [ i ].is_lambda || t.records [ i ].owner != one.owner || !rank_before ( rank_of ( t, t.records [ i ].scope, -1, t.records [ i ].place, i ), own ) )
			continue;

		const type_entry other = types_at ( t.types, rank_lambda_type ( t, i ) );
		bool same = other.count == shape.count && other.variadic == shape.variadic;

		for ( int32_t k = 0; k < shape.count && same; k++ )
			same = t.types.lists [ other.first + k ] == t.types.lists [ shape.first + k ];

		before += same ? 1 : 0;

	}

	return before;

}

int32_t code::rank_lambda_type ( translation& t, int32_t record_index ) {

	const record& one = t.records [ record_index ];
	int32_t type = 0;
	int32_t pack = -1;

	if ( one.call_operator >= 0 )
		type = t.functions [ one.call_operator ].type;
	else if ( one.call_template >= 0 )
		deduction_function_pattern ( t, one.call_template, nullptr, nullptr, type, pack );

	return type;

}

stock::text code::rank_tail ( int32_t rank ) {

	stock::writer made;

	if ( rank > 0 )
		made.add ( rank > 10 ? "__" : "_" ).number ( rank - 1 ).add ( rank > 10 ? "_" : "" );

	return made.take ( );

}