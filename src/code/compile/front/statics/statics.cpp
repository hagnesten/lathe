#include "code/compile/front/statics/statics.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/starting/starting.h"
#include "code/compile/front/guides/guides.h"
#include "code/compile/front/plain_c/counted/counted.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/declarations/members/members.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/statements/locals/locals.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/system_names/linked/linked.h"
#include "code/compile/front/threading/threading.h"

void code::statics_local ( translation& t, const specifiers& given ) {

	if ( read_mark ( t, ";" ) && declarations_is_anonymous ( t, given ) ) {

		declarations_anonymous_static ( t, given, statics_one );
		t.at++;

		return;

	}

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

int32_t code::statics_type ( translation& t, const specifiers& given, const declarator& named ) {

	int32_t type = guides_ahead ( t, named.type, named.place );

	if ( closures_has_auto ( t, type ) )
		type = declarations_deduce ( t, type, given.is_constexpr );
	else if ( given.is_constexpr )
		type = declarations_constant_type ( t, type );

	if ( counted_is ( t, type ) ) {

		read_problem ( t, named.place, "an array that outlives its function needs a constant size" );

		return types_array ( t.types, types_at ( t.types, type ).base, 1 );

	}

	if ( types_kind ( t.types, type ) == type_kind::ARRAY && types_at ( t.types, type ).length < 0 ) {

		int64_t length = initialize_unsized_length ( t, type );

		if ( length > 0 )
			type = types_array ( t.types, types_at ( t.types, type ).base, length );

	}

	return type;

}

int32_t code::statics_declare ( translation& t, const declarator& named, int32_t type ) {

	int32_t owner = t.module.functions [ t.emissions [ t.emit ].ir ].symbol;
	int32_t number = t.emissions [ t.emit ].statics++;
	int32_t index = t.variables.count ( );
	variable& made = t.variables.emplace ( );
	stock::writer spelled;
	stock::writer shown;

	made.name = named.name;
	made.type = type;
	made.storage = storage_kind::GLOBAL;
	made.place = named.place;
	made.scope = t.current;

	if ( t.module.system == os::system_kind::LINUX && !t.module.symbols [ owner ].local )
		linked_variable ( t, index, "_Z", spelled );
	else if ( t.module.system == os::system_kind::WINDOWS && !t.module.symbols [ owner ].local )
		mangle_kept ( t, index, spelled );
	else
		spelled.add ( t.module.symbols [ owner ].name ).add ( "::" ).add ( names_letters ( t.names, named.name ) ).letter ( '#' ).number ( number );

	shown.add ( t.module.symbols [ owner ].shown ).add ( "::" ).add ( names_letters ( t.names, named.name ) ).letter ( '#' ).number ( number );
	int32_t symbol = statics_data ( t, spelled, scopes_size ( t, type ), scopes_align ( t, type ), owner );
	t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );
	t.variables [ index ].symbol = symbol;
	statements_only_once ( t, named.name, 0, named.place );

	int32_t declared = scopes_declare ( t, t.current, named.name, symbol_kind::VARIABLE );
	t.symbols [ declared ].entity = index;
	t.symbols [ declared ].type = type;

	return index;

}

bool code::statics_constexpr ( translation& t, const specifiers& given, const declarator& named ) {

	int32_t start = t.at;
	int32_t type = statics_type ( t, given, named );
	type_kind kind = types_kind ( t.types, type );

	if ( t.discard || ( kind != type_kind::ARRAY && kind != type_kind::RECORD && kind != type_kind::POINTER && kind != type_kind::MEMBER ) || scopes_size ( t, type ) < 0 || cleanup_needed ( t, type ) )
		return false;

	int32_t symbol = t.variables [ statics_declare ( t, named, type ) ].symbol;

	if ( statics_constant ( t, symbol, type, named.place ) ) {

		declarations_mark ( t, symbol, given, named );

		return true;

	}

	t.module.symbols [ symbol ].defined = false;
	t.at = start;

	return false;

}

