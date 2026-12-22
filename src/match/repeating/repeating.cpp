#include "match/repeating/repeating.h"
#include "net/peers/frames/frames.h"
#include "net/peers/worlds/worlds.h"
#include "play/recording/recording.h"
#include "stock/codecs/packing/packing.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/binary/binary.h"

void match::repeating_begin ( world::world_replay& into, hosted& of, const match_game& game ) {

	stock::pack_writer made;

	if ( of.server.settings.together )
		return;

	made.varint ( static_cast < uint64_t > ( of.server.settings.players ) );
	made.raw ( game.world.data ( ), game.world.count ( ) );
	made.finish ( );
	into.start = stock::move ( made.bytes );
	of.server.causes.on = true;

}

void match::repeating_keep ( world::world_replay& into, hosted& of, int32_t least ) {

	stock::list < net::cause_tick >& kept = of.server.causes.kept;

	if ( kept.count ( ) < stock::max ( least, 1 ) )
		return;

	into.causes.push ( stock::list < uint8_t > ( ) );
	net::causes_write ( kept, into.causes.back ( ) );
	kept.clear ( );

}

bool match::repeating_open ( const world::world_replay& tape, const match_game& game, net::wire_hub& nowhere, hosted& out, stock::text& why ) {

	stock::pack_reader in ( tape.start.data ( ), tape.start.count ( ) );
	match_game again = game;
	uint64_t players = in.varint ( );

	if ( in.failed || players == 0 || players > REPEATING_PLAYERS_MOST ) {

		why = stock::text ( "the recording does not hold what the server was told, so it cannot be run again" );
		return false;

	}

	again.world.resize ( in.left_bytes ( ) );
	in.raw ( again.world.data ( ), again.world.count ( ) );
	again.rules.players = static_cast < double > ( players );

	if ( !hosted_open ( out, again, net::sim_settings ( ), nullptr, &nowhere, why ) )
		return false;

	out.play.asking.closed = true;

	return true;

}

bool match::repeating_same ( const world::reel& from, world::reel_view& view, int32_t index, const world::world& now, stock::text& differs ) {

	stock::list < uint8_t > wanted;
	stock::list < uint8_t > got;
	world::world then;
	world::world here;

	if ( !world::reel_seek ( from, view, index ) ) {

		differs = stock::text ( "the recording is damaged" );
		return false;

	}

	world::reel_world ( from, view, wanted );
	world::binary_write ( now, got );

	if ( wanted.count ( ) == got.count ( ) && stock::bytes_equal ( wanted.data ( ), got.data ( ), got.count ( ) ) )
		return true;

	then.types = now.types;
	here.types = now.types;

	if ( !world::binary_read ( then, wanted.data ( ), wanted.count ( ), differs ) || !world::binary_read ( here, got.data ( ), got.count ( ), differs ) )
		return false;

	if ( net::frames_hash ( here ) == net::frames_hash ( then ) )
		return true;

	differs = net::worlds_name ( here, then );

	return false;

}

world::replay_check match::repeating_run ( const world::world_replay& tape, const match_game& game ) {

	world::replay_check result;
	net::wire_hub nowhere;
	world::reel_view view;
	stock::list < net::cause_tick > causes;
	int32_t compared = 0;

	if ( !tape.hashes.empty ( ) )
		return play::recording_check ( tape, game.authored, game.time, game.modules );

	if ( tape.reels.empty ( ) || tape.start.empty ( ) || tape.causes.empty ( ) ) {

		result.problem = stock::text ( "the recording holds what the server showed but not what the players did, so it cannot be run again" );
		return result;

	}

	const world::reel& kept = tape.reels [ 0 ];
	hosted* again = stock::create < hosted > ( stock::memory_tag::NET );
	bool fine = repeating_open ( tape, game, nowhere, *again, result.problem );

	for ( int32_t p = 0; p < tape.causes.count ( ) && fine; p++ ) {

		fine = net::causes_read ( tape.causes [ p ], causes );

		if ( !fine )
			result.problem = stock::text ( "what the players did is damaged in the recording" );

		for ( int32_t t = 0; t < causes.count ( ) && fine; t++ ) {

			const net::cause_tick& now = causes [ t ];

			if ( now.tick != again->server.tick + 1 ) {

				result.problem = stock::text ( "the recording leaves out ticks" );
				fine = false;
				break;

			}

			for ( const net::cause& one : now.causes )
				net::server_side_repeat ( again->server, one, 0 );

			fine = hosted_tick ( *again, 0 );

			if ( !fine ) {

				result.problem = again->play.problem;
				break;

			}

			result.ticks++;

			if ( compared >= world::reel_count ( kept ) || world::reel_tick ( kept, compared ) != now.tick )
				continue;

			fine = repeating_same ( kept, view, compared, *again->play.in, result.problem );
			compared++;

			if ( !fine ) {

				result.first_bad = static_cast < int32_t > ( now.tick ) - 1;
				result.problem = stock::writer ( ).add ( "the game differs from the recording on its tick " ).number ( now.tick ).add ( ": " ).add ( result.problem ).take ( );

			}

		}

	}

	result.fine = fine && compared > 0;

	if ( again->server.open )
		hosted_close ( *again, 0 );

	stock::destroy ( again );

	return result;

}