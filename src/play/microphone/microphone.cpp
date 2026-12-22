#include "play/microphone/microphone.h"
#include "sound/formats/wav/wav.h"
#include "os/files/files/files.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

play::microphone::~microphone ( ) {

	microphone_forget ( *this );

}

bool play::microphone_open ( microphone& one, const char* device, float seconds, stock::text& why ) {

	stock::text wanted = stock::text ( device ? device : "" );

	if ( one.open )
		return true;

	if ( !wanted.empty ( ) ) {

		os::sound_devices ( os::sound_flow::INPUT, one.devices );

		for ( const os::sound_device_facts& each : one.devices )
			if ( each.name == wanted )
				wanted = each.id;

	}

	os::sound_stream* stream = os::sound_open_input ( wanted.empty ( ) ? nullptr : wanted.get ( ), MICROPHONE_PERIOD, microphone_take, &one );

	if ( !stream ) {

		why = stock::text ( "no microphone could be opened" );

		return false;

	}

	os::sound_stream_facts facts = os::sound_facts ( stream );

	if ( !microphone_ready ( one, facts.channels, facts.sample_rate, seconds, why ) ) {

		os::sound_close ( stream );

		return false;

	}

	one.stream = stream;

	if ( os::sound_start ( stream ) )
		return true;

	microphone_forget ( one );
	why = stock::text ( "the microphone would not start" );

	return false;

}

bool play::microphone_ready ( microphone& one, int32_t channels, int32_t sample_rate, float seconds, stock::text& why ) {

	int32_t kept = stock::clamp ( channels, 1, MICROPHONE_CHANNELS_MOST );
	int32_t lead = static_cast < int32_t > ( MICROPHONE_LEAD_SECONDS * static_cast < float > ( sample_rate ) );

	sound::stream_source* made = stock::create < sound::stream_source > ( stock::memory_tag::SOUND );

	if ( sample_rate <= 0 || !sound::stream_open_live ( *made, kept, sample_rate, lead ) ) {

		stock::destroy ( made );
		why = stock::text ( "there is no memory for the microphone" );

		return false;

	}

	one.live = made;
	one.channels = kept;
	one.sample_rate = sample_rate;
	one.kept = static_cast < int32_t > ( stock::clamp ( seconds, 0.1f, MICROPHONE_SECONDS_MOST ) * static_cast < float > ( sample_rate ) );
	one.room = one.kept + MICROPHONE_MARGIN;

	for ( int32_t c = 0; c < kept; c++ )
		one.tape [ c ].fill ( one.room, 0.0f );

	one.written.store ( 0 );
	one.energy.store ( 0 );
	one.peak.store ( 0 );
	one.read_to = 0;
	one.open = true;

	return true;

}

void play::microphone_close ( microphone& one, sound::mixer& mixer ) {

	if ( !one.open )
		return;

	if ( one.stream ) {

		os::sound_stop ( one.stream );
		os::sound_close ( one.stream );
		one.stream = nullptr;

	}

	microphone_quiet ( one, mixer );
	one.past.push ( one.live );
	one.live = nullptr;
	one.open = false;

}

void play::microphone_forget ( microphone& one ) {

	if ( one.stream ) {

		os::sound_stop ( one.stream );
		os::sound_close ( one.stream );
		one.stream = nullptr;

	}

	for ( sound::stream_source* each : one.past )
		stock::destroy ( each );

	one.past.clear ( );
	stock::destroy ( one.live );
	one.live = nullptr;
	one.heard = sound::voice_id ( );
	one.open = false;
	one.written.store ( 0 );
	one.kept = 0;
	one.room = 0;

	for ( stock::list < float >& each : one.tape )
		each.clear ( );

	for ( sound::clip* each : one.takes )
		stock::destroy ( each );

	one.takes.clear ( );

}