void code::statics_one ( translation& t, const specifiers& given, declarator& named ) {

	int32_t type = statics_type ( t, given, named );
	type_kind kind = types_kind ( t.types, type );

	if ( kind == type_kind::VOID || kind == type_kind::AUTO ) {

		read_problem ( t, named.place, kind == type_kind::AUTO ? "auto needs one value to take its type from" : "a variable cannot be void" );

		return;

	}

	if ( !scopes_complete ( t, type, named.place ) )
		return;

	int32_t index = statics_declare ( t, named, type );
	int32_t symbol = t.variables [ index ].symbol;
	declarations_learn ( t, index, given.is_constexpr );
	bool has_initializer = read_mark ( t, "=" ) || read_mark ( t, "{" ) || read_mark ( t, "(" );
	bool plain = !cleanup_needed ( t, type ) && ( given.is_constexpr || initialize_constructors ( t, type ) < 0 );
	bool constant = plain && !read_mark ( t, "(" ) && ( has_initializer || !initialize_needs_code ( t, type ) ) && statics_constant ( t, symbol, type, named.place );

	if ( constant )
		declarations_mark ( t, symbol, given, named );

	if ( given.is_thread_local ) {

		if ( constant ) {

			statics_make_thread ( t, symbol );

			return;

		}

		if ( t.c_year > 0 ) {

			read_problem ( t, named.place, "a thread_local set at run time needs C++; give it a constant value" );
			statics_skip_initializer ( t );

			return;

		}

		stock::writer whole;

		whole.add ( t.module.symbols [ symbol ].name );
		statics_data ( t, whole, scopes_size ( t, type ), scopes_align ( t, type ), t.module.functions [ t.emissions [ t.emit ].ir ].symbol );
		declarations_mark ( t, symbol, given, named );
		threading_local ( t, index, type, has_initializer, named.place );

		return;

	}

	if ( constant )
		return;

	stock::writer again;
	again.add ( t.module.symbols [ symbol ].name );
	statics_data ( t, again, scopes_size ( t, type ), scopes_align ( t, type ), t.module.functions [ t.emissions [ t.emit ].ir ].symbol );
	declarations_mark ( t, symbol, given, named );
	statics_guarded ( t, index, symbol, type, has_initializer, named.place );

}

void code::statics_skip_initializer ( translation& t ) {

	if ( read_mark ( t, "=" ) )
		t.at = read_element_end ( t, t.at, false );
	else if ( read_mark ( t, "(" ) || read_mark ( t, "{" ) )
		read_skip_balanced ( t );

}

int32_t code::statics_held ( translation& t, int32_t symbol, int32_t type ) {

	const stock::text& name = t.module.symbols [ symbol ].name;
	stock::writer kept;

	if ( t.module.system == os::system_kind::LINUX && !t.module.symbols [ symbol ].local )
		statics_special_name ( t, symbol, "_ZGR", kept );
	else
		kept.add ( name ).add ( "@value" );

	if ( t.module.system == os::system_kind::LINUX && !t.module.symbols [ symbol ].local )
		kept.letter ( '_' );

	bool threaded = threading_is ( t, symbol );
	int32_t made = statics_data ( t, kept, scopes_size ( t, type ), scopes_align ( t, type ), symbol );

	if ( threaded )
		statics_make_thread ( t, made );

	return made;

}

void code::statics_refer ( translation& t, int32_t symbol, int32_t type, int32_t place ) {

	int32_t target = -1;
	operand value;

	if ( !initialize_one_value ( t, value ) )
		read_problem ( t, place, "a reference needs a value to refer to" );

	if ( expressions_is_bad ( value ) )
		return;

	if ( value.lvalue ) {

		target = initialize_reference ( t, type, value, true, place );

	} else {

		int32_t referred = types_unqualified ( t.types, types_referred ( t.types, type ) );
		int32_t holder = statics_held ( t, symbol, referred );
		init_place at;

		target = threading_address ( t, holder );
		at.address = target;

		if ( value.kind == operand_kind::BRACED ) {

			int32_t end = t.at;

			t.at = static_cast < int32_t > ( value.number );
			aggregates_braced ( t, at, referred, place );
			t.at = end;

		} else {

			initialize_from ( t, at, referred, value, place );

		}

		if ( cleanup_needed ( t, referred ) ) {

			int32_t index = t.variables.count ( );
			variable& made = t.variables.emplace ( );

			made.type = referred;
			made.storage = storage_kind::GLOBAL;
			made.place = place;
			made.symbol = holder;
			statics_at_exit ( t, index, place );

		}

	}

	lower_store ( t, threading_address ( t, symbol ), target );

}

