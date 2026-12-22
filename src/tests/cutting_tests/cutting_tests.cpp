#include "tests/cutting_tests/cutting_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/toning_tests/toning_tests.h"
#include "content/cooking/serving/serving.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "play/music/music.h"
#include "sound/formats/reading/reading.h"
#include "sound/formats/wav/wav.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/views/wave/wave.h"

void tests::cutting_wave ( const mixing_bench& made, bool level ) {

	sound::clip tone;
	stock::list < uint8_t > bytes;

	tone.make ( 1, CUTTING_RATE, CUTTING_FRAMES );

	for ( int32_t i = 0; i < tone.frames; i++ )
		tone.samples [ i ] = level ? 0.5f : 0.5f * stock::sin ( ( static_cast < float > ( i ) + 0.5f ) * 2.0f * stock::pi_float / 80.0f );

	sound::wav_write ( tone, sound::wav_kind::FLOAT_32, bytes );
	os::file_save ( stock::path_join ( made.root, "hum.wav" ), bytes );

}

bool tests::cutting_heard ( const mixing_bench& made, sound::clip& out ) {

	stock::list < uint8_t > bytes;
	stock::text why;

	return content::mounting_load ( stock::path_join ( made.root, "hum.wav" ), bytes ) == os::file_error::NONE && sound::reading_clip ( bytes.data ( ), bytes.count ( ), out, why );

}

stock::text tests::cutting_side ( const mixing_bench& made ) {

	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( made.root, "hum.wav.asset" ), bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

void tests::cutting_picture ( const mixing_bench& made, float& x, float& y, float& width, float& height ) {

	for ( const gui::node& one : made.made.ui.nodes ) {

		if ( one.kind != gui::node_kind::VIEWPORT || one.draw != workshop::views_wave_draw )
			continue;

		x = one.x;
		y = one.y;
		width = one.width;
		height = one.height;

	}

}

void tests::cutting_shapes_a_sound_beside_its_file ( check& report ) {

	mixing_bench made;
	content::serving_hold served;
	sound::clip heard;
	sound::stream_source music;
	stock::list < uint8_t > before;
	stock::list < uint8_t > after;
	stock::text why;

	if ( !mixing_bench_open ( report, made, nullptr ) )
		return;

	cutting_wave ( made, true );
	os::file_load ( stock::path_join ( made.root, "hum.wav" ), before );
	served.open ( made.root );

	workshop::action_result done = workshop::actions_command ( made.registry, made.at, "sound_cut path=hum.wav start=0.02 end=0.1 fade_in=0.01 fade_out=0.02 gain=-6.0206 loop_start=0.03 loop_end=0.05" );

	report.expect ( done.fine && done.message == "cut hum.wav to 0.080 seconds", done.message.get ( ) );

	if ( !report.expect ( cutting_heard ( made, heard ) && heard.frames == 640 && heard.sample_rate == CUTTING_RATE, "640 of 1000 frames are left" ) )
		return;

	report.expect ( heard.samples [ 0 ] == 0.0f && stock::abs ( heard.samples [ 40 ] - 0.125f ) < 0.0001f && stock::abs ( heard.samples [ 80 ] - 0.25f ) < 0.0001f, "it rises from silence over 80 frames to half its level" );
	report.expect ( stock::abs ( heard.samples [ 479 ] - 0.25f ) < 0.0001f && stock::abs ( heard.samples [ 560 ] - 0.125f ) < 0.0001f && stock::abs ( heard.samples [ 639 ] - 0.25f / 160.0f ) < 0.0001f, "and falls to silence over its last 160" );
	report.expect ( heard.loop_start == 80 && heard.loop_end == 240, "its loop stays on the same sound" );
	report.expect ( play::music_open ( music, stock::path_join ( made.root, "hum.wav" ), false, why ) && music.frames == 640, "as music it is cut the same" );
	sound::stream_close ( music );
	workshop::actions_command ( made.registry, made.at, "import_set files=hum.wav name=level value=yes" );
	report.expect ( cutting_heard ( made, heard ) && stock::abs ( heard.samples [ 200 ] - 0.8912509f * 0.5f ) < 0.0001f, "a sound raised to full level is then turned by its gain" );
	workshop::actions_command ( made.registry, made.at, "import_set files=hum.wav name=loop value=none" );
	report.expect ( cutting_heard ( made, heard ) && !heard.has_loop ( ), "no loop wins over the marks" );
	workshop::actions_command ( made.registry, made.at, "sound_cut path=hum.wav loop_end=0.06" );
	report.expect ( cutting_heard ( made, heard ) && heard.loop_start == 80 && heard.loop_end == 320, "until a loop is marked again" );
	os::file_load ( stock::path_join ( made.root, "hum.wav" ), after );
	report.expect ( after.count ( ) == before.count ( ) && stock::bytes_compare ( after.data ( ), before.data ( ), before.count ( ) ) == 0, "the file itself is never changed" );
	served.close ( );
	mixing_bench_close ( made );

}

void tests::cutting_actions_edit_snap_and_undo ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, nullptr ) )
		return;

	cutting_wave ( made, false );
	workshop::actions_command ( made.registry, made.at, "sound_cut path=hum.wav start=0.0123 quiet=true" );
	report.expect ( cutting_side ( made ).find ( "start \"0.01\"" ) > 0, cutting_side ( made ).get ( ) );

	stock::text first = cutting_side ( made );

	workshop::actions_command ( made.registry, made.at, "sound_cut path=hum.wav end=0.1 fade_out=0.5" );
	report.expect ( cutting_side ( made ).find ( "fade_out \"0.09\"" ) > 0, "a fade is no longer than what is kept" );
	workshop::actions_command ( made.registry, made.at, "sound_cut path=hum.wav end=none" );
	report.expect ( cutting_side ( made ).find ( "end \"" ) < 0, "none takes a value out" );
	workshop::actions_command ( made.registry, made.at, "edit_undo" );
	workshop::actions_command ( made.registry, made.at, "edit_undo" );
	report.expect ( cutting_side ( made ) == first, "two undos bring back the first cut" );
	workshop::actions_command ( made.registry, made.at, "sound_cut_clear path=hum.wav" );
	report.expect ( cutting_side ( made ).find ( "start" ) < 0, "a cleared sound plays whole" );
	workshop::actions_command ( made.registry, made.at, "edit_undo" );
	report.expect ( cutting_side ( made ) == first, "and that is undone too" );
	mixing_bench_close ( made );

}

