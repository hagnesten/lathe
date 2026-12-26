#include "code/compile/front/dynamic/dynamic.h"
#include "code/compile/front/hidden_offsets/hidden_offsets.h"
#include "code/compile/front/aggregates/aggregates.h"
#include "code/compile/front/guides/guides.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/system_layout/tables/tables.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/covariant/covariant.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/system_layout/thunks/thunks.h"
#include "code/compile/front/templates/templates.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/statements/bodies/bodies.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/bases/bases.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/rtti/rtti.h"
#include "code/compile/front/throws/throws.h"

bool code::dynamic_is_allocation ( translation& t, int32_t name ) {

	if ( name < 0 || names_size ( t.names, name ) < 12 || names_letters ( t.names, name ) [ 8 ] != ' ' )
		return false;

	return name == dynamic_name ( t, true, false ) || name == dynamic_name ( t, true, true ) || name == dynamic_name ( t, false, false ) || name == dynamic_name ( t, false, true );

}

int32_t code::dynamic_name ( translation& t, bool allocating, bool array ) {

	return names_intern ( t.names, allocating ? ( array ? "operator new[]" : "operator new" ) : ( array ? "operator delete[]" : "operator delete" ) );

}

void code::dynamic_declare ( translation& t, const char* name, int32_t result, const int32_t* parameters, int32_t count, uint32_t flags ) {

	int32_t named = names_intern ( t.names, name );
	int32_t type = types_function ( t.types, result, parameters, count, false );

	if ( declarations_find_function ( t, ENTITIES_GLOBAL_SCOPE, named, type, 0, { } ) >= 0 )
		return;

	int32_t index = t.functions.count ( );
	int32_t place = t.at < t.token_count ? t.at : t.token_count - 1;
	function& made = t.functions.emplace ( );

	made.name = named;
	made.scope = ENTITIES_GLOBAL_SCOPE;
	made.context = ENTITIES_GLOBAL_SCOPE;
	made.type = type;
	made.flags = flags | FUNCTION_OPERATOR | FUNCTION_IMPLICIT;
	made.place = place;

	int32_t declared = scopes_declare ( t, ENTITIES_GLOBAL_SCOPE, named, symbol_kind::FUNCTION );

	t.symbols [ declared ].entity = index;
	t.symbols [ declared ].type = type;

}

void code::dynamic_implicit ( translation& t ) {

	if ( t.dynamic_declared )
		return;

	t.dynamic_declared = true;

	int32_t size = types_size_type ( t.types );
	int32_t pointer = types_pointer ( t.types, types_builtin ( type_kind::VOID ) );
	int32_t none = types_builtin ( type_kind::VOID );
	int32_t one [ 1 ] = { size };
	int32_t freed [ 1 ] = { pointer };
	int32_t sized [ 2 ] = { pointer, size };

	dynamic_declare ( t, "operator new", pointer, one, 1, 0 );
	dynamic_declare ( t, "operator new[]", pointer, one, 1, 0 );
	dynamic_declare ( t, "operator delete", none, freed, 1, FUNCTION_NOEXCEPT );
	dynamic_declare ( t, "operator delete[]", none, freed, 1, FUNCTION_NOEXCEPT );
	dynamic_declare ( t, "operator delete", none, sized, 2, FUNCTION_NOEXCEPT );
	dynamic_declare ( t, "operator delete[]", none, sized, 2, FUNCTION_NOEXCEPT );

}

int32_t code::dynamic_lookup ( translation& t, int32_t record_index, int32_t name, bool global ) {

	if ( !global && record_index >= 0 ) {

		int32_t found = scopes_find_here ( t, t.records [ record_index ].members, name );

		if ( found >= 0 )
			return found;

	}

	dynamic_implicit ( t );

	return scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, name );

}

int32_t code::dynamic_align_type ( translation& t ) {

	if ( t.std_scope < 0 )
		return 0;

	int32_t found = scopes_find_here ( t, t.std_scope, names_intern ( t.names, "align_val_t" ) );

	return found >= 0 && t.symbols [ found ].kind == symbol_kind::TYPE ? t.symbols [ found ].type : 0;

}

code::operand code::dynamic_value ( int32_t type, int32_t value ) {

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = type;
	made.value = value;

	return made;

}

int32_t code::dynamic_record ( translation& t, int32_t type ) {

	int32_t plain = types_unqualified ( t.types, type );

	while ( types_kind ( t.types, plain ) == type_kind::ARRAY )
		plain = types_unqualified ( t.types, types_at ( t.types, plain ).base );

	return types_kind ( t.types, plain ) == type_kind::RECORD ? types_at ( t.types, plain ).entity : -1;

}

bool code::dynamic_counts_array ( translation& t, int32_t type ) {

	int32_t record_index = dynamic_record ( t, type );

	if ( record_index < 0 )
		return false;

	int32_t found = scopes_find_here ( t, t.records [ record_index ].members, dynamic_name ( t, false, true ) );

	return found >= 0 && dynamic_usual ( t, found, false, 0 ) < 0 && dynamic_usual ( t, found, true, 0 ) >= 0;

}

int64_t code::dynamic_cookie ( translation& t, int32_t type ) {

	if ( !cleanup_needed ( t, type ) && !dynamic_counts_array ( t, type ) )
		return 0;

	int64_t align = scopes_align ( t, type );

	return align > DYNAMIC_COOKIE ? align : DYNAMIC_COOKIE;

}

bool code::dynamic_abstract ( const translation& t, int32_t record_index ) {

	if ( t.module.system == os::system_kind::LINUX )
		return t.records [ record_index ].abstract;

	for ( int32_t one : t.records [ record_index ].slots )
		if ( t.functions [ one ].flags & FUNCTION_PURE )
			return true;

	for ( int32_t one : t.records [ record_index ].table_slots )
		if ( t.functions [ one ].flags & FUNCTION_PURE )
			return true;

	return false;

}

