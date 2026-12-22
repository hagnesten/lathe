#include "tests/score_tests/score_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "play/hearing/hearing.h"
#include "sound/formats/wav/wav.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/threading/threads/threads.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

tests::score_bench::~score_bench ( ) {

	mix.finish ( );
	play::conductor_stop ( band );

	if ( !root.empty ( ) )
		os::folder_remove_tree ( root );

}

void tests::score_file ( const stock::text& path, int32_t frames, float level ) {

	sound::clip made;
	stock::list < uint8_t > bytes;

	sound_fill_level ( made, SCORE_TESTS_RATE, frames, level );
	made.plane ( 0 ) [ 0 ] = 0.3f;
	sound::wav_write ( made, sound::wav_kind::FLOAT_32, bytes );
	os::file_replace ( path, bytes.data ( ), bytes.count ( ) );

}

bool tests::score_open ( check& report, score_bench& made, const char* letters ) {

	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-score", made.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	score_file ( stock::path_join ( made.root, "calm.wav" ), SCORE_TESTS_RATE * 3, 0.0625f );
	score_file ( stock::path_join ( made.root, "fight.wav" ), SCORE_TESTS_RATE * 3, 0.125f );
	score_file ( stock::path_join ( made.root, "drums.wav" ), SCORE_TESTS_RATE * 3, 0.25f );
	hearing_write ( stock::path_join ( made.root, "test.score" ), letters );

	return report.expect ( made.mix.start ( sound_plain_settings ( 1, SCORE_TESTS_RATE ) ) && play::conductor_load ( made.band, stock::path_join ( made.root, "test.score" ), why ), why.empty ( ) ? "the score loads" : why.get ( ) );

}

void tests::score_waits_for_reels ( const play::conductor& band ) {

	int64_t deadline = os::clock_now ( ) + 10000000000ll;
	bool filled = false;

	while ( !filled && os::clock_now ( ) < deadline ) {

		filled = true;

		for ( const play::music_track* one : band.reels.tracks )
			filled = filled && ( one->source.users.load ( ) == 0 || one->source.ends.load ( ) >= 0 || one->source.written.load ( ) - one->source.taken.load ( ) > SCORE_TESTS_BLOCK * 2 );

		if ( !filled )
			os::thread_yield ( );

	}

}

void tests::score_play ( score_bench& made, int32_t frames ) {

	stock::text why;

	for ( int32_t done = 0; done < frames; done += SCORE_TESTS_BLOCK ) {

		int32_t from = made.heard.count ( );

		play::conductor_follow ( made.band, made.mix, made.root, why );
		score_waits_for_reels ( made.band );
		made.heard.resize ( from + SCORE_TESTS_BLOCK );
		made.mix.mix ( made.heard.data ( ) + from, SCORE_TESTS_BLOCK );

	}

}

int64_t tests::score_first_over ( const score_bench& made, int64_t from, float level ) {

	for ( int64_t i = from; i < made.heard.count ( ); i++ )
		if ( made.heard [ static_cast < int32_t > ( i ) ] > level )
			return i;

	return -1;

}

void tests::score_files_say_what_is_wrong ( check& report ) {

	const char* right = "lathe score 1\nbus music\ntempo 90\nbeats 3\npart calm \"calm.ogg\" bars 8 gain -3\npart fight \"fight.ogg\" bars 4 tempo 140 beats 4 then calm\nlayer calm bells \"bells.ogg\" gain -96\nchange calm bar 5 tempo 100\ngo calm fight at bar fade 0.5\ngo any calm at end\nhit gong \"gong.wav\" at beat gain -6\n";
	const char* wrong [ 8 ] = {
		"lathe score 1\n",
		"lathe score 1\npart calm \"calm.ogg\"\n",
		"lathe score 1\npart any \"calm.ogg\" bars 4\n",
		"lathe score 1\npart calm \"calm.ogg\" bars 4\npart calm \"calm.ogg\" bars 4\n",
		"lathe score 1\nlayer calm bells \"bells.ogg\"\n",
		"lathe score 1\npart calm \"calm.ogg\" bars 4\nchange calm bar 5 tempo 90\n",
		"lathe score 1\npart calm \"calm.ogg\" bars 4\ngo calm fight\n",
		"lathe score 1\npart calm \"calm.ogg\" bars 4 then fight\n"
	};
	sound::score read;
	stock::text why;

	report.expect ( sound::score_read ( right, stock::length ( right ), read, why ), why.get ( ) );
	report.expect ( read.parts.count ( ) == 2 && read.parts [ 0 ].beats == 3 && read.parts [ 1 ].beats == 4 && read.parts [ 0 ].layers.count ( ) == 2 && read.hits.count ( ) == 1 && read.bus == "music", "a whole score is read" );
	report.expect ( sound::score_find_way ( read, stock::text ( "calm" ), stock::text ( "fight" ) ).fade == 0.5f && sound::score_find_way ( read, stock::text ( "fight" ), stock::text ( "calm" ) ).at == sound::score_align::END, "the way written for both parts comes before one for any" );

	for ( const char* each : wrong )
		report.expect ( !sound::score_read ( each, stock::length ( each ), read, why ) && !why.empty ( ) && read.parts.empty ( ), why.get ( ) );

}

