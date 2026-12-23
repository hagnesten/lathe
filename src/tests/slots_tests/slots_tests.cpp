#include "tests/slots_tests/slots_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "world/world/world.h"

bool tests::slots_bytes ( const char* title, stock::list < uint8_t >& out ) {

	world::world game;
	play::save_head head;

	world::world_start ( game );
	world::world_create ( game );
	head.game = "Cellar";
	head.title = title;
	head.picture.fill ( 5000, 9 );

	return play::saving_pack ( head, game, out );

}

void tests::save_slots_are_written_listed_and_read ( check& report ) {

	stock::text root;
	stock::list < uint8_t > first;
	stock::list < uint8_t > second;
	stock::list < uint8_t > read;
	stock::list < play::slot_entry > found;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "slots", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	stock::text folder = stock::path_join ( root, "saves" );

	play::slots_list ( folder, found );
	report.expect ( found.empty ( ), "a game that never saved has no slots" );
	report.expect ( slots_bytes ( "Before the door", first ) && slots_bytes ( "After the door", second ), "two saves are packed" );
	report.expect ( play::slots_keep ( folder, "one", first, why ) && play::slots_keep ( folder, "two", first, why ), "they are written, and the folder with them" );
	report.expect ( play::slots_keep ( folder, "two", second, why ), "a slot is written over" );
	report.expect ( !play::slots_keep ( folder, "../three", first, why ) && !os::file_exists ( stock::path_join ( root, "three.save" ) ), "nothing is written outside the folder" );
	os::file_save ( stock::path_join ( folder, "notes.txt" ), "x", 1 );
	play::slots_list ( folder, found );
	report.same ( found.count ( ), 2, "only saves are listed" );

	for ( const play::slot_entry& one : found ) {

		report.same ( one.head.title, one.name == "one" ? "Before the door" : "After the door", "each with its own title" );
		report.expect ( one.problem.empty ( ) && one.head.picture.count ( ) == 5000 && one.size > 5000, "its picture and its size" );

	}

	report.expect ( play::slots_take ( folder, "two", read, why ) && read.count ( ) == second.count ( ), "a slot is read" );
	report.expect ( !play::slots_take ( folder, "nine", read, why ) && why.find ( "nine" ) >= 0, "one that is not there says so" );
	os::folder_remove_tree ( root );

}

void tests::save_slots_show_damaged_ones_with_the_reason ( check& report ) {

	stock::text folder;
	stock::list < uint8_t > bytes;
	stock::list < play::slot_entry > found;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "slots", folder ) == os::file_error::NONE && slots_bytes ( "Cut", bytes ), "a folder and a save are made" ) )
		return;

	const int32_t sizes [ ] = { 0, 7, 20, 300 };

	for ( int32_t size : sizes ) {

		stock::list < uint8_t > torn = bytes;

		torn.cut ( size );
		report.expect ( play::slots_keep ( folder, "torn", torn, why ), "a cut save is put in the folder" );
		play::slots_list ( folder, found );
		report.expect ( found.count ( ) == 1 && !found [ 0 ].problem.empty ( ), "it is listed with what is wrong" );

	}

	stock::list < uint8_t > huge = bytes;

	huge [ 11 ] = 0xFF;
	play::slots_keep ( folder, "torn", huge, why );
	play::slots_list ( folder, found );
	report.expect ( found.count ( ) == 1 && !found [ 0 ].problem.empty ( ), "a size that cannot be true is not believed" );
	os::folder_remove_tree ( folder );

}

void tests::deleted_saves_can_be_brought_back ( check& report ) {

	stock::text folder;
	stock::list < uint8_t > bytes;
	stock::list < play::slot_entry > found;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "slots", folder ) == os::file_error::NONE && slots_bytes ( "Kept", bytes ) && play::slots_keep ( folder, "one", bytes, why ), "a save is written" ) )
		return;

	report.expect ( play::slots_drop ( folder, "one", why ), "it is deleted" );
	play::slots_list ( folder, found );
	report.expect ( found.empty ( ) && !play::slots_drop ( folder, "one", why ), "and gone from the list" );
	report.expect ( play::slots_restore ( folder, "one", why ), "it is brought back" );
	play::slots_list ( folder, found );
	report.expect ( found.count ( ) == 1 && found [ 0 ].head.title == "Kept", "as it was" );
	play::slots_drop ( folder, "one", why );
	play::slots_keep ( folder, "one", bytes, why );
	report.expect ( !play::slots_restore ( folder, "one", why ) && !why.empty ( ), "a deleted save never takes the place of a newer one" );
	os::folder_remove_tree ( folder );

}

void tests::a_save_that_cannot_be_written_keeps_the_old_one ( check& report ) {

	stock::text root;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > read;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "slots", root ) == os::file_error::NONE && slots_bytes ( "Kept", bytes ), "a folder and a save are made" ) )
		return;

	stock::text blocked = stock::path_join ( root, "blocked" );

	os::file_save ( blocked, "x", 1 );
	report.expect ( !play::slots_keep ( blocked, "one", bytes, why ) && why.find ( "one" ) >= 0, "a folder that cannot be made is told" );
	report.expect ( play::slots_keep ( root, "one", bytes, why ), "a save is written" );
	os::folder_create ( play::slots_file ( root, "two" ) );
	report.expect ( !play::slots_keep ( root, "two", bytes, why ), "a slot whose place is taken by a folder is refused" );
	report.expect ( play::slots_take ( root, "one", read, why ) && read.count ( ) == bytes.count ( ), "the save beside it is whole" );
	os::folder_remove_tree ( root );

}

void tests::slots_tests ( suite& into ) {

	into.add ( "save_slots_are_written_listed_and_read", save_slots_are_written_listed_and_read );
	into.add ( "save_slots_show_damaged_ones_with_the_reason", save_slots_show_damaged_ones_with_the_reason );
	into.add ( "deleted_saves_can_be_brought_back", deleted_saves_can_be_brought_back );
	into.add ( "a_save_that_cannot_be_written_keeps_the_old_one", a_save_that_cannot_be_written_keeps_the_old_one );

}