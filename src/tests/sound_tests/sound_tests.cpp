#include "tests/sound_tests/sound_tests.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "os/devices/sound_device/sound_device.h"
#include "os/files/folders/folders.h"

void tests::sound_feed_silence ( void* given, float* frames, int32_t frame_count, int32_t channels ) {

	sound_tally* tally = static_cast < sound_tally* > ( given );

	if ( !frames || frame_count <= 0 || channels != tally->channels )
		tally->odd.add ( 1 );
	else
		stock::bytes_zero ( frames, static_cast < int64_t > ( frame_count ) * channels * sizeof ( float ) );

	tally->frames.add ( frame_count );
	tally->calls.add ( 1 );

}

void tests::sound_count_heard ( void* given, const float* frames, int32_t frame_count, int32_t channels ) {

	sound_tally* tally = static_cast < sound_tally* > ( given );

	if ( !frames || frame_count <= 0 || channels != tally->channels )
		tally->odd.add ( 1 );

	tally->frames.add ( frame_count );
	tally->calls.add ( 1 );

}

void tests::sound_skipped ( const char* test, const char* why ) {

	skip_now ( why );

}

void tests::sound_devices_list_with_names_and_formats ( check& report ) {

	for ( int32_t way = 0; way < 2; way++ ) {

		stock::list < os::sound_device_facts > found;
		os::sound_flow flow = way == 0 ? os::sound_flow::OUTPUT : os::sound_flow::INPUT;
		int32_t preferred = 0;
		bool described = true;
		bool distinct = true;

		if ( !os::sound_devices ( flow, found ) ) {

			sound_skipped ( "sound_devices_list_with_names_and_formats", "the sound system is not available" );

			return;

		}

		for ( int32_t i = 0; i < found.count ( ); i++ ) {

			const os::sound_device_facts& each = found [ i ];

			described = described && !each.id.empty ( ) && !each.name.empty ( ) && each.flow == flow && each.channels > 0 && each.channels <= 64 && each.sample_rate >= 8000 && each.sample_rate <= 768000;
			preferred += each.preferred ? 1 : 0;

			for ( int32_t k = 0; k < i; k++ )
				distinct = distinct && found [ k ].id != each.id;

		}

		report.expect ( described, "every device has an id, a name, channels and a sample rate" );
		report.expect ( distinct, "no device is listed twice" );
		report.expect ( preferred <= 1, "at most one device is the preferred one" );

	}

}

void tests::sound_output_asks_for_frames_while_running ( check& report ) {

	stock::list < os::sound_device_facts > found;
	sound_tally tally;

	if ( !os::sound_devices ( os::sound_flow::OUTPUT, found ) || found.empty ( ) ) {

		sound_skipped ( "sound_output_asks_for_frames_while_running", "no sound output device" );

		return;

	}

	os::sound_stream* stream = os::sound_open_output ( nullptr, 0, sound_feed_silence, &tally );

	if ( !report.expect ( stream != nullptr, "the preferred output opens" ) )
		return;

	os::sound_stream_facts facts = os::sound_facts ( stream );

	tally.channels = facts.channels;
	report.expect ( facts.channels > 0 && facts.sample_rate >= 8000, "the stream has a format" );
	report.expect ( facts.period_frames > 0 && facts.buffer_frames >= facts.period_frames, "the buffer holds at least one period" );
	report.same ( facts.queue_frames, facts.buffer_frames, "a stream opened with no wish keeps its whole buffer waiting" );
	report.expect ( !facts.running && facts.frames_done == 0, "nothing is asked for before the stream starts" );
	report.expect ( os::sound_start ( stream ), "the stream starts" );
	report.expect ( os::sound_start ( stream ), "starting a running stream is fine" );
	os::clock_rest ( 200000000 );
	os::sound_stop ( stream );

	int64_t first = tally.frames.load ( );

	facts = os::sound_facts ( stream );
	report.expect ( first > 0, "frames were asked for while it ran" );
	report.expect ( first <= facts.sample_rate * 2ll, "and not more than two seconds of them" );
	report.same ( facts.frames_done, first, "the stream counted the same frames" );
	report.same ( tally.odd.load ( ), 0, "every request had frames and the stream's channel count" );
	report.expect ( !facts.running, "a stopped stream says so" );
	report.expect ( os::sound_latency ( stream ) > 0 && os::sound_latency ( stream ) < 2000000000, "the latency is more than nothing and less than two seconds" );

	stock::writer line;
	const os::sound_device_facts* shown = &found [ 0 ];

	for ( const os::sound_device_facts& each : found )
		if ( each.preferred )
			shown = &each;

	line.add ( "  " ).add ( shown->name ).add ( ": " ).number ( facts.channels ).add ( " channels at " ).number ( facts.sample_rate ).add ( " Hz, periods of " ).number ( facts.period_frames ).add ( " frames in a buffer of " ).number ( facts.buffer_frames ).add ( ", " ).fixed ( static_cast < double > ( os::sound_latency ( stream ) ) / 1000000.0, 1 ).add ( " ms latency\n" );
	os::console_write ( line.get ( ), line.size ( ) );
	os::clock_rest ( 40000000 );
	report.same ( tally.frames.load ( ), first, "nothing is asked for after the stream stops" );
	report.expect ( os::sound_start ( stream ), "the stream starts again" );
	os::clock_rest ( 60000000 );
	report.expect ( tally.frames.load ( ) > first, "and asks for frames again" );
	report.same ( os::sound_notices ( stream ) & SOUND_NOTICE_REMOVED, 0, "the device was not reported removed" );
	os::sound_close ( stream );
	stream = os::sound_open_output ( nullptr, 1, sound_feed_silence, &tally );
	facts = os::sound_facts ( stream );
	report.expect ( stream != nullptr && facts.queue_frames == facts.period_frames, "a stream asked for the shortest period keeps one period waiting" );
	os::sound_close ( stream );

}