void tests::score_finds_beats_through_tempo_changes ( check& report ) {

	const char* letters = "lathe score 1\ntempo 120\npart calm \"calm.ogg\" bars 4\nchange calm bar 3 tempo 60\n";
	sound::score read;
	stock::text why;

	sound::score_read ( letters, stock::length ( letters ), read, why );

	const sound::score_part& part = read.parts [ 0 ];

	report.close ( sound::score_seconds ( part ), 12.0, 1e-9, "two bars at 120 are 4 seconds and two at 60 are 8" );
	report.close ( sound::score_next ( part, 1.1, sound::score_align::BEAT ), 1.5, 1e-9, "after 1.1 seconds at 120 the next beat is at 1.5" );
	report.close ( sound::score_next ( part, 1.5, sound::score_align::BEAT ), 1.5, 1e-9, "and on a beat it is that one" );
	report.close ( sound::score_next ( part, 4.1, sound::score_align::BEAT ), 5.0, 1e-9, "at 60 beats are a second apart" );
	report.close ( sound::score_next ( part, 3.9, sound::score_align::BAR ), 4.0, 1e-9, "the third bar starts at 4" );
	report.close ( sound::score_next ( part, 4.1, sound::score_align::BAR ), 8.0, 1e-9, "and the fourth at 8" );
	report.close ( sound::score_next ( part, 4.1, sound::score_align::END ), 12.0, 1e-9, "the part ends at 12" );

	sound::score_place place = sound::score_find_place ( part, 6.0 );

	report.close ( place.beat, 10.0, 1e-9, "6 seconds in, ten beats have passed" );
	report.expect ( place.bar == 2 && place.tempo == 60.0f, "in the third bar, at 60" );

}

void tests::score_commands_wait_for_their_frame ( check& report ) {

	sound::clip level;
	sound::mixer mix;
	sound_take out ( 1, 4000 );

	sound_fill_level ( level, 48000, 48000, 0.5f );
	mix.start ( sound_plain_settings ( 1, 48000 ) );

	sound::voice_id one = mix.play ( level );
	sound::voice_id two = mix.play ( level );
	bool taken = true;

	{

		sound::mixer_moment moment ( mix, 1001 );

		taken = mix.stop ( one );

	}

	{

		sound::mixer_moment moment ( mix, 2002 );

		taken = taken && mix.set_volume ( two, 0.5f ) && mix.play ( level ).valid ( );

	}

	{

		sound::mixer_moment moment ( mix, 3000 );

		taken = taken && mix.stop ( two );

	}

	report.expect ( taken && mix.due == -1, "commands are taken for later" );
	mix.mix_planes ( out.planes, 2500 );
	taken = mix.forget ( two );

	float* after [ 1 ] = { out.planes [ 0 ] + 2500 };

	mix.mix_planes ( after, 1500 );
	report.close ( out.planes [ 0 ] [ 1000 ], 1.0, 0.0, "two halves are one up to frame 1000" );
	report.close ( out.planes [ 0 ] [ 1001 ], 0.5, 0.0, "at 1001, asked for before, one of them stops" );
	report.close ( out.planes [ 0 ] [ 2001 ], 0.5, 0.0, "nothing moves before 2002" );
	report.close ( out.planes [ 0 ] [ 2002 ], 0.75, 0.0, "where one halves and another starts, on the same frame" );
	report.close ( out.planes [ 0 ] [ 3500 ], 0.75, 0.0, "and a stop that was taken back does not come" );
	mix.finish ( );

}

