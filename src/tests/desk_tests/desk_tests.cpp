#include "tests/desk_tests/desk_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "workshop/project/project.h"
#include "ship/manifest/manifest.h"
#include "stock/strings/writer/writer.h"

bool tests::desk_from ( const char* letters, sound::desk& out, stock::text& why ) {

	return sound::desk_read ( letters, stock::length ( letters ), out, why );

}

float tests::desk_level ( sound::mixer& mix, int32_t frames ) {

	sound_take out ( mix.settings.channels, frames );

	mix.mix_planes ( out.planes, frames );

	return out.planes [ 0 ] [ frames - 1 ];

}

void tests::desk_reads_buses_sends_and_settings ( check& report ) {

	const char* file = "lathe mixer 1\n# the game's mix\nvoices 128 real 32\nlimiter ceiling -1 release 0.2\nbus master gain -3\nbus music gain -6 mute\nbus effects\nbus steps parent effects gain -2.5 solo\nbus reverb\nsend effects reverb level -12\nsend music reverb\n";
	sound::desk made;
	stock::text why;

	if ( !report.expect ( desk_from ( file, made, why ), why.empty ( ) ? "a mixer file reads" : why.get ( ) ) )
		return;

	report.expect ( made.voices == 128 && made.real_voices == 32, "voices and real voices are read" );
	report.close ( made.ceiling, -1.0, 1e-6, "the limiter's ceiling is read in decibels" );
	report.close ( made.release, 0.2, 1e-6, "and its release in seconds" );
	report.same ( made.buses.count ( ), 5, "the master and four buses" );

	int32_t music = sound::desk_find ( made, "music" );
	int32_t steps = sound::desk_find ( made, "steps" );
	int32_t effects = sound::desk_find ( made, "effects" );

	report.expect ( made.buses [ 0 ].name == "master" && made.buses [ 0 ].decibels == -3.0f, "the master comes first and takes its gain" );
	report.expect ( music > 0 && made.buses [ music ].mute && made.buses [ music ].decibels == -6.0f && made.buses [ music ].parent == "master", "a bus with no parent goes to the master" );
	report.expect ( steps > 0 && made.buses [ steps ].parent == "effects" && made.buses [ steps ].solo && made.buses [ steps ].decibels == -2.5f, "a bus names its parent above it" );
	report.expect ( effects > 0 && made.buses [ effects ].sends.count ( ) == 1 && made.buses [ effects ].sends [ 0 ].to == "reverb" && made.buses [ effects ].sends [ 0 ].decibels == -12.0f, "a send goes to a bus at a level" );
	report.expect ( made.buses [ music ].sends.count ( ) == 1 && made.buses [ music ].sends [ 0 ].decibels == 0.0f, "a send with no level is at full level" );
	report.expect ( made.buses [ effects ].sends [ 0 ].line == 10 && made.buses [ steps ].line == 8, "every bus and send knows its line" );
	report.close ( sound::desk_gain ( -6.0206f ), 0.5, 1e-4, "six decibels down halves the level" );
	report.expect ( sound::desk_gain ( -96.0f ) == 0.0f && sound::desk_gain ( 0.0f ) == 1.0f, "the bottom of the range is silence and 0 dB is unity" );

	sound::desk empty;

	report.expect ( desk_from ( "lathe mixer 1\n", empty, why ) && empty.buses.count ( ) == 1 && empty.voices == DESK_VOICES && empty.real_voices == DESK_REAL_VOICES, "an empty mixer is the master alone with the usual voices" );

}

