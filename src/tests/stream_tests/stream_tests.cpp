#include "tests/stream_tests/stream_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "tests/sound_files_tests/sound_files_tests.h"
#include "tests/vorbis_data/vorbis_data.h"
#include "tests/flac_tools/flac_tools.h"
#include "tests/mp3_tools/mp3_tools.h"
#include "sound/formats/wav/wav.h"
#include "sound/formats/ogg/ogg.h"
#include "sound/formats/vorbis/decoding/decoding.h"
#include "sound/formats/vorbis/bits/bits.h"
#include "sound/formats/pressed/pressed.h"
#include "sound/formats/reading/reading.h"
#include "sound/mixing/mixer/mixer.h"
#include "content/packs/mounting/mounting.h"
#include "content/packs/writing/writing.h"
#include "play/hearing/hearing.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "os/threading/threads/threads.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "image/output/output.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::stream_long_wav ( const stock::text& path, sound::clip& whole ) {

	sound::clip made;
	stock::list < uint8_t > bytes;
	sound::wav_facts facts;
	uint64_t seed = 7;
	int32_t frames = STREAM_TESTS_WAV_SECONDS * 48000;

	made.make ( 2, 48000, frames );

	for ( int32_t i = 0; i < frames; i++ ) {

		seed = seed * 6364136223846793005ull + 1442695040888963407ull;

		float noise = static_cast < float > ( static_cast < int64_t > ( seed >> 40 ) - 8388608 ) / 83886080.0f;

		made.plane ( 0 ) [ i ] = static_cast < float > ( 0.4 * stock::sin ( stock::tau * 220.0 * i / 48000.0 ) ) + noise;
		made.plane ( 1 ) [ i ] = static_cast < float > ( 0.4 * stock::sin ( stock::tau * 330.0 * i / 48000.0 ) ) - noise;

	}

	sound::wav_write ( made, sound::wav_kind::PCM_16, bytes );
	os::file_replace ( path, bytes.data ( ), bytes.count ( ) );
	sound::wav_read ( bytes.data ( ), bytes.count ( ), whole, facts );

}

bool tests::stream_long_ogg ( const stock::text& path, int32_t repeats ) {

	sound::ogg_stream parsed;
	sound::vorbis_decoder decoder;
	stock::text why;

	if ( !sound::ogg_read ( vorbis_two_tones, VORBIS_DATA_TWO_TONES, parsed, why ) || parsed.packets.count ( ) < 4 )
		return false;

	const uint8_t* base = parsed.bytes.data ( );
	const sound::ogg_packet* heads = parsed.packets.data ( );

	if ( !sound::decoding_start ( decoder, base + heads [ 0 ].from, heads [ 0 ].size, base + heads [ 1 ].from, heads [ 1 ].size, base + heads [ 2 ].from, heads [ 2 ].size, why ) )
		return false;

	stock::list < uint8_t > file;
	stream_page_writer pages;
	int64_t granule = 0;
	int32_t previous = 0;
	int32_t mode_bits = sound::vorbis_ilog ( static_cast < uint32_t > ( decoder.setup.modes.count ( ) - 1 ) );

	pages.out = &file;
	stream_page_add ( pages, base + heads [ 0 ].from, heads [ 0 ].size );
	pages.granule = 0;
	stream_page_flush ( pages, OGG_FIRST );
	stream_page_add ( pages, base + heads [ 1 ].from, heads [ 1 ].size );
	stream_page_add ( pages, base + heads [ 2 ].from, heads [ 2 ].size );
	pages.granule = 0;
	stream_page_flush ( pages, 0 );

	for ( int32_t r = 0; r < repeats; r++ ) {

		for ( int32_t k = 3; k < parsed.packets.count ( ); k++ ) {

			const sound::ogg_packet& one = parsed.packets [ k ];
			sound::vorbis_bits bits = sound::vorbis_bits_over ( base + one.from, one.size );

			sound::vorbis_read ( bits, 1 );

			int32_t mode = static_cast < int32_t > ( sound::vorbis_read ( bits, mode_bits ) );

			if ( mode >= decoder.setup.modes.count ( ) )
				continue;

			int32_t size_now = decoder.setup.blocks [ decoder.setup.modes [ mode ].long_block ? 1 : 0 ];

			if ( previous > 0 )
				granule += previous / 4 + size_now / 4;

			previous = size_now;

			if ( pages.body.count ( ) + one.size > STREAM_TESTS_PAGE || pages.lacing.count ( ) + one.size / 255 + 1 > 255 )
				stream_page_flush ( pages, 0 );

			stream_page_add ( pages, base + one.from, one.size );
			pages.granule = granule;

		}

	}

	stream_page_flush ( pages, OGG_LAST );

	return os::file_replace ( path, file.data ( ), file.count ( ) ) == os::file_error::NONE;

}

