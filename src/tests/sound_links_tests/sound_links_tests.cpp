#include "tests/sound_links_tests/sound_links_tests.h"
#include "stock/memory/bytes/bytes.h"

os::pulse_reader tests::sound_links_body ( const stock::list < uint8_t >& packet ) {

	os::pulse_reader made;

	made.data = packet.data ( ) + PULSE_DESCRIPTOR_SIZE;
	made.size = packet.count ( ) - PULSE_DESCRIPTOR_SIZE;

	return made;

}

void tests::pulse_packets_frame_commands_and_tags ( check& report ) {

	stock::list < uint8_t > out;
	uint8_t cookie [ PULSE_COOKIE_SIZE ];
	os::pulse_descriptor head;

	for ( int32_t i = 0; i < PULSE_COOKIE_SIZE; i++ )
		cookie [ i ] = static_cast < uint8_t > ( i );

	os::pulse_auth ( out, 7, cookie );
	report.same ( out.count ( ), PULSE_DESCRIPTOR_SIZE + 276, "an auth packet is a 20 byte head and 276 bytes" );
	report.expect ( os::pulse_read_descriptor ( out.data ( ), out.count ( ), head ) && head.length == 276 && head.channel == PULSE_COMMAND_CHANNEL && head.offset_high == 0 && head.offset_low == 0 && head.flags == 0, "the head gives the length on the command channel" );

	const uint8_t start [ 16 ] = { 'L', 0, 0, 0, 8, 'L', 0, 0, 0, 7, 'L', 0, 0, 0, PULSE_VERSION, 'x' };
	const uint8_t size [ 4 ] = { 0, 0, 1, 0 };

	report.expect ( stock::bytes_equal ( out.data ( ) + PULSE_DESCRIPTOR_SIZE, start, 16 ), "then the command, the tag and the version as tagged big-endian words" );
	report.expect ( stock::bytes_equal ( out.data ( ) + 36, size, 4 ) && stock::bytes_equal ( out.data ( ) + 40, cookie, PULSE_COOKIE_SIZE ), "and the cookie as 256 bytes" );

	os::pulse_reader from = sound_links_body ( out );
	uint32_t command = 0;
	uint32_t tag = 0;
	uint32_t version = 0;
	const uint8_t* data = nullptr;
	uint32_t length = 0;

	report.expect ( os::pulse_head ( from, command, tag ) && command == PULSE_AUTH && tag == 7, "the head reads back" );
	report.expect ( os::pulse_get_u32 ( from, version ) && version == PULSE_VERSION && os::pulse_get_arbitrary ( from, data, length ) && length == PULSE_COOKIE_SIZE && from.at == from.size, "and so does the rest, to the last byte" );

	out.clear ( );
	os::pulse_client_name ( out, 9, "Lathe" );
	from = sound_links_body ( out );

	int32_t pairs = 0;

	report.expect ( os::pulse_head ( from, command, tag ) && command == PULSE_SET_CLIENT_NAME && os::pulse_get_properties ( from, pairs ) && pairs == 2 && from.at == from.size, "the client name is a property list of two pairs" );

	const char* named = "Ptapplication.name";

	report.expect ( stock::bytes_equal ( out.data ( ) + 30, named, 18 ) && out [ 48 ] == 0 && out [ 49 ] == 'L', "each key is a text, then its size and its value with the zero at the end" );

	out.clear ( );
	os::pulse_data_head ( out, 5, 960 );
	report.expect ( os::pulse_read_descriptor ( out.data ( ), out.count ( ), head ) && head.length == 960 && head.channel == 5 && head.flags == 0, "sound goes on the stream's own channel" );
	report.expect ( !os::pulse_read_descriptor ( out.data ( ), PULSE_DESCRIPTOR_SIZE - 1, head ), "a head cut short is refused" );
	out [ 0 ] = 0x02;
	report.expect ( !os::pulse_read_descriptor ( out.data ( ), out.count ( ), head ), "and so is a packet longer than the protocol allows" );

	bool corked = false;
	uint32_t channel = 0;
	int64_t when = 0;

	out.clear ( );
	os::pulse_cork ( out, PULSE_CORK_PLAYBACK_STREAM, 3, 11, true );
	from = sound_links_body ( out );
	report.expect ( os::pulse_head ( from, command, tag ) && command == PULSE_CORK_PLAYBACK_STREAM && tag == 3 && os::pulse_get_u32 ( from, channel ) && channel == 11 && os::pulse_get_bool ( from, corked ) && corked && from.at == from.size, "a cork names the stream and whether it stops" );

	out.clear ( );
	os::pulse_latency_ask ( out, PULSE_GET_PLAYBACK_LATENCY, 4, 11, 5000123 );
	from = sound_links_body ( out );
	report.expect ( os::pulse_head ( from, command, tag ) && os::pulse_get_u32 ( from, channel ) && os::pulse_get_time ( from, when ) && when == 5000123 && out [ 35 ] == 'T' && out [ 39 ] == 5 && from.at == from.size, "a latency question carries the time as seconds and microseconds" );

}

