#include "code/compile/front/expressions/primary/primary.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/builtins/builtins.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/lambdas/lambdas.h"
#include "code/compile/front/expressions/packs/packs.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/expressions/values/values.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/concepts/concepts.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/rtti/rtti.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statics/statics.h"
#include "code/compile/front/suffixes/suffixes.h"
#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/traits/traits.h"
#include "code/compile/front/types/types.h"

code::operand code::expressions_postfix ( translation& t, operand base ) {

	for ( ;; ) {

		if ( expressions_is_bad ( base ) || !read_step ( t ) )
			return base;

		int32_t place = t.at;

		if ( read_mark ( t, "(" ) ) {

			stock::list < operand > arguments;

			if ( base.kind == operand_kind::TYPE ) {

				base = expressions_functional_cast ( t, base.type, place );

				continue;

			}

			if ( !expressions_arguments ( t, arguments ) )
				return expressions_bad ( );

			base = calls_invoke ( t, base, arguments, place );

			continue;

		}

		if ( read_mark ( t, "{" ) && base.kind == operand_kind::TYPE ) {

			base = expressions_functional_cast ( t, base.type, place );

			continue;

		}

		if ( read_mark ( t, "[" ) && !read_mark ( t, "[", 1 ) ) {

			t.at++;

			bool angle = t.in_angle;

			t.in_angle = false;

			operand index = expressions_parse ( t );

			t.in_angle = angle;
			read_expect ( t, "]" );

			if ( types_is_record ( t.types, base.type ) ) {

				operand pair [ 2 ] = { base, index };
				bool found = false;

				base = expressions_overloaded ( t, mark_of ( "[]" ), pair, 2, place, found );

				if ( !found ) {

					read_problem ( t, place, "this class has no [ ] operator" );

					return expressions_bad ( );

				}

				continue;

			}

			base = expressions_index ( t, base, index, place );

			continue;

		}

		if ( read_mark ( t, "." ) || read_mark ( t, "->" ) ) {

			bool arrow = read_mark ( t, "->" );

			t.at++;
			base = expressions_member ( t, base, arrow, place );

			continue;

		}

		if ( read_mark ( t, "++" ) || read_mark ( t, "--" ) ) {

			bool up = read_mark ( t, "++" );

			t.at++;
			base = expressions_increment ( t, base, up, true, place );

			continue;

		}

		return base;

	}

}

