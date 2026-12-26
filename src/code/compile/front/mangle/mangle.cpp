#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/attached/attached.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/closures/closures.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/fixed/names/names.h"
#include "code/compile/front/linkage/linkage.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/statements/nesting/nesting.h"
#include "stock/codecs/hex/hex.h"
#include "code/compile/front/suffixes/suffixes.h"

void code::mangle_number ( int64_t value, stock::writer& out ) {

	uint64_t magnitude = value < 0 ? 0 - static_cast < uint64_t > ( value ) : static_cast < uint64_t > ( value );
	char digits [ 16 ];
	int32_t count = 0;

	if ( value < 0 )
		out.letter ( '?' );

	if ( magnitude >= 1 && magnitude <= 10 ) {

		out.letter ( static_cast < char > ( '0' + magnitude - 1 ) );

		return;

	}

	for ( ; magnitude > 0; magnitude >>= 4 )
		digits [ count++ ] = static_cast < char > ( 'A' + ( magnitude & 15 ) );

	if ( count == 0 )
		out.letter ( 'A' );

	for ( int32_t i = count - 1; i >= 0; i-- )
		out.letter ( digits [ i ] );

	out.letter ( '@' );

}

void code::mangle_piece ( mangle_state& state, const char* letters, int32_t size, stock::writer& out ) {

	stock::text one ( letters, size );

	for ( int32_t i = 0; i < state.names.count ( ); i++ ) {

		if ( state.names [ i ] == one ) {

			out.letter ( static_cast < char > ( '0' + i ) );

			return;

		}

	}

	if ( state.names.count ( ) < MANGLE_MOST_BACK )
		state.names.push ( one );

	out.add ( letters, size ).letter ( '@' );

}

bool code::mangle_operator ( const translation& t, mangle_state& state, int32_t name, stock::writer& out ) {

	const mangle_operator_code codes [ 45 ] = {
		{ "operator new", "?2" }, { "operator delete", "?3" }, { "operator=", "?4" }, { "operator>>", "?5" }, { "operator<<", "?6" }, { "operator!", "?7" },
		{ "operator==", "?8" }, { "operator!=", "?9" }, { "operator[]", "?A" }, { "operator->", "?C" }, { "operator*", "?D" }, { "operator++", "?E" },
		{ "operator--", "?F" }, { "operator-", "?G" }, { "operator+", "?H" }, { "operator&", "?I" }, { "operator->*", "?J" }, { "operator/", "?K" },
		{ "operator%", "?L" }, { "operator<", "?M" }, { "operator<=", "?N" }, { "operator>", "?O" }, { "operator>=", "?P" }, { "operator,", "?Q" },
		{ "operator()", "?R" }, { "operator~", "?S" }, { "operator^", "?T" }, { "operator|", "?U" }, { "operator&&", "?V" }, { "operator||", "?W" },
		{ "operator*=", "?X" }, { "operator+=", "?Y" }, { "operator-=", "?Z" }, { "operator/=", "?_0" }, { "operator%=", "?_1" }, { "operator>>=", "?_2" },
		{ "operator<<=", "?_3" }, { "operator&=", "?_4" }, { "operator|=", "?_5" }, { "operator^=", "?_6" }, { "operator new[]", "?_U" }, { "operator delete[]", "?_V" },
		{ "operator<=>", "?__M" }, { "operator co_await", "?__L" }, { "operator ", "?B" }
	};

	if ( name < 0 )
		return false;

	const char* letters = names_letters ( t.names, name );
	stock::text spelled ( letters, names_size ( t.names, name ) );

	if ( !spelled.starts ( "operator" ) )
		return false;

	for ( const mangle_operator_code& one : codes ) {

		if ( spelled == one.name ) {

			out.add ( one.code );

			return true;

		}

	}

	if ( spelled.starts ( SUFFIXES_OPERATOR ) ) {

		out.add ( "?__K" );
		mangle_piece ( state, letters + stock::length ( SUFFIXES_OPERATOR ), spelled.size ( ) - stock::length ( SUFFIXES_OPERATOR ), out );

		return true;

	}

	if ( spelled.starts ( "operator " ) ) {

		out.add ( "?B" );

		return true;

	}

	return false;

}

void code::mangle_unit ( const translation& t, mangle_state& state, stock::writer& out ) {

	const stock::text& path = t.source.files [ t.source.main_file ].path;
	uint32_t key = static_cast < uint32_t > ( ir_name_key ( path.get ( ), path.size ( ) ) );
	stock::writer made;

	made.add ( "?A0x" ).add ( stock::hex_write ( &key, 4 ).get ( ) );
	mangle_piece ( state, made.get ( ), made.size ( ), out );

}

