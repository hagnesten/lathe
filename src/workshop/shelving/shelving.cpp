#include "workshop/shelving/shelving.h"
#include "workshop/adopting/adopting.h"
#include "workshop/contrasting/contrasting.h"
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
		why = stock::writer ( ).add ( "a state's name is 1 to " ).number ( SHELVING_NAME_MOST ).add ( " letters, digits, spaces, dashes or underscores, with no space at either end" ).take ( );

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
	stock::text file = stock::path_join ( folder, stock::writer ( ).add ( name ).add ( SHELVING_EXTENSION ).take ( ) );

	if ( folder.empty ( ) || os::file_load ( file, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "there is no state named " ).add ( name ).add ( " for this scene" ).take ( );

		return false;

	}

	comparing_split ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out );

	return true;

}

void workshop::shelving_stop ( shelving_state& kept ) {

	kept.compared = stock::text ( );
	kept.version = false;
	kept.version_file = stock::text ( );
	kept.version_base.clear ( );
	kept.differences.clear ( );

}

bool workshop::shelving_now ( const action_context& at, stock::list < compared_entity >& out, stock::text& why ) {

	const stock::text& file = at.shelving->version_file;
	stock::list < uint8_t > bytes;

	if ( file.empty ( ) ) {

		stock::text current = shelving_scene_text ( *at.doc );

		comparing_split ( current.get ( ), current.size ( ), out );

		return true;

	}

	if ( os::file_load ( file, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( file ).take ( );

		return false;

	}

	return shelving_split ( at, file, stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ), out, why );

}

bool workshop::shelving_split ( const action_context& at, const stock::text& file, const stock::text& letters, stock::list < compared_entity >& out, stock::text& why ) {

	if ( contrasting_entities ( file ) && at.doc && at.doc->in ) {

		world::world scratch;
		stock::text unread;

		if ( adopting_read ( *at.doc->in, file.get ( ), letters, scratch, out, unread ) )
			return true;

	}

	return contrasting_read ( file, letters.get ( ), letters.size ( ), out, why );

}

