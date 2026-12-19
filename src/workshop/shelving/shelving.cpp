#include "workshop/shelving/shelving.h"
#include "workshop/journal/journal.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text workshop::shelving_folder ( const action_context& at ) {

	if ( !at.game || at.game->folder.empty ( ) || !at.doc )
		return stock::text ( );

	stock::text stem = stock::path_stem ( at.doc->name );

	return stock::path_join ( stock::path_join ( at.game->folder, SHELVING_FOLDER ), stem.empty ( ) ? stock::text ( "untitled" ) : stem );

}

bool workshop::shelving_name_fine ( const stock::text& name, stock::text& why ) {

	bool fine = !name.empty ( ) && name.size ( ) <= SHELVING_NAME_MOST && name [ 0 ] != ' ' && name [ name.size ( ) - 1 ] != ' ';

	for ( int32_t i = 0; fine && i < name.size ( ); i++ ) {

		char one = name [ i ];

		fine = ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || ( one >= '0' && one <= '9' ) || one == ' ' || one == '-' || one == '_';

	}

	if ( !fine )
		why = stock::text ( "a state's name is 1 to 64 letters, digits, spaces, dashes or underscores, with no space at either end" );

	return fine;

}

void workshop::shelving_list ( const stock::text& folder, stock::list < shelved_state >& out ) {

	stock::list < os::folder_entry > entries;

	out.clear ( );

	if ( folder.empty ( ) || os::folder_list ( folder, entries ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& entry : entries ) {

		if ( entry.folder || !( stock::path_extension ( entry.name ) == SHELVING_KIND ) )
			continue;

		shelved_state made;

		made.name = stock::path_stem ( entry.name );
		made.modified = entry.modified;
		out.push ( stock::move ( made ) );

	}

	stock::sort_stable ( out, [ ] ( const shelved_state& a, const shelved_state& b ) {

		return a.modified > b.modified || ( a.modified == b.modified && a.name < b.name );

	} );

}

stock::text workshop::shelving_scene_text ( const document& doc ) {

	stock::lines_writer out;

	if ( doc.in )
		world::scenes_save ( *doc.in, doc.scene, out );

	return stock::text ( out.out.get ( ), out.out.size ( ) );

}

bool workshop::shelving_load ( const stock::text& folder, const stock::text& name, stock::list < compared_entity >& out, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::text file = stock::path_join ( folder, stock::text ( stock::writer ( ).add ( name ).add ( SHELVING_EXTENSION ).get ( ) ) );

	if ( folder.empty ( ) || os::file_load ( file, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "there is no state named " ).add ( name ).add ( " for this scene" ).get ( ) );

		return false;

	}

	comparing_split ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out );

	return true;

}

bool workshop::shelving_refresh ( action_context& at, stock::text& why ) {

	stock::list < compared_entity > saved;
	stock::list < compared_entity > now;

	if ( !at.shelving || !at.doc || at.shelving->compared.empty ( ) )
		return false;

	if ( !shelving_load ( shelving_folder ( at ), at.shelving->compared, saved, why ) ) {

		at.shelving->compared = stock::text ( );
		at.shelving->differences.clear ( );

		return false;

	}

	stock::text current = shelving_scene_text ( *at.doc );

	comparing_split ( current.get ( ), current.size ( ), now );
	comparing_scenes ( saved, now, at.shelving->differences );
	at.shelving->compared_at = at.doc->at;
	at.shelving->compared_steps = at.doc->steps.count ( );

	return true;

}

int32_t workshop::shelving_depth ( const world::world& in, world::entity one ) {

	int32_t depth = 0;

	for ( world::entity up = world::hierarchy_parent ( in, one ); up.valid ( ) && depth < 1024; up = world::hierarchy_parent ( in, up ) )
		depth++;

	return depth;

}

bool workshop::shelving_push ( document& doc, journal_op& op ) {

	if ( op.before == op.after )
		return true;

	if ( !journal_apply ( doc, op, true ) )
		return false;

	doc.pending.ops.push ( stock::move ( op ) );

	return true;

}