int32_t code::dynamic_new_type ( translation& t, operand& count, bool& counted ) {

	specifiers given;
	int32_t place = t.at;

	if ( !declarations_specifiers ( t, given ) || given.type == 0 ) {

		read_problem ( t, place, "expected a type after new" );

		return 0;

	}

	int32_t type = given.type;

	while ( read_take_mark ( t, "*" ) ) {

		type = types_pointer ( t.types, type );

		for ( ;; ) {

			if ( read_take ( t, KEYWORD_CONST ) )
				type = types_qualified ( t.types, type, TYPES_CONST );
			else if ( read_take ( t, KEYWORD_VOLATILE ) )
				type = types_qualified ( t.types, type, TYPES_VOLATILE );
			else
				break;

		}

	}

	if ( !read_mark ( t, "[" ) )
		return type;

	bool angle = t.in_angle;

	t.at++;
	counted = true;
	t.in_angle = false;

	bool open = read_mark ( t, "]" );

	if ( !open )
		count = expressions_parse ( t );

	t.in_angle = angle;

	if ( ( !open && expressions_is_bad ( count ) ) || !read_expect ( t, "]" ) )
		return 0;

	stock::list < int64_t > lengths;

	while ( read_mark ( t, "[" ) ) {

		int32_t length_place = t.at + 1;
		operand length;

		t.at++;

		if ( !expressions_constant ( t, length ) || !read_expect ( t, "]" ) )
			return 0;

		if ( length.number <= 0 ) {

			read_problem ( t, length_place, "an array length after the first must be above zero" );

			return 0;

		}

		lengths.push ( length.number );

	}

	for ( int32_t i = lengths.count ( ) - 1; i >= 0; i-- )
		type = types_array ( t.types, type, lengths [ i ] );

	if ( open && !read_mark ( t, "{" ) && !read_mark ( t, "(" ) ) {

		read_problem ( t, t.at, "new with [ ] and no length needs values to count" );

		return 0;

	}

	if ( open )
		count = convert_constant ( types_size_type ( t.types ), initialize_count ( t, type ) );

	return type;

}

code::ir_memory code::dynamic_memory ( translation& t, int32_t function_index ) {

	int32_t name = t.functions [ function_index ].name;

	if ( t.functions [ function_index ].record >= 0 || !dynamic_is_allocation ( t, name ) )
		return ir_memory::NONE;

	if ( dynamic_reserved_placement ( t, function_index ) )
		return ir_memory::PLACES;

	bool row = name == dynamic_name ( t, true, true ) || name == dynamic_name ( t, false, true );

	if ( name == dynamic_name ( t, true, row ) )
		return row ? ir_memory::TAKES_ROW : ir_memory::TAKES;

	return row ? ir_memory::GIVES_ROW : ir_memory::GIVES;

}

bool code::dynamic_reserved_placement ( translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( one.record >= 0 || one.scope != ENTITIES_GLOBAL_SCOPE )
		return false;

	const type_entry type = types_at ( t.types, one.type );

	return type.count == 2 && t.types.lists [ type.first + 1 ] == types_pointer ( t.types, types_builtin ( type_kind::VOID ) );

}

int32_t code::dynamic_allocate ( translation& t, int32_t found, int32_t size, int32_t align, stock::list < operand >& placement, int32_t& chosen, int32_t place ) {

	int32_t size_type = types_size_type ( t.types );
	int32_t align_type = align > DYNAMIC_DEFAULT_ALIGN ? dynamic_align_type ( t ) : 0;
	stock::list < operand > arguments;
	operand callee;

	callee.kind = operand_kind::OVERLOADS;
	callee.symbol = found;
	callee.type = types_builtin ( type_kind::VOID );
	chosen = -1;

	if ( align_type != 0 ) {

		int32_t failures = t.quiet_failures;

		arguments.push ( dynamic_value ( size_type, size ) );
		arguments.push ( convert_constant ( align_type, align ) );

		for ( const operand& one : placement )
			arguments.push ( one );

		t.quiet++;
		chosen = calls_resolve ( t, callee, arguments, place );
		t.quiet--;
		t.quiet_failures = failures;

	}

	if ( chosen < 0 ) {

		arguments.clear ( );
		arguments.push ( dynamic_value ( size_type, size ) );

		for ( const operand& one : placement )
			arguments.push ( one );

		chosen = calls_resolve ( t, callee, arguments, place );

	}

	if ( chosen < 0 )
		return -1;

	return convert_materialize ( t, calls_function ( t, chosen, -1, 0, arguments, place ) );

}

void code::dynamic_initialize ( translation& t, int32_t object, int32_t type, int32_t place ) {

	init_place at;

	at.address = object;

	if ( read_mark ( t, "{" ) ) {

		aggregates_braced ( t, at, type, place );

		return;

	}

	if ( !read_mark ( t, "(" ) ) {

		initialize_default ( t, at, type, place );

		return;

	}

	stock::list < operand > arguments;

	if ( !expressions_arguments ( t, arguments ) )
		return;

	if ( initialize_constructors ( t, type ) >= 0 ) {

		initialize_construct ( t, object, type, arguments, false, place );

		return;

	}

	aggregates_values ( t, at, type, arguments, place );

}

void code::dynamic_initialize_array ( translation& t, int32_t object, int32_t element, const operand& count, int32_t count_value, int32_t place ) {

	init_place at;
	bool value = false;

	at.address = object;

	if ( read_mark ( t, "(" ) ) {

		if ( !read_mark ( t, ")", 1 ) ) {

			stock::list < operand > arguments;

			if ( expressions_arguments ( t, arguments ) && count.kind == operand_kind::CONSTANT )
				aggregates_values ( t, at, types_array ( t.types, element, count.number ), arguments, place );
			else
				read_problem ( t, place, "an array whose length is known only at run time takes ( ) or { }, not values in ( )" );

			return;

		}

		t.at += 2;
		value = true;

	}

	if ( count.kind == operand_kind::CONSTANT ) {

		int32_t whole = types_array ( t.types, element, count.number );

		if ( !value && read_mark ( t, "{" ) )
			aggregates_braced ( t, at, whole, place );
		else if ( value )
			initialize_value ( t, at, whole, place );
		else
			initialize_default ( t, at, whole, place );

		return;

	}

	int64_t listed = 0;

	if ( !value && read_mark ( t, "{" ) ) {

		listed = initialize_count ( t, element );
		value = true;

		if ( listed > 0 )
			aggregates_braced ( t, at, types_array ( t.types, element, listed ), place );
		else
			read_skip_balanced ( t );

	}

	dynamic_each ( t, object, element, count_value, listed, value, place );

}

