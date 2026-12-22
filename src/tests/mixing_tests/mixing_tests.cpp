#include "tests/mixing_tests/mixing_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/views/mixer/mixer.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::mixing_bench_open ( check& report, mixing_bench& made, const char* mixer ) {

	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-mixing", made.folder ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	made.root = stock::path_join ( made.folder, "kite" );

	build_write ( made.root, "game.project", stock::writer ( ).add ( "lathe project 1\nname \"Kite\"\nscene \"kite.scene\"\nmodule \"../module\"\n" ).add ( mixer ? "mixer \"main.mixer\"\n" : "" ).add ( "window 1280 720\n" ).take ( ).get ( ) );

	if ( mixer )
		build_write ( made.root, "main.mixer", mixer );

	if ( !report.expect ( workshop::project_open ( stock::path_join ( made.root, "game.project" ), made.game, why ), why.empty ( ) ? "the project opens" : why.get ( ) ) )
		return false;

	journal_bench_start ( made.bench );
	workshop::actions_builtin ( made.registry );
	made.at.doc = &made.bench.doc;
	made.at.game = &made.game;
	made.at.modules = &made.modules;
	fonts::pixel_font_open ( made.bytes, made.font );
	workshop::shell_start ( made.made, &made.bench.doc, made.registry, made.at, &made.font, true );

	return true;

}

void tests::mixing_bench_close ( mixing_bench& made ) {

	if ( made.made.play.playing )
		workshop::shell_act ( made.made, "play_stop" );

	made.at.game = nullptr;
	os::folder_remove_tree ( made.folder );

}

stock::text tests::mixing_file ( const mixing_bench& made ) {

	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( made.root, "main.mixer" ), bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

void tests::mixing_show ( mixing_bench& made, float width, float height ) {

	gui::pointer_state away;

	workshop::shell_show ( made.made, workshop::dock_view::MIXER );

	for ( int32_t i = 0; i < 3; i++ )
		workshop::shell_frame ( made.made, width, height, away );

}

void tests::mixing_pointer ( mixing_bench& made, float x, float y, bool down, bool twice ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.inside = true;
	pointer.down = down;
	pointer.twice = twice;
	workshop::shell_frame ( made.made, 1920.0f, made.high, pointer );

}

const gui::node* tests::mixing_strip ( const mixing_bench& made, const char* bus ) {

	const workshop::mixing_sheet& sheet = made.made.mixing;
	int32_t wanted = sound::desk_find ( sheet.laid, bus );

	for ( const gui::node& one : made.made.ui.nodes )
		if ( wanted >= 0 && one.kind == gui::node_kind::VIEWPORT && one.given == &sheet.faders [ wanted ] )
			return &made.made.ui.nodes [ one.parent ];

	return nullptr;

}

const gui::node* tests::mixing_within ( const mixing_bench& made, const gui::node* outer, gui::node_kind kind, const char* words ) {

	for ( const gui::node& one : made.made.ui.nodes )
		if ( outer && one.kind == kind && ( !words || one.words == words ) && one.x >= outer->x && one.y >= outer->y && one.x + one.width <= outer->x + outer->width && one.y + one.height <= outer->y + outer->height )
			return &one;

	return nullptr;

}

void tests::mixing_click ( mixing_bench& made, const gui::node* target ) {

	if ( !target )
		return;

	float x = target->x + target->width * 0.5f;
	float y = target->y + target->height * 0.5f;

	mixing_pointer ( made, x, y, false );
	mixing_pointer ( made, x, y, true );

	for ( int32_t i = 0; i < 3; i++ )
		mixing_pointer ( made, x, y, false );

}

void tests::mixing_type ( mixing_bench& made, const char* words ) {

	made.made.ui.editing = stock::text ( );
	made.made.ui.caret = 0;
	made.made.ui.keys.typed = stock::text ( words );
	made.made.ui.keys.enter = true;
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );

}

void tests::mixing_mix ( mixing_bench& made, int32_t frames ) {

	stock::list < float > heard;

	heard.resize ( frames * made.made.play.hearing.mixer.settings.channels );
	made.made.play.hearing.mixer.mix ( heard.data ( ), frames );

}