void code::mangle_scope ( translation& t, mangle_state& state, int32_t scope, stock::writer& out, int32_t place ) {

	for ( int32_t walk = scope; walk > ENTITIES_GLOBAL_SCOPE; walk = t.scopes [ walk ].parent ) {

		const code::scope one = t.scopes [ walk ];

		if ( one.kind == scope_kind::RECORD && one.entity >= 0 ) {

			mangle_record_name ( t, state, one.entity, out );
			place = t.records [ one.entity ].place;

		} else if ( one.internal || linkage_undeclared ( t, walk ) ) {

			mangle_unit ( t, state, out );

		} else if ( one.kind == scope_kind::NAMESPACE && one.name >= 0 ) {

			mangle_piece ( state, names_letters ( t.names, one.name ), names_size ( t.names, one.name ), out );

		} else if ( one.kind == scope_kind::PARAMETERS || one.kind == scope_kind::BLOCK ) {

			int32_t function_index = linkage_function ( t, walk );
			int32_t symbol = t.functions [ function_index ].symbol;
			stock::writer named;

			if ( symbol >= 0 )
				named.add ( t.module.symbols [ symbol ].name );
			else
				calls_link_name ( t, function_index, named );

			if ( t.functions [ function_index ].flags & FUNCTION_INTERNAL )
				mangle_unit ( t, state, out );

			out.letter ( '?' );
			mangle_number ( nesting_number ( t, function_index, place ), out );
			out.letter ( '?' );

			if ( mangle_plain ( t, function_index ) ) {

				out.letter ( '?' ).add ( named.get ( ), named.size ( ) ).add ( "@@9@" );

				return;

			}

			stock::writer alone;

			mangle_function ( t, function_index, alone );
			attached_ending ( t, attached_function ( t, function_index ), alone );

			if ( stock::equal ( alone.get ( ), named.get ( ) ) )
				mangle_function_in ( t, state, function_index, out );
			else
				out.add ( named.get ( ), named.size ( ) );

			out.letter ( '@' );

			return;

		}

	}

	out.letter ( '@' );

}

void code::mangle_type_name ( translation& t, mangle_state& state, int32_t name, int32_t scope, int32_t place, int32_t ordinal, bool is_lambda, stock::writer& out ) {

	int32_t function_index = linkage_function ( t, scope );
	const code::scope& holder = t.scopes [ scope ];
	int32_t start = function_index >= 0 ? t.functions [ function_index ].body_first : holder.kind == scope_kind::RECORD ? t.records [ holder.entity ].place : 0;
	stock::writer made;

	if ( is_lambda || name < 0 )
		made.add ( is_lambda ? "<lambda_" : "<unnamed-type-" ).number ( place - start );
	else
		made.add ( names_letters ( t.names, name ), names_size ( t.names, name ) );

	if ( ordinal > 0 )
		made.letter ( '.' ).number ( ordinal );

	if ( is_lambda || name < 0 )
		made.letter ( '>' );

	mangle_piece ( state, made.get ( ), made.size ( ), out );

}

void code::mangle_owned ( translation& t, mangle_state& state, int32_t number, const lambda_owner& owner, stock::writer& out ) {

	stock::writer made;

	made.add ( "<lambda_" ).number ( number ).letter ( '>' );
	mangle_piece ( state, made.get ( ), made.size ( ), out );

	if ( owner.instance == 0 )
		return mangle_piece ( state, names_letters ( t.names, owner.name ), names_size ( t.names, owner.name ), out );

	const type_entry instance = types_at ( t.types, owner.instance );
	stock::writer id;

	mangle_template_id ( t, instance.entity, owner.name, t.types.arguments.data ( ) + instance.first, instance.count, id );
	mangle_piece ( state, id.get ( ), id.size ( ), out );

}

void code::mangle_record_name ( translation& t, mangle_state& state, int32_t record_index, stock::writer& out ) {

	const record& one = t.records [ record_index ];

	if ( one.owner >= 0 && t.owners [ one.owner ].kind != owner_kind::ARGUMENT )
		return mangle_owned ( t, state, one.ordinal, t.owners [ one.owner ], out );

	if ( one.template_index >= 0 && one.name >= 0 ) {

		stock::writer id;

		mangle_template_id ( t, one.template_index, one.name, t.types.arguments.data ( ) + one.arguments_first, one.arguments_count, id );
		mangle_piece ( state, id.get ( ), id.size ( ), out );

		return;

	}

	mangle_type_name ( t, state, one.name, one.scope, one.place, one.ordinal, one.is_lambda, out );

}

