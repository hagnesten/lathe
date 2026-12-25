#include "workshop/enlisting/enlisting.h"
#include "workshop/building/building.h"
#include "workshop/journal/journal.h"
#include "workshop/kits/kits.h"
#include "input/maps/maps.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::enlisting_register ( action_registry& registry ) {

	const argument_row kind = { .name = "kind", .kind = argument_kind::CHOICE, .tip = "How it is seen and moved: through its eyes, from behind, in a car, from the side in 2D, or from above in 2D", .required = true, .choices = "first_person third_person driving platformer top_down" };

	const action_row rows [ ] = {
		{
			.name = "player_add",
			.title = "Add player",
			.description = "Adds a player that already moves, with its camera, its controls and its code. The code goes into a folder of its own in the game's module and is the project's to change. The player appears once the code is built.",
			.menu = "Entity/Player",
			.keywords = "player character first person third person driving car platformer top down camera walk look jump controller",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED,
			.run = enlisting_add,
			.arguments = { kind }
		},
		{
			.name = "player_place",
			.title = "Place player",
			.description = "Puts a player into the scene whose code the game already has. player_add calls it by itself. It is one step.",
			.keywords = "player character camera place spawn",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = enlisting_place,
			.arguments = { kind }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::enlisting_add ( action_context& at, const action_values& given, action_result& out ) {

	const starter_kit* kit = enlisting_kit ( given, out );
	bindings_edit edit;

	if ( !kit )
		return false;

	if ( enlisting_known ( *at.doc, *kit ) )
		return enlisting_place ( at, given, out );

	if ( at.game->module.empty ( ) ) {

		out.message = stock::text ( "the project has no code folder; set one in the project settings first" );

		return false;

	}

	stock::text parts = enlisting_named ( kit->parts, *kit );

	if ( !bindings_open ( at, edit, out.message ) || !enlisting_controls ( edit, *kit, parts, out.message ) )
		return false;

	if ( !bindings_store ( at, edit, "Add player", out ) || !enlisting_code ( at, *kit, parts, out ) )
		return false;

	if ( at.player_wanted )
		*at.player_wanted = stock::text ( kit->key );

	action_result built;

	building_ask ( at, false, built );

	out.value = stock::text ( kit->key );
	out.message = stock::writer ( ).add ( "added the code in " ).add ( kit->key ).add ( "; the player appears once it is built" ).take ( );

	return true;

}

bool workshop::enlisting_place ( action_context& at, const action_values& given, action_result& out ) {

	const starter_kit* kit = enlisting_kit ( given, out );
	stock::list < uint64_t > from;
	stock::list < uint64_t > made;
	enlisting_line line;
	int32_t next = 0;

	if ( !kit )
		return false;

	if ( !enlisting_known ( *at.doc, *kit ) ) {

		out.message = stock::text ( "the game's code does not have this player yet; player_add adds it" );

		return false;

	}

	while ( enlisting_read ( *kit, next, line ) ) {

		if ( !enlisting_player ( *kit, line.id ) )
			continue;

		uint64_t twin = enlisting_twin ( from, made, line.id );

		if ( !twin ) {

			twin = journal_create ( *at.doc );
			from.push ( line.id );
			made.push ( twin );

		}

	}

	next = 0;

	while ( enlisting_read ( *kit, next, line ) ) {

		uint64_t twin = enlisting_twin ( from, made, line.id );

		if ( !twin || line.field.empty ( ) )
			continue;

		stock::text values = line.values;

		if ( values.starts ( "@" ) )
			values = stock::writer ( ).letter ( '@' ).natural ( enlisting_twin ( from, made, actions_id ( values.get ( ) ) ) ).take ( );

		if ( line.field == "parent.entity" ) {

			if ( !journal_move ( *at.doc, twin, actions_id ( values.get ( ) ), 0 ) )
				return false;

		} else if ( !journal_set ( *at.doc, twin, line.field.get ( ), values.get ( ) ) ) {

			return false;

		}

		bool camera = line.field.starts ( "camera_3d." ) || line.field.starts ( "camera_2d." );

		if ( camera && !journal_set ( *at.doc, twin, "shot.rank", "1" ) )
			return false;

	}

	uint64_t player = enlisting_twin ( from, made, kit->player );

	at.selection.clear ( );
	at.selection.push ( player );
	out.value = stock::writer ( ).letter ( '@' ).natural ( player ).take ( );
	out.message = stock::text ( "added the player; press Play to move it" );

	return true;

}

const workshop::starter_kit* workshop::enlisting_kit ( const action_values& given, action_result& out ) {

	const starter_kit* kit = kits_find ( stock::text ( given.get ( "kind" ) ) );

	if ( !kit )
		out.message = stock::writer ( ).add ( "a player is one of " ).add ( kits_keys ( ) ).take ( );

	return kit;

}

bool workshop::enlisting_known ( const document& doc, const starter_kit& kit ) {

	return journal_type ( doc, stock::writer ( ).add ( kit.key ).add ( "::player" ).take ( ).get ( ) ) != TYPES_NONE;

}

bool workshop::enlisting_controls ( bindings_edit& edit, const starter_kit& kit, stock::text& parts, stock::text& why ) {

	input::action_map wanted;

	if ( !input::maps_read ( kit.actions, stock::length ( kit.actions ), wanted, why ) )
		return false;

	for ( input::action& one : wanted.actions ) {

		int32_t found = input::actions_find ( edit.made, one.name.get ( ) );
		bool button = one.kind == input::action_kind::BUTTON;
		int32_t bit = one.bit;

		if ( found == ACTIONS_NONE && !button )
			for ( int32_t i = 0; i < edit.made.actions.count ( ); i++ )
				if ( edit.made.actions [ i ].target == one.target )
					found = i;

		if ( found == ACTIONS_NONE ) {

			if ( button && !bindings_use ( edit.made, "", one, why ) )
				return false;

			one.context = 0;
			found = edit.made.actions.count ( );
			edit.made.actions.push ( one );

		}

		const input::action& used = edit.made.actions [ found ];

		if ( used.kind != one.kind || used.target != one.target || used.target == input::action_target::NONE ) {

			why = stock::writer ( ).add ( "the project's action " ).add ( used.name ).add ( " is used for something else; rename it in the Input view first" ).take ( );

			return false;

		}

		if ( !button )
			continue;

		stock::writer before;
		stock::writer after;

		for ( int32_t i = 0; i < one.name.size ( ); i++ ) {

			char letter = one.name [ i ];
			char large = letter >= 'a' && letter <= 'z' ? static_cast < char > ( letter - 'a' + 'A' ) : letter;

			before.letter ( large );
			after.letter ( large );

		}

		before.add ( " = " ).natural ( 1ull << bit );
		after.add ( " = " ).natural ( 1ull << used.bit );
		parts = enlisting_swap ( parts, before.get ( ), after.get ( ) );

	}

	return true;

}

bool workshop::enlisting_code ( action_context& at, const starter_kit& kit, const stock::text& parts, action_result& out ) {

	stock::text folder = stock::path_join ( project_path ( *at.game, at.game->module ), kit.key );

	return enlisting_file ( at, stock::path_join ( folder, "parts/parts.h" ), parts, out.message )
		&& enlisting_file ( at, stock::path_join ( folder, "rules/rules.h" ), enlisting_named ( kit.header, kit ), out.message )
		&& enlisting_file ( at, stock::path_join ( folder, "rules/rules.cpp" ), enlisting_named ( kit.rules, kit ), out.message );

}

bool workshop::enlisting_file ( action_context& at, const stock::text& path, const stock::text& letters, stock::text& why ) {

	if ( os::file_exists ( path ) )
		return true;

	if ( journal_file ( *at.doc, path.get ( ), stock::text ( ), letters, enlisting_write, "Add player" ) )
		return true;

	why = at.doc->problem;

	return false;

}

bool workshop::enlisting_write ( const stock::text& path, const stock::text& letters, stock::text& why ) {

	stock::text leaf = stock::path_parent ( path );
	stock::text folder = stock::path_parent ( leaf );

	if ( letters.empty ( ) ) {

		if ( os::file_remove ( path ) != os::file_error::NONE ) {

			why = stock::writer ( ).add ( "cannot remove " ).add ( path ).take ( );

			return false;

		}

		if ( os::folder_remove ( leaf ) == os::file_error::NONE )
			os::folder_remove ( folder );

		return true;

	}

	return starter_folder ( folder, why ) && starter_folder ( leaf, why ) && starter_write ( path, letters.get ( ), why );

}

stock::text workshop::enlisting_named ( const char* letters, const starter_kit& kit ) {

	stock::text owner = stock::writer ( ).add ( kit.key ).add ( "::" ).take ( );
	stock::text space = stock::writer ( ).add ( "namespace " ).add ( kit.key ).take ( );
	stock::text parts = stock::writer ( ).add ( "\"" ).add ( kit.key ).add ( "/parts/" ).take ( );
	stock::text rules = stock::writer ( ).add ( "\"" ).add ( kit.key ).add ( "/rules/" ).take ( );
	stock::text systems = stock::writer ( ).add ( kit.key ).letter ( '_' ).take ( );
	stock::text made = enlisting_swap ( stock::text ( letters ), "game::", owner.get ( ) );

	made = enlisting_swap ( made, "rules_", systems.get ( ) );

	made = enlisting_swap ( made, "namespace game", space.get ( ) );
	made = enlisting_swap ( made, "\"parts/", parts.get ( ) );

	return enlisting_swap ( made, "\"rules/", rules.get ( ) );

}

stock::text workshop::enlisting_swap ( const stock::text& in, const char* from, const char* to ) {

	stock::writer out;
	int32_t size = stock::length ( from );
	int32_t at = 0;
	int32_t found = in.find ( from );

	while ( found >= 0 ) {

		out.add ( in.get ( ) + at, found - at ).add ( to );
		at = found + size;
		found = in.find ( from, at );

	}

	out.add ( in.get ( ) + at, in.size ( ) - at );

	return out.take ( );

}

bool workshop::enlisting_read ( const starter_kit& kit, int32_t& at, enlisting_line& out ) {

	const char* from = kit.scene;

	while ( from [ at ] && from [ at ] != '@' ) {

		while ( from [ at ] && from [ at ] != '\n' )
			at++;

		at += from [ at ] ? 1 : 0;

	}

	if ( !from [ at ] )
		return false;

	int32_t first = at;

	while ( from [ at ] && from [ at ] != ' ' && from [ at ] != '\n' )
		at++;

	out.id = actions_id ( stock::text ( from + first, at - first ).get ( ) );

	int32_t second = from [ at ] == ' ' ? at + 1 : at;

	at = second;

	while ( from [ at ] && from [ at ] != ' ' && from [ at ] != '\n' )
		at++;

	stock::text field ( from + second, at - second );
	int32_t third = from [ at ] == ' ' ? at + 1 : at;

	at = third;

	while ( from [ at ] && from [ at ] != '\n' )
		at++;

	out.field = field == "entity" ? stock::text ( ) : enlisting_named ( field.get ( ), kit );
	out.values = stock::text ( from + third, at - third );
	at += from [ at ] ? 1 : 0;

	return true;

}

bool workshop::enlisting_player ( const starter_kit& kit, uint64_t id ) {

	return id && id < 64 && ( kit.members >> id & 1u ) != 0;

}

uint64_t workshop::enlisting_twin ( const stock::list < uint64_t >& from, const stock::list < uint64_t >& made, uint64_t id ) {

	for ( int32_t i = 0; i < from.count ( ); i++ )
		if ( from [ i ] == id )
			return made [ i ];

	return 0;

}