void code::statics_special_name ( const translation& t, int32_t symbol, const char* prefix, stock::writer& out ) {

	const stock::text& name = t.module.symbols [ symbol ].name;

	out.add ( prefix );

	if ( name.starts ( "_Z" ) )
		out.add ( name.part ( 2, name.size ( ) - 2 ) );
	else
		out.number ( name.size ( ) ).add ( name );

}

void code::statics_guard_name ( const translation& t, int32_t symbol, stock::writer& out ) {

	const stock::text& name = t.module.symbols [ symbol ].name;

	if ( t.module.system != os::system_kind::LINUX || t.module.symbols [ symbol ].local )
		out.add ( name ).add ( "@guard" );
	else
		statics_special_name ( t, symbol, "_ZGV", out );

}

int32_t code::statics_guard ( translation& t, int32_t variable_index, int32_t symbol, int32_t owner ) {

	int32_t size = t.module.system == os::system_kind::LINUX ? STATICS_GUARD_SIZE : 4;
	stock::writer named;
	stock::writer shown;

	if ( t.module.system == os::system_kind::WINDOWS && !t.module.symbols [ symbol ].local )
		mangle_kept_guard ( t, variable_index, t.emissions [ t.emit ].guarded - 1, named );
	else
		statics_guard_name ( t, symbol, named );

	shown.add ( t.module.symbols [ symbol ].shown ).add ( "@guard" );

	int32_t made = statics_data ( t, named, size, size, owner );

	t.module.symbols [ made ].shown = shown.take ( );

	return made;

}

void code::statics_let_guard ( translation& t, int32_t guard ) {

	if ( t.module.system == os::system_kind::LINUX )
		lower_call ( t, ir_type::NONE, -1, images_outside ( t, STATICS_GUARD_DROP, ir_symbol_kind::FUNCTION ), &guard, 1 );
	else
		lower_store ( t, guard, lower_constant ( t, ir_type::I32, STATICS_UNSTARTED ) );

}

void code::statics_guarded_called ( translation& t, int32_t variable_index, int32_t symbol, int32_t type, bool has_initializer, int32_t place ) {

	int32_t guard = lower_symbol ( t, statics_guard ( t, variable_index, symbol, t.module.functions [ t.emissions [ t.emit ].ir ].symbol ) );
	int32_t slow = lower_block ( t );
	int32_t build = lower_block ( t );
	int32_t done = lower_block ( t );

	int32_t started = lower_load ( t, ir_type::I8, guard );

	lower_ordered ( t, started );
	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, started, lower_constant ( t, ir_type::I8, 0 ) ), slow, done );
	lower_enter ( t, slow );

	int32_t mine = lower_call ( t, ir_type::I32, -1, images_outside ( t, STATICS_GUARD_TAKE, ir_symbol_kind::FUNCTION ), &guard, 1 );

	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, mine, lower_constant ( t, ir_type::I32, 0 ) ), build, done );
	lower_enter ( t, build );

	int32_t depth = cleanup_depth ( t );

	cleanup_hold_guard ( t, guard );
	statics_build ( t, variable_index, symbol, type, has_initializer, place );
	cleanup_let_go ( t, depth );
	lower_call ( t, ir_type::NONE, -1, images_outside ( t, STATICS_GUARD_DONE, ir_symbol_kind::FUNCTION ), &guard, 1 );
	lower_jump ( t, done );
	lower_enter ( t, done );

}

