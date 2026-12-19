#include "os/linux/pulse_null/pulse_null.h"
#include "os/linux/pulse/pulse.h"
#include "os/linux/sound/sound.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

#if defined ( __linux__ )

constinit os::pulse_null_place os::pulse_null_now;

bool os::pulse_null_start ( const stock::text& folder ) {

	pulse_null_stop ( );

	stock::text path = stock::path_join ( folder, stock::text ( PULSE_NULL_SOCKET ) );

	if ( path.size ( ) >= LINUX_LOCAL_PATH_ROOM - 1 )
		return false;

	pulse_null_server* server = stock::create < pulse_null_server > ( stock::memory_tag::SOUND );

	if ( !server )
		return false;

	linux_local_address address;
	int64_t listener = linux_call ( LINUX_CALL_SOCKET, LINUX_AF_UNIX, LINUX_SOCK_STREAM | LINUX_SOCK_CLOEXEC | LINUX_SOCK_NONBLOCK, 0 );
	int64_t wake = linux_call ( LINUX_CALL_EVENTFD2, 0, LINUX_EVENT_CLOEXEC | LINUX_EVENT_NONBLOCK );

	stock::bytes_copy ( address.path, path.get ( ), path.size ( ) );
	server->path = path;
	server->listener = linux_failed ( listener ) ? -1 : static_cast < int32_t > ( listener );
	server->wake = linux_failed ( wake ) ? -1 : static_cast < int32_t > ( wake );

	bool fine = server->listener >= 0 && server->wake >= 0;

	server->bound = fine && !linux_failed ( linux_call ( LINUX_CALL_BIND, server->listener, &address, static_cast < int64_t > ( sizeof ( uint16_t ) ) + path.size ( ) + 1 ) );
	fine = server->bound && !linux_failed ( linux_call ( LINUX_CALL_LISTEN, server->listener, PULSE_NULL_CLIENTS ) );

	if ( fine ) {

		thread_settings how;

		how.name = "lathe null sound";
		fine = server->worker.start ( pulse_null_thread, server, how );

	}

	if ( !fine ) {

		pulse_null_release ( server );

		return false;

	}

	pulse_null_now.server = server;
	stock::bytes_zero ( pulse_place_now.path, sizeof ( pulse_place_now.path ) );
	stock::bytes_copy ( pulse_place_now.path, path.get ( ), path.size ( ) );

	return true;

}

void os::pulse_null_stop ( ) {

	pulse_null_server* server = pulse_null_now.server;

	pulse_null_now.server = nullptr;
	stock::bytes_zero ( pulse_place_now.path, sizeof ( pulse_place_now.path ) );

	if ( server )
		pulse_null_release ( server );

}

void os::pulse_null_release ( pulse_null_server* server ) {

	if ( server->worker.started ( ) ) {

		uint64_t one = 1;

		server->leaving.store ( 1 );
		linux_call ( LINUX_CALL_WRITE, server->wake, &one, sizeof ( one ) );
		server->worker.join ( );

	}

	for ( pulse_null_client& client : server->clients )
		linux_call ( LINUX_CALL_CLOSE, client.socket );

	if ( server->listener >= 0 )
		linux_call ( LINUX_CALL_CLOSE, server->listener );

	if ( server->bound )
		linux_call ( LINUX_CALL_UNLINKAT, LINUX_AT_HERE, server->path.get ( ), 0 );

	if ( server->wake >= 0 )
		linux_call ( LINUX_CALL_CLOSE, server->wake );

	stock::destroy ( server );

}

