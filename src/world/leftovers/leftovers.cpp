#include "world/leftovers/leftovers.h"
#include "world/lines/lines.h"
#include "world/world/world.h"

uint64_t world::leftovers_key ( entity one ) {

	return static_cast < uint64_t > ( one.index ) << 32 | one.generation;

}

void world::leftovers_put ( world& into, entity one, const leftover& given ) {

	leftover_set& set = into.leftovers.sets.at_or_add ( leftovers_key ( one ) );

	set.holder = one;

	for ( leftover& known : set.lines ) {

		if ( !( known.type == given.type ) || !( known.field == given.field ) )
			continue;

		known.values = given.values;

		return;

	}

	set.lines.push ( given );

}

int32_t world::leftovers_count ( const world& in ) {

	int32_t count = 0;

	for ( const leftover_set& set : in.leftovers.sets.values )
		count += set.lines.count ( );

	return count;

}

int32_t world::leftovers_drop ( world& from, entity one, const char* type ) {

	leftover_set* set = from.leftovers.sets.find ( leftovers_key ( one ) );
	int32_t dropped = 0;

	if ( !set )
		return 0;

	for ( int32_t i = set->lines.count ( ) - 1; i >= 0; i-- ) {

		if ( type && !( set->lines [ i ].type == type ) )
			continue;

		set->lines.remove ( i );
		dropped++;

	}

	if ( set->lines.empty ( ) )
		from.leftovers.sets.remove ( leftovers_key ( one ) );

	return dropped;

}

void world::leftovers_write ( const world& in, entity one, const char* type, stock::lines_writer& out ) {

	const leftover_set* set = in.leftovers.sets.find ( leftovers_key ( one ) );

	if ( !set )
		return;

	for ( const leftover& line : set->lines ) {

		if ( type && !( line.type == type ) )
			continue;

		stock::lines_reference ( out, scene_key ( in, one ) );
		stock::lines_word ( out, line.field.empty ( ) ? line.type.get ( ) : stock::writer ( ).add ( line.type ).letter ( '.' ).add ( line.field ).take ( ).get ( ) );

		if ( !line.values.empty ( ) )
			stock::lines_word ( out, line.values.get ( ) );

		stock::lines_end ( out );

	}

}

stock::text world::leftovers_values ( const stock::lines_document& document, int32_t line, int32_t from ) {

	stock::lines_writer out;

	for ( int32_t i = from; i < stock::lines_tokens ( document, line ); i++ ) {

		const stock::lines_token* token = stock::lines_token_at ( document, line, i );
		const char* letters = stock::lines_letters ( document, token );

		if ( token->kind == stock::lines_kind::REFERENCE )
			stock::lines_reference ( out, token->reference );
		else if ( token->kind == stock::lines_kind::TEXT )
			stock::lines_text ( out, letters, token->text_size );
		else if ( token->kind == stock::lines_kind::WORD )
			stock::lines_word ( out, letters );
		else if ( token->whole )
			stock::lines_integer ( out, token->integer );
		else
			stock::lines_number ( out, token->number );

	}

	return out.out.take ( );

}

world::leftover world::leftovers_line ( const stock::lines_document& document, int32_t line ) {

	leftover made;
	stock::text path ( stock::lines_letters ( document, stock::lines_token_at ( document, line, 1 ) ) );
	int32_t dot = path.find ( "." );

	made.type = dot >= 0 ? path.part ( 0, dot ) : path;
	made.field = dot >= 0 ? path.part ( dot + 1, path.size ( ) - dot - 1 ) : stock::text ( );
	made.values = leftovers_values ( document, line, 2 );

	return made;

}

bool world::leftovers_known ( const world& in, const leftover& given ) {

	int32_t type = types_known ( in.types, given.type.get ( ) );

	field_record part;

	return scene_saved ( in, type ) && ( given.field.empty ( ) || types_field ( in.types, type, given.field, part ) );

}

bool world::leftovers_shape ( const stock::lines_document& document, int32_t line, stock::text& type, older_shape& out ) {

	const stock::lines_token* name = stock::lines_token_at ( document, line, 1 );
	const stock::lines_token* version = stock::lines_token_at ( document, line, 2 );
	int32_t tokens = stock::lines_tokens ( document, line );

	if ( !name || name->kind != stock::lines_kind::WORD || !version || !version->whole || version->integer < 1 || version->integer > TYPES_VERSION_MOST || tokens % 2 == 0 )
		return false;

	type = stock::text ( stock::lines_letters ( document, name ) );
	out.version = static_cast < int32_t > ( version->integer );

	for ( int32_t i = 3; i < tokens; i += 2 ) {

		const stock::lines_token* field = stock::lines_token_at ( document, line, i );
		const stock::lines_token* count = stock::lines_token_at ( document, line, i + 1 );

		if ( field->kind != stock::lines_kind::WORD || !count->whole || count->integer < 0 || count->integer > TYPES_SIZE_MOST )
			return false;

		out.parts.push ( older_part { stock::text ( stock::lines_letters ( document, field ) ), static_cast < int32_t > ( count->integer ) } );

	}

	return true;

}

