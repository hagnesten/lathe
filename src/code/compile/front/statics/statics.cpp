#include "code/compile/front/statics/statics.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/cleanup/cleanup.h"

void code::statics_local ( translation& t, const specifiers& given ) {

	for ( ;; ) {

		declarator named;

		if ( !declarations_declarator ( t, given.type, named, false ) || named.name < 0 ) {

			if ( named.name < 0 && !read_failed ( t ) )
				read_problem ( t, named.place, "this declaration needs a name" );

			read_skip_statement ( t );

			return;

		}

		statics_one ( t, given, named );

		if ( read_failed ( t ) ) {

			read_skip_statement ( t );

			return;

		}

		if ( read_take_mark ( t, "," ) )
			continue;

		if ( !read_expect ( t, ";" ) )
			read_skip_statement ( t );

		return;

	}

}

int32_t code::statics_data ( translation& t, const stock::writer& name, int64_t size, int32_t align, int32_t owner ) {

	int32_t symbol = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( symbol < 0 )
		symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::DATA );

	ir_symbol& made = t.module.symbols [ symbol ];

	made.kind = ir_symbol_kind::DATA;
	made.defined = true;
	made.local = t.module.symbols [ owner ].local;
	made.shared = t.module.symbols [ owner ].shared;
	made.size = size > 0 ? size : 1;
	made.align = align;
	made.bytes.fill ( static_cast < int32_t > ( made.size ), 0 );
	made.relocations.clear ( );
	made.file = t.module.symbols [ owner ].file;
	made.line = t.module.symbols [ owner ].line;

	return symbol;

}

bool code::statics_constant ( translation& t, int32_t symbol, int32_t type, int32_t place ) {

	int32_t start = t.at;
	int32_t failures = t.quiet_failures;

	t.quiet++;

	bool fine = initialize_global ( t, symbol, type, place ) && t.quiet_failures == failures;

	t.quiet--;
	t.quiet_failures = failures;

	if ( fine )
		return true;

	t.at = start;

	return false;

}

void code::statics_one ( translation& t, const specifiers& given, declarator& named ) {

	int32_t type = named.type;
	type_kind kind = types_kind ( t.types, type );

	if ( kind == type_kind::AUTO ) {

		type = declarations_deduce ( t, type, given.is_constexpr );
		kind = types_kind ( t.types, type );

	} else if ( given.is_constexpr && kind != type_kind::ARRAY ) {

		type = types_qualified ( t.types, type, TYPES_CONST );

	}

	if ( kind == type_kind::VOID || kind == type_kind::AUTO || kind == type_kind::FUNCTION || kind == type_kind::REFERENCE || kind == type_kind::RVALUE ) {

		read_problem ( t, named.place, kind == type_kind::AUTO ? "a static local declared auto needs = and a value to take its type from" : kind == type_kind::VOID ? "a variable cannot be void" : kind == type_kind::FUNCTION ? "local function declarations are not supported" : "a static local reference is not supported yet" );

		return;

	}

	if ( !scopes_complete ( t, type, named.place ) )
		return;

	int32_t owner = t.module.functions [ t.emissions [ t.emit ].ir ].symbol;
	int32_t number = t.emissions [ t.emit ].statics++;
	stock::writer spelled;
	stock::writer shown;

	spelled.add ( t.module.symbols [ owner ].name ).add ( "::" ).add ( names_letters ( t.names, named.name ) ).letter ( '#' ).number ( number );
	shown.add ( t.module.symbols [ owner ].shown ).add ( "::" ).add ( names_letters ( t.names, named.name ) ).letter ( '#' ).number ( number );

	int32_t symbol = statics_data ( t, spelled, scopes_size ( t, type ), scopes_align ( t, type ), owner );

	t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );
	int32_t index = t.variables.count ( );
	variable& made = t.variables.emplace ( );

	made.name = named.name;
	made.type = type;
	made.storage = storage_kind::GLOBAL;
	made.place = named.place;
	made.symbol = symbol;

	int32_t declared = scopes_declare ( t, t.current, named.name, symbol_kind::VARIABLE );

	t.symbols [ declared ].entity = index;
	t.symbols [ declared ].type = type;

	bool has_initializer = read_mark ( t, "=" ) || read_mark ( t, "{" ) || read_mark ( t, "(" );

	if ( types_is_integer ( t.types, type ) && types_is_const ( t.types, type ) && read_mark ( t, "=" ) ) {

		int32_t start = t.at;
		int32_t failures = t.quiet_failures;
		operand value;

		t.at++;
		t.quiet++;

		bool known = expressions_constant ( t, value ) && t.quiet_failures == failures;

		t.quiet--;
		t.quiet_failures = failures;
		t.at = start;

		if ( known ) {

			t.variables [ index ].known = true;
			t.variables [ index ].number = value.number;

		}

	}

	bool plain = !cleanup_needed ( t, type ) && initialize_constructors ( t, type ) < 0;
	bool constant = plain && !read_mark ( t, "(" ) && ( has_initializer || !initialize_needs_code ( t, type ) ) && statics_constant ( t, symbol, type, named.place );

	if ( constant )
		declarations_mark ( t, symbol, given, named );

	if ( given.is_thread_local ) {

		if ( constant ) {

			statics_make_thread ( t, symbol );

			return;

		}

		read_problem ( t, named.place, "a thread_local set at run time is not supported yet; give it a constant value" );

		if ( read_mark ( t, "=" ) )
			t.at = read_element_end ( t, t.at, false );
		else if ( read_mark ( t, "(" ) || read_mark ( t, "{" ) )
			read_skip_balanced ( t );

		return;

	}

	if ( constant )
		return;

	stock::writer again;

	again.add ( spelled.get ( ), spelled.size ( ) );
	statics_data ( t, again, scopes_size ( t, type ), scopes_align ( t, type ), owner );
	declarations_mark ( t, symbol, given, named );
	statics_guarded ( t, index, symbol, type, has_initializer, named.place );

}

