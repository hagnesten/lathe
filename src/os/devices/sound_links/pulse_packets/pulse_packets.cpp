#include "os/devices/sound_links/pulse_packets/pulse_packets.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void os::pulse_put_tag ( stock::list < uint8_t >& out, uint8_t tag ) {

	out.push ( tag );

}

void os::pulse_put_raw32 ( stock::list < uint8_t >& out, uint32_t value ) {

	uint8_t bytes [ 4 ];

	stock::write_be32 ( bytes, value );
	out.add ( bytes, 4 );

}

void os::pulse_put_u32 ( stock::list < uint8_t >& out, uint32_t value ) {

	pulse_put_tag ( out, PULSE_TAG_U32 );
	pulse_put_raw32 ( out, value );

}

void os::pulse_put_u8 ( stock::list < uint8_t >& out, uint8_t value ) {

	pulse_put_tag ( out, PULSE_TAG_U8 );
	out.push ( value );

}

void os::pulse_put_u64 ( stock::list < uint8_t >& out, uint64_t value ) {

	uint8_t bytes [ 8 ];

	pulse_put_tag ( out, PULSE_TAG_U64 );
	stock::write_be64 ( bytes, value );
	out.add ( bytes, 8 );

}

void os::pulse_put_bool ( stock::list < uint8_t >& out, bool value ) {

	pulse_put_tag ( out, value ? PULSE_TAG_TRUE : PULSE_TAG_FALSE );

}

void os::pulse_put_text ( stock::list < uint8_t >& out, const char* value ) {

	if ( !value ) {

		pulse_put_tag ( out, PULSE_TAG_NO_TEXT );

		return;

	}

	pulse_put_tag ( out, PULSE_TAG_TEXT );
	out.add ( reinterpret_cast < const uint8_t* > ( value ), stock::length ( value ) + 1 );

}

void os::pulse_put_arbitrary ( stock::list < uint8_t >& out, const void* data, int32_t size ) {

	pulse_put_tag ( out, PULSE_TAG_ARBITRARY );
	pulse_put_raw32 ( out, static_cast < uint32_t > ( size ) );
	out.add ( static_cast < const uint8_t* > ( data ), size );

}

void os::pulse_put_time ( stock::list < uint8_t >& out, int64_t microseconds ) {

	pulse_put_tag ( out, PULSE_TAG_TIME );
	pulse_put_raw32 ( out, static_cast < uint32_t > ( microseconds / 1000000 ) );
	pulse_put_raw32 ( out, static_cast < uint32_t > ( microseconds % 1000000 ) );

}

void os::pulse_put_sample_spec ( stock::list < uint8_t >& out, const pulse_sample_spec& spec ) {

	pulse_put_tag ( out, PULSE_TAG_SAMPLE_SPEC );
	out.push ( spec.format );
	out.push ( spec.channels );
	pulse_put_raw32 ( out, spec.rate );

}

void os::pulse_put_channel_map ( stock::list < uint8_t >& out, const pulse_channel_map& map ) {

	uint8_t channels = stock::min ( map.channels, static_cast < uint8_t > ( PULSE_CHANNELS_MOST ) );

	pulse_put_tag ( out, PULSE_TAG_CHANNEL_MAP );
	out.push ( channels );
	out.add ( map.positions, channels );

}

void os::pulse_put_volumes ( stock::list < uint8_t >& out, int32_t channels, uint32_t volume ) {

	pulse_put_tag ( out, PULSE_TAG_VOLUMES );
	out.push ( static_cast < uint8_t > ( channels ) );

	for ( int32_t i = 0; i < channels; i++ )
		pulse_put_raw32 ( out, volume );

}

void os::pulse_put_properties ( stock::list < uint8_t >& out, const char* const* pairs, int32_t pair_count ) {

	pulse_put_tag ( out, PULSE_TAG_PROPERTIES );

	for ( int32_t i = 0; i < pair_count; i++ ) {

		const char* value = pairs [ i * 2 + 1 ];
		int32_t size = stock::length ( value ) + 1;

		pulse_put_text ( out, pairs [ i * 2 ] );
		pulse_put_u32 ( out, static_cast < uint32_t > ( size ) );
		pulse_put_arbitrary ( out, value, size );

	}

	pulse_put_text ( out, nullptr );

}

