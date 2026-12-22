#include "code/compile/front/statements/locals/locals.h"
#include "code/compile/front/declarations/callables/callables.h"
#include "code/compile/front/declarations/globals/globals.h"
#include "code/compile/front/declarations/members/members.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/guides/guides.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/statements/bindings/bindings.h"
#include "code/compile/front/cleanup/cleanup.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/types/types.h"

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

	if ( types_kind ( t.types, type ) == type_kind::ARRAY && t.emit >= 0 )
		t.emissions [ t.emit ].has_arrays = true;

	if ( name >= 0 ) {

		int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = index;
		t.symbols [ declared ].type = type;

	}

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

		if ( name >= 0 ) {

			int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::VARIABLE );

			t.symbols [ declared ].entity = index;
			t.symbols [ declared ].type = type;

		}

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

	if ( name >= 0 ) {

		int32_t declared = scopes_declare ( t, t.current, name, symbol_kind::VARIABLE );

		t.symbols [ declared ].entity = index;
		t.symbols [ declared ].type = type;

	}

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

	bool is_auto = types_kind ( t.types, types_unqualified ( t.types, given.type ) ) == type_kind::AUTO;

	for ( ;; ) {

		if ( is_auto && ( read_mark ( t, "[" ) || ( ( read_mark ( t, "&" ) || read_mark ( t, "&&" ) ) && read_mark ( t, "[", 1 ) ) ) ) {

			bool by_reference = !read_mark ( t, "[" );

			if ( by_reference )
				t.at++;

			statements_structured ( t, by_reference, nullptr, place );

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

			t.symbols [ made ].type = named.type;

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

			if ( marks.align > 0 )
				lower_align_slot ( t, t.variables [ made ].address, read_asked_align ( t, scopes_align ( t, t.variables [ made ].type ), marks ) );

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
	int32_t type = expressions_arguments ( t, arguments ) ? guides_choose ( t, named.type, arguments, false, named.place ) : 0;

	if ( type == 0 )
		return false;

	made = statements_local ( t, named.name, type, named.place );

	int32_t address = t.variables [ made ].address;

	if ( !initialize_construct ( t, address, type, arguments, false, named.place ) )
		return false;

	cleanup_push ( t, address, type );

	return true;

}

bool code::statements_variable ( translation& t, const declarator& named, int32_t& made, bool constant ) {

	int32_t type = named.type;

	made = -1;

	if ( guides_class ( t, type ) >= 0 && read_mark ( t, "(" ) )
		return statements_guided ( t, named, made );

	type = guides_ahead ( t, type, named.place );

	if ( type == 0 )
		return false;

	const type_entry shape = types_at ( t.types, type );
	int32_t inner = types_referred ( t.types, type );
	bool deduced = types_kind ( t.types, types_unqualified ( t.types, inner ) ) == type_kind::AUTO;

	int32_t start = t.at;

	if ( deduced || types_is_reference ( t.types, type ) ) {

		operand value;

		if ( read_take_mark ( t, "=" ) ) {

			value = read_mark ( t, "{" ) ? expressions_bad ( ) : expressions_assignment ( t );

		} else if ( read_take_mark ( t, "{" ) ) {

			value = expressions_assignment ( t );
			read_expect ( t, "}" );

		} else {

			read_problem ( t, named.place, deduced ? "auto needs a value to start from" : "a reference needs a value to refer to" );

		}

		if ( expressions_is_bad ( value ) )
			return false;

		if ( !deduced ) {

			made = statements_bind_reference ( t, named.name, type, value, named.place );

		} else if ( shape.kind == type_kind::REFERENCE || shape.kind == type_kind::RVALUE ) {

			bool keep_const = types_is_const ( t.types, inner );
			int32_t referred = types_qualified ( t.types, value.type, keep_const ? TYPES_CONST : 0 );

			if ( shape.kind == type_kind::RVALUE && value.fresh )
				made = statements_adopt ( t, named.name, types_unqualified ( t.types, value.type ), value, named.place );
			else
				made = statements_bind_reference ( t, named.name, shape.kind == type_kind::RVALUE && !value.lvalue ? types_rvalue ( t.types, referred ) : types_reference ( t.types, referred ), value, named.place );

		} else {

			operand plain = types_is_record ( t.types, value.type ) ? value : convert_value ( t, value );
			int32_t made_type = types_unqualified ( t.types, plain.type );

			if ( value.kind == operand_kind::OVERLOADS ) {

				read_problem ( t, named.place, "auto cannot hold a function name yet" );

				return false;

			}

			if ( types_is_const ( t.types, inner ) )
				made_type = types_qualified ( t.types, made_type, TYPES_CONST );

			made = statements_adopt ( t, named.name, made_type, plain, named.place );
			int32_t end = t.at;
			t.at = start;
			declarations_learn ( t, made, constant );
			t.at = end;

		}

		return true;

	}

	if ( shape.kind == type_kind::ARRAY && shape.length < 0 ) {

		int64_t length = initialize_unsized_length ( t );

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

	bool is_auto = types_kind ( t.types, types_unqualified ( t.types, given.type ) ) == type_kind::AUTO;

	if ( is_auto && ( read_mark ( t, "[" ) || ( ( read_mark ( t, "&" ) || read_mark ( t, "&&" ) ) && read_mark ( t, "[", 1 ) ) ) ) {

		bool by_reference = !read_mark ( t, "[" );

		if ( by_reference )
			t.at++;

		statements_structured ( t, by_reference, &value, place );

		return;

	}

	declarator named;

	if ( !declarations_declarator ( t, given.type, named, false ) )
		return;

	int32_t type = named.type;
	int32_t inner = types_referred ( t.types, type );
	bool deduced = types_kind ( t.types, types_unqualified ( t.types, inner ) ) == type_kind::AUTO;

	if ( types_is_reference ( t.types, type ) ) {

		int32_t referred = deduced ? types_qualified ( t.types, value.type, types_is_const ( t.types, inner ) ? TYPES_CONST : 0 ) : inner;

		statements_bind_reference ( t, named.name, types_reference ( t.types, referred ), value, named.place );

		return;

	}

	if ( deduced ) {

		operand plain = types_is_record ( t.types, value.type ) ? value : convert_value ( t, value );
		int32_t made_type = types_unqualified ( t.types, plain.type );

		if ( types_is_const ( t.types, inner ) )
			made_type = types_qualified ( t.types, made_type, TYPES_CONST );

		statements_adopt ( t, named.name, made_type, plain, named.place );

		return;

	}

	int32_t index = statements_local ( t, named.name, type, named.place );
	init_place at;

	at.address = t.variables [ index ].address;
	initialize_from ( t, at, type, value, named.place );

}