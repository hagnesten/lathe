#include "tests/billets_tests/billets_tests.h"
#include "tests/squeezing_tests/squeezing_tests.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"

tests::billets_bench::~billets_bench ( ) {

	content::mounting_drop ( game );
	os::folder_remove_tree ( root );

}

bool tests::billets_make ( billets_bench& bench, check& report ) {

	stock::list < uint8_t > bytes;

	if ( !report.expect ( os::folder_temp_make ( "lathe-billets", bench.root ) == os::file_error::NONE, "a folder is made for the packs" ) )
		return false;

	bench.game = stock::path_join ( bench.root, "Game" );
	os::folder_create ( bench.game );
	os::folder_create ( stock::path_join ( bench.game, "art" ) );
	squeezing_sample ( 1, 3000000, bytes );
	billets_put ( bench, "art/noise.bin", bytes );
	squeezing_sample ( 3, 200000, bytes );
	billets_put ( bench, "words.txt", bytes );
	billets_put ( bench, "art/again.txt", bytes );
	bytes.clear ( );
	billets_put ( bench, "empty", bytes );

	return true;

}

void tests::billets_put ( billets_bench& bench, const char* path, const stock::list < uint8_t >& bytes ) {

	content::billet_source source;

	source.path = stock::text ( path );
	source.file = stock::path_join ( bench.game, path );
	os::file_save ( source.file, bytes );

	for ( const content::billet_source& one : bench.files )
		if ( one.path == path )
			return;

	source.id.high = static_cast < uint64_t > ( bench.files.count ( ) + 1 );
	bench.files.push ( source );

}

void tests::billets_take_out ( billets_bench& bench, const char* path ) {

	for ( int32_t i = bench.files.count ( ) - 1; i >= 0; i-- )
		if ( bench.files [ i ].path == path )
			bench.files.remove ( i );

}

bool tests::billets_holds ( const content::billet& in, const char* path, const stock::list < uint8_t >& wanted ) {

	const content::billet_entry* found = content::billet_find ( in, stock::text ( path ) );
	stock::list < uint8_t > bytes;

	return found && !found->gone && content::billet_load ( in, *found, bytes ) && bytes.count ( ) == wanted.count ( ) && stock::bytes_equal ( bytes.data ( ), wanted.data ( ), wanted.count ( ) );

}

void tests::billets_give_back_every_file ( check& report ) {

	billets_bench bench;
	content::billet_report made;
	content::billet pack;
	stock::text why;
	stock::list < uint8_t > noise;
	stock::list < uint8_t > words;
	stock::list < uint8_t > nothing;

	if ( !billets_make ( bench, report ) )
		return;

	stock::text file = stock::path_join ( bench.root, "game.billet" );

	squeezing_sample ( 1, 3000000, noise );
	squeezing_sample ( 3, 200000, words );

	if ( !report.expect ( content::billet_write ( file, bench.files, nullptr, made, why ) && content::billet_open ( file, nullptr, pack, why ), why.get ( ) ) )
		return;

	report.expect ( made.files == 4 && made.changed == 4 && made.raw == 3400000 && made.written < 3100000, "random bytes stay as they are and words get small" );
	report.expect ( made.shared > 0, "the second file with the same words takes no room" );
	report.expect ( billets_holds ( pack, "art/noise.bin", noise ) && billets_holds ( pack, "words.txt", words ) && billets_holds ( pack, "art/again.txt", words ) && billets_holds ( pack, "empty", nothing ), "every file comes back" );
	report.expect ( content::billet_find ( pack, stock::text ( "ART\\Noise.bin" ) ) != nullptr && !content::billet_find ( pack, stock::text ( "art/gone.bin" ) ), "case and the way a slash leans make no difference" );

	content::asset_id second;

	second.high = 2;
	report.expect ( pack.ids.find ( second ) && pack.list.entries [ *pack.ids.find ( second ) ].path == "words.txt", "a file is found by its asset id" );

}

