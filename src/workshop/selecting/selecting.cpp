#include "workshop/selecting/selecting.h"
#include "workshop/naming/naming.h"
#include "play/drawing/drawing.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "stock/formats/lines/lines.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::selecting_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;

	made.journaled = false;
	made.needs = ACTION_NEEDS_DOCUMENT;
	made.name = stock::text ( "selection_set" );
	made.title = stock::text ( "Select entities" );
	made.description = stock::text ( "Selects one or more entities at once, the last as the one the inspector and handles show; none clears the selection." );
	made.keywords = stock::text ( "select pick choose many several multiple" );
	made.arguments.push ( actions_argument ( "ids", argument_kind::TEXT, "The entities, as @id split by spaces or commas; empty for none", false, "" ) );
	made.run = selecting_set;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.journaled = true;
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_SELECTION;
	made.name = stock::text ( "selection_destroy" );
	made.title = stock::text ( "Destroy selected entities" );
	made.description = stock::text ( "Destroys every selected entity as one step, children before their parents. An entity with a child that is not selected is refused before anything is destroyed." );
	made.menu = stock::text ( "Entity/Destroy selected" );
	made.keywords = stock::text ( "delete remove many several all selected" );
	made.run = selecting_destroy;
	actions_register ( registry, made, why );

	made.name = stock::text ( "selection_group" );
	made.title = stock::text ( "Group selected entities" );
	made.description = stock::text ( "Makes an entity in the middle of the selected ones and moves them under it, each staying where it stands, as one step. The group goes under the selected ones' parent when they share one, and is selected." );
	made.menu = stock::text ( "Entity/Group" );
	made.shortcut = stock::text ( "Ctrl+G" );
	made.keywords = stock::text ( "group parent folder empty organize gather" );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The group's name", false, "Group" ) );
	made.run = selecting_group;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.shortcut = stock::text ( );
	made.menu = stock::text ( );
	made.name = stock::text ( "selection_field_set" );
	made.title = stock::text ( "Set field on selected" );
	made.description = stock::text ( "Sets one field on every selected entity as one step, adding its component where it is missing. With part=, only that part of a vector or color changes, each entity keeping its other parts." );
	made.keywords = stock::text ( "set field value many several all selected multi edit" );
	made.arguments.push ( actions_argument ( "field", argument_kind::TEXT, "The field, as type.field", true, nullptr ) );
	made.arguments.push ( actions_argument ( "values", argument_kind::TEXT, "The field's values as in scene files, or the one part's value", true, nullptr ) );
	made.arguments.push ( actions_argument ( "part", argument_kind::WHOLE, "Which part to set, counted from nought; left out, the whole field", false, "-1" ) );
	made.arguments [ 2 ].least = -1.0;
	made.run = selecting_field;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "selection_component_add" );
	made.title = stock::text ( "Add component to selected" );
	made.description = stock::text ( "Adds a component to every selected entity that does not have it, as one step." );
	made.keywords = stock::text ( "add component many several all selected" );
	made.arguments.push ( actions_argument ( "type", argument_kind::TEXT, "The component", true, nullptr ) );
	made.run = selecting_add;
	actions_register ( registry, made, why );

	made.name = stock::text ( "selection_component_remove" );
	made.title = stock::text ( "Remove component from selected" );
	made.description = stock::text ( "Removes a component from every selected entity that has it, as one step." );
	made.keywords = stock::text ( "remove component many several all selected" );
	made.run = selecting_remove;
	actions_register ( registry, made, why );

	for ( action_definition& one : registry.actions )
		if ( one.name == "entity_destroy" )
			one.many = stock::text ( "selection_destroy" );

}

stock::text workshop::selecting_part ( const stock::text& whole, int32_t part, const stock::text& value ) {

	stock::list < stock::text > parts;
	stock::writer out;
	int32_t from = 0;

	for ( int32_t i = 0; i <= whole.size ( ); i++ ) {

		if ( i < whole.size ( ) && whole [ i ] != ' ' )
			continue;

		if ( i > from )
			parts.push ( whole.part ( from, i - from ) );

		from = i + 1;

	}

	if ( part < 0 || part >= parts.count ( ) )
		return stock::text ( );

	parts [ part ] = value;

	for ( int32_t i = 0; i < parts.count ( ); i++ )
		out.add ( i > 0 ? " " : "" ).add ( parts [ i ] );

	return stock::text ( out.get ( ), out.size ( ) );

}

