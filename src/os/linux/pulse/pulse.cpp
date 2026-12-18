#include "os/linux/pulse/pulse.h"
#include "os/process/environment/environment.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

#if defined ( __linux__ )

constinit os::pulse_place os::pulse_place_now;

void os::linux_pulse_address ( stock::list < stock::text >& paths ) {

	stock::text value;

	paths.clear ( );

	if ( pulse_place_now.path [ 0 ] ) {

		paths.push ( stock::text ( pulse_place_now.path ) );

		return;

	}

	if ( environment_get ( "PULSE_SERVER", value ) && !value.empty ( ) ) {

		stock::list < stock::text > words;

		linux_words_split ( value, words );

		for ( const stock::text& word : words ) {

			const char* at = word.get ( );

			if ( at [ 0 ] == '{' ) {

				while ( *at && *at != '}' )
					at++;

				if ( *at == '}' )
					at++;

			}

			if ( stock::starts ( at, "unix:" ) )
				at += 5;

			if ( at [ 0 ] == '/' )
				paths.push ( stock::text ( at ) );

		}

		return;

	}

	if ( environment_get ( "XDG_RUNTIME_DIR", value ) && !value.empty ( ) )
		paths.push ( stock::writer ( ).add ( value ).add ( "/pulse/native" ).take ( ) );

	paths.push ( stock::writer ( ).add ( "/run/user/" ).natural ( static_cast < uint64_t > ( linux_call ( LINUX_CALL_GETUID ) ) ).add ( "/pulse/native" ).take ( ) );
	paths.push ( stock::text ( LINUX_PULSE_SYSTEM ) );

}

void os::linux_pulse_cookie ( uint8_t* cookie ) {

	stock::list < stock::text > places;
	stock::text value;

	stock::bytes_zero ( cookie, PULSE_COOKIE_SIZE );

	if ( environment_get ( "PULSE_COOKIE", value ) && !value.empty ( ) )
		places.push ( value );

	if ( environment_get ( "XDG_CONFIG_HOME", value ) && !value.empty ( ) )
		places.push ( stock::writer ( ).add ( value ).add ( "/pulse/cookie" ).take ( ) );

	if ( environment_get ( "HOME", value ) && !value.empty ( ) ) {

		places.push ( stock::writer ( ).add ( value ).add ( "/.config/pulse/cookie" ).take ( ) );
		places.push ( stock::writer ( ).add ( value ).add ( "/.pulse-cookie" ).take ( ) );

	}

	for ( const stock::text& place : places ) {

		stock::list < uint8_t > bytes;
		int64_t size = 0;

		if ( file_size ( place, size ) != file_error::NONE || size < PULSE_COOKIE_SIZE || size > LINUX_PULSE_COOKIE_MOST )
			continue;

		if ( file_load ( place, bytes ) == file_error::NONE && bytes.count ( ) >= PULSE_COOKIE_SIZE ) {

			stock::bytes_copy ( cookie, bytes.data ( ), PULSE_COOKIE_SIZE );

			return;

		}

	}

}