void os::pulse_put_s64 ( stock::list < uint8_t >& out, int64_t value ) {

	uint8_t bytes [ 8 ];

	pulse_put_tag ( out, PULSE_TAG_S64 );
	stock::write_be64 ( bytes, static_cast < uint64_t > ( value ) );
	out.add ( bytes, 8 );

}

void os::pulse_put_usec ( stock::list < uint8_t >& out, uint64_t value ) {

	uint8_t bytes [ 8 ];

	pulse_put_tag ( out, PULSE_TAG_USEC );
	stock::write_be64 ( bytes, value );
	out.add ( bytes, 8 );

}

void os::pulse_put_volume ( stock::list < uint8_t >& out, uint32_t value ) {

	pulse_put_tag ( out, PULSE_TAG_VOLUME );
	pulse_put_raw32 ( out, value );

}

void os::pulse_put_format ( stock::list < uint8_t >& out ) {

	pulse_put_tag ( out, PULSE_TAG_FORMAT );
	pulse_put_u8 ( out, PULSE_ENCODING_PCM );
	pulse_put_properties ( out, nullptr, 0 );

}

void os::pulse_put_server_info ( stock::list < uint8_t >& out, uint32_t version, const pulse_server_info& info ) {

	pulse_put_text ( out, info.name.get ( ) );
	pulse_put_text ( out, info.version.get ( ) );
	pulse_put_text ( out, "lathe" );
	pulse_put_text ( out, "localhost" );
	pulse_put_sample_spec ( out, info.spec );
	pulse_put_text ( out, info.default_sink.empty ( ) ? nullptr : info.default_sink.get ( ) );
	pulse_put_text ( out, info.default_source.empty ( ) ? nullptr : info.default_source.get ( ) );
	pulse_put_u32 ( out, 0 );

	if ( version >= 15 )
		pulse_put_channel_map ( out, pulse_usual_map ( info.spec.channels ) );

}

void os::pulse_put_device ( stock::list < uint8_t >& out, uint32_t version, bool sink, const pulse_device_info& info ) {

	pulse_put_u32 ( out, info.index );
	pulse_put_text ( out, info.name.get ( ) );
	pulse_put_text ( out, info.description.get ( ) );
	pulse_put_sample_spec ( out, info.spec );
	pulse_put_channel_map ( out, info.map );
	pulse_put_u32 ( out, PULSE_INVALID );
	pulse_put_volumes ( out, info.spec.channels, PULSE_VOLUME_NORMAL );
	pulse_put_bool ( out, false );
	pulse_put_u32 ( out, info.monitor_of );
	pulse_put_text ( out, nullptr );
	pulse_put_usec ( out, info.latency );
	pulse_put_text ( out, "lathe" );
	pulse_put_u32 ( out, 0 );

	if ( version >= 13 ) {

		pulse_put_properties ( out, nullptr, 0 );
		pulse_put_usec ( out, info.latency );

	}

	if ( version >= 15 ) {

		pulse_put_volume ( out, PULSE_VOLUME_NORMAL );
		pulse_put_u32 ( out, info.state );
		pulse_put_u32 ( out, PULSE_VOLUME_STEPS );
		pulse_put_u32 ( out, PULSE_INVALID );

	}

	if ( version >= 16 ) {

		pulse_put_u32 ( out, 0 );
		pulse_put_text ( out, nullptr );

	}

	if ( version >= ( sink ? 21u : 22u ) ) {

		pulse_put_u8 ( out, 1 );
		pulse_put_format ( out );

	}

}

void os::pulse_put_stream_reply ( stock::list < uint8_t >& out, uint32_t version, bool output, const pulse_stream_reply& reply ) {

	pulse_put_u32 ( out, reply.channel );
	pulse_put_u32 ( out, reply.index );

	if ( output )
		pulse_put_u32 ( out, reply.missing );

	if ( version >= 9 ) {

		pulse_put_u32 ( out, reply.most );

		if ( output ) {

			pulse_put_u32 ( out, reply.target );
			pulse_put_u32 ( out, reply.start );
			pulse_put_u32 ( out, reply.least );

		} else {

			pulse_put_u32 ( out, reply.fragment );

		}

	}

	if ( version >= 12 ) {

		pulse_put_sample_spec ( out, reply.spec );
		pulse_put_channel_map ( out, reply.map );
		pulse_put_u32 ( out, reply.device_index );
		pulse_put_text ( out, reply.device.get ( ) );
		pulse_put_bool ( out, reply.suspended );

	}

	if ( version >= 13 )
		pulse_put_usec ( out, reply.device_latency );

	if ( version >= ( output ? 21u : 22u ) )
		pulse_put_format ( out );

}

