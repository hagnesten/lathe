#include "tests/dioramas_tests/dioramas_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/glimpses_tests/glimpses_tests.h"
#include "graphics/dioramas/dioramas.h"
#include "graphics/glimpses/glimpses.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/basics/basics.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::dioramas_draw ( const stock::text& root, const char* name, const char* lines, image::picture& out, stock::text& why ) {

	stock::list < stock::text > uses;

	why = stock::text ( );
	build_write ( root, name, lines );

	return graphics::glimpses_make ( stock::path_join ( root, name ), 64, out, why, uses );

}

void tests::dioramas_draw_solids_in_place ( check& report ) {

	const char* tower =
		"lathe scene 1\n"
		"@1 entity\n@1 mesh_3d.color 1.0 0.0 0.0 1.0\n@1 mesh_3d.shape 0\n@1 position.value 40.0 2.0 -7.0\n@1 scale.value 2.0 2.0 2.0\n"
		"@2 entity\n@2 mesh_3d.color 0.0 1.0 0.0 1.0\n@2 mesh_3d.shape 0\n@2 parent.entity @1\n@2 position.value 0.0 1.0 0.0\n";
	const char* loop = "lathe scene 1\n@1 entity\n@1 mesh_3d.shape 0\n@1 parent.entity @2\n@2 entity\n@2 mesh_3d.shape 0\n@2 parent.entity @1\n";
	image::picture drawn;
	stock::text root;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-dioramas", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	if ( report.expect ( dioramas_draw ( root, "tower.pattern", tower, drawn, why ), why.empty ( ) ? "a pattern of two blocks is drawn" : why.get ( ) ) ) {

		const uint8_t* high = glimpses_at ( drawn, 32, 16 );
		const uint8_t* low = glimpses_at ( drawn, 32, 50 );

		report.expect ( high [ 1 ] > high [ 0 ] * 2 && high [ 3 ] == 255, "the child stands on its parent" );
		report.expect ( low [ 0 ] > low [ 1 ] * 2 && low [ 3 ] == 255, "the parent below it" );
		report.expect ( glimpses_at ( drawn, 0, 0 ) [ 3 ] == 0, "and nothing is behind them" );

	}

	report.expect ( !dioramas_draw ( root, "loop.pattern", loop, drawn, why ) && why.find ( "nothing that can be seen" ) > 0, "pieces that are each other's parents are left out" );
	report.expect ( !dioramas_draw ( root, "empty.pattern", "lathe scene 1\n@1 entity\n@1 health.amount 5\n", drawn, why ) && why.find ( "nothing that can be seen" ) > 0, "a pattern without anything to see says so" );
	report.expect ( !dioramas_draw ( root, "other.pattern", "lathe mixer 1\n", drawn, why ) && why.find ( "lathe scene 1" ) > 0, "a file of another kind is refused with its reason" );
	os::folder_remove_tree ( root );

}

void tests::dioramas_draw_flat_pieces_as_they_are ( check& report ) {

	const char* badge =
		"lathe scene 1\n"
		"@1 entity\n@1 shape_2d.color 0.2 0.4 0.8 1.0\n@1 shape_2d.kind 0\n@1 scale_2d.value 2.0 2.0\n"
		"@2 entity\n@2 shape_2d.color 1.0 0.8 0.25 1.0\n@2 shape_2d.kind 1\n"
		"@3 entity\n@3 position_2d.value 0.75 0.75\n@3 scale_2d.value 0.4 0.4\n@3 shape_2d.color 1.0 1.0 1.0 0.5\n@3 shape_2d.kind 0\n";
	image::picture drawn;
	stock::text root;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-dioramas", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	if ( report.expect ( dioramas_draw ( root, "badge.pattern", badge, drawn, why ), why.empty ( ) ? "a flat pattern is drawn" : why.get ( ) ) ) {

		const uint8_t* middle = glimpses_at ( drawn, 32, 32 );
		const uint8_t* side = glimpses_at ( drawn, 6, 32 );
		const uint8_t* corner = glimpses_at ( drawn, 54, 10 );

		report.expect ( stock::abs ( middle [ 0 ] - 255 ) <= 1 && stock::abs ( middle [ 1 ] - 204 ) <= 1 && stock::abs ( middle [ 2 ] - 64 ) <= 1, "the later piece lies on the earlier one, in exactly its color" );
		report.expect ( stock::abs ( side [ 0 ] - 51 ) <= 1 && stock::abs ( side [ 1 ] - 102 ) <= 1 && stock::abs ( side [ 2 ] - 204 ) <= 1, "and so is the one below" );
		report.expect ( corner [ 0 ] > 120 && corner [ 0 ] < 250 && corner [ 3 ] == 255, "a see-through piece mixes with what is under it" );

	}

	os::folder_remove_tree ( root );

}