void code::mangle_template_id ( translation& t, int32_t template_index, int32_t name, const template_argument* arguments, int32_t count, stock::writer& out ) {

	mangle_state fresh;
	stock::list < template_argument > given;

	given.add ( arguments, count );
	out.add ( "?$" );

	if ( stock::equal ( names_letters ( t.names, name ), DECLARATIONS_CONSTRUCTOR ) )
		out.add ( "?0" );
	else if ( !mangle_operator ( t, fresh, name, out ) )
		mangle_piece ( fresh, names_letters ( t.names, name ), names_size ( t.names, name ), out );

	for ( int32_t i = 0; i < given.count ( ); i++ )
		mangle_argument ( t, fresh, given [ i ], mangle_typed_value ( t, template_index, i ), out );

}

code::spelled_type code::mangle_typed_value ( translation& t, int32_t template_index, int32_t index ) {

	const template_parameter& one = t.templates [ template_index ].parameters [ index ];

	if ( one.is_type || one.is_template || !closures_has_auto ( t, one.value_type ) )
		return spelled_type::NEVER;

	return types_is_reference ( t.types, one.value_type ) ? spelled_type::PARTS : spelled_type::ALWAYS;

}

void code::mangle_argument ( translation& t, mangle_state& state, const template_argument& argument, spelled_type typed, stock::writer& out ) {

	if ( argument.kind == argument_kind::TYPE ) {

		const type_entry one = types_at ( t.types, argument.type );

		if ( one.kind == type_kind::ARRAY ) {

			out.add ( "$$B" );
			mangle_array ( t, state, argument.type, out );

			return;

		}

		if ( one.kind == type_kind::FUNCTION ) {

			out.add ( "$$A6" );
			mangle_function_type ( t, state, argument.type, nullptr, out );

			return;

		}

		if ( one.qualifiers != 0 && one.kind != type_kind::POINTER ) {

			out.add ( "$$C" );
			mangle_qualifiers ( one.qualifiers, out );

		}

		mangle_type ( t, state, argument.type, out );

		return;

	}

	if ( argument.kind == argument_kind::OBJECT ) {

		fixed_names_argument ( t, state, static_cast < int32_t > ( argument.value ), typed, out );

		return;

	}

	if ( argument.kind == argument_kind::VALUE || argument.kind == argument_kind::VALUE_PARAM ) {

		if ( typed != spelled_type::NEVER ) {

			out.add ( "$M" );
			mangle_type ( t, state, argument.type, out );

		} else {

			out.letter ( '$' );

		}

		if ( types_kind ( t.types, argument.type ) == type_kind::MEMBER && member_pointers_shape ( t, argument.type ) == member_shape::SHARED ) {

			bool null = argument.value == member_pointers_null ( t, argument.type ).number;

			out.letter ( null ? '0' : 'F' );
			mangle_number ( null ? 0 : member_pointers_adjust ( t, argument.value ), out );

			if ( !null )
				mangle_number ( member_pointers_table ( t, argument.value ), out );

			return;

		}

		out.letter ( '0' );
		mangle_number ( argument.value, out );

		return;

	}

	if ( argument.kind == argument_kind::PACK ) {

		stock::list < template_argument > inner;

		inner.add ( t.types.arguments.data ( ) + argument.first, argument.count );

		if ( inner.empty ( ) )
			out.add ( "$S" );

		for ( const template_argument& one : inner )
			mangle_argument ( t, state, one, typed, out );

		return;

	}

	int32_t chosen = static_cast < int32_t > ( argument.value );

	out.add ( "$$Y" );

	if ( chosen >= 0 && chosen < t.templates.count ( ) && t.templates [ chosen ].name >= 0 ) {

		mangle_piece ( state, names_letters ( t.names, t.templates [ chosen ].name ), names_size ( t.names, t.templates [ chosen ].name ), out );
		mangle_scope ( t, state, scopes_template_home ( t, chosen ), out );

	} else {

		out.letter ( '@' );

	}

}

void code::mangle_qualifiers ( uint8_t qualifiers, stock::writer& out ) {

	bool is_const = ( qualifiers & TYPES_CONST ) != 0;
	bool is_volatile = ( qualifiers & TYPES_VOLATILE ) != 0;

	out.letter ( is_const && is_volatile ? 'D' : is_volatile ? 'C' : is_const ? 'B' : 'A' );

}

void code::mangle_pointer ( uint8_t qualifiers, stock::writer& out ) {

	bool is_const = ( qualifiers & TYPES_CONST ) != 0;
	bool is_volatile = ( qualifiers & TYPES_VOLATILE ) != 0;

	out.letter ( is_const && is_volatile ? 'S' : is_volatile ? 'R' : is_const ? 'Q' : 'P' );

}

int32_t code::mangle_element ( const translation& t, int32_t type ) {

	int32_t element = type;

	while ( types_kind ( t.types, element ) == type_kind::ARRAY )
		element = types_at ( t.types, element ).base;

	return element;

}