void tests::sound_input_hears_a_loopback_while_running ( check& report ) {

	stock::list < os::sound_device_facts > found;
	const os::sound_device_facts* loop = nullptr;
	sound_tally tally;

	if ( !os::sound_devices ( os::sound_flow::INPUT, found ) ) {

		sound_skipped ( "sound_input_hears_a_loopback_while_running", "the sound system is not available" );

		return;

	}

	for ( const os::sound_device_facts& each : found )
		if ( each.loopback && !loop )
			loop = &each;

	if ( !loop ) {

		sound_skipped ( "sound_input_hears_a_loopback_while_running", "no input hears an output back, and the test never opens a microphone" );

		return;

	}

	os::sound_stream* stream = os::sound_open_input ( loop->id.get ( ), 0, sound_count_heard, &tally );

	if ( !report.expect ( stream != nullptr, "an output's loopback opens as an input" ) )
		return;

	os::sound_stream_facts facts = os::sound_facts ( stream );

	tally.channels = facts.channels;
	report.expect ( facts.flow == os::sound_flow::INPUT && facts.channels > 0 && facts.sample_rate >= 8000, "the input has a format" );
	report.expect ( facts.period_frames > 0 && facts.buffer_frames >= facts.period_frames, "and a buffer of at least one period" );
	report.expect ( !facts.running && tally.frames.load ( ) == 0, "nothing arrives before the input starts" );
	report.expect ( os::sound_start ( stream ), "the input starts" );

	int64_t until = os::clock_now ( ) + 2000000000ll;

	while ( tally.frames.load ( ) == 0 && os::clock_now ( ) < until )
		os::clock_rest ( 10000000 );

	os::sound_stop ( stream );

	int64_t heard = tally.frames.load ( );

	facts = os::sound_facts ( stream );
	report.expect ( heard > 0, "frames arrive while it runs" );
	report.same ( facts.frames_done, heard, "the stream counted the same frames" );
	report.same ( tally.odd.load ( ), 0, "every delivery had frames and the stream's channel count" );
	os::clock_rest ( 40000000 );
	report.same ( tally.frames.load ( ), heard, "nothing arrives after the input stops" );
	report.same ( os::sound_notices ( stream ) & SOUND_NOTICE_REMOVED, 0, "the device was not reported removed" );
	os::sound_close ( stream );

}

