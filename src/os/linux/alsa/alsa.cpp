#include "os/linux/alsa/alsa.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

#if defined ( __linux__ )

stock::text os::linux_alsa_path ( int32_t card, int32_t device, bool output ) {

	return stock::writer ( ).add ( LINUX_SOUND_FOLDER ).add ( "/pcmC" ).number ( card ).letter ( 'D' ).number ( device ).letter ( output ? 'p' : 'c' ).take ( );

}

bool os::linux_alsa_devices ( sound_flow flow, stock::list < sound_device_facts >& found ) {

	stock::list < folder_entry > entries;
	bool output = flow == sound_flow::OUTPUT;

	found.clear ( );

	if ( folder_list ( stock::text ( LINUX_SOUND_FOLDER ), entries ) != file_error::NONE )
		return false;

	for ( int32_t card = 0; card < LINUX_SOUND_CARDS; card++ ) {

		stock::text path = stock::writer ( ).add ( LINUX_SOUND_FOLDER ).add ( "/controlC" ).number ( card ).take ( );
		int64_t control = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), LINUX_O_RDONLY | LINUX_O_NONBLOCK | LINUX_O_CLOEXEC, 0 );

		if ( linux_failed ( control ) )
			continue;

		alsa_card_info card_info;
		stock::text card_name = linux_failed ( linux_call ( LINUX_CALL_IOCTL, control, ALSA_CONTROL_CARD_INFO, &card_info ) ) ? stock::writer ( ).add ( "Card " ).number ( card ).take ( ) : alsa_text ( card_info.name, sizeof ( card_info.name ) );
		int32_t device = -1;

		for ( int32_t step = 0; step < LINUX_SOUND_DEVICES_MOST; step++ ) {

			if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, control, ALSA_CONTROL_NEXT_PCM, &device ) ) || device < 0 )
				break;

			alsa_pcm_info info;

			info.device = static_cast < uint32_t > ( device );
			info.stream = output ? ALSA_PLAYBACK : ALSA_CAPTURE;

			if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, control, ALSA_CONTROL_PCM_INFO, &info ) ) )
				continue;

			sound_device_facts facts;
			stock::text part = alsa_text ( info.name, sizeof ( info.name ) );
			stock::writer name;

			name.add ( card_name );

			if ( !part.empty ( ) )
				name.add ( ", " ).add ( part );

			facts.id = alsa_device_name ( card, device );
			facts.name = name.take ( );
			facts.flow = flow;
			facts.preferred = found.empty ( );
			facts.channels = ALSA_USUAL_CHANNELS;
			facts.sample_rate = ALSA_USUAL_RATE;
			linux_alsa_probe ( linux_alsa_path ( card, device, output ), facts.channels, facts.sample_rate );
			found.push ( stock::move ( facts ) );

		}

		linux_call ( LINUX_CALL_CLOSE, control );

	}

	return true;

}

bool os::linux_alsa_first ( sound_flow flow, int32_t& card, int32_t& device ) {

	stock::list < sound_device_facts > found;

	if ( !linux_alsa_devices ( flow, found ) || found.empty ( ) )
		return false;

	return alsa_device_parse ( found [ 0 ].id.get ( ), card, device );

}

bool os::linux_alsa_probe ( const stock::text& path, int32_t& channels, int32_t& rate ) {

	int64_t pcm = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), LINUX_O_RDWR | LINUX_O_NONBLOCK | LINUX_O_CLOEXEC, 0 );

	if ( linux_failed ( pcm ) )
		return false;

	alsa_hw_params params;

	alsa_open_all ( params );

	bool fine = !linux_failed ( linux_call ( LINUX_CALL_IOCTL, pcm, ALSA_PCM_HW_REFINE, &params ) );
	int32_t most_channels = fine ? static_cast < int32_t > ( alsa_nearest ( alsa_range ( params, ALSA_CHANNELS ), ALSA_USUAL_CHANNELS ) ) : 0;
	int32_t usual_rate = fine ? static_cast < int32_t > ( alsa_nearest ( alsa_range ( params, ALSA_RATE ), ALSA_USUAL_RATE ) ) : 0;

	linux_call ( LINUX_CALL_CLOSE, pcm );

	if ( most_channels <= 0 || usual_rate <= 0 )
		return false;

	channels = most_channels;
	rate = usual_rate;

	return true;

}