void code::statics_guarded ( translation& t, int32_t variable_index, int32_t symbol, int32_t type, bool has_initializer, int32_t place ) {

	stock::writer named;
	stock::writer shown;

	named.add ( t.module.symbols [ symbol ].name ).add ( "@guard" );
	shown.add ( t.module.symbols [ symbol ].shown ).add ( "@guard" );

	int32_t owner = t.module.functions [ t.emissions [ t.emit ].ir ].symbol;
	int32_t guard_symbol = statics_data ( t, named, 4, 4, owner );

	t.module.symbols [ guard_symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );

	if ( !lower_live ( t ) ) {

		if ( read_mark ( t, "=" ) )
			t.at = read_element_end ( t, t.at, false );
		else if ( read_mark ( t, "(" ) || read_mark ( t, "{" ) )
			read_skip_balanced ( t );

		return;

	}

	int32_t guard = lower_symbol ( t, guard_symbol );
	int32_t slow = lower_block ( t );
	int32_t head = lower_block ( t );
	int32_t seen = lower_block ( t );
	int32_t wait = lower_block ( t );
	int32_t build = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, lower_load ( t, ir_type::I32, guard ), lower_constant ( t, ir_type::I32, STATICS_DONE ) ), done, slow );
	lower_enter ( t, slow );
	lower_jump ( t, head );
	lower_enter ( t, head );

	int32_t old = lower_add ( t, ir_op::ATOMIC_CAS, ir_type::I32, lower_symbol ( t, guard_symbol ), lower_constant ( t, ir_type::I32, STATICS_UNSTARTED ), lower_constant ( t, ir_type::I32, STATICS_STARTING ) );

	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, old, lower_constant ( t, ir_type::I32, STATICS_UNSTARTED ) ), build, seen );
	lower_enter ( t, seen );
	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, old, lower_constant ( t, ir_type::I32, STATICS_DONE ) ), done, wait );
	lower_enter ( t, wait );
	lower_add ( t, ir_op::PAUSE, ir_type::NONE );
	lower_jump ( t, head );
	lower_enter ( t, build );

	int32_t mark = cleanup_mark ( t );
	int32_t address = lower_symbol ( t, symbol );

	if ( has_initializer ) {

		initialize_local ( t, address, type, place );

	} else {

		init_place at;

		at.address = address;
		initialize_default ( t, at, type, place );

	}

	cleanup_flush ( t, mark, place );

	if ( cleanup_needed ( t, type ) )
		statics_at_exit ( t, variable_index, place );

	lower_store ( t, lower_symbol ( t, guard_symbol ), lower_constant ( t, ir_type::I32, STATICS_DONE ) );
	lower_jump ( t, done );
	lower_enter ( t, done );

}

int32_t code::statics_support_symbol ( translation& t, const char* name, ir_symbol_kind kind, const char* section, int64_t size, int32_t align ) {

	int32_t symbol = ir_symbol_find ( t.module, name, stock::length ( name ) );

	if ( symbol >= 0 )
		return symbol;

	symbol = ir_symbol_add ( t.module, name, stock::length ( name ), kind );

	ir_symbol& made = t.module.symbols [ symbol ];

	made.kind = kind;
	made.defined = true;
	made.shared = true;
	made.firm = true;
	made.size = size;
	made.align = align;
	made.bytes.fill ( static_cast < int32_t > ( size ), 0 );

	if ( section )
		made.section = stock::text ( section );

	return symbol;

}

int32_t code::statics_replaceable ( translation& t, const char* name, int32_t own ) {

	int32_t symbol = ir_symbol_find ( t.module, name, stock::length ( name ) );

	if ( symbol < 0 )
		symbol = ir_symbol_add ( t.module, name, stock::length ( name ), ir_symbol_kind::DATA );

	if ( !t.module.symbols [ symbol ].defined )
		t.module.symbols [ symbol ].fallback = own;

	return symbol;

}