void tests::pulse_packets_read_back_what_a_server_writes ( check& report ) {

	const uint32_t versions [ 6 ] = { 13, 15, 16, 21, 22, PULSE_VERSION };
	bool server_same = true;
	bool devices_same = true;
	bool replies_same = true;
	bool latency_same = true;

	for ( uint32_t version : versions ) {

		stock::list < uint8_t > out;
		os::pulse_server_info info;
		os::pulse_server_info back;

		info.name = stock::text ( "Lathe stand-in" );
		info.version = stock::text ( "1.0" );
		info.default_sink = stock::text ( "out" );
		info.spec.channels = 2;
		info.spec.rate = 48000;
		os::pulse_put_server_info ( out, version, info );

		os::pulse_reader from = os::pulse_reader_of ( out );

		server_same = server_same && os::pulse_read_server_info ( from, version, back ) && from.at == from.size && back.name == info.name && back.version == info.version && back.default_sink == info.default_sink && back.default_source.empty ( ) && back.spec.format == PULSE_FORMAT_FLOAT32LE && back.spec.channels == 2 && back.spec.rate == 48000;

		for ( int32_t sink = 0; sink < 2; sink++ ) {

			os::pulse_device_info device;

			out.clear ( );
			device.index = 3;
			device.name = stock::text ( sink ? "out" : "out.monitor" );
			device.description = stock::text ( "Speakers" );
			device.spec.format = PULSE_FORMAT_S16LE;
			device.spec.channels = 2;
			device.spec.rate = 44100;
			device.map = os::pulse_usual_map ( 2 );
			device.monitor_of = 4;
			device.latency = 20000;
			device.state = PULSE_DEVICE_IDLE;
			os::pulse_put_device ( out, version, sink != 0, device );
			os::pulse_put_device ( out, version, sink != 0, device );
			from = os::pulse_reader_of ( out );

			for ( int32_t twice = 0; twice < 2; twice++ ) {

				os::pulse_device_info read;

				devices_same = devices_same && os::pulse_read_device ( from, version, sink != 0, read ) && read.index == 3 && read.name == device.name && read.description == device.description && read.spec.format == PULSE_FORMAT_S16LE && read.spec.rate == 44100 && read.map.channels == 2 && read.map.positions [ 1 ] == PULSE_POSITION_FRONT_RIGHT && read.latency == 20000;
				devices_same = devices_same && ( sink ? read.monitor_of == PULSE_INVALID : read.monitor_of == 4 ) && ( version < 15 || read.state == PULSE_DEVICE_IDLE );

			}

			devices_same = devices_same && from.at == from.size;

		}

		for ( int32_t output = 0; output < 2; output++ ) {

			os::pulse_stream_reply reply;
			os::pulse_stream_reply read;
			os::pulse_latency latency;
			os::pulse_latency heard;

			out.clear ( );
			reply.channel = 2;
			reply.index = 9;
			reply.missing = output ? 7680 : 0;
			reply.most = 4194304;
			reply.target = 7680;
			reply.start = 7680;
			reply.least = 1920;
			reply.fragment = 1920;
			reply.spec.channels = 2;
			reply.spec.rate = 48000;
			reply.map = os::pulse_usual_map ( 2 );
			reply.device_index = 3;
			reply.device = stock::text ( "out" );
			reply.device_latency = 25000;
			os::pulse_put_stream_reply ( out, version, output != 0, reply );
			from = os::pulse_reader_of ( out );
			replies_same = replies_same && os::pulse_read_stream_reply ( from, version, output != 0, read ) && from.at == from.size && read.channel == 2 && read.index == 9 && read.missing == reply.missing && read.most == 4194304;
			replies_same = replies_same && ( output ? read.target == 7680 && read.start == 7680 && read.least == 1920 : read.fragment == 1920 ) && read.spec.rate == 48000 && read.map.channels == 2 && read.device_index == 3 && read.device == reply.device && !read.suspended && read.device_latency == 25000;

			out.clear ( );
			latency.device_usec = 30000;
			latency.source_usec = output ? 0 : 1500;
			latency.playing = true;
			latency.write_index = 96000;
			latency.read_index = 88320;
			os::pulse_put_latency ( out, version, output != 0, latency );
			from = os::pulse_reader_of ( out );
			latency_same = latency_same && os::pulse_read_latency ( from, version, output != 0, heard ) && from.at == from.size && heard.device_usec == 30000 && heard.source_usec == latency.source_usec && heard.playing && heard.write_index == 96000 && heard.read_index == 88320;

		}

	}

	report.expect ( server_same, "server facts read back field by field at protocol versions 13 to 32" );
	report.expect ( devices_same, "sinks and sources read back, one after another as in a list, monitors included" );
	report.expect ( replies_same, "stream replies read back for output and input" );
	report.expect ( latency_same, "latency replies read back, with the extra counters only outputs carry" );

}

