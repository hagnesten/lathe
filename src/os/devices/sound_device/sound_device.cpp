#include "os/devices/sound_device/sound_device.h"
#include "os/windows/sound/sound.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/sound/sound.h"
#include "os/linux/pulse/pulse.h"
#include "os/linux/alsa/alsa.h"
#include "os/linux/pulse_null/pulse_null.h"
#include "os/time/clock/clock.h"
#include "os/process/library/library.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/utf/utf.h"
#include "stock/essentials/basics/basics.h"

#if defined ( _WIN32 )

constinit os::sound_host_state os::sound_host_now;

constinit const os::win32_notification_calls os::sound_watch_calls = { os::sound_watch_query, os::sound_watch_keep, os::sound_watch_drop, os::sound_watch_state_changed, os::sound_watch_added, os::sound_watch_removed, os::sound_watch_preferred_changed, os::sound_watch_property_changed };

bool os::sound_host_begin ( ) {

	for ( ;; ) {

		int32_t stage = sound_host_now.stage.load ( );

		if ( stage == SOUND_HOST_READY )
			return true;

		if ( stage == SOUND_HOST_BROKEN )
			return false;

		if ( stage == SOUND_HOST_NEW && sound_host_now.stage.swap_if ( stage, SOUND_HOST_STARTING ) )
			break;

		SwitchToThread ( );

	}

	bool fine = CoIncrementMTAUsage ( &sound_host_now.apartment ) >= 0;

	if ( fine ) {

		sound_host_now.boost_library = library_open ( "avrt.dll" );
		sound_host_now.boost_begin = reinterpret_cast < win32_task_begin > ( library_find ( sound_host_now.boost_library, "AvSetMmThreadCharacteristicsW" ) );
		sound_host_now.boost_end = reinterpret_cast < win32_task_end > ( library_find ( sound_host_now.boost_library, "AvRevertMmThreadCharacteristics" ) );

	}

	sound_host_now.stage.store ( fine ? SOUND_HOST_READY : SOUND_HOST_BROKEN );

	return fine;

}

bool os::sound_same_guid ( const win32_guid& a, const win32_guid& b ) {

	return stock::bytes_equal ( &a, &b, sizeof ( win32_guid ) );

}

bool os::sound_same_wide ( const wchar_t* a, const wchar_t* b ) {

	if ( !a || !b )
		return false;

	int32_t at = 0;

	while ( a [ at ] && a [ at ] == b [ at ] )
		at++;

	return a [ at ] == b [ at ];

}

bool os::sound_format_is_float ( const win32_wave_format* format ) {

	if ( format->bits != 32 )
		return false;

	if ( format->tag == WIN32_SOUND_FORMAT_FLOAT )
		return true;

	if ( format->tag != WIN32_SOUND_FORMAT_EXTENSIBLE || format->extra_bytes < 22 )
		return false;

	win32_guid kind = reinterpret_cast < const win32_wave_format_wide* > ( format )->kind;

	return sound_same_guid ( kind, win32_sound_kind_float );

}

void os::sound_note ( sound_stream& stream, uint32_t bits ) {

	for ( uint32_t now = stream.notices.load ( ); ( now & bits ) != bits; ) {

		if ( stream.notices.swap_if ( now, now | bits ) )
			return;

	}

}

void os::sound_note_failure ( sound_stream& stream, int32_t result ) {

	if ( result == WIN32_SOUND_DEVICE_INVALIDATED || result == WIN32_SOUND_SERVICE_STOPPED )
		sound_note ( stream, SOUND_NOTICE_REMOVED );

}

int32_t __stdcall os::sound_watch_query ( win32_notification_client* self, const win32_guid* id, void** out ) {

	if ( !out )
		return WIN32_COM_BAD_POINTER;

	*out = nullptr;

	if ( !id || ( !sound_same_guid ( *id, win32_id_unknown ) && !sound_same_guid ( *id, win32_id_notification_client ) ) )
		return WIN32_COM_NO_INTERFACE;

	*out = self;

	return 0;

}

uint32_t __stdcall os::sound_watch_keep ( win32_notification_client* self ) {

	return 1;

}