void tests::desk_writes_what_it_reads ( check& report ) {

	const char* file = "lathe mixer 1\nvoices 512 real 48\nbus master mute\nbus music gain -4.5\nbus ui\nbus steps parent ui solo\nsend steps music level -9\nsend ui music\n";
	sound::desk made;
	sound::desk back;
	stock::text why;

	desk_from ( file, made, why );

	stock::text written = sound::desk_text ( made );

	report.expect ( written.starts ( "lathe mixer 1\n" ), "a written mixer starts with its header" );
	report.expect ( sound::desk_read ( written.get ( ), written.size ( ), back, why ) && sound::desk_same ( made, back ), why.empty ( ) ? "and reads back as it was" : why.get ( ) );
	report.expect ( written.find ( "parent master" ) < 0 && written.find ( "level 0" ) < 0, "it leaves out what is the default" );

	sound::desk plain;

	sound::desk_start ( plain );
	report.expect ( sound::desk_text ( plain ) == "lathe mixer 1\n", "a mixer with nothing set is its header alone" );

}

void tests::desk_reports_problems_at_their_line ( check& report ) {

	const char* files [ 16 ] = {
		"lathe mixer 2\n",
		"lathe actions 1\n",
		"lathe mixer 1\nbus a\nbus a\n",
		"lathe mixer 1\n\nbus a parent b\n",
		"lathe mixer 1\nbus a gain 40\n",
		"lathe mixer 1\nbus a\nsend a a\n",
		"lathe mixer 1\nbus a\nsend a b\n",
		"lathe mixer 1\nbus a\nbus b parent a\nsend a b\n",
		"lathe mixer 1\nbus a loud\n",
		"lathe mixer 1\nvolume 3\n",
		"lathe mixer 1\nvoices 10 real 20\n",
		"lathe mixer 1\nbus master parent a\n",
		"lathe mixer 1\nbus a\nbus b\nsend a b\nsend b a\n",
		"lathe mixer 1\nbus a gain -3 4\n",
		"lathe mixer 1\nsend master a\n",
		"lathe mixer 1\nbus a.b\n"
	};
	const char* wanted [ 16 ] = {
		"line 1: a mixer of another version",
		"line 1: not a Lathe mixer",
		"line 3: a bus named a is already on the mixer",
		"line 3: there is no bus named b above this line; a parent comes first",
		"line 2: a gain is in decibels, from -96 to 24",
		"line 3: a bus cannot send to itself",
		"line 3: there is no bus named b",
		"line 4: a send from a to b would feed a back into itself",
		"line 2: a bus takes parent, gain, mute or solo",
		"line 2: a line starts with bus, send, voices or limiter",
		"line 2: the real voices are a whole number from 1 to the voices",
		"line 2: the master bus has no parent",
		"line 4: a send from a to b would feed a back into itself",
		"line 2: a bus takes parent, gain, mute or solo",
		"line 2: the master bus has no sends",
		"line 2: a bus's name is letters, digits and _, starting with a letter"
	};

	for ( int32_t i = 0; i < 16; i++ ) {

		sound::desk made;
		stock::text why;
		bool read = desk_from ( files [ i ], made, why );
		stock::writer said;

		said.add ( "file " ).number ( i ).add ( " is refused with: " ).add ( wanted [ i ] ).add ( " (got: " ).add ( why ).letter ( ')' );
		report.expect ( !read && why == wanted [ i ] && made.buses.count ( ) == 1, said.get ( ) );

	}

	sound::desk made;
	stock::text why;

	report.expect ( !desk_from ( "lathe mixer 1\nbus a \"open\n", made, why ) && why.starts ( "line 2: " ), "a broken token is reported at its line too" );

}

