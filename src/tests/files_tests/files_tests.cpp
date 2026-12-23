#include "tests/files_tests/files_tests.h"
#include "os/process/subsystem/subsystem.h"
#include "os/process/machine/machine.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/files/mapping/mapping.h"
#include "os/threading/threads/threads.h"
#include "os/time/clock/clock.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "stock/containers/list/list.h"
#include "stock/memory/bytes/bytes.h"

bool tests::files_scratch ( check& report, stock::text& folder ) {

	return report.expect ( os::folder_temp_make ( "lathe-files-test", folder ) == os::file_error::NONE, "a scratch folder is made in the temp folder" );

}

void tests::files_clean ( check& report, const stock::text& folder ) {

	report.expect ( os::folder_remove_tree ( folder ) == os::file_error::NONE, "the scratch folder is removed" );
	report.expect ( !os::file_exists ( folder ), "the scratch folder is gone" );

}

stock::text tests::files_in ( const stock::text& folder, const char* name ) {

	return stock::path_join ( folder, name );

}

bool tests::files_holds ( const stock::text& path, const char* wanted ) {

	stock::list < uint8_t > got;
	int32_t amount = stock::length ( wanted );

	if ( os::file_load ( path, got ) != os::file_error::NONE )
		return false;

	return got.count ( ) == amount && stock::bytes_equal ( got.data ( ), wanted, amount );

}

void tests::files_write_read_seek_and_truncate ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "plain.bin" );
	char back [ 16 ] = { };
	int64_t got = 0;
	int64_t size = 0;

	{

		os::file out;

		report.expect ( out.open ( path, os::file_mode::WRITE ) == os::file_error::NONE, "a new file opens for writing" );
		report.expect ( out.write ( "hello world", 11 ) == os::file_error::NONE, "writing succeeds" );
		report.same ( out.position ( ), 11, "the position moves past what was written" );
		report.expect ( out.flush ( ) == os::file_error::NONE, "flushing succeeds" );
		report.expect ( out.size ( size ) == os::file_error::NONE, "the size of an open file is read" );
		report.same ( size, 11, "the size counts every byte" );
		report.expect ( out.seek ( 6 ) == os::file_error::NONE, "seeking succeeds" );
		report.expect ( out.read ( back, 5, got ) == os::file_error::NONE, "reading after a seek succeeds" );
		report.same ( got, 5, "five bytes come back" );
		report.expect ( stock::bytes_equal ( back, "world", 5 ), "the bytes after the seek are read" );
		report.expect ( out.read ( back, 5, got ) == os::file_error::NONE, "reading at the end is not an error" );
		report.same ( got, 0, "reading at the end gives nothing" );
		report.expect ( out.truncate ( 5 ) == os::file_error::NONE, "truncating succeeds" );
		report.expect ( out.size ( size ) == os::file_error::NONE && size == 5, "truncating shortens the file" );
		report.expect ( out.truncate ( 4096 ) == os::file_error::NONE, "truncating can also grow a file" );
		report.expect ( out.size ( size ) == os::file_error::NONE && size == 4096, "growing sets the new size" );
		report.expect ( out.truncate ( 5 ) == os::file_error::NONE, "and shrink it again" );

	}

	report.expect ( files_holds ( path, "hello" ), "the closed file holds what was kept" );

	{

		os::file more;

		report.expect ( more.open ( path, os::file_mode::UPDATE ) == os::file_error::NONE, "an existing file opens for update" );
		report.expect ( more.seek ( 5 ) == os::file_error::NONE && more.write ( "!", 1 ) == os::file_error::NONE, "update appends after a seek" );

	}

	report.expect ( files_holds ( path, "hello!" ), "updating keeps the old bytes" );

	{

		os::file fresh;

		report.expect ( fresh.open ( path, os::file_mode::CREATE ) == os::file_error::EXISTS, "create-only refuses an existing file" );
		report.expect ( !fresh.is_open ( ), "a refused open leaves the file closed" );
		report.expect ( fresh.open ( files_in ( folder, "new.bin" ), os::file_mode::CREATE ) == os::file_error::NONE, "create-only makes a new file" );

	}

	{

		os::file wipe;

		report.expect ( wipe.open ( path, os::file_mode::WRITE ) == os::file_error::NONE, "write mode opens an existing file" );

	}

	report.expect ( os::file_size ( path, size ) == os::file_error::NONE && size == 0, "write mode empties an existing file" );
	files_clean ( report, folder );

}

void tests::files_read_and_write_at_offsets ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "offsets.bin" );
	stock::list < uint8_t > pattern;
	stock::list < uint8_t > back;
	int64_t put = 0;
	int64_t got = 0;
	bool right = true;

	for ( int32_t i = 0; i < 70000; i++ )
		pattern.push ( static_cast < uint8_t > ( i * 7 + ( i >> 8 ) ) );

	os::file data;

	report.expect ( data.open ( path, os::file_mode::WRITE ) == os::file_error::NONE, "the file opens" );
	report.expect ( data.write_at ( 1000, pattern.data ( ), pattern.count ( ), &put ) == os::file_error::NONE, "a write at an offset succeeds" );
	report.same ( put, pattern.count ( ), "every byte is written" );
	report.same ( data.position ( ), 0, "writing at an offset leaves the position alone" );
	back.resize ( pattern.count ( ) );
	report.expect ( data.read_at ( 1000, back.data ( ), back.count ( ), got ) == os::file_error::NONE, "a read at an offset succeeds" );
	report.same ( got, pattern.count ( ), "every byte is read" );

	for ( int32_t i = 0; i < pattern.count ( ); i++ )
		right = right && back [ i ] == pattern [ i ];

	report.expect ( right, "the bytes read match the bytes written" );
	report.expect ( data.read_at ( 0, back.data ( ), 1000, got ) == os::file_error::NONE && got == 1000, "the gap before an offset write reads back" );
	report.expect ( back [ 0 ] == 0 && back [ 999 ] == 0, "the gap is zeros" );
	report.expect ( data.read_at ( 70990, back.data ( ), 100, got ) == os::file_error::NONE, "a read past the end succeeds" );
	report.same ( got, 10, "a read past the end gives only what is there" );
	report.expect ( data.read_at ( 1000000, back.data ( ), 100, got ) == os::file_error::NONE && got == 0, "a read far past the end gives nothing" );
	data.close ( );
	files_clean ( report, folder );

}