void os::pulse_put_latency ( stock::list < uint8_t >& out, uint32_t version, bool output, const pulse_latency& latency ) {

	pulse_put_usec ( out, latency.device_usec );
	pulse_put_usec ( out, latency.source_usec );
	pulse_put_bool ( out, latency.playing );
	pulse_put_time ( out, 0 );
	pulse_put_time ( out, 0 );
	pulse_put_s64 ( out, latency.write_index );
	pulse_put_s64 ( out, latency.read_index );

	if ( output && version >= 13 ) {

		pulse_put_u64 ( out, 0 );
		pulse_put_u64 ( out, 0 );

	}

}

void os::pulse_error ( stock::list < uint8_t >& out, uint32_t tag, uint32_t code ) {

	int32_t start = pulse_begin ( out, PULSE_ERROR, tag );

	pulse_put_u32 ( out, code );
	pulse_end ( out, start );

}

os::pulse_channel_map os::pulse_usual_map ( int32_t channels ) {

	const uint8_t layouts [ 8 ] [ 8 ] = {
		{ PULSE_POSITION_MONO },
		{ PULSE_POSITION_FRONT_LEFT, PULSE_POSITION_FRONT_RIGHT },
		{ PULSE_POSITION_FRONT_LEFT, PULSE_POSITION_FRONT_RIGHT, PULSE_POSITION_FRONT_CENTER },
		{ PULSE_POSITION_FRONT_LEFT, PULSE_POSITION_FRONT_RIGHT, PULSE_POSITION_REAR_LEFT, PULSE_POSITION_REAR_RIGHT },
		{ PULSE_POSITION_FRONT_LEFT, PULSE_POSITION_FRONT_RIGHT, PULSE_POSITION_FRONT_CENTER, PULSE_POSITION_REAR_LEFT, PULSE_POSITION_REAR_RIGHT },
		{ PULSE_POSITION_FRONT_LEFT, PULSE_POSITION_FRONT_RIGHT, PULSE_POSITION_FRONT_CENTER, PULSE_POSITION_LFE, PULSE_POSITION_REAR_LEFT, PULSE_POSITION_REAR_RIGHT },
		{ PULSE_POSITION_FRONT_LEFT, PULSE_POSITION_FRONT_RIGHT, PULSE_POSITION_FRONT_CENTER, PULSE_POSITION_LFE, PULSE_POSITION_REAR_CENTER, PULSE_POSITION_SIDE_LEFT, PULSE_POSITION_SIDE_RIGHT },
		{ PULSE_POSITION_FRONT_LEFT, PULSE_POSITION_FRONT_RIGHT, PULSE_POSITION_FRONT_CENTER, PULSE_POSITION_LFE, PULSE_POSITION_REAR_LEFT, PULSE_POSITION_REAR_RIGHT, PULSE_POSITION_SIDE_LEFT, PULSE_POSITION_SIDE_RIGHT }
	};
	const uint8_t tops [ 4 ] = { PULSE_POSITION_TOP_FRONT_LEFT, PULSE_POSITION_TOP_FRONT_RIGHT, PULSE_POSITION_TOP_REAR_LEFT, PULSE_POSITION_TOP_REAR_RIGHT };
	pulse_channel_map map;

	map.channels = static_cast < uint8_t > ( stock::clamp ( channels, 0, PULSE_CHANNELS_MOST ) );

	for ( int32_t i = 0; i < map.channels; i++ ) {

		if ( map.channels <= 8 )
			map.positions [ i ] = layouts [ map.channels - 1 ] [ i ];
		else if ( map.channels == 12 )
			map.positions [ i ] = i < 8 ? layouts [ 7 ] [ i ] : tops [ i - 8 ];
		else
			map.positions [ i ] = static_cast < uint8_t > ( PULSE_POSITION_AUX + i );

	}

	return map;

}

