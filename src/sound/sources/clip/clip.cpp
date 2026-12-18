#include "sound/sources/clip/clip.h"
#include "stock/essentials/check/check.h"
#include "stock/memory/allocator/allocator.h"

sound::clip::clip ( clip&& other ) : samples ( other.samples ), channels ( other.channels ), sample_rate ( other.sample_rate ), frames ( other.frames ), loop_start ( other.loop_start ), loop_end ( other.loop_end ) {

	LATHE_CHECK ( !other.in_use ( ) );

	other.samples = nullptr;
	other.channels = 0;
	other.sample_rate = 0;
	other.frames = 0;
	other.loop_start = 0;
	other.loop_end = 0;

}

sound::clip::~clip ( ) {

	clear ( );

}

sound::clip& sound::clip::operator = ( clip&& other ) {

	if ( this == &other )
		return *this;

	LATHE_CHECK ( !other.in_use ( ) );

	clear ( );
	samples = other.samples;
	channels = other.channels;
	sample_rate = other.sample_rate;
	frames = other.frames;
	loop_start = other.loop_start;
	loop_end = other.loop_end;
	other.samples = nullptr;
	other.channels = 0;
	other.sample_rate = 0;
	other.frames = 0;
	other.loop_start = 0;
	other.loop_end = 0;

	return *this;

}

bool sound::clip::make ( int32_t channel_count, int32_t rate, int32_t frame_count ) {

	clear ( );

	if ( channel_count < 1 || channel_count > CLIP_CHANNELS_MOST || rate < 1 || frame_count < 0 )
		return false;

	samples = static_cast < float* > ( stock::allocate_zeroed ( static_cast < int64_t > ( channel_count ) * frame_count * sizeof ( float ), stock::memory_tag::SOUND ) );

	if ( !samples )
		return false;

	channels = channel_count;
	sample_rate = rate;
	frames = frame_count;

	return true;

}

void sound::clip::clear ( ) {

	LATHE_CHECK ( !in_use ( ) );

	stock::release ( samples );
	samples = nullptr;
	channels = 0;
	sample_rate = 0;
	frames = 0;
	loop_start = 0;
	loop_end = 0;

}

float* sound::clip::plane ( int32_t channel ) {

	LATHE_CHECK ( channel >= 0 && channel < channels );

	return samples + static_cast < int64_t > ( channel ) * frames;

}

const float* sound::clip::plane ( int32_t channel ) const {

	LATHE_CHECK ( channel >= 0 && channel < channels );

	return samples + static_cast < int64_t > ( channel ) * frames;

}

bool sound::clip::has_loop ( ) const {

	return loop_end > loop_start;

}

bool sound::clip::set_loop ( int32_t start, int32_t end ) {

	if ( start < 0 || end <= start || end > frames )
		return false;

	loop_start = start;
	loop_end = end;

	return true;

}

void sound::clip::clear_loop ( ) {

	loop_start = 0;
	loop_end = 0;

}

bool sound::clip::in_use ( ) const {

	return users.load ( ) != 0;

}

double sound::clip::seconds ( ) const {

	return sample_rate > 0 ? static_cast < double > ( frames ) / sample_rate : 0.0;

}