bool os::linux_pulse_connect ( pulse_link& link ) {

	stock::list < stock::text > paths;

	linux_pulse_disconnect ( link );
	linux_pulse_address ( paths );

	for ( const stock::text& path : paths ) {

		if ( path.size ( ) >= LINUX_LOCAL_PATH_ROOM - 1 )
			continue;

		int64_t socket = linux_call ( LINUX_CALL_SOCKET, LINUX_AF_UNIX, LINUX_SOCK_STREAM | LINUX_SOCK_CLOEXEC, 0 );

		if ( linux_failed ( socket ) )
			return false;

		linux_local_address address;

		stock::bytes_copy ( address.path, path.get ( ), path.size ( ) );

		if ( !linux_failed ( linux_call ( LINUX_CALL_CONNECT, socket, &address, static_cast < int64_t > ( sizeof ( uint16_t ) ) + path.size ( ) + 1 ) ) ) {

			link.socket = static_cast < int32_t > ( socket );

			break;

		}

		linux_call ( LINUX_CALL_CLOSE, socket );

	}

	if ( link.socket < 0 )
		return false;

	uint8_t cookie [ PULSE_COOKIE_SIZE ] = { };
	stock::list < uint8_t > command;
	pulse_packet reply;
	uint32_t tag = linux_pulse_tag ( link );

	if ( !pulse_place_now.path [ 0 ] )
		linux_pulse_cookie ( cookie );

	pulse_auth ( command, tag, cookie );

	if ( !linux_pulse_ask ( link, command, tag, reply ) ) {

		linux_pulse_disconnect ( link );

		return false;

	}

	pulse_reader from = pulse_reader_of ( reply.body );
	uint32_t kind = 0;
	uint32_t version = 0;

	if ( !pulse_head ( from, kind, tag ) || !pulse_get_u32 ( from, version ) || ( version & PULSE_VERSION_MASK ) < 13 ) {

		linux_pulse_disconnect ( link );

		return false;

	}

	link.version = stock::min ( version & PULSE_VERSION_MASK, static_cast < uint32_t > ( PULSE_VERSION ) );
	command.clear ( );
	tag = linux_pulse_tag ( link );
	pulse_client_name ( command, tag, "Lathe" );

	if ( !linux_pulse_ask ( link, command, tag, reply ) ) {

		linux_pulse_disconnect ( link );

		return false;

	}

	return true;

}

void os::linux_pulse_disconnect ( pulse_link& link ) {

	if ( link.socket >= 0 )
		linux_call ( LINUX_CALL_CLOSE, link.socket );

	link.socket = -1;
	link.version = 0;
	link.broken = false;
	link.in.clear ( );
	link.in_at = 0;
	link.held.clear ( );

}

bool os::linux_pulse_send ( pulse_link& link, const void* data, int64_t size ) {

	const uint8_t* at = static_cast < const uint8_t* > ( data );

	if ( link.socket < 0 || link.broken )
		return false;

	while ( size > 0 ) {

		int64_t put = linux_call ( LINUX_CALL_SENDTO, link.socket, at, size, LINUX_MESSAGE_NO_SIGNAL, nullptr, 0 );

		if ( put == -LINUX_EINTR )
			continue;

		if ( put <= 0 ) {

			link.broken = true;

			return false;

		}

		at += put;
		size -= put;

	}

	return true;

}

int32_t os::linux_pulse_fill ( pulse_link& link, int64_t nanoseconds ) {

	if ( link.socket < 0 || link.broken )
		return -1;

	linux_poll wait;
	linux_time span = linux_span ( stock::max ( nanoseconds, static_cast < int64_t > ( 0 ) ) );

	wait.file = link.socket;
	wait.wanted = LINUX_POLL_IN;

	if ( linux_call ( LINUX_CALL_PPOLL, &wait, 1, &span, nullptr, 8 ) <= 0 )
		return 0;

	if ( link.in_at > 0 && link.in_at >= link.in.count ( ) ) {

		link.in.clear ( );
		link.in_at = 0;

	} else if ( link.in_at > LINUX_PULSE_KEEP_ROOM ) {

		int32_t left = link.in.count ( ) - link.in_at;

		stock::bytes_move ( link.in.data ( ), link.in.data ( ) + link.in_at, left );
		link.in.cut ( left );
		link.in_at = 0;

	}

	int32_t had = link.in.count ( );

	link.in.resize ( had + LINUX_PULSE_READ_ROOM );

	int64_t got = linux_call ( LINUX_CALL_RECVFROM, link.socket, link.in.data ( ) + had, LINUX_PULSE_READ_ROOM, LINUX_MESSAGE_DONT_WAIT, nullptr, nullptr );

	if ( got == -LINUX_EAGAIN || got == -LINUX_EINTR ) {

		link.in.cut ( had );

		return 0;

	}

	if ( got <= 0 ) {

		link.in.cut ( had );
		link.broken = true;

		return -1;

	}

	link.in.cut ( had + static_cast < int32_t > ( got ) );

	return 1;

}