bool os::linux_alsa_open ( sound_stream& stream, int32_t card, int32_t device, int32_t period_frames ) {

	bool output = stream.flow == sound_flow::OUTPUT;

	if ( card < 0 && !linux_alsa_first ( stream.flow, card, device ) )
		return false;

	stock::text path = linux_alsa_path ( card, device, output );
	int64_t pcm = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), LINUX_O_RDWR | LINUX_O_NONBLOCK | LINUX_O_CLOEXEC, 0 );

	if ( linux_failed ( pcm ) )
		return false;

	stream.pcm = static_cast < int32_t > ( pcm );

	int32_t protocol = ALSA_PROTOCOL;
	alsa_hw_params params;
	alsa_hw_params chosen;
	alsa_choice choice;

	linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_USER_VERSION, &protocol );
	alsa_open_all ( params );

	if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_HW_REFINE, &params ) ) || !alsa_choose ( params, ALSA_USUAL_CHANNELS, ALSA_USUAL_RATE, period_frames, choice ) )
		return false;

	alsa_apply ( chosen, choice );

	if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_HW_PARAMS, &chosen ) ) ) {

		choice.period = 0;
		alsa_apply ( chosen, choice );

		if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_HW_PARAMS, &chosen ) ) )
			return false;

	}

	stream.format = choice.format;
	stream.channels = static_cast < int32_t > ( alsa_least ( alsa_range ( chosen, ALSA_CHANNELS ) ) );
	stream.sample_rate = static_cast < int32_t > ( alsa_least ( alsa_range ( chosen, ALSA_RATE ) ) );
	stream.period_frames = static_cast < int32_t > ( alsa_least ( alsa_range ( chosen, ALSA_PERIOD_SIZE ) ) );
	stream.buffer_frames = static_cast < int32_t > ( alsa_least ( alsa_range ( chosen, ALSA_BUFFER_SIZE ) ) );

	if ( stream.channels <= 0 || stream.channels > SOUND_CHANNELS_MOST * 8 || stream.sample_rate <= 0 || stream.period_frames <= 0 || stream.buffer_frames < stream.period_frames )
		return false;

	stream.frame_bytes = stream.channels * alsa_sample_bytes ( stream.format );
	stream.queue_frames = period_frames > 0 ? stock::clamp ( period_frames, stream.period_frames, stream.buffer_frames ) : stream.buffer_frames;
	stream.piece_frames = stream.buffer_frames;
	stream.system_latency = 0;

	alsa_sw_params software;
	int32_t wake = output ? stream.buffer_frames - stream.queue_frames + stream.period_frames : stream.period_frames;

	alsa_software ( software, wake, output ? stream.buffer_frames : 1, stream.buffer_frames );

	if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_SW_PARAMS, &software ) ) )
		return false;

	if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_PREPARE ) ) )
		return false;

	stream.prepared = true;

	return linux_sound_buffers ( stream );

}

int64_t os::linux_alsa_delay ( sound_stream& stream ) {

	int64_t frames = 0;
	int64_t result = linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_DELAY, &frames );

	return linux_failed ( result ) ? result : frames;

}

int64_t os::linux_alsa_transfer ( sound_stream& stream, int32_t count ) {

	alsa_transfer transfer;

	transfer.frames = stream.converted;
	transfer.count = static_cast < uint64_t > ( count );

	int64_t result = linux_call ( LINUX_CALL_IOCTL, stream.pcm, stream.flow == sound_flow::OUTPUT ? ALSA_PCM_WRITE_FRAMES : ALSA_PCM_READ_FRAMES, &transfer );

	return linux_failed ( result ) ? result : transfer.result;

}

bool os::linux_alsa_begin ( sound_stream& stream ) {

	if ( !stream.prepared ) {

		if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_PREPARE ) ) )
			return false;

		stream.prepared = true;

	}

	if ( stream.flow == sound_flow::OUTPUT ) {

		int32_t count = stock::min ( stream.queue_frames, stream.piece_frames );

		stream.fill ( stream.given, stream.frames, count, stream.channels );
		alsa_from_float ( stream.frames, stream.converted, static_cast < int64_t > ( count ) * stream.channels, stream.format );

		int64_t put = linux_alsa_transfer ( stream, count );

		if ( put < 0 )
			return false;

		stream.frames_done.add ( count );
		stream.calls_done.add ( 1 );

	}

	return !linux_failed ( linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_START ) );

}

