#include "workshop/layering/layering.h"
#include "workshop/naming/naming.h"
#include "world/lines/lines.h"
#include "world/types/types.h"
#include "stock/strings/writer/writer.h"

void workshop::layering_tags ( const world::world& in, stock::list < int32_t >& out ) {

	out.clear ( );

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ )
		if ( in.types.types [ type ].role == world::type_role::TAG )
			out.push ( type );

}

int32_t workshop::layering_lookup ( const world::world& in, const stock::text& name ) {

	int32_t exact = world::types_find ( in.types, name.get ( ) );

	if ( exact >= 0 || name.empty ( ) )
		return exact;

	stock::text tail ( stock::writer ( ).add ( "::" ).add ( name ).get ( ) );

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ )
		if ( in.types.types [ type ].role == world::type_role::TAG && in.types.types [ type ].name.ends ( tail.get ( ) ) )
			return type;

	return -1;

}

stock::text workshop::layering_label ( const stock::text& name ) {

	int32_t from = 0;

	for ( int32_t i = 0; i + 1 < name.size ( ); i++ )
		if ( name [ i ] == ':' && name [ i + 1 ] == ':' )
			from = i + 2;

	return naming_label ( name.part ( from, name.size ( ) - from ).get ( ) );

}

int32_t workshop::layering_count ( const world::world& in, uint32_t scene, int32_t type ) {

	stock::list < uint64_t > members;

	layering_members ( in, scene, type, members );

	return members.count ( );

}

void workshop::layering_members ( const world::world& in, uint32_t scene, int32_t type, stock::list < uint64_t >& out ) {

	out.clear ( );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world::scene_of ( in, one ) == scene && world::world_has ( in, one, type ) )
			out.push ( world::scene_key ( in, one ) );

	}

}

bool workshop::layering_toggle ( stock::list < stock::text >& names, const stock::text& name, const char* wanted ) {

	int32_t at = -1;

	for ( int32_t i = 0; i < names.count ( ) && at < 0; i++ )
		if ( names [ i ] == name.get ( ) )
			at = i;

	bool on = wanted && stock::text ( wanted ) == "true" ? true : wanted && stock::text ( wanted ) == "false" ? false : at < 0;

	if ( on && at < 0 && names.count ( ) < HIDING_LAYERS_MOST )
		names.push ( name );
	else if ( !on && at >= 0 )
		names.remove ( at );

	return on;

}

void workshop::layering_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;
	action_argument layer = actions_argument ( "layer", argument_kind::TEXT, "The layer: a tag in the game's code, such as scenery", true, "" );
	action_argument hidden = actions_argument ( "hidden", argument_kind::CHOICE, "toggle hides the layer unless it is hidden already", false, "toggle" );
	action_argument locked = actions_argument ( "locked", argument_kind::CHOICE, "toggle locks the layer unless it is locked already", false, "toggle" );
	const char* choices [ 3 ] = { "toggle", "true", "false" };

	for ( const char* one : choices ) {

		hidden.choices.push ( stock::text ( one ) );
		locked.choices.push ( stock::text ( one ) );

	}

	made.journaled = false;
	made.needs = ACTION_NEEDS_DOCUMENT;
	made.arguments.push ( layer );
	made.arguments.push ( hidden );
	made.name = stock::text ( "layer_hide" );
	made.title = stock::text ( "Hide layer" );
	made.description = stock::text ( "Hides every entity with a tag, and their children, in the scene views; the game still draws them. Kept with the project." );
	made.keywords = stock::text ( "layer layers tag hide show visibility eye" );
	made.run = layering_hide;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( layer );
	made.arguments.push ( locked );
	made.name = stock::text ( "layer_lock" );
	made.title = stock::text ( "Lock layer" );
	made.description = stock::text ( "Locks every entity with a tag, and their children, so clicks and boxes in the scene views pass through them. Kept with the project." );
	made.keywords = stock::text ( "layer layers tag lock unlock pick" );
	made.run = layering_lock;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( layer );
	made.name = stock::text ( "layer_select" );
	made.title = stock::text ( "Select layer" );
	made.description = stock::text ( "Selects every entity of the open scene that has a tag." );
	made.keywords = stock::text ( "layer layers tag select all members" );
	made.run = layering_select;
	actions_register ( registry, made, why );

}

bool workshop::layering_find ( action_context& at, const action_values& given, stock::text& name, int32_t& type, action_result& out ) {

	name = stock::text ( given.get ( "layer" ) ? given.get ( "layer" ) : "" );
	type = at.doc && at.doc->in ? layering_lookup ( *at.doc->in, name ) : -1;

	if ( !at.hiding ) {

		out.message = stock::text ( "there are no scene views here" );

		return false;

	}

	if ( type < 0 || at.doc->in->types.types [ type ].role != world::type_role::TAG ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no tag named " ).add ( name ).add ( "; a layer is a tag in the game's code" ).get ( ) );

		return false;

	}

	name = at.doc->in->types.types [ type ].name;

	return true;

}

bool workshop::layering_hide ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name;
	int32_t type = -1;

	if ( !layering_find ( at, given, name, type, out ) )
		return false;

	bool hidden = layering_toggle ( at.hiding->hidden_layers, name, given.get ( "hidden" ) );

	if ( !hiding_keep ( at, out ) )
		return false;

	out.message = stock::text ( stock::writer ( ).add ( layering_label ( name ) ).add ( hidden ? " hidden in the scene views" : " shown in the scene views" ).get ( ) );

	return true;

}

bool workshop::layering_lock ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name;
	int32_t type = -1;

	if ( !layering_find ( at, given, name, type, out ) )
		return false;

	bool locked = layering_toggle ( at.hiding->locked_layers, name, given.get ( "locked" ) );

	if ( !hiding_keep ( at, out ) )
		return false;

	out.message = stock::text ( stock::writer ( ).add ( layering_label ( name ) ).add ( locked ? " locked" : " unlocked" ).get ( ) );

	return true;

}

bool workshop::layering_select ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name;
	int32_t type = -1;
	stock::list < uint64_t > members;
	stock::writer value;

	if ( !layering_find ( at, given, name, type, out ) )
		return false;

	layering_members ( *at.doc->in, at.doc->scene, type, members );
	at.selection = members;

	for ( int32_t i = 0; i < members.count ( ); i++ )
		value.add ( i > 0 ? " " : "" ).letter ( '@' ).natural ( members [ i ] );

	out.value = stock::text ( value.get ( ), value.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( members.count ( ) ).add ( members.count ( ) == 1 ? " entity selected in " : " entities selected in " ).add ( layering_label ( name ) ).get ( ) );

	return true;

}