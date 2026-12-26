#include "code/compile/front/captures/captures.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/templates/templates.h"

int32_t code::captures_field ( translation& t, int32_t record_index, int32_t name, int32_t type, int32_t place ) {

	int64_t size = scopes_size ( t, type );
	int32_t align = scopes_align ( t, type );
	int64_t offset = ( t.records [ record_index ].size + align - 1 ) / align * align;
	int32_t index = t.fields.count ( );
	field& made = t.fields.emplace ( );

	made.name = name;
	made.type = type;
	made.record = record_index;
	made.offset = offset;
	made.place = place;

	record& holder = t.records [ record_index ];

	holder.fields.push ( index );
	holder.size = offset + ( size > 0 ? size : 0 );
	holder.align = stock::max ( holder.align, align );

	return index;

}

bool code::captures_by_address ( translation& t, const variable& outer, bool asked, int32_t place ) {

	if ( asked && outer.bits.count > 0 )
		read_problem ( t, place, "a bit-field cannot be captured by reference" );

	return asked || types_kind ( t.types, types_referred ( t.types, outer.type ) ) == type_kind::FUNCTION;

}

int32_t code::captures_variable ( translation& t, int32_t record_index, int32_t outside, int32_t named, bool reference, int32_t place ) {

	capture given;

	given.named = named;
	given.variable = captures_reach ( t, outside, named, place );
	given.place = place;

	if ( given.variable < 0 )
		return -1;

	const variable outer = t.variables [ given.variable ];
	int32_t referred = types_referred ( t.types, outer.type );

	given.name = outer.name;
	given.reference = captures_by_address ( t, outer, reference, place );
	given.field = captures_field ( t, record_index, outer.name, given.reference ? types_pointer ( t.types, referred ) : types_unqualified ( t.types, referred ), place );
	t.records [ record_index ].captures.push ( given );

	return t.records [ record_index ].captures.count ( ) - 1;

}

bool code::captures_object ( translation& t, int32_t record_index, int32_t outside, bool copies, int32_t place ) {

	if ( !captures_this ( t, outside, place ) )
		return false;

	capture given;
	int32_t pointer = captures_this_type ( t, outside );

	given.object = true;
	given.reference = !copies;
	given.place = place;
	given.field = captures_field ( t, record_index, names_intern ( t.names, "(this)" ), copies ? types_unqualified ( t.types, types_at ( t.types, pointer ).base ) : pointer, place );
	t.records [ record_index ].captures.push ( given );

	return true;

}

int32_t code::captures_local ( translation& t, int32_t emission_index, const capture& given ) {

	const field slot = t.fields [ given.field ];
	bool fixed = ( t.functions [ t.emissions [ emission_index ].function ].flags & FUNCTION_CONST ) != 0;
	int32_t held = types_qualified ( t.types, slot.type, fixed ? TYPES_CONST : 0 );

	if ( given.object ) {

		emission& here = t.emissions [ emission_index ];

		here.this_field = slot.offset;
		here.copies_this = !given.reference;
		here.outer_this_type = given.reference ? slot.type : types_pointer ( t.types, held );

		return -1;

	}

	int32_t index = t.variables.count ( );
	variable& made = t.variables.emplace ( );

	made.name = given.name;
	made.type = given.reference ? types_reference ( t.types, types_at ( t.types, slot.type ).base ) : held;
	made.declared = given.reference ? made.type : slot.type;
	made.storage = storage_kind::CAPTURE;
	made.emission = emission_index;
	made.reference = given.reference;
	made.number = slot.offset;
	made.place = given.place;

	if ( given.variable < 0 )
		return index;

	const variable& outer = t.variables [ given.named ];

	t.variables [ index ].declared = outer.declared != 0 ? outer.declared : outer.type;
	t.emissions [ emission_index ].captured.push ( { given.named, index } );

	if ( given.variable != given.named )
		t.emissions [ emission_index ].captured.push ( { given.variable, index } );

	return index;

}