uint32_t __stdcall os::sound_watch_drop ( win32_notification_client* self ) {

	return 1;

}

int32_t __stdcall os::sound_watch_state_changed ( win32_notification_client* self, const wchar_t* id, uint32_t state ) {

	if ( state != WIN32_SOUND_STATE_ACTIVE && sound_same_wide ( id, self->owner->device_id ) )
		sound_note ( *self->owner, SOUND_NOTICE_REMOVED );

	return 0;

}

int32_t __stdcall os::sound_watch_added ( win32_notification_client* self, const wchar_t* id ) {

	return 0;

}

int32_t __stdcall os::sound_watch_removed ( win32_notification_client* self, const wchar_t* id ) {

	if ( sound_same_wide ( id, self->owner->device_id ) )
		sound_note ( *self->owner, SOUND_NOTICE_REMOVED );

	return 0;

}

int32_t __stdcall os::sound_watch_preferred_changed ( win32_notification_client* self, int32_t flow, int32_t role, const wchar_t* id ) {

	int32_t way = self->owner->flow == sound_flow::OUTPUT ? WIN32_SOUND_FLOW_RENDER : WIN32_SOUND_FLOW_CAPTURE;

	if ( flow == way && role == WIN32_SOUND_ROLE_CONSOLE && !sound_same_wide ( id, self->owner->device_id ) )
		sound_note ( *self->owner, SOUND_NOTICE_PREFERRED_CHANGED );

	return 0;

}

int32_t __stdcall os::sound_watch_property_changed ( win32_notification_client* self, const wchar_t* id, const win32_property_key key ) {

	return 0;

}

bool os::sound_devices ( sound_flow flow, stock::list < sound_device_facts >& found ) {

	win32_device_enumerator* enumerator = nullptr;
	win32_device_collection* collection = nullptr;
	win32_device* preferred = nullptr;
	wchar_t* preferred_id = nullptr;
	int32_t way = flow == sound_flow::OUTPUT ? WIN32_SOUND_FLOW_RENDER : WIN32_SOUND_FLOW_CAPTURE;
	uint32_t count = 0;

	found.clear ( );

	if ( !sound_host_begin ( ) )
		return false;

	if ( CoCreateInstance ( &win32_class_device_enumerator, nullptr, WIN32_COM_CONTEXT_ALL, &win32_id_device_enumerator, reinterpret_cast < void** > ( &enumerator ) ) < 0 || !enumerator )
		return false;

	if ( enumerator->calls->preferred ( enumerator, way, WIN32_SOUND_ROLE_CONSOLE, &preferred ) >= 0 && preferred ) {

		preferred->calls->id ( preferred, &preferred_id );
		preferred->calls->drop ( preferred );

	}

	if ( enumerator->calls->list ( enumerator, way, WIN32_SOUND_STATE_ACTIVE, &collection ) >= 0 && collection )
		collection->calls->count ( collection, &count );

	for ( uint32_t i = 0; i < count; i++ ) {

		sound_device_facts facts;
		win32_device* device = nullptr;
		win32_property_store* store = nullptr;
		win32_audio_client* client = nullptr;
		wchar_t* id = nullptr;

		if ( collection->calls->item ( collection, i, &device ) < 0 || !device )
			continue;

		facts.flow = flow;

		if ( device->calls->id ( device, &id ) >= 0 && id ) {

			facts.id = stock::narrow ( id, stock::wide_length ( id ) );
			facts.preferred = sound_same_wide ( id, preferred_id );
			CoTaskMemFree ( id );

		}

		if ( device->calls->properties ( device, WIN32_COM_STORE_READ, &store ) >= 0 && store ) {

			win32_variant value = { };

			if ( store->calls->value ( store, &win32_key_device_name, &value ) >= 0 && value.kind == WIN32_COM_VARIANT_WIDE_TEXT && value.wide_text )
				facts.name = stock::narrow ( value.wide_text, stock::wide_length ( value.wide_text ) );

			PropVariantClear ( &value );
			store->calls->drop ( store );

		}

		if ( device->calls->activate ( device, &win32_id_audio_client, WIN32_COM_CONTEXT_ALL, nullptr, reinterpret_cast < void** > ( &client ) ) >= 0 && client ) {

			win32_wave_format* format = nullptr;

			if ( client->calls->mix_format ( client, &format ) >= 0 && format ) {

				facts.channels = format->channels;
				facts.sample_rate = static_cast < int32_t > ( format->sample_rate );
				CoTaskMemFree ( format );

			}

			client->calls->drop ( client );

		}

		device->calls->drop ( device );
		found.push ( stock::move ( facts ) );

	}

	if ( collection )
		collection->calls->drop ( collection );

	CoTaskMemFree ( preferred_id );
	enumerator->calls->drop ( enumerator );

	return true;

}

