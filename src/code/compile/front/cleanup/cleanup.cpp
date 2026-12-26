#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/system_layout/shared/shared.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/plain_c/extras/extras.h"
#include "code/compile/front/permission/permission.h"
#include "code/compile/front/possible/possible.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/exceptions/guards/guards.h"
#include "code/compile/front/exceptions/support/support.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/coroutines/finding/finding.h"
#include "code/compile/front/throws/throws.h"

bool code::cleanup_needed ( translation& t, int32_t type ) {

	const type_entry one = types_at ( t.types, types_unqualified ( t.types, type ) );

	if ( one.kind == type_kind::ARRAY )
		return cleanup_needed ( t, one.base );

	if ( one.kind != type_kind::RECORD || one.entity < 0 )
		return false;

	int32_t record_index = one.entity;

	if ( t.records [ record_index ].user_destructor )
		return true;

	if ( t.records [ record_index ].is_union )
		return false;

	for ( int32_t i = 0; i < t.records [ record_index ].bases.count ( ); i++ )
		if ( cleanup_needed ( t, t.records [ t.records [ record_index ].bases [ i ] ].type ) )
			return true;

	for ( int32_t i = 0; i < t.records [ record_index ].fields.count ( ); i++ )
		if ( cleanup_needed ( t, t.fields [ t.records [ record_index ].fields [ i ] ].type ) )
			return true;

	return false;

}

int32_t code::cleanup_destructor ( translation& t, int32_t record_index ) {

	int32_t name = names_intern ( t.names, DECLARATIONS_DESTRUCTOR );
	int32_t found = scopes_visible ( t, scopes_head ( t, t.records [ record_index ].members, name ) );

	for ( int32_t walk = found; walk >= 0; walk = t.symbols [ walk ].next )
		if ( t.symbols [ walk ].name == name && t.symbols [ walk ].kind == symbol_kind::FUNCTION )
			return t.symbols [ walk ].entity;

	return -1;

}

void code::cleanup_fields ( translation& t, int32_t address, int32_t record_index, int32_t place ) {

	permission_view inside ( t, record_index );
	const record owner = t.records [ record_index ];

	if ( owner.is_union )
		return;

	int32_t mark = cleanup_depth ( t );

	for ( int32_t i = 0; i < owner.bases.count ( ) && cleanup_careful ( t, owner.type ); i++ )
		if ( !owner.base_virtual [ i ] ) {

			shared_tables before = shared_enter ( t, record_index, owner.bases [ i ], address, owner.base_offsets [ i ] );

			cleanup_hold ( t, lower_offset ( t, address, owner.base_offsets [ i ] ), t.records [ owner.bases [ i ] ].type, true, -1 );
			shared_leave ( t, before );

		}

	for ( int32_t i = 0; i < owner.fields.count ( ) && cleanup_careful ( t, owner.type ); i++ )
		cleanup_hold ( t, lower_offset ( t, address, t.fields [ owner.fields [ i ] ].offset ), t.fields [ owner.fields [ i ] ].type, false, -1 );

	for ( int32_t i = owner.fields.count ( ) - 1; i >= 0; i-- ) {

		const field member = t.fields [ owner.fields [ i ] ];

		if ( !cleanup_needed ( t, member.type ) )
			continue;

		cleanup_next ( t, mark );
		cleanup_destroy ( t, lower_offset ( t, address, member.offset ), member.type, place );

	}

	for ( int32_t i = owner.bases.count ( ) - 1; i >= 0; i-- ) {

		if ( owner.base_virtual [ i ] || !cleanup_needed ( t, t.records [ owner.bases [ i ] ].type ) )
			continue;

		cleanup_next ( t, mark );

		shared_tables before = shared_enter ( t, record_index, owner.bases [ i ], address, owner.base_offsets [ i ] );

		cleanup_destroy_part ( t, lower_offset ( t, address, owner.base_offsets [ i ] ), t.records [ owner.bases [ i ] ].type, place );
		shared_leave ( t, before );

	}

}