void code::statics_guarded ( translation& t, int32_t variable_index, int32_t symbol, int32_t type, bool has_initializer, int32_t place ) {

	t.emissions [ t.emit ].guarded++;

	if ( !lower_live ( t ) ) {

		statics_skip_initializer ( t );

		return;

	}

	if ( t.module.system == os::system_kind::LINUX )
		return statics_guarded_called ( t, variable_index, symbol, type, has_initializer, place );

	int32_t guard_symbol = statics_guard ( t, variable_index, symbol, t.module.functions [ t.emissions [ t.emit ].ir ].symbol );
	int32_t guard = lower_symbol ( t, guard_symbol );
	int32_t slow = lower_block ( t );
	int32_t head = lower_block ( t );
	int32_t seen = lower_block ( t );
	int32_t wait = lower_block ( t );
	int32_t build = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_branch ( t, lower_add ( t, ir_op::LT_S, ir_type::B, lower_load ( t, ir_type::I32, guard ), lower_constant ( t, ir_type::I32, STATICS_STARTING ) ), done, slow );
	lower_enter ( t, slow );
	lower_jump ( t, head );
	lower_enter ( t, head );

	int32_t old = lower_add ( t, ir_op::ATOMIC_CAS, ir_type::I32, lower_symbol ( t, guard_symbol ), lower_constant ( t, ir_type::I32, STATICS_UNSTARTED ), lower_constant ( t, ir_type::I32, STATICS_STARTING ) );

	lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, old, lower_constant ( t, ir_type::I32, STATICS_UNSTARTED ) ), build, seen );
	lower_enter ( t, seen );
	lower_branch ( t, lower_add ( t, ir_op::LT_S, ir_type::B, old, lower_constant ( t, ir_type::I32, STATICS_STARTING ) ), done, wait );
	lower_enter ( t, wait );
	lower_add ( t, ir_op::PAUSE, ir_type::NONE );
	lower_jump ( t, head );
	lower_enter ( t, build );

	int32_t depth = cleanup_depth ( t );

	cleanup_hold_guard ( t, guard );
	statics_build ( t, variable_index, symbol, type, has_initializer, place );
	cleanup_let_go ( t, depth );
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

	if ( t.module.system != os::system_kind::WINDOWS )
		return -1;

	int32_t index = statics_replaceable ( t, STATICS_TLS_INDEX, statics_support_symbol ( t, STATICS_TLS_OWN_INDEX, ir_symbol_kind::DATA, nullptr, 4, 4 ) );
	int32_t start = statics_support_symbol ( t, STATICS_TLS_START, ir_symbol_kind::THREAD, ".tls", 0, 1 );
	int32_t end = statics_support_symbol ( t, STATICS_TLS_END, ir_symbol_kind::THREAD, ".tls$ZZZ", 1, 1 );
	int32_t callbacks = statics_support_symbol ( t, STATICS_TLS_CALLBACKS, ir_symbol_kind::READ_ONLY, nullptr, 8, 8 );
	int32_t directory = ir_symbol_find ( t.module, STATICS_TLS_OWN_USED, stock::length ( STATICS_TLS_OWN_USED ) );

	if ( directory < 0 ) {

		directory = statics_support_symbol ( t, STATICS_TLS_OWN_USED, ir_symbol_kind::READ_ONLY, nullptr, STATICS_TLS_DIRECTORY_SIZE, 8 );
		statics_replaceable ( t, STATICS_TLS_USED, directory );
		t.module.symbols [ directory ].kept = true;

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
	t.module.symbols [ symbol ].shared = true;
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

void code::statics_build ( translation& t, int32_t variable_index, int32_t symbol, int32_t type, bool has_initializer, int32_t place ) {

	int32_t mark = cleanup_mark ( t );
	int32_t address = threading_address ( t, symbol );

	if ( types_is_reference ( t.types, type ) ) {

		statics_refer ( t, symbol, type, place );

	} else if ( has_initializer ) {

		initialize_local ( t, address, type, place );

	} else {

		init_place at;

		at.address = address;
		initialize_default ( t, at, type, place );

	}

	cleanup_flush ( t, mark, place );

	if ( cleanup_needed ( t, type ) )
		statics_at_exit ( t, variable_index, place );

}

bool code::statics_global ( translation& t, int32_t variable_index, int32_t type, bool has_initializer, int32_t place ) {

	int32_t symbol = t.variables [ variable_index ].symbol;
	int32_t start = t.at;
	bool threaded = threading_is ( t, symbol );

	if ( !cleanup_needed ( t, type ) && statics_constant ( t, symbol, type, place ) )
		return true;

	stock::writer name;
	stock::writer spelled;
	int32_t index = t.functions.count ( );
	function& made = t.functions.emplace ( );

	name.add ( t.module.symbols [ symbol ].name );
	statics_data ( t, name, scopes_size ( t, type ), scopes_align ( t, type ), symbol );

	if ( threaded )
		statics_make_thread ( t, symbol );

	spelled.add ( name.get ( ), name.size ( ) ).add ( "@start" );
	made.name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );
	made.scope = t.current;
	made.context = t.current;
	made.type = types_function ( t.types, types_builtin ( type_kind::VOID ), nullptr, 0, false );
	made.flags = t.module.symbols [ symbol ].shared ? FUNCTION_INLINE : FUNCTION_INTERNAL;
	made.place = place;
	made.made = function_made::GLOBAL_START;
	made.target = variable_index;
	made.body_first = has_initializer ? start : -1;
	t.variables [ variable_index ].starter = index;
	t.at = start;

	if ( has_initializer )
		statics_skip_initializer ( t );

	int32_t holder = scopes_record_of ( t, t.variables [ variable_index ].scope );

	if ( holder < 0 || !scopes_templated ( t, holder ) )
		statics_start ( t, variable_index );

	return true;

}