bool os::sound_open_client ( sound_stream& stream, int32_t period_frames ) {

	win32_wave_format* format = nullptr;
	win32_wave_format_wide own = { };
	bool opened = false;

	if ( stream.device->calls->activate ( stream.device, &win32_id_audio_client, WIN32_COM_CONTEXT_ALL, nullptr, reinterpret_cast < void** > ( &stream.client ) ) < 0 || !stream.client )
		return false;

	if ( stream.client->calls->mix_format ( stream.client, &format ) < 0 || !format )
		return false;

	bool direct = sound_format_is_float ( format );

	stream.channels = format->channels;
	stream.sample_rate = static_cast < int32_t > ( format->sample_rate );

	if ( direct && period_frames > 0 ) {

		win32_audio_client_three* quick = nullptr;
		uint32_t usual = 0;
		uint32_t step = 0;
		uint32_t least = 0;
		uint32_t most = 0;
		bool tried = false;

		if ( stream.client->calls->query ( stream.client, &win32_id_audio_client_three, reinterpret_cast < void** > ( &quick ) ) >= 0 && quick ) {

			if ( quick->calls->engine_periods ( quick, format, &usual, &step, &least, &most ) >= 0 && step > 0 && least <= most ) {

				uint32_t wanted = stock::clamp ( static_cast < uint32_t > ( period_frames ), least, most );

				wanted = stock::min ( ( wanted + step - 1 ) / step * step, most );

				if ( wanted < usual ) {

					tried = true;
					opened = quick->calls->initialize_shared ( quick, WIN32_SOUND_FLAG_EVENT, wanted, format, nullptr ) >= 0;

				}

				if ( opened )
					stream.period_frames = static_cast < int32_t > ( wanted );

			}

			quick->calls->first.drop ( reinterpret_cast < win32_audio_client* > ( quick ) );

		}

		if ( tried && !opened ) {

			stream.client->calls->drop ( stream.client );
			stream.client = nullptr;

			if ( stream.device->calls->activate ( stream.device, &win32_id_audio_client, WIN32_COM_CONTEXT_ALL, nullptr, reinterpret_cast < void** > ( &stream.client ) ) < 0 || !stream.client ) {

				CoTaskMemFree ( format );

				return false;

			}

		}

	}

	if ( !opened ) {

		const win32_wave_format* chosen = format;
		uint32_t flags = WIN32_SOUND_FLAG_EVENT;
		int64_t usual = 0;
		int64_t least = 0;

		if ( !direct ) {

			own.plain.tag = WIN32_SOUND_FORMAT_EXTENSIBLE;
			own.plain.channels = format->channels;
			own.plain.sample_rate = format->sample_rate;
			own.plain.frame_bytes = static_cast < uint16_t > ( format->channels * 4 );
			own.plain.bytes_per_second = format->sample_rate * format->channels * 4;
			own.plain.bits = 32;
			own.plain.extra_bytes = 22;
			own.valid_bits = 32;
			own.speakers = format->channels == 1 ? 0x4u : format->channels == 2 ? 0x3u : 0u;
			own.kind = win32_sound_kind_float;

			if ( format->tag == WIN32_SOUND_FORMAT_EXTENSIBLE && format->extra_bytes >= 22 )
				own.speakers = reinterpret_cast < const win32_wave_format_wide* > ( format )->speakers;

			chosen = &own.plain;
			flags |= WIN32_SOUND_FLAG_CONVERT | WIN32_SOUND_FLAG_CONVERT_QUALITY;

		}

		opened = stream.client->calls->initialize ( stream.client, WIN32_SOUND_SHARED, flags, 0, 0, chosen, nullptr ) >= 0;

		if ( opened && stream.client->calls->period ( stream.client, &usual, &least ) >= 0 )
			stream.period_frames = static_cast < int32_t > ( usual * stream.sample_rate / 10000000 );

	}

	CoTaskMemFree ( format );

	uint32_t frames = 0;
	int64_t latency = 0;

	if ( !opened || stream.client->calls->buffer_size ( stream.client, &frames ) < 0 || frames == 0 )
		return false;

	stream.buffer_frames = static_cast < int32_t > ( frames );
	stream.period_frames = stock::clamp ( stream.period_frames, 1, stream.buffer_frames );
	stream.queue_frames = period_frames > 0 ? stock::clamp ( period_frames, stream.period_frames, stream.buffer_frames ) : stream.buffer_frames;

	if ( stream.client->calls->latency ( stream.client, &latency ) >= 0 )
		stream.system_latency = latency * 100;

	return true;

}

