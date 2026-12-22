#include "tests/outputs_tests/outputs_tests.h"
#include "tests/desk_tests/desk_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/mixing_tests/mixing_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "sound/outputs/outlet/outlet.h"
#include "sound/outputs/speakers/speakers.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::outputs_place_a_direction_on_the_speakers ( check& report ) {

	const sound::speaker_layout& five = *sound::speakers_named ( "5.1" );
	const sound::speaker_layout& seven = *sound::speakers_named ( "7.1" );
	const sound::speaker_layout& high = *sound::speakers_named ( "7.1.4" );
	float gains [ SPEAKERS_MOST ] = { };

	sound::speakers_place ( five, { 0.0f, 0.0f, -1.0f }, gains );
	report.expect ( stock::abs ( gains [ 2 ] - 1.0f ) < 1e-6f && gains [ 0 ] < 1e-3f && gains [ 1 ] < 1e-3f, "straight ahead is the center speaker" );
	sound::speakers_place ( five, { 0.258819f, 0.0f, -0.965926f }, gains );
	report.expect ( stock::abs ( gains [ 2 ] - 0.70711f ) < 1e-4f && stock::abs ( gains [ 1 ] - 0.70711f ) < 1e-4f, "15 degrees to the right is halfway from the center to the right speaker at 30" );
	sound::speakers_place ( seven, { 1.0f, 0.0f, 0.0f }, gains );
	report.close ( gains [ 7 ], 1.0, 1e-5, "due right is the right side speaker of 7.1" );
	sound::speakers_place ( seven, { 0.0f, 0.0f, 1.0f }, gains );
	report.expect ( stock::abs ( gains [ 4 ] - 0.70711f ) < 1e-4f && stock::abs ( gains [ 5 ] - 0.70711f ) < 1e-4f, "behind is both back speakers" );
	sound::speakers_place ( high, { 0.0f, 1.0f, 0.0f }, gains );
	report.expect ( stock::abs ( gains [ 8 ] - 0.5f ) < 1e-5f && stock::abs ( gains [ 11 ] - 0.5f ) < 1e-5f && gains [ 2 ] < 1e-3f, "straight up is all four top speakers alike" );
	sound::speakers_place ( high, { 0.5f, 0.707107f, -0.5f }, gains );
	report.close ( gains [ 9 ], 1.0, 1e-3, "45 degrees up and to the right is the front right top speaker" );
	sound::speakers_place ( five, stock::vector3 ( ), gains );
	report.expect ( stock::abs ( gains [ 0 ] - 0.44721f ) < 1e-4f && stock::abs ( gains [ 5 ] - 0.44721f ) < 1e-4f && gains [ 3 ] == 0.0f, "a sound at the listener is in every speaker but the low one" );

	const sound::speaker_layout* layouts [ 3 ] = { &five, &seven, &high };
	float worst = 0.0f;

	for ( const sound::speaker_layout* one : layouts ) {

		for ( int32_t i = 0; i < 720; i++ ) {

			float angle = stock::radians ( static_cast < float > ( i ) * 0.5f );
			float up = stock::sin ( static_cast < float > ( i ) * 0.37f );
			float flat = stock::sqrt ( 1.0f - up * up );
			float sum = 0.0f;

			sound::speakers_place ( *one, { flat * stock::sin ( angle ), up, -flat * stock::cos ( angle ) }, gains );

			for ( int32_t c = 0; c < one->channels; c++ )
				sum += gains [ c ] * gains [ c ];

			worst = stock::max ( worst, stock::abs ( sum - 1.0f ) );

		}

	}

	report.expect ( worst < 1e-5f, stock::writer ( ).add ( "the power is the same from every direction, within " ).real ( worst ).take ( ).get ( ) );

}