int32_t code::statics_thread_support ( translation& t ) {

	int32_t index = statics_replaceable ( t, STATICS_TLS_INDEX, statics_support_symbol ( t, STATICS_TLS_OWN_INDEX, ir_symbol_kind::DATA, nullptr, 4, 4 ) );
	int32_t start = statics_support_symbol ( t, STATICS_TLS_START, ir_symbol_kind::THREAD, ".tls", 1, 1 );
	int32_t end = statics_support_symbol ( t, STATICS_TLS_END, ir_symbol_kind::THREAD, ".tls$ZZZ", 1, 1 );
	int32_t callbacks = statics_support_symbol ( t, STATICS_TLS_CALLBACKS, ir_symbol_kind::READ_ONLY, nullptr, 8, 8 );
	int32_t directory = ir_symbol_find ( t.module, STATICS_TLS_OWN_USED, stock::length ( STATICS_TLS_OWN_USED ) );

	if ( directory < 0 ) {

		directory = statics_support_symbol ( t, STATICS_TLS_OWN_USED, ir_symbol_kind::READ_ONLY, nullptr, STATICS_TLS_DIRECTORY_SIZE, 8 );
		statics_replaceable ( t, STATICS_TLS_USED, directory );
		t.module.symbols [ directory ].bytes [ STATICS_TLS_ALIGNMENT_BYTE ] = STATICS_TLS_ALIGN_16;

		const int32_t targets [ 4 ] = { start, end, index, callbacks };

		for ( int32_t i = 0; i < 4; i++ ) {

			ir_relocation moved;

			moved.offset = i * 8;
			moved.symbol = targets [ i ];
			t.module.symbols [ directory ].relocations.push ( moved );

		}

	}

	return index;

}

void code::statics_make_thread ( translation& t, int32_t symbol ) {

	ir_symbol& one = t.module.symbols [ symbol ];
	int64_t size = one.size > 0 ? one.size : 1;

	one.kind = ir_symbol_kind::THREAD;

	if ( one.bytes.count ( ) < size ) {

		int32_t kept = one.bytes.count ( );

		one.bytes.resize ( static_cast < int32_t > ( size ) );

		for ( int32_t i = kept; i < size; i++ )
			one.bytes [ i ] = 0;

	}

	statics_thread_support ( t );

}

int32_t code::statics_nothing ( translation& t ) {

	const char* name = "(no atexit)";
	int32_t found = ir_symbol_find ( t.module, name, stock::length ( name ) );

	if ( found >= 0 )
		return found;

	int32_t ir = t.module.functions.count ( );

	t.module.functions.emplace ( );

	int32_t symbol = ir_symbol_add ( t.module, name, stock::length ( name ), ir_symbol_kind::FUNCTION );
	ir_function& made = t.module.functions [ ir ];

	t.module.symbols [ symbol ].function = ir;
	t.module.symbols [ symbol ].defined = true;
	t.module.symbols [ symbol ].local = true;
	t.module.symbols [ symbol ].firm = true;
	made.symbol = symbol;
	made.result = ir_type::I32;
	made.parameters.push ( ir_type::I64 );
	made.entry = ir_block_add ( made );
	ir_block_enter ( made, made.entry );
	ir_return ( made, ir_constant ( made, ir_type::I32, 0 ) );

	return symbol;

}

int32_t code::statics_destroyer ( translation& t, int32_t variable_index, int32_t place ) {

	int32_t type = types_function ( t.types, types_builtin ( type_kind::VOID ), nullptr, 0, false );
	int32_t name = names_intern ( t.names, "(destroy static)" );
	int32_t index = t.functions.count ( );
	function& made = t.functions.emplace ( );

	made.name = name;
	made.scope = ENTITIES_GLOBAL_SCOPE;
	made.context = ENTITIES_GLOBAL_SCOPE;
	made.type = type;
	made.flags = FUNCTION_INTERNAL;
	made.place = place;
	made.made = function_made::STATIC_DESTROY;
	made.target = variable_index;

	return index;

}

void code::statics_at_exit ( translation& t, int32_t variable_index, int32_t place ) {

	const char* name = "atexit";
	int32_t destroyer = statics_destroyer ( t, variable_index, place );
	int32_t pointer = lower_symbol ( t, calls_symbol ( t, destroyer ) );
	int32_t fallback = statics_nothing ( t );
	int32_t symbol = ir_symbol_find ( t.module, name, stock::length ( name ) );

	if ( symbol < 0 )
		symbol = ir_symbol_add ( t.module, name, stock::length ( name ), ir_symbol_kind::FUNCTION );

	t.module.symbols [ symbol ].fallback = fallback;
	lower_call ( t, ir_type::I32, -1, symbol, &pointer, 1 );

}

void code::statics_emit_destroyer ( translation& t, int32_t function_index ) {

	stock::list < pack_index > packs;
	int32_t at = 0;
	int32_t current = 0;
	bool pattern = false;
	bool angle = false;
	int32_t split = -1;
	bool discard = false;
	int32_t previous = t.emit;

	templates_save ( t, packs, at, current, pattern, angle, split, discard );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;
	statements_begin ( t, function_index, -1 );

	const variable target = t.variables [ t.functions [ function_index ].target ];

	cleanup_destroy ( t, lower_symbol ( t, target.symbol ), target.type, t.functions [ function_index ].place );
	statements_end ( t );
	t.emit = previous;
	templates_restore ( t, packs, at, current, pattern, angle, split, discard );

}