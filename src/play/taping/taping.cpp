#include "play/taping/taping.h"
#include "play/recording/recording.h"
#include "stock/strings/writer/writer.h"

bool play::taping_open ( game_tape& of, const stock::text& path, play_state& from, const char* name, stock::text& why ) {

	stock::list < uint8_t > bytes;

	of.path = path;
	of.written = 0;
	of.kept.reels.clear ( );
	of.kept.marks.clear ( );
	of.kept.reels.push ( world::reel ( ) );
	world::reel_start ( of.kept.reels [ 0 ], name, *from.in );
	world::replay_pieces_begin ( of.kept, bytes );

	os::file_error opened = of.out.open ( path, os::file_mode::CREATE );

	if ( opened != os::file_error::NONE ) {

		why = opened == os::file_error::EXISTS ? stock::writer ( ).add ( path ).add ( " is there already, and a recording never replaces another" ).take ( ) : stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

		return false;

	}

	from.hearing.noting = true;

	return taping_write ( of, bytes, why );

}

bool play::taping_tick ( game_tape& of, play_state& from, int64_t tick, stock::text& why ) {

	stock::list < uint8_t > bytes;

	recording_marks ( of.kept, from );

	if ( !recording_state ( of.kept.reels [ 0 ], from, tick ) ) {

		why = stock::text ( "the world has grown past what one tick of a recording can hold" );

		return false;

	}

	if ( of.kept.reels [ 0 ].stretches.count ( ) < 2 )
		return true;

	world::replay_pieces_put ( of.kept, false, bytes );

	return taping_write ( of, bytes, why );

}

bool play::taping_close ( game_tape& of, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !of.out.is_open ( ) )
		return true;

	world::replay_pieces_put ( of.kept, true, bytes );

	bool fine = taping_write ( of, bytes, why );

	of.out.close ( );

	return fine;

}

bool play::taping_write ( game_tape& of, const stock::list < uint8_t >& bytes, stock::text& why ) {

	of.written += bytes.count ( );

	if ( of.out.write ( bytes.data ( ), bytes.count ( ) ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( of.path ).take ( );
	of.out.close ( );

	return false;

}