void code::mangle_array ( translation& t, mangle_state& state, int32_t type, stock::writer& out ) {

	stock::list < int64_t > lengths;
	const type_entry element = types_at ( t.types, mangle_element ( t, type ) );

	for ( int32_t walk = type; types_kind ( t.types, walk ) == type_kind::ARRAY; walk = types_at ( t.types, walk ).base )
		lengths.push ( types_at ( t.types, walk ).length );

	out.letter ( 'Y' );
	mangle_number ( lengths.count ( ), out );

	for ( int64_t length : lengths )
		mangle_number ( length == TYPES_LENGTH_OPEN ? 0 : length, out );

	if ( element.qualifiers != 0 && element.kind != type_kind::POINTER && element.kind != type_kind::MEMBER ) {

		out.add ( "$$C" );
		mangle_qualifiers ( element.qualifiers, out );

	}

	mangle_type ( t, state, mangle_element ( t, type ), out );

}

void code::mangle_pointee ( translation& t, mangle_state& state, int32_t type, stock::writer& out, bool wide ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::FUNCTION ) {

		out.letter ( '6' );
		mangle_function_type ( t, state, type, nullptr, out );

		return;

	}

	if ( wide )
		out.letter ( 'E' );

	mangle_qualifiers ( one.qualifiers, out );

	if ( one.kind == type_kind::ARRAY ) {

		mangle_array ( t, state, type, out );

		return;

	}

	mangle_type ( t, state, type, out );

}

void code::mangle_vector ( translation& t, mangle_state& state, const type_entry& shape, stock::writer& out ) {

	type_kind lane = types_kind ( t.types, shape.base );
	stock::writer named;

	if ( lane == type_kind::FLOAT || lane == type_kind::DOUBLE || lane == type_kind::LLONG ) {

		named.add ( lane == type_kind::FLOAT ? "__m128" : lane == type_kind::DOUBLE ? "__m128d" : "__m128i" );

	} else {

		mangle_state inner;

		named.add ( "?$__vector@" );
		mangle_type ( t, inner, shape.base, named );
		named.add ( "$0" );
		mangle_number ( shape.length, named );

	}

	out.letter ( lane == type_kind::DOUBLE ? 'U' : 'T' );
	mangle_piece ( state, named.get ( ), named.size ( ), out );

	if ( named.get ( ) [ 0 ] == '?' )
		mangle_piece ( state, "__clang", 7, out );

	out.letter ( '@' );

}