void tests::rig_plays_voices_through_the_file_buses ( check& report ) {

	sound::clip level;
	sound::mixer mix;
	sound::desk_rig rig;
	sound::desk made;
	sound::voice_settings how;
	stock::text why;

	sound_fill_level ( level, 48000, 48000, 0.25f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );
	desk_from ( "lathe mixer 1\nbus music gain -6.0206\nbus echo\nsend music echo level -6.0206\n", made, why );

	if ( !report.expect ( sound::rig_apply ( rig, mix, made, 0, why ), why.empty ( ) ? "the file's buses are set up in the mixer" : why.get ( ) ) )
		return;

	int32_t music = sound::rig_bus_id ( rig, "music" );

	report.expect ( music > 0 && sound::rig_bus_id ( rig, "echo" ) > 0 && music != sound::rig_bus_id ( rig, "echo" ), "each bus gets its own place in the mixer" );
	report.expect ( sound::rig_bus_id ( rig, "nothing" ) == RIG_NONE && sound::rig_bus_id ( rig, "" ) == MIXER_MASTER, "an unknown name has none and no name is the master" );
	how.bus = music;
	how.looping = true;
	mix.play ( level, how );
	report.close ( desk_level ( mix, 256 ), 0.1875, 1e-4, "a voice on music is halved there and half of that is sent on through echo" );
	report.expect ( sound::rig_gain ( rig, "music", 0.0f, 0 ), "game code can set a bus's gain by name" );
	report.close ( desk_level ( mix, 256 ), 0.375, 1e-4, "and the bus follows" );
	report.expect ( sound::rig_mute ( rig, "echo", true ), "or mute a bus" );
	report.close ( desk_level ( mix, 512 ), 0.25, 1e-4, "so only the dry share is heard" );
	report.expect ( !sound::rig_gain ( rig, "nothing", 0.0f, 0 ), "a bus that is not in the file cannot be set" );
	report.same ( mix.counts ( ).refused, 0, "and the mixer refused nothing" );
	mix.finish ( );

}

void tests::rig_reload_keeps_voices_and_reshapes_the_tree ( check& report ) {

	sound::clip level;
	sound::mixer mix;
	sound::desk_rig rig;
	sound::desk first;
	sound::desk second;
	sound::desk third;
	sound::voice_settings how;
	stock::text why;

	sound_fill_level ( level, 48000, 48000, 0.25f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );
	desk_from ( "lathe mixer 1\nbus group gain -6.0206\nbus sfx parent group\nbus old\n", first, why );
	desk_from ( "lathe mixer 1\nbus sfx\nbus group parent sfx gain -6.0206\nbus fresh gain -6.0206\n", second, why );
	desk_from ( "lathe mixer 1\nbus group gain -6.0206\nbus fresh gain -6.0206\n", third, why );
	sound::rig_apply ( rig, mix, first, 0, why );

	int32_t sfx = sound::rig_bus_id ( rig, "sfx" );

	how.bus = sfx;
	how.looping = true;

	sound::voice_id voice = mix.play ( level, how );

	report.close ( desk_level ( mix, 256 ), 0.125, 1e-4, "a voice on sfx is halved by its parent group" );
	report.expect ( sound::rig_apply ( rig, mix, second, 0, why ), why.empty ( ) ? "a changed file applies to the running mixer" : why.get ( ) );
	report.close ( desk_level ( mix, 256 ), 0.25, 1e-4, "sfx moved out from under group, so the voice is at full level" );
	report.expect ( mix.playing ( voice ) && sound::rig_bus_id ( rig, "sfx" ) == sfx, "the voice played on through the change and sfx kept its place" );
	report.expect ( sound::rig_bus_id ( rig, "old" ) == RIG_NONE && sound::rig_bus_id ( rig, "fresh" ) > 0, "a bus gone from the file is closed and a new one is opened" );
	report.expect ( sound::rig_apply ( rig, mix, third, 0, why ), "a file without the voice's bus applies too" );
	report.close ( desk_level ( mix, 256 ), 0.25, 1e-4, "and the voice falls back to the master" );
	report.expect ( mix.playing ( voice ) && sound::rig_bus_id ( rig, "sfx" ) == RIG_NONE, "still playing" );
	how.bus = sound::rig_bus_id ( rig, "fresh" );
	mix.stop ( voice );
	mix.play ( level, how );
	report.close ( desk_level ( mix, 256 ), 0.125, 1e-4, "the bus opened by the change works like any other" );
	report.same ( mix.counts ( ).refused, 0, "and the mixer refused nothing on the way" );
	sound::rig_gain ( rig, "fresh", 0.0f, 0 );
	report.expect ( sound::rig_apply ( rig, mix, third, 0, why ), "applying the same file again changes nothing" );
	report.close ( desk_level ( mix, 256 ), 0.25, 1e-4, "so a gain the game set stays until the file changes that bus" );
	mix.finish ( );

}