void os::pulse_null_thread ( void* given ) {

	pulse_null_server& server = *static_cast < pulse_null_server* > ( given );

	while ( server.leaving.load ( ) == 0 ) {

		linux_poll waits [ PULSE_NULL_CLIENTS + 2 ];
		int32_t watched = stock::min ( server.clients.count ( ), PULSE_NULL_CLIENTS );
		linux_time span = linux_span ( PULSE_NULL_TICK );
		uint64_t drained = 0;

		waits [ 0 ].file = server.listener;
		waits [ 0 ].wanted = LINUX_POLL_IN;
		waits [ 1 ].file = server.wake;
		waits [ 1 ].wanted = LINUX_POLL_IN;

		for ( int32_t i = 0; i < watched; i++ ) {

			waits [ i + 2 ].file = server.clients [ i ].socket;
			waits [ i + 2 ].wanted = LINUX_POLL_IN;

		}

		linux_call ( LINUX_CALL_PPOLL, waits, watched + 2, &span, nullptr, 8 );

		if ( waits [ 1 ].happened != 0 )
			linux_call ( LINUX_CALL_READ, server.wake, &drained, sizeof ( drained ) );

		for ( int32_t i = watched - 1; i >= 0; i-- ) {

			if ( waits [ i + 2 ].happened == 0 || pulse_null_read ( server, server.clients [ i ] ) )
				continue;

			pulse_null_drop ( server, server.clients [ i ].socket );
			linux_call ( LINUX_CALL_CLOSE, server.clients [ i ].socket );
			server.clients.remove ( i );

		}

		if ( waits [ 0 ].happened != 0 )
			pulse_null_accept ( server );

		pulse_null_advance ( server, clock_now ( ) );

	}

}

void os::pulse_null_accept ( pulse_null_server& server ) {

	for ( ;; ) {

		int64_t got = linux_call ( LINUX_CALL_ACCEPT4, server.listener, nullptr, nullptr, LINUX_SOCK_CLOEXEC | LINUX_SOCK_NONBLOCK );

		if ( linux_failed ( got ) )
			return;

		if ( server.clients.count ( ) >= PULSE_NULL_CLIENTS ) {

			linux_call ( LINUX_CALL_CLOSE, got );

			continue;

		}

		pulse_null_client made;

		made.socket = static_cast < int32_t > ( got );
		server.clients.push ( stock::move ( made ) );

	}

}

bool os::pulse_null_read ( pulse_null_server& server, pulse_null_client& client ) {

	uint8_t room [ PULSE_NULL_READ_ROOM ];

	for ( ;; ) {

		int64_t got = linux_call ( LINUX_CALL_READ, client.socket, room, sizeof ( room ) );

		if ( got == -LINUX_EINTR )
			continue;

		if ( got == -LINUX_EAGAIN )
			break;

		if ( got <= 0 )
			return false;

		client.in.add ( room, static_cast < int32_t > ( got ) );

	}

	for ( ;; ) {

		int32_t left = client.in.count ( ) - client.in_at;
		pulse_descriptor head;

		if ( left < PULSE_DESCRIPTOR_SIZE )
			break;

		if ( !pulse_read_descriptor ( client.in.data ( ) + client.in_at, left, head ) )
			return false;

		if ( static_cast < int64_t > ( left ) < PULSE_DESCRIPTOR_SIZE + static_cast < int64_t > ( head.length ) )
			break;

		pulse_null_packet ( server, client.socket, head, client.in.data ( ) + client.in_at + PULSE_DESCRIPTOR_SIZE );
		client.in_at += PULSE_DESCRIPTOR_SIZE + static_cast < int32_t > ( head.length );

	}

	int32_t kept = client.in.count ( ) - client.in_at;

	stock::bytes_move ( client.in.data ( ), client.in.data ( ) + client.in_at, kept );
	client.in.cut ( kept );
	client.in_at = 0;

	return true;

}