void tests::billets_come_out_the_same_every_time ( check& report ) {

	billets_bench bench;
	content::billet_report made;
	stock::text why;
	stock::list < uint8_t > first;
	stock::list < uint8_t > second;

	if ( !billets_make ( bench, report ) )
		return;

	content::billet_write ( stock::path_join ( bench.root, "one.billet" ), bench.files, nullptr, made, why );

	stock::list < content::billet_source > turned;

	for ( int32_t i = bench.files.count ( ) - 1; i >= 0; i-- )
		turned.push ( bench.files [ i ] );

	content::billet_write ( stock::path_join ( bench.root, "two.billet" ), turned, nullptr, made, why );
	os::file_load ( stock::path_join ( bench.root, "one.billet" ), first );
	os::file_load ( stock::path_join ( bench.root, "two.billet" ), second );
	report.expect ( !first.empty ( ) && first.count ( ) == second.count ( ) && stock::bytes_equal ( first.data ( ), second.data ( ), first.count ( ) ), "the same files give the same bytes in any order" );
	bench.files.push ( bench.files [ 0 ] );
	report.expect ( !content::billet_write ( stock::path_join ( bench.root, "two.billet" ), bench.files, nullptr, made, why ) && why.find ( "art/" ) >= 0, "two files in one place are refused by name" );
	os::file_load ( stock::path_join ( bench.root, "two.billet" ), first );
	report.same ( first.count ( ), second.count ( ), "and the pack that was there is left alone" );

}

void tests::billets_patch_holds_only_what_changed ( check& report ) {

	billets_bench bench;
	content::billet_report whole;
	content::billet_report made;
	content::billet base;
	content::billet patch;
	content::billet lost;
	stock::text why;
	stock::list < uint8_t > noise;

	if ( !billets_make ( bench, report ) )
		return;

	stock::text base_file = stock::path_join ( bench.root, "game.billet" );
	stock::text patch_file = stock::path_join ( bench.root, "patch.billet" );

	if ( !report.expect ( content::billet_write ( base_file, bench.files, nullptr, whole, why ) && content::billet_open ( base_file, nullptr, base, why ), why.get ( ) ) )
		return;

	squeezing_sample ( 1, 3000000, noise );

	const uint8_t added [ 3 ] = { 'n', 'e', 'w' };
	stock::list < uint8_t > changed;

	changed.add ( noise.data ( ), 1000000 );
	changed.add ( added, 3 );
	changed.add ( noise.data ( ) + 1000000, 2000000 );
	billets_put ( bench, "art/noise.bin", changed );
	billets_take_out ( bench, "words.txt" );

	if ( !report.expect ( content::billet_write ( patch_file, bench.files, &base, made, why ) && content::billet_open ( patch_file, &base, patch, why ), why.get ( ) ) )
		return;

	report.expect ( made.changed == 1 && made.gone == 1, "one file changed and one went" );
	report.expect ( made.written < 1200000, "three bytes put into the middle of three million cost the blocks around them, not the file" );
	report.expect ( billets_holds ( patch, "art/noise.bin", changed ), "the changed file reads from both packs" );
	report.expect ( content::billet_find ( patch, stock::text ( "words.txt" ) ) && content::billet_find ( patch, stock::text ( "words.txt" ) )->gone, "the file taken out is marked" );
	report.expect ( !content::billet_open ( patch_file, nullptr, lost, why ) && why.find ( "another version" ) >= 0, "a patch without its game is refused" );

}

