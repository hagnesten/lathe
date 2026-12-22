#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "net/relay/notes/notes.h"
#include "net/relay/rooms/rooms.h"

#define MATCHING_EVERY 250000000ll
#define MATCHING_SILENT_MOST 5000000000ll
#define MATCHING_OPEN_MOST 15000000000ll
#define MATCHING_REACH_MILLISECONDS 10000ll
#define MATCHING_SEEKERS_MOST 4096
#define MATCHING_EACH_MOST 16

namespace net {

	struct match_party {

		uint64_t game = 0;
		relay_wish wish;
		int32_t members = 0;
		int64_t skills = 0;
		int64_t since = 0;
		bool placed = false;

	};

	void matching_seek ( relay& of, const note& asked, const os::net_address& from, int64_t now, stock::list < relay_sent >& out );

	void matching_leave ( relay& of, const note& given, const os::net_address& from );

	note_refusal matching_add ( relay& of, const note& asked, const os::net_address& from, int64_t now );

	void matching_drop ( relay& of, int32_t at );

	void matching_update ( relay& of, int64_t now );

	void matching_expire ( relay& of, int64_t now );

	void matching_parties ( relay& of, stock::list < match_party >& out );

	bool matching_same ( const match_party& a, const match_party& b );

	int64_t matching_apart ( const match_party& a, const match_party& b );

	int64_t matching_reach ( const match_party& of, int64_t now );

	bool matching_gather ( const stock::list < match_party >& parties, int32_t first, int64_t now, stock::list < int32_t >& out );

	void matching_place ( relay& of, stock::list < match_party >& parties, const stock::list < int32_t >& chosen, int64_t now );

	relay_room* matching_server ( relay& of, const match_party& match, int64_t now );

	int32_t matching_waiting ( const relay& of, const relay_seeker& like );

}