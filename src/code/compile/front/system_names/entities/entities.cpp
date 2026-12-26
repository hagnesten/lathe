#include "code/compile/front/system_names/entities/entities.h"
#include "code/compile/front/attached/attached.h"
#include "code/compile/front/declarations/special/special.h"
#include "code/compile/front/deduction/deduction.h"
#include "code/compile/front/imports/imports.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/suffixes/suffixes.h"
#include "code/compile/front/system_names/shapes/shapes.h"
#include "code/compile/front/types/types.h"

bool code::entity_tag_before ( const char* one, const char* other ) {

	int32_t at = 0;

	while ( one [ at ] != 0 && one [ at ] == other [ at ] )
		at++;

	return static_cast < uint8_t > ( one [ at ] ) < static_cast < uint8_t > ( other [ at ] );

}

void code::entity_tags ( const translation& t, name_tree& tree, int32_t node, int32_t tags, const stock::list < int32_t >& more ) {

	stock::list < int32_t > sorted = more;

	if ( tags >= 0 )
		sorted.add ( t.tag_lists [ tags ].data ( ), t.tag_lists [ tags ].count ( ) );

	tree.tags.add ( sorted.data ( ), sorted.count ( ) );

	while ( !sorted.empty ( ) ) {

		int32_t first = 0;

		for ( int32_t i = 1; i < sorted.count ( ); i++ )
			if ( entity_tag_before ( names_letters ( t.names, sorted [ i ] ), names_letters ( t.names, sorted [ first ] ) ) )
				first = i;

		int32_t name = sorted [ first ];

		name_letters ( tree, node, "B" );
		name_source ( tree, node, names_letters ( t.names, name ) );

		while ( sorted.find ( name ) >= 0 )
			sorted.remove ( sorted.find ( name ) );

	}

}

stock::list < int32_t > code::entity_type_tags ( translation& t, const name_tree& named, int32_t type ) {

	name_tree tree;
	stock::list < int32_t > missing;

	shape_type ( t, tree, type );

	for ( int32_t tag : tree.tags )
		if ( named.tags.find ( tag ) < 0 )
			missing.push ( tag );

	return missing;

}

stock::list < int32_t > code::entity_function_tags ( translation& t, int32_t function_index, structor_form form ) {

	name_tree tree;
	int32_t result = types_at ( t.types, t.functions [ function_index ].type ).base;

	if ( t.tag_lists.empty ( ) || t.tagging.has ( function_index ) || ( t.functions [ function_index ].flags & ( FUNCTION_CONSTRUCTOR | FUNCTION_DESTRUCTOR | FUNCTION_CONVERSION ) ) != 0 )
		return { };

	tree.bare_function = function_index;
	t.tagging.push ( function_index );
	entity_function ( t, tree, function_index, form );

	stock::list < int32_t > made = entity_type_tags ( t, tree, result );

	t.tagging.cut ( t.tagging.count ( ) - 1 );

	return made;

}

stock::list < int32_t > code::entity_variable_tags ( translation& t, int32_t variable_index ) {

	name_tree tree;

	if ( t.tag_lists.empty ( ) )
		return { };

	tree.bare_variable = variable_index;
	entity_variable ( t, tree, variable_index );

	return entity_type_tags ( t, tree, t.variables [ variable_index ].type );

}

void code::entity_inside ( translation& t, name_tree& tree, int32_t node, int32_t scope ) {

	int32_t walk = scope;

	while ( t.scopes [ walk ].kind == scope_kind::BINDINGS || t.scopes [ walk ].kind == scope_kind::ENUM || t.scopes [ walk ].kind == scope_kind::BLOCK )
		walk = t.scopes [ walk ].parent;

	if ( t.scopes [ walk ].kind == scope_kind::PARAMETERS ) {

		int32_t holder = entity_function ( t, tree, t.scopes [ walk ].entity, structor_form::WHOLE );

		tree.nodes [ node ].holder = holder;

		return;

	}

	int32_t outer = entity_scope ( t, tree, walk );

	if ( outer >= 0 )
		name_prefix ( tree, node, outer );

}

