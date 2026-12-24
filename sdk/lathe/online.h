#pragma once

#include "basics.h"
#include "network.h"
#include "registry.h"
#include "engine.h"
#include "math.h"

namespace lathe {

	struct online {

		context* at = nullptr;

		void host ( int32_t port = LATHE_ONLINE_PORT, bool only_here = false, const char* password = nullptr, const char* level = nullptr ) const {

			online_request made;

			made.act = online_act::HOST;
			made.level = level;
			made.port = port;
			made.only_here = only_here;
			made.password = password;
			ask ( made );

		}

		void join ( const char* address, const char* password = nullptr ) const {

			online_request made;

			made.act = online_act::JOIN;
			made.address = address;
			made.password = password;
			ask ( made );

		}

		void watch ( const char* address, const char* password = nullptr ) const {

			online_request made;

			made.act = online_act::WATCH;
			made.address = address;
			made.password = password;
			ask ( made );

		}

		void share ( ) const {

			online_request made;

			made.act = online_act::SHARE;
			ask ( made );

		}

		const char* code ( ) const {

			return at->calls->online_code ? at->calls->online_code ( at ) : "";

		}

		void list ( const char* name, const char* details = nullptr ) const {

			online_request made;

			made.act = online_act::LIST;
			made.name = name;
			made.details = details;
			ask ( made );

		}

		void browse ( bool shown = true ) const {

			online_request made;

			made.act = online_act::BROWSE;
			made.shown = shown;
			ask ( made );

		}

		void seek ( const match_wish& wish ) const {

			online_request made;

			made.act = online_act::SEEK;
			made.wish = &wish;
			ask ( made );

		}

		void seek_end ( ) const {

			online_request made;

			made.act = online_act::SEEK;
			ask ( made );

		}

		int32_t listings ( const listing** out ) const {

			return at->calls->online_listings ? at->calls->online_listings ( at, out ) : 0;

		}

		void fetch ( ) const {

			online_request made;

			made.act = online_act::FETCH;
			ask ( made );

		}

		void leave ( ) const {

			ask ( online_request ( ) );

		}

		void steady ( int32_t milliseconds = 0 ) const {

			online_request made;

			made.act = online_act::STEADY;
			made.delay = milliseconds;
			ask ( made );

		}

		void meter ( bool shown ) const {

			online_request made;

			made.act = online_act::METER;
			made.shown = shown;
			ask ( made );

		}

		void talk ( bool on ) const {

			online_request made;

			made.act = online_act::TALK;
			made.shown = on;
			ask ( made );

		}

		void mute ( int32_t slot, bool on = true ) const {

			online_request made;

			made.act = online_act::MUTE;
			made.slot = slot;
			made.shown = on;
			ask ( made );

		}

		bool speaking ( int32_t slot ) const {

			return at->calls->online_speaking && at->calls->online_speaking ( at, slot );

		}

		void ask ( const online_request& request ) const {

			if ( at->calls->online_ask )
				at->calls->online_ask ( at, &request );

		}

	};

}