void tests::pulse_packets_ask_for_streams_in_every_version ( check& report ) {

	bool every = true;
	bool unnamed = true;

	for ( uint32_t version = 13; version <= PULSE_VERSION; version++ ) {

		for ( int32_t output = 0; output < 2; output++ ) {

			stock::list < uint8_t > out;
			os::pulse_stream_wish wish;
			os::pulse_stream_wish read;
			uint32_t command = 0;
			uint32_t tag = 0;

			wish.output = output != 0;
			wish.spec.channels = 2;
			wish.spec.rate = 48000;
			wish.map = os::pulse_usual_map ( 2 );
			wish.device = stock::text ( "out" );
			wish.name = stock::text ( "Lathe" );
			wish.target = 7680;
			wish.least = 1920;
			wish.fragment = 960;
			os::pulse_create_stream ( out, 5, version, wish );

			os::pulse_reader from = sound_links_body ( out );

			every = every && os::pulse_head ( from, command, tag ) && command == ( output ? PULSE_CREATE_PLAYBACK_STREAM : PULSE_CREATE_RECORD_STREAM ) && tag == 5;
			every = every && os::pulse_read_stream_wish ( from, version, output != 0, read ) && read.spec.format == PULSE_FORMAT_FLOAT32LE && read.spec.channels == 2 && read.spec.rate == 48000 && read.map.channels == 2 && read.device == wish.device && read.corked && read.adjust_latency;
			every = every && read.most == PULSE_INVALID && ( output ? read.target == 7680 && read.least == 1920 && read.start == PULSE_INVALID : read.fragment == 960 );

			out.clear ( );
			wish.device = stock::text ( );
			os::pulse_create_stream ( out, 6, version, wish );
			from = sound_links_body ( out );
			unnamed = unnamed && os::pulse_head ( from, command, tag ) && os::pulse_read_stream_wish ( from, version, output != 0, read ) && read.device.empty ( );

		}

	}

	report.expect ( every, "a server reads every field of a new output or input stream in order, at every protocol version from 13 on, and nothing is left over" );
	report.expect ( unnamed, "a stream that follows the preferred device names none" );

}