void play::microphone_take ( void* given, const float* frames, int32_t frame_count, int32_t channels ) {

	microphone& one = *static_cast < microphone* > ( given );

	if ( !one.open || channels < one.channels || frame_count <= 0 )
		return;

	int64_t at = one.written.load ( );

	for ( int32_t c = 0; c < one.channels; c++ )
		for ( int32_t i = 0; i < frame_count; i++ )
			one.tape [ c ] [ static_cast < int32_t > ( ( at + i ) % one.room ) ] = frames [ i * channels + c ];

	one.written.store ( at + frame_count );
	microphone_measure ( one, frames, frame_count, channels );
	sound::stream_push ( *one.live, frames, frame_count, channels );

}

void play::microphone_measure ( microphone& one, const float* frames, int32_t frame_count, int32_t channels ) {

	float before = stock::float_from_bits ( one.energy.load ( ) );
	float loudest = stock::float_from_bits ( one.peak.load ( ) );
	double sum = 0.0;

	for ( int32_t i = 0; i < frame_count; i++ ) {

		for ( int32_t c = 0; c < one.channels; c++ ) {

			float value = frames [ i * channels + c ];

			sum += static_cast < double > ( value ) * static_cast < double > ( value );
			loudest = stock::max ( loudest, stock::abs ( value ) );

		}

	}

	double share = 1.0 - stock::exp ( -static_cast < double > ( frame_count ) / ( MICROPHONE_LEVEL_SECONDS * one.sample_rate ) );
	float now = static_cast < float > ( sum / ( static_cast < double > ( frame_count ) * one.channels ) );

	one.energy.store ( stock::float_bits ( stock::lerp ( before, now, static_cast < float > ( share ) ) ) );
	one.peak.store ( stock::float_bits ( loudest ) );

}

lathe::microphone_facts play::microphone_look ( microphone& one ) {

	lathe::microphone_facts made;

	made.open = one.open;
	made.channels = one.channels;
	made.sample_rate = one.sample_rate;
	made.frames = one.written.load ( );

	if ( !one.open )
		return made;

	made.level = stock::sqrt ( stock::float_from_bits ( one.energy.load ( ) ) );
	made.peak = stock::float_from_bits ( one.peak.exchange ( 0 ) );

	return made;

}

int32_t play::microphone_read ( microphone& one, float* into, int32_t room ) {

	int64_t end = one.written.load ( );
	int64_t first = stock::max ( one.read_to, end - one.kept );
	int32_t count = static_cast < int32_t > ( stock::min ( end - first, static_cast < int64_t > ( room ) ) );

	for ( int32_t i = 0; i < count; i++ ) {

		float sum = 0.0f;

		for ( int32_t c = 0; c < one.channels; c++ )
			sum += one.tape [ c ] [ static_cast < int32_t > ( ( first + i ) % one.room ) ];

		into [ i ] = sum / static_cast < float > ( one.channels );

	}

	one.read_to = first + count;

	return count;

}

bool play::microphone_hear ( microphone& one, sound::mixer& mixer, float volume, int32_t bus, stock::text& why ) {

	if ( !one.open ) {

		why = stock::text ( "no microphone is open" );

		return false;

	}

	if ( one.heard.valid ( ) && mixer.playing ( one.heard ) )
		return mixer.set_volume ( one.heard, volume, MICROPHONE_GLIDE ) && mixer.set_route ( one.heard, bus );

	sound::voice_settings how;

	how.volume = volume;
	how.bus = bus;
	how.fade_in = MICROPHONE_GLIDE;
	one.behind = static_cast < float > ( one.live->lead );
	sound::stream_seek ( *one.live, 0 );
	one.heard = mixer.play_stream ( *one.live, how );

	if ( one.heard.valid ( ) )
		return true;

	why = stock::text ( "no voice is free" );

	return false;

}

void play::microphone_quiet ( microphone& one, sound::mixer& mixer ) {

	if ( one.heard.valid ( ) )
		mixer.stop ( one.heard, MICROPHONE_GLIDE );

	one.heard = sound::voice_id ( );

}

