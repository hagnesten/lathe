#include "tests/ledge_tests/ledge_tests.h"
#include "tests/glean_tests/glean_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "ship/bundle/bundle.h"
#include "workshop/project/project.h"
#include "workshop/browsing/browsing.h"
#include "world/resources/resources.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::ledge_hero_at ( const world::world& in, double& x, double& y ) {

	world::entity hero = glean_find ( in, "ledge::hero" );
	const uint8_t* cell = hero.valid ( ) ? world::world_read ( in, hero, in.types.position_2d ) : nullptr;
	double place [ 2 ] = { 0.0, 0.0 };

	if ( !cell )
		return false;

	stock::bytes_copy ( place, cell, 16 );
	x = place [ 0 ];
	y = place [ 1 ];

	return true;

}

void tests::ledge_ships_runs_and_jumps ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	stock::text root;
	workshop::project game;
	stock::text why;

	if ( !driver_prepare ( "ledge_ships_runs_and_jumps", tools, asked.sdk, root ) )
		return;

	stock::text project_file;

	if ( !driver_sample ( "ledge_ships_runs_and_jumps", "ledge/project/ledge.project", project_file ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	if ( !report.expect ( workshop::project_open ( project_file, game, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	os::program_path ( asked.program );
	asked.name = game.name;
	asked.scene = workshop::project_path ( game, game.scene );
	asked.module = workshop::project_path ( game, game.module );
	asked.actions = workshop::project_path ( game, game.actions );
	asked.width = game.width;
	asked.height = game.height;
	asked.out = stock::path_join ( root, "Ledge" );
	asked.build = stock::path_join ( root, "objects" );
	asked.content = workshop::browsing_root ( game );

	ship::ship_result made;

	if ( !report.expect ( ship::ship_make ( asked, tools, made ), made.problem.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	{

		content::billet pack;

		report.expect ( content::billet_open ( ship::player_pack ( asked.out, asked.name, 0 ), nullptr, pack, why ) && content::billet_find ( pack, "art/tiles.png" ) && content::billet_find ( pack, "art/hero.png" ) && content::billet_find ( pack, "art/coin.png" ), "the shipped Ledge carries the pictures its sprites and tile map name" );

	}

	{

		ship::player_state played;
		int32_t taken = -1;
		int32_t left = -1;
		double x = 0.0;
		double y = 0.0;

		if ( !report.expect ( ship::player_open ( played, made.game, why ) && played.play.controlled, why.empty ( ) ? "the shipped Ledge opens with its action file" : why.get ( ) ) ) {

			os::folder_remove_tree ( root );

			return;

		}

		ship::player_ticks ( played, 60, nullptr );

		const uint8_t* tally = world::resource_read ( *played.play.in, world::types_find ( played.play.in->types, "ledge::tally" ) );

		if ( tally ) {

			stock::bytes_copy ( &taken, tally + 4, 4 );
			stock::bytes_copy ( &left, tally + 8, 4 );

		}

		report.expect ( taken == 0 && left == 8 && ledge_hero_at ( *played.play.in, x, y ) && y > 3.45 && y < 3.55, stock::text ( stock::writer ( ).add ( "the hero drops onto the painted grass and stands on it, with eight coins to take: " ).fixed ( y, 3 ).get ( ) ).get ( ) );

		play::play_hold_action ( played.play, "move", 400, 1.0f, 0.0f, why );

		for ( int32_t t = 0; t < 400 && ledge_hero_at ( *played.play.in, x, y ) && x < 12.2; t++ )
			ship::player_ticks ( played, 1, nullptr );

		report.expect ( x >= 12.2 && y > 3.45 && y < 3.55, stock::text ( stock::writer ( ).add ( "holding right runs the hero along the ground to the first pit: " ).fixed ( x, 3 ).letter ( ' ' ).fixed ( y, 3 ).get ( ) ).get ( ) );

		double highest = y;

		play::play_hold_action ( played.play, "jump", 1, 0.0f, 0.0f, why );

		for ( int32_t t = 0; t < 120; t++ ) {

			ship::player_ticks ( played, 1, nullptr );

			if ( ledge_hero_at ( *played.play.in, x, y ) && y > highest )
				highest = y;

		}

		tally = world::resource_read ( *played.play.in, world::types_find ( played.play.in->types, "ledge::tally" ) );

		if ( tally )
			stock::bytes_copy ( &taken, tally + 4, 4 );

		report.expect ( highest > 4.3 && x > 17.5 && y > 3.45 && y < 3.55, stock::text ( stock::writer ( ).add ( "a tap of jump at its edge hops the pit and lands on the far side: top " ).fixed ( highest, 3 ).add ( ", landed at " ).fixed ( x, 3 ).letter ( ' ' ).fixed ( y, 3 ).get ( ) ).get ( ) );
		report.expect ( taken == 1, "taking the coin over the pit on the way" );

	}

	os::folder_remove_tree ( root );

}

void tests::ledge_tests ( suite& into ) {

	into.add ( "ledge_ships_runs_and_jumps", ledge_ships_runs_and_jumps );

}