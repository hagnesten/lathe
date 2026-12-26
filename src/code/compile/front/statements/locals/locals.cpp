#include "code/compile/front/statements/locals/locals.h"
#include "code/compile/back/listing/listing.h"
#include "code/compile/front/plain_c/extras/extras.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/declarations/members/members.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/guides/guides.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/lists/lists.h"
#include "code/compile/front/statements/bindings/bindings.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/plain_c/counted/counted.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

bool code::statements_taken ( translation& t, int32_t scope, int32_t name, int32_t type, int32_t place, bool parameters ) {

	for ( int32_t walk = scopes_head ( t, scope, name ); walk >= 0; walk = t.symbols [ walk ].next ) {

		const symbol& one = t.symbols [ walk ];

		if ( one.kind == symbol_kind::VARIABLE && one.entity >= 0 ) {

			const variable& held = t.variables [ one.entity ];

			if ( held.place != place && ( !parameters || held.storage == storage_kind::PARAMETER ) )
				return true;

		} else if ( one.kind == symbol_kind::TYPE && !parameters ) {

			const type_entry shape = types_at ( t.types, types_unqualified ( t.types, one.type ) );
			bool tag = ( shape.kind == type_kind::RECORD && t.records [ shape.entity ].name == name ) || ( shape.kind == type_kind::ENUM && t.enums [ shape.entity ].name == name );

			if ( !tag && one.type != type )
				return true;

		} else if ( ( one.kind == symbol_kind::FUNCTION || one.kind == symbol_kind::ENUMERATOR ) && !parameters ) {

			return true;

		}

	}

	return false;

}

void code::statements_only_once ( translation& t, int32_t name, int32_t type, int32_t place ) {

	if ( name < 0 || t.current < 0 || t.scopes [ t.current ].kind != scope_kind::BLOCK || names_is ( t.names, name, "_" ) )
		return;

	int32_t around = t.scopes [ t.current ].parent;
	bool taken = statements_taken ( t, t.current, name, type, place, false );

	if ( !taken && around >= 0 && t.scopes [ around ].kind == scope_kind::PARAMETERS )
		taken = statements_taken ( t, around, name, type, place, true );

	if ( !taken )
		return;

	stock::writer message;

	message.add ( names_letters ( t.names, name ) ).add ( " is declared twice in this block" );
	read_problem ( t, place, message );

}

void code::statements_name ( translation& t, int32_t index ) {

	const variable made = t.variables [ index ];

	lower_home ( t, made.name, made.type, made.address, made.place, false );

	if ( made.name < 0 )
		return;

	statements_only_once ( t, made.name, 0, made.place );

	int32_t declared = scopes_declare ( t, t.current, made.name, symbol_kind::VARIABLE );

	t.symbols [ declared ].entity = index;
	t.symbols [ declared ].type = made.type;

}

int32_t code::statements_local ( translation& t, int32_t name, int32_t type, int32_t place ) {

	int64_t size = scopes_size ( t, type );

	if ( size < 0 ) {

		scopes_complete ( t, type, place );
		size = 8;

	}

	int32_t index = t.variables.count ( );
	variable& made = t.variables.emplace ( );

	made.name = name;
	made.type = type;
	made.storage = storage_kind::LOCAL;
	made.emission = t.emit;
	made.place = place;
	made.address = lower_slot ( t, size, scopes_align ( t, type ) );

	if ( types_qualifiers ( t.types, type ) & TYPES_VOLATILE )
		lower_volatile ( t, made.address );

	if ( types_kind ( t.types, type ) == type_kind::ARRAY && t.emit >= 0 )
		t.emissions [ t.emit ].has_arrays = true;

	statements_name ( t, index );

	return index;

}

int32_t code::statements_adopt ( translation& t, int32_t name, int32_t type, const operand& value, int32_t place ) {

	if ( value.fresh && types_is_record ( t.types, type ) && convert_same_unqualified ( t, value.type, type ) ) {

		int32_t index = t.variables.count ( );
		variable& made = t.variables.emplace ( );

		made.name = name;
		made.type = type;
		made.storage = storage_kind::LOCAL;
		made.emission = t.emit;
		made.place = place;
		made.address = value.value;

		statements_name ( t, index );

		cleanup_release ( t, value.value );
		cleanup_push ( t, value.value, type );

		return index;

	}

	int32_t index = statements_local ( t, name, type, place );
	init_place at;

	at.address = t.variables [ index ].address;
	initialize_from ( t, at, type, value, place );
	cleanup_push ( t, t.variables [ index ].address, type );

	return index;

}