void tests::outputs_fold_onto_other_speakers ( check& report ) {

	float gains [ SPEAKERS_MOST * SPEAKERS_MOST ] = { };

	sound::speakers_fold ( 6, 2, gains );
	report.expect ( gains [ 0 ] == 1.0f && gains [ 1 ] == 0.0f && gains [ 3 ] == 1.0f, "the front speakers of 5.1 are the two of stereo" );
	report.expect ( stock::abs ( gains [ 4 ] - 0.70711f ) < 1e-4f && stock::abs ( gains [ 5 ] - 0.70711f ) < 1e-4f, "its center is 3 dB down in both" );
	report.expect ( gains [ 6 ] == 0.0f && gains [ 7 ] == 0.0f && stock::abs ( gains [ 8 ] - 0.70711f ) < 1e-4f && gains [ 9 ] == 0.0f, "the low channel is left out and the back ones are 3 dB down on their side" );
	sound::speakers_fold ( 2, 6, gains );
	report.expect ( gains [ 0 ] == 1.0f && gains [ 7 ] == 1.0f && gains [ 2 ] == 0.0f && gains [ 4 ] == 0.0f, "stereo on 5.1 comes from the front two" );
	sound::speakers_fold ( 8, 6, gains );
	report.expect ( gains [ 3 * 6 + 3 ] == 1.0f && gains [ 4 * 6 + 4 ] == 1.0f && gains [ 5 * 6 + 5 ] == 1.0f, "7.1 on 5.1 keeps its low channel and its back" );

	float front = gains [ 6 * 6 ];
	float back = gains [ 6 * 6 + 4 ];

	report.expect ( front > 0.1f && back > front && stock::abs ( front * front + back * back - 1.0f ) < 1e-5f, "and its left side, 60 degrees from the front and 20 from the back, is shared by both, nearer the back" );
	sound::speakers_fold ( 12, 8, gains );
	report.expect ( gains [ 7 * 8 + 7 ] == 1.0f && stock::abs ( gains [ 8 * 8 ] * gains [ 8 * 8 ] + gains [ 8 * 8 + 6 ] * gains [ 8 * 8 + 6 ] - 1.0f ) < 1e-5f, "a top speaker folds onto the ones under it" );

}

void tests::outputs_place_voices_and_move_them ( check& report ) {

	sound::mixer mix;
	sound::clip level;
	sound::voice_settings how;
	sound_take out ( 8, 1024 );

	mix.start ( sound_plain_settings ( 8, 48000 ) );
	sound_fill_level ( level, 48000, 48000, 0.5f );
	how.placed = true;
	how.toward = { 1.0f, 0.0f, 0.0f };

	sound::voice_id voice = mix.play ( level, how );

	mix.mix_planes ( out.planes, 1024 );
	report.expect ( stock::abs ( out.planes [ 7 ] [ 900 ] - 0.5f ) < 1e-4f && stock::abs ( out.planes [ 1 ] [ 900 ] ) < 1e-4f && stock::abs ( out.planes [ 2 ] [ 900 ] ) < 1e-4f, "a voice to the right plays from the right side speaker alone" );
	mix.set_place ( voice, { -1.0f, 0.0f, 0.0f } );
	mix.mix_planes ( out.planes, 1024 );
	report.expect ( stock::abs ( out.planes [ 6 ] [ 900 ] - 0.5f ) < 1e-4f && stock::abs ( out.planes [ 7 ] [ 900 ] ) < 1e-4f, "moved to the left it plays from the left one" );

	float step = 0.0f;

	for ( int32_t i = 1; i < 1024; i++ )
		step = stock::max ( step, stock::abs ( out.planes [ 6 ] [ i ] - out.planes [ 6 ] [ i - 1 ] ) );

	report.expect ( step < 0.01f, stock::writer ( ).add ( "and gets there without a step, " ).real ( step ).add ( " at most from one sample to the next" ).take ( ).get ( ) );
	mix.finish ( );

}

