#include "tests/desk_tests/desk_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "workshop/project/project.h"
#include "ship/manifest/manifest.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"

bool tests::desk_from ( const char* letters, sound::desk& out, stock::text& why ) {

	return sound::desk_read ( letters, stock::length ( letters ), out, why );

}

float tests::desk_level ( sound::mixer& mix, int32_t frames ) {

	sound_take out ( mix.settings.channels, frames );

	mix.mix_planes ( out.planes, frames );

	return out.planes [ 0 ] [ frames - 1 ];

}

void tests::desk_reads_buses_sends_and_settings ( check& report ) {

	const char* file = "lathe mixer 1\n# the game's mix\nvoices 128 mixed 32\nlimiter ceiling -1 release 0.2\nbus master gain -3\nbus music gain -6 mute\nbus effects\nbus steps parent effects gain -2.5 solo\nbus reverb\nsend effects reverb level -12\nsend music reverb\n";
	sound::desk made;
	stock::text why;

	if ( !report.expect ( desk_from ( file, made, why ), why.empty ( ) ? "a mixer file reads" : why.get ( ) ) )
		return;

	report.expect ( made.voices == 128 && made.mixed_voices == 32, "voices and mixed voices are read" );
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

	report.expect ( desk_from ( "lathe mixer 1\n", empty, why ) && empty.buses.count ( ) == 1 && empty.voices == DESK_VOICES && empty.mixed_voices == DESK_MIXED_VOICES, "an empty mixer is the master alone with the usual voices" );

}