void tests::stream_page_add ( stream_page_writer& pages, const uint8_t* bytes, int32_t size ) {

	int32_t left = size;

	pages.body.add ( bytes, size );

	while ( left >= 255 ) {

		pages.lacing.push ( 255 );
		left -= 255;

	}

	pages.lacing.push ( static_cast < uint8_t > ( left ) );

}

void tests::stream_page_flush ( stream_page_writer& pages, uint8_t flags ) {

	if ( pages.lacing.empty ( ) )
		return;

	int32_t start = pages.out->count ( );
	int32_t length = OGG_HEADER + pages.lacing.count ( ) + pages.body.count ( );

	pages.out->resize ( start + length );

	uint8_t* page = pages.out->data ( ) + start;

	page [ 0 ] = 'O';
	page [ 1 ] = 'g';
	page [ 2 ] = 'g';
	page [ 3 ] = 'S';
	page [ 4 ] = 0;
	page [ 5 ] = flags;
	stock::write_le64 ( page + 6, static_cast < uint64_t > ( pages.granule ) );
	stock::write_le32 ( page + 14, pages.serial );
	stock::write_le32 ( page + 18, pages.sequence++ );
	stock::write_le32 ( page + 22, 0 );
	page [ 26 ] = static_cast < uint8_t > ( pages.lacing.count ( ) );

	for ( int32_t i = 0; i < pages.lacing.count ( ); i++ )
		page [ OGG_HEADER + i ] = pages.lacing [ i ];

	for ( int32_t i = 0; i < pages.body.count ( ); i++ )
		page [ OGG_HEADER + pages.lacing.count ( ) + i ] = pages.body [ i ];

	stock::write_le32 ( page + 22, sound::ogg_page_crc ( page, length ) );
	pages.body.clear ( );
	pages.lacing.clear ( );
	pages.granule = -1;

}

bool tests::stream_drain ( sound::stream_source& source, const sound::clip& whole, int64_t from, int64_t count, bool wrap, stock::text& why ) {

	stock::list < float > buffer;
	int64_t done = 0;

	buffer.resize ( 1024 );

	while ( done < count ) {

		sound::stream_fill ( source );

		int64_t have = source.written.load ( ) - done;

		if ( !sound::stream_ready ( source ) || have <= 0 ) {

			why = stock::writer ( ).add ( "the stream ran dry at frame " ).number ( done ).take ( );

			return false;

		}

		int32_t part = static_cast < int32_t > ( stock::min ( stock::min ( static_cast < int64_t > ( 1024 ), count - done ), have ) );

		for ( int32_t c = 0; c < source.channels; c++ ) {

			sound::stream_gather ( source, c, done, part, buffer.data ( ) );

			for ( int32_t i = 0; i < part; i++ ) {

				int64_t at = from + done + i;

				if ( wrap && whole.has_loop ( ) && at >= whole.loop_end )
					at = whole.loop_start + ( at - whole.loop_start ) % ( whole.loop_end - whole.loop_start );
				else if ( wrap )
					at %= whole.frames;

				float wanted = at < whole.frames ? whole.plane ( c ) [ at ] : 0.0f;

				if ( buffer [ i ] == wanted )
					continue;

				why = stock::writer ( ).add ( "frame " ).number ( done + i ).add ( " of channel " ).number ( c ).add ( " is " ).real ( buffer [ i ] ).add ( ", not " ).real ( wanted ).take ( );

				return false;

			}

		}

		sound::stream_release ( source, done + part );
		done += part;

	}

	return true;

}

