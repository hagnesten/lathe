#pragma once

#include "tests/suite/suite.h"
#include "tests/packed_films_tests/packed_films_tests.h"
#include "films/listing/sides/sides.h"
#include "os/network/addresses/addresses.h"
#include "os/network/tcp/tcp.h"
#include "os/threading/threads/threads.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"

#define LISTING_TESTS_PIECES 4
#define LISTING_TESTS_LONG 9
#define LISTING_TESTS_FRAMES ( LISTING_TESTS_PIECES * PACKED_FILMS_TESTS_FRAMES )
#define LISTING_TESTS_ROUNDS 6000
#define LISTING_TESTS_BROKEN 48
#define LISTING_TESTS_CASES 9
#define LISTING_TESTS_PADDING 100000
#define LISTING_TESTS_CHUNK 8192
#define LISTING_TESTS_SLOW 25000000

namespace tests {

	struct shelf_file {

		stock::text path;
		stock::list < uint8_t > bytes;
		bool unsized = false;

	};

	struct shelf_bench {

		os::tcp_socket listener;
		os::net_address place;
		os::thread thread;
		stock::atomic < int32_t > stop;
		stock::atomic < int32_t > slow;
		stock::list < shelf_file > files;

		~shelf_bench ( );

	};

	struct listing_case {

		const char* path = "";
		const char* name = "";
		bool heard = false;

	};

	struct listing_refusal {

		const char* path = "";
		const char* list = "";
		const char* why = "";

	};

	bool shelf_start ( shelf_bench& bench, check& report );

	void shelf_work ( void* given );

	void shelf_answer ( shelf_bench& bench, const os::tcp_socket& to, const stock::text& asked );

	void shelf_put ( shelf_bench& bench, const char* path, const stock::list < uint8_t >& bytes, bool unsized = false );

	void shelf_write ( shelf_bench& bench, const char* path, const stock::text& words );

	stock::text shelf_address ( const shelf_bench& bench, const char* path );

	stock::text listing_called ( const char* before, int32_t number, const char* after );

	void listing_film ( const coded_look& look, coded_film& film );

	void listing_head ( const coded_look& look, const coded_film& film, bool webm, stock::list < uint8_t >& out );

	void listing_piece_mp4 ( const coded_film& film, int32_t which, int32_t padding, stock::list < uint8_t >& out );

	void listing_piece_webm ( const coded_film& film, int32_t which, bool heard, stock::list < uint8_t >& out );

	void listing_index ( const stock::list < int32_t >& sizes, stock::list < uint8_t >& out );

	void listing_cues ( const stock::list < int32_t >& places, stock::list < uint8_t >& out );

	void listing_sides_make ( shelf_bench& bench, const coded_look& look, const char* folder, int32_t pieces, int32_t padding, bool unsized );

	void listing_sounds_make ( shelf_bench& bench );

	void listing_wholes_make ( shelf_bench& bench );

	stock::text listing_mpd ( const char* inside );

	stock::text listing_lines ( const char* folder, int32_t pieces );

	void listing_play ( check& report, const shelf_bench& bench, const listing_case& one );

	void listing_addresses_are_joined ( check& report );

	void listing_lists_are_read ( check& report );

	void listing_films_play_from_every_list ( check& report );

	void listing_films_change_with_the_network ( check& report );

	void listing_films_say_why_not ( check& report );

	void listing_films_play_on_when_a_part_is_missing ( check& report );

	void listing_survives_damage ( check& report );

	void listing_smaller_pictures_grow_smoothly ( check& report );

	void listing_tests ( suite& into );

}