void os::pulse_null_packet ( pulse_null_server& server, int32_t socket, const pulse_descriptor& head, const uint8_t* body ) {

	if ( head.channel == PULSE_COMMAND_CHANNEL ) {

		pulse_null_command ( server, socket, body, static_cast < int32_t > ( head.length ) );

		return;

	}

	pulse_null_stream* stream = pulse_null_find ( server, socket, head.channel );
	int32_t frame = stream ? pulse_frame_bytes ( stream->spec ) : 0;

	if ( !stream || !stream->output || frame <= 0 )
		return;

	int64_t loud = 0;

	for ( uint32_t at = 0; at + 4 <= head.length; at += 4 ) {

		float value = 0.0f;

		stock::bytes_copy ( &value, body + at, 4 );
		loud += value != 0.0f ? 1 : 0;

	}

	stream->written += head.length;
	server.loud.add ( loud );
	server.heard.add ( head.length / static_cast < uint32_t > ( frame ) );

}

void os::pulse_null_command ( pulse_null_server& server, int32_t socket, const uint8_t* body, int32_t size ) {

	pulse_reader from;
	stock::list < uint8_t > out;
	uint32_t command = 0;
	uint32_t tag = 0;
	uint32_t channel = 0;
	uint32_t error = PULSE_ERROR_INVALID;

	from.data = body;
	from.size = size;

	if ( !pulse_head ( from, command, tag ) )
		return;

	int32_t start = pulse_begin ( out, PULSE_REPLY, tag );
	bool fine = true;
	bool output = command == PULSE_CREATE_PLAYBACK_STREAM || command == PULSE_CORK_PLAYBACK_STREAM || command == PULSE_GET_PLAYBACK_LATENCY || command == PULSE_DELETE_PLAYBACK_STREAM || command == PULSE_GET_SINK_INFO_LIST;

	if ( command == PULSE_AUTH ) {

		uint32_t version = 0;
		uint32_t length = 0;
		const uint8_t* cookie = nullptr;

		fine = pulse_get_u32 ( from, version ) && pulse_get_arbitrary ( from, cookie, length ) && length == PULSE_COOKIE_SIZE;
		pulse_put_u32 ( out, PULSE_VERSION );

	} else if ( command == PULSE_SET_CLIENT_NAME ) {

		int32_t count = 0;

		fine = pulse_get_properties ( from, count );
		pulse_put_u32 ( out, 0 );

	} else if ( command == PULSE_GET_SERVER_INFO ) {

		pulse_server_info info;

		info.name = stock::text ( "Lathe null sound" );
		info.version = stock::text ( "1" );
		info.default_sink = stock::text ( PULSE_NULL_SINK );
		info.default_source = stock::text ( PULSE_NULL_SOURCE );
		info.spec.channels = PULSE_NULL_CHANNELS;
		info.spec.rate = PULSE_NULL_RATE;
		pulse_put_server_info ( out, PULSE_VERSION, info );

	} else if ( command == PULSE_GET_SINK_INFO_LIST || command == PULSE_GET_SOURCE_INFO_LIST ) {

		pulse_put_device ( out, PULSE_VERSION, output, pulse_null_device ( output ) );

	} else if ( command == PULSE_SUBSCRIBE ) {

		fine = pulse_get_u32 ( from, channel );

	} else if ( command == PULSE_CREATE_PLAYBACK_STREAM || command == PULSE_CREATE_RECORD_STREAM ) {

		pulse_stream_wish wish;

		fine = pulse_read_stream_wish ( from, PULSE_VERSION, output, wish ) && wish.spec.format == PULSE_FORMAT_FLOAT32LE && wish.spec.channels >= 1 && wish.spec.channels <= PULSE_CHANNELS_MOST && wish.spec.rate > 0 && wish.map.channels == wish.spec.channels;
		fine = fine && ( wish.device.empty ( ) || wish.device == ( output ? PULSE_NULL_SINK : PULSE_NULL_SOURCE ) );

		if ( fine ) {

			pulse_null_stream made;
			pulse_stream_reply reply;
			int64_t frame = pulse_frame_bytes ( wish.spec );
			int64_t usual = wish.spec.rate / 100 * frame;
			int64_t shortest = stock::max ( static_cast < int64_t > ( wish.spec.rate / 1000 ), static_cast < int64_t > ( 1 ) ) * frame;

			made.socket = socket;
			made.channel = server.next_channel++;
			made.output = output;
			made.corked = wish.corked;
			made.spec = wish.spec;
			made.least = wish.least == PULSE_INVALID ? usual : stock::max ( static_cast < int64_t > ( wish.least ) / frame * frame, shortest );
			made.target = wish.target == PULSE_INVALID ? made.least * 4 : stock::max ( static_cast < int64_t > ( wish.target ) / frame * frame, made.least + frame );
			made.fragment = wish.fragment == PULSE_INVALID ? usual : stock::max ( static_cast < int64_t > ( wish.fragment ) / frame * frame, frame );
			made.requested = output ? made.target : 0;
			made.since = clock_now ( );
			reply.channel = made.channel;
			reply.index = made.channel;
			reply.missing = output ? static_cast < uint32_t > ( made.target ) : 0;
			reply.most = static_cast < uint32_t > ( made.target * 8 );
			reply.target = static_cast < uint32_t > ( made.target );
			reply.start = static_cast < uint32_t > ( made.target );
			reply.least = static_cast < uint32_t > ( made.least );
			reply.fragment = static_cast < uint32_t > ( made.fragment );
			reply.spec = wish.spec;
			reply.map = wish.map;
			reply.device_index = 0;
			reply.device = stock::text ( output ? PULSE_NULL_SINK : PULSE_NULL_SOURCE );
			reply.device_latency = PULSE_NULL_LATENCY;
			pulse_put_stream_reply ( out, PULSE_VERSION, output, reply );
			server.streams.push ( made );

		} else {

			error = PULSE_ERROR_NO_ENTITY;

		}

	} else if ( command == PULSE_CORK_PLAYBACK_STREAM || command == PULSE_CORK_RECORD_STREAM ) {

		bool corked = false;

		fine = pulse_get_u32 ( from, channel ) && pulse_get_bool ( from, corked );

		pulse_null_stream* stream = fine ? pulse_null_find ( server, socket, channel ) : nullptr;

		fine = stream != nullptr;

		if ( fine ) {

			stream->corked = corked;
			stream->since = clock_now ( );

		}

	} else if ( command == PULSE_GET_PLAYBACK_LATENCY || command == PULSE_GET_RECORD_LATENCY ) {

		int64_t when = 0;

		fine = pulse_get_u32 ( from, channel ) && pulse_get_time ( from, when );

		pulse_null_stream* stream = fine ? pulse_null_find ( server, socket, channel ) : nullptr;

		fine = stream != nullptr;

		if ( fine ) {

			pulse_latency latency;

			latency.device_usec = output ? PULSE_NULL_LATENCY : 0;
			latency.source_usec = output ? 0 : PULSE_NULL_LATENCY;
			latency.playing = !stream->corked;
			latency.write_index = output ? stream->written : stream->made;
			latency.read_index = output ? stream->played : stream->sent;
			pulse_put_latency ( out, PULSE_VERSION, output, latency );

		}

	} else if ( command == PULSE_DELETE_PLAYBACK_STREAM || command == PULSE_DELETE_RECORD_STREAM ) {

		fine = pulse_get_u32 ( from, channel ) && pulse_null_find ( server, socket, channel ) != nullptr;

		for ( int32_t i = server.streams.count ( ) - 1; fine && i >= 0; i-- )
			if ( server.streams [ i ].socket == socket && server.streams [ i ].channel == channel )
				server.streams.remove ( i );

	} else {

		fine = false;
		error = PULSE_ERROR_NOT_SUPPORTED;

	}

	if ( fine && from.at == from.size ) {

		pulse_end ( out, start );

	} else {

		out.clear ( );
		pulse_error ( out, tag, fine ? PULSE_ERROR_PROTOCOL : error );

	}

	pulse_null_send ( socket, out );

}