void tests::mixer_actions_edit_the_file_and_undo ( check& report ) {

	mixing_bench made;
	const char* lines [ 17 ] = {
		"mixer_bus_add name=world",
		"mixer_bus_add name=steps parent=world",
		"mixer_bus_add name=echo",
		"mixer_bus_set bus=world gain=-3.5 mute=true",
		"mixer_send_set bus=steps to=echo level=-12",
		"mixer_effect_add bus=echo kind=reverb",
		"mixer_effect_set bus=echo effect=reverb setting=size value=0.8",
		"mixer_effect_add bus=echo kind=low_pass",
		"mixer_effect_move bus=echo effect=low_pass place=0",
		"mixer_mood_add name=cave seconds=2",
		"mixer_bus_set bus=world mood=cave gain=-9",
		"mixer_effect_set bus=echo effect=low_pass mood=cave on=false setting=frequency value=800",
		"mixer_bus_set bus=world name=ground",
		"mixer_effect_set bus=echo effect=low_pass name=soft",
		"mixer_limits voices=128 mixed=32 ceiling=-1",
		"mixer_bus_set bus=ground parent=echo",
		"mixer_bus_remove bus=ground"
	};
	stock::list < stock::text > files;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\n" ) )
		return;

	for ( const char* line : lines ) {

		int32_t steps = made.bench.doc.at;

		files.push ( mixing_file ( made ) );

		workshop::action_result done = workshop::actions_command ( made.registry, made.at, line );

		report.expect ( done.fine && made.bench.doc.at == steps + 1, stock::writer ( ).add ( line ).add ( ": " ).add ( done.message ).take ( ).get ( ) );

	}

	stock::text renamed = files [ 15 ];
	stock::text routed = files [ 16 ];
	stock::text last = mixing_file ( made );

	report.expect ( renamed == "lathe mixer 1\nvoices 128 mixed 32\nlimiter ceiling -1.0 release 0.08\nbus ground gain -3.5 mute\nbus steps parent ground\nsend steps echo level -12.0\nbus echo\neffect echo low_pass name soft\neffect echo reverb size 0.8\nmood cave over 2.0\nmood cave gain ground -9.0\nmood cave effect echo soft off frequency 800.0\n", renamed.get ( ) );
	report.expect ( routed.find ( "bus echo\n" ) < routed.find ( "bus ground parent echo" ) && routed.find ( "bus ground parent echo" ) < routed.find ( "bus steps parent ground" ), "a bus moved under a later one is written after it, with what plays into it" );
	report.expect ( last.find ( "ground" ) < 0 && last.find ( "bus steps parent echo\n" ) >= 0, "removing a bus hands its buses to its parent and takes it out of every mood" );

	for ( int32_t i = files.count ( ) - 1; i >= 0; i-- ) {

		workshop::actions_command ( made.registry, made.at, "edit_undo" );
		report.expect ( mixing_file ( made ) == files [ i ], stock::writer ( ).add ( "undo takes back " ).add ( lines [ i ] ).take ( ).get ( ) );

	}

	for ( int32_t i = 0; i < files.count ( ); i++ )
		workshop::actions_command ( made.registry, made.at, "edit_redo" );

	report.expect ( mixing_file ( made ) == last, "and redo brings all of it back" );
	mixing_bench_close ( made );

}