void tests::stream_wav_plays_like_the_whole_file ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stream", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "long.wav" );
	sound::clip whole;
	stock::text why;

	stream_long_wav ( path, whole );

	int64_t before = stock::memory_bytes ( );
	sound::stream_source source;

	if ( report.expect ( sound::stream_open ( source, path, false, 0, why ), why.empty ( ) ? "a long WAV file opens as a stream" : why.get ( ) ) ) {

		report.expect ( source.kind == sound::stream_kind::WAV && source.channels == 2 && source.frames == whole.frames, "with its channels and length read from the header" );

		int64_t held = stock::memory_bytes ( ) - before;
		int64_t decoded = static_cast < int64_t > ( whole.frames ) * whole.channels * static_cast < int64_t > ( sizeof ( float ) );
		stock::writer said;

		said.add ( "the stream holds " ).bytes ( held ).add ( ", not the " ).bytes ( decoded ).add ( " the whole file takes decoded" );
		report.expect ( held < decoded / 8, said.get ( ) );
		report.expect ( stream_drain ( source, whole, 0, whole.frames, false, why ), why.empty ( ) ? "streamed in chunks, every frame is the same as the file decoded whole" : why.get ( ) );
		report.expect ( source.ends.load ( ) == whole.frames && source.underruns.load ( ) == 0, "and the stream ends where the file does" );
		report.expect ( stock::memory_bytes ( ) - before < decoded / 8, "it never grew while it played" );

	}

	sound::stream_close ( source );
	os::folder_remove_tree ( root );

}

void tests::stream_wav_kind_bytes ( const stream_wav_kind& kind, stock::list < uint8_t >& out ) {

	stock::random_state random = stock::random_seeded ( kind.code );
	stock::list < uint8_t > extra;
	stock::list < uint8_t > data;
	int32_t blocks = kind.block_frames > 1 ? STREAM_TESTS_BLOCKS : 100000;

	data.resize ( blocks * kind.block );

	for ( uint8_t& one : data )
		one = static_cast < uint8_t > ( stock::random_next ( random ) );

	if ( kind.code == WAV_FORMAT_FLOAT )
		for ( int32_t i = 0; i + 4 <= data.count ( ); i += 4 )
			stock::write_le32 ( data.data ( ) + i, stock::float_bits ( static_cast < float > ( data [ i ] ) / 256.0f - 0.5f ) );

	if ( kind.block_frames > 1 )
		image::put_le16 ( extra, static_cast < uint32_t > ( kind.block_frames ) );

	if ( kind.code == WAV_FORMAT_MICROSOFT ) {

		image::put_le16 ( extra, 2 );
		image::put_le16 ( extra, 256 );
		image::put_le16 ( extra, 0 );
		image::put_le16 ( extra, 512 );
		image::put_le16 ( extra, 0xff00 );

		for ( int32_t i = 0; i < data.count ( ); i += kind.block )
			for ( int32_t c = 0; c < kind.channels; c++ )
				data [ i + c ] &= 1;

	}

	sound_files_wav ( kind.code, kind.channels, kind.block, kind.bits, extra, data, blocks * kind.block_frames - ( kind.block_frames > 1 ? 100 : 0 ), out );

}

void tests::stream_every_wav_kind_plays_like_the_whole_file ( check& report ) {

	constexpr stream_wav_kind kinds [ ] = {
		{ "8-bit", WAV_FORMAT_PCM, 1, 1, 8 },
		{ "24-bit", WAV_FORMAT_PCM, 2, 6, 24 },
		{ "32-bit", WAV_FORMAT_PCM, 1, 4, 32 },
		{ "float", WAV_FORMAT_FLOAT, 2, 8, 32 },
		{ "A-law", WAV_FORMAT_A_LAW, 1, 1, 8 },
		{ "mu-law", WAV_FORMAT_MU_LAW, 2, 2, 8 },
		{ "IMA", WAV_FORMAT_IMA, 2, 256, 4, 249 },
		{ "Microsoft adaptive", WAV_FORMAT_MICROSOFT, 1, 70, 4, 128 }
	};
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stream-kinds", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "kind.wav" );

	for ( const stream_wav_kind& kind : kinds ) {

		stock::list < uint8_t > bytes;
		sound::clip whole;
		sound::wav_facts facts;
		sound::stream_source source;
		stock::text why;

		stream_wav_kind_bytes ( kind, bytes );
		os::file_replace ( path, bytes.data ( ), bytes.count ( ) );

		bool read = sound::wav_read ( bytes.data ( ), bytes.count ( ), whole, facts ) == sound::wav_status::OK;
		bool fine = read && sound::stream_open ( source, path, false, 0, why ) && source.frames == whole.frames && stream_drain ( source, whole, 0, whole.frames, false, why );

		report.expect ( fine, stock::writer ( ).add ( kind.name ).add ( " samples stream as the whole file reads: " ).add ( why ).take ( ).get ( ) );
		fine = read && sound::stream_open ( source, path, true, 12345, why ) && stream_drain ( source, whole, 12345, whole.frames, true, why );
		report.expect ( fine, stock::writer ( ).add ( kind.name ).add ( " samples start in the middle and loop: " ).add ( why ).take ( ).get ( ) );
		sound::stream_close ( source );

	}

	os::folder_remove_tree ( root );

}