void code::entity_module ( const translation& t, name_tree& tree, int32_t node, int32_t scope, int32_t place ) {

	int32_t home = t.scopes [ scope ].kind == scope_kind::NAMESPACE ? attached_module ( t, place ) : -1;

	if ( home < 0 )
		return;

	stock::text name = imports_primary ( t.source.modules [ home ].name );
	int32_t outer = -1;

	for ( int32_t first = 0; first < name.size ( ); ) {

		int32_t end = first;

		while ( end < name.size ( ) && name [ end ] != '.' )
			end++;

		int32_t part = name_add ( tree, true );

		if ( outer >= 0 )
			name_child ( tree, part, outer );

		name_letters ( tree, part, "W" );
		name_source ( tree, part, name.part ( first, end - first ).get ( ) );
		outer = part;
		first = end + 1;

	}

	name_child ( tree, node, outer );

}

int32_t code::entity_scope ( translation& t, name_tree& tree, int32_t scope ) {

	const code::scope one = t.scopes [ scope ];

	if ( one.kind == scope_kind::RECORD )
		return entity_record ( t, tree, one.entity );

	if ( scope == ENTITIES_GLOBAL_SCOPE )
		return -1;

	int32_t before = stock::lookup_find ( tree.scopes, static_cast < uint64_t > ( scope ) );

	if ( before >= 0 )
		return before;

	const char* letters = names_letters ( t.names, one.name );
	int32_t node = name_add ( tree, true );

	if ( one.tags >= 0 )
		tree.tags.add ( t.tag_lists [ one.tags ].data ( ), t.tag_lists [ one.tags ].count ( ) );

	stock::lookup_set ( tree.scopes, static_cast < uint64_t > ( scope ), node );

	if ( one.parent == ENTITIES_GLOBAL_SCOPE && stock::equal ( letters, "std" ) ) {

		tree.nodes [ node ].kept = false;
		tree.nodes [ node ].standard = true;
		name_letters ( tree, node, "St" );

		return node;

	}

	entity_inside ( t, tree, node, one.parent );
	name_source ( tree, node, one.name < 0 ? "_GLOBAL__N_1" : letters );

	return node;

}

int32_t code::entity_record ( translation& t, name_tree& tree, int32_t record_index ) {

	const record one = t.records [ record_index ];
	int32_t before = stock::lookup_find ( tree.types, static_cast < uint64_t > ( one.type ) );

	if ( before >= 0 )
		return before;

	int32_t node = name_add ( tree, true );

	stock::lookup_set ( tree.types, static_cast < uint64_t > ( one.type ), node );

	if ( one.template_index >= 0 && one.name >= 0 )
		entity_instance ( t, tree, node, one.template_index, t.types.arguments.data ( ) + one.arguments_first, one.arguments_count );
	else if ( one.is_lambda )
		entity_lambda ( t, tree, node, record_index );
	else if ( t.module.processor == os::processor_kind::ARM64 && one.scope == ENTITIES_GLOBAL_SCOPE && names_is ( t.names, one.name, "__va_list" ) )
		name_letters ( tree, node, "St9__va_list" );
	else
		entity_type ( t, tree, node, one.scope, rank_of ( t, one.scope, one.name, one.place, record_index ), one.tags );

	return node;

}

int32_t code::entity_owner ( translation& t, name_tree& tree, const lambda_owner& owner, int32_t scope ) {

	int32_t node = name_add ( tree, true );

	if ( owner.instance > 0 ) {

		const type_entry made = types_at ( t.types, owner.instance );

		entity_instance ( t, tree, node, made.entity, t.types.arguments.data ( ) + made.first, made.count );

		return node;

	}

	entity_inside ( t, tree, node, scope );
	name_source ( tree, node, names_letters ( t.names, owner.name ) );

	return node;

}

void code::entity_lambda ( translation& t, name_tree& tree, int32_t node, int32_t record_index ) {

	int32_t rank = rank_lambda ( t, record_index );
	stock::writer number;

	if ( t.records [ record_index ].owner >= 0 ) {

		name_prefix ( tree, node, entity_owner ( t, tree, t.owners [ t.records [ record_index ].owner ], t.records [ record_index ].scope ) );
		name_letters ( tree, node, "M" );

	} else {

		entity_inside ( t, tree, node, t.records [ record_index ].scope );

	}

	name_letters ( tree, node, "Ul" );
	shape_parameters ( t, tree, node, rank_lambda_type ( t, record_index ), -1 );
	number.letter ( 'E' );

	if ( rank > 0 )
		number.number ( rank - 1 );

	name_letters ( tree, node, number.letter ( '_' ) );

}