void code::cleanup_destroy ( translation& t, int32_t address, int32_t type, int32_t place ) {

	cleanup_destroy_as ( t, address, type, false, place );

}

void code::cleanup_destroy_part ( translation& t, int32_t address, int32_t type, int32_t place ) {

	cleanup_destroy_as ( t, address, type, true, place );

}

void code::cleanup_destroy_as ( translation& t, int32_t address, int32_t type, bool part, int32_t place ) {

	if ( address < 0 || !lower_live ( t ) || !cleanup_needed ( t, type ) )
		return;

	int32_t plain = types_unqualified ( t.types, type );
	const type_entry one = types_at ( t.types, plain );

	if ( one.kind == type_kind::ARRAY ) {

		int64_t size = scopes_size ( t, one.base );

		if ( one.length <= CLEANUP_LOOP_ELEMENTS ) {

			int32_t mark = cleanup_depth ( t );

			for ( int64_t i = 0; i < one.length && cleanup_careful ( t, one.base ); i++ )
				cleanup_hold ( t, lower_offset ( t, address, i * size ), one.base, false, -1 );

			for ( int64_t i = one.length - 1; i >= 0; i-- ) {

				cleanup_next ( t, mark );
				cleanup_destroy ( t, lower_offset ( t, address, i * size ), one.base, place );

			}

			return;

		}

		int32_t counter = lower_slot ( t, 8, 8 );
		int32_t mark = cleanup_depth ( t );
		int32_t head = lower_block ( t );
		int32_t body = lower_block ( t );
		int32_t done = lower_block ( t );

		lower_store ( t, counter, lower_constant ( t, ir_type::I64, one.length ) );
		lower_jump ( t, head );
		lower_enter ( t, head );
		lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, 0 ) ), body, done );
		lower_enter ( t, body );

		int32_t index = lower_add ( t, ir_op::SUB, ir_type::I64, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, 1 ) );

		lower_store ( t, counter, index );

		if ( cleanup_careful ( t, one.base ) )
			cleanup_hold_elements ( t, address, one.base, counter );

		cleanup_destroy ( t, lower_add ( t, ir_op::ADD, ir_type::I64, address, lower_add ( t, ir_op::MUL, ir_type::I64, index, lower_constant ( t, ir_type::I64, size ) ) ), one.base, place );
		cleanup_next ( t, mark );
		lower_jump ( t, head );
		lower_enter ( t, done );

		return;

	}

	if ( one.kind != type_kind::RECORD )
		return;

	int32_t destructor = t.records [ one.entity ].user_destructor ? cleanup_destructor ( t, one.entity ) : -1;

	bool written = destructor >= 0 && ( t.functions [ destructor ].flags & FUNCTION_DEFAULTED ) == 0;
	bool shares = !part && !( written && t.module.system == os::system_kind::LINUX );
	int32_t mark = cleanup_depth ( t );

	if ( shares )
		cleanup_hold_vbases ( t, address, one.entity );

	if ( written ) {

		stock::list < operand > none;

		t.direct = true;
		t.part_next = part;
		calls_function ( t, destructor, address, plain, none, place );

	} else {

		bool held = false;

		for ( int32_t i = 0; part && i < t.records [ one.entity ].fields.count ( ); i++ )
			held = held || cleanup_needed ( t, t.fields [ t.records [ one.entity ].fields [ i ] ].type );

		if ( held )
			calls_store_vfptr ( t, address, plain );

		cleanup_fields ( t, address, one.entity, place );

	}

	if ( shares )
		cleanup_vbases ( t, address, one.entity, mark, place );

}

bool code::cleanup_careful ( translation& t, int32_t type ) {

	return t.emit >= 0 && t.exceptions && possible_destroy ( t, type ).throws;

}