void tests::stream_ogg_plays_like_the_whole_file ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stream", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "long.ogg" );
	stock::list < uint8_t > bytes;
	sound::clip whole;
	stock::text why;

	if ( !report.expect ( stream_long_ogg ( path, STREAM_TESTS_OGG_REPEATS ) && os::file_load ( path, bytes ) == os::file_error::NONE, "a long Ogg Vorbis file is made from the test file's packets" ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	report.expect ( sound::decoding_ogg ( bytes.data ( ), bytes.count ( ), whole, why ), why.empty ( ) ? "and decodes whole" : why.get ( ) );
	bytes = stock::list < uint8_t > ( );

	int64_t before = stock::memory_bytes ( );
	sound::stream_source source;

	if ( report.expect ( sound::stream_open ( source, path, false, 0, why ), why.empty ( ) ? "it opens as a stream" : why.get ( ) ) ) {

		stock::writer said;

		said.add ( "its length comes from the last page: " ).number ( source.frames ).add ( " frames, " ).number ( whole.frames ).add ( " decoded whole" );
		report.expect ( source.kind == sound::stream_kind::OGG && source.frames == whole.frames && source.channels == whole.channels, said.get ( ) );
		report.expect ( stream_drain ( source, whole, 0, whole.frames, false, why ), why.empty ( ) ? "streamed packet by packet, every frame is the same as decoding it whole" : why.get ( ) );
		report.expect ( source.ends.load ( ) == whole.frames, "and it ends on the last page's frame" );

		int64_t held = stock::memory_bytes ( ) - before;
		int64_t decoded = static_cast < int64_t > ( whole.frames ) * whole.channels * static_cast < int64_t > ( sizeof ( float ) );

		report.expect ( held < decoded / 2, "while holding less than half the decoded sound" );

	}

	sound::stream_close ( source );
	os::folder_remove_tree ( root );

}

void tests::stream_flac_and_mp3_play_like_the_whole_file ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stream-packed", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::list < int64_t > samples [ 2 ];
	stock::list < uint8_t > files [ 2 ];
	flac_plan plan;

	plan.block = 4096;
	sound_files_waves ( samples, 2, 700000, 16, 9 );
	flac_build ( plan, samples, 2, files [ 0 ] );

	for ( int32_t i = 0; i < 40; i++ ) {

		stock::list < uint8_t > part;
		mp3_plan notes;

		notes.reserved = true;
		notes.notes [ 0 ].line = 20 + i * 11;
		mp3_build ( notes, part );
		files [ 1 ].add ( part.data ( ), part.count ( ) );

	}

	for ( int32_t k = 0; k < 2; k++ ) {

		const char* name = k == 0 ? "FLAC" : "MP3";
		stock::text path = stock::path_join ( root, name );
		sound::clip whole;
		sound::stream_source source;
		stock::text why;

		os::file_replace ( path, files [ k ].data ( ), files [ k ].count ( ) );

		bool fine = sound::reading_clip ( files [ k ].data ( ), files [ k ].count ( ), whole, why ) && sound::stream_open ( source, path, false, 0, why ) && source.held.frames == 0 && stream_drain ( source, whole, 0, whole.frames, false, why );

		report.expect ( fine, stock::writer ( ).add ( name ).add ( " streams as the whole file reads: " ).add ( why ).take ( ).get ( ) );
		fine = sound::stream_open ( source, path, true, whole.frames - 70001, why ) && stream_drain ( source, whole, whole.frames - 70001, whole.frames, true, why );
		report.expect ( fine, stock::writer ( ).add ( name ).add ( " starts near the end and loops: " ).add ( why ).take ( ).get ( ) );
		sound::stream_seek ( source, 300007 );
		sound::stream_fill ( source );
		fine = stream_drain ( source, whole, 300007, 20000, false, why );
		report.expect ( fine, stock::writer ( ).add ( name ).add ( " goes back to a frame: " ).add ( why ).take ( ).get ( ) );
		sound::stream_close ( source );

	}

	os::folder_remove_tree ( root );

}