void code::entity_type ( translation& t, name_tree& tree, int32_t node, int32_t scope, const ranked& one, int32_t tags ) {

	int32_t rank = one.function >= 0 || one.name < 0 ? rank_type ( t, one ) : 0;

	entity_inside ( t, tree, node, scope );
	entity_module ( t, tree, node, scope, one.place );

	if ( one.name >= 0 ) {

		name_source ( tree, node, names_letters ( t.names, one.name ) );
		entity_tags ( t, tree, node, tags, { } );
		tree.nodes [ node ].tail = rank_tail ( rank );

		return;

	}

	stock::writer number;

	number.add ( "Ut" );

	if ( rank > 0 )
		number.number ( rank - 1 );

	name_letters ( tree, node, number.letter ( '_' ) );

}

void code::entity_enum ( translation& t, name_tree& tree, int32_t node, int32_t enum_index ) {

	const enumeration one = t.enums [ enum_index ];

	entity_type ( t, tree, node, one.scope, rank_of ( t, one.scope, one.name, one.place, enum_index ), one.tags );

}

int32_t code::entity_template ( translation& t, name_tree& tree, int32_t template_index ) {

	const template_entry& one = t.templates [ template_index ];
	int32_t parameter = one.parameter;
	int32_t name = one.name;
	int32_t tags = one.tags;
	int32_t place = one.place;
	int32_t node = name_add ( tree, true );

	if ( parameter >= 0 ) {

		name_letters ( tree, node, shape_parameter ( parameter ).get ( ) );

		return node;

	}

	entity_inside ( t, tree, node, scopes_template_home ( t, template_index ) );
	entity_module ( t, tree, node, scopes_template_home ( t, template_index ), place );
	name_source ( tree, node, names_letters ( t.names, name ) );
	entity_tags ( t, tree, node, tags, { } );

	return node;

}

void code::entity_instance ( translation& t, name_tree& tree, int32_t node, int32_t template_index, const template_argument* arguments, int32_t count ) {

	stock::list < template_argument > given;

	given.add ( arguments, count );
	name_template ( tree, node, entity_template ( t, tree, template_index ) );
	name_letters ( tree, node, "I" );
	shape_arguments ( t, tree, node, given.data ( ), count );
	name_letters ( tree, node, "E" );

}

bool code::entity_operator ( const translation& t, name_tree& tree, int32_t node, int32_t name, int32_t operands ) {

	const operator_code codes [ ENTITY_OPERATOR_CODES ] = {
		{ "operator new", "nw", "nw" }, { "operator new[]", "na", "na" }, { "operator delete", "dl", "dl" }, { "operator delete[]", "da", "da" }, { "operator=", "aS", "aS" },
		{ "operator>>", "rs", "rs" }, { "operator<<", "ls", "ls" }, { "operator!", "nt", "nt" }, { "operator==", "eq", "eq" }, { "operator!=", "ne", "ne" }, { "operator[]", "ix", "ix" },
		{ "operator->", "pt", "pt" }, { "operator*", "ml", "de" }, { "operator++", "pp", "pp" }, { "operator--", "mm", "mm" }, { "operator-", "mi", "ng" }, { "operator+", "pl", "ps" },
		{ "operator&", "an", "ad" }, { "operator->*", "pm", "pm" }, { "operator/", "dv", "dv" }, { "operator%", "rm", "rm" }, { "operator<", "lt", "lt" }, { "operator<=", "le", "le" },
		{ "operator>", "gt", "gt" }, { "operator>=", "ge", "ge" }, { "operator,", "cm", "cm" }, { "operator()", "cl", "cl" }, { "operator~", "co", "co" }, { "operator^", "eo", "eo" },
		{ "operator|", "or", "or" }, { "operator&&", "aa", "aa" }, { "operator||", "oo", "oo" }, { "operator*=", "mL", "mL" }, { "operator+=", "pL", "pL" }, { "operator-=", "mI", "mI" },
		{ "operator/=", "dV", "dV" }, { "operator%=", "rM", "rM" }, { "operator>>=", "rS", "rS" }, { "operator<<=", "lS", "lS" }, { "operator&=", "aN", "aN" }, { "operator|=", "oR", "oR" },
		{ "operator^=", "eO", "eO" }, { "operator<=>", "ss", "ss" }, { "operator co_await", "aw", "aw" }
	};
	stock::text spelled ( names_letters ( t.names, name ), names_size ( t.names, name ) );

	if ( spelled.starts ( SUFFIXES_OPERATOR ) ) {

		name_letters ( tree, node, "li" );
		name_source ( tree, node, spelled.get ( ) + stock::length ( SUFFIXES_OPERATOR ) );

		return true;

	}

	for ( const operator_code& one : codes ) {

		if ( spelled == one.name ) {

			name_letters ( tree, node, operands == 1 ? one.alone : one.code );

			return true;

		}

	}

	return false;

}