code::operand code::expressions_primary ( translation& t ) {

	int32_t place = t.at;
	const piece& one = read_peek ( t );

	switch ( one.kind ) {

		case token_kind::NUMBER: return expressions_number ( t );
		case token_kind::CHARACTER: return suffixes_character ( t );
		case token_kind::STRING: return suffixes_string ( t );
		default: break;

	}

	if ( piece_mark ( one, "(" ) ) {

		bool angle = t.in_angle;
		int32_t close = read_close_of ( t, t.at );

		for ( int32_t i = t.at + 1, depth = 0; i < close; i++ ) {

			const piece& inside = t.tokens [ i ];

			if ( piece_mark ( inside, "(" ) || piece_mark ( inside, "[" ) || piece_mark ( inside, "{" ) )
				depth++;
			else if ( piece_mark ( inside, ")" ) || piece_mark ( inside, "]" ) || piece_mark ( inside, "}" ) )
				depth--;
			else if ( depth == 0 && piece_mark ( inside, "..." ) && ( ( i == t.at + 1 && expressions_fold_operator ( t, i + 1 ) ) || ( i > t.at + 1 && expressions_fold_operator ( t, i - 1 ) ) ) )
				return expressions_fold ( t, t.at, i, close );

		}

		t.at++;
		t.in_angle = false;

		operand inner = expressions_parse ( t );

		t.in_angle = angle;
		read_expect ( t, ")" );

		return inner;

	}

	if ( piece_mark ( one, "[" ) )
		return expressions_lambda ( t );

	if ( one.kind == token_kind::NAME && one.name >= 0 && one.name < KEYWORD_FINAL ) {

		switch ( one.name ) {

			case KEYWORD_TRUE: t.at++; return convert_bool ( true );
			case KEYWORD_FALSE: t.at++; return convert_bool ( false );
			case KEYWORD_NULLPTR: t.at++; return convert_constant ( types_builtin ( type_kind::NULLPTR ), 0 );
			case KEYWORD_THIS: t.at++; return expressions_this ( t, place );
			case KEYWORD_STATIC_CAST: return expressions_named_cast ( t, EXPRESSIONS_STATIC );
			case KEYWORD_REINTERPRET_CAST: return expressions_named_cast ( t, EXPRESSIONS_REINTERPRET );
			case KEYWORD_CONST_CAST: return expressions_named_cast ( t, EXPRESSIONS_CONST );
			case KEYWORD_REQUIRES: return concepts_requires ( t );

			case KEYWORD_DYNAMIC_CAST: return rtti_dynamic_cast ( t );
			case KEYWORD_TYPEID: return rtti_typeid ( t );

			case KEYWORD_OPERATOR:

				break;

			default: {

				if ( !qualify_starts_type ( t ) )
					break;

				specifiers given;

				if ( !declarations_specifiers ( t, given ) || given.type == 0 ) {

					read_problem ( t, place, "expected an expression" );

					return expressions_bad ( );

				}

				operand made;

				made.kind = operand_kind::TYPE;
				made.type = given.type;
				made.place = place;

				return made;

			}

		}

	}

	if ( one.kind == token_kind::NAME && traits_named ( one.name ) && read_mark ( t, "(", 1 ) )
		return traits_ask ( t, *traits_named ( one.name ) );

	int32_t ahead = piece_mark ( one, "::" ) ? 1 : 0;
	const piece& called = read_peek ( t, ahead );

	if ( called.kind == token_kind::NAME && supplied_named ( called.name ) && read_mark ( t, "(", ahead + 1 ) ) {

		t.at += ahead;

		return expressions_supplied ( t, *supplied_named ( called.name ) );

	}

	if ( one.kind == token_kind::NAME || piece_mark ( one, "::" ) ) {

		resolved found;

		if ( !qualify_parse ( t, found, false ) )
			return expressions_bad ( );

		return expressions_resolved ( t, found );

	}

	if ( one.kind == token_kind::END )
		read_problem ( t, place, "expected an expression before the end of the file" );
	else {

		stock::writer message;

		message.add ( "expected an expression before " ).add ( one.letters, one.size );
		read_problem ( t, place, message );

	}

	return expressions_bad ( );

}

