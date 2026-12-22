#include "tests/song_tests/song_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/music/music.h"
#include "sound/sources/song_feed/song_feed.h"
#include "sound/sources/stream/stream.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"

void tests::song_part ( stock::list < uint8_t >& out, const char* name, const stock::list < uint8_t >& body ) {

	int32_t size = body.count ( );

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( name [ i ] ) );

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( size >> ( i * 8 ) ) );

	out.add ( body.data ( ), size );

}

void tests::song_words ( stock::list < uint8_t >& out, const int32_t* words, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		out.push ( static_cast < uint8_t > ( words [ i ] ) );
		out.push ( static_cast < uint8_t > ( words [ i ] >> 8 ) );

	}

}

void tests::song_make ( const uint8_t* track, int32_t size, int32_t division, stock::list < uint8_t >& out ) {

	const uint8_t head [ 22 ] = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, static_cast < uint8_t > ( division >> 8 ), static_cast < uint8_t > ( division ), 'M', 'T', 'r', 'k', 0, 0, static_cast < uint8_t > ( size >> 8 ), static_cast < uint8_t > ( size ) };

	out.clear ( );
	out.add ( head, 22 );
	out.add ( track, size );

}

void tests::song_bank ( stock::list < uint8_t >& out ) {

	const int32_t bags [ 4 ] = { 0, 0, 1, 0 };
	const int32_t preset_values [ 4 ] = { 41, 0, 0, 0 };
	const int32_t zones [ 4 ] = { 0, 0, 2, 0 };
	const int32_t values [ 6 ] = { 54, 1, 53, 0, 0, 0 };
	const char* order [ 7 ] = { "phdr", "pbag", "pgen", "inst", "ibag", "igen", "shdr" };
	stock::list < uint8_t > samples;
	stock::list < uint8_t > parts [ 7 ];
	stock::list < uint8_t > body;

	for ( int32_t i = 0; i < 4800; i++ ) {

		int32_t value = stock::round_to_int32 ( 16384.0 * stock::sin ( 2.0 * stock::pi * i / 96.0 ) );

		song_words ( samples, &value, 1 );

	}

	parts [ 0 ].resize ( 76 );
	parts [ 0 ] [ 0 ] = 'S';
	parts [ 0 ] [ 62 ] = 1;
	song_words ( parts [ 1 ], bags, 4 );
	song_words ( parts [ 2 ], preset_values, 4 );
	parts [ 3 ].resize ( 44 );
	parts [ 3 ] [ 42 ] = 1;
	song_words ( parts [ 4 ], zones, 4 );
	song_words ( parts [ 5 ], values, 6 );
	parts [ 6 ].resize ( 92 );

	const int32_t places [ 5 ] = { 0, 4800, 960, 3840, 48000 };

	for ( int32_t i = 0; i < 5; i++ )
		for ( int32_t b = 0; b < 4; b++ )
			parts [ 6 ] [ 20 + i * 4 + b ] = static_cast < uint8_t > ( places [ i ] >> ( b * 8 ) );

	parts [ 6 ] [ 40 ] = 60;
	parts [ 6 ] [ 44 ] = 1;

	const uint8_t kind [ 4 ] = { 's', 'f', 'b', 'k' };

	body.add ( kind, 4 );

	song_part ( body, "smpl", samples );

	for ( int32_t i = 0; i < 7; i++ )
		song_part ( body, order [ i ], parts [ i ] );

	out.clear ( );
	song_part ( out, "RIFF", body );

}

double tests::song_loudness ( const float* samples, int32_t from, int32_t count ) {

	double sum = 0.0;

	for ( int32_t i = from; i < from + count; i++ )
		sum += static_cast < double > ( samples [ i ] ) * samples [ i ];

	return stock::sqrt ( sum / count );

}

int32_t tests::song_turns ( const float* samples, int32_t from, int32_t count ) {

	int32_t turns = 0;

	for ( int32_t i = from + 1; i < from + count; i++ )
		turns += samples [ i - 1 ] < 0.0f && samples [ i ] >= 0.0f;

	return turns;

}

