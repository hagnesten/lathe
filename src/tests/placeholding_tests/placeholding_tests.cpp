#include "tests/placeholding_tests/placeholding_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/placeholding/placeholding.h"
#include "workshop/journal/journal.h"
#include "workshop/project/project.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "world/cells/cells.h"
#include "world/scenes/scenes.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::placeholding_shapes_fill_their_square ( check& report ) {

	const float shares [ 8 ] = { 1.0f, 0.9657f, 0.7854f, 0.4463f, 0.433f, 0.5f, 0.6495f, 0.3656f };

	if ( !report.same ( workshop::placeholding_count, 8, "there are eight shapes" ) )
		return;

	for ( int32_t i = 0; i < workshop::placeholding_count; i++ ) {

		const workshop::placeholder_shape& shape = workshop::placeholding_shapes [ i ];
		image::picture drawn;
		int64_t covered = 0;
		int32_t lopsided = 0;
		int32_t longest = 0;

		if ( !report.expect ( workshop::placeholding_draw ( shape, PLACEHOLDING_TEST_PIXELS, drawn ), "a shape is drawn" ) )
			return;

		for ( int32_t y = 0; y < PLACEHOLDING_TEST_PIXELS; y++ ) {

			const uint8_t* row = drawn.pixels + static_cast < int64_t > ( y ) * PLACEHOLDING_TEST_PIXELS * 4;
			int32_t wide = 0;

			for ( int32_t x = 0; x < PLACEHOLDING_TEST_PIXELS; x++ ) {

				int32_t here = row [ x * 4 + 3 ];

				covered += here;
				wide += here > 127 ? 1 : 0;
				lopsided += stock::abs ( here - static_cast < int32_t > ( row [ ( PLACEHOLDING_TEST_PIXELS - 1 - x ) * 4 + 3 ] ) ) > 1 ? 1 : 0;

			}

			longest = stock::max ( longest, wide );

		}

		float share = static_cast < float > ( covered ) / ( 255.0f * PLACEHOLDING_TEST_PIXELS * PLACEHOLDING_TEST_PIXELS );
		stock::writer said;

		said.add ( shape.kind ).add ( " covers " ).real ( share ).add ( " of its square, the same on the left and right" );
		report.expect ( stock::abs ( share - shares [ i ] ) < 0.004f && lopsided == 0 && longest >= PLACEHOLDING_TEST_PIXELS / 2, said.get ( ) );

	}

}

void tests::placeholding_action_makes_and_reuses_pictures ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-placeholding", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	stock::list < uint8_t > bytes;
	image::picture read;

	os::folder_create ( stock::path_join ( root, stock::text ( "project" ) ) );
	game.file = stock::path_join ( root, stock::text ( "project/test.project" ) );
	game.folder = stock::path_parent ( game.file );
	game.name = stock::text ( "test" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	report.expect ( !workshop::actions_command ( registry, at, "entity_create_placeholder kind=star" ).fine, "without a project there is nowhere to keep the picture" );
	at.game = &game;

	workshop::action_result made = workshop::actions_command ( registry, at, "entity_create_placeholder kind=star x=2 y=-1" );
	world::entity one = made.fine ? world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ) : world::entity ( );
	stock::text file = stock::path_join ( root, stock::text ( "placeholders/star.png" ) );
	lathe::sprite_2d sprite;

	if ( !report.expect ( one.valid ( ) && world::cells_read ( bench.game, one, bench.game.types.sprite_2d, sprite ), made.message.empty ( ) ? "a sprite is made" : made.message.get ( ) ) )
		return;

	report.expect ( stock::equal ( world::cells_text ( bench.game, sprite.picture ), "placeholders/star.png" ) && sprite.smooth, "it shows the shape's picture in the game's folder" );
	report.expect ( os::file_load ( file, bytes ) == os::file_error::NONE && image::png_read ( bytes.data ( ), bytes.count ( ), read ) == image::status::OK && read.width == PLACEHOLDING_PIXELS && read.height == PLACEHOLDING_PIXELS, "which is a picture 256 pixels square" );

	os::file_save ( file, "painted", 7 );
	report.expect ( workshop::actions_command ( registry, at, "entity_create_placeholder kind=star" ).fine && os::file_load ( file, bytes ) == os::file_error::NONE && bytes.count ( ) == 7, "a second star uses the file as it is, so art painted over it stays" );
	report.expect ( workshop::actions_command ( registry, at, "entity_create_placeholder kind=star pixels=64" ).fine && os::file_exists ( stock::path_join ( root, stock::text ( "placeholders/star-64.png" ) ) ), "another size has a file of its own" );
	report.expect ( !workshop::actions_command ( registry, at, "entity_create_placeholder kind=star pixels=8" ).fine && !workshop::actions_command ( registry, at, "entity_create_placeholder kind=blob" ).fine, "a size out of range and a shape it does not know are refused" );

	int32_t before = world::world_count ( bench.game );

	workshop::journal_undo ( bench.doc );
	report.same ( world::world_count ( bench.game ), before - 1, "one undo takes the sprite away" );
	os::folder_remove_tree ( root );

}

void tests::placeholding_tests ( suite& into ) {

	into.add ( "placeholding_shapes_fill_their_square", placeholding_shapes_fill_their_square );
	into.add ( "placeholding_action_makes_and_reuses_pictures", placeholding_action_makes_and_reuses_pictures );

}