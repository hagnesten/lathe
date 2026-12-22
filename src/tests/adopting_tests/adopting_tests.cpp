#include "tests/adopting_tests/adopting_tests.h"
#include "tests/build_tests/build_tests.h"
#include "program/doing/doing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::adopting_start ( adopting_bench& bench, const char* text ) {

	stock::text why;

	world::world_start ( bench.game );
	world::scenes_start ( bench.set, 9 );
	bench.scene = world::scenes_load ( bench.game, bench.set, "level", text, stock::length ( text ), why );

	if ( bench.scene != SCENE_NONE )
		workshop::journal_open ( bench.doc, "level", bench.game, bench.set, bench.scene );

	return bench.scene != SCENE_NONE;

}

stock::text tests::adopting_text ( const adopting_bench& bench ) {

	stock::lines_writer out;

	world::scenes_save ( bench.game, bench.scene, out );

	return stock::text ( out.out.get ( ), out.out.size ( ) );

}

bool tests::adopting_holds ( const adopting_bench& bench, const char* line ) {

	return adopting_text ( bench ).find ( line ) >= 0;

}

void tests::adopting_takes_only_what_changed ( check& report ) {

	const char* base = "lathe scene 1\n@5 entity\n@5 name.value \"box\"\n@5 position.value 1.0 0.0 0.0\n@6 entity\n@6 position.value 2.0 0.0 0.0\n";
	const char* now = "lathe scene 1\n@6 entity\n@6 position.value 2 0 0\n@5 entity\n@5 position.value 7.0 0.0 0.0\n@5 scale.value 2.0 2.0 2.0\n";
	adopting_bench bench;
	workshop::adopted_count count;
	stock::text why;

	if ( !report.expect ( adopting_start ( bench, base ), "the scene opens" ) )
		return;

	stock::text before = adopting_text ( bench );

	report.expect ( workshop::adopting_scene ( bench.doc, stock::text ( base ), stock::text ( now ), count, why ) && count.changed == 3 && count.kept == 0, why.get ( ) );
	report.expect ( adopting_holds ( bench, "@5 position.value 7.0 0.0 0.0" ) && adopting_holds ( bench, "@5 scale.value 2.0 2.0 2.0" ) && !adopting_holds ( bench, "@5 name.value" ), "a value, an added component and a removed one are taken in" );
	report.expect ( bench.doc.steps.count ( ) == 1 && bench.doc.steps [ 0 ].title == ADOPTING_TITLE && workshop::journal_undo ( bench.doc ) && adopting_text ( bench ) == before, "all of it is one step, and undo takes it back" );
	workshop::journal_redo ( bench.doc );

	stock::text after = adopting_text ( bench );

	report.expect ( workshop::adopting_scene ( bench.doc, stock::text ( now ), after, count, why ) && count.changed == 0 && bench.doc.steps.count ( ) == 1, "the same scene written in another order or with other spacing is no change and no step" );

}

void tests::adopting_makes_and_removes_whole_families ( check& report ) {

	const char* small = "lathe scene 1\n@5 entity\n@5 position.value 1.0 0.0 0.0\n";
	const char* large = "lathe scene 1\n@3 entity\n@3 parent.entity @9\n@5 entity\n@5 parent.entity @9\n@5 position.value 1.0 0.0 0.0\n@9 entity\n@9 position.value 4.0 0.0 0.0\n@12 entity\n@12 parent.entity @3\n";
	adopting_bench bench;
	workshop::adopted_count count;
	stock::text why;

	if ( !report.expect ( adopting_start ( bench, small ), "the scene opens" ) )
		return;

	stock::text first = adopting_text ( bench );
	bool grown = workshop::adopting_scene ( bench.doc, stock::text ( small ), stock::text ( large ), count, why );
	stock::text second = adopting_text ( bench );

	report.expect ( grown && world::scenes_count ( bench.game, bench.scene ) == 4 && adopting_holds ( bench, "@12 parent.entity @3" ) && adopting_holds ( bench, "@5 parent.entity @9" ), grown ? "entities whose parents come later in the file are made with them" : why.get ( ) );
	report.expect ( workshop::journal_undo ( bench.doc ) && adopting_text ( bench ) == first && workshop::journal_redo ( bench.doc ) && adopting_text ( bench ) == second, "undo takes them away and redo brings them back" );
	report.expect ( workshop::adopting_scene ( bench.doc, stock::text ( large ), stock::text ( small ), count, why ) && adopting_text ( bench ) == first && count.kept == 0, "a removed family goes, children first" );
	report.expect ( workshop::journal_undo ( bench.doc ) && adopting_text ( bench ) == second, "and comes back with undo" );

}