void tests::stream_plays_from_a_pack ( check& report ) {

	const char* names [ 3 ] = { "music/long.wav", "music/long.ogg", "music/pressed.wav" };
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stream-pack", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text away = stock::path_join ( root, "away" );
	stock::text pack = stock::path_join ( root, "game.billet" );
	stock::list < content::billet_source > files;
	stock::list < uint8_t > bytes;
	content::billet_report made;
	sound::clip wave;
	stock::text why;

	os::folder_create ( stock::path_join ( root, "music" ) );
	stream_long_wav ( stock::path_join ( root, names [ 0 ] ), wave );
	stream_long_ogg ( stock::path_join ( root, names [ 1 ] ), STREAM_TESTS_OGG_REPEATS );
	sound::pressed_write ( wave, bytes );
	os::file_replace ( stock::path_join ( root, names [ 2 ] ), bytes.data ( ), bytes.count ( ) );

	for ( const char* name : names ) {

		content::billet_source one;

		one.path = stock::text ( name );
		one.file = stock::path_join ( root, name );
		files.push ( one );

	}

	if ( !report.expect ( content::billet_write ( pack, files, nullptr, made, why ) && content::mounting_add ( away, pack, why ), why.get ( ) ) )
		return;

	for ( const char* name : names ) {

		sound::clip whole;
		sound::stream_source source;

		os::file_load ( stock::path_join ( root, name ), bytes );

		bool fine = sound::reading_clip ( bytes.data ( ), bytes.count ( ), whole, why ) && play::music_open ( source, stock::path_join ( away, name ), false, why );

		report.expect ( fine && stream_drain ( source, whole, 0, whole.frames, false, why ), stock::writer ( ).add ( name ).add ( " streams out of a pack, sample for sample: " ).add ( why ).take ( ).get ( ) );
		sound::stream_close ( source );

	}

	content::mounting_drop ( away );
	os::folder_remove_tree ( root );

}

void tests::stream_shipped_music_sets_and_scores_play ( check& report ) {

	const char* names [ 4 ] = { "tone.wav", "steps.sounds", "calm.score", "sounds/coin.wav" };
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stream-ship", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text away = stock::path_join ( root, "away" );
	stock::text pack = stock::path_join ( root, "game.billet" );
	stock::list < content::billet_source > files;
	stock::list < uint8_t > bytes;
	stock::list < float > frames;
	content::billet_report made;
	play::hearing_state state;
	sound::clip tone;
	stock::text why;

	tone.make ( 1, HEARING_RATE, HEARING_RATE * 2 );

	for ( int32_t i = 0; i < tone.frames; i++ )
		tone.plane ( 0 ) [ i ] = 0.5f;

	sound::wav_write ( tone, sound::wav_kind::FLOAT_32, bytes );
	os::folder_create ( stock::path_join ( root, "sounds" ) );
	os::file_replace ( stock::path_join ( root, names [ 0 ] ), bytes.data ( ), bytes.count ( ) );
	os::file_replace ( stock::path_join ( root, names [ 3 ] ), bytes.data ( ), bytes.count ( ) );
	hearing_write ( stock::path_join ( root, names [ 1 ] ), "lathe sounds 1\nsound \"tone.wav\"\n" );
	hearing_write ( stock::path_join ( root, names [ 2 ] ), "lathe score 1\ntempo 120\npart calm \"tone.wav\" bars 1\n" );

	for ( const char* name : names ) {

		content::billet_source one;

		one.path = stock::text ( name );
		one.file = stock::path_join ( root, name );
		files.push ( one );

	}

	if ( !report.expect ( content::billet_write ( pack, files, nullptr, made, why ) && content::mounting_add ( away, pack, why ), why.get ( ) ) )
		return;

	frames.resize ( HEARING_TESTS_FRAMES * 2 );

	for ( int32_t which = 0; which < 4; which++ ) {

		lathe::sound_request one;

		one.act = which == 0 ? lathe::sound_act::MUSIC : which == 2 ? lathe::sound_act::SCORE : lathe::sound_act::PLAY;
		one.name = which == 3 ? "coin" : names [ which ];
		state.root = away;
		play::hearing_start ( state, false );

		bool taken = which % 2 == 0 ? play::hearing_ask ( state, one ) : play::hearing_play ( state, one.name, "", 1.0f, 1.0f );

		state.mixer.mix ( frames.data ( ), HEARING_TESTS_FRAMES );
		report.expect ( taken, stock::writer ( ).add ( names [ which ] ).add ( " plays from a pack: " ).add ( state.problem ).take ( ).get ( ) );
		report.close ( frames [ HEARING_TESTS_FRAMES * 2 - 2 ], 0.5 * 0.70710678, 1e-4, "and is heard" );
		play::hearing_stop ( state );

	}

	content::mounting_drop ( away );
	os::folder_remove_tree ( root );

}

