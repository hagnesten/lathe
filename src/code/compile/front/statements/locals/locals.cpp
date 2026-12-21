#include "code/compile/front/statements/locals/locals.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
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

	if ( value.kind == operand_kind::ADDRESS && !value.lvalue && types_is_record ( t.types, type ) && convert_same_unqualified ( t, value.type, type ) ) {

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

	int32_t referred = types_referred ( t.types, type );
	int32_t address = -1;
	int64_t offset = 0;

	if ( expressions_is_bad ( value ) )
		return -1;

	if ( value.kind == operand_kind::ADDRESS && ( value.lvalue || types_is_const ( t.types, referred ) || types_kind ( t.types, type ) == type_kind::RVALUE ) && convert_base_offset ( t, value.type, referred, false, offset ) ) {

		if ( types_is_const ( t.types, value.type ) && !types_is_const ( t.types, referred ) ) {

			read_problem ( t, place, "this reference would drop const" );

			return -1;

		}

		address = convert_base_address ( t, value.value, value.type, referred );

	} else if ( value.kind == operand_kind::ADDRESS && convert_same_unqualified ( t, value.type, referred ) ) {

		if ( !value.lvalue && types_kind ( t.types, type ) == type_kind::REFERENCE && !types_is_const ( t.types, referred ) ) {

			read_problem ( t, place, "a reference that is not const cannot bind to a temporary" );

			return -1;

		}

		if ( types_is_const ( t.types, value.type ) && !types_is_const ( t.types, referred ) ) {

			read_problem ( t, place, "this reference would drop const" );

			return -1;

		}

		address = value.value;

		if ( !value.lvalue && cleanup_release ( t, address ) )
			cleanup_push ( t, address, referred );

	} else {

		if ( types_kind ( t.types, type ) == type_kind::REFERENCE && !types_is_const ( t.types, referred ) ) {

			read_problem ( t, place, "a reference that is not const needs a value of its own type" );

			return -1;

		}

		operand temporary = expressions_temporary ( t, referred, place );

		if ( expressions_is_bad ( temporary ) )
			return -1;

		expressions_store ( t, temporary.value, referred, value, place );
		address = temporary.value;

	}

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

	if ( read_take_mark ( t, ";" ) )
		return;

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

			t.symbols [ made ].type = named.type;

		} else if ( types_kind ( t.types, named.type ) == type_kind::FUNCTION ) {

			read_problem ( t, named.place, "local function declarations are not supported" );

		} else {

			int32_t made = -1;
			int32_t mark = cleanup_mark ( t );
			bool fine = statements_variable ( t, named, made );

			cleanup_flush ( t, mark, named.place );

			if ( !fine ) {

				read_skip_statement ( t );

				return;

			}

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

bool code::statements_variable ( translation& t, const declarator& named, int32_t& made ) {

	int32_t type = named.type;
	const type_entry shape = types_at ( t.types, type );
	int32_t inner = types_referred ( t.types, type );
	bool deduced = types_kind ( t.types, types_unqualified ( t.types, inner ) ) == type_kind::AUTO;

	made = -1;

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

			if ( shape.kind == type_kind::RVALUE && !value.lvalue )
				made = statements_adopt ( t, named.name, types_unqualified ( t.types, value.type ), value, named.place );
			else
				made = statements_bind_reference ( t, named.name, types_reference ( t.types, referred ), value, named.place );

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