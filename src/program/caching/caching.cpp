#include "program/caching/caching.h"
#include "program/commands/commands.h"
#include "code/build/driver/driver.h"
#include "os/process/console/console.h"
#include "os/process/environment/environment.h"
#include "os/process/stopping/stopping.h"
#include "os/time/clock/clock.h"
#include "stock/strings/writer/writer.h"

int32_t program::caching_run ( const stock::list < stock::text >& arguments ) {

	const char* folder = option_value ( arguments, "--folder" );
	int32_t port = option_number ( arguments, "--port", option_value ( arguments, "--port" ) ? -1 : SPEAKING_PORT );
	int32_t room = option_number ( arguments, "--room", option_value ( arguments, "--room" ) ? 0 : static_cast < int32_t > ( KEEPER_ROOM >> 30 ) );
	bool open = option_given ( arguments, "--public" );
	stock::text word ( option_value ( arguments, "--word" ) );
	content::keeper keeper;
	stock::text why;

	if ( !folder )
		return caching_fail ( stock::text ( "the cache server needs a folder: " CACHING_USAGE ) );

	if ( port < 0 || port > 65535 )
		return caching_fail ( stock::text ( "--port takes a number from 0 to 65535" ) );

	if ( room < 1 || room > CACHING_ROOM_MOST )
		return caching_fail ( stock::text ( "--room takes a number of gigabytes from 1 up" ) );

	if ( word.empty ( ) )
		os::environment_get ( SPEAKING_WORD_VARIABLE, word );

	os::net_address at = open ? os::address_every ( os::address_family::V4, static_cast < uint16_t > ( port ) ) : os::address_loopback ( os::address_family::V4, static_cast < uint16_t > ( port ) );

	keeper.room = static_cast < int64_t > ( room ) << 30;

	if ( !content::keeper_open ( keeper, code::build_absolute ( stock::text ( folder ) ), at, word, why ) )
		return caching_fail ( why );

	stock::writer said;

	said.add ( "lathe: sharing imports from " ).add ( keeper.folder ).add ( " on " ).add ( os::address_print ( keeper.place ) ).add ( open ? "" : ", this PC only; --public lets others in" ).add ( open && word.empty ( ) ? ", with no word, so everyone who reaches it can add to it" : "" ).letter ( '\n' ).add ( caching_line ( keeper ) );
	os::console_write ( said.get ( ), said.size ( ) );
	os::stopping_begin ( );

	int64_t told = os::clock_now ( );
	int64_t moved = 0;

	while ( !os::stopping_asked ( ) ) {

		content::keeper_step ( keeper, CACHING_WAIT );

		int64_t now = keeper.given + keeper.taken + keeper.missed + keeper.dropped + keeper.refused;

		if ( now == moved || os::clock_now ( ) - told < CACHING_SAY_EVERY )
			continue;

		stock::text line = caching_line ( keeper );

		os::console_write ( line.get ( ), line.size ( ) );
		told = os::clock_now ( );
		moved = now;

	}

	content::keeper_close ( keeper );

	return 0;

}

int32_t program::caching_fail ( const stock::text& why ) {

	stock::text line = stock::writer ( ).add ( "lathe: " ).add ( why ).letter ( '\n' ).take ( );

	os::console_error ( line.get ( ), line.size ( ) );

	return 1;

}

stock::text program::caching_line ( const content::keeper& of ) {

	return stock::writer ( ).add ( "lathe: " ).number ( of.entries.count ( ) ).add ( " files, " ).fixed ( static_cast < double > ( of.total ) / 1.0e6, 1 ).add ( " of " ).fixed ( static_cast < double > ( of.room ) / 1.0e6, 1 ).add ( " MB, given " ).number ( of.given ).add ( ", taken in " ).number ( of.taken ).add ( ", not there " ).number ( of.missed ).add ( ", dropped " ).number ( of.dropped ).add ( ", refused " ).number ( of.refused ).letter ( '\n' ).take ( );

}