bool workshop::shelving_refresh ( action_context& at, stock::text& why ) {

	stock::list < compared_entity > saved;
	stock::list < compared_entity > now;

	if ( !at.shelving || !at.doc || at.shelving->compared.empty ( ) )
		return false;

	const shelving_state& kept = *at.shelving;

	if ( !( kept.version || shelving_load ( shelving_folder ( at ), kept.compared, saved, why ) ) || !shelving_now ( at, now, why ) ) {

		shelving_stop ( *at.shelving );

		return false;

	}

	comparing_scenes ( kept.version ? kept.version_base : saved, now, at.shelving->differences );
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

	const argument_row name = { .name = "name", .tip = "The state's name: letters, digits, spaces, dashes and underscores", .required = true };
	const action_row rows [ ] = {
		{
			.name = "state_save",
			.title = "Save state of the scene",
			.shape = gui::glyph::SAVE,
			.description = "Keeps the open scene as it is now under a name, to compare with or go back to later; a state of the same name is replaced.",
			.menu = "Edit/Save state",
			.keywords = "state snapshot save keep scene version checkpoint",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = shelving_save,
			.arguments = { name }
		},
		{
			.name = "state_delete",
			.title = "Delete state",
			.shape = gui::glyph::REMOVE,
			.description = "Deletes a saved state of the open scene.",
			.keywords = "state snapshot delete remove forget",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = shelving_delete,
			.arguments = { name }
		},
		{
			.name = "state_compare",
			.title = "Compare with state",
			.shape = gui::glyph::SEARCH,
			.description = "Lists what differs between a saved state and the scene now: entities added and removed, and each component changed with its lines then and now. The list follows every change until stopped.",
			.keywords = "state snapshot compare diff difference changes",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = shelving_compare,
			.arguments = { { .name = "name", .tip = "The state to compare with; empty stops comparing" } }
		},
		{
			.name = "state_list",
			.title = "List states",
			.shape = gui::glyph::LIST,
			.description = "Lists the saved states of the open scene, newest first.",
			.keywords = "state snapshot list saved",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = shelving_states
		},
		{
			.name = "state_restore",
			.title = "Restore state",
			.shape = gui::glyph::UNDO,
			.description = "Puts the open scene back as a saved state was, as one step that undoes: entities made, changed and destroyed, or only the named components.",
			.keywords = "state snapshot restore revert go back load",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = shelving_restore,
			.arguments = { name, { .name = "components", .tip = "Component names split by spaces; only these are put back, on entities in both; empty puts back the whole scene" } }
		}
	};

	actions_rows ( registry, rows );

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

	stock::text name ( given.get ( "name" ) );

	if ( !shelving_ready ( at, out ) || !shelving_name_fine ( name, out.message ) )
		return false;

	stock::text folder = shelving_folder ( at );
	stock::text states = stock::path_parent ( folder );

	os::folder_create ( stock::path_parent ( states ) );
	os::folder_create ( states );
	os::folder_create ( folder );

	stock::text text = shelving_scene_text ( *at.doc );
	stock::text file = stock::path_join ( folder, stock::writer ( ).add ( name ).add ( SHELVING_EXTENSION ).take ( ) );

	if ( os::file_replace ( file, text.get ( ), text.size ( ) ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot write " ).add ( file ).take ( );

		return false;

	}

	stock::text ignored;

	at.shelving->listed_stale = true;

	if ( !at.shelving->version && at.shelving->compared == name.get ( ) )
		shelving_refresh ( at, ignored );

	out.value = name;
	out.message = stock::writer ( ).add ( "saved the scene as state " ).add ( name ).take ( );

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
	out.message = stock::writer ( ).number ( found.count ( ) ).add ( found.count ( ) == 1 ? " state" : " states" ).take ( );

	return true;

}

bool workshop::shelving_compare ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) );

	if ( !shelving_ready ( at, out ) )
		return false;

	shelving_stop ( *at.shelving );

	if ( name.empty ( ) ) {

		out.message = stock::text ( "stopped comparing" );

		return true;

	}

	at.shelving->compared = name;

	if ( !shelving_refresh ( at, out.message ) )
		return false;

	int32_t count = at.shelving->differences.count ( );

	out.value = stock::writer ( ).number ( count ).take ( );
	out.message = stock::writer ( ).number ( count ).add ( count == 1 ? " difference from " : " differences from " ).add ( name ).take ( );

	return true;

}

bool workshop::shelving_components ( const document& doc, const stock::text& typed, stock::list < stock::text >& only, stock::text& why ) {

	int32_t from = 0;

	for ( int32_t i = 0; i <= typed.size ( ); i++ ) {

		if ( i < typed.size ( ) && typed [ i ] != ' ' && typed [ i ] != ',' )
			continue;

		stock::text one = typed.part ( from, i - from );

		from = i + 1;

		if ( one.empty ( ) )
			continue;

		if ( journal_type ( doc, one.get ( ) ) == TYPES_NONE ) {

			why = stock::writer ( ).add ( "there is no component named " ).add ( one ).add ( " kept in scenes" ).take ( );

			return false;

		}

		only.push ( one );

	}

	return true;

}

bool workshop::shelving_restore_parts ( document& doc, const stock::list < compared_entity >& saved, const stock::list < stock::text >& only ) {

	for ( const compared_entity& kept : saved ) {

		world::entity one = journal_entity ( doc, kept.id );

		if ( !one.valid ( ) )
			continue;

		for ( const stock::text& name : only ) {

			int32_t part = comparing_part ( kept, name.get ( ) );
			journal_op op;

			op.id = kept.id;
			op.type = name;
			op.before = journal_capture ( *doc.in, one, journal_type ( doc, name.get ( ) ) );
			op.after = part >= 0 ? kept.parts [ part ].lines : stock::text ( );

			if ( !shelving_push ( doc, op ) )
				return false;

		}

	}

	return true;

}