void tests::mixer_actions_refuse_what_would_break_it ( check& report ) {

	mixing_bench made;
	const char* wrong [ 14 ] [ 2 ] = {
		{ "mixer_bus_add name=world", "a bus named world is already on the mixer" },
		{ "mixer_bus_add name=\"two words\"", "a bus's name is letters, digits and _, starting with a letter" },
		{ "mixer_bus_set bus=sky gain=0", "there is no bus named sky" },
		{ "mixer_bus_set bus=world gain=30", "a gain is in decibels, from -96 to 24" },
		{ "mixer_bus_set bus=world parent=steps", "steps already plays into world" },
		{ "mixer_bus_set bus=steps name=world", "a bus named world is already on the mixer" },
		{ "mixer_bus_set bus=master solo=true", "the master bus keeps its name, plays into the speakers and cannot be soloed" },
		{ "mixer_bus_remove bus=master", "every mixer keeps its master bus" },
		{ "mixer_send_set bus=world to=steps", "a send from world to steps would feed world back into itself" },
		{ "mixer_send_remove bus=world to=steps", "world has no send to steps" },
		{ "mixer_effect_set bus=world effect=reverb on=false", "world has no effect named reverb" },
		{ "mixer_effect_set bus=world effect=delay setting=depth value=1", "a delay has no setting named depth" },
		{ "mixer_bus_set bus=world mood=calm gain=0", "there is no mood named calm" },
		{ "mixer_limits mixed=500", "the mixed voices are a whole number from 1 to the voices" }
	};

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus world\neffect world delay\nbus steps parent world\n" ) )
		return;

	stock::text before = mixing_file ( made );

	for ( const auto& each : wrong ) {

		workshop::action_result done = workshop::actions_command ( made.registry, made.at, each [ 0 ] );

		report.expect ( !done.fine && done.message == each [ 1 ], stock::writer ( ).add ( each [ 0 ] ).add ( ": " ).add ( done.message ).take ( ).get ( ) );

	}

	report.expect ( mixing_file ( made ) == before && made.bench.doc.at == 0, "nothing refused reaches the file or the history" );
	mixing_bench_close ( made );

}

void tests::mixer_create_gives_the_project_a_mixer ( check& report ) {

	mixing_bench made;
	workshop::project read;
	stock::text why;

	if ( !mixing_bench_open ( report, made, nullptr ) )
		return;

	workshop::action_result early = workshop::actions_command ( made.registry, made.at, "mixer_bus_add name=world" );

	report.expect ( !early.fine && early.message == "the project has no mixer; mixer_create makes one", early.message.get ( ) );
	mixing_show ( made, 1920.0f, 1080.0f );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::BUTTON, "Create mixer" ) );
	report.expect ( workshop::project_open ( made.game.file, read, why ) && read.mixer == "main.mixer" && mixing_file ( made ) == "lathe mixer 1\n", "the view's button makes the file and names it in the project" );
	made.game = read;

	workshop::action_result again = workshop::actions_command ( made.registry, made.at, "mixer_create" );

	report.expect ( !again.fine && again.message == "the project already has a mixer, main.mixer", again.message.get ( ) );
	mixing_show ( made, 1920.0f, 1080.0f );
	report.expect ( mixing_strip ( made, "master" ) != nullptr, "and the view shows the master bus" );
	mixing_bench_close ( made );

}

void tests::mixer_undo_works_while_the_game_plays ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus world\n" ) )
		return;

	workshop::journal_create ( made.bench.doc );
	workshop::shell_act ( made.made, "play_start" );
	mixing_show ( made, 1920.0f, 1080.0f );

	int32_t scene = made.bench.doc.at;

	workshop::shell_act ( made.made, "mixer_bus_set bus=world gain=-6" );
	report.expect ( made.made.play.playing && !made.made.status_wrong && made.bench.doc.at == scene + 1, "the mixer is edited while the game plays" );
	workshop::shell_act ( made.made, "edit_undo" );
	report.expect ( mixing_file ( made ).find ( "gain" ) < 0 && made.bench.doc.at == scene, "and undone" );
	workshop::shell_act ( made.made, "edit_undo" );
	report.expect ( made.made.status_wrong && made.bench.doc.at == scene, made.made.status.get ( ) );
	workshop::shell_act ( made.made, "edit_redo" );
	report.expect ( mixing_file ( made ).find ( "gain -6" ) >= 0, "redo works too" );
	workshop::shell_act ( made.made, "edit_undo" );
	workshop::shell_act ( made.made, "play_stop" );
	workshop::shell_act ( made.made, "edit_undo" );
	report.same ( made.bench.doc.at, scene - 1, "once it stops the scene's own step is undone again" );
	mixing_bench_close ( made );

}

