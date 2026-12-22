#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "net/transport/endpoint/endpoint.h"
#include "net/sessions/levels/levels.h"
#include "net/sessions/seating/seating.h"

namespace net {

	enum class fetch_state : uint8_t {

		JOINING,
		FETCHING,
		DONE,
		FAILED

	};

	struct level_fetch {

		endpoint link;
		level_pack wanted;
		stock::text password;
		stock::text root;
		stock::list < int32_t > missing;
		int32_t next = 0;
		stock::list < uint8_t > bytes;
		int64_t asked = 0;
		int64_t kept = 0;
		fetch_state state = fetch_state::JOINING;
		link_end ended = link_end::NONE;
		stock::text problem;

		level_fetch ( ) = default;

		level_fetch ( const level_fetch& ) = delete;

		level_fetch& operator = ( const level_fetch& ) = delete;

	};

	bool fetching_open ( level_fetch& of, const link_settings& settings, const os::net_address& server, wire_hub* hub, int64_t now );

	void fetching_update ( level_fetch& of, int64_t now );

	void fetching_message ( level_fetch& of, const stock::list < uint8_t >& bytes );

	void fetching_ask ( level_fetch& of );

	void fetching_keep ( level_fetch& of );

	void fetching_fail ( level_fetch& of, const stock::text& why );

	int64_t fetching_got ( const level_fetch& of );

}