void tests::stream_seeks_and_loops_without_a_seam ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stream", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text wav_path = stock::path_join ( root, "long.wav" );
	stock::text ogg_path = stock::path_join ( root, "long.ogg" );
	stock::list < uint8_t > bytes;
	sound::clip wav_whole;
	sound::clip ogg_whole;
	stock::text why;

	stream_long_wav ( wav_path, wav_whole );
	stream_long_ogg ( ogg_path, STREAM_TESTS_OGG_REPEATS );
	os::file_load ( ogg_path, bytes );
	sound::decoding_ogg ( bytes.data ( ), bytes.count ( ), ogg_whole, why );

	const stock::text* paths [ 2 ] = { &wav_path, &ogg_path };
	const sound::clip* wholes [ 2 ] = { &wav_whole, &ogg_whole };
	const char* names [ 2 ] = { "WAV", "Ogg Vorbis" };

	for ( int32_t k = 0; k < 2; k++ ) {

		const sound::clip& whole = *wholes [ k ];
		int64_t frames = whole.frames;
		const int64_t places [ 5 ] = { 77777, frames / 2 + 13, 4097, frames - 5000, 0 };
		sound::stream_source source;
		stock::writer said;
		bool fine = sound::stream_open ( source, *paths [ k ], false, 123457, why ) && stream_drain ( source, whole, 123457, 20000, false, why );

		said.add ( "a " ).add ( names [ k ] ).add ( " stream opened partway starts at that frame" );
		report.expect ( fine, fine ? said.get ( ) : why.get ( ) );

		for ( int64_t place : places ) {

			int64_t count = stock::min ( static_cast < int64_t > ( 9000 ), frames - place );

			sound::stream_seek ( source, place );
			fine = stream_drain ( source, whole, place, count, false, why );
			said = stock::writer ( );
			said.add ( "a " ).add ( names [ k ] ).add ( " stream seeks to frame " ).number ( place ).add ( fine ? " exactly" : ": " ).add ( fine ? "" : why.get ( ) );
			report.expect ( fine && sound::stream_position ( source, count ) == place + count, said.get ( ) );

		}

		sound::stream_close ( source );
		fine = sound::stream_open ( source, *paths [ k ], true, frames - 3000, why ) && stream_drain ( source, whole, frames - 3000, 12000, true, why );
		said = stock::writer ( );
		said.add ( "a looping " ).add ( names [ k ] ).add ( " stream runs from its end into its start without a seam" ).add ( fine ? "" : ": " ).add ( fine ? "" : why.get ( ) );
		report.expect ( fine && source.ends.load ( ) < 0, said.get ( ) );
		report.expect ( sound::stream_position ( source, 4000 ) == 1000, "and its position wraps with it" );
		sound::stream_close ( source );

	}

	os::folder_remove_tree ( root );

}

void tests::stream_fill_until_read ( void* given ) {

	stream_filler& filler = *static_cast < stream_filler* > ( given );

	while ( filler.stopping.load ( ) == 0 ) {

		sound::stream_fill ( *filler.source );
		os::thread_yield ( );

	}

}