void tests::whole_files_save_load_and_replace ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "whole.txt" );
	stock::list < uint8_t > bytes;
	stock::list < os::folder_entry > entries;

	bytes.add ( reinterpret_cast < const uint8_t* > ( "first" ), 5 );
	report.expect ( os::file_save ( path, bytes ) == os::file_error::NONE, "a byte list saves" );
	report.expect ( files_holds ( path, "first" ), "and loads back" );
	report.expect ( os::file_save ( path, "second take", 11 ) == os::file_error::NONE, "saving again overwrites" );
	report.expect ( files_holds ( path, "second take" ), "the new contents load back" );
	report.expect ( os::file_replace ( path, "third", 5 ) == os::file_error::NONE, "a safe replace succeeds" );
	report.expect ( files_holds ( path, "third" ), "a safe replace swaps in the new contents" );
	report.expect ( os::file_replace ( files_in ( folder, "made.txt" ), bytes ) == os::file_error::NONE, "a safe replace makes a missing file" );
	report.expect ( files_holds ( files_in ( folder, "made.txt" ), "first" ), "with the right contents" );
	report.expect ( os::folder_list ( folder, entries ) == os::file_error::NONE, "the folder lists" );
	report.same ( entries.count ( ), 2, "no temporary file is left beside the target" );
	report.expect ( os::file_save ( files_in ( folder, "empty.txt" ), nullptr, 0 ) == os::file_error::NONE, "an empty file saves" );
	report.expect ( os::file_load ( files_in ( folder, "empty.txt" ), bytes ) == os::file_error::NONE, "an empty file loads" );
	report.same ( bytes.count ( ), 0, "an empty file loads as nothing" );
	files_clean ( report, folder );

}

void tests::file_facts_report_existence_kind_size_and_time ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "facts.txt" );
	os::file_facts facts;
	int64_t size = 0;
	int64_t modified = 0;
	int64_t now = os::calendar_now ( );

	report.expect ( os::file_save ( path, "twelve bytes", 12 ) == os::file_error::NONE, "a file saves" );
	report.expect ( os::file_exists ( path ), "a saved file exists" );
	report.expect ( !os::file_is_folder ( path ), "a file is not a folder" );
	report.expect ( os::file_exists ( folder ) && os::file_is_folder ( folder ), "a folder exists and is a folder" );
	report.expect ( os::file_size ( path, size ) == os::file_error::NONE, "the size is read" );
	report.same ( size, 12, "the size is right" );
	report.expect ( os::file_modified ( path, modified ) == os::file_error::NONE, "the modified time is read" );
	report.expect ( modified > now - 60000000000ll && modified < now + 60000000000ll, "the modified time is now on the calendar clock" );

	{

		os::file open;
		int64_t changed = 0;

		report.expect ( open.changed ( changed ) == os::file_error::CLOSED, "a closed file has no changed time" );
		report.expect ( open.open ( path, os::file_mode::READ ) == os::file_error::NONE && open.changed ( changed ) == os::file_error::NONE, "the changed time is read" );
		report.expect ( changed > now - 60000000000ll && changed < now + 60000000000ll, "the changed time is now on the calendar clock" );

	}

	report.expect ( os::file_look ( folder, facts ) == os::file_error::NONE && facts.folder && facts.size == 0, "a folder's facts say folder" );
	report.expect ( os::file_size ( folder, size ) == os::file_error::NOT_FILE, "a folder has no file size" );
	files_clean ( report, folder );

}

void tests::files_remove_rename_and_copy ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text a = files_in ( folder, "a.txt" );
	stock::text b = files_in ( folder, "b.txt" );
	stock::text c = files_in ( folder, "c.txt" );
	stock::text d = files_in ( folder, "d.txt" );

	os::file_save ( a, "alpha", 5 );
	os::file_save ( c, "gamma", 5 );
	report.expect ( os::file_rename ( a, b ) == os::file_error::NONE, "a file renames" );
	report.expect ( !os::file_exists ( a ) && files_holds ( b, "alpha" ), "the contents move to the new name" );
	report.expect ( os::file_rename ( b, c ) == os::file_error::EXISTS, "renaming onto a file is refused unless asked" );
	report.expect ( files_holds ( c, "gamma" ), "a refused rename leaves the target alone" );
	report.expect ( os::file_rename ( b, c, true ) == os::file_error::NONE, "renaming with replace succeeds" );
	report.expect ( files_holds ( c, "alpha" ) && !os::file_exists ( b ), "the target is replaced" );
	report.expect ( os::file_copy ( c, d ) == os::file_error::NONE, "a file copies" );
	report.expect ( files_holds ( d, "alpha" ) && files_holds ( c, "alpha" ), "both files hold the contents" );
	os::file_save ( a, "other", 5 );
	report.expect ( os::file_copy ( a, d ) == os::file_error::EXISTS, "copying onto a file is refused unless asked" );
	report.expect ( os::file_copy ( a, d, true ) == os::file_error::NONE && files_holds ( d, "other" ), "copying with replace overwrites" );
	report.expect ( os::file_remove ( d ) == os::file_error::NONE && !os::file_exists ( d ), "a file is removed" );
	report.expect ( os::file_remove ( d ) == os::file_error::NOT_FOUND, "removing it again says not found" );
	report.expect ( os::folder_create ( files_in ( folder, "inner" ) ) == os::file_error::NONE, "a folder is made" );
	report.expect ( os::file_rename ( files_in ( folder, "inner" ), files_in ( folder, "moved" ) ) == os::file_error::NONE, "a folder renames too" );
	report.expect ( os::file_is_folder ( files_in ( folder, "moved" ) ), "the renamed folder is there" );
	files_clean ( report, folder );

}

void tests::missing_files_fail_with_not_found ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text missing = files_in ( folder, "missing.txt" );
	stock::text deeper = files_in ( folder, "no/such/folder/file.txt" );
	stock::list < uint8_t > bytes;
	stock::list < os::folder_entry > entries;
	os::file_facts facts;
	os::file file;
	int64_t size = 7;

	bytes.push ( 1 );
	report.expect ( file.open ( missing, os::file_mode::READ ) == os::file_error::NOT_FOUND, "opening a missing file says not found" );
	report.expect ( file.open ( missing, os::file_mode::UPDATE ) == os::file_error::NONE, "update makes a missing file" );
	file.close ( );
	os::file_remove ( missing );
	report.expect ( file.open ( deeper, os::file_mode::WRITE ) == os::file_error::NOT_FOUND, "writing into a missing folder says not found" );
	report.expect ( os::file_load ( missing, bytes ) == os::file_error::NOT_FOUND, "loading a missing file says not found" );
	report.same ( bytes.count ( ), 0, "a failed load leaves the list empty" );
	report.expect ( os::file_look ( missing, facts ) == os::file_error::NOT_FOUND, "facts of a missing file say not found" );
	report.expect ( os::file_size ( missing, size ) == os::file_error::NOT_FOUND && size == 0, "the size of a missing file is not found and zero" );
	report.expect ( !os::file_exists ( missing ) && !os::file_is_folder ( missing ), "a missing file does not exist" );
	report.expect ( os::file_remove ( missing ) == os::file_error::NOT_FOUND, "removing a missing file says not found" );
	report.expect ( os::file_rename ( missing, files_in ( folder, "x.txt" ) ) == os::file_error::NOT_FOUND, "renaming a missing file says not found" );
	report.expect ( os::file_copy ( missing, files_in ( folder, "x.txt" ) ) == os::file_error::NOT_FOUND, "copying a missing file says not found" );
	report.expect ( os::file_replace ( deeper, "x", 1 ) == os::file_error::NOT_FOUND, "replacing into a missing folder says not found" );
	report.expect ( os::folder_list ( files_in ( folder, "nothing" ), entries ) == os::file_error::NOT_FOUND, "listing a missing folder says not found" );
	report.expect ( os::folder_remove ( files_in ( folder, "nothing" ) ) == os::file_error::NOT_FOUND, "removing a missing folder says not found" );
	report.expect ( os::folder_remove_tree ( files_in ( folder, "nothing" ) ) == os::file_error::NOT_FOUND, "removing a missing tree says not found" );
	files_clean ( report, folder );

}

