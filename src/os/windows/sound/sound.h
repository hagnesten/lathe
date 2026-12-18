#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "os/devices/sound_device/sound_device.h"

#if defined ( _WIN32 )

#define WIN32_COM_CONTEXT_ALL 0x17u
#define WIN32_COM_NO_INTERFACE ( static_cast < int32_t > ( 0x80004002u ) )
#define WIN32_COM_BAD_POINTER ( static_cast < int32_t > ( 0x80004003u ) )
#define WIN32_COM_VARIANT_WIDE_TEXT 31
#define WIN32_COM_STORE_READ 0u
#define WIN32_SOUND_FLOW_RENDER 0
#define WIN32_SOUND_FLOW_CAPTURE 1
#define WIN32_SOUND_ROLE_CONSOLE 0
#define WIN32_SOUND_STATE_ACTIVE 1u
#define WIN32_SOUND_SHARED 0
#define WIN32_SOUND_FLAG_EVENT 0x00040000u
#define WIN32_SOUND_FLAG_CONVERT 0x80000000u
#define WIN32_SOUND_FLAG_CONVERT_QUALITY 0x08000000u
#define WIN32_SOUND_BUFFER_SILENT 0x2u
#define WIN32_SOUND_DEVICE_INVALIDATED ( static_cast < int32_t > ( 0x88890004u ) )
#define WIN32_SOUND_SERVICE_STOPPED ( static_cast < int32_t > ( 0x88890010u ) )
#define WIN32_SOUND_FORMAT_PCM 1
#define WIN32_SOUND_FORMAT_FLOAT 3
#define WIN32_SOUND_FORMAT_EXTENSIBLE 0xFFFE
#define SOUND_STREAM_STOPPED 0
#define SOUND_STREAM_RUNNING 1
#define SOUND_STREAM_FAILED 2
#define SOUND_STREAM_PENDING 3
#define SOUND_HOST_NEW 0
#define SOUND_HOST_STARTING 1
#define SOUND_HOST_READY 2
#define SOUND_HOST_BROKEN 3

namespace os {

	struct win32_guid {

		uint32_t first;
		uint16_t second;
		uint16_t third;
		uint8_t rest [ 8 ];

	};

	struct win32_property_key {

		win32_guid set;
		uint32_t item;

	};

	struct win32_variant {

		uint16_t kind;
		uint16_t reserved_one;
		uint16_t reserved_two;
		uint16_t reserved_three;
		wchar_t* wide_text;
		void* more;

	};

#pragma pack ( push, 1 )

	struct win32_wave_format {

		uint16_t tag;
		uint16_t channels;
		uint32_t sample_rate;
		uint32_t bytes_per_second;
		uint16_t frame_bytes;
		uint16_t bits;
		uint16_t extra_bytes;

	};

	struct win32_wave_format_wide {

		win32_wave_format plain;
		uint16_t valid_bits;
		uint32_t speakers;
		win32_guid kind;

	};

#pragma pack ( pop )

	struct win32_unknown;
	struct win32_device_enumerator;
	struct win32_device_collection;
	struct win32_device;
	struct win32_property_store;
	struct win32_audio_client;
	struct win32_audio_client_three;
	struct win32_render_client;
	struct win32_capture_client;
	struct win32_audio_clock;
	struct win32_notification_client;

	struct win32_unknown_calls {

		int32_t ( __stdcall *query ) ( win32_unknown* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall *keep ) ( win32_unknown* self );
		uint32_t ( __stdcall *drop ) ( win32_unknown* self );

	};

	struct win32_unknown {

		const win32_unknown_calls* calls;

	};

	struct win32_device_enumerator_calls {

		int32_t ( __stdcall *query ) ( win32_device_enumerator* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall *keep ) ( win32_device_enumerator* self );
		uint32_t ( __stdcall *drop ) ( win32_device_enumerator* self );
		int32_t ( __stdcall *list ) ( win32_device_enumerator* self, int32_t flow, uint32_t states, win32_device_collection** out );
		int32_t ( __stdcall *preferred ) ( win32_device_enumerator* self, int32_t flow, int32_t role, win32_device** out );
		int32_t ( __stdcall *find ) ( win32_device_enumerator* self, const wchar_t* id, win32_device** out );
		int32_t ( __stdcall *watch ) ( win32_device_enumerator* self, win32_notification_client* client );
		int32_t ( __stdcall *unwatch ) ( win32_device_enumerator* self, win32_notification_client* client );

	};

	struct win32_device_enumerator {

		const win32_device_enumerator_calls* calls;

	};

	struct win32_device_collection_calls {