void tests::mixer_view_fades_types_and_undoes ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus world\nbus steps parent world\n" ) )
		return;

	mixing_show ( made, 1920.0f, 1080.0f );

	const gui::node* strip = mixing_strip ( made, "world" );

	if ( !report.expect ( strip && mixing_strip ( made, "master" ) && mixing_strip ( made, "steps" ), "every bus has a strip" ) ) {

		mixing_bench_close ( made );

		return;

	}

	gui::node held = *strip;
	gui::node fader = *mixing_within ( made, &held, gui::node_kind::VIEWPORT, nullptr );
	float x = fader.x + fader.width * 0.5f;
	float travel = fader.height - MIXER_THUMB;
	float zero = fader.y + MIXER_THUMB * 0.5f + travel * 0.25f;
	float half = fader.y + MIXER_THUMB * 0.5f + travel * 0.5f;

	mixing_pointer ( made, x, zero, false );
	mixing_pointer ( made, x, zero, true );
	mixing_pointer ( made, x, zero + ( half - zero ) * 0.5f, true );
	report.expect ( mixing_file ( made ).find ( "gain" ) < 0 && made.made.mixing.laid.buses [ 1 ].decibels < 0.0f, "a dragged fader moves its level but not the file yet" );
	mixing_pointer ( made, x, half, true );
	mixing_pointer ( made, x, half, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );

	float faded = made.made.mixing.file.buses [ 1 ].decibels;

	report.expect ( stock::abs ( faded + 12.0f ) < 0.15f, stock::writer ( ).add ( "let go halfway down it is at -12 dB: " ).real ( faded ).take ( ).get ( ) );
	report.same ( made.bench.doc.at, 1, "in one step" );
	mixing_pointer ( made, x, half, true, true );
	mixing_pointer ( made, x, half, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	report.expect ( made.made.mixing.file.buses [ 1 ].decibels == 0.0f && made.bench.doc.at == 2, "a double click puts it back at 0 dB" );
	workshop::shell_act ( made.made, "edit_undo" );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	report.expect ( made.made.mixing.laid.buses [ 1 ].decibels == faded, "and undo at where it was let go" );
	workshop::shell_act ( made.made, "edit_undo" );
	mixing_pointer ( made, 0.0f, 0.0f, false );

	mixing_click ( made, mixing_within ( made, &held, gui::node_kind::FIELD, "0.0" ) );
	mixing_type ( made, "-7.25" );
	report.expect ( made.made.mixing.file.buses [ 1 ].decibels == -7.25f, made.made.status.get ( ) );
	mixing_click ( made, mixing_within ( made, &held, gui::node_kind::FIELD, MIXER_NO_LIMIT ) );
	mixing_type ( made, "4" );
	report.expect ( mixing_file ( made ).find ( "bus world gain -7.25 heard 4\n" ) >= 0 && mixing_within ( made, mixing_strip ( made, "world" ), gui::node_kind::FIELD, "4" ), "a bus is held to four voices at once" );
	mixing_click ( made, mixing_within ( made, &held, gui::node_kind::FIELD, "4" ) );
	mixing_type ( made, "0" );
	report.expect ( made.made.mixing.file.buses [ 1 ].heard == 0 && mixing_within ( made, mixing_strip ( made, "world" ), gui::node_kind::FIELD, MIXER_NO_LIMIT ), "and 0 lifts the limit" );
	mixing_click ( made, mixing_within ( made, &held, gui::node_kind::FIELD, "world" ) );
	mixing_type ( made, "ground" );
	report.expect ( mixing_file ( made ) == "lathe mixer 1\nbus ground gain -7.25\nbus steps parent ground\n", mixing_file ( made ).get ( ) );
	mixing_click ( made, mixing_within ( made, mixing_strip ( made, "ground" ), gui::node_kind::SELECTABLE, "M" ) );
	mixing_click ( made, mixing_within ( made, mixing_strip ( made, "steps" ), gui::node_kind::SELECTABLE, "S" ) );
	report.expect ( made.made.mixing.file.buses [ 1 ].mute && made.made.mixing.file.buses [ 2 ].solo, "M mutes a bus and S solos one" );
	mixing_click ( made, mixing_within ( made, mixing_strip ( made, "ground" ), gui::node_kind::FIELD, "ground" ) );
	mixing_type ( made, "steps" );
	report.expect ( made.made.status_wrong && made.made.status == "a bus named steps is already on the mixer" && mixing_strip ( made, "ground" ), "a name already taken is refused with the reason" );
	mixing_bench_close ( made );

}