void tests::files_held_without_sharing_report_busy ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "held.txt" );
	stock::list < uint8_t > bytes;
	stock::list < os::folder_entry > entries;

	os::file_save ( path, "kept", 4 );

	{

		os::file holder;
		os::file other;

		report.expect ( holder.open ( path, os::file_mode::UPDATE, os::file_share::NONE ) == os::file_error::NONE, "a file opens without sharing" );
		report.expect ( other.open ( path, os::file_mode::READ ) == os::file_error::BUSY, "a second open says busy" );
		report.expect ( os::file_load ( path, bytes ) == os::file_error::BUSY, "loading a held file says busy" );
		report.expect ( os::file_save ( path, "x", 1 ) == os::file_error::BUSY, "saving a held file says busy" );
		report.expect ( os::file_remove ( path ) == os::file_error::BUSY, "removing a held file says busy" );
		report.expect ( os::file_replace ( path, "x", 1 ) != os::file_error::NONE, "replacing a held file fails" );
		report.expect ( os::folder_list ( folder, entries ) == os::file_error::NONE && entries.count ( ) == 1, "a failed replace leaves no temporary file" );
		report.expect ( os::file_exists ( path ), "a held file still has facts" );

	}

	report.expect ( files_holds ( path, "kept" ), "a held file keeps its contents" );

	{

		os::file reader;
		os::file second;

		report.expect ( reader.open ( path, os::file_mode::READ ) == os::file_error::NONE, "a reader opens" );
		report.expect ( second.open ( path, os::file_mode::READ ) == os::file_error::NONE, "readers share by default" );
		report.expect ( os::file_load ( path, bytes ) == os::file_error::NONE, "a file being read loads" );

	}

	files_clean ( report, folder );

}

void tests::files_let_go_after_a_while ( void* given ) {

	os::clock_rest ( 40000000 );
	static_cast < os::file* > ( given )->close ( );

}

void tests::files_replace_waits_for_a_brief_reader ( check& report ) {

#if defined ( _WIN32 )

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "read.txt" );
	os::file reader;
	os::thread closer;

	os::file_save ( path, "old", 3 );
	report.expect ( reader.open ( path, os::file_mode::READ, os::file_share::READERS ) == os::file_error::NONE && closer.start ( files_let_go_after_a_while, &reader ), "another reader holds the file" );
	report.expect ( os::file_replace ( path, "new", 3 ) == os::file_error::NONE, "replacing it waits until the reader is done" );
	closer.join ( );
	report.expect ( files_holds ( path, "new" ), "and then the file is the new one" );
	files_clean ( report, folder );

#else

	report.skip ( "only Windows keeps a file from being replaced while another program reads it" );

#endif

}

void tests::files_replace_always_moves_the_time_on ( check& report ) {

	stock::text folder;
	int64_t before = 0;
	int32_t stuck = 0;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "quick.txt" );

	os::file_replace ( path, "0", 1 );
	os::file_modified ( path, before );

	for ( int32_t i = 1; i <= 100; i++ ) {

		int64_t now = 0;

		os::file_replace ( path, i % 2 ? "1" : "2", 1 );
		os::file_modified ( path, now );
		stuck += now <= before ? 1 : 0;
		before = now;

	}

	report.same ( stuck, 0, "a hundred replacements in a row each leave a later time than the one before, however close together" );
	files_clean ( report, folder );

}

void tests::folders_where_files_are_expected_are_refused ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text inner = files_in ( folder, "inner" );
	stock::text path = files_in ( folder, "plain.txt" );
	stock::list < uint8_t > bytes;
	stock::list < os::folder_entry > entries;
	os::file file;

	os::folder_create ( inner );
	os::file_save ( path, "x", 1 );
	report.expect ( file.open ( inner, os::file_mode::READ ) == os::file_error::NOT_FILE, "opening a folder as a file says not a file" );
	report.expect ( os::file_load ( inner, bytes ) == os::file_error::NOT_FILE, "loading a folder says not a file" );
	report.expect ( os::file_save ( inner, "x", 1 ) == os::file_error::NOT_FILE, "saving over a folder says not a file" );
	report.expect ( os::file_remove ( inner ) == os::file_error::NOT_FILE, "removing a folder as a file says not a file" );
	report.expect ( os::file_is_folder ( inner ), "the folder is untouched" );
	report.expect ( os::folder_list ( path, entries ) == os::file_error::NOT_FOLDER, "listing a file says not a folder" );
	report.expect ( os::folder_create ( path ) == os::file_error::NOT_FOLDER, "making a folder where a file is says not a folder" );
	report.expect ( os::folder_create ( files_in ( folder, "plain.txt/below" ) ) == os::file_error::NOT_FOLDER, "making a folder under a file says not a folder" );
	report.expect ( os::folder_remove ( path ) == os::file_error::NOT_FOLDER, "removing a file as a folder says not a folder" );
	report.expect ( os::folder_remove_tree ( path ) == os::file_error::NOT_FOLDER, "removing a file as a tree says not a folder" );
	report.expect ( file.open ( files_in ( folder, "plain.txt/x.txt" ), os::file_mode::READ ) != os::file_error::NONE, "a file used as a folder fails" );
	report.expect ( files_holds ( path, "x" ), "the file is untouched" );
	files_clean ( report, folder );

}