void tests::cutting_actions_refuse_what_cannot_be ( check& report ) {

	mixing_bench made;
	const char* lines [ 7 ] [ 2 ] = {
		{ "sound_cut path=none.wav start=1", "there is no sound file none.wav" },
		{ "sound_cut path=main.mixer start=1", "there is no sound file main.mixer" },
		{ "sound_cut path=hum.wav start=2", "a sound starts before its end; this one is 0.125 seconds long" },
		{ "sound_cut path=hum.wav start=0.05 end=0.04", "a sound starts before its end; this one is 0.125 seconds long" },
		{ "sound_cut path=hum.wav loop_start=0.06 loop_end=0.05", "a loop ends after it starts, inside what is kept" },
		{ "sound_cut path=hum.wav gain=40", "gain is from -60 to 24 decibels" },
		{ "sound_cut path=hum.wav fade_in=soon", "fade_in is a number of seconds from the start of the file" }
	};

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\n" ) )
		return;

	cutting_wave ( made, false );

	for ( const auto& line : lines ) {

		workshop::action_result done = workshop::actions_command ( made.registry, made.at, line [ 0 ] );

		report.expect ( !done.fine && done.message == line [ 1 ], done.message.get ( ) );

	}

	report.expect ( made.bench.doc.at == 0, "nothing was written to undo" );
	mixing_bench_close ( made );

}

