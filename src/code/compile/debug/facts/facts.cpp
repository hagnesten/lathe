#include "code/compile/debug/facts/facts.h"
#include "code/compile/front/declarations/classes/classes.h"
#include "code/compile/front/mangle/mangle.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/signatures/signatures.h"
#include "code/compile/front/types/types.h"
#include "stock/memory/bytes/bytes.h"

int32_t code::facts_file ( facts_gathering& g, int32_t file ) {

	if ( g.file_of [ file ] < 0 ) {

		const expand_file& from = g.t->source.files [ file ];

		g.file_of [ file ] = g.out->files.count ( );

		fact_file& made = g.out->files.emplace ( );

		made.path = from.path;
		made.renamed = from.renamed;
		stock::bytes_copy ( made.digest, from.digest, SHA256_SIZE );

	}

	return g.file_of [ file ];

}

int32_t code::facts_space ( facts_gathering& g, int32_t scope ) {

	while ( scope > ENTITIES_GLOBAL_SCOPE && g.t->scopes [ scope ].kind != scope_kind::NAMESPACE )
		scope = g.t->scopes [ scope ].parent;

	if ( scope <= ENTITIES_GLOBAL_SCOPE )
		return -1;

	if ( g.space_of [ scope ] < 0 ) {

		fact_space made;
		const char* name = names_letters ( g.t->names, g.t->scopes [ scope ].name );

		made.parent = facts_space ( g, g.t->scopes [ scope ].parent );

		if ( !stock::equal ( name, DECLARATIONS_NAMELESS ) )
			made.name = stock::text ( name );

		g.space_of [ scope ] = g.out->spaces.count ( );
		g.out->spaces.push ( made );

	}

	return g.space_of [ scope ];

}

int32_t code::facts_inside ( facts_gathering& g, int32_t scope, stock::writer& name ) {

	stock::list < int32_t > holders;

	for ( int32_t walk = scope; walk > ENTITIES_GLOBAL_SCOPE && g.t->scopes [ walk ].kind != scope_kind::NAMESPACE; walk = g.t->scopes [ walk ].parent )
		if ( g.t->scopes [ walk ].kind == scope_kind::RECORD )
			holders.push ( g.t->scopes [ walk ].entity );

	for ( int32_t i = holders.count ( ) - 1; i >= 0; i-- ) {

		const record& one = g.t->records [ holders [ i ] ];

		if ( one.name >= 0 && !one.is_lambda )
			name.add ( names_letters ( g.t->names, one.name ) );
		else
			name.add ( one.is_lambda ? "(lambda)" : "(unnamed)" );

		if ( one.template_index >= 0 ) {

			name.letter ( '<' );
			signatures_arguments ( *g.t, g.t->types.arguments.data ( ) + one.arguments_first, one.arguments_count, -1, name );
			name.letter ( '>' );

		}

		if ( i > 0 )
			name.add ( "::" );

	}

	return facts_space ( g, scope );

}

int32_t code::facts_holder ( facts_gathering& g, int32_t scope ) {

	const code::scope& one = g.t->scopes [ scope ];

	return one.kind == scope_kind::RECORD ? facts_type ( g, g.t->records [ one.entity ].type ) : -1;

}

int32_t code::facts_type ( facts_gathering& g, int32_t type ) {

	while ( g.type_of.count ( ) <= type )
		g.type_of.push ( -1 );

	if ( g.type_of [ type ] < 0 ) {

		g.type_of [ type ] = g.out->types.count ( );
		g.out->types.emplace ( );
		g.sources.push ( type );

	}

	return g.type_of [ type ];

}

stock::text code::facts_unique ( facts_gathering& g, int32_t type ) {

	stock::writer name;

	mangle_descriptor_name ( *g.t, type, name );
	return name.take ( );

}

int32_t code::facts_implied ( facts_gathering& g, int32_t function_index ) {

	const function& one = g.t->functions [ function_index ];
	uint8_t qualifiers = static_cast < uint8_t > ( ( one.flags & FUNCTION_CONST ? TYPES_CONST : 0 ) | ( one.flags & FUNCTION_VOLATILE ? TYPES_VOLATILE : 0 ) );

	if ( one.record < 0 || ( one.flags & ( FUNCTION_STATIC | FUNCTION_SELF ) ) )
		return -1;

	return facts_type ( g, types_pointer ( g.t->types, types_qualified ( g.t->types, g.t->records [ one.record ].type, qualifiers ) ) );

}