void tests::closed_files_and_bad_requests_fail_cleanly ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	os::file file;
	char room [ 4 ] = { };
	int64_t got = 5;
	int64_t size = 5;

	report.expect ( !file.is_open ( ), "a new file is closed" );
	report.expect ( file.read ( room, 4, got ) == os::file_error::CLOSED && got == 0, "reading a closed file says closed" );
	report.expect ( file.write ( room, 4 ) == os::file_error::CLOSED, "writing a closed file says closed" );
	report.expect ( file.size ( size ) == os::file_error::CLOSED && size == 0, "the size of a closed file says closed" );
	report.expect ( file.seek ( 0 ) == os::file_error::CLOSED, "seeking a closed file says closed" );
	report.expect ( file.truncate ( 0 ) == os::file_error::CLOSED, "truncating a closed file says closed" );
	report.expect ( file.flush ( ) == os::file_error::CLOSED, "flushing a closed file says closed" );
	file.close ( );
	report.expect ( file.open ( "", os::file_mode::READ ) == os::file_error::BAD_PATH, "an empty path is a bad path" );
	report.expect ( file.open ( "bad\x01name", os::file_mode::READ ) == os::file_error::BAD_PATH, "a control letter is a bad path" );
	report.expect ( file.open ( "bad\xC3name", os::file_mode::READ ) == os::file_error::BAD_PATH, "broken UTF-8 is a bad path" );
	report.expect ( file.open ( files_in ( folder, "a*b" ), os::file_mode::WRITE ) == os::file_error::BAD_PATH, "a wildcard name is a bad path" );
	report.expect ( file.open ( files_in ( folder, "ok.bin" ), os::file_mode::WRITE ) == os::file_error::NONE, "a good path opens" );
	report.expect ( file.seek ( -1 ) == os::file_error::BAD_REQUEST, "a negative seek is refused" );
	report.expect ( file.read_at ( -1, room, 4, got ) == os::file_error::BAD_REQUEST, "a negative offset is refused" );
	report.expect ( file.write_at ( 0, nullptr, 4 ) == os::file_error::BAD_REQUEST, "writing from nothing is refused" );
	report.expect ( file.truncate ( -1 ) == os::file_error::BAD_REQUEST, "a negative size is refused" );

	os::file moved ( stock::move ( file ) );

	report.expect ( !file.is_open ( ) && moved.is_open ( ), "moving a file moves its handle" );
	moved.close ( );
	report.same ( os::file_error_name ( os::file_error::BUSY ), "busy", "errors have names" );
	files_clean ( report, folder );

}

void tests::names_with_spaces_and_non_ascii_letters_work ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text inner = files_in ( folder, "\xC3\xA9t\xC3\xA9 and spaces" );
	stock::text path = stock::path_join ( inner, "\xE6\x97\xA5\xE6\x9C\xAC.txt" );
	stock::list < os::folder_entry > entries;

	report.expect ( os::folder_create ( inner ) == os::file_error::NONE, "a folder with accents and spaces is made" );
	report.expect ( os::file_save ( path, "nihon", 5 ) == os::file_error::NONE, "a file with a Japanese name saves" );
	report.expect ( files_holds ( path, "nihon" ), "and loads back" );
	report.expect ( os::folder_list ( inner, entries ) == os::file_error::NONE && entries.count ( ) == 1, "the folder lists one entry" );

	if ( entries.count ( ) == 1 )
		report.same ( entries [ 0 ].name, "\xE6\x97\xA5\xE6\x9C\xAC.txt", "the listed name comes back as the same UTF-8" );

	report.expect ( os::folder_list ( folder, entries ) == os::file_error::NONE && entries.count ( ) == 1, "the outer folder lists one entry" );

	if ( entries.count ( ) == 1 )
		report.same ( entries [ 0 ].name, "\xC3\xA9t\xC3\xA9 and spaces", "the folder name comes back the same" );

	files_clean ( report, folder );

}

void tests::paths_longer_than_260_characters_work ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text deep = folder;
	stock::writer part;
	stock::list < os::folder_entry > entries;

	part.repeat ( 'd', 60 );

	while ( deep.size ( ) < FILES_PROOF_LONG )
		deep = stock::path_join ( deep, part.get ( ) );

	stock::text path = stock::path_join ( deep, "long.txt" );

	report.expect ( path.size ( ) > 260, "the path is longer than 260 characters" );
	report.expect ( os::folder_create ( deep ) == os::file_error::NONE, "a deep folder chain is made" );
	report.expect ( os::file_save ( path, "far", 3 ) == os::file_error::NONE, "a file at a long path saves" );
	report.expect ( files_holds ( path, "far" ), "and loads back" );
	report.expect ( os::file_exists ( path ), "a long path has facts" );
	report.expect ( os::file_copy ( path, stock::path_join ( deep, "copy.txt" ) ) == os::file_error::NONE, "a long path copies" );
	report.expect ( os::folder_walk ( folder, entries ) == os::file_error::NONE, "a long tree walks" );
	report.expect ( entries.count ( ) >= 6, "the walk finds every folder and both files" );
	files_clean ( report, folder );

}

void tests::files_open_everything ( const stock::text& folder ) {

	stock::list < uint8_t > bytes;
	stock::list < os::folder_entry > entries;
	os::file holder;
	os::file other;
	stock::text path = files_in ( folder, "round.txt" );

	os::file_save ( path, "data", 4 );
	os::file_load ( path, bytes );
	os::file_replace ( path, "more", 4 );
	os::file_copy ( path, files_in ( folder, "copy.txt" ), true );
	holder.open ( path, os::file_mode::READ, os::file_share::NONE );
	other.open ( path, os::file_mode::READ );
	os::file_load ( files_in ( folder, "missing" ), bytes );
	os::folder_list ( folder, entries );
	os::folder_list ( files_in ( folder, "missing" ), entries );
	os::folder_walk ( folder, entries );

}

void tests::file_work_leaks_no_handles ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	files_open_everything ( folder );

	int64_t before = os::handles_open ( );

	for ( int32_t round = 0; round < 20; round++ )
		files_open_everything ( folder );

	report.same ( os::handles_open ( ), before, "once Windows has opened what it keeps for copying, the handle count is the same after many opens and failures" );
	files_clean ( report, folder );

}
void tests::folders_are_created_with_parents_and_removed ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text deep = files_in ( folder, "a/b/c/d" );

	report.expect ( os::folder_create ( deep ) == os::file_error::NONE, "a folder is made with all its parents" );
	report.expect ( os::file_is_folder ( deep ), "the deepest folder exists" );
	report.expect ( os::folder_create ( deep ) == os::file_error::NONE, "making an existing folder succeeds" );
	report.expect ( os::folder_create ( files_in ( folder, "a/b/c/d/" ) ) == os::file_error::NONE, "a trailing slash is fine" );
	report.expect ( os::folder_remove ( files_in ( folder, "a/b" ) ) == os::file_error::NOT_EMPTY, "removing a folder with contents says not empty" );
	report.expect ( os::folder_remove ( deep ) == os::file_error::NONE, "an empty folder is removed" );
	report.expect ( !os::file_exists ( deep ), "the removed folder is gone" );
	os::file_save ( files_in ( folder, "a/b/c/file.txt" ), "x", 1 );
	report.expect ( os::folder_remove_tree ( files_in ( folder, "a" ) ) == os::file_error::NONE, "a whole tree is removed" );
	report.expect ( !os::file_exists ( files_in ( folder, "a" ) ), "the tree is gone" );
	files_clean ( report, folder );

}