int32_t os::pulse_begin ( stock::list < uint8_t >& out, uint32_t command, uint32_t tag ) {

	int32_t start = out.count ( );

	out.resize ( start + PULSE_DESCRIPTOR_SIZE );
	pulse_put_u32 ( out, command );
	pulse_put_u32 ( out, tag );

	return start;

}

void os::pulse_end ( stock::list < uint8_t >& out, int32_t start ) {

	uint8_t* head = out.data ( ) + start;

	stock::write_be32 ( head, static_cast < uint32_t > ( out.count ( ) - start - PULSE_DESCRIPTOR_SIZE ) );
	stock::write_be32 ( head + 4, PULSE_COMMAND_CHANNEL );
	stock::write_be32 ( head + 8, 0 );
	stock::write_be32 ( head + 12, 0 );
	stock::write_be32 ( head + 16, 0 );

}

void os::pulse_data_head ( stock::list < uint8_t >& out, uint32_t channel, int32_t size ) {

	pulse_put_raw32 ( out, static_cast < uint32_t > ( size ) );
	pulse_put_raw32 ( out, channel );
	pulse_put_raw32 ( out, 0 );
	pulse_put_raw32 ( out, 0 );
	pulse_put_raw32 ( out, 0 );

}

bool os::pulse_read_descriptor ( const uint8_t* at, int32_t size, pulse_descriptor& out ) {

	if ( !at || size < PULSE_DESCRIPTOR_SIZE )
		return false;

	out.length = stock::read_be32 ( at );
	out.channel = stock::read_be32 ( at + 4 );
	out.offset_high = stock::read_be32 ( at + 8 );
	out.offset_low = stock::read_be32 ( at + 12 );
	out.flags = stock::read_be32 ( at + 16 );

	return out.length <= PULSE_PACKET_MOST;

}

void os::pulse_auth ( stock::list < uint8_t >& out, uint32_t tag, const uint8_t* cookie ) {

	uint8_t empty [ PULSE_COOKIE_SIZE ] = { };
	int32_t start = pulse_begin ( out, PULSE_AUTH, tag );

	pulse_put_u32 ( out, PULSE_VERSION );
	pulse_put_arbitrary ( out, cookie ? cookie : empty, PULSE_COOKIE_SIZE );
	pulse_end ( out, start );

}

void os::pulse_client_name ( stock::list < uint8_t >& out, uint32_t tag, const char* name ) {

	const char* pairs [ 4 ] = { "application.name", name, "application.id", "lathe" };
	int32_t start = pulse_begin ( out, PULSE_SET_CLIENT_NAME, tag );

	pulse_put_properties ( out, pairs, 2 );
	pulse_end ( out, start );

}

void os::pulse_plain ( stock::list < uint8_t >& out, uint32_t command, uint32_t tag ) {

	pulse_end ( out, pulse_begin ( out, command, tag ) );

}

void os::pulse_with_index ( stock::list < uint8_t >& out, uint32_t command, uint32_t tag, uint32_t index ) {

	int32_t start = pulse_begin ( out, command, tag );

	pulse_put_u32 ( out, index );
	pulse_end ( out, start );

}

void os::pulse_cork ( stock::list < uint8_t >& out, uint32_t command, uint32_t tag, uint32_t channel, bool cork ) {

	int32_t start = pulse_begin ( out, command, tag );

	pulse_put_u32 ( out, channel );
	pulse_put_bool ( out, cork );
	pulse_end ( out, start );

}

void os::pulse_latency_ask ( stock::list < uint8_t >& out, uint32_t command, uint32_t tag, uint32_t channel, int64_t now ) {

	int32_t start = pulse_begin ( out, command, tag );

	pulse_put_u32 ( out, channel );
	pulse_put_time ( out, now );
	pulse_end ( out, start );

}