void code::mangle_type ( translation& t, mangle_state& state, int32_t type, stock::writer& out ) {

	const type_entry one = types_at ( t.types, type );

	switch ( one.kind ) {

		case type_kind::VOID: out.letter ( 'X' ); return;
		case type_kind::BOOL: out.add ( "_N" ); return;
		case type_kind::CHAR: out.letter ( 'D' ); return;
		case type_kind::SCHAR: out.letter ( 'C' ); return;
		case type_kind::UCHAR: out.letter ( 'E' ); return;
		case type_kind::WCHAR: out.add ( "_W" ); return;
		case type_kind::CHAR8: out.add ( "_Q" ); return;
		case type_kind::CHAR16: out.add ( "_S" ); return;
		case type_kind::CHAR32: out.add ( "_U" ); return;
		case type_kind::SHORT: out.letter ( 'F' ); return;
		case type_kind::USHORT: out.letter ( 'G' ); return;
		case type_kind::INT: out.letter ( 'H' ); return;
		case type_kind::UINT: out.letter ( 'I' ); return;
		case type_kind::LONG: out.letter ( 'J' ); return;
		case type_kind::ULONG: out.letter ( 'K' ); return;
		case type_kind::LLONG: out.add ( "_J" ); return;
		case type_kind::ULLONG: out.add ( "_K" ); return;
		case type_kind::INT128: out.add ( "_L" ); return;
		case type_kind::UINT128: out.add ( "_M" ); return;
		case type_kind::FLOAT: out.letter ( 'M' ); return;
		case type_kind::DOUBLE: out.letter ( 'N' ); return;
		case type_kind::LDOUBLE: out.letter ( 'O' ); return;
		case type_kind::NULLPTR: out.add ( "$$T" ); return;

		case type_kind::POINTER:

			mangle_pointer ( one.qualifiers, out );
			mangle_pointee ( t, state, one.base, out, one.length == 0 );

			return;

		case type_kind::MEMBER: {

			const type_entry pointee = types_at ( t.types, one.base );
			int32_t members = t.records [ types_at ( t.types, one.entity ).entity ].members;

			mangle_pointer ( one.qualifiers, out );

			if ( pointee.kind == type_kind::FUNCTION ) {

				out.letter ( '8' );
				mangle_scope ( t, state, members, out );
				mangle_object ( pointee.qualifiers, out );
				mangle_function_type ( t, state, one.base, nullptr, out );

				return;

			}

			out.letter ( 'E' );
			out.letter ( static_cast < char > ( 'Q' + ( pointee.qualifiers & TYPES_CONST ? 1 : 0 ) + ( pointee.qualifiers & TYPES_VOLATILE ? 2 : 0 ) ) );
			mangle_scope ( t, state, members, out );
			mangle_type ( t, state, one.base, out );

			return;

		}

		case type_kind::REFERENCE:

			out.letter ( 'A' );
			mangle_pointee ( t, state, one.base, out );

			return;

		case type_kind::RVALUE:

			out.add ( "$$Q" );
			mangle_pointee ( t, state, one.base, out );

			return;

		case type_kind::RECORD: {

			const record& holder = t.records [ one.entity ];
			int32_t scope = holder.scope;

			if ( holder.vector_part != 0 ) {

				mangle_vector ( t, state, broad_vectors_shape ( t, holder.type ), out );

				return;

			}

			if ( holder.complex_part != 0 ) {

				mangle_state inner;
				stock::writer named;

				named.add ( "?$_Complex@" );
				mangle_type ( t, inner, holder.complex_part, named );
				out.letter ( 'U' );
				mangle_piece ( state, named.get ( ), named.size ( ), out );
				mangle_piece ( state, "__clang", 7, out );
				out.letter ( '@' );

				return;

			}

			out.letter ( holder.is_union ? 'T' : holder.is_class || holder.is_lambda ? 'V' : 'U' );
			mangle_record_name ( t, state, one.entity, out );
			mangle_scope ( t, state, scope, out, t.records [ one.entity ].place );

			return;

		}

		case type_kind::ENUM: {

			const enumeration& holder = t.enums [ one.entity ];
			int32_t scope = holder.scope;

			out.add ( "W4" );

			int32_t place = holder.place;

			mangle_type_name ( t, state, holder.name, scope, place, holder.ordinal, false, out );

			mangle_scope ( t, state, scope, out, place );

			return;

		}

		case type_kind::FUNCTION:

			out.letter ( '6' );
			mangle_function_type ( t, state, type, nullptr, out );

			return;

		case type_kind::SIZED: {

			stock::writer named;

			named.add ( types_is_signed ( t.types, type ) ? "?$_BitInt@$0" : "?$_UBitInt@$0" );
			mangle_number ( one.length, named );
			out.letter ( 'U' );
			mangle_piece ( state, named.get ( ), named.size ( ), out );
			mangle_piece ( state, "__clang", 7, out );
			out.letter ( '@' );

			return;

		}

		case type_kind::VECTOR:

			mangle_vector ( t, state, one, out );

			return;

		case type_kind::ARRAY:

			out.letter ( 'Q' );
			mangle_pointee ( t, state, one.base, out );

			return;

		default:

			out.letter ( 'X' );

			return;

	}

}

void code::mangle_function_type ( translation& t, mangle_state& state, int32_t function_type, const function* written, stock::writer& out ) {

	const type_entry type = types_at ( t.types, function_type );
	bool structor = written != nullptr && written->made == function_made::WRITTEN && ( written->flags & ( FUNCTION_CONSTRUCTOR | FUNCTION_DESTRUCTOR ) ) != 0;
	stock::list < int32_t > parameters;

	if ( written != nullptr )
		parameters = written->spelled_types;

	if ( parameters.empty ( ) )
		parameters.add ( t.types.lists.data ( ) + type.first, type.count );

	out.letter ( ( type.qualifiers & TYPES_VECTOR_CALL ) ? 'Q' : 'A' );

	if ( structor )
		out.letter ( '@' );
	else
		mangle_result ( t, state, written != nullptr && written->spelled_result != 0 ? written->spelled_result : type.base, out );

	if ( parameters.empty ( ) && !type.variadic ) {

		out.letter ( 'X' );

	} else {

		if ( written != nullptr && ( written->flags & FUNCTION_SELF ) )
			out.add ( "_V" );

		for ( int32_t parameter : parameters )
			mangle_parameter ( t, state, parameter, out );

		out.letter ( type.variadic ? 'Z' : '@' );

	}

	out.add ( ( type.qualifiers & TYPES_NOEXCEPT ) ? "_E" : "Z" );

}

void code::mangle_parameter ( translation& t, mangle_state& state, int32_t type, stock::writer& out ) {

	for ( int32_t i = 0; i < state.types.count ( ); i++ ) {

		if ( state.types [ i ] == type ) {

			out.letter ( static_cast < char > ( '0' + i ) );

			return;

		}

	}

	stock::writer encoded;

	mangle_type ( t, state, type, encoded );

	if ( encoded.size ( ) > 1 && state.types.count ( ) < MANGLE_MOST_BACK )
		state.types.push ( type );

	out.add ( encoded.get ( ), encoded.size ( ) );

}