code::operand code::expressions_resolved ( translation& t, resolved& found ) {

	operand made;

	made.place = found.place;

	switch ( found.kind ) {

		case symbol_kind::NONE: {

			if ( !found.qualified && read_mark ( t, "(" ) ) {

				made.kind = operand_kind::OVERLOADS;
				made.name = found.name;
				made.type = types_builtin ( type_kind::VOID );

				return made;

			}

			stock::writer message;

			message.add ( names_letters ( t.names, found.name ) ).add ( " is not declared" );
			read_problem ( t, found.place, message );

			return expressions_bad ( );

		}

		case symbol_kind::VARIABLE:

			return expressions_variable ( t, t.symbols [ found.symbol ].entity, found.place );

		case symbol_kind::FUNCTION:
		case symbol_kind::TEMPLATE: {

			if ( found.kind == symbol_kind::TEMPLATE && !found.has_arguments && qualify_names_class ( t, t.symbols [ found.symbol ].entity ) ) {

				made.kind = operand_kind::TYPE;
				made.type = types_auto ( t.types, t.symbols [ found.symbol ].entity );

				return made;

			}


			made.kind = operand_kind::OVERLOADS;
			made.symbol = found.symbol;
			made.type = types_builtin ( type_kind::VOID );
			made.condition = found.qualified;
			made.name = found.qualified ? -1 : found.name;
			made.lvalue = true;

			if ( found.has_arguments ) {

				made.explicit_first = types_store_arguments ( t.types, found.arguments.data ( ), found.arguments.count ( ) );
				made.explicit_count = found.arguments.count ( );

			}

			int32_t owner = t.symbols [ found.symbol ].scope;
			int32_t this_value = -1;
			int32_t this_type = 0;

			if ( owner >= 0 && t.scopes [ owner ].kind == scope_kind::RECORD && t.emit >= 0 && t.emissions [ t.emit ].closure_record != t.scopes [ owner ].entity && expressions_current_this ( t, found.place, this_value, this_type ) ) {

				int32_t record_type = types_at ( t.types, this_type ).base;
				int32_t inside = types_at ( t.types, types_unqualified ( t.types, record_type ) ).entity;

				if ( inside == t.scopes [ owner ].entity || ( inside >= 0 && scopes_is_base ( t, inside, t.scopes [ owner ].entity ) ) ) {

					made.object = this_value;
					made.object_type = record_type;

				}

			}

			return made;

		}

		case symbol_kind::FIELD: {
			if ( t.discard && ( t.emit < 0 || t.emissions [ t.emit ].this_value < 0 ) ) {

				const field& one = t.fields [ t.symbols [ found.symbol ].entity ];

				made.kind = operand_kind::ADDRESS;
				made.lvalue = true;
				made.type = types_referred ( t.types, one.type );

				return made;

			}

			operand self = expressions_this ( t, found.place );

			if ( expressions_is_bad ( self ) )
				return self;

			operand object = expressions_dereference ( t, self, found.place );
			int32_t here = types_at ( t.types, types_unqualified ( t.types, object.type ) ).entity;
			int32_t owner = t.fields [ t.symbols [ found.symbol ].entity ].record;

			if ( here != owner && !( here >= 0 && owner >= 0 && scopes_is_base ( t, here, owner ) ) ) {

				read_problem ( t, found.place, "this field belongs to another class" );

				return expressions_bad ( );

			}

			return expressions_field ( t, object, t.symbols [ found.symbol ].entity, found.place );

		}

		case symbol_kind::ENUMERATOR:
		case symbol_kind::VALUE:

			made = convert_constant ( found.type, found.value );
			made.place = found.place;

			return made;

		case symbol_kind::TYPE:

			made.kind = operand_kind::TYPE;
			made.type = found.type;

			return made;

		case symbol_kind::PACK:
		case symbol_kind::PARAMETER_PACK: {

			if ( found.kind == symbol_kind::PARAMETER_PACK && found.pack_element >= 0 )
				return expressions_variable ( t, t.pack_variables [ t.symbols [ found.symbol ].first + found.pack_element ], found.place );

			stock::writer message;

			message.add ( "the parameter pack " ).add ( names_letters ( t.names, found.name ) ).add ( " must be expanded with ..." );
			read_problem ( t, found.place, message );

			return expressions_bad ( );

		}

		default: {

			stock::writer message;

			message.add ( names_letters ( t.names, found.name ) ).add ( " is not a value" );
			read_problem ( t, found.place, message );

			return expressions_bad ( );

		}

	}

}

code::operand code::expressions_variable ( translation& t, int32_t index, int32_t place ) {

	const variable& one = t.variables [ index ];

	t.declared = one.declared != 0 ? one.declared : one.type;

	if ( !one.known )
		return expressions_variable_place ( t, index, place );

	operand made = types_is_floating ( t.types, one.type ) ? convert_real ( one.type, one.real ) : convert_constant ( one.type, one.number );
	made.lvalue = true;
	made.named = index;
	made.place = place;

	return made;

}

