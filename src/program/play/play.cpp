#include "program/play/play.h"
#include "program/commands/commands.h"
#include "program/capture/capture.h"
#include "samples/ember/game/game.h"
#include "samples/ember/live/live.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"
#include "os/process/console/console.h"

int32_t program::play_run ( const stock::list < stock::text >& arguments ) {

	const char* name = option_value ( arguments, "--play" );
	const char* seed = option_value ( arguments, "--seed" );
	int32_t width = CAPTURE_WIDTH;
	int32_t height = CAPTURE_HEIGHT;
	uint32_t seed_value = 0;
	stock::scanned seed_read = seed ? stock::scan_natural ( seed, stock::length ( seed ), seed_value ) : stock::scanned ( );
	bool seed_fine = !seed || ( seed_read.fine && seed_read.used == stock::length ( seed ) );

	if ( !name || !( stock::text ( name ) == "ember" ) || !seed_fine || !capture_size ( option_value ( arguments, "--size" ), width, height ) ) {

		stock::writer out;

		out.add ( "usage: lathe --play ember [--modules] [--pilot] [--seed N] [--record file] [--replay file] [--frames N] [--quiet]\n" );
		out.add ( "       lathe --play ember --shot file.png [--size WxH] [--ticks N] [--title] [--reference]\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	if ( option_given ( arguments, "--shot" ) )
		return ember::game_shot ( option_value ( arguments, "--shot" ), width, height, option_number ( arguments, "--ticks", PLAY_SHOT_TICKS ), option_given ( arguments, "--title" ), option_given ( arguments, "--reference" ) );

	ember::game_options options;

	options.frames = option_number ( arguments, "--frames", 0 );
	options.pilot = option_given ( arguments, "--pilot" );
	options.quiet = option_given ( arguments, "--quiet" );
	options.seeded = seed != nullptr;
	options.seed = seed_value;
	options.record = option_value ( arguments, "--record" );
	options.watch = option_value ( arguments, "--replay" );

	if ( option_given ( arguments, "--modules" ) )
		return ember::live_run ( options );

	return ember::game_run ( options );

}