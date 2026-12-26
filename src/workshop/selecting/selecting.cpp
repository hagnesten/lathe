#include "workshop/selecting/selecting.h"
#include "workshop/naming/naming.h"
#include "workshop/resting/resting.h"
#include "workshop/raising/raising.h"
#include "play/drawing/drawing.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/quaternions/quaternions.h"
#include "world/lines/lines.h"
#include "stock/formats/lines/lines.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::selecting_register ( action_registry& registry ) {

	const argument_row type = { .name = "type", .tip = "The component", .required = true };
	const action_row rows [ ] = {
		{
			.name = "selection_set",
			.title = "Select entities",
			.description = "Selects one or more entities at once, the last as the one the inspector and handles show; none clears the selection.",
			.keywords = "select pick choose many several multiple",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = selecting_set,
			.arguments = { { .name = "ids", .tip = "The entities, as @id split by spaces or commas; empty for none" } }
		},
		{
			.name = "selection_destroy",
			.title = "Destroy selected entities",
			.description = "Destroys every selected entity as one step, children before their parents. An entity with a child that is not selected is refused before anything is destroyed.",
			.menu = "Entity/Destroy selected",
			.keywords = "delete remove many several all selected",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_SELECTION,
			.run = selecting_destroy
		},
		{
			.name = "selection_group",
			.title = "Group selected entities",
			.description = "Makes an entity in the middle of the selected ones and moves them under it, each staying where it stands, as one step. The group goes under the selected ones' parent when they share one, and is selected.",
			.menu = "Entity/Group",
			.shortcut = "Ctrl+G",
			.keywords = "group parent folder empty organize gather",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_SELECTION,
			.run = selecting_group,
			.arguments = { { .name = "name", .tip = "The group's name", .fallback = "Group" } }
		},
		{
			.name = "selection_field_set",
			.title = "Set field on selected",
			.description = "Sets one field on every selected entity as one step, adding its component where it is missing. With part=, only that part of a vector or color changes, each entity keeping its other parts.",
			.keywords = "set field value many several all selected multi edit",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_SELECTION,
			.run = selecting_field,
			.arguments = {
				{ .name = "field", .tip = "The field, as type.field", .required = true },
				{ .name = "values", .tip = "The field's values as in scene files, or the one part's value", .required = true },
				{ .name = "part", .kind = argument_kind::WHOLE, .tip = "Which part to set, counted from nought; left out, the whole field", .fallback = "-1", .least = -1.0 }
			}
		},
		{
			.name = "selection_nudge",
			.title = "Nudge selected",
			.description = "Moves every selected entity by the same distance in the world, as one step. A child whose parent is selected too moves with it once.",
			.keywords = "move shift offset arrow keys step",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_SELECTION,
			.run = selecting_nudge,
			.arguments = {
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Units along the world's X", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Units along the world's Y", .fallback = "0" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Units along the world's Z", .fallback = "0" }
			}
		},
		{
			.name = "selection_component_add",
			.title = "Add component to selected",
			.description = "Adds a component to every selected entity that does not have it, as one step.",
			.keywords = "add component many several all selected",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_SELECTION,
			.run = selecting_add,
			.arguments = { type }
		},
		{
			.name = "selection_component_remove",
			.title = "Remove component from selected",
			.description = "Removes a component from every selected entity that has it, as one step.",
			.keywords = "remove component many several all selected",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_SELECTION,
			.run = selecting_remove,
			.arguments = { type }
		}
	};

	actions_rows ( registry, rows );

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
	stock::text whole ( given.get ( "field" ) );
	stock::text values ( given.get ( "values" ) );
	int64_t part = -1;
	int32_t dot = whole.find ( "." );
	int32_t type = dot > 0 ? journal_type ( *at.doc, whole.part ( 0, dot ).get ( ) ) : TYPES_NONE;
	stock::text name = whole.part ( dot + 1, whole.size ( ) - dot - 1 );
	world::field_record slot;
	int32_t item = 0;
	bool found = world::types_field ( in.types, type, name, slot ) || world::types_listed ( in.types, type, name, item );
	stock::text said;
	int32_t set = 0;

	stock::scan_number ( given.get ( "part" ), stock::length ( given.get ( "part" ) ), part );

	if ( !found ) {

		out.message = stock::writer ( ).add ( "there is no field " ).add ( whole ).take ( );

		return false;

	}

	for ( uint64_t id : at.selection ) {

		world::entity one = journal_entity ( *at.doc, id );
		stock::text line = values;

		if ( !one.valid ( ) )
			continue;

		if ( part >= 0 ) {

			stock::lines_writer written;

			if ( !world::scene_write_named ( in, one, type, name, written ) )
				continue;

			stock::text now ( written.out.get ( ), written.out.size ( ) );

			line = selecting_part ( now.starts ( " " ) ? now.part ( 1, now.size ( ) - 1 ) : now, static_cast < int32_t > ( part ), values );

			if ( line.empty ( ) ) {

				out.message = stock::writer ( ).add ( whole ).add ( " has no part " ).number ( part ).take ( );

				return false;

			}

		}

		if ( !resting_set ( at, id, whole.get ( ), line.get ( ), said ) )
			return false;

		set++;

	}

	out.message = stock::writer ( ).add ( "set " ).add ( whole ).add ( " on " ).number ( set ).add ( set == 1 ? " entity" : " entities" ).take ( );

	return true;

}