os::sound_stream* os::sound_open ( sound_flow flow, const char* device, int32_t period_frames, sound_fill fill, sound_take take, void* given ) {

	if ( !sound_host_begin ( ) )
		return nullptr;

	void* block = stock::allocate ( sizeof ( sound_stream ), stock::memory_tag::SOUND );

	if ( !block )
		return nullptr;

	sound_stream* stream = stock::construct < sound_stream > ( block );
	int32_t way = flow == sound_flow::OUTPUT ? WIN32_SOUND_FLOW_RENDER : WIN32_SOUND_FLOW_CAPTURE;

	stream->flow = flow;
	stream->fill = fill;
	stream->take = take;
	stream->given = given;

	bool fine = CoCreateInstance ( &win32_class_device_enumerator, nullptr, WIN32_COM_CONTEXT_ALL, &win32_id_device_enumerator, reinterpret_cast < void** > ( &stream->enumerator ) ) >= 0 && stream->enumerator;

	if ( fine && device && device [ 0 ] ) {

		stock::list < wchar_t > wide;

		stock::widen ( device, stock::length ( device ), wide );
		fine = stream->enumerator->calls->find ( stream->enumerator, wide.data ( ), &stream->device ) >= 0 && stream->device;

	} else if ( fine ) {

		stream->follows_preferred = true;
		fine = stream->enumerator->calls->preferred ( stream->enumerator, way, WIN32_SOUND_ROLE_CONSOLE, &stream->device ) >= 0 && stream->device;

	}

	fine = fine && stream->device->calls->id ( stream->device, &stream->device_id ) >= 0 && stream->device_id;
	fine = fine && sound_open_client ( *stream, period_frames );

	if ( fine ) {

		stream->wake = CreateEventW ( nullptr, 0, 0, nullptr );
		fine = stream->wake && stream->client->calls->set_event ( stream->client, stream->wake ) >= 0;

	}

	if ( fine && flow == sound_flow::OUTPUT )
		fine = stream->client->calls->service ( stream->client, &win32_id_render_client, reinterpret_cast < void** > ( &stream->render ) ) >= 0 && stream->render;

	if ( fine && flow == sound_flow::INPUT ) {

		stream->quiet = static_cast < float* > ( stock::allocate_zeroed ( static_cast < int64_t > ( stream->buffer_frames ) * stream->channels * sizeof ( float ), stock::memory_tag::SOUND ) );
		fine = stream->quiet && stream->client->calls->service ( stream->client, &win32_id_capture_client, reinterpret_cast < void** > ( &stream->capture ) ) >= 0 && stream->capture;

	}

	if ( fine ) {

		if ( stream->client->calls->service ( stream->client, &win32_id_audio_clock, reinterpret_cast < void** > ( &stream->clock ) ) < 0 )
			stream->clock = nullptr;

		if ( stream->clock && stream->clock->calls->rate ( stream->clock, &stream->clock_rate ) < 0 )
			stream->clock_rate = 0;

		stream->watch.calls = &sound_watch_calls;
		stream->watch.owner = stream;
		stream->watching = stream->enumerator->calls->watch ( stream->enumerator, &stream->watch ) >= 0;
		stream->thread = CreateThread ( nullptr, 0, sound_thread, stream, 0, nullptr );
		fine = stream->thread != nullptr;

	}

	if ( !fine ) {

		sound_close ( stream );

		return nullptr;

	}

	return stream;

}