void tests::folder_listings_are_sorted_and_carry_facts ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::list < os::folder_entry > entries;

	os::file_save ( files_in ( folder, "b.txt" ), "bbb", 3 );
	os::file_save ( files_in ( folder, "Z.txt" ), "z", 1 );
	os::file_save ( files_in ( folder, "a.txt" ), "aaaaa", 5 );
	os::folder_create ( files_in ( folder, "c" ) );
	report.expect ( os::folder_list ( folder, entries ) == os::file_error::NONE, "the folder lists" );
	report.same ( entries.count ( ), 4, "every entry is listed and the dot entries are not" );

	if ( entries.count ( ) == 4 ) {

		report.same ( entries [ 0 ].name, "Z.txt", "upper case sorts first by byte" );
		report.same ( entries [ 1 ].name, "a.txt", "then a" );
		report.same ( entries [ 2 ].name, "b.txt", "then b" );
		report.same ( entries [ 3 ].name, "c", "then the folder" );
		report.same ( entries [ 1 ].size, 5, "a file entry carries its size" );
		report.expect ( !entries [ 1 ].folder && entries [ 3 ].folder, "entries say which are folders" );
		report.expect ( entries [ 1 ].modified > 1700000000000000000ll, "entries carry a modified time" );

	}

	report.expect ( os::folder_list ( files_in ( folder, "c" ), entries ) == os::file_error::NONE && entries.empty ( ), "an empty folder lists nothing" );
	files_clean ( report, folder );

}

void tests::folder_walks_visit_the_whole_tree_in_order ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::list < os::folder_entry > entries;
	const char* wanted [ ] = { "a.txt", "c", "c/d.txt", "c/e", "c/e/f.txt", "z.txt" };

	os::folder_create ( files_in ( folder, "c/e" ) );
	os::file_save ( files_in ( folder, "z.txt" ), "z", 1 );
	os::file_save ( files_in ( folder, "a.txt" ), "a", 1 );
	os::file_save ( files_in ( folder, "c/d.txt" ), "d", 1 );
	os::file_save ( files_in ( folder, "c/e/f.txt" ), "f", 1 );
	report.expect ( os::folder_walk ( folder, entries ) == os::file_error::NONE, "the tree walks" );
	report.same ( entries.count ( ), 6, "every file and folder is visited" );

	for ( int32_t i = 0; i < 6 && i < entries.count ( ); i++ )
		report.same ( entries [ i ].name, wanted [ i ], "entries come parent first, sorted, relative to the root" );

	report.expect ( os::folder_walk ( files_in ( folder, "none" ), entries ) == os::file_error::NOT_FOUND, "walking a missing folder says not found" );
	files_clean ( report, folder );

}

void tests::known_places_are_found ( check& report ) {

	stock::text temp;
	stock::text program;
	stock::text program_folder;
	stock::text current;
	stock::text settings;

	report.expect ( os::folder_temp ( temp ) == os::file_error::NONE, "the temp folder is found" );
	report.expect ( os::file_is_folder ( temp ), "the temp folder exists" );
	report.expect ( temp.find ( "\\" ) < 0 && !temp.ends ( "/" ), "the temp folder uses forward slashes and no trailing slash" );
	bool windows = os::system_now ( ) == os::system_kind::WINDOWS;

	report.expect ( os::program_path ( program ) == os::file_error::NONE, "the program path is found" );
	report.expect ( ( windows ? program.ends ( ".exe" ) || program.ends ( ".com" ) : stock::path_name ( program ) == "lathe" ) && os::file_exists ( program ), "the program path names the running program" );

	if ( windows )
		report.expect ( os::subsystem_of ( program ) == ( program.ends ( ".com" ) ? SUBSYSTEM_CONSOLE : SUBSYSTEM_WINDOWED ), "lathe.exe is a windowed program and lathe.com its console copy" );
	report.expect ( os::folder_program ( program_folder ) == os::file_error::NONE, "the program folder is found" );
	report.same ( program_folder, stock::path_parent ( program ).get ( ), "the program folder holds the program" );
	report.expect ( os::folder_current ( current ) == os::file_error::NONE && os::file_is_folder ( current ), "the current folder is found" );
	report.expect ( os::folder_settings ( "lathe", settings ) == os::file_error::NONE, "the settings folder is found" );
	report.expect ( settings.ends ( "/lathe" ) && settings.find ( "\\" ) < 0, "the settings folder is named for the program" );

}

void tests::paths_join_and_split_into_parent_name_stem_and_extension ( check& report ) {

	report.same ( stock::path_join ( "a/b", "c.txt" ), "a/b/c.txt", "join adds one slash" );
	report.same ( stock::path_join ( "a/b/", "c.txt" ), "a/b/c.txt", "join does not double a slash" );
	report.same ( stock::path_join ( "", "c.txt" ), "c.txt", "join onto nothing is the name" );
	report.same ( stock::path_join ( "a", "" ), "a", "joining nothing is the folder" );
	report.same ( stock::path_join ( "a", "C:/x" ), "C:/x", "joining an absolute path gives that path" );
	report.same ( stock::path_join ( "a", "game:/x" ), "game:/x", "joining a mount path gives that path" );
	report.same ( stock::path_join ( "C:/", "x" ), "C:/x", "join onto a drive root" );
	report.same ( stock::path_parent ( "a/b/c.txt" ), "a/b", "the parent drops the last part" );
	report.same ( stock::path_parent ( "a/b/" ), "a", "a trailing slash is not a part" );
	report.same ( stock::path_parent ( "a//b" ), "a", "repeated slashes go with the part" );
	report.same ( stock::path_parent ( "a" ), "", "a bare name has no parent" );
	report.same ( stock::path_parent ( "C:/a" ), "C:/", "the parent of a top folder is the drive root" );
	report.same ( stock::path_parent ( "C:/" ), "C:/", "the parent of a root is the root" );
	report.same ( stock::path_parent ( "/a" ), "/", "the parent under a slash root is the slash" );
	report.same ( stock::path_parent ( "//server/share/x" ), "//server/share", "the parent in a network path stops at the share" );
	report.same ( stock::path_parent ( "game:/textures/rock.png" ), "game:/textures", "mount paths have parents" );
	report.same ( stock::path_name ( "a/b/c.txt" ), "c.txt", "the name is the last part" );
	report.same ( stock::path_name ( "a/b/" ), "b", "the name ignores a trailing slash" );
	report.same ( stock::path_name ( "c.txt" ), "c.txt", "a bare name is its own name" );
	report.same ( stock::path_name ( "C:/" ), "", "a root has no name" );
	report.same ( stock::path_stem ( "a/rock.tar.gz" ), "rock.tar", "the stem drops the last extension" );
	report.same ( stock::path_extension ( "a/rock.tar.gz" ), "gz", "the extension is after the last dot, without it" );
	report.same ( stock::path_extension ( "a.b/rock" ), "", "a dot in a folder is not an extension" );
	report.same ( stock::path_stem ( ".hidden" ), ".hidden", "a leading dot is not an extension" );
	report.same ( stock::path_extension ( ".hidden" ), "", "so there is no extension" );
	report.same ( stock::path_extension ( "end." ), "", "a trailing dot gives no extension" );
	report.same ( stock::path_stem ( ".." ), "..", "dot dot is its own stem" );

}