		int32_t ( __stdcall *query ) ( win32_device_collection* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall *keep ) ( win32_device_collection* self );
		uint32_t ( __stdcall *drop ) ( win32_device_collection* self );
		int32_t ( __stdcall *count ) ( win32_device_collection* self, uint32_t* out );
		int32_t ( __stdcall *item ) ( win32_device_collection* self, uint32_t at, win32_device** out );

	};

	struct win32_device_collection {

		const win32_device_collection_calls* calls;

	};

	struct win32_device_calls {

		int32_t ( __stdcall *query ) ( win32_device* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall *keep ) ( win32_device* self );
		uint32_t ( __stdcall *drop ) ( win32_device* self );
		int32_t ( __stdcall *activate ) ( win32_device* self, const win32_guid* id, uint32_t context, win32_variant* options, void** out );
		int32_t ( __stdcall *properties ) ( win32_device* self, uint32_t access, win32_property_store** out );
		int32_t ( __stdcall *id ) ( win32_device* self, wchar_t** out );
		int32_t ( __stdcall *state ) ( win32_device* self, uint32_t* out );

	};

	struct win32_device {

		const win32_device_calls* calls;

	};

	struct win32_property_store_calls {

		int32_t ( __stdcall *query ) ( win32_property_store* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall *keep ) ( win32_property_store* self );
		uint32_t ( __stdcall *drop ) ( win32_property_store* self );
		int32_t ( __stdcall *count ) ( win32_property_store* self, uint32_t* out );
		int32_t ( __stdcall *key_at ) ( win32_property_store* self, uint32_t at, win32_property_key* out );
		int32_t ( __stdcall *value ) ( win32_property_store* self, const win32_property_key* key, win32_variant* out );
		int32_t ( __stdcall *set_value ) ( win32_property_store* self, const win32_property_key* key, const win32_variant* value );
		int32_t ( __stdcall *commit ) ( win32_property_store* self );

	};

	struct win32_property_store {

		const win32_property_store_calls* calls;

	};

	struct win32_audio_client_calls {

		int32_t ( __stdcall *query ) ( win32_audio_client* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall *keep ) ( win32_audio_client* self );
		uint32_t ( __stdcall *drop ) ( win32_audio_client* self );
		int32_t ( __stdcall *initialize ) ( win32_audio_client* self, int32_t sharing, uint32_t flags, int64_t buffer_time, int64_t period_time, const win32_wave_format* format, const win32_guid* session );
		int32_t ( __stdcall *buffer_size ) ( win32_audio_client* self, uint32_t* frames );
		int32_t ( __stdcall *latency ) ( win32_audio_client* self, int64_t* time );
		int32_t ( __stdcall *padding ) ( win32_audio_client* self, uint32_t* frames );
		int32_t ( __stdcall *supports ) ( win32_audio_client* self, int32_t sharing, const win32_wave_format* format, win32_wave_format** closest );
		int32_t ( __stdcall *mix_format ) ( win32_audio_client* self, win32_wave_format** out );
		int32_t ( __stdcall *period ) ( win32_audio_client* self, int64_t* usual, int64_t* least );
		int32_t ( __stdcall *start ) ( win32_audio_client* self );
		int32_t ( __stdcall *stop ) ( win32_audio_client* self );
		int32_t ( __stdcall *reset ) ( win32_audio_client* self );
		int32_t ( __stdcall *set_event ) ( win32_audio_client* self, void* event );
		int32_t ( __stdcall *service ) ( win32_audio_client* self, const win32_guid* id, void** out );

	};

	struct win32_audio_client {

		const win32_audio_client_calls* calls;

	};

	struct win32_audio_client_three_calls {

		win32_audio_client_calls first;
		int32_t ( __stdcall *offload_capable ) ( win32_audio_client_three* self, int32_t category, int32_t* capable );
		int32_t ( __stdcall *set_properties ) ( win32_audio_client_three* self, const void* properties );
		int32_t ( __stdcall *buffer_limits ) ( win32_audio_client_three* self, const win32_wave_format* format, int32_t event_driven, int64_t* least, int64_t* most );
		int32_t ( __stdcall *engine_periods ) ( win32_audio_client_three* self, const win32_wave_format* format, uint32_t* usual, uint32_t* step, uint32_t* least, uint32_t* most );
		int32_t ( __stdcall *engine_period_now ) ( win32_audio_client_three* self, win32_wave_format** format, uint32_t* frames );
		int32_t ( __stdcall *initialize_shared ) ( win32_audio_client_three* self, uint32_t flags, uint32_t period_frames, const win32_wave_format* format, const win32_guid* session );

	};