void workshop::shelving_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;
	action_argument name = actions_argument ( "name", argument_kind::TEXT, "The state's name: letters, digits, spaces, dashes and underscores", true, "" );

	made.journaled = false;
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT;
	made.arguments.push ( name );
	made.name = stock::text ( "state_save" );
	made.title = stock::text ( "Save state of the scene" );
	made.description = stock::text ( "Keeps the open scene as it is now under a name, to compare with or go back to later; a state of the same name is replaced." );
	made.menu = stock::text ( "Edit/Save state" );
	made.keywords = stock::text ( "state snapshot save keep scene version checkpoint" );
	made.run = shelving_save;
	actions_register ( registry, made, why );

	made.name = stock::text ( "state_delete" );
	made.title = stock::text ( "Delete state" );
	made.description = stock::text ( "Deletes a saved state of the open scene." );
	made.menu = stock::text ( );
	made.keywords = stock::text ( "state snapshot delete remove forget" );
	made.run = shelving_delete;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The state to compare with; empty stops comparing", false, "" ) );
	made.name = stock::text ( "state_compare" );
	made.title = stock::text ( "Compare with state" );
	made.description = stock::text ( "Lists what differs between a saved state and the scene now: entities added and removed, and each component changed with its lines then and now. The list follows every change until stopped." );
	made.keywords = stock::text ( "state snapshot compare diff difference changes" );
	made.run = shelving_compare;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "state_list" );
	made.title = stock::text ( "List states" );
	made.description = stock::text ( "Lists the saved states of the open scene, newest first." );
	made.keywords = stock::text ( "state snapshot list saved" );
	made.run = shelving_states;
	actions_register ( registry, made, why );

	made.arguments.push ( name );
	made.arguments.push ( actions_argument ( "components", argument_kind::TEXT, "Component names split by spaces; only these are put back, on entities in both; empty puts back the whole scene", false, "" ) );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED;
	made.name = stock::text ( "state_restore" );
	made.title = stock::text ( "Restore state" );
	made.description = stock::text ( "Puts the open scene back as a saved state was, as one step that undoes: entities made, changed and destroyed, or only the named components." );
	made.keywords = stock::text ( "state snapshot restore revert go back load" );
	made.run = shelving_restore;
	actions_register ( registry, made, why );

}

bool workshop::shelving_ready ( action_context& at, action_result& out ) {

	if ( !at.shelving || !at.doc || !at.doc->in ) {

		out.message = stock::text ( "there is no scene open here" );

		return false;

	}

	if ( shelving_folder ( at ).empty ( ) ) {

		out.message = stock::text ( "states are kept in a project; open one first" );

		return false;

	}

	return true;

}

bool workshop::shelving_save ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) ? given.get ( "name" ) : "" );

	if ( !shelving_ready ( at, out ) || !shelving_name_fine ( name, out.message ) )
		return false;

	stock::text folder = shelving_folder ( at );
	stock::text states = stock::path_parent ( folder );

	os::folder_create ( stock::path_parent ( states ) );
	os::folder_create ( states );
	os::folder_create ( folder );

	stock::text text = shelving_scene_text ( *at.doc );
	stock::text file = stock::path_join ( folder, stock::text ( stock::writer ( ).add ( name ).add ( SHELVING_EXTENSION ).get ( ) ) );

	if ( os::file_replace ( file, text.get ( ), text.size ( ) ) != os::file_error::NONE ) {

		out.message = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( file ).get ( ) );

		return false;

	}

	stock::text ignored;

	at.shelving->listed_stale = true;

	if ( at.shelving->compared == name.get ( ) )
		shelving_refresh ( at, ignored );

	out.value = name;
	out.message = stock::text ( stock::writer ( ).add ( "saved the scene as state " ).add ( name ).get ( ) );

	return true;

}

bool workshop::shelving_states ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < shelved_state > found;
	stock::writer value;

	if ( !shelving_ready ( at, out ) )
		return false;

	shelving_list ( shelving_folder ( at ), found );

	for ( int32_t i = 0; i < found.count ( ); i++ )
		value.add ( i > 0 ? "\n" : "" ).add ( found [ i ].name );

	out.value = stock::text ( value.get ( ), value.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( found.count ( ) ).add ( found.count ( ) == 1 ? " state" : " states" ).get ( ) );

	return true;

}

bool workshop::shelving_compare ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) ? given.get ( "name" ) : "" );

	if ( !shelving_ready ( at, out ) )
		return false;

	if ( name.empty ( ) ) {

		at.shelving->compared = stock::text ( );
		at.shelving->differences.clear ( );
		out.message = stock::text ( "stopped comparing" );

		return true;

	}

	at.shelving->compared = name;

	if ( !shelving_refresh ( at, out.message ) )
		return false;

	int32_t count = at.shelving->differences.count ( );

	out.value = stock::text ( stock::writer ( ).number ( count ).get ( ) );
	out.message = stock::text ( stock::writer ( ).number ( count ).add ( count == 1 ? " difference from " : " differences from " ).add ( name ).get ( ) );

	return true;

}

