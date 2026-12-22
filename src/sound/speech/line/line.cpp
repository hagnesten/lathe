#include "sound/speech/line/line.h"
#include "stock/math/scalar/scalar.h"

bool sound::line_open ( speech_line& of ) {

	listening_begin ( of.ear );

	return stream_open_live ( of.out, 1, SPEECH_RATE, 0 );

}

void sound::line_take ( speech_line& of, uint32_t number, const stock::list < uint8_t >& bytes, int64_t now ) {

	int32_t ahead = static_cast < int32_t > ( number - of.next );

	if ( ( !of.going && of.held == 0 ) || ahead >= LINE_ROOM || ahead <= -LINE_ROOM ) {

		for ( line_frame& one : of.waiting )
			one.here = false;

		of.held = 0;
		of.next = number;
		of.since = now;
		ahead = 0;

	}

	if ( ahead < 0 ) {

		if ( of.going && of.hold < LINE_HOLD_MOST ) {

			of.hold++;
			of.owed++;

		}

		of.late = of.going;

		return;

	}

	line_frame& kept = of.waiting [ number % LINE_ROOM ];

	of.held += kept.here ? 0 : 1;
	kept.here = true;
	kept.bytes = bytes;

}

void sound::line_skip ( speech_line& of ) {

	while ( of.held > of.hold + LINE_EXTRA ) {

		line_frame& one = of.waiting [ of.next % LINE_ROOM ];

		of.held -= one.here ? 1 : 0;
		one.here = false;
		of.next++;

	}

}

void sound::line_fill ( speech_line& of, int64_t now ) {

	float samples [ SPEECH_HOP ];

	if ( !of.going && of.held > 0 && ( of.held >= of.hold || now - of.since >= of.hold * 1000000000ll * SPEECH_HOP / SPEECH_RATE ) )
		of.going = true;

	line_skip ( of );

	while ( of.going && stream_ahead ( of.out ) < LINE_AHEAD ) {

		line_frame& one = of.waiting [ of.next % LINE_ROOM ];

		if ( one.here ) {

			listening_frame ( of.ear, one.bytes.data ( ), one.bytes.count ( ), samples );
			one.here = false;
			of.held--;

		} else if ( of.held > 0 || stream_ahead ( of.out ) < LINE_DRY ) {

			listening_miss ( of.ear, samples );
			of.missed++;

			if ( of.owed > 0 ) {

				of.owed--;
				of.next--;

			}

		} else {

			break;

		}

		of.next++;
		of.loud = talking_loudness ( samples );
		stream_put ( of.out, samples, SPEECH_HOP );

		if ( of.held > 0 || of.ear.missed <= LISTENING_MISSED_MOST )
			continue;

		of.hold = of.late ? of.hold : stock::max ( of.hold - 1, LINE_HOLD_LEAST );
		of.going = false;
		of.owed = 0;
		of.late = false;
		of.loud = 0.0f;

	}

}

bool sound::line_speaking ( const speech_line& of ) {

	return of.going && of.loud > LINE_QUIET;

}