os::sound_stream* os::sound_open_output ( const char* device, int32_t period_frames, sound_fill fill, void* given ) {

	return fill ? sound_open ( sound_flow::OUTPUT, device, period_frames, fill, nullptr, given ) : nullptr;

}

os::sound_stream* os::sound_open_input ( const char* device, int32_t period_frames, sound_take take, void* given ) {

	return take ? sound_open ( sound_flow::INPUT, device, period_frames, nullptr, take, given ) : nullptr;

}

void os::sound_render_once ( sound_stream& stream ) {

	uint32_t padding = 0;
	uint8_t* data = nullptr;
	int32_t result = stream.client->calls->padding ( stream.client, &padding );

	if ( result < 0 || padding >= static_cast < uint32_t > ( stream.queue_frames ) ) {

		sound_note_failure ( stream, result );

		return;

	}

	uint32_t open = static_cast < uint32_t > ( stream.queue_frames ) - padding;

	result = stream.render->calls->take ( stream.render, open, &data );

	if ( result < 0 || !data ) {

		sound_note_failure ( stream, result );

		return;

	}

	stream.fill ( stream.given, reinterpret_cast < float* > ( data ), static_cast < int32_t > ( open ), stream.channels );
	sound_note_failure ( stream, stream.render->calls->give ( stream.render, open, 0 ) );

	int64_t written = stream.frames_done.add ( open );
	uint64_t position = 0;

	stream.calls_done.add ( 1 );

	if ( !stream.clock || stream.clock_rate == 0 || stream.clock->calls->position ( stream.clock, &position, nullptr ) < 0 )
		return;

	int64_t played = static_cast < int64_t > ( position * static_cast < uint64_t > ( stream.sample_rate ) / stream.clock_rate );
	int64_t waiting = stock::max ( written - played, static_cast < int64_t > ( 0 ) ) * 1000000000ll / stream.sample_rate;

	stream.latency_sum.add ( waiting );
	stream.latency_count.add ( 1 );

	if ( waiting > stream.latency_most.load ( ) )
		stream.latency_most.store ( waiting );

}

void os::sound_capture_once ( sound_stream& stream ) {

	for ( ;; ) {

		uint32_t next = 0;
		uint32_t frames = 0;
		uint32_t flags = 0;
		uint8_t* data = nullptr;
		int32_t result = stream.capture->calls->next_size ( stream.capture, &next );

		if ( result < 0 || next == 0 ) {

			sound_note_failure ( stream, result );

			return;

		}

		result = stream.capture->calls->take ( stream.capture, &data, &frames, &flags, nullptr, nullptr );

		if ( result < 0 ) {

			sound_note_failure ( stream, result );

			return;

		}

		if ( ( flags & WIN32_SOUND_BUFFER_SILENT ) != 0 || !data ) {

			for ( uint32_t left = frames; left > 0; ) {

				uint32_t part = stock::min ( left, static_cast < uint32_t > ( stream.buffer_frames ) );

				stream.take ( stream.given, stream.quiet, static_cast < int32_t > ( part ), stream.channels );
				left -= part;

			}

		} else if ( frames > 0 ) {

			stream.take ( stream.given, reinterpret_cast < const float* > ( data ), static_cast < int32_t > ( frames ), stream.channels );

		}

		stream.capture->calls->give ( stream.capture, frames );
		stream.frames_done.add ( frames );
		stream.calls_done.add ( 1 );

	}

}