void os::pulse_create_stream ( stock::list < uint8_t >& out, uint32_t tag, uint32_t version, const pulse_stream_wish& wish ) {

	const char* name = wish.name.empty ( ) ? "Lathe" : wish.name.get ( );
	const char* pairs [ 2 ] = { "media.name", name };
	int32_t start = pulse_begin ( out, wish.output ? PULSE_CREATE_PLAYBACK_STREAM : PULSE_CREATE_RECORD_STREAM, tag );

	if ( version < 13 )
		pulse_put_text ( out, name );

	pulse_put_sample_spec ( out, wish.spec );
	pulse_put_channel_map ( out, wish.map );
	pulse_put_u32 ( out, PULSE_INVALID );
	pulse_put_text ( out, wish.device.empty ( ) ? nullptr : wish.device.get ( ) );
	pulse_put_u32 ( out, wish.most );
	pulse_put_bool ( out, wish.corked );

	if ( wish.output ) {

		pulse_put_u32 ( out, wish.target );
		pulse_put_u32 ( out, wish.start );
		pulse_put_u32 ( out, wish.least );
		pulse_put_u32 ( out, 0 );
		pulse_put_volumes ( out, wish.spec.channels, PULSE_VOLUME_NORMAL );

	} else {

		pulse_put_u32 ( out, wish.fragment );

	}

	if ( version >= 12 ) {

		for ( int32_t i = 0; i < 7; i++ )
			pulse_put_bool ( out, false );

	}

	if ( version >= 13 ) {

		pulse_put_bool ( out, false );
		pulse_put_bool ( out, wish.adjust_latency );
		pulse_put_properties ( out, pairs, 1 );

		if ( !wish.output )
			pulse_put_u32 ( out, PULSE_INVALID );

	}

	if ( version >= 14 ) {

		if ( wish.output )
			pulse_put_bool ( out, false );

		pulse_put_bool ( out, false );

	}

	if ( version >= 15 ) {

		if ( wish.output )
			pulse_put_bool ( out, false );

		pulse_put_bool ( out, false );
		pulse_put_bool ( out, false );

	}

	if ( version >= 17 && wish.output )
		pulse_put_bool ( out, false );

	if ( version >= 18 && wish.output )
		pulse_put_bool ( out, false );

	if ( ( version >= 21 && wish.output ) || version >= 22 )
		pulse_put_u8 ( out, 0 );

	if ( version >= 22 && !wish.output ) {

		pulse_put_volumes ( out, wish.spec.channels, PULSE_VOLUME_NORMAL );

		for ( int32_t i = 0; i < 5; i++ )
			pulse_put_bool ( out, false );

	}

	pulse_end ( out, start );

}

bool os::pulse_take_tag ( pulse_reader& from, uint8_t tag ) {

	if ( from.bad || from.at >= from.size || from.data [ from.at ] != tag ) {

		from.bad = true;

		return false;

	}

	from.at++;

	return true;

}

bool os::pulse_get_u32 ( pulse_reader& from, uint32_t& value ) {

	if ( !pulse_take_tag ( from, PULSE_TAG_U32 ) || from.at + 4 > from.size ) {

		from.bad = true;

		return false;

	}

	value = stock::read_be32 ( from.data + from.at );
	from.at += 4;

	return true;

}

bool os::pulse_get_u8 ( pulse_reader& from, uint8_t& value ) {

	if ( !pulse_take_tag ( from, PULSE_TAG_U8 ) || from.at + 1 > from.size ) {

		from.bad = true;

		return false;

	}

	value = from.data [ from.at++ ];

	return true;

}

bool os::pulse_get_u64 ( pulse_reader& from, uint64_t& value ) {

	if ( !pulse_take_tag ( from, PULSE_TAG_U64 ) || from.at + 8 > from.size ) {

		from.bad = true;

		return false;

	}

	value = stock::read_be64 ( from.data + from.at );
	from.at += 8;

	return true;

}

bool os::pulse_get_s64 ( pulse_reader& from, int64_t& value ) {

	if ( !pulse_take_tag ( from, PULSE_TAG_S64 ) || from.at + 8 > from.size ) {

		from.bad = true;

		return false;

	}

	value = static_cast < int64_t > ( stock::read_be64 ( from.data + from.at ) );
	from.at += 8;

	return true;

}

bool os::pulse_get_usec ( pulse_reader& from, uint64_t& value ) {

	if ( !pulse_take_tag ( from, PULSE_TAG_USEC ) || from.at + 8 > from.size ) {

		from.bad = true;

		return false;

	}

	value = stock::read_be64 ( from.data + from.at );
	from.at += 8;

	return true;

}