void code::facts_insides ( facts_gathering& g ) {

	g.methods_of.resize ( g.t->records.count ( ) );
	g.statics_of.resize ( g.t->records.count ( ) );

	for ( int32_t i = 0; i < g.t->functions.count ( ); i++ ) {

		const function& one = g.t->functions [ i ];

		if ( one.record >= 0 && one.name >= 0 && one.template_index < 0 && one.this_table < 0 && ( one.flags & FUNCTION_IMPLICIT ) == 0 )
			g.methods_of [ one.record ].push ( i );

	}

	for ( int32_t i = 0; i < g.t->variables.count ( ); i++ ) {

		const variable& one = g.t->variables [ i ];
		const code::scope& around = g.t->scopes [ one.scope ];

		if ( one.name >= 0 && one.storage == storage_kind::GLOBAL && around.kind == scope_kind::RECORD )
			g.statics_of [ around.entity ].push ( i );

	}

}

void code::facts_describe ( facts_gathering& g, int32_t index ) {

	int32_t type = g.sources [ index ];
	const type_entry one = types_at ( g.t->types, type );
	fact_type made;
	stock::writer name;

	if ( ( one.qualifiers & ( TYPES_CONST | TYPES_VOLATILE ) ) && one.kind != type_kind::FUNCTION ) {

		bool constant = ( one.qualifiers & TYPES_CONST ) != 0;
		int32_t left = types_unqualified ( g.t->types, type );

		if ( constant && ( one.qualifiers & TYPES_VOLATILE ) )
			left = types_qualified ( g.t->types, left, TYPES_VOLATILE );

		made.kind = constant ? fact_kind::CONSTANT : fact_kind::VOLATILE;
		made.base = facts_type ( g, left );
		g.out->types [ index ] = stock::move ( made );

		return;

	}

	switch ( one.kind ) {

		case type_kind::VOID:
			break;

		case type_kind::POINTER:
		case type_kind::REFERENCE:
		case type_kind::RVALUE:
			made.kind = one.kind == type_kind::POINTER ? fact_kind::POINTER : one.kind == type_kind::REFERENCE ? fact_kind::REFERENCE : fact_kind::RVALUE;
			made.base = facts_type ( g, one.base );
			made.size = 8;
			break;

		case type_kind::MEMBER:

			scopes_write_type ( *g.t, type, name );
			made.kind = fact_kind::MEMBER_POINTER;
			made.name = name.take ( );
			made.base = facts_type ( g, one.base );
			made.holder = facts_type ( g, one.entity );
			made.size = scopes_size ( *g.t, type );
			break;

		case type_kind::ARRAY:
		case type_kind::VECTOR:
			made.kind = fact_kind::ARRAY;
			made.base = facts_type ( g, one.base );
			made.length = one.length;
			break;

		case type_kind::FUNCTION:

			made.kind = fact_kind::CALLABLE;
			made.base = facts_type ( g, one.base );
			made.variadic = one.variadic;

			for ( int32_t i = 0; i < one.count; i++ ) {

				fact_member& given = made.members.emplace ( );

				given.role = fact_role::PARAMETER;
				given.type = facts_type ( g, g.t->types.lists [ one.first + i ] );

			}

			break;

		case type_kind::RECORD:
			facts_describe_record ( g, one.entity, made );
			break;

		case type_kind::ENUM:
			facts_describe_choice ( g, one.entity, made );
			break;

		default:

			scopes_write_type ( *g.t, type, name );
			made.name = name.take ( );
			made.size = scopes_size ( *g.t, type );

			if ( one.kind == type_kind::BOOL )
				made.kind = fact_kind::TRUTH;
			else if ( one.kind == type_kind::CHAR )
				made.kind = fact_kind::LETTER;
			else if ( one.kind >= type_kind::WCHAR && one.kind <= type_kind::CHAR32 )
				made.kind = fact_kind::WIDE_LETTER;
			else if ( types_is_floating ( g.t->types, type ) )
				made.kind = fact_kind::REAL;
			else
				made.kind = types_is_signed ( g.t->types, type ) ? fact_kind::NUMBER : fact_kind::NATURAL;

			break;

	}

	g.out->types [ index ] = stock::move ( made );

}

void code::facts_describe_record ( facts_gathering& g, int32_t record_index, fact_type& made ) {

	const record one = g.t->records [ record_index ];
	stock::writer name;

	made.kind = fact_kind::RECORD;
	made.unique = facts_unique ( g, one.type );
	made.space = facts_inside ( g, one.members, name );
	made.name = name.take ( );
	made.is_union = one.is_union;
	made.is_class = one.is_class;
	made.complete = one.complete;

	if ( !one.complete )
		return;

	made.size = one.size;
	facts_describe_bases ( g, one, made );

	for ( int32_t at : one.fields ) {

		const field part = g.t->fields [ at ];

		if ( part.holder >= 0 || ( part.is_bits && part.name < 0 ) )
			continue;

		fact_member& member = made.members.emplace ( );

		if ( part.name >= 0 )
			member.name = stock::text ( names_letters ( g.t->names, part.name ) );

		member.type = facts_type ( g, part.type );
		member.offset = part.offset;
		member.bit = part.bits.first;
		member.bits = part.bits.count;
		member.access = part.access;

	}

	if ( !g.methods_of.empty ( ) )
		facts_describe_insides ( g, record_index, made );

}