void code::dynamic_each ( translation& t, int32_t object, int32_t element, int32_t count, int64_t first, bool value, int32_t place ) {

	if ( !lower_live ( t ) || ( !value && !initialize_needs_code ( t, element ) ) )
		return;

	int64_t size = scopes_size ( t, element );
	int32_t counter = lower_slot ( t, 8, 8 );
	int32_t head = lower_block ( t );
	int32_t body = lower_block ( t );
	int32_t done = lower_block ( t );
	init_place at;

	int32_t depth = cleanup_depth ( t );

	cleanup_hold_elements ( t, object, element, counter );
	lower_store ( t, counter, lower_constant ( t, ir_type::I64, first ) );
	lower_jump ( t, head );
	lower_enter ( t, head );
	lower_branch ( t, lower_add ( t, ir_op::LT_U, ir_type::B, lower_load ( t, ir_type::I64, counter ), count ), body, done );
	lower_enter ( t, body );
	at.address = lower_add ( t, ir_op::ADD, ir_type::I64, object, lower_add ( t, ir_op::MUL, ir_type::I64, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, size ) ) );

	if ( value )
		initialize_value ( t, at, element, place );
	else
		initialize_default ( t, at, element, place );

	lower_store ( t, counter, lower_add ( t, ir_op::ADD, ir_type::I64, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, 1 ) ) );
	cleanup_let_go ( t, depth );
	lower_jump ( t, head );
	lower_enter ( t, done );

}

void code::dynamic_hold_memory ( translation& t, int32_t allocator, const memory_release& given, const stock::list < operand >& placement ) {

	memory_release made = given;
	const type_entry taken = types_at ( t.types, t.functions [ allocator ].type );
	int32_t name = dynamic_name ( t, false, given.array );
	int32_t found = dynamic_lookup ( t, given.record, name, given.global );

	if ( dynamic_reserved_placement ( t, allocator ) )
		return;

	for ( int32_t walk = found; walk >= 0 && !placement.empty ( ) && made.function < 0; walk = t.symbols [ walk ].next ) {

		const symbol& one = t.symbols [ walk ];

		if ( one.name != name || one.kind != symbol_kind::FUNCTION )
			continue;

		const type_entry takes = types_at ( t.types, t.functions [ one.entity ].type );
		bool same = takes.count == placement.count ( ) + 1 && taken.count == takes.count;

		for ( int32_t i = 1; i < takes.count && same; i++ )
			same = t.types.lists [ takes.first + i ] == t.types.lists [ taken.first + i ];

		if ( same )
			made.function = one.entity;

	}

	if ( !placement.empty ( ) && made.function < 0 )
		return;

	made.given = placement;

	cleanup_entry& entry = t.emissions [ t.emit ].cleanups.emplace ( );

	entry.kind = cleanup_kind::MEMORY;
	entry.scope = t.current;
	entry.only_thrown = true;
	entry.extra = t.emissions [ t.emit ].releases.count ( );
	t.emissions [ t.emit ].releases.push ( made );

}

void code::dynamic_give_back ( translation& t, const memory_release given, int32_t place ) {

	if ( given.function < 0 )
		return dynamic_release ( t, given.record, given.array, given.global, given.pointer, given.size, given.align, place );

	stock::list < operand > arguments;

	arguments.push ( dynamic_value ( types_pointer ( t.types, types_builtin ( type_kind::VOID ) ), given.pointer ) );

	for ( const operand& one : given.given )
		arguments.push ( one );

	calls_function ( t, given.function, -1, 0, arguments, place );

}

void code::dynamic_destroy_each ( translation& t, int32_t object, int32_t element, int32_t count, int32_t place ) {

	if ( !lower_live ( t ) || !cleanup_needed ( t, element ) )
		return;

	int64_t size = scopes_size ( t, element );
	int32_t counter = lower_slot ( t, 8, 8 );
	int32_t head = lower_block ( t );
	int32_t body = lower_block ( t );
	int32_t done = lower_block ( t );

	lower_store ( t, counter, count );
	lower_jump ( t, head );
	lower_enter ( t, head );
	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, 0 ) ), body, done );
	lower_enter ( t, body );

	int32_t index = lower_add ( t, ir_op::SUB, ir_type::I64, lower_load ( t, ir_type::I64, counter ), lower_constant ( t, ir_type::I64, 1 ) );

	lower_store ( t, counter, index );

	int32_t mark = cleanup_depth ( t );

	if ( cleanup_careful ( t, element ) )
		cleanup_hold_elements ( t, object, element, counter );

	cleanup_destroy ( t, lower_add ( t, ir_op::ADD, ir_type::I64, object, lower_add ( t, ir_op::MUL, ir_type::I64, index, lower_constant ( t, ir_type::I64, size ) ) ), element, place );
	cleanup_next ( t, mark );
	lower_jump ( t, head );
	lower_enter ( t, done );

}