bool os::linux_pulse_take ( pulse_link& link, pulse_packet& packet ) {

	int32_t left = link.in.count ( ) - link.in_at;
	pulse_descriptor head;

	if ( left < PULSE_DESCRIPTOR_SIZE )
		return false;

	if ( !pulse_read_descriptor ( link.in.data ( ) + link.in_at, left, head ) ) {

		link.broken = true;

		return false;

	}

	if ( static_cast < int64_t > ( left ) < PULSE_DESCRIPTOR_SIZE + static_cast < int64_t > ( head.length ) )
		return false;

	packet.head = head;
	packet.body.clear ( );
	packet.body.add ( link.in.data ( ) + link.in_at + PULSE_DESCRIPTOR_SIZE, static_cast < int32_t > ( head.length ) );
	link.in_at += PULSE_DESCRIPTOR_SIZE + static_cast < int32_t > ( head.length );

	if ( link.in_at >= link.in.count ( ) ) {

		link.in.clear ( );
		link.in_at = 0;

	}

	return true;

}

int32_t os::linux_pulse_receive ( pulse_link& link, pulse_packet& packet, int64_t nanoseconds ) {

	int64_t until = clock_now ( ) + nanoseconds;

	for ( ;; ) {

		if ( linux_pulse_take ( link, packet ) )
			return 1;

		if ( link.broken )
			return -1;

		int64_t left = until - clock_now ( );

		if ( left <= 0 )
			return 0;

		if ( linux_pulse_fill ( link, left ) < 0 )
			return -1;

	}

}

bool os::linux_pulse_ask ( pulse_link& link, const stock::list < uint8_t >& command, uint32_t tag, pulse_packet& reply ) {

	if ( !linux_pulse_send ( link, command.data ( ), command.count ( ) ) )
		return false;

	int64_t until = clock_now ( ) + LINUX_PULSE_WAIT;

	for ( ;; ) {

		int64_t left = until - clock_now ( );

		reply = pulse_packet ( );

		if ( left <= 0 || linux_pulse_receive ( link, reply, left ) <= 0 )
			return false;

		if ( reply.head.channel == PULSE_COMMAND_CHANNEL ) {

			pulse_reader from = pulse_reader_of ( reply.body );
			uint32_t kind = 0;
			uint32_t got = 0;

			if ( pulse_head ( from, kind, got ) && got == tag && ( kind == PULSE_REPLY || kind == PULSE_ERROR ) )
				return kind == PULSE_REPLY;

		}

		link.held.push ( stock::move ( reply ) );

	}

}

uint32_t os::linux_pulse_tag ( pulse_link& link ) {

	uint32_t tag = link.next_tag++;

	if ( link.next_tag == PULSE_INVALID )
		link.next_tag = 1;

	return tag;

}

bool os::linux_pulse_list ( pulse_link& link, bool sinks, stock::list < pulse_device_info >& out ) {

	stock::list < uint8_t > command;
	pulse_packet reply;
	uint32_t tag = linux_pulse_tag ( link );
	uint32_t kind = 0;

	out.clear ( );
	pulse_plain ( command, sinks ? PULSE_GET_SINK_INFO_LIST : PULSE_GET_SOURCE_INFO_LIST, tag );

	if ( !linux_pulse_ask ( link, command, tag, reply ) )
		return false;

	pulse_reader from = pulse_reader_of ( reply.body );

	pulse_head ( from, kind, tag );

	while ( !from.bad && from.at < from.size ) {

		pulse_device_info info;

		if ( pulse_read_device ( from, link.version, sinks, info ) )
			out.push ( stock::move ( info ) );

	}

	return !from.bad;

}

bool os::linux_pulse_server ( pulse_link& link, pulse_server_info& out ) {

	stock::list < uint8_t > command;
	pulse_packet reply;
	uint32_t tag = linux_pulse_tag ( link );
	uint32_t kind = 0;

	pulse_plain ( command, PULSE_GET_SERVER_INFO, tag );

	if ( !linux_pulse_ask ( link, command, tag, reply ) )
		return false;

	pulse_reader from = pulse_reader_of ( reply.body );

	return pulse_head ( from, kind, tag ) && pulse_read_server_info ( from, link.version, out );

}