void tests::mixer_view_edits_effects_and_moods ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus world\nbus echo\n" ) )
		return;

	mixing_show ( made, 1920.0f, 1080.0f );
	mixing_click ( made, mixing_within ( made, mixing_strip ( made, "world" ), gui::node_kind::CHOICE, "Add effect" ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::MENU_ITEM, "Compressor" ) );
	report.expect ( mixing_file ( made ).find ( "effect world compressor\n" ) > 0 && made.made.mixing.effect == "compressor", "an effect picked from the strip's list is added and its settings shown" );
	mixing_click ( made, shell_field ( made.made, "-18.0" ) );
	mixing_type ( made, "-30" );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::CHOICE, "Its own bus" ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::MENU_ITEM, "echo" ) );
	report.expect ( mixing_file ( made ).find ( "effect world compressor threshold -30.0 key echo\n" ) > 0, mixing_file ( made ).get ( ) );
	mixing_click ( made, mixing_within ( made, mixing_strip ( made, "world" ), gui::node_kind::CHECK, nullptr ) );
	report.expect ( made.made.mixing.file.buses [ 1 ].effects [ 0 ].off, "its box turns it off" );
	mixing_click ( made, mixing_within ( made, mixing_strip ( made, "echo" ), gui::node_kind::CHOICE, "Add send" ) );
	report.expect ( shell_node ( made.made, gui::node_kind::MENU_ITEM, "master" ) && !shell_node ( made.made, gui::node_kind::MENU_ITEM, "echo" ), "a send goes to any other bus" );
	made.made.ui.keys.escape = true;
	mixing_pointer ( made, 0.0f, 0.0f, false );

	mixing_click ( made, shell_node ( made.made, gui::node_kind::CHOICE, MIXER_NO_MOOD ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::MENU_ITEM, MIXER_NEW_MOOD ) );
	report.expect ( made.made.mixing.mood == "mood1" && shell_field ( made.made, "mood1" ), "a new mood is picked and its name can be typed" );
	mixing_click ( made, shell_field ( made.made, "mood1" ) );
	mixing_type ( made, "cave" );
	mixing_click ( made, mixing_within ( made, mixing_strip ( made, "world" ), gui::node_kind::FIELD, "0.0" ) );
	mixing_type ( made, "-9" );
	report.expect ( mixing_file ( made ).find ( "mood cave gain world -9.0\n" ) > 0 && made.made.mixing.file.buses [ 1 ].decibels == 0.0f, "with a mood picked a level is set in the mood alone" );
	mixing_click ( made, mixing_within ( made, mixing_strip ( made, "world" ), gui::node_kind::CHECK, nullptr ) );
	report.expect ( mixing_file ( made ).find ( "mood cave effect world compressor on\n" ) > 0 && made.made.mixing.file.buses [ 1 ].effects [ 0 ].off, "and so is an effect" );
	mixing_click ( made, mixing_within ( made, mixing_strip ( made, "world" ), gui::node_kind::SELECTABLE, "Leave this level out of the mood" ) );
	report.expect ( mixing_file ( made ).find ( "mood cave gain" ) < 0 && made.made.mixing.laid.buses [ 1 ].decibels == 0.0f, "a level can be left out of it again" );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::BUTTON, "Remove mood" ) );
	report.expect ( mixing_file ( made ).find ( "mood" ) < 0 && made.made.mixing.mood.empty ( ), "and the mood removed" );
	workshop::shell_act ( made.made, "mixer_effect_add bus=echo kind=convolution" );
	mixing_show ( made, 1920.0f, 1080.0f );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::BUTTON, "Browse..." ) );
	report.expect ( made.made.mixing.browse == "mixer_effect_set bus=echo effect=convolution file=", "a convolution's recording has a Browse button for the system's file dialog" );

	const gui::node* browse = shell_node ( made.made, gui::node_kind::BUTTON, "Browse..." );
	const gui::node* recording = nullptr;

	for ( const gui::node& one : made.made.ui.nodes )
		if ( one.kind == gui::node_kind::FIELD && one.hint == "sounds/hall.wav" )
			recording = &one;

	report.expect ( recording && browse && recording->x == browse->x && browse->height == recording->height && browse->y > recording->y, "the button stands under the field, in line with it and as high" );
	mixing_click ( made, recording );
	mixing_type ( made, "sounds/hall.wav" );
	report.expect ( mixing_file ( made ).find ( "effect echo convolution file \"sounds/hall.wav\"\n" ) > 0, "or is typed" );
	mixing_bench_close ( made );

}