code::operand code::dynamic_new ( translation& t, bool global, int32_t place ) {

	stock::list < operand > placement;
	operand count;
	bool counted = false;
	int32_t type = 0;

	t.at++;

	if ( read_mark ( t, "(" ) ) {

		int32_t start = t.at;

		t.at++;

		bool is_type = declarations_try_type ( t ) != 0 && read_mark ( t, ")" );

		t.at = start;

		if ( !is_type && !expressions_arguments ( t, placement ) )
			return expressions_bad ( );

	}

	for ( const operand& one : placement )
		if ( expressions_is_bad ( one ) )
			return expressions_bad ( );

	int32_t type_place = t.at;

	if ( read_mark ( t, "(" ) ) {

		t.at++;
		type = declarations_type_id ( t );

		if ( !read_expect ( t, ")" ) )
			return expressions_bad ( );

	} else {

		type = dynamic_new_type ( t, count, counted );

	}

	if ( type == 0 )
		return expressions_bad ( );

	type = guides_ahead ( t, type, type_place );

	if ( type == 0 )
		return expressions_bad ( );

	if ( types_kind ( t.types, type ) == type_kind::AUTO ) {

		if ( counted || !read_mark ( t, "(" ) || read_mark ( t, ")", 1 ) ) {

			read_problem ( t, type_place, "new auto needs one value in ( ) to take its type from" );

			return expressions_bad ( );

		}

		int32_t start = t.at;
		bool discard = t.discard;

		t.discard = true;
		t.at++;

		operand sample = expressions_assignment ( t );

		t.discard = discard;
		t.at = start;

		if ( expressions_is_bad ( sample ) )
			return expressions_bad ( );

		type = types_unqualified ( t.types, sample.type );

		if ( types_kind ( t.types, type ) == type_kind::ARRAY || types_kind ( t.types, type ) == type_kind::FUNCTION )
			type = types_pointer ( t.types, types_kind ( t.types, type ) == type_kind::ARRAY ? types_at ( t.types, type ).base : type );

	}

	if ( !counted && types_kind ( t.types, type ) == type_kind::ARRAY ) {

		counted = true;
		count = convert_constant ( types_size_type ( t.types ), types_at ( t.types, type ).length );
		type = types_at ( t.types, type ).base;

	}

	type_kind kind = types_kind ( t.types, type );

	if ( kind == type_kind::VOID || kind == type_kind::FUNCTION || kind == type_kind::REFERENCE || kind == type_kind::RVALUE ) {

		read_problem ( t, type_place, kind == type_kind::VOID ? "new cannot make a void object" : kind == type_kind::FUNCTION ? "new cannot make a function" : "new cannot make a reference" );

		return expressions_bad ( );

	}

	if ( types_is_record ( t.types, type ) && !scopes_complete ( t, type, type_place ) )
		return expressions_bad ( );

	int32_t record_index = dynamic_record ( t, type );

	if ( record_index >= 0 && dynamic_abstract ( t, record_index ) ) {

		stock::writer message;

		message.add ( "new cannot make a " );
		scopes_write_type ( t, t.records [ record_index ].type, message );
		message.add ( ": it has pure virtual functions" );
		read_problem ( t, type_place, message );

		return expressions_bad ( );

	}

	if ( counted && !types_is_integer ( t.types, count.type ) && types_kind ( t.types, count.type ) != type_kind::ENUM ) {

		read_problem ( t, type_place, "the length of an array made by new must be an integer" );

		return expressions_bad ( );

	}

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_pointer ( t.types, type );
	made.place = place;

	if ( t.emit < 0 && !t.discard ) {

		read_problem ( t, place, "new runs code, so it can only be used inside a function" );

		return expressions_bad ( );

	}

	int64_t size = scopes_size ( t, type );
	int32_t align = scopes_align ( t, type );
	int64_t cookie = counted ? dynamic_cookie ( t, type ) : 0;
	int32_t total = -1;
	int32_t count_value = -1;

	if ( size <= 0 ) {

		read_problem ( t, type_place, "new cannot make an object without a size" );

		return expressions_bad ( );

	}

	uint64_t limit = ( ~0ull - static_cast < uint64_t > ( cookie ) ) / static_cast < uint64_t > ( size );

	if ( !counted ) {

		total = lower_constant ( t, ir_type::I64, size );

	} else if ( count.kind == operand_kind::CONSTANT ) {

		if ( types_is_signed ( t.types, count.type ) && count.number < 0 ) {

			read_problem ( t, type_place, "the length of an array made by new is negative" );

			return expressions_bad ( );

		}

		if ( static_cast < uint64_t > ( count.number ) > limit ) {

			read_problem ( t, type_place, "the array made by new is larger than memory" );

			return expressions_bad ( );

		}

		count_value = lower_constant ( t, ir_type::I64, count.number );
		total = lower_constant ( t, ir_type::I64, count.number * size + cookie );

	} else {

		count_value = convert_materialize ( t, convert_to ( t, count, types_size_type ( t.types ), type_place, false ) );

		int32_t over = lower_add ( t, ir_op::GT_U, ir_type::B, count_value, lower_constant ( t, ir_type::I64, static_cast < int64_t > ( limit ) ) );
		int32_t bytes = lower_add ( t, ir_op::ADD, ir_type::I64, lower_add ( t, ir_op::MUL, ir_type::I64, count_value, lower_constant ( t, ir_type::I64, size ) ), lower_constant ( t, ir_type::I64, cookie ) );

		total = lower_add ( t, ir_op::SELECT, ir_type::I64, over, lower_constant ( t, ir_type::I64, -1 ), bytes );

	}

	int32_t found = dynamic_lookup ( t, record_index, dynamic_name ( t, true, counted ), global );
	int32_t chosen = -1;

	if ( found < 0 ) {

		read_problem ( t, place, "no operator new is declared for this type" );

		return expressions_bad ( );

	}

	int32_t raw = dynamic_allocate ( t, found, total, align, placement, chosen, place );

	if ( chosen < 0 )
		return expressions_bad ( );

	int32_t before = -1;
	int32_t done = -1;
	int32_t zero = -1;

	if ( ( t.functions [ chosen ].flags & FUNCTION_NOEXCEPT ) && !dynamic_reserved_placement ( t, chosen ) ) {

		int32_t build = lower_block ( t );

		done = lower_block ( t );
		zero = lower_constant ( t, ir_type::I64, 0 );
		before = lower_here ( t );
		lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, raw, zero ), build, done );
		lower_enter ( t, build );

	}

	int32_t object = raw;
	int32_t depth = cleanup_depth ( t );

	if ( cleanup_holds ( t ) && lower_live ( t ) )
		dynamic_hold_memory ( t, chosen, { record_index, raw, total, align, counted, global }, placement );

	if ( cookie > 0 ) {

		lower_store ( t, lower_offset ( t, raw, cookie - DYNAMIC_COOKIE ), count_value );
		object = lower_offset ( t, raw, cookie );

	}

	if ( counted )
		dynamic_initialize_array ( t, object, type, count, count_value, place );
	else
		dynamic_initialize ( t, object, type, place );

	cleanup_let_go ( t, depth );
	made.value = object;

	if ( done >= 0 ) {

		int32_t built = lower_here ( t );

		lower_jump ( t, done );
		lower_enter ( t, done );
		made.value = lower_phi ( t, ir_type::I64 );
		lower_phi_add ( t, made.value, built, object );
		lower_phi_add ( t, made.value, before, zero );

	}

	return made;

}

