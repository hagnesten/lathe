#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/network/addresses/addresses.h"
#include "match/hosted/hosted.h"
#include "match/feeding/feeding.h"
#include "play/taping/taping.h"
#include "play/logging/logging.h"

#define DEDICATED_REPORT_EVERY 10000000000ll
#define DEDICATED_BEHIND_MOST 1000000000ll

namespace program {

	int32_t dedicated_run ( const stock::list < stock::text >& arguments );

	bool dedicated_address ( const stock::list < stock::text >& arguments, os::net_address& out, stock::text& why );

	int32_t dedicated_serve ( const stock::list < stock::text >& arguments, const stock::text& name, match::match_game& game );

	bool dedicated_identity ( const stock::text& path, uint8_t* out, stock::text& why );

	void dedicated_relay ( const stock::list < stock::text >& arguments, net::session_rules& rules );

	void dedicated_code ( const net::route& through, net::route_state& known );

	int32_t dedicated_repeat ( const match::match_game& game, const stock::text& path );

	bool dedicated_tape ( play::game_tape& into, match::hosted& of, const match::match_game& game, const char* path );

	void dedicated_note ( play::game_tape& into, match::hosted& of );

	int32_t dedicated_loop ( match::hosted& of, match::match_feed& feed, play::game_tape& tape, play::log_file& log, int32_t most );

	void dedicated_tell ( play::telling_state& from, play::log_file& log, int64_t& told );

	void dedicated_fail ( const char* what, const stock::text& why );

}