void world::leftovers_shapes ( const world& in, stock::lines_writer& out ) {

	for ( int32_t i = 0; i < in.leftovers.shapes.count ( ); i++ ) {

		const older_shape& shape = in.leftovers.shapes.values [ i ];

		stock::lines_word ( out, "shape" );
		stock::lines_word ( out, in.leftovers.shapes.keys [ i ].get ( ) );
		stock::lines_integer ( out, shape.version );

		for ( const older_part& part : shape.parts ) {

			stock::lines_word ( out, part.name.get ( ) );
			stock::lines_integer ( out, part.count );

		}

		stock::lines_end ( out );

	}

}

bool world::leftovers_first ( const leftover_set& set, int32_t line ) {

	for ( int32_t i = 0; i < line; i++ )
		if ( set.lines [ i ].type == set.lines [ line ].type )
			return false;

	return true;

}

bool world::leftovers_worn ( const world& in, entity one, const leftover& given ) {

	int32_t type = types_known ( in.types, given.type.get ( ) );

	return type != TYPES_NONE && world_has ( in, one, type );

}

void world::leftovers_settle ( world& in ) {

	leftover_store kept = in.leftovers;
	stock::lines_writer out;
	stock::lines_writer onto;
	stock::text why;

	for ( const leftover_set& set : kept.sets.values )
		for ( const leftover& line : set.lines )
			if ( !in.leftovers.shapes.has ( line.type ) )
				in.leftovers.shapes.set ( line.type, older_shape ( ) );

	leftovers_shapes ( in, out );

	for ( const leftover_set& set : kept.sets.values )
		if ( entities_alive ( in.entities, set.holder ) )
			for ( int32_t i = 0; i < set.lines.count ( ); i++ )
				if ( leftovers_first ( set, i ) )
					leftovers_write ( in, set.holder, set.lines [ i ].type.get ( ), leftovers_worn ( in, set.holder, set.lines [ i ] ) ? onto : out );

	in.leftovers = leftover_store ( );

	if ( !kept.sets.empty ( ) && ( !scene_apply ( in, SCENE_NONE, out.out.get ( ), out.out.size ( ), why ) || !scene_apply ( in, SCENE_NONE, onto.out.get ( ), onto.out.size ( ), why ) ) )
		in.leftovers = stock::move ( kept );

}

void world::leftovers_gather ( const world& in, stock::lines_writer& out ) {

	for ( int32_t type = in.types.builtin; type < in.types.types.count ( ); type++ )
		scene_write_shape ( in, in.types.types [ type ], true, out );

	for ( int32_t type = in.types.builtin; type < in.types.types.count ( ); type++ ) {

		if ( !scene_saved ( in, type ) )
			continue;

		for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

			entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

			if ( one.valid ( ) && world_has ( in, one, type ) && world_has ( in, one, in.types.scene_entry ) )
				scene_write_component ( in, one, type, out );

		}

	}

}

void world::leftovers_take ( world& into, const char* letters, int32_t size ) {

	stock::lines_document document;
	stock::table < uint64_t, entity > ids;
	stock::table < stock::text, older_shape > shapes;

	if ( size == 0 || !stock::lines_read ( letters, size, document ) )
		return;

	scene_index ( into, ids );

	for ( int32_t line = 0; line < stock::lines_count ( document ); line++ ) {

		if ( stock::lines_word_is ( document, line, 0, "shape" ) ) {

			stock::text type;
			older_shape shape;

			if ( !leftovers_shape ( document, line, type, shape ) )
				continue;

			shapes.set ( type, shape );

			if ( types_known ( into.types, type.get ( ) ) == TYPES_NONE )
				into.leftovers.shapes.set ( type, shape );

			continue;

		}

		const entity* holder = ids.find ( stock::lines_token_at ( document, line, 0 )->reference );
		leftover given = leftovers_line ( document, line );
		const type_record* record = types_at ( into.types, types_known ( into.types, given.type.get ( ) ) );
		const older_shape* shape = shapes.find ( given.type );

		if ( record && record->upgrade && shape && shape->version < record->version )
			continue;

		if ( record )
			given.type = record->name;

		if ( holder && !leftovers_known ( into, given ) )
			leftovers_put ( into, *holder, given );

	}

}