bool os::linux_alsa_recover ( sound_stream& stream, int64_t result ) {

	if ( result == -LINUX_EAGAIN || result == -LINUX_EINTR )
		return true;

	if ( result == -LINUX_ESTRPIPE ) {

		int64_t resumed = -LINUX_EAGAIN;

		for ( int32_t i = 0; i < LINUX_ALSA_RESUME_TRIES && resumed == -LINUX_EAGAIN; i++ ) {

			resumed = linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_RESUME );

			if ( resumed == -LINUX_EAGAIN )
				clock_rest ( LINUX_ALSA_RESUME_PAUSE );

		}

		if ( resumed == 0 )
			return true;

	}

	if ( result == -LINUX_EPIPE || result == -LINUX_ESTRPIPE ) {

		stream.prepared = false;

		if ( linux_alsa_begin ( stream ) )
			return true;

	}

	linux_sound_note ( stream, SOUND_NOTICE_REMOVED );

	return false;

}

bool os::linux_alsa_write ( sound_stream& stream ) {

	int64_t delay = linux_alsa_delay ( stream );

	if ( delay < 0 )
		return linux_alsa_recover ( stream, delay );

	int64_t space = static_cast < int64_t > ( stream.queue_frames ) - delay;

	if ( space < 1 )
		return true;

	int32_t count = static_cast < int32_t > ( stock::min ( space, static_cast < int64_t > ( stream.piece_frames ) ) );

	stream.fill ( stream.given, stream.frames, count, stream.channels );
	alsa_from_float ( stream.frames, stream.converted, static_cast < int64_t > ( count ) * stream.channels, stream.format );

	int64_t put = linux_alsa_transfer ( stream, count );

	if ( put < 0 )
		return linux_alsa_recover ( stream, put );

	stream.frames_done.add ( count );
	stream.calls_done.add ( 1 );
	linux_sound_measured ( stream, ( delay + put ) * 1000000000ll / stock::max ( stream.sample_rate, 1 ) );

	return true;

}

bool os::linux_alsa_read ( sound_stream& stream ) {

	int64_t ready = linux_alsa_delay ( stream );

	if ( ready < 0 )
		return linux_alsa_recover ( stream, ready );

	int32_t count = static_cast < int32_t > ( stock::clamp ( ready, static_cast < int64_t > ( stream.period_frames ), static_cast < int64_t > ( stream.piece_frames ) ) );
	int64_t got = linux_alsa_transfer ( stream, count );

	if ( got == -LINUX_EAGAIN )
		return true;

	if ( got < 0 )
		return linux_alsa_recover ( stream, got );

	if ( got == 0 )
		return true;

	alsa_to_float ( stream.converted, stream.frames, got * stream.channels, stream.format );
	stream.take ( stream.given, stream.frames, static_cast < int32_t > ( got ), stream.channels );
	stream.frames_done.add ( got );
	stream.calls_done.add ( 1 );
	linux_sound_measured ( stream, ready * 1000000000ll / stock::max ( stream.sample_rate, 1 ) );

	return true;

}

void os::linux_alsa_apply_wanted ( sound_stream& stream, bool& running ) {

	bool wanted = stream.wanted.load ( ) != 0;

	if ( wanted == running )
		return;

	if ( !wanted ) {

		linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_DROP );
		stream.prepared = false;
		running = false;
		stream.state.store ( SOUND_STREAM_STOPPED );

		return;

	}

	running = linux_alsa_begin ( stream );

	if ( !running ) {

		linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_DROP );
		stream.prepared = false;
		stream.wanted.store ( 0 );

	}

	stream.state.store ( running ? SOUND_STREAM_RUNNING : SOUND_STREAM_FAILED );

}

void os::linux_alsa_run ( sound_stream& stream ) {

	bool running = false;
	bool output = stream.flow == sound_flow::OUTPUT;

	while ( stream.leaving.load ( ) == 0 ) {

		linux_alsa_apply_wanted ( stream, running );

		int32_t ready = linux_sound_wait ( running ? stream.pcm : -1, output ? LINUX_POLL_OUT : LINUX_POLL_IN, stream.wake, LINUX_SOUND_IDLE );

		if ( ( ready & LINUX_SOUND_WOKEN ) != 0 )
			linux_sound_drain ( stream );

		if ( !running || ( ready & LINUX_SOUND_READY ) == 0 )
			continue;

		bool fine = output ? linux_alsa_write ( stream ) : linux_alsa_read ( stream );

		if ( !fine ) {

			linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_DROP );
			stream.prepared = false;
			running = false;
			stream.wanted.store ( 0 );
			stream.state.store ( SOUND_STREAM_FAILED );

		}

	}

	if ( running )
		linux_call ( LINUX_CALL_IOCTL, stream.pcm, ALSA_PCM_DROP );

}

void os::linux_alsa_close ( sound_stream& stream ) {

	if ( stream.pcm >= 0 )
		linux_call ( LINUX_CALL_CLOSE, stream.pcm );

	stream.pcm = -1;
	stream.prepared = false;

}

#endif