int32_t os::linux_pulse_devices ( sound_flow flow, stock::list < sound_device_facts >& found ) {

	pulse_link link;
	pulse_server_info server;
	stock::list < pulse_device_info > devices;
	bool output = flow == sound_flow::OUTPUT;

	found.clear ( );

	if ( !linux_pulse_connect ( link ) )
		return SOUND_NO_SERVER;

	bool fine = linux_pulse_server ( link, server ) && linux_pulse_list ( link, output, devices );

	linux_pulse_disconnect ( link );

	if ( !fine )
		return SOUND_REFUSED;

	const stock::text& preferred = output ? server.default_sink : server.default_source;

	for ( const pulse_device_info& each : devices ) {

		sound_device_facts facts;

		facts.id = each.name;
		facts.name = each.description.empty ( ) ? each.name : each.description;
		facts.flow = flow;
		facts.preferred = !preferred.empty ( ) && each.name == preferred;
		facts.loopback = !output && each.monitor_of != PULSE_INVALID;
		facts.channels = each.spec.channels;
		facts.sample_rate = static_cast < int32_t > ( each.spec.rate );
		found.push ( stock::move ( facts ) );

	}

	return SOUND_OPENED;

}

int32_t os::linux_pulse_open ( sound_stream& stream, const char* device, int32_t period_frames ) {

	pulse_link& link = stream.link;
	bool output = stream.flow == sound_flow::OUTPUT;
	bool named = device && device [ 0 ];
	pulse_server_info server;
	stock::list < pulse_device_info > devices;

	if ( !linux_pulse_connect ( link ) )
		return SOUND_NO_SERVER;

	if ( !linux_pulse_server ( link, server ) || !linux_pulse_list ( link, output, devices ) )
		return SOUND_REFUSED;

	stream.preferred_name = output ? server.default_sink : server.default_source;

	stock::text wanted = named ? stock::text ( device ) : stream.preferred_name;
	const pulse_device_info* chosen = nullptr;

	for ( const pulse_device_info& each : devices )
		if ( each.name == wanted )
			chosen = &each;

	if ( !chosen && ( named || devices.empty ( ) ) )
		return SOUND_REFUSED;

	if ( !chosen )
		chosen = &devices [ 0 ];

	pulse_stream_wish wish;
	int32_t channels = stock::clamp ( static_cast < int32_t > ( chosen->spec.channels ), 1, SOUND_CHANNELS_MOST );
	int32_t rate = chosen->spec.rate > 0 ? static_cast < int32_t > ( chosen->spec.rate ) : server.spec.rate > 0 ? static_cast < int32_t > ( server.spec.rate ) : ALSA_USUAL_RATE;
	int32_t frame = channels * 4;
	int32_t period = stock::max ( period_frames > 0 ? period_frames : rate / SOUND_USUAL_PERIOD_DIVISOR, 1 );

	wish.output = output;
	wish.spec.format = PULSE_FORMAT_FLOAT32LE;
	wish.spec.channels = static_cast < uint8_t > ( channels );
	wish.spec.rate = static_cast < uint32_t > ( rate );
	wish.map = chosen->map.channels == channels ? chosen->map : pulse_usual_map ( channels );
	wish.name = stock::text ( output ? "Lathe output" : "Lathe input" );

	if ( named )
		wish.device = chosen->name;

	if ( output ) {

		wish.least = static_cast < uint32_t > ( period * frame );
		wish.target = static_cast < uint32_t > ( ( period_frames > 0 ? period : period * SOUND_USUAL_PERIODS ) * frame );

	} else {

		wish.fragment = static_cast < uint32_t > ( period * frame );

	}

	stock::list < uint8_t > command;
	pulse_packet reply;
	pulse_stream_reply made;
	uint32_t tag = linux_pulse_tag ( link );
	uint32_t kind = 0;

	pulse_create_stream ( command, tag, link.version, wish );

	if ( !linux_pulse_ask ( link, command, tag, reply ) )
		return SOUND_REFUSED;

	pulse_reader from = pulse_reader_of ( reply.body );

	if ( !pulse_head ( from, kind, tag ) || !pulse_read_stream_reply ( from, link.version, output, made ) )
		return SOUND_REFUSED;

	if ( made.spec.format != PULSE_FORMAT_FLOAT32LE || made.spec.channels == 0 || made.spec.channels > SOUND_CHANNELS_MOST || made.spec.rate == 0 )
		return SOUND_REFUSED;

	stream.channel = made.channel;
	stream.device_index = made.device_index;
	stream.device_name = made.device;
	stream.channels = made.spec.channels;
	stream.sample_rate = static_cast < int32_t > ( made.spec.rate );
	stream.frame_bytes = pulse_frame_bytes ( made.spec );
	stream.credit = output ? made.missing : 0;
	stream.system_latency = static_cast < int64_t > ( made.device_latency ) * 1000;
	stream.follows_preferred = !named;
	stream.period_frames = stock::max ( static_cast < int32_t > ( ( output ? made.least : made.fragment ) / static_cast < uint32_t > ( stream.frame_bytes ) ), 1 );
	stream.buffer_frames = output ? stock::max ( static_cast < int32_t > ( made.target / static_cast < uint32_t > ( stream.frame_bytes ) ), stream.period_frames ) : stream.period_frames * SOUND_USUAL_PERIODS;
	stream.queue_frames = period_frames > 0 ? stock::clamp ( period_frames, stream.period_frames, stream.buffer_frames ) : stream.buffer_frames;
	stream.piece_frames = stream.buffer_frames;

	command.clear ( );
	tag = linux_pulse_tag ( link );
	pulse_with_index ( command, PULSE_SUBSCRIBE, tag, ( output ? PULSE_WATCH_SINK : PULSE_WATCH_SOURCE ) | PULSE_WATCH_SERVER );
	linux_pulse_ask ( link, command, tag, reply );

	return linux_sound_buffers ( stream ) && !link.broken ? SOUND_OPENED : SOUND_REFUSED;

}