void tests::mixer_closes_and_moves_buses ( check& report ) {

	sound::clip level;
	sound::mixer mix;
	sound::voice_settings how;

	sound_fill_level ( level, 48000, 48000, 0.25f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );

	int32_t a = mix.open_bus ( MIXER_MASTER );
	int32_t b = mix.open_bus ( MIXER_MASTER );

	mix.set_bus_gain ( a, 0.5f );
	report.expect ( mix.set_bus_parent ( b, a ), "a bus can move under another" );
	how.bus = b;
	how.looping = true;

	sound::voice_id voice = mix.play ( level, how );

	report.close ( desk_level ( mix, 256 ), 0.125, 1e-6, "and is heard through its new parent" );
	mix.set_bus_parent ( a, b );
	desk_level ( mix, 256 );
	report.same ( mix.counts ( ).refused, 1, "a move that would make a loop is refused" );
	report.expect ( !mix.set_bus_parent ( MIXER_MASTER, a ) && !mix.close_bus ( MIXER_MASTER ), "the master neither moves nor closes" );
	report.expect ( mix.close_bus ( a ) && !mix.bus_claimed ( a ), "a bus closes" );
	report.close ( desk_level ( mix, 256 ), 0.25, 1e-6, "and its child goes up to the master" );
	report.same ( mix.open_bus ( MIXER_MASTER ), a, "its place is used again by the next bus" );
	mix.set_bus_gain ( a, 0.0f );
	report.expect ( mix.set_route ( voice, a ), "a playing voice can be moved to another bus" );
	report.close ( desk_level ( mix, 256 ), 0.0, 1e-6, "and is heard there at once" );
	report.expect ( !mix.set_route ( voice, 7 ), "but not to a bus that is not open" );
	mix.finish ( );

}

void tests::desk_is_named_by_the_project_and_the_shipped_game ( check& report ) {

	const char* file = "lathe project 1\nname \"Ember\"\nscene \"first.scene\"\nmodule \"../module\"\nmixer \"sound/game.mixer\"\n";
	workshop::project game;
	workshop::project back;
	stock::lines_writer written;
	stock::text why;

	report.expect ( workshop::project_read ( file, stock::length ( file ), game, why ) && game.mixer == "sound/game.mixer", why.empty ( ) ? "a project names its mixer file" : why.get ( ) );
	workshop::project_write ( game, written );
	report.expect ( workshop::project_read ( written.out.get ( ), written.out.size ( ), back, why ) && back.mixer == game.mixer, "and keeps it when written" );

	ship::game_manifest shipped;
	ship::game_manifest read;
	stock::lines_writer out;

	shipped.scene = stock::text ( "first.scene" );
	shipped.module = stock::text ( "game.dll" );
	shipped.mixer = stock::text ( "game.mixer" );
	ship::manifest_write ( shipped, out );
	report.expect ( ship::manifest_read ( out.out.get ( ), out.out.size ( ), read, why ) && read.mixer == "game.mixer", "a shipped game names its mixer file beside it" );

}

void tests::desk_tests ( suite& into ) {

	into.add ( "desk_reads_buses_sends_and_settings", desk_reads_buses_sends_and_settings );
	into.add ( "desk_writes_what_it_reads", desk_writes_what_it_reads );
	into.add ( "desk_reports_problems_at_their_line", desk_reports_problems_at_their_line );
	into.add ( "rig_plays_voices_through_the_file_buses", rig_plays_voices_through_the_file_buses );
	into.add ( "rig_reload_keeps_voices_and_reshapes_the_tree", rig_reload_keeps_voices_and_reshapes_the_tree );
	into.add ( "mixer_closes_and_moves_buses", mixer_closes_and_moves_buses );
	into.add ( "desk_is_named_by_the_project_and_the_shipped_game", desk_is_named_by_the_project_and_the_shipped_game );

}