int32_t code::dynamic_usual ( translation& t, int32_t found, bool sized, int32_t align_type ) {

	int32_t pointer = types_pointer ( t.types, types_builtin ( type_kind::VOID ) );
	int32_t size_type = types_size_type ( t.types );
	int32_t wanted = 1 + ( sized ? 1 : 0 ) + ( align_type != 0 ? 1 : 0 );

	for ( int32_t walk = found; walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol& one = t.symbols [ walk ];

		if ( one.kind != symbol_kind::FUNCTION )
			continue;

		const type_entry type = types_at ( t.types, t.functions [ one.entity ].type );

		if ( type.count != wanted || type.variadic || t.types.lists [ type.first ] != pointer )
			continue;

		if ( sized && t.types.lists [ type.first + 1 ] != size_type )
			continue;

		if ( align_type != 0 && t.types.lists [ type.first + wanted - 1 ] != align_type )
			continue;

		return one.entity;

	}

	return -1;

}

void code::dynamic_hold_release ( translation& t, int32_t type, const memory_release& given ) {

	if ( !lower_live ( t ) || !cleanup_careful ( t, type ) )
		return;

	cleanup_entry& entry = t.emissions [ t.emit ].cleanups.emplace ( );

	entry.kind = cleanup_kind::MEMORY;
	entry.scope = t.current;
	entry.only_thrown = true;
	entry.extra = t.emissions [ t.emit ].releases.count ( );
	t.emissions [ t.emit ].releases.push ( given );

}

int32_t code::dynamic_destroying ( translation& t, int32_t record_index ) {

	if ( record_index < 0 || t.std_scope < 0 )
		return -1;

	int32_t mark = scopes_find_here ( t, t.std_scope, names_intern ( t.names, "destroying_delete_t" ) );

	if ( mark < 0 || t.symbols [ mark ].kind != symbol_kind::TYPE )
		return -1;

	for ( int32_t walk = scopes_find_here ( t, t.records [ record_index ].members, dynamic_name ( t, false, false ) ); walk >= 0; walk = t.symbols [ walk ].next ) {

		if ( t.symbols [ walk ].kind != symbol_kind::FUNCTION )
			continue;

		const type_entry type = types_at ( t.types, t.functions [ t.symbols [ walk ].entity ].type );

		if ( type.count >= 2 && types_unqualified ( t.types, t.types.lists [ type.first + 1 ] ) == types_unqualified ( t.types, t.symbols [ mark ].type ) )
			return t.symbols [ walk ].entity;

	}

	return -1;

}

void code::dynamic_destroy_itself ( translation& t, int32_t record_index, int32_t address, int32_t place ) {

	int32_t chosen = dynamic_destroying ( t, record_index );
	const type_entry type = types_at ( t.types, t.functions [ chosen ].type );
	int32_t mark = types_unqualified ( t.types, t.types.lists [ type.first + 1 ] );
	stock::list < operand > arguments;
	operand& tag = ( arguments.push ( dynamic_value ( types_pointer ( t.types, t.records [ record_index ].type ), address ) ), arguments.emplace ( ) );

	tag.kind = operand_kind::ADDRESS;
	tag.type = mark;
	tag.value = lower_slot ( t, 1, 1 );

	for ( int32_t i = 2; i < type.count; i++ ) {

		int32_t taken = t.types.lists [ type.first + i ];
		bool align = taken == dynamic_align_type ( t );

		arguments.push ( convert_constant ( align ? taken : types_size_type ( t.types ), align ? t.records [ record_index ].align : t.records [ record_index ].size ) );

	}

	calls_function ( t, chosen, -1, 0, arguments, place );

}

int32_t code::dynamic_trap ( translation& t ) {

	const char* name = "(no operator delete)";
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
	made.entry = ir_block_add ( made );
	ir_block_enter ( made, made.entry );
	ir_add ( made, ir_op::TRAP, ir_type::NONE );

	return symbol;

}

void code::dynamic_release ( translation& t, int32_t record_index, bool array, bool global, int32_t pointer, int32_t size, int32_t align, int32_t place ) {

	dynamic_release_from ( t, record_index, array, global, pointer, size, align, false, place );

}

void code::dynamic_release_from ( translation& t, int32_t record_index, bool array, bool global, int32_t pointer, int32_t size, int32_t align, bool soft, int32_t place ) {

	int32_t name = dynamic_name ( t, false, array );
	int32_t align_type = align > DYNAMIC_DEFAULT_ALIGN ? dynamic_align_type ( t ) : 0;
	int32_t chosen = -1;
	int32_t used_align = 0;
	bool sized = false;

	for ( int32_t where = global || record_index < 0 ? 1 : 0; where < 2 && chosen < 0; where++ ) {

		int32_t found = where == 0 ? scopes_find_here ( t, t.records [ record_index ].members, name ) : dynamic_lookup ( t, -1, name, true );

		if ( found < 0 )
			continue;

		for ( int32_t pass = align_type != 0 ? 0 : 1; pass < 2 && chosen < 0; pass++ ) {

			int32_t with = pass == 0 ? align_type : 0;
			int32_t plain = dynamic_usual ( t, found, false, with );
			int32_t counted = size >= 0 ? dynamic_usual ( t, found, true, with ) : -1;

			sized = counted >= 0 && ( plain < 0 || ( where == 1 && ( t.functions [ counted ].flags & FUNCTION_IMPLICIT ) == 0 ) );
			chosen = sized ? counted : plain;
			used_align = with;

		}

	}

	if ( chosen < 0 ) {

		read_problem ( t, place, array ? "no usual operator delete[] takes this pointer" : "no usual operator delete takes this pointer" );

		return;

	}

	stock::list < operand > arguments;

	arguments.push ( dynamic_value ( types_pointer ( t.types, types_builtin ( type_kind::VOID ) ), pointer ) );

	if ( sized )
		arguments.push ( dynamic_value ( types_size_type ( t.types ), size ) );

	if ( used_align != 0 )
		arguments.push ( convert_constant ( used_align, align ) );

	t.soft = soft && t.functions [ chosen ].body_first < 0;
	calls_function ( t, chosen, -1, 0, arguments, place );

	if ( t.soft && t.functions [ chosen ].symbol >= 0 )
		t.module.symbols [ t.functions [ chosen ].symbol ].fallback = dynamic_trap ( t );

	t.soft = false;

}