bool workshop::shelving_restore_scene ( document& doc, const stock::list < compared_entity >& saved ) {

	const world::world& in = *doc.in;
	stock::list < uint64_t > extra;

	for ( const compared_entity& kept : saved ) {

		if ( journal_entity ( doc, kept.id ).valid ( ) )
			continue;

		journal_op op;

		op.id = kept.id;
		op.scene = doc.scene;
		op.after = stock::writer ( ).letter ( '@' ).natural ( kept.id ).add ( " entity\n" ).take ( );

		if ( !shelving_push ( doc, op ) )
			return false;

	}

	for ( const compared_entity& kept : saved ) {

		journal_op op;

		op.id = kept.id;
		op.before = journal_capture ( in, journal_entity ( doc, kept.id ), TYPES_NONE );
		op.after = kept.whole;

		if ( !shelving_push ( doc, op ) )
			return false;

	}

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		uint64_t key = one.valid ( ) && world::scene_of ( in, one ) == doc.scene ? world::scene_key ( in, one ) : 0;

		if ( key && comparing_find ( saved, key ) < 0 )
			extra.push ( key );

	}

	stock::sort_stable ( extra, [ & ] ( uint64_t a, uint64_t b ) {

		return shelving_depth ( in, journal_entity ( doc, a ) ) > shelving_depth ( in, journal_entity ( doc, b ) );

	} );

	for ( uint64_t id : extra ) {

		journal_op op;

		op.id = id;
		op.scene = doc.scene;
		op.before = journal_capture ( in, journal_entity ( doc, id ), TYPES_NONE );

		if ( !shelving_push ( doc, op ) )
			return false;

	}

	return true;

}

bool workshop::shelving_restore ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) );
	stock::list < compared_entity > saved;

	if ( !shelving_ready ( at, out ) || !shelving_load ( shelving_folder ( at ), name, saved, out.message ) )
		return false;

	return shelving_put_back ( at, saved, stock::text ( given.get ( "components" ) ), stock::writer ( ).add ( "state " ).add ( name ).take ( ), out );

}

bool workshop::shelving_put_back ( action_context& at, const stock::list < compared_entity >& saved, const stock::text& components, const stock::text& called, action_result& out ) {

	stock::list < stock::text > only;
	document& doc = *at.doc;

	if ( !shelving_components ( doc, components, only, out.message ) )
		return false;

	journal_begin ( doc, stock::writer ( ).add ( "Restore " ).add ( called ).take ( ).get ( ), at.actor.get ( ) );

	if ( !( only.empty ( ) ? shelving_restore_scene ( doc, saved ) : shelving_restore_parts ( doc, saved, only ) ) ) {

		out.message = doc.problem.empty ( ) ? stock::writer ( ).add ( called ).add ( " could not be put back" ).take ( ) : doc.problem;
		journal_cancel ( doc );

		return false;

	}

	int32_t changed = doc.pending.ops.count ( );

	if ( changed == 0 ) {

		journal_cancel ( doc );
		out.message = stock::writer ( ).add ( "the scene is already as " ).add ( called ).add ( " was" ).take ( );

		return true;

	}

	journal_end ( doc );

	stock::text ignored;

	shelving_refresh ( at, ignored );
	out.message = stock::writer ( ).add ( "restored " ).add ( called ).add ( ", " ).number ( changed ).add ( changed == 1 ? " change" : " changes" ).take ( );

	return true;

}

bool workshop::shelving_delete ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) );

	if ( !shelving_ready ( at, out ) || !shelving_name_fine ( name, out.message ) )
		return false;

	stock::text file = stock::path_join ( shelving_folder ( at ), stock::writer ( ).add ( name ).add ( SHELVING_EXTENSION ).take ( ) );

	if ( os::file_remove ( file ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "there is no state named " ).add ( name ).add ( " for this scene" ).take ( );

		return false;

	}

	at.shelving->listed_stale = true;

	if ( !at.shelving->version && at.shelving->compared == name.get ( ) )
		shelving_stop ( *at.shelving );

	out.message = stock::writer ( ).add ( "deleted state " ).add ( name ).take ( );

	return true;

}