bool os::pulse_get_bool ( pulse_reader& from, bool& value ) {

	if ( from.bad || from.at >= from.size || ( from.data [ from.at ] != PULSE_TAG_TRUE && from.data [ from.at ] != PULSE_TAG_FALSE ) ) {

		from.bad = true;

		return false;

	}

	value = from.data [ from.at++ ] == PULSE_TAG_TRUE;

	return true;

}

bool os::pulse_get_text ( pulse_reader& from, stock::text& value ) {

	if ( from.bad || from.at >= from.size ) {

		from.bad = true;

		return false;

	}

	if ( from.data [ from.at ] == PULSE_TAG_NO_TEXT ) {

		from.at++;
		value = stock::text ( );

		return true;

	}

	if ( !pulse_take_tag ( from, PULSE_TAG_TEXT ) )
		return false;

	int32_t end = from.at;

	while ( end < from.size && from.data [ end ] != 0 )
		end++;

	if ( end >= from.size ) {

		from.bad = true;

		return false;

	}

	value = stock::text ( reinterpret_cast < const char* > ( from.data + from.at ), end - from.at );
	from.at = end + 1;

	return true;

}

bool os::pulse_get_arbitrary ( pulse_reader& from, const uint8_t*& data, uint32_t& size ) {

	if ( !pulse_take_tag ( from, PULSE_TAG_ARBITRARY ) || from.at + 4 > from.size ) {

		from.bad = true;

		return false;

	}

	size = stock::read_be32 ( from.data + from.at );
	from.at += 4;

	if ( size > static_cast < uint32_t > ( from.size - from.at ) ) {

		from.bad = true;

		return false;

	}

	data = from.data + from.at;
	from.at += static_cast < int32_t > ( size );

	return true;

}

bool os::pulse_get_time ( pulse_reader& from, int64_t& microseconds ) {

	if ( !pulse_take_tag ( from, PULSE_TAG_TIME ) || from.at + 8 > from.size ) {

		from.bad = true;

		return false;

	}

	microseconds = static_cast < int64_t > ( stock::read_be32 ( from.data + from.at ) ) * 1000000 + stock::read_be32 ( from.data + from.at + 4 );
	from.at += 8;

	return true;

}

bool os::pulse_get_volume ( pulse_reader& from, uint32_t& value ) {

	if ( !pulse_take_tag ( from, PULSE_TAG_VOLUME ) || from.at + 4 > from.size ) {

		from.bad = true;

		return false;

	}

	value = stock::read_be32 ( from.data + from.at );
	from.at += 4;

	return true;

}

bool os::pulse_get_sample_spec ( pulse_reader& from, pulse_sample_spec& spec ) {

	if ( !pulse_take_tag ( from, PULSE_TAG_SAMPLE_SPEC ) || from.at + 6 > from.size ) {

		from.bad = true;

		return false;

	}

	spec.format = from.data [ from.at ];
	spec.channels = from.data [ from.at + 1 ];
	spec.rate = stock::read_be32 ( from.data + from.at + 2 );
	from.at += 6;

	return true;

}

bool os::pulse_get_channel_map ( pulse_reader& from, pulse_channel_map& map ) {

	if ( !pulse_take_tag ( from, PULSE_TAG_CHANNEL_MAP ) || from.at + 1 > from.size ) {

		from.bad = true;

		return false;

	}

	uint8_t channels = from.data [ from.at++ ];

	if ( channels > PULSE_CHANNELS_MOST || from.at + channels > from.size ) {

		from.bad = true;

		return false;

	}

	map.channels = channels;
	stock::bytes_copy ( map.positions, from.data + from.at, channels );
	from.at += channels;

	return true;

}

bool os::pulse_get_volumes ( pulse_reader& from, int32_t& channels ) {

	if ( !pulse_take_tag ( from, PULSE_TAG_VOLUMES ) || from.at + 1 > from.size ) {

		from.bad = true;

		return false;

	}

	channels = from.data [ from.at++ ];

	if ( channels > PULSE_CHANNELS_MOST || from.at + channels * 4 > from.size ) {

		from.bad = true;

		return false;

	}

	from.at += channels * 4;

	return true;

}