void tests::outputs_change_device_without_a_break ( check& report ) {

	sound::mixer mix;
	sound::clip tone;
	sound::voice_settings how;
	sound::outlet out;
	stock::list < float > heard;
	const int32_t chunks [ 5 ] = { 441, 1, 1000, 37, 2931 };

	mix.start ( sound_plain_settings ( 2, 48000 ) );
	sound_fill_tone ( tone, 48000, 48000, 480.0, 0.5f );
	how.pan = -1.0f;
	how.looping = true;
	mix.play ( tone, how );
	heard.resize ( 4800 * 2 );
	report.expect ( out.make ( mix, 2, 48000 ) && out.plain, "a device like the mix gets it as it is" );
	out.fill ( heard.data ( ), 4800 );
	report.expect ( mix.now ( ) == 4800, "frame for frame" );
	report.expect ( out.make ( mix, 6, 44100 ) && !out.plain, "a device with six speakers at 44.1 kHz takes over" );
	heard.resize ( 4410 * 6 );

	int32_t at = 0;

	for ( int32_t count : chunks ) {

		out.fill ( heard.data ( ) + at * 6, count );
		at += count;

	}

	float off = 0.0f;
	float others = 0.0f;

	for ( int32_t i = 32; i < at; i++ ) {

		off = stock::max ( off, stock::abs ( heard [ i * 6 ] - 0.5f * static_cast < float > ( stock::sin ( 2.0 * stock::pi * 480.0 * static_cast < double > ( i ) / 44100.0 ) ) ) );

		for ( int32_t c = 1; c < 6; c++ )
			others = stock::max ( others, stock::abs ( heard [ i * 6 + c ] ) );

	}

	report.same ( at, 4410, "a tenth of a second is asked for in uneven pieces" );
	report.expect ( off < 0.001f, stock::writer ( ).add ( "the tone goes on where it was, off by " ).real ( off ).add ( " at most from the same tone at the new rate" ).take ( ).get ( ) );
	report.expect ( others == 0.0f, "from the front left speaker alone" );
	report.expect ( mix.now ( ) >= 9600 && mix.now ( ) < 9600 + 64, "having mixed a tenth of a second and the few frames the filter looks ahead" );
	mix.finish ( );
	mix.start ( sound_plain_settings ( 6, 48000 ) );
	sound_fill_level ( tone, 48000, 48000, 0.9f );

	float full [ 6 ] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };

	mix.play_matrix ( tone, sound::voice_settings ( ), full );
	out.make ( mix, 2, 48000 );
	heard.resize ( 9600 * 2 );
	out.fill ( heard.data ( ), 9600 );

	float most = 0.0f;

	for ( float one : heard )
		most = stock::max ( most, stock::abs ( one ) );

	report.expect ( most <= 1.0001f && heard [ 9000 ] > 0.99f, stock::writer ( ).add ( "six full speakers folded onto two add up to 2.2 and are held to full scale: " ).real ( most ).take ( ).get ( ) );
	mix.finish ( );

}