void code::entity_function_letters ( translation& t, name_tree& tree, int32_t node, int32_t function_index, structor_form form ) {

	const function one = t.functions [ function_index ];
	const type_entry type = types_at ( t.types, one.type );
	bool holds = one.record >= 0 && ( one.flags & ( FUNCTION_STATIC | FUNCTION_SELF ) ) == 0;
	const char* number = form == structor_form::WHOLE ? "1" : form == structor_form::PART ? "2" : "0";

	entity_inside ( t, tree, node, one.record >= 0 ? t.records [ one.record ].members : one.scope );

	if ( one.record < 0 && attached_function ( t, function_index ) >= 0 )
		entity_module ( t, tree, node, one.scope, one.template_index >= 0 ? t.templates [ one.template_index ].place : one.place );

	if ( one.flags & ( FUNCTION_CONSTRUCTOR | FUNCTION_DESTRUCTOR ) ) {

		name_letters ( tree, node, ( one.flags & FUNCTION_CONSTRUCTOR ) ? "C" : "D" );
		name_letters ( tree, node, number );

	} else if ( one.flags & FUNCTION_CONVERSION ) {

		name_letters ( tree, node, "cv" );
		name_child ( tree, node, shape_type ( t, tree, entity_converted ( t, function_index ) ) );

	} else if ( !entity_operator ( t, tree, node, one.name, type.count + ( holds ? 1 : 0 ) ) ) {

		name_source ( tree, node, names_letters ( t.names, one.name ) );

	}

	entity_tags ( t, tree, node, one.tags, tree.bare_function == function_index ? stock::list < int32_t > ( ) : entity_function_tags ( t, function_index, form ) );

}

int32_t code::entity_converted ( translation& t, int32_t function_index ) {

	int32_t template_index = t.functions [ function_index ].template_index;
	int32_t type = t.functions [ function_index ].type;
	int32_t pack = -1;

	if ( template_index >= 0 && t.templates [ template_index ].is_function )
		deduction_function_pattern ( t, template_index, nullptr, nullptr, type, pack );

	return types_at ( t.types, type ).base;

}

int32_t code::entity_function_name ( translation& t, name_tree& tree, int32_t function_index, structor_form form ) {

	const function one = t.functions [ function_index ];
	int32_t node = name_add ( tree, false );
	stock::writer object;

	if ( one.template_index >= 0 && t.templates [ one.template_index ].is_function ) {

		int32_t named = name_add ( tree, true );

		entity_function_letters ( t, tree, named, function_index, form );
		name_template ( tree, node, named );
		name_letters ( tree, node, "I" );
		entity_arguments ( t, tree, node, function_index );
		name_letters ( tree, node, "E" );

	} else {

		entity_function_letters ( t, tree, node, function_index, form );

	}

	if ( one.flags & FUNCTION_SELF )
		object.letter ( 'H' );

	if ( one.flags & FUNCTION_VOLATILE )
		object.letter ( 'V' );

	if ( one.flags & FUNCTION_CONST )
		object.letter ( 'K' );

	if ( one.flags & ( FUNCTION_ON_LVALUE | FUNCTION_ON_TEMPORARY ) )
		object.letter ( ( one.flags & FUNCTION_ON_LVALUE ) ? 'R' : 'O' );

	tree.nodes [ node ].object = object.take ( );

	return node;

}