void tests::dioramas_draw_sprites_and_models ( check& report ) {

	const char* sprite = "lathe scene 1\n@1 entity\n@1 sprite_2d.picture \"art/coin.png\"\n@1 sprite_2d.size 2.0 1.0\n";
	const char* outside = "lathe scene 1\n@1 entity\n@1 sprite_2d.picture \"../coin.png\"\n";
	const char* model = "lathe scene 1\n@1 entity\n@1 model_3d.path \"block.obj\"\n@2 entity\n@2 model_3d.path \"block.obj\"\n@2 position.value 3.0 0.0 0.0\n@3 entity\n@3 model_3d.path \"gone.obj\"\n";
	image::picture drawn;
	stock::text root;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-dioramas", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text game = stock::path_join ( root, "game" );

	os::folder_create ( game );
	os::folder_create ( stock::path_join ( game, "art" ) );
	assets_png ( stock::path_join ( game, "art/coin.png" ), 8, 8, 90 );
	assets_png ( stock::path_join ( root, "coin.png" ), 8, 8, 90 );

	if ( report.expect ( dioramas_draw ( game, "coin.pattern", sprite, drawn, why ), why.empty ( ) ? "a sprite's picture is drawn" : why.get ( ) ) )
		report.expect ( glimpses_at ( drawn, 32, 32 ) [ 3 ] == 255 && glimpses_at ( drawn, 32, 6 ) [ 3 ] == 0, "twice as wide as it is tall" );

	report.expect ( !dioramas_draw ( game, "outside.pattern", outside, drawn, why ), "a picture outside the game's folder is not read" );
	build_write ( game, "block.obj", "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nv 0 0 1\nv 1 0 1\nv 1 1 1\nv 0 1 1\nf 5 6 7 8\nf 2 1 4 3\nf 6 2 3 7\nf 1 5 8 4\nf 8 7 3 4\nf 1 2 6 5\n" );

	if ( report.expect ( dioramas_draw ( game, "blocks.pattern", model, drawn, why ), why.empty ( ) ? "a model used twice is drawn" : why.get ( ) ) ) {

		int32_t left = 0;
		int32_t right = 0;

		for ( int32_t y = 0; y < 64; y++ )
			for ( int32_t x = 0; x < 64; x++ )
				( x < 32 ? left : right ) += glimpses_at ( drawn, x, y ) [ 3 ] == 255 ? 1 : 0;

		report.expect ( left > 100 && right > 100, "in both places, though a third model is missing" );

	}

	os::folder_remove_tree ( root );

}