void tests::adopting_keeps_what_the_user_did ( check& report ) {

	const char* base = "lathe scene 1\n@5 entity\n@5 position.value 1.0 0.0 0.0\n@5 scale.value 1.0 1.0 1.0\n@6 entity\n@7 entity\n@7 position.value 3.0 0.0 0.0\n";
	const char* now = "lathe scene 1\n@5 entity\n@5 position.value 1.0 0.0 0.0\n@5 scale.value 5.0 5.0 5.0\n@7 entity\n@7 position.value 8.0 0.0 0.0\n";
	adopting_bench bench;
	workshop::adopted_count count;
	stock::text why;

	if ( !report.expect ( adopting_start ( bench, base ), "the scene opens" ) )
		return;

	workshop::journal_set ( bench.doc, 5, "position.value", "2 0 0" );

	uint64_t child = workshop::journal_create ( bench.doc );

	workshop::journal_move ( bench.doc, child, 6, 0 );
	workshop::journal_destroy ( bench.doc, 7 );
	report.expect ( workshop::adopting_scene ( bench.doc, stock::text ( base ), stock::text ( now ), count, why ) && count.changed == 1 && count.kept == 2, why.get ( ) );
	report.expect ( adopting_holds ( bench, "@5 position.value 2.0 0.0 0.0" ) && adopting_holds ( bench, "@5 scale.value 5.0 5.0 5.0" ), "an edit in the editor and one outside, to the same entity, both stay" );
	report.expect ( world::scenes_find ( bench.game, 6 ).valid ( ) && world::scenes_find ( bench.game, child ).valid ( ), "an entity removed outside stays when the user put something under it" );
	report.expect ( !world::scenes_find ( bench.game, 7 ).valid ( ), "and one the user destroyed does not come back" );

}

void tests::adopting_refuses_what_does_not_read ( check& report ) {

	const char* base = "lathe scene 1\n@5 entity\n@5 position.value 1.0 0.0 0.0\n";
	const char* broken [ ] = { "", "lathe scene 1\n<<<<<<< ours\n", "lathe scene 1\n@5 entity\n@5 position.value 1.0\n", "lathe scene 1\n@5 entity\n@5 parent.entity @44\n", "lathe scene 1\n@5 entity\n@6 entity\n@5 parent.entity @6\n@6 parent.entity @5\n" };
	adopting_bench bench;
	workshop::adopted_count count;
	stock::text why;

	if ( !report.expect ( adopting_start ( bench, base ), "the scene opens" ) )
		return;

	stock::text before = adopting_text ( bench );
	int32_t taken = 0;
	stock::text reasons;

	for ( const char* one : broken ) {

		why = stock::text ( );

		if ( workshop::adopting_scene ( bench.doc, stock::text ( base ), stock::text ( one ), count, why ) || why.empty ( ) || !( adopting_text ( bench ) == before ) || !bench.doc.steps.empty ( ) || bench.doc.open )
			taken++;

		reasons = stock::writer ( ).add ( reasons ).add ( why ).letter ( '|' ).take ( );

	}

	report.expect ( reasons.find ( "a link names an entity that is not in the scene" ) > 0 && reasons.find ( "does not have" ) < 0, reasons.get ( ) );

	report.same ( taken, 0, "a file with merge marks, a cut line, a lost parent or a loop is refused with a reason and changes nothing" );
	workshop::journal_begin ( bench.doc, "drag", "" );
	report.expect ( !workshop::adopting_scene ( bench.doc, stock::text ( base ), stock::text ( "lathe scene 1\n" ), count, why ), "nothing is taken in halfway through an edit" );
	workshop::journal_cancel ( bench.doc );

}