int32_t code::entity_function ( translation& t, name_tree& tree, int32_t function_index, structor_form form ) {

	const function one = t.functions [ function_index ];
	int32_t node = name_add ( tree, false );
	int32_t type = one.type;
	int32_t pack = -1;

	if ( mangle_plain ( t, function_index ) ) {

		name_source ( tree, node, names_letters ( t.names, one.name ) );

		return node;

	}

	name_child ( tree, node, entity_function_name ( t, tree, function_index, form ) );

	if ( one.template_index >= 0 && t.templates [ one.template_index ].is_function ) {

		deduction_function_pattern ( t, one.template_index, nullptr, nullptr, type, pack );

		if ( deduction_vague ( t, type ) ) {

			name_letters ( tree, node, SHAPES_VAGUE "I" );
			name_child ( tree, node, shape_type ( t, tree, one.type ) );
			name_letters ( tree, node, "E" );

		} else if ( ( one.flags & ( FUNCTION_CONSTRUCTOR | FUNCTION_DESTRUCTOR | FUNCTION_CONVERSION ) ) == 0 ) {

			name_child ( tree, node, shape_type ( t, tree, types_at ( t.types, type ).base ) );

		}

	}

	shape_parameters ( t, tree, node, type, pack );

	if ( one.needs.first >= 0 && ( one.template_index < 0 || !t.templates [ one.template_index ].is_function || t.templates [ one.template_index ].needs.first < 0 ) )
		entity_tokens ( t, tree, node, "Q", one.needs );

	return node;

}

void code::entity_arguments ( translation& t, name_tree& tree, int32_t node, int32_t function_index ) {

	const function one = t.functions [ function_index ];
	const stock::list < template_parameter > parameters = t.templates [ one.template_index ].parameters;
	const token_span needs = t.templates [ one.template_index ].needs;

	for ( int32_t i = 0; i < one.arguments_count; i++ ) {

		const template_argument given = t.types.arguments [ one.arguments_first + i ];
		const template_parameter& wanted = parameters [ i ];

		if ( wanted.constraint >= 0 ) {

			name_letters ( tree, node, "Tk" );
			name_child ( tree, node, entity_template ( t, tree, wanted.constraint ) );

			if ( wanted.constraint_first >= 0 ) {

				name_letters ( tree, node, "I" );
				entity_tokens ( t, tree, node, "X", { wanted.constraint_first, wanted.constraint_end } );
				name_letters ( tree, node, "EE" );

			}

		} else if ( !wanted.is_type && !wanted.is_template && ( types_kind ( t.types, wanted.value_type ) == type_kind::AUTO || types_is_dependent ( t.types, wanted.value_type ) ) ) {

			name_letters ( tree, node, "Tn" );
			name_child ( tree, node, shape_type ( t, tree, wanted.value_type ) );

		}

		shape_argument ( t, tree, node, given );

	}

	if ( needs.first >= 0 )
		entity_tokens ( t, tree, node, "Q", needs );

}

void code::entity_tokens ( const translation& t, name_tree& tree, int32_t node, const char* before, const token_span& tokens ) {

	uint64_t key = 0;

	for ( int32_t i = tokens.first; i < tokens.end; i++ )
		key = ( key ^ ir_name_key ( t.tokens [ i ].letters, t.tokens [ i ].size ) ) * ENTITY_KEY_STEP;

	name_letters ( tree, node, before );
	name_letters ( tree, node, "u" );
	name_source ( tree, node, stock::writer ( ).add ( "needs" ).natural ( key ).get ( ) );
	name_letters ( tree, node, "E" );

}

int32_t code::entity_variable ( translation& t, name_tree& tree, int32_t variable_index ) {

	const variable one = t.variables [ variable_index ];
	int32_t node = name_add ( tree, false );

	if ( one.instance > 0 ) {

		const type_entry made = types_at ( t.types, one.instance );

		entity_instance ( t, tree, node, made.entity, t.types.arguments.data ( ) + made.first, made.count );

		return node;

	}

	entity_inside ( t, tree, node, one.scope );
	entity_module ( t, tree, node, one.scope, one.place );
	name_source ( tree, node, names_letters ( t.names, one.name ) );
	entity_tags ( t, tree, node, one.tags, tree.bare_variable == variable_index ? stock::list < int32_t > ( ) : entity_variable_tags ( t, variable_index ) );

	if ( tree.nodes [ node ].holder >= 0 )
		tree.nodes [ node ].tail = rank_tail ( rank_variable ( t, variable_index ) );

	return node;

}

int32_t code::entity_field ( translation& t, name_tree& tree, int32_t field_index ) {

	const field one = t.fields [ field_index ];
	int32_t node = name_add ( tree, false );

	entity_inside ( t, tree, node, t.records [ one.record ].members );
	name_source ( tree, node, names_letters ( t.names, one.name ) );

	return node;

}