void os::pulse_null_send ( int32_t socket, const stock::list < uint8_t >& bytes ) {

	int64_t sent = 0;
	int64_t until = clock_now ( ) + LINUX_PULSE_WAIT;

	while ( sent < bytes.count ( ) && clock_now ( ) < until ) {

		int64_t put = linux_call ( LINUX_CALL_SENDTO, socket, bytes.data ( ) + sent, bytes.count ( ) - sent, LINUX_MESSAGE_NO_SIGNAL, nullptr, 0 );

		if ( put == -LINUX_EAGAIN ) {

			linux_poll wait;
			linux_time span = linux_span ( PULSE_NULL_TICK );

			wait.file = socket;
			wait.wanted = LINUX_POLL_OUT;
			linux_call ( LINUX_CALL_PPOLL, &wait, 1, &span, nullptr, 8 );

			continue;

		}

		if ( put == -LINUX_EINTR )
			continue;

		if ( put <= 0 )
			return;

		sent += put;

	}

}

os::pulse_null_stream* os::pulse_null_find ( pulse_null_server& server, int32_t socket, uint32_t channel ) {

	for ( pulse_null_stream& stream : server.streams )
		if ( stream.socket == socket && stream.channel == channel )
			return &stream;

	return nullptr;

}

void os::pulse_null_drop ( pulse_null_server& server, int32_t socket ) {

	for ( int32_t i = server.streams.count ( ) - 1; i >= 0; i-- )
		if ( server.streams [ i ].socket == socket )
			server.streams.remove ( i );

}