void code::captures_show ( translation& t, int32_t emission_index ) {

	const stock::list < capture > captures = t.records [ t.emissions [ emission_index ].closure_record ].captures;
	int32_t scope = t.emissions [ emission_index ].closure_scope;

	for ( const capture& one : captures ) {

		int32_t first = t.pack_variables.count ( );
		int32_t local = one.field >= 0 ? captures_local ( t, emission_index, one ) : -1;

		if ( one.element >= 0 && local >= 0 )
			t.pack_variables.push ( local );

		if ( one.object || one.variable >= 0 || one.element > 0 )
			continue;

		int32_t declared = scopes_declare ( t, scope, one.name, one.element >= 0 ? symbol_kind::PARAMETER_PACK : symbol_kind::VARIABLE );

		t.symbols [ declared ].first = first;
		t.symbols [ declared ].count = one.length;
		t.symbols [ declared ].entity = local;
		t.symbols [ declared ].type = local >= 0 ? t.variables [ local ].type : 0;

	}

}

int32_t code::captures_reach ( translation& t, int32_t emission_index, int32_t variable_index, int32_t place ) {

	if ( t.variables [ variable_index ].emission == emission_index )
		return variable_index;

	if ( emission_index < 0 ) {

		read_problem ( t, place, "a local variable is used outside its function" );

		return -1;

	}

	const emission& here = t.emissions [ emission_index ];

	for ( const captured_variable& one : here.captured )
		if ( one.outer == variable_index )
			return one.local;

	int32_t record_index = here.closure_record;
	const variable& seen = t.variables [ variable_index ];

	if ( record_index < 0 && here.trial && !seen.reference && types_is_record ( t.types, seen.type ) && scopes_empty ( t, types_at ( t.types, types_unqualified ( t.types, seen.type ) ).entity ) )
		return variable_index;

	if ( record_index < 0 || here.capture_default == 0 ) {

		const char* name = names_letters ( t.names, t.variables [ variable_index ].name );
		stock::writer message;

		if ( record_index < 0 )
			message.add ( name ).add ( " is not a constant" );
		else
			message.add ( "the lambda does not capture " ).add ( name ).add ( "; name it in [ ] or use [ & ]" );

		read_problem ( t, place, message );

		return -1;

	}

	int32_t made = captures_variable ( t, record_index, here.outer, variable_index, here.capture_default == 1, place );

	return made < 0 ? -1 : captures_local ( t, emission_index, capture ( t.records [ record_index ].captures [ made ] ) );

}

bool code::captures_this ( translation& t, int32_t emission_index, int32_t place ) {

	if ( emission_index < 0 )
		return false;

	const emission& here = t.emissions [ emission_index ];
	int32_t record_index = here.closure_record;

	if ( record_index < 0 )
		return here.this_value >= 0;

	if ( here.this_field >= 0 )
		return true;

	if ( here.capture_default == 0 || !captures_object ( t, record_index, here.outer, false, place ) )
		return false;

	const stock::list < capture >& captures = t.records [ record_index ].captures;

	captures_local ( t, emission_index, capture ( captures [ captures.count ( ) - 1 ] ) );

	return true;

}

int32_t code::captures_this_type ( const translation& t, int32_t emission_index ) {

	int32_t walk = emission_index;

	while ( walk >= 0 && t.emissions [ walk ].closure_record >= 0 && t.emissions [ walk ].this_field < 0 )
		walk = t.emissions [ walk ].outer;

	return walk < 0 ? 0 : t.emissions [ walk ].closure_record < 0 ? t.emissions [ walk ].this_type : t.emissions [ walk ].outer_this_type;

}

bool code::captures_uses_object ( const translation& t, int32_t found ) {

	const symbol first = t.symbols [ found ];

	if ( t.scopes [ first.scope ].kind != scope_kind::RECORD )
		return false;

	for ( int32_t walk = found; walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol& one = t.symbols [ walk ];

		if ( one.scope != first.scope || one.name != first.name )
			continue;

		if ( one.kind == symbol_kind::FIELD || ( one.kind == symbol_kind::FUNCTION && ( t.functions [ one.entity ].flags & FUNCTION_STATIC ) == 0 ) || ( one.kind == symbol_kind::TEMPLATE && t.templates [ one.entity ].is_function ) )
			return true;

	}

	return false;

}