bool workshop::selecting_field ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	stock::text whole ( given.get ( "field" ) ? given.get ( "field" ) : "" );
	stock::text values ( given.get ( "values" ) ? given.get ( "values" ) : "" );
	int64_t part = -1;
	int32_t dot = whole.find ( "." );
	int32_t type = dot > 0 ? journal_type ( *at.doc, whole.part ( 0, dot ).get ( ) ) : TYPES_NONE;
	const world::type_record* record = world::types_at ( in.types, type );
	const world::field_record* found = nullptr;
	int32_t set = 0;

	stock::scan_number ( given.get ( "part" ), stock::length ( given.get ( "part" ) ), part );

	for ( int32_t i = 0; record && i < record->fields.count ( ); i++ )
		if ( record->fields [ i ].name == whole.part ( dot + 1, whole.size ( ) - dot - 1 ) )
			found = &record->fields [ i ];

	if ( !found ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no field " ).add ( whole ).get ( ) );

		return false;

	}

	for ( uint64_t id : at.selection ) {

		world::entity one = journal_entity ( *at.doc, id );
		stock::text line = values;

		if ( !one.valid ( ) )
			continue;

		if ( part >= 0 ) {

			const uint8_t* cell = world::world_read ( in, one, type );
			stock::lines_writer written;

			if ( !cell )
				continue;

			world::scene_write_field ( in, *found, cell + found->offset, written );

			stock::text now ( written.out.get ( ), written.out.size ( ) );

			line = selecting_part ( now.starts ( " " ) ? now.part ( 1, now.size ( ) - 1 ) : now, static_cast < int32_t > ( part ), values );

			if ( line.empty ( ) ) {

				out.message = stock::text ( stock::writer ( ).add ( whole ).add ( " has no part " ).number ( part ).get ( ) );

				return false;

			}

		}

		if ( !journal_set ( *at.doc, id, whole.get ( ), line.get ( ) ) )
			return false;

		set++;

	}

	out.message = stock::text ( stock::writer ( ).add ( "set " ).add ( whole ).add ( " on " ).number ( set ).add ( set == 1 ? " entity" : " entities" ).get ( ) );

	return true;

}

bool workshop::selecting_add ( action_context& at, const action_values& given, action_result& out ) {

	const char* name = given.get ( "type" ) ? given.get ( "type" ) : "";
	int32_t type = journal_type ( *at.doc, name );
	int32_t added = 0;

	if ( type == TYPES_NONE ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no component " ).add ( name ).get ( ) );

		return false;

	}

	for ( uint64_t id : at.selection ) {

		world::entity one = journal_entity ( *at.doc, id );

		if ( !one.valid ( ) || world::world_has ( *at.doc->in, one, type ) )
			continue;

		if ( !journal_add ( *at.doc, id, name ) )
			return false;

		added++;

	}

	out.message = stock::text ( stock::writer ( ).add ( "added " ).add ( name ).add ( " to " ).number ( added ).add ( added == 1 ? " entity" : " entities" ).get ( ) );

	return true;

}

bool workshop::selecting_remove ( action_context& at, const action_values& given, action_result& out ) {

	const char* name = given.get ( "type" ) ? given.get ( "type" ) : "";
	int32_t type = journal_type ( *at.doc, name );
	int32_t removed = 0;

	if ( type == TYPES_NONE ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no component " ).add ( name ).get ( ) );

		return false;

	}

	for ( uint64_t id : at.selection ) {

		world::entity one = journal_entity ( *at.doc, id );

		if ( !one.valid ( ) || !world::world_has ( *at.doc->in, one, type ) )
			continue;

		if ( !journal_remove ( *at.doc, id, name ) )
			return false;

		removed++;

	}

	out.message = stock::text ( stock::writer ( ).add ( "removed " ).add ( name ).add ( " from " ).number ( removed ).add ( removed == 1 ? " entity" : " entities" ).get ( ) );

	return true;

}

bool workshop::selecting_set ( action_context& at, const action_values& given, action_result& out ) {

	stock::text typed ( given.get ( "ids" ) ? given.get ( "ids" ) : "" );
	stock::list < uint64_t > ids;
	stock::writer value;
	int32_t from = 0;

	for ( int32_t i = 0; i <= typed.size ( ); i++ ) {

		if ( i < typed.size ( ) && typed [ i ] != ' ' && typed [ i ] != ',' )
			continue;

		if ( i > from ) {

			stock::text word = typed.part ( from, i - from );
			uint64_t id = actions_id ( word.get ( ) );

			if ( !id || !journal_entity ( *at.doc, id ).valid ( ) ) {

				out.message = stock::text ( stock::writer ( ).add ( "there is no entity " ).add ( word ).add ( " in the document" ).get ( ) );

				return false;

			}

			if ( ids.find ( id ) < 0 )
				ids.push ( id );

		}

		from = i + 1;

	}

	at.selection = ids;

	for ( int32_t i = 0; i < ids.count ( ); i++ )
		value.add ( i > 0 ? " " : "" ).letter ( '@' ).natural ( ids [ i ] );

	out.value = stock::text ( value.get ( ), value.size ( ) );
	out.message = ids.empty ( ) ? stock::text ( "nothing selected" ) : stock::text ( stock::writer ( ).number ( ids.count ( ) ).add ( ids.count ( ) == 1 ? " entity selected" : " entities selected" ).get ( ) );

	return true;

}

