#include "tests/sound_tests/sound_tests.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "os/devices/sound_device/sound_device.h"

void tests::sound_feed_silence ( void* given, float* frames, int32_t frame_count, int32_t channels ) {

	sound_tally* tally = static_cast < sound_tally* > ( given );

	if ( !frames || frame_count <= 0 || channels != tally->channels )
		tally->odd.add ( 1 );
	else
		stock::bytes_zero ( frames, static_cast < int64_t > ( frame_count ) * channels * sizeof ( float ) );

	tally->frames.add ( frame_count );
	tally->calls.add ( 1 );

}

void tests::sound_skipped ( const char* test, const char* why ) {

	stock::writer line;

	line.add ( "  " ).add ( test ).add ( " skipped: " ).add ( why ).letter ( '\n' );
	os::console_write ( line.get ( ), line.size ( ) );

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
	into.add ( "sound_open_refuses_unknown_devices", sound_open_refuses_unknown_devices );

}