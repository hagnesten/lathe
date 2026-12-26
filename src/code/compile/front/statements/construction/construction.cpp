#include "code/compile/front/statements/construction/construction.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/system_layout/shared/shared.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

void code::statements_construct ( translation& t, int32_t function_index ) {

	const function one = t.functions [ function_index ];
	const record owner = t.records [ one.record ];
	stock::list < member_init > given;
	init_place at;

	at.address = t.emissions [ t.emit ].this_value;
	construction_read ( t, function_index, given );

	if ( construction_hands_off ( t, one.record, given ) ) {

		for ( int32_t i = 0; i < owner.vbases.count ( ) && t.exceptions && lower_live ( t ); i++ ) {

			int32_t flag = lower_flag ( t );

			lower_store ( t, flag, lower_add ( t, ir_op::TRUNCATE, ir_type::I8, t.emissions [ t.emit ].most_derived ) );

			shared_tables before = shared_enter ( t, one.record, owner.vbases [ i ], at.address, owner.vbase_offsets [ i ] );

			cleanup_hold ( t, initialize_address ( t, initialize_at ( at, owner.vbase_offsets [ i ] ) ), t.records [ owner.vbases [ i ] ].type, true, flag );
			shared_leave ( t, before );

		}

		cleanup_hold ( t, at.address, owner.type, !owner.vbases.empty ( ), -1 );

		return;

	}

	construction_check ( t, given );

	if ( !owner.vbases.empty ( ) && t.emissions [ t.emit ].most_derived >= 0 && lower_live ( t ) ) {

		int32_t build = lower_block ( t );
		int32_t after = lower_block ( t );
		int32_t waiting = cleanup_mark ( t );
		stock::list < cleanup_entry > held;

		for ( int32_t i = 0; i < owner.vbases.count ( ) && t.exceptions; i++ ) {

			cleanup_entry& made = held.emplace ( );

			made.address = initialize_address ( t, initialize_at ( at, owner.vbase_offsets [ i ] ) );
			made.flag = lower_flag ( t );

		}

		lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, t.emissions [ t.emit ].most_derived, lower_constant ( t, ir_type::I32, 0 ) ), build, after );
		lower_enter ( t, build );
		bases_store_vbptrs ( t, at.address, one.record );

		for ( int32_t i = 0; i < owner.vbases.count ( ); i++ ) {

			shared_tables before = shared_enter ( t, one.record, owner.vbases [ i ], at.address, owner.vbase_offsets [ i ] );

			int32_t part_of = t.part_of;

			t.part_of = owner.vbases [ i ];
			construction_base ( t, initialize_at ( at, owner.vbase_offsets [ i ] ), owner.vbases [ i ], given, one.place );
			t.part_of = part_of;
			cleanup_flush ( t, waiting, one.place );

			if ( t.exceptions ) {

				lower_store ( t, held [ i ].flag, lower_constant ( t, ir_type::I8, 1 ) );
				cleanup_hold ( t, held [ i ].address, t.records [ owner.vbases [ i ] ].type, true, held [ i ].flag );

			}

			shared_leave ( t, before );

		}

		lower_jump ( t, after );
		lower_enter ( t, after );

	}

	int32_t mark = cleanup_mark ( t );

	for ( int32_t b = 0; b < owner.bases.count ( ); b++ ) {

		if ( owner.base_virtual [ b ] )
			continue;

		shared_tables before = shared_enter ( t, one.record, owner.bases [ b ], at.address, owner.base_offsets [ b ] );

		int32_t part_of = t.part_of;

		t.part_of = owner.bases [ b ];
		construction_base ( t, initialize_at ( at, owner.base_offsets [ b ] ), owner.bases [ b ], given, one.place );
		t.part_of = part_of;
		initialize_hold ( t, initialize_at ( at, owner.base_offsets [ b ] ), t.records [ owner.bases [ b ] ].type, true );
		cleanup_flush ( t, mark, one.place );
		shared_leave ( t, before );

	}

	calls_store_vfptr ( t, at.address, owner.type );

	for ( int32_t index : owner.fields ) {

		construction_field ( t, at, one.record, index, given, one.place );

		if ( !owner.is_union )
			initialize_hold ( t, initialize_field ( at, t.fields [ index ] ), t.fields [ index ].type, false );

		cleanup_flush ( t, mark, one.place );

		if ( owner.is_union && given.empty ( ) && t.fields [ index ].init_first >= 0 )
			break;

	}

}