void tests::songs_read_tempo_and_running_status ( check& report ) {

	const uint8_t track [ ] = { 0, 0x90, 60, 100, 96, 60, 0, 0, 0xff, 0x51, 3, 0x03, 0xd0, 0x90, 0x81, 0x40, 0x90, 64, 80, 0x60, 0x80, 64, 0, 0, 0xff, 0x2f, 0 };
	stock::list < uint8_t > bytes;
	sound::note_song song;
	stock::text why;

	song_make ( track, sizeof ( track ), 96, bytes );

	if ( !report.expect ( sound::notes_read ( bytes.data ( ), bytes.count ( ), song, why ) && song.events.count ( ) == 5, why.empty ( ) ? "five events are read" : why.get ( ) ) )
		return;

	report.expect ( song.events [ 1 ].act == sound::note_act::OFF && stock::abs ( song.events [ 1 ].second - 0.5 ) < 1.0e-9, "a beat at 120 a minute is half a second, and an ON of force 0 lifts the key" );
	report.expect ( song.events [ 3 ].which == 64 && stock::abs ( song.events [ 3 ].second - 1.0 ) < 1.0e-9, "two beats at 240 a minute are another half second" );
	report.expect ( stock::abs ( song.seconds - 1.25 ) < 1.0e-9 && stock::abs ( song.loop_end - 1.25 ) < 1.0e-9, "the song lasts one and a quarter seconds" );
	song_make ( track, sizeof ( track ), 0xe728, bytes );
	report.expect ( sound::notes_read ( bytes.data ( ), bytes.count ( ), song, why ) && stock::abs ( song.events [ 1 ].second - 0.096 ) < 1.0e-9, "25 frames of 40 ticks count thousandths of a second" );

}

void tests::songs_refuse_what_is_damaged ( check& report ) {

	const uint8_t track [ ] = { 0, 0x90, 60, 100, 96, 60, 0, 0, 0xff, 0x2f, 0 };
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > bank;
	stock::text why;
	int32_t read = 0;

	song_make ( track, sizeof ( track ), 96, bytes );

	for ( int32_t size = 0; size < bytes.count ( ); size++ ) {

		sound::note_song song;

		read += sound::notes_read ( bytes.data ( ), size, song, why ) ? 1 : 0;

	}

	report.expect ( read < 8, "a song cut before its notes is refused" );
	song_bank ( bank );

	int32_t whole = bank.count ( );

	for ( int32_t size = 0; size < whole; size += size < 9600 ? 997 : 1 ) {

		stock::list < uint8_t > part;
		sound::instrument_bank made;

		part.add ( bank.data ( ), size );
		report.expect ( !sound::bank_read ( part, made, why ) || made.regions.count ( ) == 1, "a bank cut short is refused or whole" );

	}

}

void tests::songs_read_a_bank_of_instruments ( check& report ) {

	stock::list < uint8_t > bytes;
	sound::instrument_bank bank;
	stock::text why;

	song_bank ( bytes );

	if ( !report.expect ( sound::bank_read ( bytes, bank, why ), why.empty ( ) ? "the bank is read" : why.get ( ) ) )
		return;

	report.expect ( bank.presets.count ( ) == 1 && bank.presets [ 0 ].name == "S" && bank.regions.count ( ) == 1, "it holds one instrument of one sample" );

	const sound::bank_region& region = bank.regions [ 0 ];

	report.expect ( region.start == 0 && region.end == 4800 && region.loop_start == 960 && region.loop_end == 3840 && region.root == 60 && region.rate == 48000, "the sample keeps its place, loop, rate and key" );
	report.expect ( region.values [ static_cast < int32_t > ( sound::bank_value::CUT ) ] == 13500 && region.values [ static_cast < int32_t > ( sound::bank_value::LEVEL_ATTACK ) ] == -12000, "what the file leaves out has its usual value" );
	report.expect ( sound::bank_find ( bank, 0, 40 ) == &bank.presets [ 0 ] && !sound::bank_find ( bank, BANK_DRUMS, 0 ), "a missing instrument falls back to the first, and missing drums stay silent" );

}

void tests::songs_play_notes_at_their_pitch_and_time ( check& report ) {

	const uint8_t track [ ] = { 0, 0xb0, 7, 127, 96, 0x90, 60, 127, 96, 60, 0, 0, 72, 127, 96, 72, 0, 0, 0xff, 0x2f, 0 };
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > bank;
	sound::song_feed feed;
	sound::clip whole;
	stock::text why;

	song_make ( track, sizeof ( track ), 96, bytes );
	song_bank ( bank );

	if ( !report.expect ( sound::song_feed_open ( feed, bytes, bank, 48000, why ) && sound::song_feed_clip ( feed, whole ), why.empty ( ) ? "the song plays" : why.get ( ) ) )
		return;

	const float* left = whole.plane ( 0 );

	report.expect ( song_loudness ( left, 0, 24000 ) == 0.0, "it is silent for the first beat" );
	report.expect ( stock::abs ( song_turns ( left, 26400, 9600 ) - 100 ) <= 1, "key 60 plays its sample as it is, 500 turns a second" );
	report.expect ( stock::abs ( song_turns ( left, 50400, 9600 ) - 200 ) <= 1, "an octave up is 1000" );
	report.expect ( stock::abs ( song_loudness ( left, 26400, 9600 ) - 0.125 ) < 0.002, "half amplitude, half level, centered" );
	report.expect ( whole.frames >= 72000 && whole.frames < 73000, "and it ends with its last note" );

}