void os::linux_pulse_handle ( sound_stream& stream, pulse_packet& packet, bool running ) {

	bool output = stream.flow == sound_flow::OUTPUT;

	if ( packet.head.channel != PULSE_COMMAND_CHANNEL ) {

		if ( !output && running && packet.head.channel == stream.channel )
			linux_pulse_deliver ( stream, packet.body.data ( ), packet.body.count ( ) );

		return;

	}

	pulse_reader from = pulse_reader_of ( packet.body );
	uint32_t command = 0;
	uint32_t tag = 0;
	uint32_t channel = PULSE_INVALID;

	if ( !pulse_head ( from, command, tag ) )
		return;

	bool answer = command == PULSE_REPLY || command == PULSE_ERROR;

	if ( answer && tag != 0 && tag == stream.latency_tag ) {

		pulse_latency latency;

		stream.latency_tag = 0;

		if ( command == PULSE_REPLY && pulse_read_latency ( from, stream.link.version, output, latency ) ) {

			int64_t queued = stock::max ( latency.write_index - latency.read_index, static_cast < int64_t > ( 0 ) );
			int64_t usec = static_cast < int64_t > ( output ? latency.device_usec : latency.source_usec );
			int64_t frames = queued / stock::max ( stream.frame_bytes, 1 );

			linux_sound_measured ( stream, usec * 1000 + frames * 1000000000ll / stock::max ( stream.sample_rate, 1 ) );

		}

		return;

	}

	if ( answer && tag != 0 && tag == stream.server_tag ) {

		pulse_server_info server;

		stream.server_tag = 0;

		if ( command == PULSE_REPLY && pulse_read_server_info ( from, stream.link.version, server ) ) {

			const stock::text& now = output ? server.default_sink : server.default_source;

			if ( !( now == stream.preferred_name ) ) {

				stream.preferred_name = now;

				if ( !( now == stream.device_name ) )
					linux_sound_note ( stream, SOUND_NOTICE_PREFERRED_CHANGED );

			}

		}

		return;

	}

	if ( command == PULSE_REQUEST ) {

		uint32_t bytes = 0;

		if ( pulse_get_u32 ( from, channel ) && pulse_get_u32 ( from, bytes ) && channel == stream.channel )
			stream.credit += bytes;

		return;

	}

	if ( command == PULSE_PLAYBACK_STREAM_KILLED || command == PULSE_RECORD_STREAM_KILLED ) {

		if ( pulse_get_u32 ( from, channel ) && channel == stream.channel ) {

			linux_sound_note ( stream, SOUND_NOTICE_REMOVED );
			stream.link.broken = true;

		}

		return;

	}

	if ( command == PULSE_PLAYBACK_STREAM_MOVED || command == PULSE_RECORD_STREAM_MOVED ) {

		uint32_t index = PULSE_INVALID;
		stock::text name;

		if ( pulse_get_u32 ( from, channel ) && channel == stream.channel && pulse_get_u32 ( from, index ) && pulse_get_text ( from, name ) ) {

			stream.device_index = index;
			stream.device_name = name;

		}

		return;

	}

	if ( command != PULSE_SUBSCRIBE_EVENT )
		return;

	uint32_t event = 0;
	uint32_t index = PULSE_INVALID;

	if ( !pulse_get_u32 ( from, event ) || !pulse_get_u32 ( from, index ) )
		return;

	uint32_t facility = event & PULSE_EVENT_FACILITY;

	if ( facility == ( output ? PULSE_EVENT_SINK : PULSE_EVENT_SOURCE ) && ( event & PULSE_EVENT_KIND ) == PULSE_EVENT_REMOVE && index == stream.device_index )
		linux_sound_note ( stream, SOUND_NOTICE_REMOVED );

	if ( facility == PULSE_EVENT_SERVER && stream.server_tag == 0 ) {

		stock::list < uint8_t > ask;
		uint32_t asked = linux_pulse_tag ( stream.link );

		pulse_plain ( ask, PULSE_GET_SERVER_INFO, asked );

		if ( linux_pulse_send ( stream.link, ask.data ( ), ask.count ( ) ) )
			stream.server_tag = asked;

	}

}