void tests::paths_normalize_dots_and_slashes ( check& report ) {

	const char* given [ ] = { "a/./b", "a/b/../c", "a//b///c", "a\\b\\c", "a/b/", "./a", "../a/../../b", "a/..", ".", "", "C:/a/../..", "C:\\x\\.\\y\\..", "/a/../../b", "//server/share/a/../b", "//server/share", "game:/textures/../sounds//hit.wav", "C:", "C:a/../b" };
	const char* wanted [ ] = { "a/b", "a/c", "a/b/c", "a/b/c", "a/b", "a", "../../b", ".", ".", "", "C:/", "C:/x", "/b", "//server/share/b", "//server/share", "game:/sounds/hit.wav", "C:", "C:b" };

	for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof ( given ) / sizeof ( given [ 0 ] ) ); i++ ) {

		stock::writer what;

		what.add ( "normalizing " ).add ( given [ i ] );
		report.same ( stock::path_normalize ( given [ i ] ), wanted [ i ], what.get ( ) );

	}

}

void tests::paths_know_absolute_from_relative ( check& report ) {

	report.expect ( stock::path_is_absolute ( "C:/a" ), "a drive path is absolute" );
	report.expect ( stock::path_is_absolute ( "c:/" ), "a drive root is absolute" );
	report.expect ( stock::path_is_absolute ( "/a" ), "a slash root is absolute" );
	report.expect ( stock::path_is_absolute ( "//server/share" ), "a network path is absolute" );
	report.expect ( stock::path_is_absolute ( "game:/a" ), "a mount path is absolute" );
	report.expect ( !stock::path_is_absolute ( "a/b" ), "a plain path is relative" );
	report.expect ( stock::path_join ( "D:/game", "C:\\art\\hero.png" ) == "C:\\art\\hero.png", "a name with its own drive is not put under the folder, however its slashes lean" );
	report.expect ( !stock::path_is_absolute ( "./a" ), "a dot path is relative" );
	report.expect ( !stock::path_is_absolute ( "C:a" ), "a drive path without a slash is relative" );
	report.expect ( !stock::path_is_absolute ( "" ), "nothing is relative" );
	report.expect ( !stock::path_is_absolute ( "a b:/x" ), "a space ends a mount name" );

}

void tests::paths_relative_to_a_base ( check& report ) {

	stock::text out;

	report.expect ( stock::path_relative_to ( "C:/a/b/c.txt", "C:/a", out ), "a path below its base is relative" );
	report.same ( out, "b/c.txt", "the relative path walks down" );
	report.expect ( stock::path_relative_to ( "C:/a/x", "C:/a/b/c", out ), "a sibling path is relative" );
	report.same ( out, "../../x", "the relative path walks up then down" );
	report.expect ( stock::path_relative_to ( "C:/a", "c:/a/", out ), "drive letters match in any case" );
	report.same ( out, ".", "the same folder is a dot" );
	report.expect ( stock::path_relative_to ( "C:\\a\\.\\b", "C:/a/z/..", out ), "both sides are normalized first" );
	report.same ( out, "b", "after normalizing" );
	report.expect ( stock::path_relative_to ( "a/b", "a", out ), "relative paths relate too" );
	report.same ( out, "b", "relative under relative" );
	report.expect ( stock::path_relative_to ( "x", ".", out ), "a path relates to the dot folder" );
	report.same ( out, "x", "relative to dot is itself" );
	report.expect ( !stock::path_relative_to ( "D:/a", "C:/a", out ), "different drives do not relate" );
	report.same ( out, "", "a failure leaves nothing" );
	report.expect ( !stock::path_relative_to ( "C:/a", "a", out ), "absolute and relative do not relate" );
	report.expect ( stock::path_within ( "c:/a/b/c.txt", "C:/a", out ) && out == "b/c.txt" && stock::path_within ( "C:/a/..b", "C:/a", out ) && out == "..b", "a path inside a folder is named from it" );
	report.expect ( !stock::path_within ( "C:/a/x", "C:/a/b", out ) && !stock::path_within ( "C:/a", "C:/a/b", out ) && !stock::path_within ( "C:/a/b/../x", "C:/a/b", out ), "a path beside or above the folder is not inside it" );
	report.expect ( !stock::path_relative_to ( "a", "../b", out ), "a base above the start cannot be climbed out of" );
	report.expect ( stock::path_relative_to ( "../a", "../b", out ), "shared leading climbs are fine" );
	report.same ( out, "../a", "and relate" );

}

void tests::maps_read_a_file_and_write_through_to_it ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "mapped.bin" );
	stock::list < uint8_t > pattern;
	stock::list < uint8_t > back;
	bool right = true;

	for ( int32_t i = 0; i < 100000; i++ )
		pattern.push ( static_cast < uint8_t > ( i * 13 + ( i >> 9 ) ) );

	os::file_save ( path, pattern );

	{

		os::file_map view;

		report.expect ( view.open ( path, os::map_mode::READ ) == os::file_error::NONE, "a file maps read-only" );
		report.same ( view.size, pattern.count ( ), "the map covers the whole file" );
		report.expect ( view.data != nullptr && !view.writable, "the map has data and is read-only" );

		for ( int32_t i = 0; i < pattern.count ( ) && view.data; i++ )
			right = right && view.data [ i ] == pattern [ i ];

		report.expect ( right, "the mapped bytes are the file's bytes" );
		report.expect ( os::file_save ( path, "x", 1 ) == os::file_error::BUSY, "a mapped file cannot be overwritten" );
		report.expect ( os::file_remove ( path ) == os::file_error::BUSY, "a mapped file cannot be removed" );

		os::file_map second;

		report.expect ( second.open ( path, os::map_mode::READ ) == os::file_error::NONE, "a file maps read-only twice" );

	}

	{

		os::file_map edit;

		report.expect ( edit.open ( path, os::map_mode::WRITE ) == os::file_error::NONE, "a file maps read-write" );
		report.expect ( edit.writable && edit.size == pattern.count ( ), "the read-write map covers the file" );

		if ( edit.data ) {

			edit.data [ 0 ] = 'L';
			edit.data [ 99999 ] = 'Z';

		}

		report.expect ( edit.flush ( ) == os::file_error::NONE, "a read-write map flushes" );

		os::file_map moved ( stock::move ( edit ) );

		report.expect ( !edit.is_open ( ) && moved.is_open ( ), "a map moves" );

	}

	report.expect ( os::file_load ( path, back ) == os::file_error::NONE && back.count ( ) == pattern.count ( ), "the file loads after unmapping" );
	report.expect ( back.count ( ) == 100000 && back [ 0 ] == 'L' && back [ 99999 ] == 'Z' && back [ 1 ] == pattern [ 1 ], "writes through the map reach the file" );
	report.expect ( os::file_remove ( path ) == os::file_error::NONE, "an unmapped file is removed" );
	files_clean ( report, folder );

}

