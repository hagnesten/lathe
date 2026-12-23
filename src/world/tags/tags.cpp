#include "world/tags/tags.h"
#include "stock/strings/writer/writer.h"

bool world::tags_named ( const stock::text& name ) {

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		char one = name [ i ];
		bool letter = one >= 'a' && one <= 'z';
		bool other = ( one >= '0' && one <= '9' ) || one == '_';

		if ( !letter && ( i == 0 || !other ) )
			return false;

	}

	return !name.empty ( ) && name.size ( ) <= TAGS_NAME_MOST;

}

bool world::tags_own ( const stock::text& type ) {

	int32_t space = stock::length ( TAGS_SPACE );

	return type.starts ( TAGS_SPACE ) && tags_named ( type.part ( space, type.size ( ) - space ) );

}

stock::text world::tags_type ( const stock::text& name ) {

	return stock::writer ( ).add ( TAGS_SPACE ).add ( name ).take ( );

}

int32_t world::tags_find ( const type_registry& registry, const stock::text& name ) {

	return types_find ( registry, tags_type ( name ).get ( ) );

}

int32_t world::tags_add ( type_registry& registry, const stock::text& name, stock::text& why ) {

	stock::list < stock::text > one;

	if ( !tags_join ( one, name, why ) )
		return TYPES_NONE;

	int32_t id = tags_find ( registry, name );

	if ( id != TYPES_NONE )
		return id;

	stock::list < int32_t > known;

	tags_list ( registry, known );

	if ( known.count ( ) >= TAGS_MOST ) {

		why = stock::writer ( ).add ( "a game has at most " ).number ( TAGS_MOST ).add ( " tags" ).take ( );

		return TYPES_NONE;

	}

	type_record record;

	record.name = tags_type ( name );
	record.role = type_role::TAG;
	types_add ( registry, stock::move ( record ), id, why );

	return id;

}

int32_t world::tags_learn ( type_registry& registry, const stock::text& type ) {

	int32_t space = stock::length ( TAGS_SPACE );
	stock::text why;

	return tags_own ( type ) ? tags_add ( registry, type.part ( space, type.size ( ) - space ), why ) : TYPES_NONE;

}

void world::tags_list ( const type_registry& registry, stock::list < int32_t >& out ) {

	out.clear ( );

	for ( int32_t type = 0; type < registry.types.count ( ); type++ )
		if ( registry.types [ type ].role == type_role::TAG && tags_own ( registry.types [ type ].name ) )
			out.push ( type );

}

void world::tags_add_all ( type_registry& registry, const stock::list < stock::text >& names ) {

	stock::text why;

	for ( const stock::text& name : names )
		tags_add ( registry, name, why );

}

void world::tags_write ( const stock::list < stock::text >& names, stock::lines_writer& out ) {

	for ( const stock::text& name : names ) {

		stock::lines_word ( out, TAGS_WORD );
		stock::lines_text ( out, name.get ( ), name.size ( ) );
		stock::lines_end ( out );

	}

}

bool world::tags_read ( const stock::lines_document& document, int32_t line, stock::list < stock::text >& names, stock::text& why ) {

	const stock::lines_token* name = stock::lines_token_at ( document, line, 1 );

	if ( !name || name->kind != stock::lines_kind::TEXT || stock::lines_tokens ( document, line ) != 2 ) {

		why = stock::text ( "a tag line has the tag's name in quotes" );

		return false;

	}

	return tags_join ( names, stock::text ( stock::lines_letters ( document, name ), name->text_size ), why );

}

bool world::tags_join ( stock::list < stock::text >& names, const stock::text& name, stock::text& why ) {

	if ( !tags_named ( name ) )
		why = stock::writer ( ).add ( "a tag's name has small letters, digits and _, starts with a letter and has at most " ).number ( TAGS_NAME_MOST ).add ( " of them" ).take ( );
	else if ( names.has ( name ) )
		why = stock::writer ( ).add ( "there is a tag named " ).add ( name ).add ( " already" ).take ( );
	else if ( names.count ( ) >= TAGS_MOST )
		why = stock::writer ( ).add ( "a game has at most " ).number ( TAGS_MOST ).add ( " tags" ).take ( );
	else {

		names.push ( name );

		return true;

	}

	return false;

}