void code::mangle_result ( translation& t, mangle_state& state, int32_t type, stock::writer& out ) {

	const type_entry one = types_at ( t.types, type );
	int32_t word = type;

	while ( types_at ( t.types, word ).kind == type_kind::POINTER || types_at ( t.types, word ).kind == type_kind::REFERENCE || types_at ( t.types, word ).kind == type_kind::RVALUE )
		word = types_at ( t.types, word ).base;

	if ( types_at ( t.types, word ).kind == type_kind::AUTO ) {

		const char* spelled = types_at ( t.types, word ).entity == TYPES_AUTO_EXACT ? "<decltype-auto>" : "<auto>";

		out.letter ( '?' );
		mangle_qualifiers ( one.qualifiers, out );
		out.letter ( '?' );
		mangle_piece ( state, spelled, stock::length ( spelled ), out );
		out.letter ( '@' );

		return;

	}

	if ( one.kind == type_kind::RECORD || one.kind == type_kind::ENUM || one.kind == type_kind::VECTOR || ( one.qualifiers != 0 && one.kind != type_kind::POINTER ) ) {

		out.letter ( '?' );
		mangle_qualifiers ( one.qualifiers, out );

	}

	mangle_type ( t, state, type, out );

}

void code::mangle_access ( uint8_t access, bool is_static, bool is_virtual, stock::writer& out ) {

	if ( is_static )
		out.letter ( access == ENTITIES_PRIVATE ? 'C' : access == ENTITIES_PROTECTED ? 'K' : 'S' );
	else if ( is_virtual )
		out.letter ( access == ENTITIES_PRIVATE ? 'E' : access == ENTITIES_PROTECTED ? 'M' : 'U' );
	else
		out.letter ( access == ENTITIES_PRIVATE ? 'A' : access == ENTITIES_PROTECTED ? 'I' : 'Q' );

}

bool code::mangle_starts_program ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];
	const char* starts [ 6 ] = { "main", "wmain", "WinMain", "wWinMain", "DllMain", "DllEntryPoint" };

	if ( one.record >= 0 || one.scope != ENTITIES_GLOBAL_SCOPE || one.name < 0 )
		return false;

	for ( const char* name : starts )
		if ( stock::equal ( names_letters ( t.names, one.name ), name ) )
			return true;

	return false;

}

bool code::mangle_plain ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	if ( one.record >= 0 || one.made != function_made::WRITTEN )
		return false;

	return ( one.flags & FUNCTION_EXTERN_C ) != 0 || mangle_starts_program ( t, function_index );

}

void code::mangle_function_name ( translation& t, mangle_state& state, int32_t function_index, stock::writer& out ) {

	const function one = t.functions [ function_index ];
	int32_t scope = one.record >= 0 ? t.records [ one.record ].members : one.scope;

	if ( one.made == function_made::DELETING ) {

		out.add ( "?_E" );

	} else if ( ( one.flags & FUNCTION_CONSTRUCTOR ) && one.template_index < 0 ) {

		out.add ( "?0" );

	} else if ( one.flags & FUNCTION_DESTRUCTOR ) {

		out.add ( "?1" );

	} else if ( one.template_index >= 0 && one.template_index < t.templates.count ( ) && t.templates [ one.template_index ].is_function && one.name >= 0 ) {

		mangle_template_id ( t, one.template_index, one.name, t.types.arguments.data ( ) + one.arguments_first, one.arguments_count, out );
		out.letter ( '@' );

	} else if ( !mangle_operator ( t, state, one.name, out ) ) {

		if ( one.name >= 0 )
			mangle_piece ( state, names_letters ( t.names, one.name ), names_size ( t.names, one.name ), out );
		else
			mangle_piece ( state, "<unnamed>", 9, out );

	}

	mangle_scope ( t, state, scope, out );

}

void code::mangle_function ( translation& t, int32_t function_index, stock::writer& out ) {

	mangle_state state;

	mangle_function_in ( t, state, function_index, out );

}

void code::mangle_function_in ( translation& t, mangle_state& state, int32_t function_index, stock::writer& out ) {

	const function one = t.functions [ function_index ];

	out.letter ( '?' );
	mangle_function_name ( t, state, function_index, out );

	if ( one.record >= 0 ) {

		bool is_static = ( one.flags & FUNCTION_STATIC ) != 0;

		mangle_access ( one.access, is_static, ( one.flags & FUNCTION_VIRTUAL ) != 0 || one.made == function_made::DELETING, out );

		if ( !is_static )
			mangle_object ( scopes_object_qualifiers ( one.flags ), out );

	} else {

		out.letter ( 'Y' );

	}

	mangle_function_type ( t, state, one.type, &one, out );

}

void code::mangle_object ( uint8_t qualifiers, stock::writer& out ) {

	out.letter ( 'E' );

	if ( qualifiers & ( TYPES_ON_LVALUE | TYPES_ON_TEMPORARY ) )
		out.letter ( ( qualifiers & TYPES_ON_LVALUE ) ? 'G' : 'H' );

	mangle_qualifiers ( qualifiers, out );

}

