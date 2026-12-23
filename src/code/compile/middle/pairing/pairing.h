#pragma once

#include "code/compile/middle/repeats/repeats.h"

#define PAIRING_JOIN ( IR_LANES_BOTH | 0x14 )
#define PAIRING_FLIP ( IR_LANES_BOTH | 0x57 )
#define PAIRING_SECOND ( IR_LANES_66 | IR_LANES_BYTE | 0x70 )
#define PAIRING_SECOND_LANES 0x55
#define PAIRING_SAVES 2
#define PAIRING_JOINS 3
#define PAIRING_MOST_APART 16

namespace code {

	enum class pairing_kind : uint8_t {

		WORKED,
		READ,
		WRITTEN,
		MERGED,
		CONSTANT,
		JOINED

	};

	struct pairing_pair {

		pairing_kind kind = pairing_kind::WORKED;
		int32_t first = -1;
		int32_t second = -1;
		int32_t block = -1;
		int32_t left = -1;
		int32_t right = -1;
		stock::list < int32_t > incoming;
		int32_t taken = 0;
		int32_t value = -1;
		bool ready = false;

	};

	struct pairing_half {

		int32_t value = -1;
		int32_t block = -1;
		int32_t place = -1;
		int32_t next = -1;

	};

	struct pairing_state {

		ir_function* into = nullptr;
		repeats_state memory;
		stock::list < pairing_pair > pairs;
		stock::list < int32_t > pair_of;
		stock::list < pairing_half > halves;
		stock::list < int32_t > place;
		stock::list < stock::list < int32_t > > users;
		int32_t worth = 0;

	};

	void pairing_run ( ir_function& into );

	void pairing_study ( pairing_state& s );

	void pairing_seeds ( pairing_state& s, int32_t block );

	bool pairing_try ( pairing_state& s, int32_t first, int32_t second );

	void pairing_undo ( pairing_state& s, int32_t kept );

	int32_t pairing_make ( pairing_state& s, int32_t first, int32_t second, int32_t block );

	int32_t pairing_add ( pairing_state& s, pairing_kind kind, int32_t first, int32_t second, int32_t block );

	void pairing_take ( pairing_state& s, int32_t pair, int32_t first, int32_t second );

	void pairing_merge ( pairing_state& s, int32_t pair );

	bool pairing_fits ( const pairing_state& s, int32_t first, int32_t second );

	bool pairing_next_to ( const pairing_state& s, int32_t first, int32_t second );

	bool pairing_folds ( const pairing_state& s, int32_t value );

	bool pairing_waits ( const pairing_state& s, int32_t early, int32_t late );

	bool pairing_passes ( const pairing_state& s, int32_t early, int32_t late );

	int32_t pairing_late ( const pairing_state& s, const pairing_pair& pair );

	int32_t pairing_apart ( const pairing_state& s, const pairing_pair& pair, int32_t value );

	void pairing_emit ( pairing_state& s, int32_t pair );

	void pairing_ready ( pairing_state& s, int32_t pair );

	void pairing_split ( pairing_state& s, const pairing_pair& pair );

	void pairing_uses ( pairing_state& s );

	void pairing_sink ( pairing_state& s );

	void pairing_block ( pairing_state& s, int32_t block );

}