void os::pulse_null_advance ( pulse_null_server& server, int64_t now ) {

	for ( pulse_null_stream& stream : server.streams ) {

		int64_t frame = pulse_frame_bytes ( stream.spec );
		int64_t frames = ( now - stream.since ) * static_cast < int64_t > ( stream.spec.rate ) / 1000000000ll;

		if ( stream.corked || frame <= 0 ) {

			stream.since = now;

			continue;

		}

		if ( frames <= 0 )
			continue;

		stream.since += frames * 1000000000ll / static_cast < int64_t > ( stream.spec.rate );

		if ( stream.output ) {

			stream.played = stock::min ( stream.played + frames * frame, stream.written );

			int64_t missing = stream.target - ( stream.written - stream.played ) - ( stream.requested - stream.written );

			if ( missing < stream.least )
				continue;

			stock::list < uint8_t > ask;
			int32_t start = pulse_begin ( ask, PULSE_REQUEST, PULSE_INVALID );

			pulse_put_u32 ( ask, stream.channel );
			pulse_put_u32 ( ask, static_cast < uint32_t > ( missing ) );
			pulse_end ( ask, start );
			pulse_null_send ( stream.socket, ask );
			stream.requested += missing;

			continue;

		}

		stream.made += frames * frame;

		while ( stream.made - stream.sent >= stream.fragment ) {

			stock::list < uint8_t > data;

			pulse_data_head ( data, stream.channel, static_cast < int32_t > ( stream.fragment ) );
			data.resize ( data.count ( ) + static_cast < int32_t > ( stream.fragment ) );
			pulse_null_send ( stream.socket, data );
			stream.sent += stream.fragment;
			server.recorded.add ( stream.fragment / frame );

		}

	}

}

os::pulse_device_info os::pulse_null_device ( bool sink ) {

	pulse_device_info made;

	made.index = 0;
	made.name = stock::text ( sink ? PULSE_NULL_SINK : PULSE_NULL_SOURCE );
	made.description = stock::text ( sink ? "Lathe null output" : "Lathe null output's loopback" );
	made.spec.channels = PULSE_NULL_CHANNELS;
	made.spec.rate = PULSE_NULL_RATE;
	made.map = pulse_usual_map ( PULSE_NULL_CHANNELS );
	made.monitor_of = 0;
	made.latency = PULSE_NULL_LATENCY;
	made.state = PULSE_DEVICE_IDLE;

	return made;

}

#endif