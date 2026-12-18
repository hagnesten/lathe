#include "os/linux/sound/sound.h"
#include "os/linux/pulse/pulse.h"
#include "os/linux/alsa/alsa.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

void os::linux_sound_note ( sound_stream& stream, uint32_t bits ) {

	for ( uint32_t now = stream.notices.load ( ); ( now & bits ) != bits; ) {

		if ( stream.notices.swap_if ( now, now | bits ) )
			return;

	}

}

void os::linux_sound_measured ( sound_stream& stream, int64_t latency ) {

	if ( latency <= 0 )
		return;

	stream.latency_sum.add ( latency );
	stream.latency_count.add ( 1 );

	if ( latency > stream.latency_most.load ( ) )
		stream.latency_most.store ( latency );

}

void os::linux_sound_wake ( sound_stream& stream ) {

	uint64_t one = 1;

	if ( stream.wake >= 0 )
		linux_call ( LINUX_CALL_WRITE, stream.wake, &one, sizeof ( one ) );

}

void os::linux_sound_drain ( sound_stream& stream ) {

	uint64_t count = 0;

	if ( stream.wake >= 0 )
		linux_call ( LINUX_CALL_READ, stream.wake, &count, sizeof ( count ) );

}

int32_t os::linux_sound_wait ( int32_t file, int16_t wanted, int32_t wake, int64_t nanoseconds ) {

	linux_poll waits [ 2 ];
	int32_t count = 0;

	if ( file >= 0 ) {

		waits [ count ].file = file;
		waits [ count ].wanted = wanted;
		count++;

	}

	if ( wake >= 0 ) {

		waits [ count ].file = wake;
		waits [ count ].wanted = LINUX_POLL_IN;
		count++;

	}

	linux_time span = linux_span ( stock::max ( nanoseconds, static_cast < int64_t > ( 0 ) ) );

	if ( linux_call ( LINUX_CALL_PPOLL, waits, count, &span, nullptr, 8 ) <= 0 )
		return 0;

	int32_t result = 0;

	if ( file >= 0 && waits [ 0 ].happened != 0 )
		result |= LINUX_SOUND_READY;

	if ( wake >= 0 && waits [ count - 1 ].happened != 0 )
		result |= LINUX_SOUND_WOKEN;

	return result;

}

bool os::linux_sound_buffers ( sound_stream& stream ) {

	int64_t samples = static_cast < int64_t > ( stream.piece_frames ) * stream.channels;

	if ( samples <= 0 )
		return false;

	stream.frames = static_cast < float* > ( stock::allocate_zeroed ( samples * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::SOUND ) );
	stream.converted = static_cast < uint8_t* > ( stock::allocate_zeroed ( samples * 4 + PULSE_DESCRIPTOR_SIZE, stock::memory_tag::SOUND ) );

	return stream.frames && stream.converted;

}

os::sound_stream* os::linux_sound_open ( sound_flow flow, const char* device, int32_t period_frames, sound_fill fill, sound_take take, void* given ) {

	sound_stream* stream = stock::create < sound_stream > ( stock::memory_tag::SOUND );

	if ( !stream )
		return nullptr;

	stream->flow = flow;
	stream->fill = fill;
	stream->take = take;
	stream->given = given;

	int32_t card = -1;
	int32_t number = -1;
	bool hardware = alsa_device_parse ( device, card, number );
	bool named = device && device [ 0 ];
	int32_t opened = hardware ? SOUND_NO_SERVER : linux_pulse_open ( *stream, device, period_frames );
	bool fine = opened == SOUND_OPENED;

	if ( opened == SOUND_NO_SERVER && ( hardware || !named ) ) {

		linux_pulse_disconnect ( stream->link );
		stream->way = sound_way::ALSA;
		fine = linux_alsa_open ( *stream, card, number, period_frames );

	}

	if ( fine ) {

		int64_t wake = linux_call ( LINUX_CALL_EVENTFD2, 0, LINUX_EVENT_CLOEXEC | LINUX_EVENT_NONBLOCK );
		thread_settings how;

		how.name = "lathe sound";
		how.priority = thread_priority::HIGHEST;
		stream->wake = linux_failed ( wake ) ? -1 : static_cast < int32_t > ( wake );
		fine = stream->wake >= 0 && stream->worker.start ( linux_sound_thread, stream, how );

	}

	if ( !fine ) {

		linux_sound_close ( stream );

		return nullptr;

	}

	return stream;

}

void os::linux_sound_thread ( void* given ) {

	sound_stream& stream = *static_cast < sound_stream* > ( given );

	if ( stream.way == sound_way::PULSE )
		linux_pulse_run ( stream );
	else
		linux_alsa_run ( stream );

}

void os::linux_sound_close ( sound_stream* stream ) {

	if ( !stream )
		return;

	if ( stream->worker.started ( ) ) {

		stream->leaving.store ( 1 );
		linux_sound_wake ( *stream );
		stream->worker.join ( );

	}

	linux_pulse_close ( *stream );
	linux_alsa_close ( *stream );

	if ( stream->wake >= 0 )
		linux_call ( LINUX_CALL_CLOSE, stream->wake );

	stock::release ( stream->frames );
	stock::release ( stream->converted );
	stock::destroy ( stream );

}

#endif