void tests::score_parts_change_on_the_bar ( check& report ) {

	score_bench made;
	stock::text why;

	if ( !score_open ( report, made, "lathe score 1\ntempo 240\npart calm \"calm.wav\" bars 2\npart fight \"fight.wav\" bars 2\nhit gong \"drums.wav\"\n" ) )
		return;

	play::conductor_part ( made.band, made.mix, made.root, stock::text ( ), nullptr, why );
	score_play ( made, 9600 );
	report.same ( score_first_over ( made, 0, 0.28f ), SCORE_TESTS_LEAD, "the first part starts 30 ms after it is asked for" );
	report.expect ( play::conductor_part ( made.band, made.mix, made.root, stock::text ( "fight" ), nullptr, why ), why.get ( ) );
	report.same ( play::conductor_when ( made.band, made.mix, sound::score_align::BEAT ), SCORE_TESTS_LEAD + 12000, "beats at 240 a minute are 12000 frames apart" );
	score_play ( made, 57600 );

	int32_t bar = SCORE_TESTS_LEAD + 48000;

	report.same ( score_first_over ( made, SCORE_TESTS_LEAD + 1, 0.28f ), bar, "the second starts on the next bar, to the frame" );
	report.close ( made.heard [ bar - 1 ], 0.0625, 1e-6, "until then only the first is heard" );
	report.close ( made.heard [ bar + 240 ], 0.125, 1e-6, "and 5 ms later only the second" );

	play::conductor_place place = play::conductor_look ( made.band, made.mix );

	report.expect ( place.part && stock::equal ( place.part, "fight" ), "which is now the part that plays" );

}

void tests::score_parts_repeat_without_drift ( check& report ) {

	score_bench made;
	stock::text why;

	if ( !score_open ( report, made, "lathe score 1\ntempo 190\nbeats 3\npart calm \"calm.wav\" bars 2\n" ) )
		return;

	play::conductor_part ( made.band, made.mix, made.root, stock::text ( "calm" ), nullptr, why );
	score_play ( made, SCORE_TESTS_RATE * 8 );

	for ( int32_t i = 0; i < 4; i++ )
		report.same ( score_first_over ( made, SCORE_TESTS_LEAD + i * 90947 - 100, 0.28f ), SCORE_TESTS_LEAD + i * 90947, "six beats at 190 a minute are 90947 frames, and the part comes round every one of them though its file is longer" );
	report.same ( play::conductor_when ( made.band, made.mix, sound::score_align::END ), SCORE_TESTS_LEAD + 5 * 90947, "its end is where the next round starts" );

}

void tests::score_intro_goes_on_by_itself ( check& report ) {

	score_bench made;
	stock::text why;

	if ( !score_open ( report, made, "lathe score 1\ntempo 240\npart intro \"calm.wav\" bars 1 then loud\npart loud \"fight.wav\" bars 2 once\n" ) )
		return;

	play::conductor_part ( made.band, made.mix, made.root, stock::text ( ), nullptr, why );
	score_play ( made, 60000 );
	report.same ( score_first_over ( made, SCORE_TESTS_LEAD + 1, 0.28f ), SCORE_TESTS_LEAD + 48000, "after its one bar the intro goes on to the next part" );
	report.close ( made.heard [ 55000 ], 0.1875, 1e-6, "while what the file holds past its bars rings out under it" );
	score_play ( made, SCORE_TESTS_RATE * 4 );
	report.expect ( made.band.now.part == CONDUCTOR_NONE && made.heard.back ( ) == 0.0f, "a part played once ends, and nothing follows it" );

}

void tests::score_layers_fade_and_stay_set ( check& report ) {

	score_bench made;
	stock::text why;

	if ( !score_open ( report, made, "lathe score 1\ntempo 240\npart calm \"calm.wav\" bars 2\nlayer calm drums \"drums.wav\" gain -96\npart fight \"fight.wav\" bars 2\nlayer fight drums \"drums.wav\" gain -96\n" ) )
		return;

	play::conductor_part ( made.band, made.mix, made.root, stock::text ( ), nullptr, why );
	score_play ( made, 4800 );
	report.close ( made.heard [ 4000 ], 0.0625, 1e-6, "a layer 96 dB down is not heard" );
	play::conductor_layer ( made.band, made.mix, stock::text ( "drums" ), 0.0f, 0.0f, sound::score_align::BEAT );
	score_play ( made, 14400 );

	int32_t beat = SCORE_TESTS_LEAD + 12000;

	report.close ( made.heard [ beat - 1 ], 0.0625, 1e-6, "asked for on the beat, it waits for it" );
	report.close ( made.heard [ beat + 240 ], 0.3125, 1e-6, "and is there 5 ms after" );
	play::conductor_part ( made.band, made.mix, made.root, stock::text ( "fight" ), "beat", why );
	score_play ( made, 14400 );
	report.close ( made.heard.back ( ), 0.375, 1e-6, "the next part starts with its own drums up as well" );

}

