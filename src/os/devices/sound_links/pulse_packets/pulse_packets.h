#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define PULSE_VERSION 32
#define PULSE_VERSION_MASK 0xFFFFu
#define PULSE_DESCRIPTOR_SIZE 20
#define PULSE_COMMAND_CHANNEL 0xFFFFFFFFu
#define PULSE_INVALID 0xFFFFFFFFu
#define PULSE_COOKIE_SIZE 256
#define PULSE_CHANNELS_MOST 32
#define PULSE_PACKET_MOST 0x1000000
#define PULSE_VOLUME_NORMAL 0x10000u
#define PULSE_SEEK_MASK 0xFFu

#define PULSE_ERROR 0
#define PULSE_REPLY 2
#define PULSE_CREATE_PLAYBACK_STREAM 3
#define PULSE_DELETE_PLAYBACK_STREAM 4
#define PULSE_CREATE_RECORD_STREAM 5
#define PULSE_DELETE_RECORD_STREAM 6
#define PULSE_AUTH 8
#define PULSE_SET_CLIENT_NAME 9
#define PULSE_GET_PLAYBACK_LATENCY 14
#define PULSE_GET_SERVER_INFO 20
#define PULSE_GET_SINK_INFO_LIST 22
#define PULSE_GET_SOURCE_INFO_LIST 24
#define PULSE_SUBSCRIBE 35
#define PULSE_CORK_PLAYBACK_STREAM 41
#define PULSE_FLUSH_PLAYBACK_STREAM 42
#define PULSE_GET_RECORD_LATENCY 57
#define PULSE_CORK_RECORD_STREAM 58
#define PULSE_REQUEST 61
#define PULSE_OVERFLOW 62
#define PULSE_UNDERFLOW 63
#define PULSE_PLAYBACK_STREAM_KILLED 64
#define PULSE_RECORD_STREAM_KILLED 65
#define PULSE_SUBSCRIBE_EVENT 66
#define PULSE_PLAYBACK_STREAM_SUSPENDED 76
#define PULSE_RECORD_STREAM_SUSPENDED 77
#define PULSE_PLAYBACK_STREAM_MOVED 78
#define PULSE_RECORD_STREAM_MOVED 79
#define PULSE_STARTED 86
#define PULSE_PLAYBACK_BUFFER_CHANGED 94
#define PULSE_RECORD_BUFFER_CHANGED 95

#define PULSE_TAG_TEXT 't'
#define PULSE_TAG_NO_TEXT 'N'
#define PULSE_TAG_U32 'L'
#define PULSE_TAG_U8 'B'
#define PULSE_TAG_U64 'R'
#define PULSE_TAG_S64 'r'
#define PULSE_TAG_SAMPLE_SPEC 'a'
#define PULSE_TAG_ARBITRARY 'x'
#define PULSE_TAG_TRUE '1'
#define PULSE_TAG_FALSE '0'
#define PULSE_TAG_TIME 'T'
#define PULSE_TAG_USEC 'U'
#define PULSE_TAG_CHANNEL_MAP 'm'
#define PULSE_TAG_VOLUMES 'v'
#define PULSE_TAG_PROPERTIES 'P'
#define PULSE_TAG_VOLUME 'V'
#define PULSE_TAG_FORMAT 'f'

#define PULSE_FORMAT_S16LE 3
#define PULSE_FORMAT_FLOAT32LE 5
#define PULSE_FORMAT_S32LE 7
#define PULSE_ENCODING_PCM 1

#define PULSE_POSITION_MONO 0
#define PULSE_POSITION_FRONT_LEFT 1
#define PULSE_POSITION_FRONT_RIGHT 2
#define PULSE_POSITION_FRONT_CENTER 3
#define PULSE_POSITION_REAR_CENTER 4
#define PULSE_POSITION_REAR_LEFT 5
#define PULSE_POSITION_REAR_RIGHT 6
#define PULSE_POSITION_LFE 7
#define PULSE_POSITION_SIDE_LEFT 10
#define PULSE_POSITION_SIDE_RIGHT 11
#define PULSE_POSITION_AUX 12
#define PULSE_POSITION_TOP_FRONT_LEFT 45
#define PULSE_POSITION_TOP_FRONT_RIGHT 46
#define PULSE_POSITION_TOP_REAR_LEFT 48
#define PULSE_POSITION_TOP_REAR_RIGHT 49