void code::cleanup_next ( translation& t, int32_t mark ) {

	if ( t.emit >= 0 && cleanup_depth ( t ) > mark )
		t.emissions [ t.emit ].cleanups.cut ( cleanup_depth ( t ) - 1 );

}

void code::cleanup_hold_vbases ( translation& t, int32_t address, int32_t record_index ) {

	if ( !lower_live ( t ) || t.records [ record_index ].vbases.empty ( ) || !cleanup_careful ( t, t.records [ record_index ].type ) )
		return;

	permission_view inside ( t, record_index );
	const stock::list < int32_t > vbases = t.records [ record_index ].vbases;
	const stock::list < int64_t > offsets = t.records [ record_index ].vbase_offsets;

	for ( int32_t i = 0; i < vbases.count ( ); i++ ) {

		shared_tables before = shared_enter ( t, record_index, vbases [ i ], address, offsets [ i ] );

		cleanup_hold ( t, lower_offset ( t, address, offsets [ i ] ), t.records [ vbases [ i ] ].type, true, -1 );
		shared_leave ( t, before );

	}

}

void code::cleanup_vbases ( translation& t, int32_t address, int32_t record_index, int32_t mark, int32_t place ) {

	permission_view inside ( t, record_index );
	const stock::list < int32_t > vbases = t.records [ record_index ].vbases;
	const stock::list < int64_t > offsets = t.records [ record_index ].vbase_offsets;

	for ( int32_t i = vbases.count ( ) - 1; i >= 0; i-- ) {

		if ( !cleanup_needed ( t, t.records [ vbases [ i ] ].type ) )
			continue;

		cleanup_next ( t, mark );

		shared_tables before = shared_enter ( t, record_index, vbases [ i ], address, offsets [ i ] );

		cleanup_destroy_part ( t, lower_offset ( t, address, offsets [ i ] ), t.records [ vbases [ i ] ].type, place );
		shared_leave ( t, before );

	}

}

void code::cleanup_push_part ( translation& t, int32_t address, int32_t type ) {

	if ( t.emit < 0 || address < 0 || !lower_live ( t ) || !cleanup_needed ( t, type ) )
		return;

	cleanup_entry& made = t.emissions [ t.emit ].cleanups.emplace ( );

	made.address = address;
	made.type = type;
	made.scope = t.current;
	made.shared = t.emissions [ t.emit ].shared;
	made.part = true;

}

void code::cleanup_push ( translation& t, int32_t address, int32_t type ) {

	if ( t.emit < 0 || address < 0 || !lower_live ( t ) || !cleanup_needed ( t, type ) )
		return;

	cleanup_entry& made = t.emissions [ t.emit ].cleanups.emplace ( );

	made.address = address;
	made.type = type;
	made.scope = t.current;

}

bool code::cleanup_holds ( const translation& t ) {

	return t.exceptions || coroutines_inside ( t );

}

void code::cleanup_hold ( translation& t, int32_t address, int32_t type, bool part, int32_t flag ) {

	if ( !cleanup_holds ( t ) || !lower_live ( t ) || !cleanup_needed ( t, type ) )
		return;

	cleanup_entry& made = t.emissions [ t.emit ].cleanups.emplace ( );

	made.address = address;
	made.type = type;
	made.scope = t.current;
	made.shared = t.emissions [ t.emit ].shared;
	made.part = part;
	made.flag = flag;
	made.only_thrown = true;

}

void code::cleanup_hold_elements ( translation& t, int32_t address, int32_t element, int32_t counter ) {

	int32_t before = cleanup_depth ( t );

	cleanup_hold ( t, address, element, false, -1 );

	if ( cleanup_depth ( t ) == before )
		return;

	cleanup_entry& made = t.emissions [ t.emit ].cleanups.back ( );

	made.kind = cleanup_kind::ELEMENTS;
	made.extra = counter;

}