void os::sound_apply_wanted ( sound_stream& stream, bool& running ) {

	bool wanted = stream.wanted.load ( ) != 0;

	if ( wanted == running )
		return;

	if ( !wanted ) {

		stream.client->calls->stop ( stream.client );
		running = false;
		stream.state.store ( SOUND_STREAM_STOPPED );

		return;

	}

	if ( stream.flow == sound_flow::OUTPUT )
		sound_render_once ( stream );

	int32_t result = stream.client->calls->start ( stream.client );

	sound_note_failure ( stream, result );
	running = result >= 0;

	if ( !running )
		stream.wanted.store ( 0 );

	stream.state.store ( running ? SOUND_STREAM_RUNNING : SOUND_STREAM_FAILED );

}

uint32_t __stdcall os::sound_thread ( void* given ) {

	sound_stream& stream = *static_cast < sound_stream* > ( given );
	uint32_t index = 0;
	void* boost = sound_host_now.boost_begin ? sound_host_now.boost_begin ( L"Pro Audio", &index ) : nullptr;
	bool running = false;

	while ( stream.leaving.load ( ) == 0 ) {

		uint32_t result = WaitForSingleObject ( stream.wake, 200 );

		if ( stream.leaving.load ( ) != 0 )
			break;

		sound_apply_wanted ( stream, running );

		if ( !running )
			continue;

		if ( result != WIN32_WAIT_TAKEN ) {

			uint32_t padding = 0;

			sound_note_failure ( stream, stream.client->calls->padding ( stream.client, &padding ) );

			continue;

		}

		if ( stream.flow == sound_flow::OUTPUT )
			sound_render_once ( stream );
		else
			sound_capture_once ( stream );

	}

	if ( running )
		stream.client->calls->stop ( stream.client );

	if ( boost && sound_host_now.boost_end )
		sound_host_now.boost_end ( boost );

	return 0;

}

bool os::sound_start ( sound_stream* stream ) {

	if ( !stream )
		return false;

	if ( stream->state.load ( ) == SOUND_STREAM_RUNNING )
		return true;

	stream->state.store ( SOUND_STREAM_PENDING );
	stream->wanted.store ( 1 );
	SetEvent ( stream->wake );

	for ( int32_t waited = 0; waited < 3000 && stream->state.load ( ) == SOUND_STREAM_PENDING; waited++ )
		Sleep ( 1 );

	return stream->state.load ( ) == SOUND_STREAM_RUNNING;

}

void os::sound_stop ( sound_stream* stream ) {

	if ( !stream || stream->state.load ( ) != SOUND_STREAM_RUNNING )
		return;

	stream->state.store ( SOUND_STREAM_PENDING );
	stream->wanted.store ( 0 );
	SetEvent ( stream->wake );

	for ( int32_t waited = 0; waited < 3000 && stream->state.load ( ) == SOUND_STREAM_PENDING; waited++ )
		Sleep ( 1 );

}

void os::sound_close ( sound_stream* stream ) {

	if ( !stream )
		return;

	if ( stream->thread ) {

		stream->leaving.store ( 1 );
		SetEvent ( stream->wake );
		WaitForSingleObject ( stream->thread, WIN32_INFINITE );
		CloseHandle ( stream->thread );

	}

	if ( stream->watching )
		stream->enumerator->calls->unwatch ( stream->enumerator, &stream->watch );

	if ( stream->clock )
		stream->clock->calls->drop ( stream->clock );

	if ( stream->render )
		stream->render->calls->drop ( stream->render );

	if ( stream->capture )
		stream->capture->calls->drop ( stream->capture );

	if ( stream->client )
		stream->client->calls->drop ( stream->client );

	if ( stream->device )
		stream->device->calls->drop ( stream->device );

	if ( stream->enumerator )
		stream->enumerator->calls->drop ( stream->enumerator );

	if ( stream->wake )
		CloseHandle ( stream->wake );

	CoTaskMemFree ( stream->device_id );
	stock::release ( stream->quiet );
	stock::destruct ( stream );
	stock::release ( stream );

}

bool os::sound_null_start ( const stock::text& folder ) {

	return false;

}

void os::sound_null_stop ( ) {

}

int64_t os::sound_null_heard ( ) {

	return 0;

}