void tests::maps_grow_empty_files_and_fail_cleanly ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text path = files_in ( folder, "empty.bin" );
	int64_t before = os::handles_open ( );
	int64_t size = 0;

	os::file_save ( path, nullptr, 0 );

	{

		os::file_map view;

		report.expect ( view.open ( path, os::map_mode::READ ) == os::file_error::NONE, "an empty file maps" );
		report.expect ( view.is_open ( ) && view.size == 0 && view.data == nullptr, "an empty map has no data" );
		report.expect ( view.flush ( ) == os::file_error::NONE, "an empty map flushes" );
		report.expect ( view.open ( path, os::map_mode::READ, 10 ) == os::file_error::BAD_REQUEST, "a read map cannot ask for a size" );
		report.expect ( view.open ( path, os::map_mode::WRITE, -1 ) == os::file_error::BAD_REQUEST, "a negative size is refused" );
		report.expect ( view.open ( path, os::map_mode::WRITE, 8192 ) == os::file_error::NONE, "a write map grows a file" );
		report.expect ( view.size == 8192 && view.data && view.data [ 8191 ] == 0, "the grown part is zeros" );

	}

	report.expect ( os::file_size ( path, size ) == os::file_error::NONE && size == 8192, "the file keeps the grown size" );

	{

		os::file_map view;

		report.expect ( view.open ( files_in ( folder, "made.bin" ), os::map_mode::WRITE, 100 ) == os::file_error::NONE, "a write map with a size makes a missing file" );
		report.expect ( view.open ( files_in ( folder, "missing.bin" ), os::map_mode::READ ) == os::file_error::NOT_FOUND, "mapping a missing file says not found" );
		report.expect ( !view.is_open ( ), "a failed map is closed" );
		report.expect ( view.open ( files_in ( folder, "missing.bin" ), os::map_mode::WRITE ) == os::file_error::NOT_FOUND, "a write map without a size needs the file" );
		report.expect ( view.open ( folder, os::map_mode::READ ) == os::file_error::NOT_FILE, "mapping a folder says not a file" );
		report.expect ( view.flush ( ) == os::file_error::CLOSED, "flushing a closed map says closed" );

	}

	{

		os::file holder;
		os::file_map view;

		holder.open ( path, os::file_mode::UPDATE, os::file_share::NONE );
		report.expect ( view.open ( path, os::map_mode::READ ) == os::file_error::BUSY, "mapping a file held without sharing says busy" );

	}

	report.same ( os::handles_open ( ), before, "maps leak no handles" );
	files_clean ( report, folder );

}

void tests::files_watch_gather ( os::folder_watch& watch, stock::list < os::watch_event >& out ) {

	int64_t start = os::clock_now ( );
	int64_t heard = start;

	out.clear ( );

	for ( ;; ) {

		int32_t before = out.count ( );

		watch.poll ( out );

		int64_t now = os::clock_now ( );

		if ( out.count ( ) > before )
			heard = now;

		if ( now - start > FILES_PROOF_WATCH_LIMIT )
			return;

		if ( !out.empty ( ) && watch.pending.empty ( ) && now - heard > watch.settle * 3 )
			return;

		os::clock_rest ( 5000000 );

	}

}

bool tests::files_watch_one ( check& report, os::folder_watch& watch, os::watch_change change, const char* path, const char* what ) {

	stock::list < os::watch_event > got;
	stock::writer line;

	files_watch_gather ( watch, got );
	line.add ( what ).add ( ": " );

	for ( const os::watch_event& each : got )
		line.add ( os::watch_change_name ( each.change ) ).letter ( ' ' ).add ( each.path ).add ( "; " );

	bool right = got.count ( ) == 1 && got [ 0 ].change == change && got [ 0 ].path == path;

	return report.expect ( right, line.get ( ) );

}

void tests::watches_report_created_changed_renamed_and_removed ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::list < os::watch_event > got;

	{

		os::folder_watch watch;

		watch.settle = FILES_PROOF_SETTLE;
		report.expect ( watch.start ( folder ) == os::file_error::NONE, "a folder is watched" );
		os::file_save ( files_in ( folder, "a.txt" ), "one", 3 );
		files_watch_one ( report, watch, os::watch_change::CREATED, "a.txt", "a new file gives one created event" );

		for ( int32_t i = 0; i < 5; i++ )
			os::file_save ( files_in ( folder, "a.txt" ), "several", 7 - i );

		files_watch_one ( report, watch, os::watch_change::CHANGED, "a.txt", "a burst of saves gives one changed event" );
		os::file_rename ( files_in ( folder, "a.txt" ), files_in ( folder, "b.txt" ) );
		files_watch_gather ( watch, got );
		report.expect ( got.count ( ) == 1 && got [ 0 ].change == os::watch_change::RENAMED, "a rename gives one renamed event" );

		if ( got.count ( ) == 1 ) {

			report.same ( got [ 0 ].path, "b.txt", "the renamed event has the new name" );
			report.same ( got [ 0 ].old_path, "a.txt", "and the old name" );

		}

		os::file_remove ( files_in ( folder, "b.txt" ) );
		files_watch_one ( report, watch, os::watch_change::REMOVED, "b.txt", "removing gives one removed event" );
		os::file_save ( files_in ( folder, "brief.txt" ), "x", 1 );
		os::file_remove ( files_in ( folder, "brief.txt" ) );
		os::file_save ( files_in ( folder, "marker.txt" ), "x", 1 );
		files_watch_one ( report, watch, os::watch_change::CREATED, "marker.txt", "a file made and removed inside one burst gives nothing" );
		watch.stop ( );
		report.expect ( !watch.watching ( ), "a stopped watch is not watching" );

	}

	files_clean ( report, folder );

}