void tests::pulse_packets_refuse_cut_and_broken_input ( check& report ) {

	stock::list < uint8_t > out;
	os::pulse_server_info info;
	os::pulse_server_info back;

	info.name = stock::text ( "Lathe stand-in" );
	info.spec.channels = 2;
	info.spec.rate = 48000;
	os::pulse_put_server_info ( out, PULSE_VERSION, info );

	os::pulse_reader from = os::pulse_reader_of ( out );

	from.size--;
	report.expect ( !os::pulse_read_server_info ( from, PULSE_VERSION, back ) && from.bad, "facts cut one byte short are refused" );

	const uint8_t unended [ 4 ] = { 't', 'a', 'b', 'c' };
	const uint8_t wide_map [ 2 ] = { 'm', 33 };
	const uint8_t past [ 7 ] = { 'x', 0, 0, 0, 9, 1, 2 };
	const uint8_t flag [ 1 ] = { '1' };
	stock::text text;
	os::pulse_channel_map map;
	const uint8_t* data = nullptr;
	uint32_t size = 0;
	uint32_t number = 0;
	bool truth = false;

	from = os::pulse_reader ( );
	from.data = unended;
	from.size = 4;
	report.expect ( !os::pulse_get_text ( from, text ) && from.bad, "a text with no zero at the end is refused" );
	from = os::pulse_reader ( );
	from.data = wide_map;
	from.size = 2;
	report.expect ( !os::pulse_get_channel_map ( from, map ), "a channel map wider than 32 channels is refused" );
	from = os::pulse_reader ( );
	from.data = past;
	from.size = 7;
	report.expect ( !os::pulse_get_arbitrary ( from, data, size ), "bytes said to run past the end are refused" );
	from = os::pulse_reader ( );
	from.data = flag;
	from.size = 1;
	report.expect ( !os::pulse_get_u32 ( from, number ) && from.bad, "a value of the wrong kind is refused" );
	report.expect ( !os::pulse_get_bool ( from, truth ), "and the reader stays refused after that" );

	stock::list < uint8_t > lying;

	os::pulse_put_tag ( lying, PULSE_TAG_PROPERTIES );
	os::pulse_put_text ( lying, "media.name" );
	os::pulse_put_u32 ( lying, 9 );
	os::pulse_put_arbitrary ( lying, "Lathe", 6 );
	os::pulse_put_text ( lying, nullptr );
	from = os::pulse_reader_of ( lying );

	int32_t count = 0;

	report.expect ( !os::pulse_get_properties ( from, count ), "a property whose size does not match its bytes is refused" );

	os::pulse_stream_wish wish;
	os::pulse_stream_wish read;
	uint32_t command = 0;
	uint32_t tag = 0;

	wish.spec.channels = 2;
	wish.spec.rate = 48000;
	wish.map = os::pulse_usual_map ( 2 );
	out.clear ( );
	os::pulse_create_stream ( out, 5, PULSE_VERSION, wish );
	out.push ( 0 );
	from = sound_links_body ( out );
	report.expect ( os::pulse_head ( from, command, tag ) && !os::pulse_read_stream_wish ( from, PULSE_VERSION, true, read ), "a stream request with a byte left over is refused, as a server would" );

	const int32_t widths [ 5 ] = { 1, 2, 6, 8, 12 };
	bool maps = true;

	for ( int32_t width : widths ) {

		os::pulse_channel_map usual = os::pulse_usual_map ( width );

		maps = maps && usual.channels == width;

		for ( int32_t i = 0; i < width; i++ )
			for ( int32_t k = 0; k < i; k++ )
				maps = maps && usual.positions [ i ] != usual.positions [ k ];

	}

	report.expect ( maps && os::pulse_usual_map ( 1 ).positions [ 0 ] == PULSE_POSITION_MONO && os::pulse_usual_map ( 6 ).positions [ 3 ] == PULSE_POSITION_LFE, "the usual maps name every channel once, mono alone and the bass fourth in 5.1" );

	os::pulse_sample_spec spec;

	spec.channels = 6;
	report.same ( os::pulse_frame_bytes ( spec ), 24, "a frame of six floats is 24 bytes" );
	spec.format = PULSE_FORMAT_S16LE;
	report.same ( os::pulse_frame_bytes ( spec ), 12, "and of six 16-bit samples 12" );
	spec.format = 1;
	report.same ( os::pulse_frame_bytes ( spec ), 0, "and an unknown format has none" );

}

