#include "workshop/hiding/hiding.h"
#include "workshop/journal/journal.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "os/files/files/files.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool workshop::hiding_under ( const stock::list < uint64_t >& ids, const world::world& in, world::entity one ) {

	if ( ids.empty ( ) )
		return false;

	for ( world::entity at = one; at.valid ( ); at = world::hierarchy_parent ( in, at ) )
		if ( ids.find ( world::scene_key ( in, at ) ) >= 0 )
			return true;

	return false;

}

bool workshop::hiding_tagged ( const stock::list < stock::text >& layers, const world::world& in, world::entity one ) {

	if ( layers.empty ( ) )
		return false;

	int32_t types [ HIDING_LAYERS_MOST ] = { };
	int32_t count = 0;

	for ( const stock::text& name : layers ) {

		int32_t type = world::types_find ( in.types, name.get ( ) );

		if ( type >= 0 && count < HIDING_LAYERS_MOST )
			types [ count++ ] = type;

	}

	for ( world::entity at = one; count > 0 && at.valid ( ); at = world::hierarchy_parent ( in, at ) )
		for ( int32_t i = 0; i < count; i++ )
			if ( world::world_has ( in, at, types [ i ] ) )
				return true;

	return false;

}

bool workshop::hiding_hidden ( const hiding_state& state, const world::world& in, world::entity one ) {

	return hiding_under ( state.hidden, in, one ) || hiding_tagged ( state.hidden_layers, in, one );

}

bool workshop::hiding_locked ( const hiding_state& state, const world::world& in, world::entity one ) {

	return hiding_under ( state.locked, in, one ) || hiding_tagged ( state.locked_layers, in, one );

}

bool workshop::hiding_pickable ( const hiding_state& state, const world::world& in, world::entity one ) {

	if ( hiding_hidden ( state, in, one ) || hiding_locked ( state, in, one ) )
		return false;

	if ( state.pick_only.empty ( ) )
		return true;

	for ( const stock::text& name : state.pick_only ) {

		int32_t type = world::types_find ( in.types, name.get ( ) );

		if ( type >= 0 && world::world_has ( in, one, type ) )
			return true;

	}

	return false;

}

bool workshop::hiding_shown ( const void* given, const world::world& in, world::entity one ) {

	return !hiding_hidden ( *static_cast < const hiding_state* > ( given ), in, one );

}

void workshop::hiding_read ( const stock::text& folder, hiding_state& out ) {

	stock::list < uint8_t > bytes;
	stock::lines_document document;

	out = hiding_state ( );

	if ( folder.empty ( ) || os::file_load ( stock::path_join ( folder, HIDING_FILE ), bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) )
		return;

	if ( stock::lines_count ( document ) < 1 || !stock::lines_word_is ( document, 0, 0, "lathe" ) || !stock::lines_word_is ( document, 0, 1, "view" ) )
		return;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		bool hidden = stock::lines_word_is ( document, line, 0, "hidden" );
		bool locked = stock::lines_word_is ( document, line, 0, "locked" );
		stock::list < stock::text >* names = stock::lines_word_is ( document, line, 0, "pick" ) ? &out.pick_only : stock::lines_word_is ( document, line, 0, "hidden_layers" ) ? &out.hidden_layers : stock::lines_word_is ( document, line, 0, "locked_layers" ) ? &out.locked_layers : nullptr;

		for ( int32_t i = 1; i < stock::lines_tokens ( document, line ); i++ ) {

			const stock::lines_token* token = stock::lines_token_at ( document, line, i );

			if ( !token )
				continue;

			if ( ( hidden || locked ) && token->kind == stock::lines_kind::REFERENCE && token->reference != 0 )
				( hidden ? out.hidden : out.locked ).push ( token->reference );

			if ( names && token->kind == stock::lines_kind::TEXT && names->count ( ) < HIDING_LAYERS_MOST )
				names->push ( stock::text ( stock::lines_letters ( document, token ), token->text_size ) );

		}

	}

}

bool workshop::hiding_write ( const stock::text& folder, const hiding_state& state, stock::text& why ) {

	stock::lines_writer out;

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "view" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );

	if ( !state.hidden.empty ( ) ) {

		stock::lines_word ( out, "hidden" );

		for ( uint64_t id : state.hidden )
			stock::lines_reference ( out, id );

		stock::lines_end ( out );

	}

	if ( !state.locked.empty ( ) ) {

		stock::lines_word ( out, "locked" );

		for ( uint64_t id : state.locked )
			stock::lines_reference ( out, id );

		stock::lines_end ( out );

	}

	hiding_names ( out, "pick", state.pick_only );
	hiding_names ( out, "hidden_layers", state.hidden_layers );
	hiding_names ( out, "locked_layers", state.locked_layers );

	stock::text file = stock::path_join ( folder, HIDING_FILE );

	if ( os::file_replace ( file, out.out.get ( ), out.out.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( file ).get ( ) );

	return false;

}