void os::linux_pulse_deliver ( sound_stream& stream, const uint8_t* data, int32_t size ) {

	int32_t frame = stream.frame_bytes;

	if ( frame <= 0 || !stream.take )
		return;

	if ( !stream.partial.empty ( ) ) {

		int32_t part = stock::min ( frame - stream.partial.count ( ), size );

		stream.partial.add ( data, part );
		data += part;
		size -= part;

		if ( stream.partial.count ( ) == frame ) {

			stock::bytes_copy ( stream.frames, stream.partial.data ( ), frame );
			stream.take ( stream.given, stream.frames, 1, stream.channels );
			stream.frames_done.add ( 1 );
			stream.calls_done.add ( 1 );
			stream.partial.clear ( );

		}

	}

	while ( size >= frame ) {

		int32_t count = stock::min ( size / frame, stream.piece_frames );

		stock::bytes_copy ( stream.frames, data, static_cast < int64_t > ( count ) * frame );
		stream.take ( stream.given, stream.frames, count, stream.channels );
		stream.frames_done.add ( count );
		stream.calls_done.add ( 1 );
		data += count * frame;
		size -= count * frame;

	}

	if ( size > 0 )
		stream.partial.add ( data, size );

}

void os::linux_pulse_write ( sound_stream& stream ) {

	int64_t frame = stream.frame_bytes;
	int64_t spare = static_cast < int64_t > ( stream.buffer_frames - stream.queue_frames ) * frame;

	while ( frame > 0 && stream.credit - spare >= frame && !stream.link.broken ) {

		int32_t count = static_cast < int32_t > ( stock::min ( ( stream.credit - spare ) / frame, static_cast < int64_t > ( stream.piece_frames ) ) );
		uint32_t size = static_cast < uint32_t > ( count * frame );
		uint8_t* head = stream.converted;

		stream.fill ( stream.given, reinterpret_cast < float* > ( head + PULSE_DESCRIPTOR_SIZE ), count, stream.channels );
		stock::write_be32 ( head, size );
		stock::write_be32 ( head + 4, stream.channel );
		stock::write_be32 ( head + 8, 0 );
		stock::write_be32 ( head + 12, 0 );
		stock::write_be32 ( head + 16, 0 );

		if ( !linux_pulse_send ( stream.link, head, PULSE_DESCRIPTOR_SIZE + static_cast < int64_t > ( size ) ) )
			return;

		stream.credit -= size;
		stream.frames_done.add ( count );
		stream.calls_done.add ( 1 );

	}

}