void tests::outputs_mix_a_game_for_its_speakers ( check& report ) {

	sound::desk made;
	stock::text why;
	stock::text root;

	report.expect ( desk_from ( "lathe mixer 1\noutput speakers \"7.1.4\" stays\n", made, why ) && made.speakers == "7.1.4" && made.stays && sound::desk_text ( made ) == "lathe mixer 1\noutput speakers \"7.1.4\" stays\n", why.empty ( ) ? "the mixer file names the speakers and whether the sound stays" : why.get ( ) );
	report.expect ( !desk_from ( "lathe mixer 1\noutput speakers \"9.9\"\n", made, why ) && why == "line 2: speakers is \"mono\", \"stereo\", \"headphones\", \"quad\", \"5.1\", \"7.1\" or \"7.1.4\"", why.get ( ) );

	if ( !report.expect ( os::folder_temp_make ( "lathe-outputs", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	hearing_tone_file ( stock::path_join ( root, "tone.wav" ) );
	hearing_write ( stock::path_join ( root, "game.mixer" ), "lathe mixer 1\noutput speakers \"7.1\"\n" );

	world::world game;
	play::hearing_state state;
	lathe::sound_request ask;
	sound_take out ( 8, 4800 );

	world::world_start ( game );
	state.root = root;
	state.mixer_file = stock::path_join ( root, "game.mixer" );
	play::hearing_start ( state, false );
	report.same ( state.mixer.settings.channels, 8, "a game mixed for 7.1 mixes eight channels" );
	ask.act = lathe::sound_act::PLAY_AT;
	ask.name = "tone.wav";
	ask.place = { 0.0, 0.0, 5.0 };
	ask.near = 10.0f;
	ask.far = 100.0f;
	report.expect ( play::hearing_ask ( state, ask ), "a sound plays behind the listener" );
	play::hearing_update ( state, game );
	state.mixer.mix_planes ( out.planes, 4800 );

	float energy [ 8 ] = { };

	for ( int32_t c = 0; c < 8; c++ )
		for ( int32_t i = 960; i < 4800; i++ )
			energy [ c ] += out.planes [ c ] [ i ] * out.planes [ c ] [ i ];

	report.expect ( stock::abs ( energy [ 4 ] - 240.0f ) < 3.0f && stock::abs ( energy [ 5 ] - energy [ 4 ] ) < 0.1f, stock::writer ( ).add ( "half its power, 240 of 480, comes from each back speaker: " ).real ( energy [ 4 ] ).take ( ).get ( ) );
	report.expect ( energy [ 0 ] + energy [ 1 ] + energy [ 2 ] + energy [ 3 ] + energy [ 6 ] + energy [ 7 ] < 0.01f, "and nothing from the others" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::outputs_follow_the_system ( check& report ) {

	stock::text folder;
	play::hearing_state state;

	if ( !report.expect ( os::folder_temp_make ( "lathe-follow", folder ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	if ( !os::sound_null_start ( folder ) ) {

		os::folder_remove_tree ( folder );
		skip_now ( "Lathe's silent sound server speaks the PulseAudio protocol, which only the Linux sound layer uses" );

		return;

	}

	report.expect ( play::hearing_start ( state, true ) && state.stream != nullptr, "the game plays into the silent server" );
	os::clock_rest ( 100000000 );

	int64_t before = state.mixer.now ( );

	os::sound_null_stop ( );
	report.expect ( before > 0 && os::sound_null_start ( folder ), "its device goes away and another comes" );

	int64_t until = os::clock_now ( ) + 5000000000ll;

	while ( os::sound_null_heard ( ) == 0 && os::clock_now ( ) < until ) {

		play::hearing_follow_output ( state );
		os::clock_rest ( 5000000 );

	}

	report.expect ( state.stream != nullptr && os::sound_null_heard ( ) > 0, "the sound moves to the new one by itself" );
	report.expect ( state.mixer.now ( ) > before, "and the same mix goes on" );
	play::hearing_stop ( state );
	os::sound_null_stop ( );
	os::folder_remove_tree ( folder );

}

void tests::outputs_are_set_in_the_mixer_view ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus world\n" ) )
		return;

	mixing_show ( made, 1920.0f, 1080.0f );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::CHOICE, "As the device" ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::MENU_ITEM, "5.1" ) );
	report.expect ( mixing_file ( made ).find ( "output speakers \"5.1\"\n" ) > 0, mixing_file ( made ).get ( ) );

	const gui::node* speakers = shell_node ( made.made, gui::node_kind::CHOICE, "5.1" );
	const gui::node* side = speakers ? &made.made.ui.nodes [ made.made.ui.nodes [ speakers->parent ].parent ] : nullptr;
	const gui::node* follow = mixing_within ( made, side, gui::node_kind::CHECK, nullptr );

	report.expect ( follow && follow->x == speakers->x && follow->y > speakers->y, "the box for following the system stands under it" );
	mixing_click ( made, follow );
	report.expect ( mixing_file ( made ).find ( "output speakers \"5.1\" stays\n" ) > 0, mixing_file ( made ).get ( ) );
	workshop::shell_act ( made.made, "edit_undo" );
	workshop::shell_act ( made.made, "edit_undo" );
	report.expect ( mixing_file ( made ) == "lathe mixer 1\nbus world\n", "and two undos take both back" );
	mixing_bench_close ( made );

}

void tests::outputs_tests ( suite& into ) {

	into.add ( "outputs_place_a_direction_on_the_speakers", outputs_place_a_direction_on_the_speakers );
	into.add ( "outputs_fold_onto_other_speakers", outputs_fold_onto_other_speakers );
	into.add ( "outputs_place_voices_and_move_them", outputs_place_voices_and_move_them );
	into.add ( "outputs_change_device_without_a_break", outputs_change_device_without_a_break );
	into.add ( "outputs_mix_a_game_for_its_speakers", outputs_mix_a_game_for_its_speakers );
	into.add ( "outputs_follow_the_system", outputs_follow_the_system );
	into.add ( "outputs_are_set_in_the_mixer_view", outputs_are_set_in_the_mixer_view );

}