void code::cleanup_hold_guard ( translation& t, int32_t guard ) {

	if ( !cleanup_holds ( t ) )
		return;

	cleanup_entry& made = t.emissions [ t.emit ].cleanups.emplace ( );

	made.kind = cleanup_kind::GUARD;
	made.address = guard;
	made.scope = t.current;
	made.only_thrown = true;

}

void code::cleanup_let_go ( translation& t, int32_t depth ) {

	if ( !cleanup_holds ( t ) || t.emit < 0 )
		return;

	stock::list < cleanup_entry >& live = t.emissions [ t.emit ].cleanups;
	int32_t kept = depth;

	for ( int32_t i = depth; i < live.count ( ); i++ )
		if ( !live [ i ].only_thrown )
			live [ kept++ ] = live [ i ];

	live.cut ( kept );

}

void code::cleanup_temporary ( translation& t, int32_t address, int32_t type ) {

	throws_ended ( t, type );

	if ( t.emit < 0 || address < 0 || !lower_live ( t ) || !cleanup_needed ( t, type ) )
		return;

	cleanup_entry& made = t.emissions [ t.emit ].temporaries.emplace ( );

	made.address = address;
	made.type = type;

	if ( t.emissions [ t.emit ].uncertain == 0 )
		return;

	int32_t flag = lower_flag ( t );

	t.emissions [ t.emit ].temporaries.back ( ).flag = flag;
	lower_store ( t, flag, lower_constant ( t, ir_type::I8, 1 ) );

}

void code::cleanup_keep ( translation& t, int32_t address, int32_t type ) {

	if ( cleanup_release ( t, address ) )
		cleanup_push ( t, address, type );

}

void code::cleanup_extend ( translation& t, int32_t mark ) {

	if ( t.emit < 0 )
		return;

	stock::list < cleanup_entry >& waiting = t.emissions [ t.emit ].temporaries;

	for ( int32_t i = mark; i < waiting.count ( ); i++ ) {

		cleanup_entry& made = t.emissions [ t.emit ].cleanups.emplace ( );

		made = waiting [ i ];
		made.scope = t.current;
		made.shared = t.emissions [ t.emit ].shared;

	}

	waiting.cut ( stock::min ( mark, waiting.count ( ) ) );

}

bool code::cleanup_release ( translation& t, int32_t address ) {

	if ( t.emit < 0 || address < 0 )
		return false;

	stock::list < cleanup_entry >& waiting = t.emissions [ t.emit ].temporaries;

	for ( int32_t i = waiting.count ( ) - 1; i >= 0; i-- ) {

		if ( waiting [ i ].address != address )
			continue;

		waiting.remove ( i );

		return true;

	}

	return false;

}

int32_t code::cleanup_mark ( const translation& t ) {

	return t.emit >= 0 ? t.emissions [ t.emit ].temporaries.count ( ) : 0;

}