void code::facts_describe_bases ( facts_gathering& g, const record& one, fact_type& made ) {

	for ( int32_t i = 0; i < one.bases.count ( ); i++ ) {

		if ( one.base_virtual [ i ] )
			continue;

		fact_member& base = made.members.emplace ( );

		base.role = fact_role::BASE;
		base.type = facts_type ( g, g.t->records [ one.bases [ i ] ].type );
		base.offset = one.base_offsets [ i ];
		base.access = one.base_access [ i ];

	}

	for ( int32_t i = 0; i < one.vbases.count ( ); i++ ) {

		fact_member& base = made.members.emplace ( );

		base.role = fact_role::FAR_SHARED_BASE;
		base.type = facts_type ( g, g.t->records [ one.vbases [ i ] ].type );
		base.offset = one.vbase_offsets [ i ];
		base.value = one.vbtable_order.find ( one.vbases [ i ] ) + 1;

		for ( int32_t b = 0; b < one.bases.count ( ); b++ ) {

			if ( !one.base_virtual [ b ] || one.bases [ b ] != one.vbases [ i ] )
				continue;

			base.role = fact_role::SHARED_BASE;
			base.access = one.base_access [ b ];

		}

	}

	if ( !one.vbases.empty ( ) )
		made.bases_at = one.vbptr;

}

void code::facts_describe_insides ( facts_gathering& g, int32_t record_index, fact_type& made ) {

	const record& one = g.t->records [ record_index ];
	int32_t inherited = one.primary >= 0 ? g.t->records [ one.primary ].slots.count ( ) : 0;

	if ( one.vfptr != ENTITIES_NO_VFPTR && one.primary < 0 )
		made.slots = one.slots.count ( );

	for ( int32_t at : g.statics_of [ record_index ] ) {

		const variable& part = g.t->variables [ at ];
		fact_member& member = made.members.emplace ( );

		member.role = fact_role::STATIC_FIELD;
		member.name = stock::text ( names_letters ( g.t->names, part.name ) );
		member.type = facts_type ( g, part.type );
		member.access = part.access;

	}

	for ( int32_t at : g.methods_of [ record_index ] ) {

		const function& part = g.t->functions [ at ];
		fact_method& method = made.methods.emplace ( );
		stock::writer name;
		int32_t slot = one.slots.find ( at );

		signatures_name ( *g.t, at, name );
		method.name = name.take ( );
		method.callable = facts_type ( g, part.type );
		method.implied = facts_implied ( g, at );
		method.slot = slot >= inherited ? slot : -1;
		method.access = part.access;
		method.is_virtual = ( part.flags & FUNCTION_VIRTUAL ) != 0;
		method.is_pure = ( part.flags & FUNCTION_PURE ) != 0;
		method.is_constructor = ( part.flags & FUNCTION_CONSTRUCTOR ) != 0;

	}

}

void code::facts_describe_choice ( facts_gathering& g, int32_t enumeration_index, fact_type& made ) {

	const enumeration one = g.t->enums [ enumeration_index ];
	stock::writer name;

	made.kind = fact_kind::CHOICE;
	made.unique = facts_unique ( g, one.type );
	made.is_scoped = one.scoped;
	made.space = facts_inside ( g, one.scope, name );

	if ( !name.empty ( ) )
		name.add ( "::" );

	name.add ( one.name >= 0 ? names_letters ( g.t->names, one.name ) : "(unnamed)" );
	made.name = name.take ( );
	made.base = facts_type ( g, one.underlying );
	made.size = scopes_size ( *g.t, one.underlying );

	for ( int32_t at : one.values ) {

		fact_member& value = made.members.emplace ( );

		value.role = fact_role::NAMED_VALUE;
		value.name = stock::text ( names_letters ( g.t->names, g.t->symbols [ at ].name ) );
		value.value = g.t->symbols [ at ].value;

	}

}