void tests::alsa_settings_choose_a_configuration ( check& report ) {

	os::alsa_hw_params all;
	bool open = true;

	os::alsa_open_all ( all );

	for ( const os::alsa_mask& mask : all.masks )
		for ( uint32_t word : mask.bits )
			open = open && word == 0xFFFFFFFFu;

	for ( const os::alsa_interval& range : all.intervals )
		open = open && range.least == 0 && range.most == 0xFFFFFFFFu && range.flags == 0;

	report.expect ( open && all.asked == 0xFFFFFFFFu, "a fresh request allows everything and asks about every parameter" );

	os::alsa_hw_params refined = all;
	os::alsa_choice choice;

	os::alsa_mask_only ( refined, ALSA_ACCESS, ALSA_ACCESS_INTERLEAVED );
	os::alsa_mask_only ( refined, ALSA_FORMAT, ALSA_FORMAT_S16 );
	refined.masks [ ALSA_FORMAT ].bits [ 0 ] |= 1u << ALSA_FORMAT_FLOAT;
	os::alsa_limit ( refined, ALSA_CHANNELS, 1, 8 );
	os::alsa_limit ( refined, ALSA_RATE, 8000, 192000 );
	os::alsa_limit ( refined, ALSA_PERIOD_SIZE, 32, 8192 );
	os::alsa_limit ( refined, ALSA_BUFFER_SIZE, 64, 65536 );

	report.expect ( os::alsa_choose ( refined, 2, 48000, 256, choice ) && choice.format == ALSA_FORMAT_FLOAT && choice.channels == 2 && choice.rate == 48000 && choice.period == 256, "floats are liked best, and the channels, rate and period asked for are taken when allowed" );
	report.expect ( choice.buffer_least == 512 && choice.buffer_most == 1024, "the buffer holds two to four periods" );
	report.expect ( os::alsa_choose ( refined, 0, 0, 0, choice ) && choice.channels == 2 && choice.rate == 48000 && choice.period == 480, "with no wishes it is stereo at 48 kHz with 10 ms periods" );

	os::alsa_hw_params narrow = refined;

	os::alsa_limit ( narrow, ALSA_RATE, 44099, 44100 );
	os::alsa_limit ( narrow, ALSA_PERIOD_SIZE, 1024, 4096 );
	os::alsa_mask_only ( narrow, ALSA_FORMAT, ALSA_FORMAT_S32 );
	narrow.masks [ ALSA_FORMAT ].bits [ 0 ] |= 1u << ALSA_FORMAT_S16;
	narrow.intervals [ ALSA_RATE - ALSA_FIRST_INTERVAL ].flags = ALSA_OPEN_LEAST;
	report.expect ( os::alsa_choose ( narrow, 2, 48000, 256, choice ) && choice.rate == 44100 && choice.period == 1024 && choice.format == ALSA_FORMAT_S32, "a device that cannot do what is asked gives its nearest, an open lower end excluded, and 32-bit samples before 16" );

	os::alsa_hw_params refused = refined;

	os::alsa_mask_only ( refused, ALSA_ACCESS, 0 );
	report.expect ( !os::alsa_choose ( refused, 2, 48000, 256, choice ), "a device that cannot interleave is refused" );
	refused = refined;
	os::alsa_mask_only ( refused, ALSA_FORMAT, 1 );
	report.expect ( !os::alsa_choose ( refused, 2, 48000, 256, choice ), "and one with no sample format Lathe writes" );
	refused = refined;
	refused.intervals [ ALSA_CHANNELS - ALSA_FIRST_INTERVAL ].flags = ALSA_EMPTY;
	report.expect ( !os::alsa_choose ( refused, 2, 48000, 256, choice ), "and one with no channel count left" );

	os::alsa_hw_params applied;

	os::alsa_choose ( refined, 2, 48000, 256, choice );
	os::alsa_apply ( applied, choice );

	const os::alsa_interval& rate = os::alsa_range ( applied, ALSA_RATE );
	const os::alsa_interval& period = os::alsa_range ( applied, ALSA_PERIOD_SIZE );
	const os::alsa_interval& periods = os::alsa_range ( applied, ALSA_PERIODS );

	report.expect ( applied.masks [ ALSA_ACCESS ].bits [ 0 ] == 1u << ALSA_ACCESS_INTERLEAVED && applied.masks [ ALSA_FORMAT ].bits [ 0 ] == 1u << ALSA_FORMAT_FLOAT && applied.masks [ ALSA_FORMAT ].bits [ 1 ] == 0, "the request names one access and one format" );
	report.expect ( rate.least == 48000 && rate.most == 48000 && period.least == 256 && period.most == 0xFFFFFFFFu && periods.least == ALSA_PERIODS_LEAST && periods.most == ALSA_PERIODS_MOST, "one rate, periods of at least the size chosen and two to four of them" );

	os::alsa_sw_params software;

	os::alsa_software ( software, 256, 1024, 1024 );

	uint64_t times = software.boundary / 1024;

	report.expect ( software.wake_least == 256 && software.start_at == 1024 && software.stop_at == 1024, "the software settings wake, start and stop where asked" );
	report.expect ( software.boundary % 1024 == 0 && ( times & ( times - 1 ) ) == 0 && software.boundary <= ALSA_LONG_MOST - 1024 && software.boundary * 2 > ALSA_LONG_MOST - 1024, "and the boundary is the largest power of two buffers that fits" );

}