void tests::mixer_view_is_heard_and_shows_levels ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nvoices 8 mixed 1\nbus world gain -6.0206\nbus steps\nmood hush over 0\nmood hush gain world -26.0206\n" ) )
		return;

	hearing_tone_file ( stock::path_join ( made.root, "tone.wav" ) );
	workshop::shell_act ( made.made, "play_start" );
	made.made.play.hearing.root = made.root;
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_show ( made, 1920.0f, 1080.0f );
	play::hearing_play ( made.made.play.hearing, "tone.wav", "world", 1.0f, 1.0f );
	play::hearing_play ( made.made.play.hearing, "tone.wav", "steps", 0.1f, 1.0f );
	mixing_mix ( made, 4800 );
	mixing_pointer ( made, 0.0f, 0.0f, false );

	const workshop::mixing_level* world = workshop::mixing_level_of ( made.made.mixing, stock::text ( "world" ) );
	const workshop::mixing_level* steps = workshop::mixing_level_of ( made.made.mixing, stock::text ( "steps" ) );

	if ( !report.expect ( world && steps, "every bus has a level" ) ) {

		mixing_bench_close ( made );

		return;

	}

	report.close ( world->peak, -15.0515, 0.05, "a tone of a half, shared evenly by two speakers at 3 dB less each, on a bus at a half peaks at -15 dB" );
	report.expect ( steps->peak == DESK_SILENT, "a bus whose only voice is silent shows nothing" );
	report.expect ( shell_node ( made.made, gui::node_kind::TEXT, "1 heard, 1 silent, limiter 0.0 dB" ) != nullptr, "the bar counts the voices heard and silent" );

	report.close ( made.made.mixing.louds [ 0 ], -15.74, 0.1, "two sides at a root mean square of an eighth are -0.69 + 10 log 0.03125, -15.7 LUFS" );
	report.expect ( made.made.mixing.voices.count ( ) == 2 && made.made.mixing.voices [ 0 ].name == "tone.wav" && made.made.mixing.voices [ 0 ].bus == "world" && made.made.mixing.voices [ 1 ].bus == "steps" && made.made.mixing.voices [ 0 ].heard && !made.made.mixing.voices [ 1 ].heard, "both voices are listed by their file, the second as unheard" );

	float before = world->shown;

	mixing_pointer ( made, 0.0f, 0.0f, false );
	world = workshop::mixing_level_of ( made.made.mixing, stock::text ( "world" ) );
	report.expect ( world->peak == DESK_SILENT && world->shown < before && world->shown > before - 24.0f, "with nothing mixed since, the shown level falls rather than drops" );

	workshop::profiling_state& profiling = made.made.profiling;

	workshop::shell_act ( made.made, "profiler_record" );
	workshop::shell_profile_frame ( made.made, 0, 0, 0 );
	mixing_mix ( made, 4800 );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	workshop::shell_profile_frame ( made.made, 0, 0, 0 );

	const tools::profile_frame* frame = tools::capture_at ( profiling.capture, tools::capture_count ( profiling.capture ) - 1 );

	report.expect ( frame && frame->counts.voices == 1 && frame->counts.silent_voices == 1 && frame->counts.levels.count ( ) == 3 && stock::equal ( tools::capture_name_text ( profiling.capture, frame->counts.levels [ 1 ].name ), "world" ), "a recorded frame keeps the voices and every bus's level" );

	if ( frame && frame->counts.levels.count ( ) == 3 )
		report.close ( frame->counts.levels [ 1 ].decibels, -15.0515, 0.05, "at its peak in that frame" );

	workshop::shell_act ( made.made, "profiler_pause" );
	mixing_show ( made, 1920.0f, 1080.0f );

	const gui::node* strip = mixing_strip ( made, "world" );
	gui::node fader = *mixing_within ( made, strip, gui::node_kind::VIEWPORT, nullptr );
	float x = fader.x + fader.width * 0.5f;
	float half = fader.y + MIXER_THUMB * 0.5f + ( fader.height - MIXER_THUMB ) * 0.5f;

	mixing_pointer ( made, x, half, false );
	mixing_pointer ( made, x, half, true );
	mixing_mix ( made, 4800 );
	mixing_pointer ( made, x, half, true );
	mixing_mix ( made, 4800 );
	mixing_pointer ( made, x, half, true );
	world = workshop::mixing_level_of ( made.made.mixing, stock::text ( "world" ) );
	report.close ( world->peak, -21.0309, 0.2, "a fader held at -12 dB is heard before it is let go" );
	mixing_pointer ( made, x, half, false );
	workshop::shell_act ( made.made, "mixer_mood_play name=hush" );
	mixing_mix ( made, 4800 );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_mix ( made, 4800 );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	world = workshop::mixing_level_of ( made.made.mixing, stock::text ( "world" ) );
	report.close ( world->peak, -35.0515, 0.2, "and an action puts the playing game into a mood" );
	mixing_bench_close ( made );

}