	struct win32_audio_client_three {

		const win32_audio_client_three_calls* calls;

	};

	struct win32_render_client_calls {

		int32_t ( __stdcall *query ) ( win32_render_client* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall *keep ) ( win32_render_client* self );
		uint32_t ( __stdcall *drop ) ( win32_render_client* self );
		int32_t ( __stdcall *take ) ( win32_render_client* self, uint32_t frames, uint8_t** data );
		int32_t ( __stdcall *give ) ( win32_render_client* self, uint32_t frames, uint32_t flags );

	};

	struct win32_render_client {

		const win32_render_client_calls* calls;

	};

	struct win32_capture_client_calls {

		int32_t ( __stdcall *query ) ( win32_capture_client* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall *keep ) ( win32_capture_client* self );
		uint32_t ( __stdcall *drop ) ( win32_capture_client* self );
		int32_t ( __stdcall *take ) ( win32_capture_client* self, uint8_t** data, uint32_t* frames, uint32_t* flags, uint64_t* device_position, uint64_t* clock_position );
		int32_t ( __stdcall *give ) ( win32_capture_client* self, uint32_t frames );
		int32_t ( __stdcall *next_size ) ( win32_capture_client* self, uint32_t* frames );

	};

	struct win32_capture_client {

		const win32_capture_client_calls* calls;

	};

	struct win32_audio_clock_calls {

		int32_t ( __stdcall *query ) ( win32_audio_clock* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall *keep ) ( win32_audio_clock* self );
		uint32_t ( __stdcall *drop ) ( win32_audio_clock* self );
		int32_t ( __stdcall *rate ) ( win32_audio_clock* self, uint64_t* out );
		int32_t ( __stdcall *position ) ( win32_audio_clock* self, uint64_t* position, uint64_t* clock_position );
		int32_t ( __stdcall *traits ) ( win32_audio_clock* self, uint32_t* out );

	};

	struct win32_audio_clock {

		const win32_audio_clock_calls* calls;

	};

	struct win32_notification_calls {

		int32_t ( __stdcall *query ) ( win32_notification_client* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall *keep ) ( win32_notification_client* self );
		uint32_t ( __stdcall *drop ) ( win32_notification_client* self );
		int32_t ( __stdcall *state_changed ) ( win32_notification_client* self, const wchar_t* id, uint32_t state );
		int32_t ( __stdcall *added ) ( win32_notification_client* self, const wchar_t* id );
		int32_t ( __stdcall *removed ) ( win32_notification_client* self, const wchar_t* id );
		int32_t ( __stdcall *preferred_changed ) ( win32_notification_client* self, int32_t flow, int32_t role, const wchar_t* id );
		int32_t ( __stdcall *property_changed ) ( win32_notification_client* self, const wchar_t* id, const win32_property_key key );

	};

	struct win32_notification_client {

		const win32_notification_calls* calls = nullptr;
		sound_stream* owner = nullptr;

	};

	typedef void* ( __stdcall *win32_task_begin ) ( const wchar_t* task, uint32_t* index );

	typedef int32_t ( __stdcall *win32_task_end ) ( void* task );