bool workshop::selecting_nudge ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	const char* names [ 3 ] = { "x", "y", "z" };
	double by [ 3 ] = { };
	stock::text said;
	int32_t moved = 0;

	for ( int32_t a = 0; a < 3; a++ )
		stock::scan_real ( given.get ( names [ a ] ), stock::length ( given.get ( names [ a ] ) ), by [ a ] );

	for ( uint64_t id : at.selection ) {

		world::entity one = journal_entity ( *at.doc, id );

		if ( !one.valid ( ) || selecting_under ( in, one, at.selection ) )
			continue;

		world::entity above = world::hierarchy_parent ( in, one );
		world::placed_transform parent = above.valid ( ) ? play::drawing_place ( in, above ) : world::placed_transform ( );
		world::placed_transform local = world::transforms_local ( in, one );
		stock::vector3 inner = stock::rotate ( stock::conjugate ( parent.rotation ), { static_cast < float > ( by [ 0 ] ), static_cast < float > ( by [ 1 ] ), static_cast < float > ( by [ 2 ] ) } );
		const double starts [ 3 ] = { local.position.x, local.position.y, local.position.z };
		const float moves [ 3 ] = { inner.x, inner.y, inner.z };
		const float sizes [ 3 ] = { parent.scale.x, parent.scale.y, parent.scale.z };
		bool flat = world::world_has ( in, one, in.types.position_2d );
		stock::writer line;

		for ( int32_t a = 0; a < ( flat ? 2 : 3 ); a++ )
			line.add ( a > 0 ? " " : "" ).fixed ( starts [ a ] + static_cast < double > ( sizes [ a ] != 0.0f ? moves [ a ] / sizes [ a ] : moves [ a ] ), 3 );

		if ( !resting_set ( at, id, flat ? "position_2d.value" : "position.value", line.get ( ), said ) )
			return false;

		moved++;

	}

	out.message = stock::writer ( ).add ( "moved " ).number ( moved ).add ( moved == 1 ? " entity by " : " entities by " ).real ( by [ 0 ] ).add ( " " ).real ( by [ 1 ] ).add ( " " ).real ( by [ 2 ] ).take ( );

	return true;

}

bool workshop::selecting_add ( action_context& at, const action_values& given, action_result& out ) {

	const char* name = given.get ( "type" );
	int32_t type = journal_type ( *at.doc, name );
	int32_t added = 0;

	if ( type == TYPES_NONE ) {

		out.message = stock::writer ( ).add ( "there is no component " ).add ( name ).take ( );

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

	out.message = stock::writer ( ).add ( "added " ).add ( name ).add ( " to " ).number ( added ).add ( added == 1 ? " entity" : " entities" ).take ( );

	return true;

}

bool workshop::selecting_remove ( action_context& at, const action_values& given, action_result& out ) {

	const char* name = given.get ( "type" );
	int32_t type = journal_type ( *at.doc, name );
	int32_t removed = 0;

	if ( type == TYPES_NONE ) {

		out.message = stock::writer ( ).add ( "there is no component " ).add ( name ).take ( );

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

	out.message = stock::writer ( ).add ( "removed " ).add ( name ).add ( " from " ).number ( removed ).add ( removed == 1 ? " entity" : " entities" ).take ( );

	return true;

}

bool workshop::selecting_ids ( const action_context& at, const action_values& given, stock::list < uint64_t >& out, action_result& result ) {

	stock::text typed ( given.get ( "ids" ) );
	int32_t from = 0;

	out.clear ( );

	for ( int32_t i = 0; i <= typed.size ( ); i++ ) {

		if ( i < typed.size ( ) && typed [ i ] != ' ' && typed [ i ] != ',' )
			continue;

		if ( i > from ) {

			stock::text word = typed.part ( from, i - from );
			uint64_t id = actions_id ( word.get ( ) );

			if ( !id || !journal_entity ( *at.doc, id ).valid ( ) ) {

				result.message = stock::writer ( ).add ( "there is no entity " ).add ( word ).add ( " in the document" ).take ( );

				return false;

			}

			if ( out.find ( id ) < 0 )
				out.push ( id );

		}

		from = i + 1;

	}

	if ( out.empty ( ) )
		out = at.selection;

	if ( out.empty ( ) ) {

		result.message = stock::text ( "select entities first, or name them with ids" );

		return false;

	}

	return true;

}

bool workshop::selecting_set ( action_context& at, const action_values& given, action_result& out ) {

	stock::text typed ( given.get ( "ids" ) );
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

				out.message = stock::writer ( ).add ( "there is no entity " ).add ( word ).add ( " in the document" ).take ( );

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
	out.message = ids.empty ( ) ? stock::text ( "nothing selected" ) : stock::writer ( ).number ( ids.count ( ) ).add ( ids.count ( ) == 1 ? " entity selected" : " entities selected" ).take ( );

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

	for ( uint64_t id : left )
		if ( !raising_clear ( *at.doc, id ) )
			return false;

	for ( uint64_t id : left ) {

		world::entity one = journal_entity ( *at.doc, id );
		int32_t count = one.valid ( ) ? world::hierarchy_children ( in, one, children ) : 0;

		for ( int32_t c = 0; c < count; c++ ) {

			if ( left.find ( world::scene_key ( in, children [ c ] ) ) < 0 ) {

				out.message = stock::writer ( ).add ( naming_title ( in, one ) ).add ( " has a child that is not selected; select it too or move it out first" ).take ( );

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
	out.message = stock::writer ( ).add ( "destroyed " ).number ( destroyed ).add ( destroyed == 1 ? " entity" : " entities" ).take ( );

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
	out.value = stock::writer ( ).letter ( '@' ).natural ( group ).take ( );
	out.message = stock::writer ( ).add ( "grouped " ).number ( moving.count ( ) ).add ( moving.count ( ) == 1 ? " entity" : " entities" ).take ( );

	return true;

}