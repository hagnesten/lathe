#include "tests/sound_tools/sound_tools.h"
#include "sound/mixing/levels/levels.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"
#include "os/process/console/console.h"

tests::sound_take::sound_take ( int32_t channel_count, int32_t frame_count ) : channels ( channel_count ), frames ( frame_count ) {

	for ( int32_t c = 0; c < channels; c++ )
		planes [ c ] = static_cast < float* > ( stock::allocate_zeroed ( static_cast < int64_t > ( frames ) * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::TESTS ) );

}

tests::sound_take::~sound_take ( ) {

	for ( int32_t c = 0; c < channels; c++ )
		stock::release ( planes [ c ] );

}

float tests::sound_take::peak ( int32_t from, int32_t to ) const {

	float most = 0.0f;

	for ( int32_t c = 0; c < channels; c++ )
		for ( int32_t i = from; i < to; i++ )
			most = stock::max ( most, stock::abs ( planes [ c ] [ i ] ) );

	return most;

}

void tests::sound_fill_tone ( sound::clip& into, int32_t rate, int32_t frames, double frequency, float amplitude ) {

	into.make ( 1, rate, frames );

	for ( int32_t i = 0; i < frames; i++ )
		into.samples [ i ] = static_cast < float > ( amplitude * stock::sin ( stock::tau * frequency * i / rate ) );

}

void tests::sound_fill_ramp ( sound::clip& into, int32_t rate, int32_t frames ) {

	into.make ( 1, rate, frames );

	for ( int32_t i = 0; i < frames; i++ )
		into.samples [ i ] = sound_ramp_value ( i );

}

void tests::sound_fill_level ( sound::clip& into, int32_t rate, int32_t frames, float level ) {

	into.make ( 1, rate, frames );

	for ( int32_t i = 0; i < frames; i++ )
		into.samples [ i ] = level;

}

float tests::sound_ramp_value ( int64_t frame ) {

	return static_cast < float > ( frame % 997 + 1 ) / 1024.0f;

}

sound::mixer_settings tests::sound_plain_settings ( int32_t channels, int32_t rate ) {

	sound::mixer_settings made;

	made.channels = channels;
	made.sample_rate = rate;
	made.voices = 32;
	made.mixed_voices = 32;
	made.buses = 8;
	made.limiter_frames = 0;

	return made;

}

void tests::sound_note ( const char* line ) {

	stock::writer out;

	out.add ( "  " ).add ( line ).letter ( '\n' );
	os::console_write ( out.get ( ), out.size ( ) );

}