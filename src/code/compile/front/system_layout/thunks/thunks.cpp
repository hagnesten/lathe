#include "code/compile/front/system_layout/thunks/thunks.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/passing/passing.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/statements/assembly/assembly.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/system_names/linked/linked.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/types/types.h"

bool code::thunks_needed ( const moved_call& move ) {

	return move.offset != 0 || move.from != 0 || move.back != 0 || move.back_from != 0;

}

int32_t code::thunks_symbol ( translation& t, int32_t target, const moved_call& move ) {

	stock::writer name;
	stock::writer shown;

	linked_thunk ( t, target, move, name );
	calls_mangle ( t, target, shown );
	shown.add ( "(from " ).number ( move.offset ).letter ( ' ' ).number ( move.from ).letter ( ' ' ).number ( move.back ).letter ( ' ' ).number ( move.back_from ).letter ( ')' );

	int32_t symbol = dynamic_thunk_add ( t, target, ( t.functions [ target ].flags & FUNCTION_INTERNAL ) ? shown : name, shown, function_made::THUNK, 0 );

	t.functions [ t.symbol_functions [ symbol ] ].move = move;
	t.module.symbols [ symbol ].shared = t.module.symbols [ t.functions [ target ].symbol ].shared;

	return symbol;

}

int32_t code::thunks_object ( translation& t, int32_t self, const moved_call& move ) {

	int32_t moved = lower_offset ( t, self, move.offset );

	if ( move.from == 0 )
		return moved;

	return lower_add ( t, ir_op::ADD, ir_type::I64, moved, lower_load ( t, ir_type::I64, lower_offset ( t, lower_load ( t, ir_type::I64, moved ), move.from ) ) );

}

int32_t code::thunks_result ( translation& t, int32_t result, bool may_be_null, const moved_call& move ) {

	if ( move.back == 0 && move.back_from == 0 )
		return result;

	int32_t start = lower_here ( t );
	int32_t change = lower_block ( t );
	int32_t done = lower_block ( t );
	int32_t zero = lower_constant ( t, ir_type::I64, 0 );
	int32_t moved = result;

	if ( may_be_null )
		lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, result, zero ), change, done );
	else
		lower_jump ( t, change );

	lower_enter ( t, change );

	if ( move.back_from != 0 )
		moved = lower_add ( t, ir_op::ADD, ir_type::I64, moved, lower_load ( t, ir_type::I64, lower_offset ( t, lower_load ( t, ir_type::I64, moved ), move.back_from ) ) );

	moved = lower_offset ( t, moved, move.back );
	lower_jump ( t, done );
	lower_enter ( t, done );

	int32_t joined = lower_phi ( t, ir_type::I64 );

	if ( may_be_null )
		lower_phi_add ( t, joined, start, zero );

	lower_phi_add ( t, joined, change, moved );

	return joined;

}

bool code::thunks_passes_on ( translation& t, int32_t function_index, const moved_call& move, bool through ) {

	const function made = t.functions [ function_index ];
	bool arm = t.module.processor == os::processor_kind::ARM64;
	bool placed = t.module.system == os::system_kind::LINUX && !arm && passing_in_memory ( t, types_at ( t.types, made.type ).base, true );
	const char* self = arm ? "x0" : t.module.system == os::system_kind::WINDOWS ? "%rcx" : placed ? "%rsi" : "%rdi";
	stock::list < listing_binding > none;
	assembly_parts parts;
	encode_output out;
	stock::writer text;
	stock::writer why;

	if ( !types_at ( t.types, made.type ).variadic || move.back != 0 || move.back_from != 0 )
		return false;

	if ( move.offset != 0 && arm )
		text.add ( "mov x16, #" ).number ( move.offset ).add ( "; add x0, x0, x16; " );
	else if ( move.offset != 0 )
		text.add ( "addq $" ).number ( move.offset ).add ( ", " ).add ( self ).add ( "; " );

	if ( ( move.from != 0 || through ) && arm )
		text.add ( "ldr x16, [x0]; mov x17, #" ).number ( move.from ).add ( "; ldr x16, [x16, x17]; " );
	else if ( move.from != 0 || through )
		text.add ( "movq (" ).add ( self ).add ( "), %r11; movq " ).number ( move.from ).add ( "(%r11), %r11; " );

	if ( through )
		text.add ( arm ? "br x16" : "jmp *%r11" );
	else if ( move.from != 0 && arm )
		text.add ( "add x0, x0, x16; " );
	else if ( move.from != 0 )
		text.add ( "addq %r11, " ).add ( self ).add ( "; " );

	if ( !through )
		text.add ( arm ? "b " : "jmp " ).add ( THUNKS_TARGET );

	t.functions [ function_index ].flags |= FUNCTION_NAKED;
	statements_begin ( t, function_index, -1 );

	if ( !listing_assemble ( t.module, text.take ( ), none, false, out, why ) )
		read_problem ( t, made.place, why );

	for ( encode_fixup& one : out.fixups )
		one.symbol = calls_symbol ( t, made.target );

	assembly_lower ( t, parts, out );
	lower_add ( t, ir_op::TRAP, ir_type::NONE );
	statements_end ( t );

	return true;

}

void code::thunks_emit ( translation& t, int32_t function_index ) {

	replay_state before;
	int32_t previous = t.emit;

	templates_save ( t, before );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;

	if ( thunks_passes_on ( t, function_index, t.functions [ function_index ].move, false ) ) {

		t.emit = previous;
		templates_restore ( t, before );

		return;

	}

	statements_begin ( t, function_index, -1 );

	const function made = t.functions [ function_index ];
	int32_t returned = types_at ( t.types, made.type ).base;
	int32_t self = thunks_object ( t, t.emissions [ t.emit ].this_value, made.move );
	int32_t result = calls_forward ( t, -1, calls_symbol ( t, made.target ), self, -1, t.emissions [ t.emit ].sret );

	lower_return ( t, thunks_result ( t, result, types_is_pointer ( t.types, returned ), made.move ) );
	statements_end ( t );
	t.emit = previous;
	templates_restore ( t, before );

}

void code::thunks_beside ( translation& t, int32_t function_index ) {

	int32_t record_index = t.functions [ function_index ].record;
	table_group group;

	if ( record_index < 0 || ( t.functions [ function_index ].flags & FUNCTION_VIRTUAL ) == 0 || ( t.functions [ function_index ].flags & FUNCTION_INLINE ) )
		return;

	tables_build ( t, record_index, { record_index, 0 }, group );

	for ( const table_item& item : group.items )
		if ( item.chosen.function == function_index && thunks_needed ( item.move ) )
			images_target ( t, item );

}