code::operand code::dynamic_delete ( translation& t, bool global, int32_t place ) {

	bool array = false;
	operand done;

	done.type = types_builtin ( type_kind::VOID );
	done.place = place;
	t.at++;

	if ( read_mark ( t, "[" ) && read_mark ( t, "]", 1 ) ) {

		array = true;
		t.at += 2;

	}

	int32_t value_place = t.at;
	operand given = expressions_unary ( t );

	if ( expressions_is_bad ( given ) )
		return given;

	operand pointer = convert_value ( t, given );

	if ( !types_is_pointer ( t.types, pointer.type ) ) {

		read_problem ( t, value_place, "delete needs a pointer" );

		return expressions_bad ( );

	}

	int32_t pointee = types_unqualified ( t.types, types_at ( t.types, pointer.type ).base );
	type_kind kind = types_kind ( t.types, pointee );

	if ( kind == type_kind::VOID || kind == type_kind::FUNCTION ) {

		read_problem ( t, value_place, kind == type_kind::VOID ? "delete cannot run a destructor through void*; cast the pointer to the type it points at" : "delete cannot free a function" );

		return expressions_bad ( );

	}

	if ( kind == type_kind::RECORD && !scopes_complete ( t, pointee, value_place ) )
		return expressions_bad ( );

	if ( t.emit < 0 && !t.discard ) {

		read_problem ( t, place, "delete runs code, so it can only be used inside a function" );

		return expressions_bad ( );

	}

	int32_t address = convert_materialize ( t, pointer );
	int32_t record_index = kind == type_kind::RECORD || array ? dynamic_record ( t, pointee ) : -1;
	int64_t size = scopes_size ( t, pointee );
	int32_t align = scopes_align ( t, pointee );
	int32_t mark = cleanup_depth ( t );
	int32_t yes = lower_block ( t );
	int32_t after = lower_block ( t );

	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, address, lower_constant ( t, ir_type::I64, 0 ) ), yes, after );
	lower_enter ( t, yes );

	if ( array ) {

		int64_t cookie = dynamic_cookie ( t, pointee );

		if ( cookie > 0 ) {

			int32_t count = lower_load ( t, ir_type::I64, lower_offset ( t, address, -DYNAMIC_COOKIE ) );
			int32_t total = lower_add ( t, ir_op::ADD, ir_type::I64, lower_add ( t, ir_op::MUL, ir_type::I64, count, lower_constant ( t, ir_type::I64, size ) ), lower_constant ( t, ir_type::I64, cookie ) );

			throws_ended ( t, pointee );
			dynamic_hold_release ( t, pointee, { record_index, lower_offset ( t, address, -cookie ), total, align, true, global } );
			dynamic_destroy_each ( t, address, pointee, count, place );
			cleanup_next ( t, mark );
			dynamic_release ( t, record_index, true, global, lower_offset ( t, address, -cookie ), total, align, place );

		} else {

			dynamic_release ( t, record_index, true, global, address, -1, align, place );

		}

	} else {

		int32_t table = -1;
		int32_t slot = record_index >= 0 ? dynamic_destructor_slot ( t, record_index, table ) : -1;

		if ( slot >= 0 ) {

			throws_ended ( t, pointee );

			int32_t whole = dynamic_call_deleting ( t, address, record_index, table, slot, global ? 0 : DYNAMIC_DELETE_MEMORY );

			if ( global )
				dynamic_release ( t, -1, false, true, whole, -1, align, place );

		} else if ( !global && dynamic_destroying ( t, record_index ) >= 0 ) {

			dynamic_destroy_itself ( t, record_index, address, place );

		} else {

			throws_ended ( t, pointee );
			dynamic_hold_release ( t, pointee, { record_index, address, lower_constant ( t, ir_type::I64, size ), align, false, global } );
			cleanup_destroy ( t, address, pointee, place );
			cleanup_next ( t, mark );
			dynamic_release ( t, record_index, false, global, address, lower_constant ( t, ir_type::I64, size ), align, place );

		}

	}

	lower_jump ( t, after );
	lower_enter ( t, after );

	return done;

}

int32_t code::dynamic_destructor_slot ( translation& t, int32_t record_index, int32_t& table ) {

	const record& holder = t.records [ record_index ];

	table = -1;

	for ( int32_t s = 0; s < holder.slots.count ( ); s++ )
		if ( t.functions [ holder.slots [ s ] ].flags & FUNCTION_DESTRUCTOR )
			return s;

	for ( int32_t k = 0; k < holder.table_offsets.count ( ); k++ ) {

		table = k;

		for ( int32_t e = holder.table_firsts [ k ]; e < scopes_table_end ( holder, k ); e++ )
			if ( t.functions [ holder.table_slots [ e ] ].flags & FUNCTION_DESTRUCTOR )
				return e - holder.table_firsts [ k ];

	}

	return -1;

}

int32_t code::dynamic_destructor_base ( translation& t, int32_t record_index ) {

	int32_t table = -1;

	dynamic_destructor_slot ( t, record_index, table );

	return table >= 0 && t.records [ record_index ].table_vbases [ table ] >= 0 ? table : -1;

}

int32_t code::dynamic_call_deleting ( translation& t, int32_t address, int32_t record_index, int32_t table, int32_t slot, int32_t flags ) {

	int32_t moved = calls_table_address ( t, address, record_index, table );
	int32_t pointer = lower_load ( t, ir_type::I64, moved );

	if ( t.module.system == os::system_kind::LINUX ) {

		bool frees = ( flags & DYNAMIC_DELETE_MEMORY ) != 0;
		int32_t whole = frees ? address : lower_add ( t, ir_op::ADD, ir_type::I64, address, lower_load ( t, ir_type::I64, lower_offset ( t, pointer, -TABLES_BEFORE * TABLES_ENTRY ) ) );

		lower_call ( t, ir_type::NONE, lower_load ( t, ir_type::I64, lower_offset ( t, pointer, static_cast < int64_t > ( slot + ( frees ? 1 : 0 ) ) * TABLES_ENTRY ) ), -1, &address, 1 );

		return whole;

	}

	int32_t target = lower_load ( t, ir_type::I64, lower_offset ( t, pointer, static_cast < int64_t > ( slot ) * 8 ) );
	int32_t values [ 2 ] = { moved, lower_constant ( t, ir_type::I32, flags ) };

	return lower_call ( t, ir_type::I64, target, -1, values, 2 );

}