void code::cleanup_run ( translation& t, const cleanup_entry& one, int32_t landing, int32_t place ) {

	int32_t after = one.flag >= 0 ? lower_block ( t ) : -1;

	if ( one.flag >= 0 ) {

		int32_t destroy = lower_block ( t );

		lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, lower_load ( t, ir_type::I8, one.flag ), lower_constant ( t, ir_type::I8, 0 ) ), destroy, after );
		lower_enter ( t, destroy );
		lower_store ( t, one.flag, lower_constant ( t, ir_type::I8, 0 ) );

	}

	switch ( one.kind ) {

		case cleanup_kind::OBJECT: {

			const shared_tables before = t.emissions [ t.emit ].shared;

			t.emissions [ t.emit ].shared = one.shared;
			cleanup_destroy_as ( t, one.address, one.type, one.part, place );
			t.emissions [ t.emit ].shared = before;

			break;

		}

		case cleanup_kind::ELEMENTS: dynamic_destroy_each ( t, one.address, one.type, lower_load ( t, ir_type::I64, one.extra ), place ); break;
		case cleanup_kind::MEMORY: dynamic_give_back ( t, t.emissions [ t.emit ].releases [ one.extra ], place ); break;
		case cleanup_kind::GUARD: statics_let_guard ( t, one.address ); break;
		case cleanup_kind::UNTHROWN: lower_call ( t, ir_type::NONE, -1, images_outside ( t, SUPPORT_FREE, ir_symbol_kind::FUNCTION ), &one.address, 1 ); break;
		case cleanup_kind::FINALLY: guards_run ( t, one.extra ); break;
		case cleanup_kind::ASKED: extras_run ( t, one, place ); break;
		case cleanup_kind::FINISHING: guards_lift_stack ( t, one.extra ); break;
		case cleanup_kind::CAUGHT: support_call ( t, SUPPORT_CATCH_END, one.address, landing >= 0 ? landing : lower_constant ( t, ir_type::I64, 0 ) ); break;

	}

	if ( after >= 0 ) {

		lower_jump ( t, after );
		lower_enter ( t, after );

	}

}

void code::cleanup_flush ( translation& t, int32_t mark, int32_t place ) {

	if ( t.emit < 0 )
		return;

	while ( t.emissions [ t.emit ].temporaries.count ( ) > mark ) {

		cleanup_entry one = t.emissions [ t.emit ].temporaries.back ( );

		t.emissions [ t.emit ].temporaries.pop ( );

		if ( lower_open ( t ) )
			cleanup_run ( t, one, -1, place );

	}

}

int32_t code::cleanup_depth ( const translation& t ) {

	return t.emit >= 0 ? t.emissions [ t.emit ].cleanups.count ( ) : 0;

}

void code::cleanup_unwind ( translation& t, int32_t depth, int32_t place ) {

	if ( t.emit < 0 || !lower_open ( t ) )
		return;

	stock::list < cleanup_entry > live = t.emissions [ t.emit ].cleanups;

	cleanup_unwind_list ( t, live, depth, -1, place );

}

void code::cleanup_unwind_list ( translation& t, const stock::list < cleanup_entry >& live, int32_t keep, int32_t skip, int32_t place ) {

	const stock::list < cleanup_entry > before = t.emissions [ t.emit ].cleanups;

	t.emissions [ t.emit ].cleanups = live;

	for ( int32_t i = live.count ( ) - 1; i >= keep && i >= 0; i-- ) {

		t.emissions [ t.emit ].cleanups.cut ( i );

		if ( live [ i ].only_thrown || ( skip >= 0 && live [ i ].address == skip ) )
			continue;

		cleanup_run ( t, live [ i ], -1, place );

		if ( live [ i ].kind == cleanup_kind::CAUGHT && t.module.system == os::system_kind::WINDOWS )
			cleanup_lift_stack ( t, live, i );

	}

	t.emissions [ t.emit ].cleanups = before;

}

void code::cleanup_lift_stack ( translation& t, const stock::list < cleanup_entry >& live, int32_t left ) {

	int32_t around = left - 1;

	while ( around >= 0 && live [ around ].kind != cleanup_kind::CAUGHT )
		around--;

	lower_add ( t, ir_op::SET_STACK, ir_type::NONE, around >= 0 ? lower_load ( t, ir_type::I64, live [ around ].address ) : -1 );

}

void code::cleanup_leave_scope ( translation& t, int32_t scope, bool pop, int32_t place ) {

	if ( t.emit < 0 )
		return;

	stock::list < cleanup_entry > live = t.emissions [ t.emit ].cleanups;
	int32_t keep = live.count ( );

	while ( keep > 0 && live [ keep - 1 ].scope == scope )
		keep--;

	if ( lower_open ( t ) )
		cleanup_unwind_list ( t, live, keep, -1, place );

	if ( pop )
		t.emissions [ t.emit ].cleanups.cut ( keep );

}