#include "play/speakers/speakers.h"
#include "stock/memory/allocator/allocator.h"

play::speaker* play::speakers_find ( const speakers_state& of, int32_t slot ) {

	for ( speaker* one : of.lines )
		if ( one->slot == slot )
			return one;

	return nullptr;

}

void play::speakers_mute ( speakers_state& of, int32_t slot, bool on ) {

	int32_t at = of.muted.find ( slot );

	if ( on && at < 0 )
		of.muted.push ( slot );
	else if ( !on && at >= 0 )
		of.muted.remove ( at );

}

void play::speakers_hear ( speakers_state& of, int32_t slot, uint32_t number, uint8_t away, const stock::list < uint8_t >& bytes, int32_t most, int64_t now ) {

	speaker* found = speakers_find ( of, slot );

	if ( of.muted.find ( slot ) >= 0 || ( !found && of.lines.count ( ) >= most ) )
		return;

	if ( !found ) {

		found = stock::create < speaker > ( stock::memory_tag::SOUND );
		found->slot = slot;

		if ( !sound::line_open ( found->line ) ) {

			stock::destroy ( found );

			return;

		}

		of.lines.push ( found );

	}

	found->heard = now;
	found->away = away;
	sound::line_take ( found->line, number, bytes, now );

}

void play::speakers_play ( speakers_state& of, sound::mixer& mixer, int32_t bus, int64_t now ) {

	for ( int32_t i = of.lines.count ( ) - 1; i >= 0; i-- ) {

		speaker& one = *of.lines [ i ];

		if ( now - one.heard > SPEAKERS_KEPT ) {

			mixer.stop ( one.voice );

			if ( one.line.out.users.load ( ) == 0 ) {

				stock::destroy ( &one );
				of.lines.remove ( i );

			}

			continue;

		}

		sound::line_fill ( one.line, now );

		if ( mixer.playing ( one.voice ) ) {

			mixer.set_volume ( one.voice, one.gain, SPEAKERS_GLIDE );
			mixer.set_pan ( one.voice, one.pan );
			mixer.set_route ( one.voice, bus );

			continue;

		}

		sound::voice_settings how;

		how.volume = one.gain;
		how.pan = one.pan;
		how.bus = bus;
		how.priority = SPEAKERS_PRIORITY;
		one.voice = mixer.play_stream ( one.line.out, how );

	}

}

bool play::speakers_speaks ( const speakers_state& of, int32_t slot ) {

	const speaker* found = speakers_find ( of, slot );

	return found && sound::line_speaking ( found->line );

}

void play::speakers_stop ( speakers_state& of ) {

	for ( speaker* one : of.lines )
		stock::destroy ( one );

	of.lines.clear ( );

}