code::operand code::expressions_variable_place ( translation& t, int32_t index, int32_t place ) {

	variable one = t.variables [ index ];
	operand made;

	made.place = place;

	if ( one.storage == storage_kind::GLOBAL ) {

		made.kind = operand_kind::ADDRESS;
		made.lvalue = true;
		made.type = one.type;

		if ( one.symbol < 0 ) {

			made.type = types_referred ( t.types, one.type );

			return made;

		}

		if ( !t.discard )
			statics_start ( t, index );

		if ( t.module.symbols [ one.symbol ].kind == ir_symbol_kind::THREAD ) {

			made.value = lower_thread_address ( t, one.symbol, statics_thread_support ( t ) );

			return made;

		}

		if ( one.imported ) {

			made.value = calls_imported ( t, one.symbol );

			return made;

		}

		made.global = one.symbol;
		made.value = lower_symbol ( t, one.symbol );

		if ( types_is_reference ( t.types, one.type ) ) {

			const stock::list < ir_relocation >& target = t.module.symbols [ one.symbol ].relocations;

			made.type = types_referred ( t.types, one.type );
			made.global = target.empty ( ) ? -1 : target [ 0 ].symbol;
			made.number = target.empty ( ) ? 0 : target [ 0 ].addend;
			made.value = target.empty ( ) ? lower_load ( t, ir_type::I64, made.value ) : lower_offset ( t, lower_symbol ( t, made.global ), made.number );

		}

		return made;

	}

	if ( one.storage == storage_kind::CAPTURE ) {

		if ( t.emit < 0 || one.emission != t.emit || t.emissions [ t.emit ].this_value < 0 ) {

			read_problem ( t, place, "this captured value is used outside its lambda" );

			return expressions_bad ( );

		}

		int32_t address = lower_offset ( t, t.emissions [ t.emit ].this_value, one.number );

		made.kind = operand_kind::ADDRESS;
		made.lvalue = true;

		if ( one.reference ) {

			made.type = types_referred ( t.types, one.type );
			made.value = lower_load ( t, ir_type::I64, address );

		} else {

			made.type = one.type;
			made.value = address;

		}

		return made;

	}

	if ( one.emission != t.emit ) {

		if ( t.emit < 0 ) {

			read_problem ( t, place, "a local variable is used outside its function" );

			return expressions_bad ( );

		}

		emission& here = t.emissions [ t.emit ];

		if ( here.closure_record < 0 || here.capture_default == 0 ) {

			stock::writer message;

			if ( here.closure_record < 0 )
				message.add ( names_letters ( t.names, one.name ) ).add ( " is not a constant" );
			else
				message.add ( "the lambda does not capture " ).add ( names_letters ( t.names, one.name ) ).add ( "; name it in [ ] or use [ & ]" );

			read_problem ( t, place, message );

			return expressions_bad ( );

		}

		if ( one.emission != here.outer ) {

			read_problem ( t, place, "a lambda inside a lambda cannot reach this far yet" );

			return expressions_bad ( );

		}

		bool by_reference = expressions_captures_address ( t, one, here.capture_default == 1, place );
		int32_t referred = types_referred ( t.types, one.type );
		int32_t field_type = by_reference ? types_pointer ( t.types, referred ) : types_unqualified ( t.types, referred );
		int32_t field_index = expressions_closure_field ( t, here.closure_record, one.name, field_type, place );
		t.emissions [ t.emit ].captured.push ( index );
		t.emissions [ t.emit ].captured.push ( field_index );
		t.emissions [ t.emit ].captured.push ( by_reference ? 1 : 0 );

		return expressions_variable ( t, expressions_capture ( t, t.emit, index, field_index, by_reference, place ), place );

	}

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;

	if ( one.reference ) {

		made.type = types_referred ( t.types, one.type );
		made.value = lower_load ( t, ir_type::I64, one.address );
		made.bits = one.bits;

	} else {

		made.type = one.type;
		made.value = one.address;

	}

	return made;

}

bool code::expressions_current_this ( translation& t, int32_t place, int32_t& value, int32_t& type ) {

	value = -1;
	type = 0;

	if ( t.emit < 0 )
		return false;

	if ( t.emissions [ t.emit ].closure_record < 0 ) {

		value = t.emissions [ t.emit ].this_value;
		type = t.emissions [ t.emit ].this_type;

		return value >= 0;

	}

	if ( t.emissions [ t.emit ].this_field < 0 ) {

		const emission& here = t.emissions [ t.emit ];

		if ( here.outer < 0 || here.capture_default == 0 || t.emissions [ here.outer ].this_value < 0 || t.emissions [ here.outer ].closure_record >= 0 )
			return false;

		int32_t outer_type = t.emissions [ here.outer ].this_type;
		int32_t field_index = expressions_closure_field ( t, here.closure_record, names_intern ( t.names, "(this)" ), outer_type, place );

		t.emissions [ t.emit ].this_field = t.fields [ field_index ].offset;
		t.emissions [ t.emit ].outer_this_type = outer_type;
		t.emissions [ t.emit ].captured.push ( -1 );
		t.emissions [ t.emit ].captured.push ( field_index );
		t.emissions [ t.emit ].captured.push ( 0 );

	}

	const emission& now = t.emissions [ t.emit ];
	int32_t address = lower_offset ( t, now.this_value, now.this_field );

	value = now.copies_this ? address : lower_load ( t, ir_type::I64, address );
	type = now.outer_this_type;

	return true;

}

code::operand code::expressions_this ( translation& t, int32_t place ) {

	int32_t value = -1;
	int32_t type = 0;

	if ( !expressions_current_this ( t, place, value, type ) ) {

		read_problem ( t, place, t.emit >= 0 && t.emissions [ t.emit ].closure_record >= 0 ? "the lambda does not capture this; write [ this ], [ *this ], [ & ] or [ = ]" : "this is used outside a member function" );

		return expressions_bad ( );

	}

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = type;
	made.value = value;
	made.place = place;

	return made;

}