void tests::adopting_survives_random_changes ( check& report ) {

	stock::random_state random = stock::random_seeded ( 77 );
	int32_t wrong = 0;

	for ( int32_t round = 0; round < 300; round++ ) {

		stock::text texts [ 2 ];

		for ( stock::text& text : texts ) {

			stock::writer out;

			out.add ( "lathe scene 1\n" );

			for ( int32_t id = 1; id <= 8; id++ ) {

				if ( stock::random_range ( random, 0, 3 ) == 0 )
					continue;

				out.letter ( '@' ).number ( id ).add ( " entity\n" );

				if ( stock::random_range ( random, 0, 1 ) )
					out.letter ( '@' ).number ( id ).add ( " position.value " ).number ( stock::random_range ( random, 0, 2 ) ).add ( " 0 0\n" );

				if ( stock::random_range ( random, 0, 1 ) )
					out.letter ( '@' ).number ( id ).add ( " scale.value 1 " ).number ( stock::random_range ( random, 1, 2 ) ).add ( " 1\n" );

			}

			text = out.take ( );

		}

		adopting_bench bench;
		adopting_bench wanted;
		workshop::adopted_count count;
		stock::text why;

		if ( !adopting_start ( bench, texts [ 0 ].get ( ) ) || !adopting_start ( wanted, texts [ 1 ].get ( ) ) ) {

			wrong++;

			continue;

		}

		stock::text first = adopting_text ( bench );
		bool fine = workshop::adopting_scene ( bench.doc, texts [ 0 ], texts [ 1 ], count, why ) && adopting_text ( bench ) == adopting_text ( wanted );

		if ( fine && !bench.doc.steps.empty ( ) )
			fine = workshop::journal_undo ( bench.doc ) && adopting_text ( bench ) == first && workshop::journal_redo ( bench.doc ) && adopting_text ( bench ) == adopting_text ( wanted );

		wrong += fine ? 0 : 1;

	}

	report.same ( wrong, 0, "300 random pairs of scenes: the first becomes the second exactly, and undo and redo go between them" );

}

void tests::adopting_runs_in_the_open_editor ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-adopting", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text file = stock::path_join ( root, "level.scene" );

	build_write ( root, "level.scene", "lathe scene 1\n@5 entity\n@5 position.value 1.0 0.0 0.0\n" );

	{

		program::doing_state state;
		stock::writer out;
		stock::text why;
		stock::list < uint8_t > bytes;

		if ( report.expect ( program::doing_open ( state, file.get ( ), nullptr, "editor", out ), out.get ( ) ) ) {

			report.expect ( program::doing_look ( state, 1, why ) && state.adopted.empty ( ), "a file nobody touched changes nothing" );
			build_write ( root, "level.scene", "lathe scene 1\n@5 entity\n@5 position.value 1.0 0.0 0.0\n@6 entity\n" );
			report.expect ( program::doing_look ( state, 2, why ) && state.doc.steps.empty ( ), "it is looked at only every so often" );
			report.expect ( program::doing_look ( state, DOING_LOOK + 2, why ) && world::scenes_find ( *state.game, 6 ).valid ( ) && state.adopted == "level.scene was changed outside: took in 1 change", state.adopted.get ( ) );
			report.expect ( !workshop::journal_dirty ( state.doc ), "and there is nothing to save, as the file already holds it" );
			workshop::journal_set ( state.doc, 5, "position.value", "3 0 0" );
			build_write ( root, "level.scene", "lathe scene 1\n@5 entity\n@5 position.value 1.0 0.0 0.0\n@6 entity\n@6 position.value 9.0 0.0 0.0\n" );
			report.expect ( program::doing_save ( state, why ) && os::file_load ( file, bytes ) == os::file_error::NONE, why.get ( ) );

			stock::text written ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

			report.expect ( written.find ( "@5 position.value 3.0 0.0 0.0" ) >= 0 && written.find ( "@6 position.value 9.0 0.0 0.0" ) >= 0, "saving never writes over a change made outside: the file holds both" );
			workshop::journal_set ( state.doc, 5, "position.value", "4 0 0" );
			build_write ( root, "level.scene", "lathe scene 1\n<<<<<<< ours\n" );
			report.expect ( !program::doing_save ( state, why ) && why.starts ( "level.scene was changed outside and cannot be read: line 2" ) && workshop::journal_dirty ( state.doc ), why.get ( ) );
			report.expect ( !program::doing_look ( state, DOING_LOOK * 3, why ) && program::doing_look ( state, DOING_LOOK * 5, why ), "a file that does not read is said once and left alone" );
			os::file_remove ( file );
			report.expect ( program::doing_save ( state, why ) && os::file_exists ( file ), "with it gone, the scene is saved again" );

		}

		program::doing_close ( state );

	}

	os::folder_remove_tree ( root );

}

void tests::adopting_tests ( suite& into ) {

	into.add ( "adopting_takes_only_what_changed", adopting_takes_only_what_changed );
	into.add ( "adopting_makes_and_removes_whole_families", adopting_makes_and_removes_whole_families );
	into.add ( "adopting_keeps_what_the_user_did", adopting_keeps_what_the_user_did );
	into.add ( "adopting_refuses_what_does_not_read", adopting_refuses_what_does_not_read );
	into.add ( "adopting_survives_random_changes", adopting_survives_random_changes );
	into.add ( "adopting_runs_in_the_open_editor", adopting_runs_in_the_open_editor );

}