bool os::pulse_get_properties ( pulse_reader& from, int32_t& count ) {

	count = 0;

	if ( !pulse_take_tag ( from, PULSE_TAG_PROPERTIES ) )
		return false;

	for ( ;; ) {

		stock::text key;
		uint32_t size = 0;
		uint32_t carried = 0;
		const uint8_t* data = nullptr;

		if ( !pulse_get_text ( from, key ) )
			return false;

		if ( key.empty ( ) )
			return true;

		if ( !pulse_get_u32 ( from, size ) || !pulse_get_arbitrary ( from, data, carried ) )
			return false;

		if ( carried != size ) {

			from.bad = true;

			return false;

		}

		count++;

	}

}

bool os::pulse_get_format ( pulse_reader& from ) {

	uint8_t encoding = 0;
	int32_t count = 0;

	return pulse_take_tag ( from, PULSE_TAG_FORMAT ) && pulse_get_u8 ( from, encoding ) && pulse_get_properties ( from, count );

}

bool os::pulse_failed ( pulse_reader& from ) {

	return from.bad;

}

bool os::pulse_head ( pulse_reader& from, uint32_t& command, uint32_t& tag ) {

	return pulse_get_u32 ( from, command ) && pulse_get_u32 ( from, tag );

}

bool os::pulse_read_server_info ( pulse_reader& from, uint32_t version, pulse_server_info& out ) {

	stock::text user;
	stock::text host;
	uint32_t cookie = 0;
	pulse_channel_map map;

	pulse_get_text ( from, out.name );
	pulse_get_text ( from, out.version );
	pulse_get_text ( from, user );
	pulse_get_text ( from, host );
	pulse_get_sample_spec ( from, out.spec );
	pulse_get_text ( from, out.default_sink );
	pulse_get_text ( from, out.default_source );
	pulse_get_u32 ( from, cookie );

	if ( version >= 15 )
		pulse_get_channel_map ( from, map );

	return !from.bad;

}

bool os::pulse_read_device ( pulse_reader& from, uint32_t version, bool sink, pulse_device_info& out ) {

	stock::text skipped;
	uint32_t number = 0;
	int32_t count = 0;
	bool flag = false;
	uint64_t wide = 0;

	pulse_get_u32 ( from, out.index );
	pulse_get_text ( from, out.name );
	pulse_get_text ( from, out.description );
	pulse_get_sample_spec ( from, out.spec );
	pulse_get_channel_map ( from, out.map );
	pulse_get_u32 ( from, number );
	pulse_get_volumes ( from, count );
	pulse_get_bool ( from, flag );
	pulse_get_u32 ( from, number );

	if ( !sink )
		out.monitor_of = number;

	pulse_get_text ( from, skipped );
	pulse_get_usec ( from, out.latency );
	pulse_get_text ( from, skipped );
	pulse_get_u32 ( from, number );

	if ( version >= 13 ) {

		pulse_get_properties ( from, count );
		pulse_get_usec ( from, wide );

	}

	if ( version >= 15 ) {

		pulse_get_volume ( from, number );
		pulse_get_u32 ( from, out.state );
		pulse_get_u32 ( from, number );
		pulse_get_u32 ( from, number );

	}

	if ( version >= 16 ) {

		uint32_t ports = 0;

		pulse_get_u32 ( from, ports );

		for ( uint32_t i = 0; i < ports && !from.bad; i++ ) {

			pulse_get_text ( from, skipped );
			pulse_get_text ( from, skipped );
			pulse_get_u32 ( from, number );

			if ( version >= 24 )
				pulse_get_u32 ( from, number );

			if ( version >= 34 ) {

				pulse_get_text ( from, skipped );
				pulse_get_u32 ( from, number );

			}

		}

		pulse_get_text ( from, skipped );

	}

	if ( version >= ( sink ? 21u : 22u ) ) {

		uint8_t formats = 0;

		pulse_get_u8 ( from, formats );

		for ( uint8_t i = 0; i < formats && !from.bad; i++ )
			pulse_get_format ( from );

	}

	return !from.bad;

}

