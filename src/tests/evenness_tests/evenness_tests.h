#pragma once

#include "tests/suite/suite.h"
#include "code/loader/host/host.h"
#include "workshop/networking/networking.h"
#include "sdk/lathe/lathe.h"

#define EVENNESS_RATE 64
#define EVENNESS_TICKS 640
#define EVENNESS_PLAYERS 3
#define EVENNESS_PRESS 0.3f
#define EVENNESS_RELEASE 0.8f

namespace tests {

	enum class evenness_cores : uint8_t {

		NONE,
		ONE,
		EVERY

	};

	struct evenness_hand {

		match::joined* player = nullptr;
		int32_t slot = 0;
		lathe::vector2 aim;
		lathe::vector2 move;

	};

	struct evenness_match {

		stock::list < uint64_t > sides [ EVENNESS_PLAYERS + 1 ];
		int32_t sounds [ EVENNESS_PLAYERS + 1 ] = { };
		int32_t marks = 0;
		int32_t wins = 0;
		int32_t blocks = 0;
		int32_t players = 0;

	};

	const char* evenness_header ( );

	const char* evenness_code ( );

	bool evenness_aim ( const evenness_hand& hand, lathe::vector2& out );

	void evenness_sample ( void* given, int64_t start, int64_t length, lathe::input& out );

	void evenness_note ( evenness_match& into, int32_t side, play::play_state& play );

	bool evenness_play ( check& report, const stock::list < code::module_entry >& modules, evenness_cores cores, evenness_match& out );

	void evenness_compare ( check& report, const evenness_match& plain, const evenness_match& other, const char* cores );

	void a_match_is_the_same_on_any_cores ( check& report );

	void evenness_tests ( suite& into );

}