int32_t code::dynamic_secondary_vtable ( translation& t, int32_t record_index, int32_t k ) {

	if ( t.records [ record_index ].table_symbols [ k ] >= 0 )
		return t.records [ record_index ].table_symbols [ k ];

	stock::writer name;
	stock::writer shown;

	scopes_write_type ( t, t.records [ record_index ].type, shown );
	shown.add ( "::(vtable at " ).number ( t.records [ record_index ].table_offsets [ k ] ).letter ( ')' );
	mangle_table ( t, record_index, t.records [ record_index ].table_offsets [ k ], "??_7", '6', name );

	int32_t symbol = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( symbol < 0 ) {

		symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
		t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );

	}

	int32_t first = t.records [ record_index ].table_firsts [ k ];
	int32_t end = scopes_table_end ( t.records [ record_index ], k );
	int64_t offset = t.records [ record_index ].table_offsets [ k ];
	stock::list < int32_t > entries = t.records [ record_index ].table_slots;
	stock::list < int64_t > adjusts = t.records [ record_index ].table_adjusts;
	bool internal = linkage_internal_record ( t, record_index );

	t.records [ record_index ].table_symbols [ k ] = symbol;
	t.module.symbols [ symbol ].defined = true;
	t.module.symbols [ symbol ].shared = !internal;
	t.module.symbols [ symbol ].local = internal;
	t.module.symbols [ symbol ].align = 8;
	t.module.symbols [ symbol ].head = 8;
	t.module.symbols [ symbol ].size = ( end - first ) * 8 + 8;
	t.module.symbols [ symbol ].bytes.fill ( ( end - first ) * 8 + 8, 0 );

	ir_relocation located;

	located.symbol = rtti_locator ( t, record_index, k );
	t.module.symbols [ symbol ].relocations.push ( located );

	t.tabling++;

	for ( int32_t e = first; e < end; e++ ) {

		int32_t aimed = entries [ e ];
		int64_t adjust = adjusts [ e ];

		if ( t.functions [ aimed ].flags & FUNCTION_PURE )
			continue;

		if ( t.functions [ aimed ].flags & FUNCTION_DESTRUCTOR ) {

			aimed = dynamic_deleting ( t, record_index );
			adjust = offset;

		}

		int32_t called = covariant_called ( t, aimed );

		adjust -= calls_this_offset ( t, called );

		hidden_reach hidden = hidden_offsets_reach ( t, record_index, k, t.functions [ called ].record, adjust );

		ir_relocation moved;

		moved.offset = ( e - first ) * 8 + 8;
		moved.symbol = dynamic_entry_symbol ( t, aimed, adjust, hidden );
		t.module.symbols [ symbol ].relocations.push ( moved );

	}

	t.tabling--;

	return symbol;

}

int32_t code::dynamic_entry_symbol ( translation& t, int32_t entry, int64_t adjust, const hidden_reach& hidden ) {

	return adjust != 0 || hidden.before != 0 || t.functions [ entry ].made == function_made::MOVED_RESULT ? dynamic_thunk ( t, entry, adjust, hidden ) : calls_symbol ( t, entry );

}

int32_t code::dynamic_thunk ( translation& t, int32_t entry, int64_t adjust, const hidden_reach& hidden ) {

	int32_t target = covariant_called ( t, entry );
	int32_t type = t.functions [ entry ].type;
	stock::writer name;
	stock::writer shown;

	calls_mangle ( t, target, shown );
	shown.add ( "(this-" ).number ( adjust );

	if ( hidden.before != 0 )
		shown.add ( " hidden at " ).number ( hidden.before ).add ( " through " ).number ( hidden.entry );

	if ( target != entry )
		scopes_write_type ( t, types_at ( t.types, type ).base, shown.add ( " as " ) );

	shown.letter ( ')' );

	if ( t.functions [ target ].flags & FUNCTION_INTERNAL )
		name.add ( shown.get ( ), shown.size ( ) );
	else
		mangle_thunk ( t, target, type, adjust, hidden, name );

	int32_t symbol = dynamic_thunk_add ( t, target, name, shown, function_made::THUNK, adjust );

	t.functions [ t.symbol_functions [ symbol ] ].type = type;
	t.functions [ t.symbol_functions [ symbol ] ].hidden = hidden;

	return symbol;

}

int32_t code::dynamic_thunk_add ( translation& t, int32_t target, const stock::writer& name, const stock::writer& shown, function_made how, int64_t adjust ) {

	int32_t symbol = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( symbol >= 0 )
		return symbol;

	calls_symbol ( t, target );

	int32_t index = t.functions.count ( );
	int32_t aimed_name = t.functions [ target ].name;
	int32_t aimed_scope = t.functions [ target ].scope;
	int32_t aimed_context = t.functions [ target ].context;
	int32_t aimed_record = t.functions [ target ].record;
	int32_t aimed_type = t.functions [ target ].type;
	int32_t aimed_place = t.functions [ target ].place;
	uint32_t aimed_flags = t.functions [ target ].flags;
	function& made = t.functions.emplace ( );

	made.name = aimed_name;
	made.scope = aimed_scope;
	made.context = aimed_context;
	made.record = aimed_record;
	made.type = aimed_type;
	made.flags = FUNCTION_INLINE | ( aimed_flags & ( FUNCTION_INTERNAL | FUNCTION_OBJECT ) );
	made.place = aimed_place;
	made.made = how;
	made.target = target;
	made.adjust = adjust;
	made.access = t.functions [ target ].access;
	symbol = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::FUNCTION );
	t.module.symbols [ symbol ].shown = stock::text ( shown.get ( ), shown.size ( ) );

	while ( t.symbol_functions.count ( ) <= symbol )
		t.symbol_functions.push ( -1 );

	t.symbol_functions [ symbol ] = index;

	ir_symbol& one = t.module.symbols [ symbol ];

	one.local = ( aimed_flags & FUNCTION_INTERNAL ) != 0;
	one.shared = !one.local;
	one.firm = true;
	one.file = t.tokens [ aimed_place ].file;
	one.line = t.tokens [ aimed_place ].line;
	t.functions [ index ].symbol = symbol;
	calls_request ( t, index, t.at );

	return symbol;

}