void tests::mixer_view_measures_up ( check& report ) {

	mixing_bench made;
	const float sizes [ 2 ] [ 2 ] = { { 1920.0f, 1080.0f }, { 1100.0f, 700.0f } };

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus world\neffect world high_shelf\neffect world compressor key speech\nsend world echo level -12\nbus speech\nbus echo\neffect echo reverb\nmood cave\nmood cave gain world -9\n" ) )
		return;

	for ( const auto& size : sizes ) {

		stock::writer said;
		stock::text where = stock::writer ( ).add ( "at " ).number ( static_cast < int64_t > ( size [ 0 ] ) ).add ( ": " ).take ( );

		made.made.mixing.bus = stock::text ( );
		mixing_show ( made, size [ 0 ], size [ 1 ] );

		int32_t notes = shell_audit_notes ( made.made, size [ 0 ], size [ 1 ], said );

		made.made.mixing.bus = stock::text ( "world" );
		made.made.mixing.effect = stock::text ( "compressor" );
		made.made.mixing.mood = stock::text ( "cave" );
		workshop::mixing_lay ( made.made.mixing );
		notes += shell_audit_notes ( made.made, size [ 0 ], size [ 1 ], said );
		report.expect ( notes == 0, stock::writer ( ).add ( where ).add ( notes == 0 ? "nothing is cut, overlaps or spills" : said.get ( ) ).take ( ).get ( ) );

		const char* names [ 4 ] = { "master", "world", "speech", "echo" };
		const gui::context& ui = made.made.ui;
		float gap = made.made.look.space_small;
		stock::list < float > tops;
		int32_t uneven = 0;
		int32_t off = 0;
		int32_t odd = 0;

		for ( const char* name : names ) {

			const gui::node* strip = mixing_strip ( made, name );
			int32_t place = 0;

			if ( !report.expect ( strip != nullptr, "every bus has its strip" ) )
				continue;

			for ( int32_t row = strip->first; row != NODES_NONE; row = ui.nodes [ row ].next ) {

				const gui::node& line = ui.nodes [ row ];

				uneven += line.x - strip->x != gap || strip->x + strip->width - line.x - line.width != gap ? 1 : 0;
				odd += line.kind != gui::node_kind::VIEWPORT && line.height != made.made.look.control_height ? 1 : 0;

				if ( tops.count ( ) <= place )
					tops.push ( line.y - strip->y );

				off += tops [ place ] != line.y - strip->y ? 1 : 0;
				place++;

				for ( int32_t part = line.first; part != NODES_NONE; part = ui.nodes [ part ].next )
					off += stock::abs ( ( ui.nodes [ part ].y + ui.nodes [ part ].height * 0.5f ) - ( line.y + line.height * 0.5f ) ) > 0.5f ? 1 : 0;

			}

		}

		report.same ( uneven, 0, stock::writer ( ).add ( where ).add ( "every row of a strip is 4 px in from both its sides" ).take ( ).get ( ) );
		report.same ( odd, 0, stock::writer ( ).add ( where ).add ( "every row is one control tall" ).take ( ).get ( ) );
		report.same ( off, 0, stock::writer ( ).add ( where ).add ( "the rows of all strips line up and what is in a row is centered on it" ).take ( ).get ( ) );

	}

	for ( float decibels = -96.0f; decibels <= 24.0f; decibels += 0.5f )
		if ( stock::abs ( workshop::views_mixer_decibels ( workshop::views_mixer_place ( decibels ) ) - decibels ) > 0.001f )
			report.expect ( false, "a fader's place and its level are each other's inverse" );

	mixing_bench_close ( made );

}