void workshop::hiding_names ( stock::lines_writer& out, const char* word, const stock::list < stock::text >& names ) {

	if ( names.empty ( ) )
		return;

	stock::lines_word ( out, word );

	for ( const stock::text& name : names )
		stock::lines_text ( out, name.get ( ), name.size ( ) );

	stock::lines_end ( out );

}

void workshop::hiding_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;
	action_argument ids = actions_argument ( "ids", argument_kind::TEXT, "The entities, as @id split by spaces or commas; the selection when left out", false, "" );
	action_argument hidden = actions_argument ( "hidden", argument_kind::CHOICE, "toggle hides them unless all are hidden already", false, "toggle" );
	action_argument locked = actions_argument ( "locked", argument_kind::CHOICE, "toggle locks them unless all are locked already", false, "toggle" );
	action_argument components = actions_argument ( "components", argument_kind::TEXT, "Component names split by spaces; only entities with one of them can be picked in the scene views; empty picks everything", false, "" );
	const char* choices [ 3 ] = { "toggle", "true", "false" };

	for ( const char* one : choices ) {

		hidden.choices.push ( stock::text ( one ) );
		locked.choices.push ( stock::text ( one ) );

	}

	made.journaled = false;
	made.needs = ACTION_NEEDS_DOCUMENT;
	made.arguments.push ( ids );
	made.arguments.push ( hidden );
	made.name = stock::text ( "entity_hide" );
	made.title = stock::text ( "Hide in the scene views" );
	made.description = stock::text ( "Hides entities and their children in the scene views, so they are neither drawn nor picked there; the game still draws them. Kept with the project." );
	made.menu = stock::text ( "Edit/Hide" );
	made.shortcut = stock::text ( "H" );
	made.keywords = stock::text ( "hide show visibility eye invisible scene view" );
	made.run = hiding_hide;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( ids );
	made.arguments.push ( locked );
	made.name = stock::text ( "entity_lock" );
	made.title = stock::text ( "Lock in the scene views" );
	made.description = stock::text ( "Locks entities and their children, so clicks and boxes in the scene views pass through them; they can still be picked in the hierarchy. Kept with the project." );
	made.menu = stock::text ( "Edit/Lock" );
	made.shortcut = stock::text ( "L" );
	made.keywords = stock::text ( "lock unlock pick pickable freeze select" );
	made.run = hiding_lock;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "view_show_all" );
	made.title = stock::text ( "Show all" );
	made.description = stock::text ( "Shows every hidden entity and layer in the scene views again; locks stay." );
	made.menu = stock::text ( "Edit/Show all" );
	made.shortcut = stock::text ( "Shift+H" );
	made.keywords = stock::text ( "show unhide reveal visibility all" );
	made.run = hiding_show_all;
	actions_register ( registry, made, why );

	made.arguments.push ( components );
	made.name = stock::text ( "pick_filter" );
	made.title = stock::text ( "Pick only" );
	made.description = stock::text ( "Lets clicks and boxes in the scene views pick only entities that have one of the named components, such as mesh_3d or shape_2d; empty picks everything again." );
	made.menu = stock::text ( );
	made.shortcut = stock::text ( );
	made.keywords = stock::text ( "pick filter select only components type" );
	made.run = hiding_filter;
	actions_register ( registry, made, why );

}