void tests::stream_fills_while_it_is_read ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stream", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "long.ogg" );
	stock::list < uint8_t > bytes;
	sound::clip whole;
	stock::text why;
	sound::stream_source source;
	stream_filler filler;
	os::thread thread;

	stream_long_ogg ( path, STREAM_TESTS_OGG_REPEATS );
	os::file_load ( path, bytes );
	sound::decoding_ogg ( bytes.data ( ), bytes.count ( ), whole, why );

	bool fine = sound::stream_open ( source, path, false, 0, why );

	filler.source = &source;
	thread.start ( stream_fill_until_read, &filler );

	stock::list < float > buffer;
	int64_t done = 0;
	int64_t frames = whole.frames;
	int64_t deadline = os::clock_now ( ) + 30000000000ll;

	buffer.resize ( 512 );

	while ( fine && done < frames && os::clock_now ( ) < deadline ) {

		int64_t have = source.written.load ( ) - done;

		if ( have <= 0 ) {

			os::thread_yield ( );

			continue;

		}

		int32_t part = static_cast < int32_t > ( stock::min ( stock::min ( static_cast < int64_t > ( 512 ), frames - done ), have ) );

		for ( int32_t c = 0; c < source.channels && fine; c++ ) {

			sound::stream_gather ( source, c, done, part, buffer.data ( ) );

			for ( int32_t i = 0; i < part && fine; i++ )
				fine = buffer [ i ] == whole.plane ( c ) [ done + i ];

		}

		sound::stream_release ( source, done + part );
		done += part;

	}

	filler.stopping.store ( 1 );
	thread.join ( );

	stock::writer said;

	said.add ( "filled on one thread while another reads it, all " ).number ( done ).add ( " frames are the same as the file decoded whole" );
	report.expect ( fine && done == frames, said.get ( ) );
	sound::stream_close ( source );
	os::folder_remove_tree ( root );

}

void tests::stream_voice_sounds_like_a_clip_voice ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stream", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "long.wav" );
	sound::clip whole;
	stock::text why;

	stream_long_wav ( path, whole );

	const float pitches [ 2 ] = { 1.0f, 1.5f };

	for ( float pitch : pitches ) {

		sound::stream_source source;
		sound::mixer streamed;
		sound::mixer clipped;
		sound::voice_settings how;
		sound_take one ( 2, 480 );
		sound_take two ( 2, 480 );
		bool same = true;

		sound::stream_open ( source, path, false, 0, why );
		streamed.start ( sound_plain_settings ( 2, 48000 ) );
		clipped.start ( sound_plain_settings ( 2, 48000 ) );
		how.pitch = pitch;

		sound::voice_id voice = streamed.play_stream ( source, how );

		clipped.play ( whole, how );

		for ( int32_t block = 0; block < 400 && same; block++ ) {

			sound::stream_fill ( source );
			streamed.mix_planes ( one.planes, 480 );
			clipped.mix_planes ( two.planes, 480 );

			for ( int32_t c = 0; c < 2; c++ )
				for ( int32_t i = 0; i < 480; i++ )
					same = same && one.planes [ c ] [ i ] == two.planes [ c ] [ i ];

		}

		stock::writer said;

		said.add ( "a voice playing the stream at pitch " ).real ( pitch ).add ( " sounds exactly like one playing the file decoded whole" );
		report.expect ( same && source.underruns.load ( ) == 0, said.get ( ) );
		report.expect ( streamed.playing ( voice ) && streamed.position ( voice ) == static_cast < int64_t > ( 400 * 480 * pitch ), "and reports where it is in the file" );
		streamed.finish ( );
		clipped.finish ( );
		report.expect ( source.users.load ( ) == 0, "and lets go of the stream when the mixer stops" );
		sound::stream_close ( source );

	}

	os::folder_remove_tree ( root );

}