void tests::score_change_of_mind_is_not_heard ( check& report ) {

	score_bench made;
	stock::text why;

	if ( !score_open ( report, made, "lathe score 1\ntempo 240\npart calm \"calm.wav\" bars 2\npart fight \"fight.wav\" bars 2\n" ) )
		return;

	play::conductor_part ( made.band, made.mix, made.root, stock::text ( ), nullptr, why );
	score_play ( made, 9600 );
	play::conductor_part ( made.band, made.mix, made.root, stock::text ( "fight" ), nullptr, why );
	score_play ( made, 9600 );
	play::conductor_part ( made.band, made.mix, made.root, stock::text ( "calm" ), nullptr, why );
	score_play ( made, SCORE_TESTS_RATE * 2 - 24000 );
	report.expect ( score_first_over ( made, SCORE_TESTS_LEAD + 1, 0.07f ) < 0 && made.heard.back ( ) == 0.0625f, "asked back before the bar, the first part plays on as if nothing had been asked" );
	report.expect ( !play::conductor_part ( made.band, made.mix, made.root, stock::text ( "dance" ), nullptr, why ) && why == "the score has no part dance", why.get ( ) );
	report.expect ( !play::conductor_part ( made.band, made.mix, made.root, stock::text ( "fight" ), "soon", why ) && why.find ( "soon" ) >= 0, why.get ( ) );

}

void tests::score_plays_from_game_code ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-band", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	score_file ( stock::path_join ( root, "calm.wav" ), SCORE_TESTS_RATE * 3, 0.0625f );
	hearing_write ( stock::path_join ( root, "game.score" ), "lathe score 1\ntempo 240\npart calm \"calm.wav\" bars 2\nhit gong \"calm.wav\"\n" );
	hearing_write ( stock::path_join ( root, "long.score" ), "lathe score 1\ntempo 60\npart calm \"calm.wav\" bars 2\n" );

	play::hearing_state state;
	lathe::sound_request ask;
	float left = 0.0f;
	float right = 0.0f;

	state.root = root;
	play::hearing_start ( state, false );
	ask.act = lathe::sound_act::SCORE;
	ask.name = "game.score";
	report.expect ( play::hearing_ask ( state, ask ), state.problem.empty ( ) ? "game code starts a score" : state.problem.get ( ) );

	for ( int32_t i = 0; i < 4; i++ )
		hearing_energy ( state, left, right );

	lathe::sound_facts facts = play::hearing_look ( state );

	report.expect ( facts.frame == HEARING_TESTS_FRAMES * 4 && facts.sample_rate == HEARING_RATE && stock::equal ( facts.part, "calm" ) && facts.bar == 0 && facts.tempo == 240.0f, "and sees where it is" );
	report.close ( facts.beat, static_cast < double > ( HEARING_TESTS_FRAMES * 4 - SCORE_TESTS_LEAD ) / 12000.0, 1e-9, "down to the part of a beat" );
	state.late.sound = 0.25f;
	play::hearing_keep_time ( state );
	report.close ( play::hearing_look ( state ).beat_heard, facts.beat - 1.0, 1e-4, "a player whose headphones are a quarter of a second late hears the beat before" );
	report.same ( facts.next_beat, SCORE_TESTS_LEAD + 24000, "the next beat is a frame of the sound clock" );
	report.same ( facts.after ( 0.5 ), facts.frame + 24000, "half a second on is 24000 frames" );
	ask.act = lathe::sound_act::HIT;
	ask.name = "gong";
	report.expect ( play::hearing_ask ( state, ask ) && state.played == 1, "a hit is played over it" );
	ask.act = lathe::sound_act::SCORE;
	ask.name = "long.score";
	report.expect ( !play::hearing_ask ( state, ask ) && state.problem.find ( "ends before its bars do" ) >= 0, state.problem.get ( ) );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::score_tests ( suite& into ) {

	into.add ( "score_files_say_what_is_wrong", score_files_say_what_is_wrong );
	into.add ( "score_finds_beats_through_tempo_changes", score_finds_beats_through_tempo_changes );
	into.add ( "score_commands_wait_for_their_frame", score_commands_wait_for_their_frame );
	into.add ( "score_parts_change_on_the_bar", score_parts_change_on_the_bar );
	into.add ( "score_parts_repeat_without_drift", score_parts_repeat_without_drift );
	into.add ( "score_intro_goes_on_by_itself", score_intro_goes_on_by_itself );
	into.add ( "score_layers_fade_and_stay_set", score_layers_fade_and_stay_set );
	into.add ( "score_change_of_mind_is_not_heard", score_change_of_mind_is_not_heard );
	into.add ( "score_plays_from_game_code", score_plays_from_game_code );

}