void code::dynamic_forward ( translation& t, int32_t function_index ) {

	replay_state before;
	int32_t previous = t.emit;

	templates_save ( t, before );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;

	const function made = t.functions [ function_index ];
	bool through = made.made == function_made::VIRTUAL_ENTRY;
	moved_call move;

	move.offset = through ? 0 : -made.adjust;
	move.from = through ? made.adjust : 0;

	if ( made.hidden.before == 0 && thunks_passes_on ( t, function_index, move, through ) ) {

		t.emit = previous;
		templates_restore ( t, before );

		return;

	}

	statements_begin ( t, function_index, -1 );

	int32_t self = t.emissions [ t.emit ].this_value;
	int32_t callee = -1;

	if ( through )
		callee = lower_load ( t, ir_type::I64, lower_offset ( t, lower_load ( t, ir_type::I64, self ), made.adjust ) );
	else
		self = lower_offset ( t, hidden_offsets_moved ( t, self, made.hidden ), -made.adjust );

	int32_t result = calls_forward ( t, callee, callee < 0 ? calls_symbol ( t, made.target ) : -1, self, -1, t.emissions [ t.emit ].sret );

	lower_return ( t, made.made == function_made::THUNK ? covariant_result ( t, result, made.target, function_index ) : result );
	statements_end ( t );
	t.emit = previous;
	templates_restore ( t, before );

}

int32_t code::dynamic_deleting ( translation& t, int32_t record_index ) {

	if ( t.records [ record_index ].deleting >= 0 )
		return t.records [ record_index ].deleting;

	int32_t parameter = types_builtin ( type_kind::UINT );
	int32_t type = types_function ( t.types, types_pointer ( t.types, types_builtin ( type_kind::VOID ) ), &parameter, 1, false );
	int32_t name = names_intern ( t.names, "(deleting destructor)" );
	int32_t written = cleanup_destructor ( t, record_index );
	int32_t table = dynamic_destructor_base ( t, record_index );
	uint8_t access = written >= 0 ? t.functions [ written ].access : ENTITIES_PUBLIC;
	int32_t index = t.functions.count ( );
	function& made = t.functions.emplace ( );

	made.name = name;
	made.scope = t.records [ record_index ].members;
	made.context = t.records [ record_index ].members;
	made.record = record_index;
	made.type = type;
	made.flags = FUNCTION_INLINE | ( linkage_internal_record ( t, record_index ) ? FUNCTION_INTERNAL : 0u );
	made.place = t.records [ record_index ].place;
	made.made = function_made::DELETING;
	made.access = access;
	made.this_table = table;
	t.records [ record_index ].deleting = index;

	return index;

}

void code::dynamic_free_if ( translation& t, int32_t flags, int32_t record_index, bool array, int32_t pointer, int32_t size, int32_t align, int32_t place ) {

	int32_t release = lower_block ( t );
	int32_t keep = lower_block ( t );

	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, lower_add ( t, ir_op::AND, ir_type::I32, flags, lower_constant ( t, ir_type::I32, DYNAMIC_DELETE_MEMORY ) ), lower_constant ( t, ir_type::I32, 0 ) ), release, keep );
	lower_enter ( t, release );
	dynamic_release_from ( t, record_index, array, false, pointer, size, align, true, place );
	lower_jump ( t, keep );
	lower_enter ( t, keep );

}

void code::dynamic_emit_deleting ( translation& t, int32_t function_index ) {

	replay_state before;
	int32_t previous = t.emit;

	dynamic_trap ( t );
	templates_save ( t, before );
	t.discard = false;
	t.pattern = false;
	t.functions [ function_index ].emitted = true;
	statements_begin ( t, function_index, -1 );

	int32_t record_index = t.functions [ function_index ].record;
	int32_t type = t.records [ record_index ].type;
	int32_t place = t.functions [ function_index ].place;
	int32_t self = t.emissions [ t.emit ].this_value;
	int32_t flags = ir_parameter ( t.module.functions [ t.emissions [ t.emit ].ir ], 1 );
	int64_t size = t.records [ record_index ].size;
	int64_t cookie = dynamic_cookie ( t, type );
	int32_t align = t.records [ record_index ].align;
	int32_t many = lower_block ( t );
	int32_t one = lower_block ( t );

	lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, lower_add ( t, ir_op::AND, ir_type::I32, flags, lower_constant ( t, ir_type::I32, DYNAMIC_DELETE_ARRAY ) ), lower_constant ( t, ir_type::I32, 0 ) ), many, one );
	lower_enter ( t, many );

	int32_t count = lower_load ( t, ir_type::I64, lower_offset ( t, self, -DYNAMIC_COOKIE ) );
	int32_t start = lower_offset ( t, self, -cookie );
	int32_t total = lower_add ( t, ir_op::ADD, ir_type::I64, lower_add ( t, ir_op::MUL, ir_type::I64, count, lower_constant ( t, ir_type::I64, size ) ), lower_constant ( t, ir_type::I64, cookie ) );

	dynamic_destroy_each ( t, self, type, count, place );
	dynamic_free_if ( t, flags, record_index, true, start, total, align, place );
	lower_return ( t, start );
	lower_enter ( t, one );

	if ( dynamic_destroying ( t, record_index ) >= 0 ) {

		int32_t itself = lower_block ( t );
		int32_t plain = lower_block ( t );

		lower_branch ( t, lower_add ( t, ir_op::NE, ir_type::B, lower_add ( t, ir_op::AND, ir_type::I32, flags, lower_constant ( t, ir_type::I32, DYNAMIC_DELETE_MEMORY ) ), lower_constant ( t, ir_type::I32, 0 ) ), itself, plain );
		lower_enter ( t, itself );
		dynamic_destroy_itself ( t, record_index, self, place );
		lower_return ( t, self );
		lower_enter ( t, plain );
		cleanup_destroy ( t, self, type, place );
		lower_return ( t, self );
		statements_end ( t );
		t.emit = previous;
		templates_restore ( t, before );

		return;

	}

	cleanup_destroy ( t, self, type, place );
	dynamic_free_if ( t, flags, record_index, false, self, lower_constant ( t, ir_type::I64, size ), align, place );
	lower_return ( t, self );
	statements_end ( t );
	t.emit = previous;
	templates_restore ( t, before );

}