bool workshop::shelving_restore ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) ? given.get ( "name" ) : "" );
	stock::text typed ( given.get ( "components" ) ? given.get ( "components" ) : "" );
	stock::list < compared_entity > saved;
	stock::list < stock::text > only;
	int32_t from = 0;

	if ( !shelving_ready ( at, out ) || !shelving_load ( shelving_folder ( at ), name, saved, out.message ) )
		return false;

	document& doc = *at.doc;
	world::world& in = *doc.in;

	for ( int32_t i = 0; i <= typed.size ( ); i++ ) {

		if ( i < typed.size ( ) && typed [ i ] != ' ' && typed [ i ] != ',' )
			continue;

		if ( i > from ) {

			stock::text one = typed.part ( from, i - from );

			if ( journal_type ( doc, one.get ( ) ) == TYPES_NONE ) {

				out.message = stock::text ( stock::writer ( ).add ( "there is no component named " ).add ( one ).add ( " kept in scenes" ).get ( ) );

				return false;

			}

			only.push ( one );

		}

		from = i + 1;

	}

	bool fine = true;

	journal_begin ( doc, stock::text ( stock::writer ( ).add ( "Restore state " ).add ( name ).get ( ) ).get ( ), at.actor.get ( ) );

	if ( !only.empty ( ) ) {

		for ( int32_t e = 0; fine && e < saved.count ( ); e++ ) {

			world::entity one = journal_entity ( doc, saved [ e ].id );

			for ( int32_t t = 0; fine && one.valid ( ) && t < only.count ( ); t++ ) {

				int32_t part = comparing_part ( saved [ e ], only [ t ].get ( ) );
				journal_op op;

				op.id = saved [ e ].id;
				op.type = only [ t ];
				op.before = journal_capture ( in, one, journal_type ( doc, only [ t ].get ( ) ) );
				op.after = part >= 0 ? saved [ e ].parts [ part ].lines : stock::text ( );
				fine = shelving_push ( doc, op );

			}

		}

	} else {

		for ( int32_t e = 0; fine && e < saved.count ( ); e++ ) {

			if ( journal_entity ( doc, saved [ e ].id ).valid ( ) )
				continue;

			journal_op op;

			op.id = saved [ e ].id;
			op.after = stock::text ( stock::writer ( ).letter ( '@' ).natural ( saved [ e ].id ).add ( " entity\n" ).get ( ) );
			fine = shelving_push ( doc, op );

		}

		for ( int32_t e = 0; fine && e < saved.count ( ); e++ ) {

			journal_op op;

			op.id = saved [ e ].id;
			op.before = journal_capture ( in, journal_entity ( doc, saved [ e ].id ), TYPES_NONE );
			op.after = saved [ e ].whole;
			fine = shelving_push ( doc, op );

		}

		stock::list < uint64_t > extra;

		for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

			world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
			uint64_t key = one.valid ( ) && world::scene_of ( in, one ) == doc.scene ? world::scene_key ( in, one ) : 0;

			if ( key && comparing_find ( saved, key ) < 0 )
				extra.push ( key );

		}

		stock::sort_stable ( extra, [ & ] ( uint64_t a, uint64_t b ) {

			return shelving_depth ( in, journal_entity ( doc, a ) ) > shelving_depth ( in, journal_entity ( doc, b ) );

		} );

		for ( int32_t e = 0; fine && e < extra.count ( ); e++ ) {

			journal_op op;

			op.id = extra [ e ];
			op.before = journal_capture ( in, journal_entity ( doc, extra [ e ] ), TYPES_NONE );
			fine = shelving_push ( doc, op );

		}

	}

	if ( !fine ) {

		out.message = doc.problem.empty ( ) ? stock::text ( "the state could not be put back" ) : doc.problem;
		journal_cancel ( doc );

		return false;

	}

	int32_t changed = doc.pending.ops.count ( );

	if ( changed == 0 ) {

		journal_cancel ( doc );
		out.message = stock::text ( stock::writer ( ).add ( "the scene is already as state " ).add ( name ).add ( " was" ).get ( ) );

		return true;

	}

	journal_end ( doc );

	stock::text ignored;

	shelving_refresh ( at, ignored );
	out.message = stock::text ( stock::writer ( ).add ( "restored state " ).add ( name ).add ( ", " ).number ( changed ).add ( changed == 1 ? " change" : " changes" ).get ( ) );

	return true;

}

bool workshop::shelving_delete ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) ? given.get ( "name" ) : "" );

	if ( !shelving_ready ( at, out ) || !shelving_name_fine ( name, out.message ) )
		return false;

	stock::text file = stock::path_join ( shelving_folder ( at ), stock::text ( stock::writer ( ).add ( name ).add ( SHELVING_EXTENSION ).get ( ) ) );

	if ( os::file_remove ( file ) != os::file_error::NONE ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no state named " ).add ( name ).add ( " for this scene" ).get ( ) );

		return false;

	}

	at.shelving->listed_stale = true;

	if ( at.shelving->compared == name.get ( ) ) {

		at.shelving->compared = stock::text ( );
		at.shelving->differences.clear ( );

	}

	out.message = stock::text ( stock::writer ( ).add ( "deleted state " ).add ( name ).get ( ) );

	return true;

}