int64_t os::sound_null_loud ( ) {

	return 0;

}

int64_t os::sound_null_recorded ( ) {

	return 0;

}

#elif defined ( __linux__ )

bool os::sound_null_start ( const stock::text& folder ) {

	return pulse_null_start ( folder );

}

void os::sound_null_stop ( ) {

	pulse_null_stop ( );

}

int64_t os::sound_null_heard ( ) {

	return pulse_null_now.server ? pulse_null_now.server->heard.load ( ) : 0;

}

int64_t os::sound_null_loud ( ) {

	return pulse_null_now.server ? pulse_null_now.server->loud.load ( ) : 0;

}

int64_t os::sound_null_recorded ( ) {

	return pulse_null_now.server ? pulse_null_now.server->recorded.load ( ) : 0;

}

bool os::sound_devices ( sound_flow flow, stock::list < sound_device_facts >& found ) {

	int32_t listed = linux_pulse_devices ( flow, found );

	if ( listed != SOUND_NO_SERVER )
		return listed == SOUND_OPENED;

	return linux_alsa_devices ( flow, found );

}

os::sound_stream* os::sound_open_output ( const char* device, int32_t period_frames, sound_fill fill, void* given ) {

	return fill ? linux_sound_open ( sound_flow::OUTPUT, device, period_frames, fill, nullptr, given ) : nullptr;

}

os::sound_stream* os::sound_open_input ( const char* device, int32_t period_frames, sound_take take, void* given ) {

	return take ? linux_sound_open ( sound_flow::INPUT, device, period_frames, nullptr, take, given ) : nullptr;

}

bool os::sound_start ( sound_stream* stream ) {

	if ( !stream )
		return false;

	if ( stream->state.load ( ) == SOUND_STREAM_RUNNING )
		return true;

	stream->state.store ( SOUND_STREAM_PENDING );
	stream->wanted.store ( 1 );
	linux_sound_wake ( *stream );

	for ( int32_t waited = 0; waited < 3000 && stream->state.load ( ) == SOUND_STREAM_PENDING; waited++ )
		clock_rest ( 1000000 );

	return stream->state.load ( ) == SOUND_STREAM_RUNNING;

}

void os::sound_stop ( sound_stream* stream ) {

	if ( !stream || stream->state.load ( ) != SOUND_STREAM_RUNNING )
		return;

	stream->state.store ( SOUND_STREAM_PENDING );
	stream->wanted.store ( 0 );
	linux_sound_wake ( *stream );

	for ( int32_t waited = 0; waited < 3000 && stream->state.load ( ) == SOUND_STREAM_PENDING; waited++ )
		clock_rest ( 1000000 );

}

void os::sound_close ( sound_stream* stream ) {

	linux_sound_close ( stream );

}

#endif

os::sound_stream_facts os::sound_facts ( const sound_stream* stream ) {

	sound_stream_facts facts;

	if ( !stream )
		return facts;

	int64_t count = stream->latency_count.load ( );

	facts.flow = stream->flow;
	facts.channels = stream->channels;
	facts.sample_rate = stream->sample_rate;
	facts.period_frames = stream->period_frames;
	facts.buffer_frames = stream->buffer_frames;
	facts.queue_frames = stream->queue_frames;
	facts.reported_latency = stream->system_latency + static_cast < int64_t > ( stream->queue_frames ) * 1000000000ll / stock::max ( stream->sample_rate, 1 );
	facts.measured_latency = count > 0 ? stream->latency_sum.load ( ) / count : 0;
	facts.most_latency = stream->latency_most.load ( );
	facts.frames_done = stream->frames_done.load ( );
	facts.calls_done = stream->calls_done.load ( );
	facts.running = stream->state.load ( ) == SOUND_STREAM_RUNNING;

	return facts;

}

int64_t os::sound_latency ( const sound_stream* stream ) {

	sound_stream_facts facts = sound_facts ( stream );

	return facts.measured_latency > 0 ? facts.measured_latency : facts.reported_latency;

}

uint32_t os::sound_notices ( sound_stream* stream ) {

	return stream ? stream->notices.exchange ( 0 ) : 0;

}