void tests::watches_turn_a_safe_replace_into_one_change ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	os::file_save ( files_in ( folder, "data.txt" ), "old", 3 );

	{

		os::folder_watch watch;

		watch.settle = FILES_PROOF_SETTLE;
		report.expect ( watch.start ( folder ) == os::file_error::NONE, "a folder is watched" );
		os::file_replace ( files_in ( folder, "data.txt" ), "new contents", 12 );
		files_watch_one ( report, watch, os::watch_change::CHANGED, "data.txt", "a safe replace gives one changed event for the target" );
		os::file_replace ( files_in ( folder, "fresh.txt" ), "new", 3 );
		files_watch_one ( report, watch, os::watch_change::CREATED, "fresh.txt", "a safe replace of a missing file gives one created event" );

	}

	files_clean ( report, folder );

}

void tests::watches_see_new_folders_and_files_deep_in_the_tree ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::list < os::watch_event > got;

	os::folder_create ( files_in ( folder, "old/inner" ) );

	{

		os::folder_watch watch;

		watch.settle = FILES_PROOF_SETTLE;
		report.expect ( watch.start ( folder ) == os::file_error::NONE, "a folder is watched" );
		os::file_save ( files_in ( folder, "old/inner/deep.txt" ), "x", 1 );
		files_watch_one ( report, watch, os::watch_change::CREATED, "old/inner/deep.txt", "a file deep in the tree gives one event with its relative path" );
		os::folder_create ( files_in ( folder, "sub/deeper" ) );
		os::file_save ( files_in ( folder, "sub/deeper/c.txt" ), "x", 1 );
		files_watch_gather ( watch, got );
		report.same ( got.count ( ), 3, "two new folders and a file give three events" );

		if ( got.count ( ) == 3 ) {

			report.same ( got [ 0 ].path, "sub", "the outer folder comes first" );
			report.same ( got [ 1 ].path, "sub/deeper", "then the inner folder" );
			report.same ( got [ 2 ].path, "sub/deeper/c.txt", "then the file" );
			report.expect ( got [ 2 ].change == os::watch_change::CREATED, "all are created" );

		}

	}

	files_clean ( report, folder );

}

void tests::watches_fail_cleanly_and_stay_quiet_when_nothing_changes ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::list < os::watch_event > got;
	int64_t before = os::handles_open ( );

	os::file_save ( files_in ( folder, "plain.txt" ), "x", 1 );

	{

		os::folder_watch watch;

		report.expect ( watch.poll ( got ) == os::file_error::CLOSED, "polling an idle watch says closed" );
		report.expect ( watch.start ( files_in ( folder, "missing" ) ) == os::file_error::NOT_FOUND, "watching a missing folder says not found" );
		report.expect ( watch.start ( files_in ( folder, "plain.txt" ) ) == os::file_error::NOT_FOLDER, "watching a file says not a folder" );
		report.expect ( !watch.watching ( ), "a failed start is not watching" );
		watch.settle = FILES_PROOF_SETTLE;
		report.expect ( watch.start ( folder ) == os::file_error::NONE, "a folder is watched" );

		int64_t start = os::clock_now ( );

		while ( os::clock_now ( ) - start < 300000000ll ) {

			report.expect ( watch.poll ( got ) == os::file_error::NONE, "polling never blocks or fails" );
			os::clock_rest ( 10000000 );

		}

		report.same ( got.count ( ), 0, "a quiet folder gives no events" );
		report.expect ( watch.start ( folder ) == os::file_error::NONE, "a watch restarts" );
		watch.stop ( );
		watch.stop ( );

	}

	report.same ( os::handles_open ( ), before, "watches leak no handles" );
	report.same ( os::watch_change_name ( os::watch_change::RENAMED ), "renamed", "changes have names" );
	files_clean ( report, folder );

}

void tests::files_tests ( suite& into ) {

	into.add ( "files_write_read_seek_and_truncate", files_write_read_seek_and_truncate );
	into.add ( "files_read_and_write_at_offsets", files_read_and_write_at_offsets );
	into.add ( "whole_files_save_load_and_replace", whole_files_save_load_and_replace );
	into.add ( "file_facts_report_existence_kind_size_and_time", file_facts_report_existence_kind_size_and_time );
	into.add ( "files_remove_rename_and_copy", files_remove_rename_and_copy );
	into.add ( "missing_files_fail_with_not_found", missing_files_fail_with_not_found );
	into.add ( "files_held_without_sharing_report_busy", files_held_without_sharing_report_busy );
	into.add ( "files_replace_waits_for_a_brief_reader", files_replace_waits_for_a_brief_reader );
	into.add ( "files_replace_always_moves_the_time_on", files_replace_always_moves_the_time_on );
	into.add ( "folders_where_files_are_expected_are_refused", folders_where_files_are_expected_are_refused );
	into.add ( "closed_files_and_bad_requests_fail_cleanly", closed_files_and_bad_requests_fail_cleanly );
	into.add ( "names_with_spaces_and_non_ascii_letters_work", names_with_spaces_and_non_ascii_letters_work );
	into.add ( "paths_longer_than_260_characters_work", paths_longer_than_260_characters_work );
	into.add ( "file_work_leaks_no_handles", file_work_leaks_no_handles );
	into.add ( "folders_are_created_with_parents_and_removed", folders_are_created_with_parents_and_removed );
	into.add ( "folder_listings_are_sorted_and_carry_facts", folder_listings_are_sorted_and_carry_facts );
	into.add ( "folder_walks_visit_the_whole_tree_in_order", folder_walks_visit_the_whole_tree_in_order );
	into.add ( "known_places_are_found", known_places_are_found );
	into.add ( "paths_join_and_split_into_parent_name_stem_and_extension", paths_join_and_split_into_parent_name_stem_and_extension );
	into.add ( "paths_normalize_dots_and_slashes", paths_normalize_dots_and_slashes );
	into.add ( "paths_know_absolute_from_relative", paths_know_absolute_from_relative );
	into.add ( "paths_relative_to_a_base", paths_relative_to_a_base );
	into.add ( "maps_read_a_file_and_write_through_to_it", maps_read_a_file_and_write_through_to_it );
	into.add ( "maps_grow_empty_files_and_fail_cleanly", maps_grow_empty_files_and_fail_cleanly );
	into.add ( "watches_report_created_changed_renamed_and_removed", watches_report_created_changed_renamed_and_removed );
	into.add ( "watches_turn_a_safe_replace_into_one_change", watches_turn_a_safe_replace_into_one_change );
	into.add ( "watches_see_new_folders_and_files_deep_in_the_tree", watches_see_new_folders_and_files_deep_in_the_tree );
	into.add ( "watches_fail_cleanly_and_stay_quiet_when_nothing_changes", watches_fail_cleanly_and_stay_quiet_when_nothing_changes );

}