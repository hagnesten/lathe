#include "tests/scening_tests/scening_tests.h"
#include "tests/build_tests/build_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/scening/scening.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::scening_start ( program::doing_state& state, stock::text& root, check& report ) {

	stock::writer out;

	if ( !report.expect ( os::folder_temp_make ( "lathe-scening", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	build_write ( root, "town.scene", "lathe scene 1\n@5 entity\n@5 position.value 1.0 0.0 0.0\n" );
	build_write ( root, "lights.scene", "lathe scene 1\n@7 entity\n@7 position.value 2.0 0.0 0.0\n" );

	bool fine = program::doing_open ( state, stock::path_join ( root, "town.scene" ).get ( ), nullptr, "editor", out );

	return report.expect ( fine, out.get ( ) );

}

stock::text tests::scening_file ( const stock::text& root, const char* name ) {

	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( root, name ), bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

bool tests::scening_does ( program::doing_state& state, const char* line, stock::text& said ) {

	workshop::action_result done = workshop::actions_command ( state.registry, state.at, line );

	said = done.message;

	return done.fine;

}

void tests::scening_edits_two_scenes_at_once ( check& report ) {

	program::doing_state state;
	stock::text root;
	stock::text why;

	if ( scening_start ( state, root, report ) ) {

		stock::text lights = stock::path_normalize ( stock::path_join ( root, "lights.scene" ) );
		bool fine = workshop::scening_open ( state.doc, lights, why );

		report.expect ( fine && state.doc.beside.count ( ) == 1, why.get ( ) );
		report.expect ( workshop::journal_entity ( state.doc, 5 ).valid ( ) && workshop::journal_entity ( state.doc, 7 ).valid ( ), "both scenes are in the document" );
		report.expect ( !workshop::scening_open ( state.doc, lights, why ), "a scene opens beside only once" );

		uint32_t beside = workshop::scening_find ( state.doc, lights );

		state.doc.active = beside;

		uint64_t made = workshop::journal_create ( state.doc );

		report.expect ( made && workshop::journal_home ( state.doc, made ) == beside, "new entities go into the active scene" );
		report.expect ( workshop::journal_undo ( state.doc ) && !workshop::journal_entity ( state.doc, made ).valid ( ) && workshop::journal_redo ( state.doc ), "undo and redo work across scenes" );
		report.expect ( workshop::journal_home ( state.doc, made ) == beside, "and redo puts it back into the same scene" );
		report.expect ( workshop::journal_touched ( state.doc, beside ) && !workshop::journal_touched ( state.doc, state.doc.scene ), "only the scene that changed counts as changed" );

	}

	program::doing_close ( state );
	os::folder_remove_tree ( root );

}

void tests::scening_saves_each_to_its_own_file ( check& report ) {

	program::doing_state state;
	stock::text root;
	stock::text why;

	if ( scening_start ( state, root, report ) ) {

		stock::text town = scening_file ( root, "town.scene" );
		bool fine = workshop::scening_open ( state.doc, stock::path_normalize ( stock::path_join ( root, "lights.scene" ) ), why );

		report.expect ( fine, why.get ( ) );
		fine = workshop::journal_set ( state.doc, 7, "position.value", "4 0 0" ) && program::doing_save ( state, why );
		report.expect ( fine, why.get ( ) );
		report.expect ( scening_file ( root, "lights.scene" ).find ( "@7 position.value 4.0 0.0 0.0" ) >= 0, "the scene beside is saved to its own file" );
		report.expect ( scening_file ( root, "town.scene" ).find ( "@7" ) < 0 && town.find ( "@5 position.value 1.0 0.0 0.0" ) >= 0, "and nothing of it goes into the main one" );
		fine = workshop::journal_set ( state.doc, 5, "position.value", "3 0 0" ) && program::doing_save ( state, why );
		report.expect ( fine, why.get ( ) );
		report.expect ( scening_file ( root, "town.scene" ).find ( "@5 position.value 3.0 0.0 0.0" ) >= 0 && scening_file ( root, "lights.scene" ).find ( "@5" ) < 0, "the main one keeps to its file too" );
		report.expect ( !workshop::journal_dirty ( state.doc ), "and nothing is left to save" );

	}

	program::doing_close ( state );
	os::folder_remove_tree ( root );

}

void tests::scening_closes_without_losing_steps ( check& report ) {

	program::doing_state state;
	stock::text root;
	stock::text why;

	if ( scening_start ( state, root, report ) ) {

		stock::text lights = stock::path_normalize ( stock::path_join ( root, "lights.scene" ) );
		bool fine = workshop::scening_open ( state.doc, lights, why );

		report.expect ( fine, why.get ( ) );
		workshop::journal_set ( state.doc, 5, "position.value", "2 0 0" );
		workshop::journal_set ( state.doc, 7, "position.value", "5 0 0" );
		workshop::journal_set ( state.doc, 5, "position.value", "3 0 0" );
		fine = workshop::scening_close ( state.doc, workshop::scening_find ( state.doc, lights ), why );
		report.expect ( fine && state.doc.beside.empty ( ) && !workshop::journal_entity ( state.doc, 7 ).valid ( ), why.get ( ) );
		report.expect ( scening_file ( root, "lights.scene" ).find ( "@7 position.value 5.0 0.0 0.0" ) >= 0, "closing saves what was changed" );
		report.same ( state.doc.steps.count ( ), 2, "the steps of the main scene stay" );
		report.expect ( workshop::journal_undo ( state.doc ) && workshop::journal_undo ( state.doc ) && !workshop::journal_undo ( state.doc ), "and can all be undone" );
		report.expect ( !workshop::scening_close ( state.doc, state.doc.scene, why ), "the main scene cannot be closed this way" );

	}

	program::doing_close ( state );
	os::folder_remove_tree ( root );

}

void tests::scening_keeps_scenes_apart ( check& report ) {

	program::doing_state state;
	stock::text root;
	stock::text why;

	if ( scening_start ( state, root, report ) ) {

		bool fine = workshop::scening_open ( state.doc, stock::path_normalize ( stock::path_join ( root, "lights.scene" ) ), why );

		report.expect ( fine, why.get ( ) );
		report.expect ( !workshop::journal_move ( state.doc, 7, 5, 0 ) && state.doc.steps.empty ( ), "an entity cannot go under one of another scene" );
		report.expect ( !scening_does ( state, "entity_reorder id=@7 beside=@5", why ), "or be ordered among them" );
		report.expect ( workshop::journal_home ( state.doc, 7 ) != workshop::journal_home ( state.doc, 5 ), "both stay where they were" );

		int32_t steps = state.doc.steps.count ( );

		fine = scening_does ( state, "entity_create parent=@7", why );
		report.expect ( fine && state.doc.steps.count ( ) == steps + 1, why.get ( ) );
		fine = program::doing_save ( state, why );
		report.expect ( fine, why.get ( ) );
		report.expect ( scening_file ( root, "lights.scene" ).find ( "parent.entity @7" ) >= 0 && scening_file ( root, "town.scene" ).find ( "parent.entity" ) < 0, "an entity made under a parent goes into the parent's scene, whichever is active" );
		report.expect ( workshop::journal_undo ( state.doc ) && state.doc.steps.count ( ) == steps + 1 && workshop::journal_redo ( state.doc ), "and it is undone and redone there" );

	}

	program::doing_close ( state );
	os::folder_remove_tree ( root );

}

void tests::scening_never_saves_over_outside_changes ( check& report ) {

	program::doing_state state;
	stock::text root;
	stock::text why;

	if ( scening_start ( state, root, report ) ) {

		bool fine = workshop::scening_open ( state.doc, stock::path_normalize ( stock::path_join ( root, "lights.scene" ) ), why );

		report.expect ( fine, why.get ( ) );
		workshop::journal_set ( state.doc, 7, "position.value", "6 0 0" );
		build_write ( root, "lights.scene", "lathe scene 1\n@7 entity\n@7 position.value 9.0 0.0 0.0\n" );
		fine = program::doing_save ( state, why );
		report.expect ( !fine && why.starts ( "lights.scene was changed outside" ), why.get ( ) );
		report.expect ( scening_file ( root, "lights.scene" ).find ( "9.0 0.0 0.0" ) >= 0 && workshop::journal_dirty ( state.doc ), "the file keeps the outside change and yours stays in the editor" );

	}

	program::doing_close ( state );
	os::folder_remove_tree ( root );

}

void tests::scening_tests ( suite& into ) {

	into.add ( "scening_edits_two_scenes_at_once", scening_edits_two_scenes_at_once );
	into.add ( "scening_saves_each_to_its_own_file", scening_saves_each_to_its_own_file );
	into.add ( "scening_closes_without_losing_steps", scening_closes_without_losing_steps );
	into.add ( "scening_keeps_scenes_apart", scening_keeps_scenes_apart );
	into.add ( "scening_never_saves_over_outside_changes", scening_never_saves_over_outside_changes );

}