#define PULSE_ERROR_ACCESS 1
#define PULSE_ERROR_COMMAND 2
#define PULSE_ERROR_INVALID 3
#define PULSE_ERROR_NO_ENTITY 5
#define PULSE_ERROR_PROTOCOL 7
#define PULSE_ERROR_NOT_SUPPORTED 19

#define PULSE_DEVICE_RUNNING 0
#define PULSE_DEVICE_IDLE 1
#define PULSE_DEVICE_SUSPENDED 2
#define PULSE_VOLUME_STEPS 65537

#define PULSE_WATCH_SINK 0x0001u
#define PULSE_WATCH_SOURCE 0x0002u
#define PULSE_WATCH_SERVER 0x0080u
#define PULSE_EVENT_FACILITY 0x0Fu
#define PULSE_EVENT_SINK 0x00u
#define PULSE_EVENT_SOURCE 0x01u
#define PULSE_EVENT_SERVER 0x07u
#define PULSE_EVENT_KIND 0x30u
#define PULSE_EVENT_REMOVE 0x20u

namespace os {

	struct pulse_sample_spec {

		uint8_t format = PULSE_FORMAT_FLOAT32LE;
		uint8_t channels = 0;
		uint32_t rate = 0;

	};

	struct pulse_channel_map {

		uint8_t channels = 0;
		uint8_t positions [ PULSE_CHANNELS_MOST ] = { };

	};

	struct pulse_reader {

		const uint8_t* data = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		bool bad = false;

	};

	struct pulse_server_info {

		stock::text name;
		stock::text version;
		stock::text default_sink;
		stock::text default_source;
		pulse_sample_spec spec;

	};

	struct pulse_device_info {

		uint32_t index = PULSE_INVALID;
		stock::text name;
		stock::text description;
		pulse_sample_spec spec;
		pulse_channel_map map;
		uint32_t monitor_of = PULSE_INVALID;
		uint64_t latency = 0;
		uint32_t state = 0;

	};

	struct pulse_stream_wish {

		bool output = true;
		pulse_sample_spec spec;
		pulse_channel_map map;
		stock::text device;
		stock::text name;
		uint32_t most = PULSE_INVALID;
		uint32_t target = PULSE_INVALID;
		uint32_t start = PULSE_INVALID;
		uint32_t least = PULSE_INVALID;
		uint32_t fragment = PULSE_INVALID;
		bool corked = true;
		bool adjust_latency = true;

	};

	struct pulse_stream_reply {

		uint32_t channel = PULSE_INVALID;
		uint32_t index = PULSE_INVALID;
		uint32_t missing = 0;
		uint32_t most = 0;
		uint32_t target = 0;
		uint32_t start = 0;
		uint32_t least = 0;
		uint32_t fragment = 0;
		pulse_sample_spec spec;
		pulse_channel_map map;
		uint32_t device_index = PULSE_INVALID;
		stock::text device;
		bool suspended = false;
		uint64_t device_latency = 0;

	};

	struct pulse_latency {

		uint64_t device_usec = 0;
		uint64_t source_usec = 0;
		bool playing = false;
		int64_t write_index = 0;
		int64_t read_index = 0;

	};

	struct pulse_descriptor {

		uint32_t length = 0;
		uint32_t channel = 0;
		uint32_t offset_high = 0;
		uint32_t offset_low = 0;
		uint32_t flags = 0;

	};

	void pulse_put_tag ( stock::list < uint8_t >& out, uint8_t tag );

	void pulse_put_raw32 ( stock::list < uint8_t >& out, uint32_t value );

	void pulse_put_u32 ( stock::list < uint8_t >& out, uint32_t value );

	void pulse_put_u8 ( stock::list < uint8_t >& out, uint8_t value );

	void pulse_put_u64 ( stock::list < uint8_t >& out, uint64_t value );

	void pulse_put_bool ( stock::list < uint8_t >& out, bool value );

	void pulse_put_text ( stock::list < uint8_t >& out, const char* value );

	void pulse_put_arbitrary ( stock::list < uint8_t >& out, const void* data, int32_t size );

	void pulse_put_time ( stock::list < uint8_t >& out, int64_t microseconds );

	void pulse_put_sample_spec ( stock::list < uint8_t >& out, const pulse_sample_spec& spec );

	void pulse_put_channel_map ( stock::list < uint8_t >& out, const pulse_channel_map& map );

	void pulse_put_volumes ( stock::list < uint8_t >& out, int32_t channels, uint32_t volume );