bool workshop::selecting_under ( const world::world& in, world::entity one, const stock::list < uint64_t >& chosen ) {

	for ( world::entity above = world::hierarchy_parent ( in, one ); above.valid ( ); above = world::hierarchy_parent ( in, above ) )
		if ( chosen.find ( world::scene_key ( in, above ) ) >= 0 )
			return true;

	return false;

}

bool workshop::selecting_destroy ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	stock::list < uint64_t > left = at.selection;
	const world::entity* children = nullptr;

	for ( uint64_t id : left ) {

		world::entity one = journal_entity ( *at.doc, id );
		int32_t count = one.valid ( ) ? world::hierarchy_children ( in, one, children ) : 0;

		for ( int32_t c = 0; c < count; c++ ) {

			if ( left.find ( world::scene_key ( in, children [ c ] ) ) < 0 ) {

				out.message = stock::text ( stock::writer ( ).add ( naming_title ( in, one ) ).add ( " has a child that is not selected; select it too or move it out first" ).get ( ) );

				return false;

			}

		}

	}

	int32_t destroyed = 0;

	while ( !left.empty ( ) ) {

		bool gone = false;

		for ( int32_t i = left.count ( ) - 1; i >= 0; i-- ) {

			world::entity one = journal_entity ( *at.doc, left [ i ] );

			if ( one.valid ( ) && world::hierarchy_children ( in, one, children ) > 0 )
				continue;

			if ( one.valid ( ) && !journal_destroy ( *at.doc, left [ i ] ) )
				return false;

			destroyed += one.valid ( ) ? 1 : 0;
			left.remove ( i );
			gone = true;

		}

		if ( !gone ) {

			out.message = stock::text ( "the selection could not be taken apart" );

			return false;

		}

	}

	at.selection.clear ( );
	out.message = stock::text ( stock::writer ( ).add ( "destroyed " ).number ( destroyed ).add ( destroyed == 1 ? " entity" : " entities" ).get ( ) );

	return true;

}

bool workshop::selecting_group ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	stock::list < uint64_t > moving;
	world::entity common;
	bool shared = true;
	double middle [ 3 ] = { 0.0, 0.0, 0.0 };

	for ( uint64_t id : at.selection ) {

		world::entity one = journal_entity ( *at.doc, id );

		if ( !one.valid ( ) || selecting_under ( in, one, at.selection ) )
			continue;

		world::entity above = world::hierarchy_parent ( in, one );
		world::placed_transform stood = play::drawing_place ( in, one );

		if ( moving.empty ( ) )
			common = above;
		else if ( !( common == above ) )
			shared = false;

		middle [ 0 ] += stood.position.x;
		middle [ 1 ] += stood.position.y;
		middle [ 2 ] += stood.position.z;
		moving.push ( id );

	}

	if ( moving.empty ( ) ) {

		out.message = stock::text ( "there is nothing selected to group" );

		return false;

	}

	stock::lines_writer named;
	const char* name = given.get ( "name" ) && given.get ( "name" ) [ 0 ] ? given.get ( "name" ) : "Group";

	stock::lines_text ( named, name );

	uint64_t group = journal_create ( *at.doc );
	stock::text quoted ( named.out.get ( ), named.out.size ( ) );
	world::placed_transform place;

	for ( int32_t i = 0; i < 3; i++ )
		middle [ i ] /= static_cast < double > ( moving.count ( ) );

	place.position = { middle [ 0 ], middle [ 1 ], middle [ 2 ] };

	if ( !journal_set ( *at.doc, group, "name.value", quoted.starts ( " " ) ? quoted.part ( 1, quoted.size ( ) - 1 ).get ( ) : quoted.get ( ) ) || !journal_set ( *at.doc, group, "position.value", "0 0 0" ) )
		return false;

	if ( shared && common.valid ( ) && !journal_move ( *at.doc, group, world::scene_key ( in, common ), 0 ) )
		return false;

	if ( !actions_keep_place ( *at.doc, group, place ) )
		return false;

	for ( int32_t i = 0; i < moving.count ( ); i++ ) {

		world::placed_transform stood = play::drawing_place ( in, journal_entity ( *at.doc, moving [ i ] ) );

		if ( !journal_move ( *at.doc, moving [ i ], group, i ) || !actions_keep_place ( *at.doc, moving [ i ], stood ) )
			return false;

	}

	at.selection.clear ( );
	at.selection.push ( group );
	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( group ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "grouped " ).number ( moving.count ( ) ).add ( moving.count ( ) == 1 ? " entity" : " entities" ).get ( ) );

	return true;

}