void tests::songs_follow_pedal_bend_and_volume ( check& report ) {

	const uint8_t track [ ] = { 0, 0xb0, 7, 127, 0, 64, 127, 0, 0x90, 60, 127, 48, 60, 0, 48, 0xb0, 64, 0, 0, 7, 64, 0, 0xe0, 127, 127, 0, 0x90, 60, 127, 96, 60, 0, 0, 0xff, 0x2f, 0 };
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > bank;
	sound::song_feed feed;
	sound::clip whole;
	stock::text why;

	song_make ( track, sizeof ( track ), 96, bytes );
	song_bank ( bank );

	if ( !report.expect ( sound::song_feed_open ( feed, bytes, bank, 48000, why ) && sound::song_feed_clip ( feed, whole ), why.empty ( ) ? "the song plays" : why.get ( ) ) )
		return;

	const float* left = whole.plane ( 0 );
	double held = song_loudness ( left, 14400, 4800 );
	double soft = song_loudness ( left, 28800, 9600 );

	report.expect ( stock::abs ( held - 0.125 ) < 0.002, "the pedal holds a lifted key" );
	report.expect ( stock::abs ( soft / held - 64.0 / 127.0 * 64.0 / 127.0 ) < 0.005, "volume falls by its square" );
	report.expect ( stock::abs ( song_turns ( left, 28800, 9600 ) - 112 ) <= 1, "a full bend is two keys up, 561 turns a second" );

}

void tests::songs_loop_and_seek_as_streams ( check& report ) {

	const uint8_t track [ ] = { 0, 0xb0, 7, 127, 96, 0xff, 6, 9, 'l', 'o', 'o', 'p', 'S', 't', 'a', 'r', 't', 0, 0x90, 60, 127, 96, 60, 0, 96, 0xff, 0x2f, 0 };
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > bank;
	sound::stream_source source;
	stock::list < float > heard;
	stock::text why;

	song_make ( track, sizeof ( track ), 96, bytes );
	song_bank ( bank );

	if ( !report.expect ( sound::stream_open_song ( source, bytes, bank, 48000, true, why ), why.empty ( ) ? "the song opens as a stream" : why.get ( ) ) )
		return;

	report.expect ( source.loop_start == 24000 && source.loop_end == 72000, "its loop runs from the marker to the end" );
	heard.resize ( 168000 );

	for ( int32_t at = 0; at < heard.count ( ); at += 480 ) {

		sound::stream_fill ( source );
		sound::stream_gather ( source, 0, at, 480, heard.data ( ) + at );
		sound::stream_release ( source, at + 480 );

	}

	for ( int32_t turn = 0; turn < 3; turn++ ) {

		report.expect ( stock::abs ( song_loudness ( heard.data ( ), 26400 + turn * 48000, 9600 ) - 0.125 ) < 0.002, "the note sounds on each time round" );
		report.expect ( song_loudness ( heard.data ( ), 52800 + turn * 48000, 9600 ) < 1.0e-4, "and rests after it" );

	}

}

void tests::songs_play_from_a_game_with_their_instruments ( check& report ) {

	const uint8_t track [ ] = { 0, 0x90, 60, 127, 96, 60, 0, 0, 0xff, 0x2f, 0 };
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > bank;
	sound::stream_source source;
	stock::text folder;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-song", folder ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( folder, "tune.mid" );

	song_make ( track, sizeof ( track ), 96, bytes );
	song_bank ( bank );
	os::file_save ( path, bytes );
	report.expect ( !play::music_open ( source, path, false, why ) && why == "it has no instruments; put tune.sf2 or instruments.sf2 beside it", why.get ( ) );
	os::file_save ( stock::path_join ( folder, "instruments.sf2" ), bank );
	report.expect ( play::music_open ( source, path, false, why ) && source.channels == 2, "the folder's instruments play it" );
	os::file_save ( stock::path_join ( folder, "tune.sf2" ), bytes );
	report.expect ( !play::music_open ( source, path, false, why ) && why == "it is not a sound bank of instruments (.sf2)", "its own instruments come first" );
	sound::stream_close ( source );
	os::folder_remove_tree ( folder );

}

void tests::song_tests ( suite& all ) {

	all.add ( "songs_read_tempo_and_running_status", songs_read_tempo_and_running_status );
	all.add ( "songs_refuse_what_is_damaged", songs_refuse_what_is_damaged );
	all.add ( "songs_read_a_bank_of_instruments", songs_read_a_bank_of_instruments );
	all.add ( "songs_play_notes_at_their_pitch_and_time", songs_play_notes_at_their_pitch_and_time );
	all.add ( "songs_follow_pedal_bend_and_volume", songs_follow_pedal_bend_and_volume );
	all.add ( "songs_loop_and_seek_as_streams", songs_loop_and_seek_as_streams );
	all.add ( "songs_play_from_a_game_with_their_instruments", songs_play_from_a_game_with_their_instruments );

}