bool os::linux_pulse_cork ( sound_stream& stream, bool cork ) {

	stock::list < uint8_t > command;
	pulse_packet reply;
	uint32_t tag = linux_pulse_tag ( stream.link );

	pulse_cork ( command, stream.flow == sound_flow::OUTPUT ? PULSE_CORK_PLAYBACK_STREAM : PULSE_CORK_RECORD_STREAM, tag, stream.channel, cork );

	return linux_pulse_ask ( stream.link, command, tag, reply );

}

void os::linux_pulse_apply_wanted ( sound_stream& stream, bool& running ) {

	bool wanted = stream.wanted.load ( ) != 0;

	if ( wanted == running )
		return;

	if ( !wanted ) {

		linux_pulse_cork ( stream, true );
		running = false;
		stream.partial.clear ( );
		stream.state.store ( SOUND_STREAM_STOPPED );

		return;

	}

	if ( stream.flow == sound_flow::OUTPUT )
		linux_pulse_write ( stream );

	running = !stream.link.broken && linux_pulse_cork ( stream, false );

	if ( !running )
		stream.wanted.store ( 0 );

	stream.state.store ( running ? SOUND_STREAM_RUNNING : SOUND_STREAM_FAILED );

}

void os::linux_pulse_ask_latency ( sound_stream& stream, int64_t now ) {

	if ( now - stream.latency_asked < ( stream.latency_tag != 0 ? LINUX_PULSE_WAIT : SOUND_LATENCY_EVERY ) )
		return;

	stock::list < uint8_t > command;
	uint32_t tag = linux_pulse_tag ( stream.link );

	pulse_latency_ask ( command, stream.flow == sound_flow::OUTPUT ? PULSE_GET_PLAYBACK_LATENCY : PULSE_GET_RECORD_LATENCY, tag, stream.channel, calendar_now ( ) / 1000 );
	stream.latency_asked = now;

	if ( linux_pulse_send ( stream.link, command.data ( ), command.count ( ) ) )
		stream.latency_tag = tag;

}

void os::linux_pulse_run ( sound_stream& stream ) {

	bool running = false;
	bool told = false;
	bool output = stream.flow == sound_flow::OUTPUT;

	while ( stream.leaving.load ( ) == 0 ) {

		while ( !stream.link.held.empty ( ) ) {

			pulse_packet packet = stock::move ( stream.link.held [ 0 ] );

			stream.link.held.remove ( 0 );
			linux_pulse_handle ( stream, packet, running );

		}

		if ( stream.link.broken ) {

			if ( !told )
				linux_sound_note ( stream, SOUND_NOTICE_REMOVED );

			told = true;

			if ( running || stream.state.load ( ) == SOUND_STREAM_PENDING ) {

				running = false;
				stream.state.store ( stream.wanted.load ( ) != 0 ? SOUND_STREAM_FAILED : SOUND_STREAM_STOPPED );
				stream.wanted.store ( 0 );

			}

			linux_sound_wait ( -1, 0, stream.wake, LINUX_SOUND_IDLE );
			linux_sound_drain ( stream );

			continue;

		}

		linux_pulse_apply_wanted ( stream, running );

		if ( running && output )
			linux_pulse_write ( stream );

		if ( running )
			linux_pulse_ask_latency ( stream, clock_now ( ) );

		if ( !stream.link.held.empty ( ) )
			continue;

		int32_t ready = linux_sound_wait ( stream.link.socket, LINUX_POLL_IN, stream.wake, running ? SOUND_LATENCY_EVERY : LINUX_SOUND_IDLE );

		if ( ( ready & LINUX_SOUND_WOKEN ) != 0 )
			linux_sound_drain ( stream );

		if ( ( ready & LINUX_SOUND_READY ) == 0 || linux_pulse_fill ( stream.link, 0 ) < 0 )
			continue;

		pulse_packet packet;

		while ( linux_pulse_take ( stream.link, packet ) )
			linux_pulse_handle ( stream, packet, running );

	}

	if ( running && !stream.link.broken )
		linux_pulse_cork ( stream, true );

}

void os::linux_pulse_close ( sound_stream& stream ) {

	linux_pulse_disconnect ( stream.link );

}

#endif