void code::captures_ahead ( translation& t, int32_t record_index, int32_t first, int32_t end, int32_t capture_default, const declarator& named ) {

	bool needs_this = false;

	for ( int32_t i = first; i < end; i++ ) {

		const piece& one = t.tokens [ i ];
		bool member = i > first && ( piece_mark ( t.tokens [ i - 1 ], "." ) || piece_mark ( t.tokens [ i - 1 ], "->" ) || piece_mark ( t.tokens [ i - 1 ], "::" ) );

		if ( one.kind != token_kind::NAME || member )
			continue;

		needs_this = needs_this || one.name == KEYWORD_THIS;

		int32_t found = one.name < KEYWORD_FINAL || named.parameter_names.has ( one.name ) ? -1 : scopes_find ( t, t.current, one.name );

		if ( found < 0 )
			continue;

		const symbol seen = t.symbols [ found ];
		bool pack = seen.kind == symbol_kind::PARAMETER_PACK;

		needs_this = needs_this || captures_uses_object ( t, found );

		if ( !pack && seen.kind != symbol_kind::VARIABLE )
			continue;

		for ( int32_t k = 0; k < ( pack ? seen.count : 1 ); k++ ) {

			int32_t outer = pack ? t.pack_variables [ seen.first + k ] : seen.entity;
			bool held = t.variables [ outer ].storage == storage_kind::GLOBAL;

			for ( const capture& known : t.records [ record_index ].captures )
				held = held || known.named == outer;

			if ( !held )
				captures_variable ( t, record_index, t.emit, outer, capture_default == 1, i );

		}

	}

	for ( const capture& known : t.records [ record_index ].captures )
		needs_this = needs_this && !known.object;

	if ( needs_this && captures_this_type ( t, t.emit ) != 0 )
		captures_object ( t, record_index, t.emit, false, first );
	else if ( needs_this && t.quiet > 0 && t.emit >= 0 && t.emissions [ t.emit ].trial )
		read_problem ( t, first, "this is not a constant" );

}

void code::captures_store ( translation& t, const capture& given, int32_t address, int32_t place ) {

	const int32_t type = t.fields [ given.field ].type;
	operand outer;

	if ( given.object ) {

		int32_t pointer = 0;

		outer.kind = operand_kind::ADDRESS;
		outer.lvalue = true;
		outer.type = type;
		expressions_current_this ( t, place, outer.value, pointer );

	} else {

		outer = expressions_variable ( t, given.variable, place );

	}

	if ( expressions_is_bad ( outer ) )
		return;

	if ( given.reference )
		lower_store ( t, address, outer.value );
	else if ( types_is_record ( t.types, type ) || types_kind ( t.types, type ) == type_kind::ARRAY )
		initialize_copy ( t, address, outer, type, place );
	else
		expressions_store ( t, address, type, { }, outer, place );

}

void code::captures_start ( translation& t, const capture& given, int32_t address ) {

	pack_expansion packs;
	int32_t back = t.at;
	int32_t end = read_element_end ( t, given.starts_at, false );

	if ( given.element >= 0 ) {

		templates_expansion ( t, given.starts_at, end, end, packs );
		templates_element_begin ( t, packs, given.element );

	}

	t.at = given.starts_at;

	if ( given.reference ) {

		t.at++;

		operand target = expressions_assignment ( t );

		if ( !expressions_is_bad ( target ) )
			lower_store ( t, address, convert_address ( t, target ).value );

	} else {

		initialize_local ( t, address, t.fields [ given.field ].type, given.place );

	}

	if ( given.element >= 0 )
		templates_element_end ( t, packs );

	t.at = back;

}

code::operand code::captures_build ( translation& t, int32_t record_index, int32_t place ) {

	const stock::list < capture > captures = t.records [ record_index ].captures;
	operand closure = expressions_temporary ( t, t.records [ record_index ].type, place );
	int32_t depth = cleanup_depth ( t );
	init_place at;

	at.address = closure.value;

	for ( const capture& one : captures ) {

		if ( one.field < 0 )
			continue;

		int32_t address = lower_offset ( t, closure.value, t.fields [ one.field ].offset );

		if ( one.starts_at >= 0 )
			captures_start ( t, one, address );
		else
			captures_store ( t, one, address, place );

		initialize_hold ( t, initialize_field ( at, t.fields [ one.field ] ), t.fields [ one.field ].type, false );

	}

	cleanup_let_go ( t, depth );
	cleanup_temporary ( t, closure.value, closure.type );

	return closure;

}