void code::statics_start ( translation& t, int32_t variable_index ) {

	int32_t starter = t.variables [ variable_index ].starter;

	if ( starter < 0 )
		return;

	stock::writer name;
	ir_relocation aimed;
	int32_t symbol = t.variables [ variable_index ].symbol;

	t.variables [ variable_index ].starter = -1;

	if ( threading_is ( t, symbol ) )
		return threading_start ( t, variable_index, starter );

	if ( !t.module.symbols [ symbol ].shared && starting_takes ( t, starter ) )
		return;

	aimed.symbol = calls_symbol ( t, starter );
	calls_request ( t, starter, t.functions [ starter ].place );
	name.add ( t.module.symbols [ symbol ].name ).add ( "@starter" );

	ir_symbol& made = t.module.symbols [ statics_data ( t, name, 8, 8, symbol ) ];

	made.relocations.push ( aimed );
	made.section = STATICS_START_SECTION;
	made.kind = ir_symbol_kind::READ_ONLY;
	made.firm = true;
	made.local = true;
	made.follows = symbol;

	if ( t.module.symbols [ symbol ].shared )
		t.source.directives.add ( " /INCLUDE:\"" ).add ( t.module.symbols [ symbol ].name ).letter ( '"' );

}

void code::statics_emit_starter ( translation& t, int32_t function_index ) {

	replay_state before;
	int32_t previous = t.emit;
	const function one = t.functions [ function_index ];
	const variable target = t.variables [ one.target ];

	templates_save ( t, before );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;
	statements_begin ( t, function_index, -1 );
	t.at = one.body_first;

	bool threaded = threading_is ( t, target.symbol );

	if ( ( t.module.system == os::system_kind::LINUX || threaded ) && t.module.symbols [ target.symbol ].shared ) {

		int32_t guard = threaded ? threading_address ( t, threading_variable_guard ( t, target.symbol ) ) : lower_symbol ( t, statics_guard ( t, one.target, target.symbol, target.symbol ) );
		int32_t build = lower_block ( t );
		int32_t done = lower_block ( t );

		lower_branch ( t, lower_add ( t, ir_op::EQ, ir_type::B, lower_load ( t, ir_type::I8, guard ), lower_constant ( t, ir_type::I8, 0 ) ), build, done );
		lower_enter ( t, done );
		lower_return ( t, -1 );
		lower_enter ( t, build );
		lower_store ( t, guard, lower_constant ( t, ir_type::I8, 1 ) );

	}

	statics_build ( t, one.target, target.symbol, target.type, one.body_first >= 0, one.place );
	statements_end ( t );
	t.emit = previous;
	templates_restore ( t, before );

}

void code::statics_at_exit ( translation& t, int32_t variable_index, int32_t place ) {

	const char* name = "atexit";
	int32_t destroyer = statics_destroyer ( t, variable_index, place );

	if ( threading_is ( t, t.variables [ variable_index ].symbol ) )
		return threading_leave ( t, calls_symbol ( t, destroyer ) );

	int32_t pointer = lower_symbol ( t, calls_symbol ( t, destroyer ) );
	int32_t fallback = statics_nothing ( t );
	int32_t symbol = ir_symbol_find ( t.module, name, stock::length ( name ) );

	if ( symbol < 0 )
		symbol = ir_symbol_add ( t.module, name, stock::length ( name ), ir_symbol_kind::FUNCTION );

	t.module.symbols [ symbol ].fallback = fallback;
	lower_call ( t, ir_type::I32, -1, symbol, &pointer, 1 );

}

void code::statics_emit_destroyer ( translation& t, int32_t function_index ) {

	replay_state before;
	int32_t previous = t.emit;

	templates_save ( t, before );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;
	statements_begin ( t, function_index, -1 );

	const variable target = t.variables [ t.functions [ function_index ].target ];

	cleanup_destroy ( t, threading_address ( t, target.symbol ), target.type, t.functions [ function_index ].place );
	statements_end ( t );
	t.emit = previous;
	templates_restore ( t, before );

}