bool workshop::hiding_ids ( action_context& at, const action_values& given, stock::list < uint64_t >& out, action_result& result ) {

	stock::text typed ( given.get ( "ids" ) ? given.get ( "ids" ) : "" );
	int32_t from = 0;

	out.clear ( );

	if ( !at.hiding ) {

		result.message = stock::text ( "there are no scene views here" );

		return false;

	}

	for ( int32_t i = 0; i <= typed.size ( ); i++ ) {

		if ( i < typed.size ( ) && typed [ i ] != ' ' && typed [ i ] != ',' )
			continue;

		if ( i > from ) {

			stock::text word = typed.part ( from, i - from );
			uint64_t id = actions_id ( word.get ( ) );

			if ( !id || !journal_entity ( *at.doc, id ).valid ( ) ) {

				result.message = stock::text ( stock::writer ( ).add ( "there is no entity " ).add ( word ).add ( " in the document" ).get ( ) );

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

bool workshop::hiding_keep ( action_context& at, action_result& out ) {

	stock::text why;

	if ( at.game && !hiding_write ( at.game->folder, *at.hiding, why ) ) {

		out.message = why;

		return false;

	}

	return true;

}

bool workshop::hiding_hide ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < uint64_t > ids;
	const char* wanted = given.get ( "hidden" );

	if ( !hiding_ids ( at, given, ids, out ) )
		return false;

	bool all = true;

	for ( uint64_t id : ids )
		all = all && at.hiding->hidden.find ( id ) >= 0;

	bool hide = wanted && stock::text ( wanted ) == "true" ? true : wanted && stock::text ( wanted ) == "false" ? false : !all;

	for ( uint64_t id : ids ) {

		int32_t at_index = at.hiding->hidden.find ( id );

		if ( hide && at_index < 0 )
			at.hiding->hidden.push ( id );
		else if ( !hide && at_index >= 0 )
			at.hiding->hidden.remove ( at_index );

	}

	if ( !hiding_keep ( at, out ) )
		return false;

	out.message = stock::text ( stock::writer ( ).number ( ids.count ( ) ).add ( ids.count ( ) == 1 ? " entity " : " entities " ).add ( hide ? "hidden in the scene views" : "shown in the scene views" ).get ( ) );

	return true;

}

bool workshop::hiding_lock ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < uint64_t > ids;
	const char* wanted = given.get ( "locked" );

	if ( !hiding_ids ( at, given, ids, out ) )
		return false;

	bool all = true;

	for ( uint64_t id : ids )
		all = all && at.hiding->locked.find ( id ) >= 0;

	bool lock = wanted && stock::text ( wanted ) == "true" ? true : wanted && stock::text ( wanted ) == "false" ? false : !all;

	for ( uint64_t id : ids ) {

		int32_t at_index = at.hiding->locked.find ( id );

		if ( lock && at_index < 0 )
			at.hiding->locked.push ( id );
		else if ( !lock && at_index >= 0 )
			at.hiding->locked.remove ( at_index );

	}

	if ( !hiding_keep ( at, out ) )
		return false;

	out.message = stock::text ( stock::writer ( ).number ( ids.count ( ) ).add ( ids.count ( ) == 1 ? " entity " : " entities " ).add ( lock ? "locked" : "unlocked" ).get ( ) );

	return true;

}

bool workshop::hiding_show_all ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.hiding ) {

		out.message = stock::text ( "there are no scene views here" );

		return false;

	}

	int32_t count = at.hiding->hidden.count ( );
	int32_t layers = at.hiding->hidden_layers.count ( );

	at.hiding->hidden.clear ( );
	at.hiding->hidden_layers.clear ( );

	if ( !hiding_keep ( at, out ) )
		return false;

	stock::writer said;

	said.add ( "showing " ).number ( count ).add ( count == 1 ? " hidden entity" : " hidden entities" );

	if ( layers > 0 )
		said.add ( " and " ).number ( layers ).add ( layers == 1 ? " hidden layer" : " hidden layers" );

	out.message = stock::text ( said.get ( ) );

	return true;

}

bool workshop::hiding_filter ( action_context& at, const action_values& given, action_result& out ) {

	stock::text typed ( given.get ( "components" ) ? given.get ( "components" ) : "" );
	stock::list < stock::text > names;
	int32_t from = 0;

	if ( !at.hiding ) {

		out.message = stock::text ( "there are no scene views here" );

		return false;

	}

	for ( int32_t i = 0; i <= typed.size ( ); i++ ) {

		if ( i < typed.size ( ) && typed [ i ] != ' ' && typed [ i ] != ',' )
			continue;

		if ( i > from ) {

			stock::text name = typed.part ( from, i - from );

			if ( at.doc && at.doc->in && world::types_find ( at.doc->in->types, name.get ( ) ) < 0 ) {

				out.message = stock::text ( stock::writer ( ).add ( "there is no component named " ).add ( name ).get ( ) );

				return false;

			}

			names.push ( name );

		}

		from = i + 1;

	}

	at.hiding->pick_only = names;

	if ( !hiding_keep ( at, out ) )
		return false;

	out.message = names.empty ( ) ? stock::text ( "the scene views pick everything" ) : stock::text ( stock::writer ( ).add ( "the scene views pick only entities with " ).add ( typed ).get ( ) );

	return true;

}