int32_t code::statements_bind_reference ( translation& t, int32_t name, int32_t type, const operand& value, int32_t place ) {

	int32_t address = initialize_reference ( t, type, value, true, place );

	if ( address < 0 && lower_live ( t ) )
		return -1;

	int32_t index = t.variables.count ( );
	variable& made = t.variables.emplace ( );

	made.name = name;
	made.type = type;
	made.storage = storage_kind::LOCAL;
	made.emission = t.emit;
	made.place = place;
	made.reference = true;
	made.address = lower_slot ( t, 8, 8 );
	lower_store ( t, t.variables [ index ].address, address );

	statements_name ( t, index );

	return index;

}

void code::statements_declaration ( translation& t ) {

	specifiers given;
	int32_t place = t.at;

	if ( !declarations_specifiers ( t, given ) ) {

		read_skip_statement ( t );

		return;

	}

	if ( ( given.is_static || given.is_thread_local ) && given.type != 0 && !given.is_typedef ) {

		statics_local ( t, given );

		return;

	}

	if ( given.type == 0 ) {

		read_problem ( t, place, "expected a type" );
		read_skip_statement ( t );

		return;

	}

	if ( read_take_mark ( t, ";" ) ) {

		if ( given.defined_type && types_is_record ( t.types, given.type ) && t.records [ types_at ( t.types, types_unqualified ( t.types, given.type ) ).entity ].name < 0 )
			declarations_anonymous_local ( t, given.type );

		return;

	}

	for ( ;; ) {

		if ( statements_binds_next ( t, given.type ) ) {
			int32_t mark = cleanup_mark ( t );

			statements_structured ( t, given.type, nullptr, place );
			cleanup_flush ( t, mark, place );

			return;

		}

		declarator named;

		if ( !declarations_declarator ( t, given.type, named, false ) ) {

			read_skip_statement ( t );

			return;

		}

		if ( given.is_typedef ) {

			int32_t made = scopes_declare ( t, t.current, named.name, symbol_kind::TYPE );

			if ( given.defined_type )
				linkage_name_type ( t, named.type, named.name );

			t.symbols [ made ].type = vectors_aligned ( t, declarations_full_type ( t, named ), named.marks.align );
			declarations_alias_align ( t, made, given, named );
			statements_only_once ( t, named.name, t.symbols [ made ].type, named.place );

		} else if ( types_kind ( t.types, named.type ) == type_kind::FUNCTION ) {

			statements_elsewhere ( t, given, named );

		} else if ( given.is_extern ) {

			statements_elsewhere ( t, given, named );

		} else if ( !given.is_constexpr || !statics_constexpr ( t, given, named ) ) {

			int32_t made = -1;
			int32_t mark = cleanup_mark ( t );

			if ( given.is_constexpr )
				named.type = declarations_constant_type ( t, named.type );

			bool fine = statements_variable ( t, named, made, given.is_constexpr );

			cleanup_flush ( t, mark, named.place );

			if ( !fine ) {

				read_skip_statement ( t );

				return;

			}

			attribute_set marks = given.marks;

			read_join ( marks, named.marks );

			if ( marks.cleanup >= 0 )
				extras_cleanup ( t, made, marks.cleanup, named.place );

			if ( !named.label.empty ( ) )
				statements_register ( t, made, named );

			if ( marks.align > 0 || given.alias_align > 0 )
				lower_align_slot ( t, t.variables [ made ].address, read_asked_align ( t, scopes_align_as ( t, t.variables [ made ].type, given.type, given.alias_align ), marks ) );

		}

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

void code::statements_register ( translation& t, int32_t variable_index, const declarator& named ) {

	uint8_t width = 0;
	stock::text name = named.label.starts ( "%" ) ? named.label.part ( 1, named.label.size ( ) - 1 ) : named.label;

	t.variables [ variable_index ].reg = name.empty ( ) ? -1 : listing_register ( t.module.processor, name, width );

	if ( t.variables [ variable_index ].reg < 0 )
		read_problem ( t, named.place, stock::writer ( ).add ( "there is no register " ).add ( named.label ) );

}

void code::statements_elsewhere ( translation& t, const specifiers& given, declarator& named ) {

	int32_t block = t.current;
	int32_t instantiating = t.instantiating;
	int32_t function = -1;
	bool is_function = types_kind ( t.types, named.type ) == type_kind::FUNCTION;
	t.current = scopes_enclosing_namespace ( t, block );
	t.instantiating = -1;

	if ( is_function )
		function = declarations_function ( t, given, named, -1 );
	else
		declarations_global ( t, given, named );

	int32_t found = scopes_find_here ( t, t.current, named.name );
	t.current = block;
	t.instantiating = instantiating;

	if ( found < 0 )
		return;

	int32_t declared = scopes_declare ( t, block, named.name, is_function ? symbol_kind::FUNCTION : symbol_kind::VARIABLE );
	t.symbols [ declared ].entity = is_function ? function : t.symbols [ found ].entity;
	t.symbols [ declared ].type = named.type;

}

bool code::statements_guided ( translation& t, const declarator& named, int32_t& made ) {

	stock::list < operand > arguments;
	int32_t type = expressions_arguments ( t, arguments ) ? guides_choose ( t, named.type, arguments, guides_form::VALUES, named.place ) : 0;

	if ( type == 0 )
		return false;

	made = statements_local ( t, named.name, type, named.place );

	int32_t address = t.variables [ made ].address;

	if ( !initialize_construct ( t, address, type, arguments, false, named.place ) )
		return false;

	cleanup_push ( t, address, type );

	return true;

}

int32_t code::statements_deduce ( translation& t, int32_t type, operand& value, int32_t place ) {

	value = expressions_settled ( t, value );

	if ( value.kind == operand_kind::OVERLOADS ) {

		read_problem ( t, place, "auto cannot tell which of these functions is meant" );

		return 0;

	}

	int32_t deduced = closures_deduce ( t, type, value );

	if ( deduced == 0 )
		read_problem ( t, place, "this value does not fit the type written with auto" );

	return deduced;

}

bool code::statements_variable ( translation& t, const declarator& named, int32_t& made, bool constant ) {

	int32_t type = named.type;

	made = -1;

	if ( guides_class ( t, type ) >= 0 && read_mark ( t, "(" ) )
		return statements_guided ( t, named, made );

	type = closures_is_exact ( t, type ) ? declarations_deduce ( t, type, false ) : lists_auto ( t, guides_ahead ( t, type, named.place ) );

	if ( type == 0 )
		return false;

	const type_entry shape = types_at ( t.types, type );
	bool deduced = closures_has_auto ( t, type );
	int32_t start = t.at;

	if ( deduced || types_is_reference ( t.types, type ) ) {

		operand value;

		if ( !initialize_one_value ( t, value ) )
			read_problem ( t, named.place, deduced ? "auto needs a value to start from" : "a reference needs a value to refer to" );

		if ( !deduced && value.kind == operand_kind::BRACED )
			value = calls_braced ( t, value, types_referred ( t.types, type ), named.place );

		if ( expressions_is_bad ( value ) )
			return false;

		if ( deduced )
			type = statements_deduce ( t, type, value, named.place );

		if ( type == 0 )
			return false;

		if ( types_is_reference ( t.types, type ) && !( deduced && shape.kind == type_kind::RVALUE && value.fresh ) ) {

			made = statements_bind_reference ( t, named.name, type, value, named.place );

		} else {

			made = statements_adopt ( t, named.name, types_referred ( t.types, type ), value, named.place );
			t.variables [ made ].declared = type;
			int32_t end = t.at;
			t.at = start;
			declarations_learn ( t, made, constant );
			t.at = end;

		}

		return true;

	}

	if ( counted_is ( t, type ) )
		return counted_local ( t, named, type, made );

	if ( shape.kind == type_kind::ARRAY && shape.length < 0 ) {

		int64_t length = initialize_unsized_length ( t, type );

		if ( length <= 0 ) {

			read_problem ( t, named.place, "an array without a size needs values to count" );

			return false;

		}

		type = types_array ( t.types, shape.base, length );

	}

	made = statements_local ( t, named.name, type, named.place );
	declarations_learn ( t, made, constant );
	initialize_local ( t, t.variables [ made ].address, type, named.place );
	cleanup_push ( t, t.variables [ made ].address, type );

	return true;

}

void code::statements_declare_from ( translation& t, int32_t declaration, const operand& value ) {

	specifiers given;
	int32_t place = declaration;

	t.at = declaration;

	if ( !declarations_specifiers ( t, given ) || given.type == 0 ) {

		read_problem ( t, place, "expected a declaration before :" );

		return;

	}

	if ( statements_binds_next ( t, given.type ) ) {
		statements_structured ( t, given.type, &value, place );

		return;

	}

	declarator named;

	if ( !declarations_declarator ( t, given.type, named, false ) )
		return;

	operand from = value;
	int32_t type = closures_has_auto ( t, named.type ) ? statements_deduce ( t, named.type, from, named.place ) : named.type;

	if ( types_is_reference ( t.types, type ) )
		statements_bind_reference ( t, named.name, type, from, named.place );
	else if ( type != 0 )
		statements_adopt ( t, named.name, type, from, named.place );

}