void tests::desk_writes_what_it_reads ( check& report ) {

	const char* file = "lathe mixer 1\nvoices 512 mixed 48\nbus master mute\nbus music gain -4.5\nbus ui\nbus steps parent ui solo heard 6\nsend steps music level -9\nsend ui music\n";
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
		"lathe mixer 1\nvoices 10 mixed 20\n",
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
		"line 2: a bus takes parent, gain, mute, solo or heard",
		"line 2: a line starts with bus, send, effect, mood, voices or limiter",
		"line 2: the mixed voices are a whole number from 1 to the voices",
		"line 2: the master bus has no parent",
		"line 4: a send from a to b would feed a back into itself",
		"line 2: a bus takes parent, gain, mute, solo or heard",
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

void tests::desk_reads_moods_and_lays_them_on ( check& report ) {

	const char* head = "lathe mixer 1\nbus world gain -3.0\neffect world low_pass off frequency 9000.0\n";
	const char* wrong [ 7 ] [ 2 ] = {
		{ "mood under gain world -6\n", "line 4: there is no mood named under above this line" },
		{ "mood under\nmood under\n", "line 5: a mood named under is already on the mixer" },
		{ "mood under over 90\n", "line 4: a mood comes in over 0 to 60 seconds" },
		{ "mood under\nmood under gain sky -6\n", "line 5: there is no bus named sky above this line" },
		{ "mood under\nmood under gain world -6\nmood under gain world -9\n", "line 6: the mood under already sets the gain of world" },
		{ "mood under\nmood under effect world reverb size 1\n", "line 5: there is no effect named reverb on a bus named world above this line" },
		{ "mood under\nmood under effect world low_pass gain 1\n", "line 5: a low_pass takes frequency, q, on or off" }
	};
	sound::desk made;
	sound::desk back;
	stock::text why;
	stock::text file = stock::writer ( ).add ( head ).add ( "mood under over 2.0\nmood under gain world -12.0\nmood under effect world low_pass on frequency 400.0\nmood calm\n" ).take ( );

	if ( !report.expect ( desk_from ( file.get ( ), made, why ) && made.moods.count ( ) == 2, why.empty ( ) ? "a mixer file names its moods" : why.get ( ) ) )
		return;

	report.expect ( made.moods [ 0 ].seconds == 2.0f && made.moods [ 1 ].seconds == DESK_MOOD_SECONDS, "each with the time it comes in over" );

	stock::text written = sound::desk_text ( made );

	report.expect ( written == file, written.get ( ) );
	report.expect ( sound::desk_read ( written.get ( ), written.size ( ), back, why ) && sound::desk_same ( made, back ), "and they are written back as they were" );
	sound::desk_lay ( made, made.moods [ 0 ] );

	const sound::desk_effect& effect = made.buses [ 1 ].effects [ 0 ];

	report.expect ( made.buses [ 1 ].decibels == -12.0f && !effect.off && effect.values [ 0 ] == 400.0f, "a mood sets the gain, the effect and the frequency it names" );
	report.expect ( effect.values [ 1 ] == sound::catalog_about ( effect.kind ).parameters [ 1 ].usual, "and leaves the setting it does not name" );

	for ( const auto& each : wrong ) {

		stock::text broken = stock::writer ( ).add ( head ).add ( each [ 0 ] ).take ( );
		bool read = desk_from ( broken.get ( ), back, why );
		stock::writer said;

		said.add ( "refused with: " ).add ( each [ 1 ] ).add ( " (got: " ).add ( why ).letter ( ')' );
		report.expect ( !read && why == each [ 1 ], said.get ( ) );

	}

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

void tests::desk_reads_effects_and_their_mistakes ( check& report ) {

	const char* file = "lathe mixer 1\nbus music\neffect music low_shelf frequency 120 gain 3\neffect music compressor threshold -30 ratio 6 key voice\neffect music compressor name glue off\nbus voice\neffect master high_pass frequency 30\n";
	sound::desk made;
	sound::desk back;
	stock::text why;

	if ( !report.expect ( desk_from ( file, made, why ), why.empty ( ) ? "effects are read" : why.get ( ) ) )
		return;

	const sound::desk_bus& music = made.buses [ 1 ];

	report.expect ( music.effects.count ( ) == 3 && made.buses [ 0 ].effects.count ( ) == 1 && made.buses [ 2 ].effects.empty ( ), "each effect is on its bus, the master's too" );
	report.expect ( music.effects [ 0 ].kind == sound::effect_kind::LOW_SHELF && music.effects [ 0 ].values [ 0 ] == 120.0f && music.effects [ 0 ].values [ 1 ] == 0.7071f && music.effects [ 0 ].values [ 2 ] == 3.0f, "a setting named takes its value and one left out keeps its usual" );
	report.expect ( music.effects [ 1 ].key == "voice" && music.effects [ 1 ].name == "compressor" && !music.effects [ 1 ].off, "a compressor is keyed by a bus further down the file" );
	report.expect ( music.effects [ 2 ].name == "glue" && music.effects [ 2 ].off, "a second one has a name of its own and can start off" );

	stock::text written = sound::desk_text ( made );

	report.expect ( sound::desk_read ( written.get ( ), written.size ( ), back, why ) && sound::desk_same ( made, back ), why.empty ( ) ? "written, they read back as they were" : why.get ( ) );
	report.expect ( written.find ( "bus master" ) < 0 && written.find ( "effect master high_pass frequency 30" ) >= 0 && written.find ( "effect music compressor name glue off\n" ) >= 0, "with the usual settings left out" );

	const char* files [ 11 ] = {
		"lathe mixer 1\neffect a reverb\n",
		"lathe mixer 1\nbus a\neffect a echo\n",
		"lathe mixer 1\nbus a\neffect a reverb size 2\n",
		"lathe mixer 1\nbus a\neffect a reverb frequency 20\n",
		"lathe mixer 1\nbus a\neffect a delay key a\n",
		"lathe mixer 1\nbus a\neffect a reverb\neffect a reverb\n",
		"lathe mixer 1\nbus a\neffect a peak name p1\neffect a peak name p2\neffect a peak name p3\neffect a peak name p4\neffect a peak\n",
		"lathe mixer 1\nbus a\neffect a compressor key b\n",
		"lathe mixer 1\nbus a\neffect a compressor key a\n",
		"lathe mixer 1\nbus a\nbus b parent a\neffect b compressor key a\n",
		"lathe mixer 1\nbus a\nbus b\neffect a compressor key b\neffect b compressor key a\n"
	};
	const char* wanted [ 11 ] = {
		"line 2: there is no bus named a above this line",
		"line 3: there is no effect named echo",
		"line 3: the reverb's size is from 0 to 1",
		"line 3: a reverb takes size, damping, mix, predelay, name or off",
		"line 3: a delay takes no key",
		"line 4: a already has an effect named reverb; give this one another with name",
		"line 7: a bus has at most 4 effects",
		"line 3: there is no bus named b",
		"line 3: a cannot key an effect on a, because it hears a",
		"line 4: a cannot key an effect on b, because it hears b",
		"line 4: b cannot key an effect on a, because it hears a"
	};

	for ( int32_t i = 0; i < 11; i++ ) {

		sound::desk broken;
		bool read = desk_from ( files [ i ], broken, why );
		stock::writer said;

		said.add ( "effect file " ).number ( i ).add ( " is refused with: " ).add ( wanted [ i ] ).add ( " (got: " ).add ( why ).letter ( ')' );
		report.expect ( !read && why == wanted [ i ] && broken.buses.count ( ) == 1, said.get ( ) );

	}

}

void tests::rig_runs_effects_from_the_file ( check& report ) {

	sound::clip level;
	sound::mixer mix;
	sound::desk_rig rig;
	sound::desk made;
	sound::voice_settings how;
	stock::text why;

	sound_fill_level ( level, 48000, 48000, 0.25f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );
	desk_from ( "lathe mixer 1\nbus music\neffect music high_pass frequency 200\n", made, why );
	report.expect ( sound::rig_apply ( rig, mix, made, 0, why ), "a file with an effect applies" );
	how.bus = sound::rig_bus_id ( rig, "music" );
	how.looping = true;

	sound::voice_id voice = mix.play ( level, how );
	sound::effect_unit* first = rig.buses [ 1 ].effects [ 0 ].unit;

	report.close ( desk_level ( mix, 9600 ), 0.0, 1e-5, "a high pass on the bus takes a steady level away" );
	report.expect ( sound::rig_effect_enable ( rig, "music", "high_pass", false, 64 ), "game code can take an effect off" );
	report.close ( desk_level ( mix, 512 ), 0.25, 1e-6, "and the sound passes untouched" );
	sound::rig_effect_enable ( rig, "music", "high_pass", true, 64 );
	report.close ( desk_level ( mix, 9600 ), 0.0, 1e-5, "and put it back" );
	desk_from ( "lathe mixer 1\nbus music\neffect music low_pass name soft\neffect music high_pass frequency 80\n", made, why );
	report.expect ( sound::rig_apply ( rig, mix, made, 0, why ) && rig.buses [ 1 ].effects [ 1 ].unit == first && rig.buses [ 1 ].effects [ 0 ].unit != first, "a changed file keeps the effect it still has, moved down, and makes the new one" );
	desk_level ( mix, 256 );
	report.expect ( first->values [ 0 ] == 80.0f, "with its new setting" );
	report.expect ( sound::rig_effect_set ( rig, "music", "high_pass", "frequency", 120.0f, 0 ) && !sound::rig_effect_set ( rig, "music", "high_pass", "size", 1.0f, 0 ) && !sound::rig_effect_set ( rig, "music", "reverb", "size", 1.0f, 0 ), "game code sets a setting by its effect and name, and one that is not there is refused" );
	desk_level ( mix, 256 );
	report.expect ( first->values [ 0 ] == 120.0f, "and it is heard" );
	report.expect ( sound::rig_apply ( rig, mix, made, 0, why ), "applying the same file again" );
	desk_level ( mix, 256 );
	report.expect ( first->values [ 0 ] == 120.0f, "keeps what the game set" );
	desk_from ( "lathe mixer 1\nbus music\n", made, why );
	sound::rig_apply ( rig, mix, made, 0, why );
	report.same ( rig.retired.count ( ), 2, "effects gone from the file wait until the mixer has let go of them" );
	report.same ( sound::rig_reclaim ( rig ), 0, "which it has not yet" );
	report.close ( desk_level ( mix, 768 ), 0.25, 1e-6, "the sound plays on without them" );
	report.expect ( sound::rig_reclaim ( rig ) == 2 && rig.retired.empty ( ), "two blocks later they are freed" );
	report.expect ( mix.playing ( voice ) && mix.counts ( ).refused == 0, "and the mixer refused nothing" );
	mix.finish ( );

}

void tests::rig_ducks_a_bus_under_its_key ( check& report ) {

	sound::clip music;
	sound::clip speech;
	sound::mixer mix;
	sound::desk_rig rig;
	sound::desk made;
	sound::voice_settings how;
	stock::text why;

	sound_fill_level ( music, 48000, 48000, 0.25f );
	sound_fill_level ( speech, 48000, 48000, 0.5f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );
	desk_from ( "lathe mixer 1\nbus music\neffect music compressor threshold -30 ratio 10 attack 1 release 50 knee 0 key voice\nbus voice\n", made, why );

	if ( !report.expect ( sound::rig_apply ( rig, mix, made, 0, why ), why.empty ( ) ? "a compressor keyed by another bus applies" : why.get ( ) ) )
		return;

	how.looping = true;
	how.bus = sound::rig_bus_id ( rig, "music" );
	mix.play ( music, how );
	report.close ( desk_level ( mix, 4800 ), 0.25, 1e-6, "music is at full level while nobody speaks, however loud it is itself" );
	how.bus = sound::rig_bus_id ( rig, "voice" );

	sound::voice_id line = mix.play ( speech, how );
	double over = 20.0 * stock::log10 ( 0.5 ) + 30.0;
	double ducked = 0.25 * stock::exp ( -0.9 * over * 0.11512925464970228420 );
	double heard = desk_level ( mix, 9600 ) - 0.5;
	stock::writer said;

	said.add ( "while a voice speaks, music drops by nine tenths of what the voice is over the threshold: " ).fixed ( 20.0 * stock::log10 ( heard / 0.25 ), 2 ).add ( " dB against " ).fixed ( -0.9 * over, 2 );
	report.expect ( stock::abs ( heard - ducked ) < 1e-4, said.get ( ) );
	report.close ( sound::unit_reduction ( *rig.buses [ 1 ].effects [ 0 ].unit ), -0.9 * over, 0.01, "and a meter can show by how much" );
	mix.stop ( line );
	report.close ( desk_level ( mix, 48000 ), 0.25, 1e-5, "when the voice stops, the music comes back" );
	desk_from ( "lathe mixer 1\nbus voice\nbus music\nsend music voice\n", made, why );
	report.expect ( sound::rig_apply ( rig, mix, made, 0, why ), "a file where music now feeds voice, the other way around, applies" );
	report.close ( desk_level ( mix, 512 ), 0.5, 1e-5, "and is heard through both" );
	report.same ( mix.counts ( ).refused, 0, "without a refused link on the way" );

	sound::effect_unit unit;

	sound::unit_make ( unit, sound::effect_kind::COMPRESSOR, 1, 48000 );
	mix.set_bus_insert ( sound::rig_bus_id ( rig, "music" ), 0, &unit, sound::rig_bus_id ( rig, "voice" ) );
	desk_level ( mix, 256 );
	report.same ( mix.counts ( ).refused, 1, "a key from a bus that hears this one is refused by the mixer itself" );
	mix.finish ( );

}

float tests::desk_roughest ( sound::mixer& mix, int32_t frames, float& last ) {

	sound_take out ( mix.settings.channels, frames );
	float worst = 0.0f;

	mix.mix_planes ( out.planes, frames );

	for ( int32_t i = 0; i < frames; i++ ) {

		worst = stock::max ( worst, stock::abs ( out.planes [ 0 ] [ i ] - last ) );
		last = out.planes [ 0 ] [ i ];

	}

	return worst;

}

void tests::rig_changes_effects_without_clicks ( check& report ) {

	sound::clip tone;
	sound::mixer mix;
	sound::desk_rig rig;
	sound::desk made;
	sound::voice_settings how;
	stock::text why;
	float last = 0.0f;

	sound_fill_tone ( tone, 48000, 48000, 100.0, 0.25f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );
	desk_from ( "lathe mixer 1\nbus music\n", made, why );
	sound::rig_apply ( rig, mix, made, 0, why );
	how.bus = sound::rig_bus_id ( rig, "music" );
	how.looping = true;
	mix.play ( tone, how );
	desk_roughest ( mix, 4800, last );

	float plain = desk_roughest ( mix, 4800, last );
	const char* files [ 8 ] = {
		"lathe mixer 1\nbus music\neffect music reverb mix 0.5\n",
		"lathe mixer 1\nbus music\neffect music reverb mix 0.5 size 0.9 predelay 40\n",
		"lathe mixer 1\nbus music\neffect music reverb mix 0.1 size 0.2\n",
		"lathe mixer 1\nbus music\neffect music reverb off mix 0.1 size 0.2\n",
		"lathe mixer 1\nbus music\neffect music reverb off mix 0.1 size 0.2\neffect music peak frequency 100 gain 6\n",
		"lathe mixer 1\nbus music\neffect music reverb off mix 0.1 size 0.2\neffect music peak frequency 100 gain -6\n",
		"lathe mixer 1\nbus music\neffect music reverb off mix 0.1 size 0.2\neffect music peak frequency 100 gain -6\neffect music delay\n",
		"lathe mixer 1\nbus music\neffect music reverb off mix 0.1 size 0.2\neffect music peak frequency 100 gain -6\neffect music delay time 500 mix 0.6\n"
	};

	for ( int32_t i = 0; i < 8; i++ ) {

		desk_from ( files [ i ], made, why );
		sound::rig_apply ( rig, mix, made, 1024, why );

		float roughest = desk_roughest ( mix, 24000, last );
		stock::writer said;

		said.add ( "change " ).number ( i + 1 ).add ( " to the effects glides in: the largest step between two samples is " ).fixed ( roughest / plain, 2 ).add ( " times the tone's own" );
		report.expect ( roughest < plain * 3.0f, said.get ( ) );

	}

	mix.finish ( );

}

void tests::mixer_lets_silent_effects_rest ( check& report ) {

	sound::clip blip;
	sound::mixer mix;
	sound::desk_rig rig;
	sound::desk made;
	sound::voice_settings how;
	stock::text why;

	sound_fill_level ( blip, 48000, 480, 0.5f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );
	desk_from ( "lathe mixer 1\nbus room\neffect room reverb size 0.1\n", made, why );
	sound::rig_apply ( rig, mix, made, 0, why );
	how.bus = sound::rig_bus_id ( rig, "room" );
	mix.play ( blip, how );

	sound_take tail ( 1, 4800 );

	mix.mix_planes ( tail.planes, 4800 );
	report.expect ( tail.peak ( 3000, 4800 ) > 0.0001f, "a reverb rings on after its sound has ended" );
	desk_level ( mix, 48000 * 5 );
	report.expect ( mix.buses [ how.bus ].quiet == 48000 * MIXER_TAIL_SECONDS, "once it has been silent for longer than any effect remembers, it rests" );
	mix.play ( blip, how );
	mix.mix_planes ( tail.planes, 4800 );
	report.expect ( tail.peak ( 3000, 4800 ) > 0.0001f && mix.buses [ how.bus ].quiet < 48000, "and the next sound wakes it" );
	mix.finish ( );

}

void tests::desk_tests ( suite& into ) {

	into.add ( "desk_reads_buses_sends_and_settings", desk_reads_buses_sends_and_settings );
	into.add ( "desk_writes_what_it_reads", desk_writes_what_it_reads );
	into.add ( "desk_reports_problems_at_their_line", desk_reports_problems_at_their_line );
	into.add ( "desk_reads_moods_and_lays_them_on", desk_reads_moods_and_lays_them_on );
	into.add ( "rig_plays_voices_through_the_file_buses", rig_plays_voices_through_the_file_buses );
	into.add ( "rig_reload_keeps_voices_and_reshapes_the_tree", rig_reload_keeps_voices_and_reshapes_the_tree );
	into.add ( "mixer_closes_and_moves_buses", mixer_closes_and_moves_buses );
	into.add ( "desk_is_named_by_the_project_and_the_shipped_game", desk_is_named_by_the_project_and_the_shipped_game );
	into.add ( "desk_reads_effects_and_their_mistakes", desk_reads_effects_and_their_mistakes );
	into.add ( "rig_runs_effects_from_the_file", rig_runs_effects_from_the_file );
	into.add ( "rig_ducks_a_bus_under_its_key", rig_ducks_a_bus_under_its_key );
	into.add ( "rig_changes_effects_without_clicks", rig_changes_effects_without_clicks );
	into.add ( "mixer_lets_silent_effects_rest", mixer_lets_silent_effects_rest );

}