void tests::billets_mounted_stand_in_for_files ( check& report ) {

	billets_bench bench;
	content::billet_report made;
	stock::text why;
	stock::list < uint8_t > words;
	stock::list < uint8_t > read;
	int64_t size = 0;

	if ( !billets_make ( bench, report ) )
		return;

	stock::text base_file = stock::path_join ( bench.root, "game.billet" );
	stock::text patch_file = stock::path_join ( bench.root, "patch.billet" );
	stock::text place = stock::path_join ( bench.game, "art/again.txt" );
	content::billet base;

	content::billet_write ( base_file, bench.files, nullptr, made, why );
	content::billet_open ( base_file, nullptr, base, why );
	squeezing_sample ( 3, 100, words );
	billets_put ( bench, "art/again.txt", words );
	billets_take_out ( bench, "words.txt" );
	content::billet_write ( patch_file, bench.files, &base, made, why );
	os::folder_remove_tree ( bench.game );
	report.expect ( !content::mounting_exists ( place ), "the loose files are gone" );
	report.expect ( content::mounting_add ( bench.game, base_file, why ) && content::mounting_size ( place, size ) == os::file_error::NONE && size == 200000, "the pack answers for them" );
	report.expect ( !content::mounting_fetch ( place, "a file", 199999, read, why, "again.txt" ) && read.empty ( ) && why.starts ( "again.txt is " ), why.get ( ) );
	report.expect ( content::mounting_fetch ( place, "a file", 200000, read, why, "again.txt" ) && read.count ( ) == 200000, "a file is read up to the limit and refused past it, before anything of it is read" );
	report.expect ( content::mounting_add ( bench.game, patch_file, why ) && content::mounting_load ( place, read ) == os::file_error::NONE && read.count ( ) == 100, "a pack mounted later wins" );
	report.expect ( !content::mounting_exists ( stock::path_join ( bench.game, "words.txt" ) ) && content::mounting_exists ( stock::path_join ( bench.game, "art/noise.bin" ) ), "what it took out is gone and the rest still reads from below" );
	report.expect ( !content::mounting_exists ( stock::path_join ( bench.root, "Gamer/words.txt" ) ), "a folder beside it is not answered for" );
	content::mounting_drop ( bench.game );
	report.expect ( !content::mounting_exists ( place ) && !content::mounting_now.list, "and nothing is left after it is dropped" );

}

void tests::billets_refuse_damage ( check& report ) {

	billets_bench bench;
	content::billet_report made;
	stock::text why;
	stock::list < uint8_t > good;
	stock::random_state random = stock::random_seeded ( 4 );

	if ( !report.expect ( os::folder_temp_make ( "lathe-billets", bench.root ) == os::file_error::NONE, "a folder is made for the packs" ) )
		return;

	bench.game = bench.root;

	stock::list < uint8_t > words;

	for ( int32_t i = 0; i < 6; i++ ) {

		const char* names [ 6 ] = { "a", "b", "c", "d", "e", "f" };

		squeezing_sample ( 2 + i % 4, 5000, words );
		billets_put ( bench, names [ i ], words );

	}

	stock::text file = stock::path_join ( bench.root, "game.billet" );
	stock::text hurt_file = stock::path_join ( bench.root, "hurt.billet" );

	content::billet_write ( file, bench.files, nullptr, made, why );
	os::file_load ( file, good );

	for ( int32_t round = 0; round < BILLETS_ROUNDS; round++ ) {

		stock::list < uint8_t > hurt;
		content::billet pack;
		uint32_t size = static_cast < uint32_t > ( good.count ( ) );

		hurt.add ( good.data ( ), good.count ( ) );

		if ( round % 5 == 0 )
			hurt.cut ( static_cast < int32_t > ( stock::random_next ( random ) % size ) );
		else
			for ( int32_t i = 0; i <= round % 3; i++ )
				hurt [ static_cast < int32_t > ( stock::random_next ( random ) % ( round % 2 ? BILLET_HEAD : size ) ) ] ^= static_cast < uint8_t > ( stock::random_next ( random ) % 255 + 1 );

		os::file_save ( hurt_file, hurt );
		why = stock::text ( );

		if ( !content::billet_open ( hurt_file, nullptr, pack, why ) ) {

			report.expect ( !why.empty ( ), "a damaged pack is refused with a reason" );

			continue;

		}

		for ( const content::billet_entry& entry : pack.list.entries ) {

			stock::list < uint8_t > read;
			stock::list < uint8_t > wanted;

			os::file_load ( stock::path_join ( bench.game, entry.path ), wanted );

			if ( content::billet_load ( pack, entry, read ) )
				report.expect ( read.count ( ) == wanted.count ( ) && stock::bytes_equal ( read.data ( ), wanted.data ( ), wanted.count ( ) ), "a file that still reads is whole" );

		}

	}

}

void tests::billets_tests ( suite& into ) {

	into.add ( "billets_give_back_every_file", billets_give_back_every_file );
	into.add ( "billets_come_out_the_same_every_time", billets_come_out_the_same_every_time );
	into.add ( "billets_patch_holds_only_what_changed", billets_patch_holds_only_what_changed );
	into.add ( "billets_mounted_stand_in_for_files", billets_mounted_stand_in_for_files );
	into.add ( "billets_refuse_damage", billets_refuse_damage );

}