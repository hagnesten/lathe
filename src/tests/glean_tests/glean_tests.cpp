#include "tests/glean_tests/glean_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "program/doing/doing.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "ship/bundle/bundle.h"
#include "workshop/project/project.h"
#include "world/resources/resources.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

world::entity tests::glean_find ( const world::world& in, const char* type ) {

	int32_t wanted = world::types_find ( in.types, type );

	for ( int32_t index = 0; wanted >= 0 && index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world::world_has ( in, one, wanted ) )
			return one;

	}

	return world::entity ( );

}

bool tests::glean_tally ( const world::world& in, int32_t& taken, int32_t& left ) {

	const uint8_t* cell = world::resource_read ( in, world::types_find ( in.types, "glean::tally" ) );

	if ( !cell )
		return false;

	stock::bytes_copy ( &taken, cell + 4, 4 );
	stock::bytes_copy ( &left, cell + 8, 4 );

	return true;

}

void tests::glean_ships_and_gathers ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	stock::text root;
	workshop::project game;
	stock::text why;

	if ( !driver_prepare ( "glean_ships_and_gathers", tools, asked.sdk, root ) )
		return;

	stock::text project_file;

	if ( !driver_sample ( "glean_ships_and_gathers", "glean/project/glean.project", project_file ) ) {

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
	asked.out = stock::path_join ( root, "Glean" );
	asked.build = stock::path_join ( root, "objects" );

	ship::ship_result made;

	if ( !report.expect ( ship::ship_make ( asked, tools, made ), made.problem.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	{

		ship::player_state played;
		int32_t taken = -1;
		int32_t left = -1;

		if ( !report.expect ( ship::player_open ( played, made.game, why ) && played.play.controlled, why.empty ( ) ? "the shipped Glean opens with its action file" : why.get ( ) ) ) {

			os::folder_remove_tree ( root );

			return;

		}

		ship::player_ticks ( played, 1, nullptr );
		report.expect ( glean_tally ( *played.play.in, taken, left ) && taken == 0 && left == 8, "the level made in the editor has eight coins to gather" );

		world::entity hero = glean_find ( *played.play.in, "glean::player" );
		double start [ 3 ] = { 0.0, 0.0, 0.0 };

		if ( hero.valid ( ) )
			stock::bytes_copy ( start, world::world_read ( *played.play.in, hero, played.play.in->types.position ), 24 );

		play::play_hold_action ( played.play, "move", 120, 0.0f, -1.0f, why );
		ship::player_ticks ( played, 121, nullptr );
		glean_tally ( *played.play.in, taken, left );
		report.expect ( taken == 2 && left == 6, "holding up gathers the two coins above the player" );

		double after [ 3 ] = { 0.0, 0.0, 0.0 };

		stock::bytes_copy ( after, world::world_read ( *played.play.in, hero, played.play.in->types.position ), 24 );
		report.expect ( after [ 0 ] == start [ 0 ] && after [ 1 ] > 5.49 && after [ 1 ] + 0.4 <= 6.0 + 1.0e-9, stock::text ( stock::writer ( ).add ( "and the top wall stops the player within a step, outside it: " ).fixed ( after [ 0 ], 3 ).letter ( ' ' ).fixed ( after [ 1 ], 3 ).get ( ) ).get ( ) );

		play::play_hold_action ( played.play, "move", 60, -1.0f, 0.0f, why );
		ship::player_ticks ( played, 61, nullptr );
		stock::bytes_copy ( after, world::world_read ( *played.play.in, hero, played.play.in->types.position ), 24 );
		report.expect ( after [ 0 ] - 0.4 >= -10.0 - 1.0e-9 && after [ 0 ] < -9.49, stock::text ( stock::writer ( ).add ( "so does the left wall: " ).fixed ( after [ 0 ], 3 ).get ( ) ).get ( ) );

	}

	os::folder_remove_tree ( root );

}

int32_t tests::glean_writing_rows ( const image::picture& seen ) {

	int32_t rows = 0;

	for ( int32_t y = 0; y < seen.height * 15 / 100; y++ ) {

		bool pale = false;

		for ( int32_t x = 0; x < seen.width * 35 / 100 && !pale; x++ ) {

			const uint8_t* at = seen.pixels + ( static_cast < int64_t > ( y ) * seen.width + x ) * 4;

			pale = at [ 0 ] > 200 && at [ 1 ] > 200 && at [ 2 ] > 200;

		}

		rows += pale ? 1 : 0;

	}

	return rows;

}

void tests::glean_writing_grows_with_the_view ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "glean_writing_grows_with_the_view", tools, sdk, root ) )
		return;

	stock::text project;
	int32_t rows [ 2 ] = { 0, 0 };

	if ( !driver_sample ( "glean_writing_grows_with_the_view", "glean/project/glean.project", project ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	{

		program::doing_state state;
		play::play_state play;
		stock::list < code::module_entry > modules;
		stock::list < stock::text > arguments;
		stock::writer out;

		arguments.push ( stock::text ( "lathe" ) );
		arguments.push ( stock::text ( "--project" ) );
		arguments.push ( project );

		if ( report.expect ( program::doing_project ( state, arguments, nullptr, "test", out ), out.get ( ) ) ) {

			code::live_entries ( *state.live, LIVE_NONE, nullptr, modules );
			state.at.play = &play;
			state.at.modules = &modules;
			workshop::actions_command ( state.registry, state.at, "play_start paused=true" );

			const int32_t sizes [ 2 ] [ 2 ] = { { 1280, 720 }, { 640, 360 } };

			for ( int32_t i = 0; i < 2; i++ ) {

				stock::text path = stock::path_join ( root, i == 0 ? "large.png" : "small.png" );
				stock::list < uint8_t > bytes;
				image::picture seen;
				stock::writer line;

				line.add ( "play_picture out=" ).add ( workshop::actions_quoted ( path ) ).add ( " width=" ).number ( sizes [ i ] [ 0 ] ).add ( " height=" ).number ( sizes [ i ] [ 1 ] );

				if ( workshop::actions_command ( state.registry, state.at, line.get ( ) ).fine && os::file_load ( path, bytes ) == os::file_error::NONE && image::png_read ( bytes.data ( ), bytes.count ( ), seen ) == image::status::OK )
					rows [ i ] = glean_writing_rows ( seen );

			}

			workshop::actions_command ( state.registry, state.at, "play_stop" );

		}

		program::doing_close ( state );

	}

	report.expect ( rows [ 0 ] > 0 && rows [ 1 ] > 0, "Glean writes its coin count in the corner" );
	report.expect ( rows [ 1 ] * 3 < rows [ 0 ] * 2, stock::text ( stock::writer ( ).add ( "and at half the size the writing is about half as tall, as the rest of the game is: rows " ).number ( rows [ 0 ] ).add ( " and " ).number ( rows [ 1 ] ).get ( ) ).get ( ) );
	os::folder_remove_tree ( root );

}

void tests::glean_tests ( suite& into ) {

	into.add ( "glean_ships_and_gathers", glean_ships_and_gathers );
	into.add ( "glean_writing_grows_with_the_view", glean_writing_grows_with_the_view );

}