void tests::cutting_view_drags_its_marks ( check& report ) {

	mixing_bench made;
	float x = 0.0f;
	float y = 0.0f;
	float width = 0.0f;
	float height = 0.0f;

	if ( !mixing_bench_open ( report, made, nullptr ) )
		return;

	cutting_wave ( made, false );
	workshop::shell_act ( made.made, "sound_show path=hum.wav" );
	toning_show ( made, 1920.0f, 1080.0f, workshop::dock_view::WAVE );
	cutting_picture ( made, x, y, width, height );

	const content::sound_cut& cut = made.made.cutting.file;
	float middle = y + height * 0.5f;
	double pixel = 0.125 / static_cast < double > ( width );

	if ( !report.expect ( width > 400.0f && made.made.cutting.ready, "the sound is shown" ) )
		return;

	toning_drag ( made, x + 1.0f, middle, x + width * 0.2f, middle );
	report.expect ( stock::abs ( cut.start - 0.025 ) < pixel * 1.5 && cut.end == 0.0, "the left edge is dragged to a fifth" );
	toning_drag ( made, x + width - 1.0f, middle, x + width * 0.8f, middle );
	report.expect ( stock::abs ( cut.end - 0.1 ) < pixel * 1.5, "the right edge to four fifths" );
	toning_drag ( made, x + width * 0.2f + 2.0f, y + WAVE_RULER + 4.0f, x + width * 0.4f, y + WAVE_RULER + 4.0f );
	report.expect ( stock::abs ( cut.fade_in - 0.025 ) < pixel * 2.5 && stock::abs ( cut.start - 0.025 ) < pixel * 1.5, "its top corner pulls a fade" );
	toning_drag ( made, x + width * 0.5f, y + height - WAVE_LOOPS * 0.5f, x + width * 0.7f, y + height - WAVE_LOOPS * 0.5f );
	report.expect ( stock::abs ( cut.loop_start - 0.0625 ) < pixel * 1.5 && stock::abs ( cut.loop_end - 0.0875 ) < pixel * 1.5, "a drag along the bottom marks a loop" );
	toning_drag ( made, x + width * 0.7f, y + height - WAVE_LOOPS * 0.5f, x + width * 0.6f, y + height - WAVE_LOOPS * 0.5f );
	report.expect ( stock::abs ( cut.loop_end - 0.075 ) < pixel * 1.5, "whose end is dragged on its own" );
	mixing_click ( made, shell_field ( made.made, "0.0" ) );
	mixing_type ( made, "-6" );
	report.expect ( cut.gain == -6.0, cutting_side ( made ).get ( ) );
	report.same ( made.bench.doc.at, 6, "each is one step" );

	for ( int32_t i = 0; i < 6; i++ )
		workshop::shell_act ( made.made, "edit_undo" );

	toning_show ( made, 1920.0f, 1080.0f, workshop::dock_view::WAVE );
	report.expect ( content::cuts_words ( cut ).empty ( ), "and six undos take all of it back" );

	gui::pointer_state wheel;

	wheel.x = x + width * 0.25f;
	wheel.y = middle;
	wheel.inside = true;
	wheel.wheel = 3.0f;
	workshop::shell_frame ( made.made, 1920.0f, 1080.0f, wheel );
	report.expect ( stock::abs ( made.made.cutting.across - 0.125 * 0.512 ) < 1.0e-9 && stock::abs ( made.made.cutting.first + made.made.cutting.across * 0.25 - 0.03125 ) < pixel, "the wheel zooms around the pointer" );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::SELECTABLE, "Fit" ) );
	report.expect ( made.made.cutting.first == 0.0 && made.made.cutting.across == 0.125, "Fit shows all of it again" );
	mixing_bench_close ( made );

}

void tests::cutting_view_measures_up ( check& report ) {

	mixing_bench made;
	const float sizes [ 2 ] [ 2 ] = { { 1920.0f, 1080.0f }, { 1100.0f, 700.0f } };

	if ( !mixing_bench_open ( report, made, nullptr ) )
		return;

	cutting_wave ( made, false );
	workshop::shell_act ( made.made, "sound_show path=hum.wav" );

	for ( int32_t looped = 0; looped < 2; looped++ ) {

		if ( looped )
			workshop::shell_act ( made.made, "sound_cut path=hum.wav start=0.01 end=0.11 loop_start=0.02 loop_end=0.1 gain=9" );

		for ( const auto& size : sizes ) {

			stock::writer said;
			int32_t off = 0;
			int32_t rows = 0;

			toning_show ( made, size [ 0 ], size [ 1 ], workshop::dock_view::WAVE );

			int32_t notes = shell_audit_notes ( made.made, size [ 0 ], size [ 1 ], said );

			report.same ( notes, 0, said.empty ( ) ? "nothing is cut, overlaps or spills" : said.get ( ) );
			toning_rows ( made, rows, off );
			report.expect ( rows >= 5 && off == 0, stock::writer ( ).number ( rows ).add ( " fields are one control tall and centered on their rows" ).take ( ).get ( ) );

		}

	}

	report.expect ( made.made.cutting.loudest > 1.4f && made.made.cutting.loudest < 1.42f, "the loudest sample is 0.5 turned up 9 dB" );
	mixing_bench_close ( made );

}

void tests::cutting_tests ( suite& into ) {

	into.add ( "cutting_shapes_a_sound_beside_its_file", cutting_shapes_a_sound_beside_its_file );
	into.add ( "cutting_actions_edit_snap_and_undo", cutting_actions_edit_snap_and_undo );
	into.add ( "cutting_actions_refuse_what_cannot_be", cutting_actions_refuse_what_cannot_be );
	into.add ( "cutting_view_drags_its_marks", cutting_view_drags_its_marks );
	into.add ( "cutting_view_measures_up", cutting_view_measures_up );

}