void code::mangle_thunk ( translation& t, int32_t function_index, int32_t type, int64_t adjust, const hidden_reach& hidden, stock::writer& out ) {

	function one = t.functions [ function_index ];
	mangle_state state;

	if ( one.type != type )
		one.spelled_result = 0;

	one.type = type;
	out.letter ( '?' );
	mangle_function_name ( t, state, function_index, out );
	if ( hidden.before != 0 ) {

		out.add ( hidden.entry > 0 ? "$R" : "$" ).letter ( one.access == ENTITIES_PRIVATE ? '0' : one.access == ENTITIES_PROTECTED ? '2' : '4' );

		if ( hidden.entry > 0 ) {

			mangle_number ( hidden.pointer, out );
			mangle_number ( hidden.entry, out );

		}

		mangle_number ( static_cast < uint32_t > ( -hidden.before ), out );
		mangle_number ( static_cast < uint32_t > ( hidden.entry > 0 ? -adjust : adjust ), out );

	} else if ( adjust == 0 ) {

		out.letter ( 'Q' );

	} else {

		out.letter ( one.access == ENTITIES_PRIVATE ? 'G' : one.access == ENTITIES_PROTECTED ? 'O' : 'W' );
		mangle_number ( adjust, out );

	}

	mangle_object ( scopes_object_qualifiers ( one.flags ), out );
	mangle_function_type ( t, state, one.type, &one, out );

}

void code::mangle_variable_type ( translation& t, mangle_state& state, int32_t type, stock::writer& out ) {

	const type_entry one = types_at ( t.types, type );

	if ( one.kind == type_kind::POINTER || one.kind == type_kind::REFERENCE || one.kind == type_kind::RVALUE ) {

		mangle_type ( t, state, type, out );

		if ( !types_is_short_pointer ( t.types, type ) )
			out.letter ( 'E' );

		mangle_qualifiers ( types_at ( t.types, mangle_element ( t, one.base ) ).qualifiers, out );

		return;

	}

	if ( one.kind == type_kind::ARRAY ) {

		uint8_t qualifiers = types_at ( t.types, mangle_element ( t, type ) ).qualifiers;
		bool nested = types_kind ( t.types, one.base ) == type_kind::ARRAY;

		mangle_pointer ( qualifiers, out );
		mangle_qualifiers ( nested ? 0 : qualifiers, out );

		if ( nested )
			mangle_array ( t, state, one.base, out );
		else
			mangle_type ( t, state, one.base, out );

		mangle_qualifiers ( nested ? 0 : qualifiers, out );

		return;

	}

	mangle_type ( t, state, type, out );
	mangle_qualifiers ( one.qualifiers, out );

}

void code::mangle_variable ( translation& t, int32_t name, int32_t scope, int32_t type, bool member, uint8_t access, stock::writer& out ) {

	mangle_state state;

	mangle_variable_in ( t, state, name, scope, type, member, access, out );

}

void code::mangle_variable_in ( translation& t, mangle_state& state, int32_t name, int32_t scope, int32_t type, bool member, uint8_t access, stock::writer& out ) {

	out.letter ( '?' );
	mangle_piece ( state, names_letters ( t.names, name ), names_size ( t.names, name ), out );
	mangle_scope ( t, state, scope, out );

	if ( member )
		out.letter ( access == ENTITIES_PRIVATE ? '0' : access == ENTITIES_PROTECTED ? '1' : '2' );
	else
		out.letter ( '3' );

	mangle_variable_type ( t, state, type, out );

}

void code::mangle_kept ( translation& t, int32_t variable_index, stock::writer& out ) {

	const variable one = t.variables [ variable_index ];
	mangle_state state;

	out.letter ( '?' );
	mangle_piece ( state, names_letters ( t.names, one.name ), names_size ( t.names, one.name ), out );
	mangle_scope ( t, state, one.scope, out, one.place );
	out.letter ( '4' );
	mangle_variable_type ( t, state, one.type, out );

}

void code::mangle_kept_guard ( translation& t, int32_t variable_index, int32_t number, stock::writer& out ) {

	const variable one = t.variables [ variable_index ];
	mangle_state state;

	out.add ( "?$TSS" ).number ( number ).letter ( '@' );
	mangle_scope ( t, state, one.scope, out, one.place );
	out.add ( "4HA" );

}

void code::mangle_variable_template ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t type, stock::writer& out ) {

	mangle_state state;
	stock::writer id;

	mangle_template_id ( t, template_index, t.templates [ template_index ].name, arguments, count, id );
	out.letter ( '?' );
	mangle_piece ( state, id.get ( ), id.size ( ), out );
	mangle_scope ( t, state, t.templates [ template_index ].scope, out );
	out.letter ( t.templates [ template_index ].record >= 0 ? '2' : '3' );
	mangle_variable_type ( t, state, type, out );

}