void code::construction_read ( translation& t, int32_t function_index, stock::list < member_init >& out ) {

	const function one = t.functions [ function_index ];

	if ( one.inits_first < 0 )
		return;

	t.at = one.inits_first;

	do {

		member_init made;
		int32_t open = t.at;

		while ( open < one.inits_end && !piece_mark ( t.tokens [ open ], "(" ) && !piece_mark ( t.tokens [ open ], "{" ) )
			open = ( piece_mark ( t.tokens [ open ], "<" ) ? read_angle_close ( t, open ) : piece_mark ( t.tokens [ open ], "[" ) ? read_close_of ( t, open ) : open ) + 1;

		made.place = t.at;
		made.start = open;

		if ( open == made.place || open >= one.inits_end ) {

			read_problem ( t, made.place, "expected a member's name and its value in ( ) or { }" );

			return;

		}

		t.at = open;
		read_skip_balanced ( t );

		int32_t end = t.at;
		bool expands = read_take_mark ( t, "..." );
		int32_t next = t.at;

		if ( !expands ) {

			t.at = made.place;

			if ( construction_read_one ( t, one.record, open, made ) )
				out.push ( made );

		} else if ( !templates_expansion ( t, made.place, end, end, made.packs ) ) {

			read_problem ( t, made.place, "this initializer has ... but names no parameter pack" );

		}

		for ( int32_t k = 0; k < made.packs.length; k++ ) {

			templates_element_begin ( t, made.packs, k );
			t.at = made.place;
			made.element = k;

			if ( construction_read_one ( t, one.record, open, made ) )
				out.push ( made );

			templates_element_end ( t, made.packs );

		}

		t.at = next;

	} while ( read_take_mark ( t, "," ) );

}

bool code::construction_read_one ( translation& t, int32_t record_index, int32_t open, member_init& out ) {

	int32_t type = 0;

	out.name = read_peek ( t ).kind == token_kind::NAME ? read_peek ( t ).name : -1;
	out.field = t.at + 1 == open && out.name >= 0 ? scopes_field ( t, record_index, out.name ) : -1;
	out.record = -1;

	if ( out.field >= 0 )
		return true;

	bool named = qualify_type ( t, type ) && t.at == open;

	if ( named && types_is_dependent ( t.types, type ) )
		return false;

	if ( named && types_is_record ( t.types, type ) )
		out.record = types_at ( t.types, types_unqualified ( t.types, type ) ).entity;

	const record& owner = t.records [ record_index ];

	if ( out.record >= 0 && ( out.record == record_index || owner.bases.has ( out.record ) || owner.vbases.has ( out.record ) ) )
		return true;

	stock::writer message;

	if ( named )
		scopes_write_type ( t, type, message );
	else
		message.add ( names_letters ( t.names, out.name ) );

	message.add ( named ? " is not a base of " : " is not a member of " );
	scopes_write_type ( t, owner.type, message );
	read_problem ( t, out.place, message );

	return false;

}

bool code::construction_hands_off ( translation& t, int32_t record_index, const stock::list < member_init >& given ) {

	for ( const member_init& one : given ) {

		if ( one.record != record_index )
			continue;

		stock::list < operand > arguments;
		int32_t mark = cleanup_mark ( t );

		if ( given.count ( ) != 1 )
			read_problem ( t, one.place, "a constructor that hands its work to another constructor may not initialize anything else" );

		if ( construction_arguments ( t, t.records [ record_index ].type, one, arguments ) ) {

			t.flag_next = t.module.system == os::system_kind::LINUX ? t.emissions [ t.emit ].given_tables : t.emissions [ t.emit ].most_derived;
			initialize_construct ( t, t.emissions [ t.emit ].this_value, t.records [ record_index ].type, arguments, false, one.place );

		}

		cleanup_flush ( t, mark, one.place );

		return true;

	}

	return false;

}

void code::construction_check ( translation& t, const stock::list < member_init >& given ) {

	for ( int32_t i = 0; i < given.count ( ); i++ ) {

		for ( int32_t j = 0; j < i; j++ ) {

			if ( given [ j ].field != given [ i ].field || given [ j ].record != given [ i ].record )
				continue;

			stock::writer message;

			message.add ( names_letters ( t.names, given [ i ].name ) ).add ( " is initialized twice" );
			read_problem ( t, given [ i ].place, message );

		}

	}

}

bool code::construction_arguments ( translation& t, int32_t type, const member_init& given, stock::list < operand >& out ) {

	templates_element_begin ( t, given.packs, given.element );
	t.at = given.start;

	bool fine = read_mark ( t, "{" ) ? lists_arguments ( t, type, out ) : expressions_arguments ( t, out );

	templates_element_end ( t, given.packs );

	return fine;

}