void tests::mixer_view_keeps_strips_in_one_row ( check& report ) {

	mixing_bench made;
	const float sizes [ 3 ] [ 2 ] = { { 1920.0f, 1080.0f }, { 1100.0f, 700.0f }, { 640.0f, 700.0f } };

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus a\nbus b\nbus c\nbus d\nbus e\nbus f\nbus g\nbus h\nbus i\nbus j\nbus last\n" ) )
		return;

	for ( const auto& size : sizes ) {

		stock::text where = stock::writer ( ).add ( "at " ).number ( static_cast < int64_t > ( size [ 0 ] ) ).add ( ": " ).take ( );
		gui::pointer_state pointer;
		int32_t strayed = 0;

		mixing_show ( made, size [ 0 ], size [ 1 ] );

		const gui::node first = *mixing_strip ( made, "master" );
		const gui::node row = made.made.ui.nodes [ first.parent ];

		for ( const sound::desk_bus& bus : made.made.mixing.laid.buses ) {

			const gui::node* strip = mixing_strip ( made, bus.name.get ( ) );

			strayed += strip->y != first.y || strip->height != first.height || strip->width != MIXER_STRIP_LEAST ? 1 : 0;

		}

		report.same ( strayed, 0, stock::writer ( ).add ( where ).add ( "twelve strips stand side by side, all one size" ).take ( ).get ( ) );
		report.expect ( first.height >= MIXER_FADER_LEAST && row.content > row.width, stock::writer ( ).add ( where ).add ( "and go on past the view's edge" ).take ( ).get ( ) );
		pointer.x = first.x + 8.0f;
		pointer.y = first.y + 8.0f;
		pointer.inside = true;
		pointer.shift = true;
		pointer.wheel = -100.0f;
		workshop::shell_frame ( made.made, size [ 0 ], size [ 1 ], pointer );

		const gui::node* last = mixing_strip ( made, "last" );

		report.expect ( last->x + last->width == row.x + row.width && last->y == first.y, stock::writer ( ).add ( where ).add ( "the wheel with Shift brings the last one in whole" ).take ( ).get ( ) );
		pointer.wheel = 100.0f;
		workshop::shell_frame ( made.made, size [ 0 ], size [ 1 ], pointer );
		report.expect ( mixing_strip ( made, "master" )->x == row.x, stock::writer ( ).add ( where ).add ( "and the first one back" ).take ( ).get ( ) );

	}

	mixing_bench_close ( made );

}

void tests::mixing_tests ( suite& into ) {

	into.add ( "mixer_actions_edit_the_file_and_undo", mixer_actions_edit_the_file_and_undo );
	into.add ( "mixer_actions_refuse_what_would_break_it", mixer_actions_refuse_what_would_break_it );
	into.add ( "mixer_create_gives_the_project_a_mixer", mixer_create_gives_the_project_a_mixer );
	into.add ( "mixer_undo_works_while_the_game_plays", mixer_undo_works_while_the_game_plays );
	into.add ( "mixer_view_fades_types_and_undoes", mixer_view_fades_types_and_undoes );
	into.add ( "mixer_view_edits_effects_and_moods", mixer_view_edits_effects_and_moods );
	into.add ( "mixer_view_is_heard_and_shows_levels", mixer_view_is_heard_and_shows_levels );
	into.add ( "mixer_view_measures_up", mixer_view_measures_up );
	into.add ( "mixer_view_keeps_strips_in_one_row", mixer_view_keeps_strips_in_one_row );

}