void play::microphone_follow ( microphone& one, sound::mixer& mixer, double seconds ) {

	microphone_reclaim ( one );

	if ( !one.heard.valid ( ) || !mixer.playing ( one.heard ) || !sound::stream_ready ( *one.live ) )
		return;

	float lead = static_cast < float > ( one.live->lead );
	float behind = static_cast < float > ( one.live->written.load ( ) - one.live->taken.load ( ) );

	if ( behind > lead * MICROPHONE_BEHIND_MOST ) {

		mixer.seek ( one.heard, 0 );
		one.behind = lead;

		return;

	}

	one.behind = stock::lerp ( one.behind, behind, stock::saturate ( static_cast < float > ( seconds ) * 4.0f ) );
	mixer.set_pitch ( one.heard, 1.0f + stock::clamp ( ( one.behind - lead ) / lead * MICROPHONE_BEND_MOST, -MICROPHONE_BEND_MOST, MICROPHONE_BEND_MOST ) );

}

bool play::microphone_copy ( const microphone& one, sound::clip& out ) {

	int64_t end = one.written.load ( );
	int32_t count = static_cast < int32_t > ( stock::min ( end, static_cast < int64_t > ( one.kept ) ) );

	if ( count <= 0 || !out.make ( one.channels, one.sample_rate, count ) )
		return false;

	int32_t first = static_cast < int32_t > ( ( end - count ) % one.room );
	int32_t head = stock::min ( count, one.room - first );

	for ( int32_t c = 0; c < one.channels; c++ ) {

		stock::bytes_copy ( out.plane ( c ), one.tape [ c ].data ( ) + first, static_cast < int64_t > ( head ) * static_cast < int64_t > ( sizeof ( float ) ) );
		stock::bytes_copy ( out.plane ( c ) + head, one.tape [ c ].data ( ), static_cast < int64_t > ( count - head ) * static_cast < int64_t > ( sizeof ( float ) ) );

	}

	return true;

}

bool play::microphone_play ( microphone& one, sound::mixer& mixer, float volume, int32_t bus, stock::text& why ) {

	sound::clip* made = stock::create < sound::clip > ( stock::memory_tag::SOUND );
	sound::voice_settings how;

	how.volume = volume;
	how.bus = bus;

	if ( microphone_copy ( one, *made ) && mixer.play ( *made, how ).valid ( ) ) {

		one.takes.push ( made );

		return true;

	}

	stock::destroy ( made );
	why = stock::text ( "nothing has been recorded" );

	return false;

}

bool play::microphone_save ( const microphone& one, const stock::text& path, stock::text& why ) {

	sound::clip made;
	stock::list < uint8_t > bytes;

	if ( !microphone_copy ( one, made ) || !sound::wav_write ( made, sound::wav_kind::PCM_24, bytes ) ) {

		why = stock::text ( "nothing has been recorded" );

		return false;

	}

	if ( os::file_replace ( path, bytes ) == os::file_error::NONE )
		return true;

	why = stock::text ( "the file cannot be written" );

	return false;

}

int32_t play::microphone_name ( microphone& one, int32_t index, char* into, int32_t room ) {

	if ( index == 0 )
		os::sound_devices ( os::sound_flow::INPUT, one.devices );

	if ( index >= 0 && index < one.devices.count ( ) && into && room > 0 ) {

		const stock::text& name = one.devices [ index ].name;
		int32_t size = stock::min ( name.size ( ), room - 1 );

		stock::bytes_copy ( into, name.get ( ), size );
		into [ size ] = 0;

	}

	return one.devices.count ( );

}

void play::microphone_reclaim ( microphone& one ) {

	for ( int32_t i = one.takes.count ( ) - 1; i >= 0; i-- ) {

		if ( one.takes [ i ]->in_use ( ) )
			continue;

		stock::destroy ( one.takes [ i ] );
		one.takes.remove ( i );

	}

	for ( int32_t i = one.past.count ( ) - 1; i >= 0; i-- ) {

		if ( one.past [ i ]->users.load ( ) != 0 )
			continue;

		stock::destroy ( one.past [ i ] );
		one.past.remove ( i );

	}

}