bool os::pulse_read_stream_reply ( pulse_reader& from, uint32_t version, bool output, pulse_stream_reply& out ) {

	pulse_get_u32 ( from, out.channel );
	pulse_get_u32 ( from, out.index );

	if ( output )
		pulse_get_u32 ( from, out.missing );

	if ( version >= 9 ) {

		pulse_get_u32 ( from, out.most );

		if ( output ) {

			pulse_get_u32 ( from, out.target );
			pulse_get_u32 ( from, out.start );
			pulse_get_u32 ( from, out.least );

		} else {

			pulse_get_u32 ( from, out.fragment );

		}

	}

	if ( version >= 12 ) {

		pulse_get_sample_spec ( from, out.spec );
		pulse_get_channel_map ( from, out.map );
		pulse_get_u32 ( from, out.device_index );
		pulse_get_text ( from, out.device );
		pulse_get_bool ( from, out.suspended );

	}

	if ( version >= 13 )
		pulse_get_usec ( from, out.device_latency );

	if ( version >= ( output ? 21u : 22u ) )
		pulse_get_format ( from );

	return !from.bad;

}

bool os::pulse_read_stream_wish ( pulse_reader& from, uint32_t version, bool output, pulse_stream_wish& out ) {

	uint32_t number = 0;
	bool flag = false;
	int32_t count = 0;

	out = pulse_stream_wish ( );
	out.output = output;

	if ( version < 13 )
		pulse_get_text ( from, out.name );

	pulse_get_sample_spec ( from, out.spec );
	pulse_get_channel_map ( from, out.map );
	pulse_get_u32 ( from, number );
	pulse_get_text ( from, out.device );
	pulse_get_u32 ( from, out.most );
	pulse_get_bool ( from, out.corked );

	if ( output ) {

		pulse_get_u32 ( from, out.target );
		pulse_get_u32 ( from, out.start );
		pulse_get_u32 ( from, out.least );
		pulse_get_u32 ( from, number );
		pulse_get_volumes ( from, count );

	} else {

		pulse_get_u32 ( from, out.fragment );

	}

	if ( version >= 12 )
		for ( int32_t i = 0; i < 7; i++ )
			pulse_get_bool ( from, flag );

	if ( version >= 13 ) {

		pulse_get_bool ( from, flag );
		pulse_get_bool ( from, out.adjust_latency );
		pulse_get_properties ( from, count );

		if ( !output )
			pulse_get_u32 ( from, number );

	}

	if ( version >= 14 ) {

		if ( output )
			pulse_get_bool ( from, flag );

		pulse_get_bool ( from, flag );

	}

	if ( version >= 15 ) {

		if ( output )
			pulse_get_bool ( from, flag );

		pulse_get_bool ( from, flag );
		pulse_get_bool ( from, flag );

	}

	if ( version >= 17 && output )
		pulse_get_bool ( from, flag );

	if ( version >= 18 && output )
		pulse_get_bool ( from, flag );

	if ( ( version >= 21 && output ) || version >= 22 ) {

		uint8_t formats = 0;

		pulse_get_u8 ( from, formats );

		for ( uint8_t i = 0; i < formats && !from.bad; i++ )
			pulse_get_format ( from );

	}

	if ( version >= 22 && !output ) {

		pulse_get_volumes ( from, count );

		for ( int32_t i = 0; i < 5; i++ )
			pulse_get_bool ( from, flag );

	}

	return !from.bad && from.at == from.size;

}

bool os::pulse_read_latency ( pulse_reader& from, uint32_t version, bool output, pulse_latency& out ) {

	int64_t local = 0;
	int64_t remote = 0;
	uint64_t wide = 0;

	pulse_get_usec ( from, out.device_usec );
	pulse_get_usec ( from, out.source_usec );
	pulse_get_bool ( from, out.playing );
	pulse_get_time ( from, local );
	pulse_get_time ( from, remote );
	pulse_get_s64 ( from, out.write_index );
	pulse_get_s64 ( from, out.read_index );

	if ( output && version >= 13 ) {

		pulse_get_u64 ( from, wide );
		pulse_get_u64 ( from, wide );

	}

	return !from.bad;

}

os::pulse_reader os::pulse_reader_of ( const stock::list < uint8_t >& body ) {

	pulse_reader made;

	made.data = body.data ( );
	made.size = body.count ( );

	return made;

}

int32_t os::pulse_frame_bytes ( const pulse_sample_spec& spec ) {

	int32_t sample = spec.format == PULSE_FORMAT_S16LE ? 2 : spec.format == PULSE_FORMAT_FLOAT32LE || spec.format == PULSE_FORMAT_S32LE ? 4 : 0;

	return sample * spec.channels;

}