void tests::dioramas_draw_scenes_through_their_camera ( check& report ) {

	const char* yard =
		"lathe scene 1\n"
		"@1 entity\n@1 camera_3d.field_y 60.0\n@1 camera_3d.near 0.1\n@1 position.value 0.0 2.0 10.0\n"
		"@2 entity\n@2 mesh_3d.color 0.0 1.0 0.0 1.0\n@2 mesh_3d.shape 0\n@2 position.value 0.0 -0.5 0.0\n@2 scale.value 100.0 1.0 100.0\n"
		"@3 entity\n@3 mesh_3d.color 1.0 0.0 0.0 1.0\n@3 mesh_3d.shape 0\n@3 position.value -3.0 1.0 0.0\n@3 scale.value 2.0 2.0 2.0\n"
		"@4 entity\n@4 mesh_3d.color 0.0 0.0 1.0 1.0\n@4 mesh_3d.shape 0\n@4 position.value 3.0 1.0 0.0\n@4 scale.value 2.0 2.0 2.0\n"
		"@5 entity\n@5 sky_3d.top 1.0 1.0 0.0 1.0\n@5 sky_3d.horizon 1.0 1.0 0.0 1.0\n"
		"@6 entity\n@6 shape_2d.color 1.0 1.0 1.0 1.0\n@6 shape_2d.kind 0\n@6 scale_2d.value 50.0 50.0\n";
	const char* level =
		"lathe scene 1\n"
		"@1 entity\n@1 camera_2d.background 0.2 0.4 0.6 1.0\n@1 camera_2d.height 4.0\n@1 position.value 10.0 0.0 0.0\n"
		"@2 entity\n@2 position.value 10.0 0.0 0.0\n@2 shape_2d.color 1.0 0.0 0.0 1.0\n@2 shape_2d.kind 0\n"
		"@3 entity\n@3 position.value 8.0 -1.0 0.0\n@3 tile_map_2d.cell 1.0 1.0\n@3 tile_map_2d.cells \"0200010001000000\"\n@3 tile_map_2d.height 1\n@3 tile_map_2d.picture \"tiles.png\"\n@3 tile_map_2d.width 2\n";
	image::picture drawn;
	stock::text root;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-dioramas", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	if ( report.expect ( dioramas_draw ( root, "yard.scene", yard, drawn, why ), why.empty ( ) ? "a scene in 3D is drawn" : why.get ( ) ) ) {

		const uint8_t* left = glimpses_at ( drawn, 22, 35 );
		const uint8_t* right = glimpses_at ( drawn, 41, 35 );
		const uint8_t* sky = glimpses_at ( drawn, 32, 18 );
		const uint8_t* ground = glimpses_at ( drawn, 32, 48 );

		report.expect ( left [ 0 ] > 60 && left [ 0 ] > left [ 2 ] * 2, "what stands left of the camera is left" );
		report.expect ( right [ 2 ] > 60 && right [ 2 ] > right [ 0 ] * 2, "and right of it right" );
		report.expect ( sky [ 0 ] == 255 && sky [ 1 ] == 255 && sky [ 2 ] == 0, "with its sky behind" );
		report.expect ( ground [ 1 ] > 60 && ground [ 1 ] > ground [ 0 ] * 2, "and the ground that runs on under the camera" );
		report.expect ( glimpses_at ( drawn, 32, 10 ) [ 3 ] == 0 && glimpses_at ( drawn, 32, 53 ) [ 3 ] == 0, "as wide as a window" );

	}

	assets_png ( stock::path_join ( root, "tiles.png" ), 8, 8, 90 );

	if ( report.expect ( dioramas_draw ( root, "level.scene", level, drawn, why ), why.empty ( ) ? "a scene in 2D is drawn" : why.get ( ) ) ) {

		const uint8_t* middle = glimpses_at ( drawn, 32, 32 );
		const uint8_t* beside = glimpses_at ( drawn, 40, 32 );
		const uint8_t* tile = glimpses_at ( drawn, 18, 36 );
		const uint8_t* gap = glimpses_at ( drawn, 25, 37 );

		report.expect ( middle [ 0 ] == 255 && middle [ 1 ] == 0 && middle [ 2 ] == 0, "what the camera looks at is in the middle" );
		report.expect ( stock::abs ( beside [ 0 ] - 51 ) <= 1 && stock::abs ( beside [ 1 ] - 102 ) <= 1 && stock::abs ( beside [ 2 ] - 153 ) <= 1, "on the camera's background" );
		report.expect ( stock::abs ( tile [ 0 ] - 90 ) <= 1 && gap [ 0 ] == beside [ 0 ], stock::writer ( ).add ( "a tile lies in its cell and an empty cell is clear, " ).number ( tile [ 0 ] ).add ( " and " ).number ( gap [ 0 ] ).take ( ).get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::dioramas_survive_damage ( check& report ) {

	const stock::text whole =
		"lathe scene 1\n"
		"@1 entity\n@1 mesh_3d.color 1.0 0.0 0.0 1.0\n@1 mesh_3d.shape 3\n@1 position.value 40.0 2.0 -7.0\n@1 rotation.value 0.0 0.7 0.0 0.7\n@1 scale.value 2.0 2.0 2.0\n"
		"@2 entity\n@2 shape_2d.kind 1\n@2 parent.entity @1\n@2 position_2d.value 0.0 1.0\n@2 rotation_2d.angle 1.0\n"
		"@3 entity\n@3 sprite_2d.picture \"a.png\"\n@3 sprite_2d.columns 4\n@3 sprite_2d.rows 2\n@3 sprite_2d.frame 7\n@3 parent.entity @2\n@3 model_3d.path \"b.obj\"\n"
		"@4 entity\n@4 camera_3d.field_y 50.0\n@4 camera_3d.height 0.0\n@4 camera_3d.near 0.1\n@4 position.value 41.0 3.0 2.0\n@4 sky_3d.top 0.2 0.4 0.8 1.0\n@4 sky_3d.intensity 1.0\n"
		"@5 entity\n@5 tile_map_2d.picture \"a.png\"\n@5 tile_map_2d.cells \"0200010001000300\"\n@5 tile_map_2d.width 2\n@5 tile_map_2d.columns 2\n";
	const char letters [ ] = "0123456789.-@e\" \n_ax";
	stock::random_state chance = stock::random_seeded ( 77 );
	int32_t sound = 0;

	for ( int32_t round = 0; round < 3000; round++ ) {

		stock::list < uint8_t > hurt;
		stock::list < graphics::diorama_piece > pieces;
		graphics::vista view;
		stock::text why;

		hurt.add ( reinterpret_cast < const uint8_t* > ( whole.get ( ) ), whole.size ( ) );

		for ( int32_t k = 0; k < 5; k++ )
			hurt [ static_cast < int32_t > ( stock::random_below ( chance, static_cast < uint32_t > ( hurt.count ( ) ) ) ) ] = static_cast < uint8_t > ( letters [ stock::random_below ( chance, sizeof ( letters ) - 1 ) ] );

		if ( round % 4 == 0 )
			hurt.resize ( static_cast < int32_t > ( stock::random_below ( chance, static_cast < uint32_t > ( hurt.count ( ) ) ) ) );

		bool read = graphics::dioramas_gather ( hurt, pieces, view, why );
		bool kept = view.seat.near > 0.0f && view.level.height > 0.0f && view.seat.piece < pieces.count ( );

		for ( const graphics::diorama_piece& piece : pieces )
			kept = kept && piece.solid < SOLIDS_COUNT && piece.columns >= 1 && piece.rows >= 1 && piece.frame >= 0;

		sound += kept && ( read || !why.empty ( ) ) ? 1 : 0;

	}

	report.same ( sound, 3000, "damaged patterns are read within their limits or refused with a reason" );

	stock::text root;
	int32_t drawn = 0;

	if ( !report.expect ( os::folder_temp_make ( "lathe-dioramas", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	for ( int32_t round = 0; round < 400; round++ ) {

		stock::text hurt = whole;
		stock::writer letters_out;
		image::picture made;
		stock::text why;

		for ( int32_t i = 0; i < hurt.size ( ); i++ )
			letters_out.letter ( stock::random_below ( chance, 60 ) == 0 ? letters [ stock::random_below ( chance, sizeof ( letters ) - 1 ) ] : hurt.get ( ) [ i ] );

		drawn += dioramas_draw ( root, round % 2 == 0 ? "hurt.scene" : "hurt.pattern", letters_out.take ( ).get ( ), made, why ) || !why.empty ( ) ? 1 : 0;

	}

	report.same ( drawn, 400, "and drawn or refused the same way" );
	os::folder_remove_tree ( root );

}

void tests::dioramas_tests ( suite& into ) {

	into.add ( "dioramas_draw_solids_in_place", dioramas_draw_solids_in_place );
	into.add ( "dioramas_draw_flat_pieces_as_they_are", dioramas_draw_flat_pieces_as_they_are );
	into.add ( "dioramas_draw_sprites_and_models", dioramas_draw_sprites_and_models );
	into.add ( "dioramas_draw_scenes_through_their_camera", dioramas_draw_scenes_through_their_camera );
	into.add ( "dioramas_survive_damage", dioramas_survive_damage );

}