void tests::sound_streams_play_to_a_null_server ( check& report ) {

	stock::text folder;
	sound_tally tally;
	sound_tally heard;
	stock::list < os::sound_device_facts > outputs;
	stock::list < os::sound_device_facts > inputs;

	if ( !report.expect ( os::folder_temp_make ( "lathe-sound-test", folder ) == os::file_error::NONE, "a scratch folder is made in the temp folder" ) )
		return;

	if ( !os::sound_null_start ( folder ) ) {

		os::folder_remove_tree ( folder );
		sound_skipped ( "sound_streams_play_to_a_null_server", "Lathe's silent sound server speaks the PulseAudio protocol, which only the Linux sound layer uses" );

		return;

	}

	report.expect ( os::sound_devices ( os::sound_flow::OUTPUT, outputs ) && outputs.count ( ) == 1 && outputs [ 0 ].preferred && outputs [ 0 ].channels == 2 && outputs [ 0 ].sample_rate == 48000, "while the silent server runs it is the only output" );
	report.expect ( os::sound_devices ( os::sound_flow::INPUT, inputs ) && inputs.count ( ) == 1 && inputs [ 0 ].loopback, "and its loopback the only input" );

	os::sound_stream* stream = os::sound_open_output ( nullptr, 0, sound_feed_silence, &tally );

	if ( report.expect ( stream != nullptr, "the preferred output opens on it" ) ) {

		os::sound_stream_facts facts = os::sound_facts ( stream );

		tally.channels = facts.channels;
		report.expect ( facts.channels == 2 && facts.sample_rate == 48000 && facts.period_frames == 480 && facts.buffer_frames == 1920 && facts.queue_frames == 1920, "with 10 ms periods and four of them waiting" );
		report.expect ( os::sound_start ( stream ), "the stream starts" );
		os::clock_rest ( 150000000 );
		os::sound_stop ( stream );

		int64_t asked = tally.frames.load ( );

		report.expect ( asked >= 1920 && asked <= 48000, "frames were asked for as the server played them" );
		report.same ( os::sound_null_heard ( ), asked, "every frame asked for reached the server" );
		report.same ( os::sound_null_loud ( ), 0, "and all of it was silence" );
		report.same ( tally.odd.load ( ), 0, "every request had frames and two channels" );
		report.expect ( os::sound_latency ( stream ) > 0 && os::sound_latency ( stream ) < 1000000000, "the latency is measured" );
		os::sound_close ( stream );

	}

	stream = os::sound_open_output ( outputs.empty ( ) ? "" : outputs [ 0 ].id.get ( ), 1, sound_feed_silence, &tally );

	os::sound_stream_facts shortest = os::sound_facts ( stream );

	report.expect ( stream != nullptr && shortest.queue_frames == shortest.period_frames && shortest.period_frames < 480, "an output named by its id and asked for the shortest period keeps one short period waiting" );
	os::sound_close ( stream );
	report.expect ( os::sound_open_output ( "lathe-no-such-device", 0, sound_feed_silence, &tally ) == nullptr, "an output the server does not have does not open" );

	stream = os::sound_open_input ( inputs.empty ( ) ? "" : inputs [ 0 ].id.get ( ), 0, sound_count_heard, &heard );

	if ( report.expect ( stream != nullptr, "the loopback opens as an input" ) ) {

		heard.channels = os::sound_facts ( stream ).channels;
		report.expect ( os::sound_start ( stream ), "the input starts" );

		int64_t until = os::clock_now ( ) + 2000000000ll;

		while ( heard.frames.load ( ) < 960 && os::clock_now ( ) < until )
			os::clock_rest ( 5000000 );

		os::sound_stop ( stream );
		report.expect ( heard.frames.load ( ) >= 960 && heard.frames.load ( ) <= os::sound_null_recorded ( ), "the frames the server records arrive" );
		report.same ( heard.odd.load ( ), 0, "with two channels each time" );
		report.same ( os::sound_facts ( stream ).frames_done, heard.frames.load ( ), "and the stream counted the same frames" );
		os::sound_close ( stream );

	}

	os::sound_null_stop ( );
	report.same ( os::sound_null_heard ( ), 0, "a stopped server counts nothing" );
	report.expect ( os::folder_remove_tree ( folder ) == os::file_error::NONE, "the scratch folder is removed" );

}

void tests::sound_open_refuses_unknown_devices ( check& report ) {

	sound_tally tally;
	os::sound_stream_facts facts = os::sound_facts ( nullptr );

	report.expect ( os::sound_open_output ( "lathe-no-such-device", 0, sound_feed_silence, &tally ) == nullptr, "an unknown output id does not open" );
	report.expect ( os::sound_open_output ( nullptr, 0, nullptr, nullptr ) == nullptr, "an output with nothing to ask does not open" );
	report.expect ( os::sound_open_input ( nullptr, 0, nullptr, nullptr ) == nullptr, "an input with nowhere to send frames does not open" );
	report.expect ( !os::sound_start ( nullptr ), "no stream does not start" );
	report.expect ( facts.channels == 0 && facts.frames_done == 0 && !facts.running, "no stream has no facts" );
	report.same ( os::sound_latency ( nullptr ), 0, "no stream has no latency" );
	report.same ( os::sound_notices ( nullptr ), 0, "no stream has no notices" );
	os::sound_stop ( nullptr );
	os::sound_close ( nullptr );
	report.same ( tally.calls.load ( ), 0, "nothing was ever asked for" );

}

void tests::sound_tests ( suite& into ) {

	into.add ( "sound_devices_list_with_names_and_formats", sound_devices_list_with_names_and_formats );
	into.add ( "sound_output_asks_for_frames_while_running", sound_output_asks_for_frames_while_running );
	into.add ( "sound_input_hears_a_loopback_while_running", sound_input_hears_a_loopback_while_running );
	into.add ( "sound_streams_play_to_a_null_server", sound_streams_play_to_a_null_server );
	into.add ( "sound_open_refuses_unknown_devices", sound_open_refuses_unknown_devices );

}