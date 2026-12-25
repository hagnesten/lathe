#pragma once
#include "tests/suite/suite.h"
#include "tests/films_tests/films_tests.h"
#include "films/files/packets/packets.h"
#include "films/files/reading/reading.h"
#include "video/coins/coins.h"

#define PACKED_FILMS_TESTS_FRAMES 6
#define PACKED_FILMS_TESTS_LOOKS 4
#define PACKED_FILMS_TESTS_DAMAGED 1200
#define PACKED_FILMS_TESTS_RATE 48000
#define PACKED_FILMS_TESTS_STEP 4800

namespace tests {

	enum class coded_box : int32_t {

		IVF,
		WEBM,
		MKV,
		MP4,
		MP4_PARTS,
		COUNT

	};

	struct coded_look {

		int32_t width = 96;
		int32_t height = 80;
		int32_t depth = 8;
		int32_t across = 1;
		int32_t down = 1;
		uint32_t seed = 1;
		uint32_t sums [ PACKED_FILMS_TESTS_FRAMES ] = { };
		films::track_codec codec = films::track_codec::VP9;
		int32_t kind = 0;

	};

	struct coded_bits {

		stock::list < uint8_t >& out;
		int32_t used = 0;

		void put ( uint32_t value, int32_t count );

	};

	struct coded_film {

		stock::list < stock::list < uint8_t > > pictures;
		stock::list < stock::list < uint8_t > > clear;
		stock::list < stock::list < uint8_t > > heard;
		stock::list < int64_t > heard_at;
		stock::list < uint8_t > setup;
		const char* codec = "";
		int32_t channels = 0;
		int32_t delay = 0;
		bool coarse = false;
		double length = 0.0;

	};

	uint32_t coded_dice ( uint32_t& state, uint32_t below );

	void coded_noise ( uint32_t& state, int32_t count, stock::list < uint8_t >& out );

	void coded_packet ( uint32_t& state, int32_t which, const coded_look& look, stock::list < uint8_t >& out );

	void coded_unit ( uint32_t kind, const stock::list < uint8_t >& inside, stock::list < uint8_t >& out );

	void coded_packet_av1 ( uint32_t& state, int32_t which, const coded_look& look, stock::list < uint8_t >& out );

	void coded_change ( video::coin_writer& to, int32_t value, int32_t bits );

	void coded_segments_vp8 ( uint32_t& state, bool key, int32_t step, int32_t level, video::coin_writer& to );

	void coded_odds_vp8 ( uint32_t& state, bool key, video::coin_writer& to );

	void coded_packet_vp8 ( uint32_t& state, int32_t which, const coded_look& look, stock::list < uint8_t >& out );

	const char* coded_name ( const coded_look& look, const char* vp8, const char* vp9, const char* av1 );

	void coded_stream ( const coded_look& look, stock::list < stock::list < uint8_t > >& out );

	void coded_big ( uint64_t value, int32_t count, stock::list < uint8_t >& out );

	void coded_little ( uint64_t value, int32_t count, stock::list < uint8_t >& out );

	void coded_part ( uint32_t id, const stock::list < uint8_t >& inside, stock::list < uint8_t >& out );

	void coded_whole ( uint32_t id, uint64_t value, stock::list < uint8_t >& out );

	void coded_words ( uint32_t id, const char* words, stock::list < uint8_t >& out );

	void coded_block ( int32_t track, int32_t at, bool key, bool simple, const stock::list < uint8_t >& bytes, stock::list < uint8_t >& out );

	void coded_ivf ( const coded_look& look, const coded_film& film, stock::list < uint8_t >& out );

	void coded_webm ( const coded_look& look, const coded_film& film, bool plain, stock::list < uint8_t >& out );

	void coded_box_add ( const char* name, const stock::list < uint8_t >& inside, stock::list < uint8_t >& out );

	void coded_mp4_track ( const coded_look& look, const coded_film& film, bool heard, bool parts, uint32_t start, stock::list < uint8_t >& out );

	void coded_mp4 ( const coded_look& look, const coded_film& film, bool parts, stock::list < uint8_t >& out );

	void coded_make ( coded_box in, const coded_look& look, const coded_film& film, stock::list < uint8_t >& out );

	extern const coded_look coded_looks [ PACKED_FILMS_TESTS_LOOKS ];

	extern const coded_look coded_looks_av1 [ PACKED_FILMS_TESTS_LOOKS ];

	extern const coded_look coded_looks_vp8 [ PACKED_FILMS_TESTS_LOOKS ];

	bool coded_match ( const coded_look& look, int32_t threads, stock::text& said );

	void coded_plain_sound ( coded_film& film );

	bool coded_vorbis_sound ( coded_film& film, sound::clip& wanted, stock::text& why );

	uint32_t coded_sum ( const films::frame& of );

	void vp9_pictures_match_other_decoders ( check& report );

	void av1_pictures_match_other_decoders ( check& report );

	void vp8_pictures_match_other_decoders ( check& report );

	void vp8_pictures_are_the_ones_their_writer_kept ( check& report );

	void vp8_films_pass_over_hidden_pictures ( check& report );

	void vp8_survives_damage ( check& report );

	void av1_films_start_from_what_their_file_says ( check& report );

	void coded_play ( check& report, const coded_look& look );

	void coded_films_play_from_every_container ( check& report );

	void coded_films_keep_what_is_clear ( check& report );

	void coded_films_are_heard ( check& report );

	void coded_films_start_their_sound_on_time ( check& report );

	void coded_films_show_every_frame_of_rounded_times ( check& report );

	void coded_films_name_what_they_cannot_read ( check& report );

	void coded_rename ( stock::list < uint8_t >& bytes, const char* from, const char* to );

	void coded_films_survive_damage ( check& report );

	void packed_films_tests ( suite& into );

}