void code::facts_lines ( facts_gathering& g, const ir_function& from, const assembled_function& code, stock::list < fact_line >& out ) {

	const piece& start = g.t->tokens [ from.start ];

	out.push ( { 0, facts_file ( g, start.file ), start.line, start.column } );

	for ( const encoded_place& one : code.places ) {

		const piece& at = g.t->tokens [ one.place ];
		fact_line made { one.offset, facts_file ( g, at.file ), at.line, at.column };
		fact_line& last = out.back ( );

		if ( last.file == made.file && last.line == made.line && last.column == made.column )
			continue;

		if ( last.offset == made.offset && made.offset > 0 )
			last = made;
		else
			out.push ( made );

	}

}

bool code::facts_range ( const assembled_function& code, const ir_function& from, const ir_home& home, fact_variable& made ) {

	int32_t end = code.bytes.count ( );

	made.first = 0;
	made.end = end;

	if ( home.first <= from.start )
		return true;

	made.first = end;
	made.end = 0;

	for ( int32_t i = 0; i < code.places.count ( ); i++ ) {

		if ( code.places [ i ].place < home.first || code.places [ i ].place > home.last )
			continue;

		int32_t next = i + 1 < code.places.count ( ) ? code.places [ i + 1 ].offset : end;

		made.first = stock::min ( made.first, code.places [ i ].offset );
		made.end = stock::max ( made.end, next );

	}

	return made.first < made.end;

}

void code::facts_function ( facts_gathering& g, const ir_function& from, const assembled_function& code, int32_t generated ) {

	int32_t written = from.symbol < g.t->symbol_functions.count ( ) ? g.t->symbol_functions [ from.symbol ] : -1;

	if ( written < 0 || from.start < 0 )
		return;

	const function one = g.t->functions [ written ];
	fact_function made;
	stock::writer name;

	made.symbol = from.symbol;
	made.generated = generated;
	made.space = facts_space ( g, one.scope );
	made.holder = facts_holder ( g, one.scope );
	made.implied = facts_implied ( g, written );
	made.is_constructor = ( one.flags & FUNCTION_CONSTRUCTOR ) != 0;
	signatures_name ( *g.t, written, name );
	made.name = name.take ( );
	made.callable = facts_type ( g, one.type );
	facts_lines ( g, from, code, made.lines );
	made.file = made.lines [ 0 ].file;
	made.line = made.lines [ 0 ].line;

	for ( int32_t i = 0; i < from.homes.count ( ); i++ ) {

		const ir_home& home = from.homes [ i ];
		const piece& at = g.t->tokens [ home.place ];
		fact_variable local;

		if ( !facts_range ( code, from, home, local ) )
			continue;

		local.name = stock::text ( names_letters ( g.t->names, home.name ) );
		local.type = facts_type ( g, home.type );
		local.file = facts_file ( g, at.file );
		local.line = at.line;
		local.offset = code.homes [ i ];
		local.parameter = home.parameter;
		local.indirect = home.indirect;
		local.implied = home.name == KEYWORD_THIS;
		made.variables.push ( local );

	}

	g.out->functions.push ( stock::move ( made ) );

}

void code::facts_globals ( facts_gathering& g ) {

	for ( int32_t i = 0; i < g.t->variables.count ( ); i++ ) {

		const variable one = g.t->variables [ i ];

		if ( one.name < 0 || one.symbol < 0 || !g.t->module.symbols [ one.symbol ].defined )
			continue;

		const piece& at = g.t->tokens [ one.place ];
		fact_global made;

		made.symbol = one.symbol;
		made.space = facts_space ( g, one.scope );
		made.holder = facts_holder ( g, one.scope );
		made.name = stock::text ( names_letters ( g.t->names, one.name ) );
		made.type = facts_type ( g, one.type );
		made.file = facts_file ( g, at.file );
		made.line = at.line;
		g.out->globals.push ( made );

	}

}

void code::facts_gather ( translation& t, const generated_unit& made, unit_facts& out ) {

	facts_gathering g;

	g.t = &t;
	g.out = &out;
	g.file_of.fill ( t.source.files.count ( ), -1 );
	g.space_of.fill ( t.scopes.count ( ), -1 );

	int32_t own = 0;

	while ( own + 1 < t.source.files.count ( ) && t.source.files [ own ].path.starts ( "<" ) )
		own++;

	facts_file ( g, own );

	if ( t.module.system == os::system_kind::WINDOWS )
		facts_insides ( g );

	for ( int32_t i = 0; i < made.functions.count ( ); i++ ) {

		int32_t body = t.module.symbols [ made.functions [ i ].symbol ].function;

		facts_function ( g, t.module.functions [ body ], made.functions [ i ].code, i );

	}

	facts_globals ( g );

	for ( int32_t i = 0; i < out.types.count ( ); i++ )
		facts_describe ( g, i );

}