void code::mangle_paths ( translation& t, int32_t record_index, bool vbtables, stock::list < mangle_path >& out ) {

	const record holder = t.records [ record_index ];
	stock::list < int32_t > seen;

	out.clear ( );

	if ( vbtables ? holder.vbptr != ENTITIES_NO_VFPTR && holder.vbptr_base < 0 : holder.vfptr != ENTITIES_NO_VFPTR && holder.primary < 0 ) {

		mangle_path& own = out.emplace ( );

		own.at = vbtables ? holder.vbptr : holder.vfptr;
		own.next = record_index;

	}

	for ( int32_t b = 0; b < holder.bases.count ( ); b++ ) {

		int32_t base = holder.bases [ b ];
		bool is_virtual = holder.base_virtual [ b ] != 0;

		if ( is_virtual && seen.has ( base ) )
			continue;

		stock::list < mangle_path > inner;

		mangle_paths ( t, base, vbtables, inner );

		for ( const mangle_path& one : inner ) {

			if ( one.vbase >= 0 && seen.has ( one.vbase ) )
				continue;

			mangle_path made = one;

			made.next = made.path.empty ( ) || made.path.back ( ) != base ? base : -1;

			if ( is_virtual )
				made.vbase = base;
			else if ( made.vbase < 0 )
				made.offset += holder.base_offsets [ b ];

			out.push ( made );

		}

		if ( is_virtual )
			seen.push ( base );

		for ( int32_t one : t.records [ base ].vbases )
			if ( !seen.has ( one ) )
				seen.push ( one );

	}

	while ( mangle_rebucket ( out ) ) {

	}

}

bool code::mangle_rebucket ( stock::list < mangle_path >& paths ) {

	bool changed = false;
	stock::list < uint8_t > extend;

	extend.fill ( paths.count ( ), 0 );

	for ( int32_t i = 0; i < paths.count ( ); i++ ) {

		for ( int32_t j = 0; j < paths.count ( ); j++ ) {

			if ( i == j || paths [ i ].path.count ( ) != paths [ j ].path.count ( ) )
				continue;

			bool same = true;

			for ( int32_t k = 0; k < paths [ i ].path.count ( ) && same; k++ )
				same = paths [ i ].path [ k ] == paths [ j ].path [ k ];

			if ( same )
				extend [ i ] = 1;

		}

	}

	for ( int32_t i = 0; i < paths.count ( ); i++ ) {

		if ( !extend [ i ] || paths [ i ].next < 0 )
			continue;

		paths [ i ].path.push ( paths [ i ].next );
		paths [ i ].next = -1;
		changed = true;

	}

	return changed;

}

void code::mangle_path_at ( translation& t, int32_t record_index, bool vbtables, int64_t location, stock::list < int32_t >& path ) {

	stock::list < mangle_path > paths;

	path.clear ( );
	mangle_paths ( t, record_index, vbtables, paths );

	for ( const mangle_path& one : paths ) {

		int64_t full = one.offset + one.at + ( one.vbase >= 0 ? t.records [ record_index ].vbase_offsets [ t.records [ record_index ].vbases.find ( one.vbase ) ] : 0 );

		if ( full == location ) {

			path = one.path;

			return;

		}

	}

}

void code::mangle_table ( translation& t, int32_t record_index, int64_t location, const char* prefix, char kind, stock::writer& out ) {

	mangle_state state;
	stock::list < int32_t > path;

	mangle_path_at ( t, record_index, kind == '7', location, path );
	out.add ( prefix );
	mangle_record_name ( t, state, record_index, out );
	mangle_scope ( t, state, t.records [ record_index ].scope, out, t.records [ record_index ].place );
	out.letter ( kind );
	out.letter ( 'B' );

	for ( int32_t one : path ) {

		mangle_record_name ( t, state, one, out );
		mangle_scope ( t, state, t.records [ one ].scope, out, t.records [ one ].place );

	}

	out.letter ( '@' );

}

void code::mangle_class ( translation& t, int32_t record_index, stock::writer& out ) {

	mangle_state state;

	mangle_record_name ( t, state, record_index, out );
	mangle_scope ( t, state, t.records [ record_index ].scope, out, t.records [ record_index ].place );

}

void code::mangle_descriptor_name ( translation& t, int32_t type, stock::writer& out ) {

	mangle_state state;
	int32_t plain = types_unqualified ( t.types, type );
	const type_entry one = types_at ( t.types, plain );

	if ( ( one.kind == type_kind::RECORD && !broad_vectors_as_value ( t, plain ) ) || one.kind == type_kind::ENUM )
		out.add ( "?A" );

	mangle_type ( t, state, plain, out );

}