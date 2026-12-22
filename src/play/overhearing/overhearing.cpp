#include "play/overhearing/overhearing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"

play::overheard* play::overhearing_open ( overhearing& state, sound::mixer& mixer, const char* bus, int32_t id ) {

	overheard* found = nullptr;

	for ( overheard* each : state.all )
		if ( each->bus == bus )
			found = each;

	if ( !found ) {

		found = stock::create < overheard > ( stock::memory_tag::SOUND );

		if ( !sound::tap_make ( found->from, mixer.settings.channels ) || !sound::onsets_start ( found->ear, mixer.settings.sample_rate ) ) {

			stock::destroy ( found );

			return nullptr;

		}

		sound::loudness_start ( found->meter, mixer.settings.channels, mixer.settings.sample_rate );
		found->bus = stock::text ( bus );
		found->memory.resize ( ( found->from.channels + 1 ) * OVERHEARING_CHUNK );
		state.all.push ( found );

	}

	bool loose = found->id != id || found->from.users.load ( ) == 0;

	if ( loose && mixer.set_bus_tap ( id, &found->from ) )
		found->id = id;

	return found;

}

void play::overhearing_take ( overheard& one ) {

	float* planes [ TAP_CHANNELS_MOST ] = { };
	float* middle = one.memory.data ( ) + one.from.channels * OVERHEARING_CHUNK;
	float keep = static_cast < float > ( stock::exp ( -1.0 / static_cast < double > ( OVERHEARING_QUICK_SECONDS * static_cast < float > ( one.ear.sample_rate ) ) ) );

	for ( int32_t c = 0; c < one.from.channels; c++ )
		planes [ c ] = one.memory.data ( ) + c * OVERHEARING_CHUNK;

	for ( ; ; ) {

		int32_t got = sound::tap_read ( one.from, planes, OVERHEARING_CHUNK );

		if ( got == 0 )
			return;

		one.ear.frame = one.from.started.load ( ) + one.from.read - got;

		for ( int32_t i = 0; i < got; i++ ) {

			float sum = 0.0f;
			float square = 0.0f;

			for ( int32_t c = 0; c < one.from.channels; c++ ) {

				float value = planes [ c ] [ i ];

				sum += value;
				square = stock::max ( square, value * value );

			}

			middle [ i ] = sum / static_cast < float > ( one.from.channels );
			one.square = square + ( one.square - square ) * keep;
			one.peak = stock::max ( one.peak, square );

		}

		sound::onsets_take ( one.ear, middle, got );
		sound::loudness_take ( one.meter, planes, got );

	}

}

void play::overhearing_follow ( overhearing& state ) {

	for ( overheard* each : state.all )
		overhearing_take ( *each );

}

void play::overhearing_facts ( overheard& one, lathe::bus_facts& out ) {

	overhearing_take ( one );
	out.heard = true;
	out.level = stock::sqrt ( one.square );
	out.peak = stock::sqrt ( one.peak );
	out.loudness = sound::loudness_over ( one.meter, LOUDNESS_PARTS_NOW );
	out.loudness_short = sound::loudness_over ( one.meter, LOUDNESS_PARTS );
	out.loudness_whole = sound::loudness_whole ( one.meter );
	out.rise = one.ear.rise;
	out.struck = one.ear.struck;
	out.strikes = one.ear.strikes;
	one.peak = 0.0f;

	for ( int32_t b = 0; b < ONSETS_BANDS; b++ )
		out.bands [ b ] = one.ear.bands [ b ];

}

void play::overhearing_stop ( overhearing& state ) {

	for ( overheard* each : state.all )
		stock::destroy ( each );

	state.all.clear ( );

}