void tests::stream_voice_waits_for_a_seek ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-stream", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "long.wav" );
	sound::clip whole;
	sound::stream_source source;
	sound::mixer mixer;
	sound_take out ( 2, 480 );
	stock::text why;

	stream_long_wav ( path, whole );
	sound::stream_open ( source, path, false, 0, why );
	mixer.start ( sound_plain_settings ( 2, 48000 ) );

	sound::voice_id voice = mixer.play_stream ( source );
	bool silent = true;
	bool right = true;

	mixer.mix_planes ( out.planes, 480 );
	mixer.seek ( voice, 1000000 );

	for ( int32_t block = 0; block < 3; block++ ) {

		mixer.mix_planes ( out.planes, 480 );

		for ( int32_t i = 0; i < 480; i++ )
			silent = silent && out.planes [ 0 ] [ i ] == 0.0f;

	}

	report.expect ( silent && mixer.playing ( voice ) && source.underruns.load ( ) == 0, "a voice whose stream is still seeking stays silent and keeps its place" );
	sound::stream_fill ( source );
	mixer.mix_planes ( out.planes, 480 );

	for ( int32_t i = 0; i < 480; i++ )
		right = right && out.planes [ 0 ] [ i ] == whole.plane ( 0 ) [ 1000000 + i ];

	report.expect ( right && mixer.position ( voice ) == 1000480, "and goes on from the asked frame once the stream is filled" );
	mixer.finish ( );
	sound::stream_close ( source );
	os::folder_remove_tree ( root );

}

void tests::stream_crossfade_keeps_the_power_even ( check& report ) {

	sound::clip clips [ 2 ];
	sound::mixer mixer;
	sound_take out ( 2, 480 );
	sound::voice_settings how;
	float least = 1.0f;
	float most = 0.0f;
	float middle = 0.0f;

	for ( int32_t k = 0; k < 2; k++ ) {

		clips [ k ].make ( 2, 48000, 48000 );

		for ( int32_t i = 0; i < 48000; i++ )
			clips [ k ].plane ( k ) [ i ] = 0.5f;

	}

	mixer.start ( sound_plain_settings ( 2, 48000 ) );

	sound::voice_id leaving = mixer.play ( clips [ 0 ] );

	mixer.mix_planes ( out.planes, 480 );
	how.fade_in = 9600;
	how.crossfade = true;
	mixer.play ( clips [ 1 ], how );
	mixer.stop ( leaving, 9600, true );

	for ( int32_t block = 0; block < 20; block++ ) {

		mixer.mix_planes ( out.planes, 480 );

		for ( int32_t i = 0; i < 480; i++ ) {

			float left = out.planes [ 0 ] [ i ];
			float right = out.planes [ 1 ] [ i ];
			float power = stock::sqrt ( left * left + right * right );

			least = stock::min ( least, power );
			most = stock::max ( most, power );

		}

		if ( block == 9 )
			middle = out.planes [ 1 ] [ 479 ];

	}

	stock::writer said;

	said.add ( "two sounds of level 0.5 crossfade between " ).real ( least ).add ( " and " ).real ( most ).add ( ", and halfway the new one is at " ).real ( middle );
	report.expect ( least > 0.4999f && most < 0.5001f && stock::abs ( middle - 0.353553f ) < 0.0001f, said.get ( ) );
	report.expect ( !mixer.playing ( leaving ), "the sound that left has ended" );
	mixer.finish ( );

}

void tests::stream_tests ( suite& into ) {

	into.add ( "stream_wav_plays_like_the_whole_file", stream_wav_plays_like_the_whole_file );
	into.add ( "stream_every_wav_kind_plays_like_the_whole_file", stream_every_wav_kind_plays_like_the_whole_file );
	into.add ( "stream_ogg_plays_like_the_whole_file", stream_ogg_plays_like_the_whole_file );
	into.add ( "stream_flac_and_mp3_play_like_the_whole_file", stream_flac_and_mp3_play_like_the_whole_file );
	into.add ( "stream_plays_from_a_pack", stream_plays_from_a_pack );
	into.add ( "stream_shipped_music_sets_and_scores_play", stream_shipped_music_sets_and_scores_play );
	into.add ( "stream_seeks_and_loops_without_a_seam", stream_seeks_and_loops_without_a_seam );
	into.add ( "stream_fills_while_it_is_read", stream_fills_while_it_is_read );
	into.add ( "stream_voice_sounds_like_a_clip_voice", stream_voice_sounds_like_a_clip_voice );
	into.add ( "stream_voice_waits_for_a_seek", stream_voice_waits_for_a_seek );
	into.add ( "stream_crossfade_keeps_the_power_even", stream_crossfade_keeps_the_power_even );

}