	void pulse_put_properties ( stock::list < uint8_t >& out, const char* const* pairs, int32_t pair_count );

	void pulse_put_s64 ( stock::list < uint8_t >& out, int64_t value );

	void pulse_put_usec ( stock::list < uint8_t >& out, uint64_t value );

	void pulse_put_volume ( stock::list < uint8_t >& out, uint32_t value );

	void pulse_put_format ( stock::list < uint8_t >& out );

	void pulse_put_server_info ( stock::list < uint8_t >& out, uint32_t version, const pulse_server_info& info );

	void pulse_put_device ( stock::list < uint8_t >& out, uint32_t version, bool sink, const pulse_device_info& info );

	void pulse_put_stream_reply ( stock::list < uint8_t >& out, uint32_t version, bool output, const pulse_stream_reply& reply );

	void pulse_put_latency ( stock::list < uint8_t >& out, uint32_t version, bool output, const pulse_latency& latency );

	void pulse_error ( stock::list < uint8_t >& out, uint32_t tag, uint32_t code );

	pulse_channel_map pulse_usual_map ( int32_t channels );

	int32_t pulse_begin ( stock::list < uint8_t >& out, uint32_t command, uint32_t tag );

	void pulse_end ( stock::list < uint8_t >& out, int32_t start );

	void pulse_data_head ( stock::list < uint8_t >& out, uint32_t channel, int32_t size );

	bool pulse_read_descriptor ( const uint8_t* at, int32_t size, pulse_descriptor& out );

	void pulse_auth ( stock::list < uint8_t >& out, uint32_t tag, const uint8_t* cookie );

	void pulse_client_name ( stock::list < uint8_t >& out, uint32_t tag, const char* name );

	void pulse_plain ( stock::list < uint8_t >& out, uint32_t command, uint32_t tag );

	void pulse_with_index ( stock::list < uint8_t >& out, uint32_t command, uint32_t tag, uint32_t index );

	void pulse_cork ( stock::list < uint8_t >& out, uint32_t command, uint32_t tag, uint32_t channel, bool cork );

	void pulse_latency_ask ( stock::list < uint8_t >& out, uint32_t command, uint32_t tag, uint32_t channel, int64_t now );

	void pulse_create_stream ( stock::list < uint8_t >& out, uint32_t tag, uint32_t version, const pulse_stream_wish& wish );

	bool pulse_take_tag ( pulse_reader& from, uint8_t tag );

	bool pulse_get_u32 ( pulse_reader& from, uint32_t& value );

	bool pulse_get_u8 ( pulse_reader& from, uint8_t& value );

	bool pulse_get_u64 ( pulse_reader& from, uint64_t& value );

	bool pulse_get_s64 ( pulse_reader& from, int64_t& value );

	bool pulse_get_usec ( pulse_reader& from, uint64_t& value );

	bool pulse_get_bool ( pulse_reader& from, bool& value );

	bool pulse_get_text ( pulse_reader& from, stock::text& value );

	bool pulse_get_arbitrary ( pulse_reader& from, const uint8_t*& data, uint32_t& size );

	bool pulse_get_time ( pulse_reader& from, int64_t& microseconds );

	bool pulse_get_volume ( pulse_reader& from, uint32_t& value );

	bool pulse_get_sample_spec ( pulse_reader& from, pulse_sample_spec& spec );

	bool pulse_get_channel_map ( pulse_reader& from, pulse_channel_map& map );

	bool pulse_get_volumes ( pulse_reader& from, int32_t& channels );

	bool pulse_get_properties ( pulse_reader& from, int32_t& count );

	bool pulse_get_format ( pulse_reader& from );

	bool pulse_failed ( pulse_reader& from );

	bool pulse_head ( pulse_reader& from, uint32_t& command, uint32_t& tag );

	bool pulse_read_server_info ( pulse_reader& from, uint32_t version, pulse_server_info& out );

	bool pulse_read_device ( pulse_reader& from, uint32_t version, bool sink, pulse_device_info& out );

	bool pulse_read_stream_reply ( pulse_reader& from, uint32_t version, bool output, pulse_stream_reply& out );

	bool pulse_read_stream_wish ( pulse_reader& from, uint32_t version, bool output, pulse_stream_wish& out );

	bool pulse_read_latency ( pulse_reader& from, uint32_t version, bool output, pulse_latency& out );

	pulse_reader pulse_reader_of ( const stock::list < uint8_t >& body );

	int32_t pulse_frame_bytes ( const pulse_sample_spec& spec );

}