	inline constexpr win32_guid win32_class_device_enumerator = { 0xBCDE0395u, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } };
	inline constexpr win32_guid win32_id_unknown = { 0x00000000u, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
	inline constexpr win32_guid win32_id_device_enumerator = { 0xA95664D2u, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } };
	inline constexpr win32_guid win32_id_notification_client = { 0x7991EEC9u, 0x7E89, 0x4D85, { 0x83, 0x90, 0x6C, 0x70, 0x3C, 0xEC, 0x60, 0xC0 } };
	inline constexpr win32_guid win32_id_audio_client = { 0x1CB9AD4Cu, 0xDBFA, 0x4C32, { 0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2 } };
	inline constexpr win32_guid win32_id_audio_client_three = { 0x7ED4EE07u, 0x8E67, 0x4CD4, { 0x8C, 0x1A, 0x2B, 0x7A, 0x59, 0x87, 0xAD, 0x42 } };
	inline constexpr win32_guid win32_id_render_client = { 0xF294ACFCu, 0x3146, 0x4483, { 0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2 } };
	inline constexpr win32_guid win32_id_capture_client = { 0xC8ADBD64u, 0xE71E, 0x48A0, { 0xA4, 0xDE, 0x18, 0x5C, 0x39, 0x5C, 0xD3, 0x17 } };
	inline constexpr win32_guid win32_id_audio_clock = { 0xCD63314Fu, 0x3FBA, 0x4A1B, { 0x81, 0x2C, 0xEF, 0x96, 0x35, 0x87, 0x28, 0xE7 } };
	inline constexpr win32_guid win32_sound_kind_pcm = { 0x00000001u, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71 } };
	inline constexpr win32_guid win32_sound_kind_float = { 0x00000003u, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71 } };
	inline constexpr win32_property_key win32_key_device_name = { { 0xA45C254Eu, 0xDF1C, 0x4EFD, { 0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0 } }, 14 };

	struct sound_host_state {

		stock::atomic < int32_t > stage;
		void* apartment = nullptr;
		void* boost_library = nullptr;
		win32_task_begin boost_begin = nullptr;
		win32_task_end boost_end = nullptr;

	};

	struct sound_stream {

		sound_flow flow = sound_flow::OUTPUT;
		sound_fill fill = nullptr;
		sound_take take = nullptr;
		void* given = nullptr;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		int32_t period_frames = 0;
		int32_t buffer_frames = 0;
		int32_t queue_frames = 0;
		int64_t system_latency = 0;
		bool follows_preferred = false;
		bool watching = false;
		win32_device_enumerator* enumerator = nullptr;
		win32_device* device = nullptr;
		win32_audio_client* client = nullptr;
		win32_render_client* render = nullptr;
		win32_capture_client* capture = nullptr;
		win32_audio_clock* clock = nullptr;
		uint64_t clock_rate = 0;
		wchar_t* device_id = nullptr;
		float* quiet = nullptr;
		void* wake = nullptr;
		void* thread = nullptr;
		win32_notification_client watch;
		stock::atomic < int32_t > leaving;
		stock::atomic < int32_t > wanted;
		stock::atomic < int32_t > state;
		stock::atomic < uint32_t > notices;
		stock::atomic < int64_t > frames_done;
		stock::atomic < int64_t > calls_done;
		stock::atomic < int64_t > latency_sum;
		stock::atomic < int64_t > latency_count;
		stock::atomic < int64_t > latency_most;

	};

	extern sound_host_state sound_host_now;

	extern const win32_notification_calls sound_watch_calls;

	bool sound_host_begin ( );

	bool sound_same_guid ( const win32_guid& a, const win32_guid& b );

	bool sound_same_wide ( const wchar_t* a, const wchar_t* b );

	bool sound_format_is_float ( const win32_wave_format* format );

	sound_stream* sound_open ( sound_flow flow, const char* device, int32_t period_frames, sound_fill fill, sound_take take, void* given );

	bool sound_open_client ( sound_stream& stream, int32_t period_frames );

	void sound_note ( sound_stream& stream, uint32_t bits );

	void sound_note_failure ( sound_stream& stream, int32_t result );

	void sound_render_once ( sound_stream& stream );

	void sound_capture_once ( sound_stream& stream );

	void sound_apply_wanted ( sound_stream& stream, bool& running );

	uint32_t __stdcall sound_thread ( void* given );

	int32_t __stdcall sound_watch_query ( win32_notification_client* self, const win32_guid* id, void** out );

	uint32_t __stdcall sound_watch_keep ( win32_notification_client* self );

	uint32_t __stdcall sound_watch_drop ( win32_notification_client* self );

	int32_t __stdcall sound_watch_state_changed ( win32_notification_client* self, const wchar_t* id, uint32_t state );

	int32_t __stdcall sound_watch_added ( win32_notification_client* self, const wchar_t* id );

	int32_t __stdcall sound_watch_removed ( win32_notification_client* self, const wchar_t* id );

	int32_t __stdcall sound_watch_preferred_changed ( win32_notification_client* self, int32_t flow, int32_t role, const wchar_t* id );

	int32_t __stdcall sound_watch_property_changed ( win32_notification_client* self, const wchar_t* id, const win32_property_key key );

}

extern "C" {

	__declspec ( dllimport ) int32_t __stdcall CoIncrementMTAUsage ( void** cookie );

	__declspec ( dllimport ) int32_t __stdcall CoCreateInstance ( const os::win32_guid* kind, void* outer, uint32_t context, const os::win32_guid* id, void** out );

	__declspec ( dllimport ) void __stdcall CoTaskMemFree ( void* block );

	__declspec ( dllimport ) int32_t __stdcall PropVariantClear ( os::win32_variant* value );

	__declspec ( dllimport ) void* __stdcall CreateEventW ( void* security, int32_t manual, int32_t signaled, const wchar_t* name );

	__declspec ( dllimport ) int32_t __stdcall SetEvent ( void* event );

}

#endif