void tests::alsa_settings_convert_samples_and_names ( check& report ) {

	const float floats [ 7 ] = { 0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 1.5f, -1.5f };
	int16_t shorts [ 7 ] = { };
	int32_t words [ 7 ] = { };
	float copied [ 7 ] = { };

	os::alsa_from_float ( floats, shorts, 7, ALSA_FORMAT_S16 );
	os::alsa_from_float ( floats, words, 7, ALSA_FORMAT_S32 );
	os::alsa_from_float ( floats, copied, 7, ALSA_FORMAT_FLOAT );
	report.expect ( shorts [ 0 ] == 0 && shorts [ 1 ] == 16383 && shorts [ 2 ] == -16383 && shorts [ 3 ] == 32767 && shorts [ 4 ] == -32767, "floats become 16-bit samples" );
	report.expect ( shorts [ 5 ] == 32767 && shorts [ 6 ] == -32767, "and stop at the ends rather than wrap" );
	report.expect ( words [ 1 ] == 1073741823 && words [ 3 ] == 2147483647 && words [ 4 ] == -2147483647 && words [ 6 ] == -2147483647, "and 32-bit ones" );
	report.expect ( stock::bytes_equal ( copied, floats, sizeof ( floats ) ), "floats stay bit for bit" );

	const int16_t heard_shorts [ 4 ] = { 0, -32768, 32767, 16384 };
	const int32_t heard_words [ 2 ] = { static_cast < int32_t > ( 0x80000000u ), 1073741824 };
	float back [ 4 ] = { };

	os::alsa_to_float ( heard_shorts, back, 4, ALSA_FORMAT_S16 );
	report.expect ( back [ 0 ] == 0.0f && back [ 1 ] == -1.0f && back [ 2 ] == 32767.0f / 32768.0f && back [ 3 ] == 0.5f, "16-bit samples come back as floats" );
	os::alsa_to_float ( heard_words, back, 2, ALSA_FORMAT_S32 );
	report.expect ( back [ 0 ] == -1.0f && back [ 1 ] == 0.5f, "and 32-bit ones" );
	report.expect ( os::alsa_sample_bytes ( ALSA_FORMAT_S16 ) == 2 && os::alsa_sample_bytes ( ALSA_FORMAT_S32 ) == 4 && os::alsa_sample_bytes ( ALSA_FORMAT_FLOAT ) == 4 && os::alsa_sample_bytes ( 1 ) == 0, "sample sizes are known for the formats Lathe writes" );

	int32_t card = 0;
	int32_t device = 0;

	report.same ( os::alsa_device_name ( 1, 3 ), "hw:1,3", "a device is named by card and number" );
	report.expect ( os::alsa_device_parse ( "hw:12,7", card, device ) && card == 12 && device == 7, "and the name reads back" );

	const char* wrong [ 9 ] = { "", "hw:", "hw:1", "hw:1,", "hw:,1", "hw:a,b", "hw:1,2x", "plughw:0,0", "hw:12345,0" };
	bool refused = !os::alsa_device_parse ( nullptr, card, device ) && card == -1;

	for ( const char* name : wrong )
		refused = refused && !os::alsa_device_parse ( name, card, device );

	report.expect ( refused, "anything else is not a device name, so it is looked up on the sound server" );

	const char letters [ 3 ] = { 'a', 'b', 'c' };
	const char stopped [ 4 ] = { 'a', 0, 'c', 0 };

	report.same ( os::alsa_text ( letters, 2 ), "ab", "a fixed-size name with no zero ends at its size" );
	report.same ( os::alsa_text ( stopped, 4 ), "a", "and one with a zero ends there" );

}

void tests::sound_links_tests ( suite& into ) {

	into.add ( "pulse_packets_frame_commands_and_tags", pulse_packets_frame_commands_and_tags );
	into.add ( "pulse_packets_read_back_what_a_server_writes", pulse_packets_read_back_what_a_server_writes );
	into.add ( "pulse_packets_ask_for_streams_in_every_version", pulse_packets_ask_for_streams_in_every_version );
	into.add ( "pulse_packets_refuse_cut_and_broken_input", pulse_packets_refuse_cut_and_broken_input );
	into.add ( "alsa_settings_choose_a_configuration", alsa_settings_choose_a_configuration );
	into.add ( "alsa_settings_convert_samples_and_names", alsa_settings_convert_samples_and_names );

}