void code::construction_apply ( translation& t, const init_place& at, int32_t type, const member_init& given ) {

	stock::list < operand > arguments;

	if ( piece_mark ( t.tokens [ given.start ], "{" ) ) {

		templates_element_begin ( t, given.packs, given.element );
		t.at = given.start;
		aggregates_braced ( t, at, type, given.place );
		templates_element_end ( t, given.packs );

		return;

	}

	if ( !construction_arguments ( t, type, given, arguments ) )
		return;

	if ( given.record >= 0 && arguments.count ( ) == 1 && arguments [ 0 ].fresh && at.symbol < 0 && convert_same_unqualified ( t, arguments [ 0 ].type, type ) && scopes_copy_size ( t, type ) != scopes_size ( t, type ) && !initialize_copy_nontrivial ( t, type ) ) {

		lower_copy ( t, initialize_address ( t, at ), arguments [ 0 ].value, scopes_copy_size ( t, type ) );

		return;

	}

	if ( initialize_constructors ( t, type ) >= 0 )
		initialize_construct ( t, initialize_address ( t, at ), type, arguments, false, given.place );
	else
		aggregates_values ( t, at, type, arguments, given.place );

}

void code::construction_base ( translation& t, const init_place& at, int32_t base, const stock::list < member_init >& given, int32_t place ) {

	int32_t type = t.records [ base ].type;
	int32_t found = 0;

	while ( found < given.count ( ) && given [ found ].record != base )
		found++;

	if ( found == given.count ( ) ) {

		if ( initialize_needs_code ( t, type ) )
			initialize_part ( t, at, type, place );

		return;

	}

	const member_init& one = given [ found ];

	if ( t.records [ base ].vbases.empty ( ) ) {

		construction_apply ( t, at, type, one );

		return;

	}

	stock::list < operand > arguments;

	if ( !construction_arguments ( t, type, one, arguments ) )
		return;

	if ( initialize_constructors ( t, type ) >= 0 ) {

		t.part_next = true;
		initialize_construct ( t, initialize_address ( t, at ), type, arguments, false, one.place );

	} else if ( arguments.empty ( ) ) {

		initialize_zero ( t, at, type, t.records [ base ].nv_size );
		initialize_part ( t, at, type, one.place );

	} else if ( arguments.count ( ) == 1 && convert_same_unqualified ( t, arguments [ 0 ].type, type ) ) {

		initialize_copy_part ( t, initialize_address ( t, at ), arguments [ 0 ], type, one.place );

	} else {

		read_problem ( t, one.place, "a member or a base without constructors takes one value in ( )" );

	}

}

void code::construction_field ( translation& t, const init_place& at, int32_t record_index, int32_t field_index, const stock::list < member_init >& given, int32_t place ) {

	const field member = t.fields [ field_index ];

	for ( const member_init& one : given ) {

		if ( one.field == field_index ) {

			construction_apply ( t, initialize_field ( at, member ), member.type, one );

			return;

		}

	}

	if ( t.records [ record_index ].is_union && !given.empty ( ) && member.name >= 0 )
		return;

	if ( member.name < 0 && construction_anonymous ( t, at, record_index, field_index, given, place ) )
		return;

	if ( member.init_first >= 0 )
		initialize_member ( t, at, record_index, field_index, place );
	else if ( ( !t.records [ record_index ].is_union || member.name < 0 ) && initialize_needs_code ( t, member.type ) )
		initialize_default ( t, initialize_field ( at, member ), member.type, place );

}

bool code::construction_anonymous ( translation& t, const init_place& at, int32_t record_index, int32_t holder, const stock::list < member_init >& given, int32_t place ) {

	const stock::list < int32_t > aliases = t.records [ record_index ].aliases;
	bool named = false;

	for ( const member_init& one : given )
		named = named || ( one.field >= 0 && t.fields [ one.field ].holder == holder );

	for ( int32_t i = 0; i < aliases.count ( ) && named; i++ ) {

		const field& alias = t.fields [ aliases [ i ] ];
		bool chosen = !t.records [ t.fields [ alias.inner ].record ].is_union;

		for ( const member_init& one : given )
			chosen = chosen || one.field == aliases [ i ];

		if ( alias.holder == holder && chosen )
			construction_field ( t, at, record_index, aliases [ i ], given, place );

	}

	return named;

}