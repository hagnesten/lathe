#include "program/filming/filming.h"
#include "code/build/driver/driver.h"
#include "content/fetching/web/web.h"
#include "films/making/making.h"
#include "os/process/console/console.h"
#include "os/process/stopping/stopping.h"
#include "os/threading/threads/threads.h"
#include "os/time/clock/clock.h"
#include "program/capture/capture.h"
#include "program/commands/commands.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/filming/filming.h"

int32_t program::filming_run ( const stock::list < stock::text >& arguments ) {

	films::making_job job;
	films::making_order order;
	const char* sound = option_value ( arguments, "--sound" );
	const char* size = option_value ( arguments, "--size" );
	const char* rate = option_value ( arguments, "--rate" );

	if ( arguments.count ( ) < 3 || arguments [ 2 ].starts ( "--" ) )
		return filming_fail ( stock::text ( "name the file to make a film from: " FILMING_USAGE ) );

	bool away = content::web_is ( arguments [ 2 ] );

	if ( away && ( arguments.count ( ) < 4 || arguments [ 3 ].starts ( "--" ) ) )
		return filming_fail ( stock::text ( "name the .film file to write after the web address" ) );

	order.from = away ? arguments [ 2 ] : code::build_absolute ( arguments [ 2 ] );
	order.to = arguments.count ( ) > 3 && !arguments [ 3 ].starts ( "--" ) ? code::build_absolute ( arguments [ 3 ] ) : stock::path_join ( stock::path_parent ( order.from ), stock::writer ( ).add ( stock::path_stem ( order.from ) ).add ( "." REEL_ENDING ).take ( ) );
	order.sound = sound ? code::build_absolute ( stock::text ( sound ) ) : stock::text ( );
	order.quality = option_number ( arguments, "--quality", option_value ( arguments, "--quality" ) ? 0 : MAKING_QUALITY );
	order.sharp = option_given ( arguments, "--sharp" );
	order.tiled = option_given ( arguments, "--tiled" );
	order.silent = option_given ( arguments, "--silent" );

	if ( order.quality < 1 || order.quality > 100 )
		return filming_fail ( stock::text ( "--quality takes a number from 1 to 100" ) );

	if ( rate && ( !stock::scan_real ( rate, stock::length ( rate ), order.rate ).fine || !( order.rate > 0.0 ) || order.rate > 1000.0 ) )
		return filming_fail ( stock::text ( "--rate takes frames a second, from above 0 to 1000" ) );

	if ( size && !capture_size ( size, order.width, order.height ) )
		return filming_fail ( stock::text ( "--size takes a width and a height, such as 1280x720" ) );

	if ( stock::path_normalize ( order.from ) == stock::path_normalize ( order.to ) )
		return filming_fail ( stock::text ( "a film cannot be written over the one it is made from; give another name after it" ) );

	os::stopping_begin ( );
	films::making_begin ( job, order );

	while ( job.worker.started ( ) && !job.worker.join ( FILMING_LOOK ) )
		if ( os::stopping_asked ( ) )
			job.state.stop.store ( 1 );

	films::making_take ( job );

	if ( !job.fine )
		return filming_fail ( workshop::filming_said ( job ) );

	stock::text said = stock::writer ( ).add ( "lathe: " ).add ( workshop::filming_said ( job ) ).letter ( '\n' ).take ( );

	os::console_write ( said.get ( ), said.size ( ) );

	return 0;

}

int32_t program::filming_fail ( const stock::text& why ) {

	stock::text line = stock::writer ( ).add ( "lathe: " ).add ( why ).letter ( '\n' ).take ( );

	os::console_error ( line.get ( ), line.size ( ) );

	return 1;

}