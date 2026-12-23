#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "input/devices/devices.h"
#include "play/session/session.h"
#include "play/delays/delays.h"
#include "net/sessions/client_side/client_side.h"
#include "match/hosted/hosted.h"

namespace match {

	struct join_wish {

		os::net_address server;
		stock::text code;
		stock::text password;
		net::join_message asked;
		uint8_t key [ PACKETS_KEY_BYTES ] = { };

	};

	struct joined {

		play::play_state own;
		play::play_state* play = nullptr;
		net::client_side session;

		joined ( ) = default;

		joined ( const joined& ) = delete;

		joined& operator = ( const joined& ) = delete;

		~joined ( );

	};

	struct joined_hand {

		play::play_state* play = nullptr;
		const input::device_frame* held = nullptr;
		int64_t ahead = 0;
		int32_t lost = 0;

	};

	bool joined_open ( joined& of, const match_game& game, const net::sim_settings& conditions, const join_wish& wish, net::wire_hub* hub, int64_t now, stock::text& why );

	void joined_update ( joined& of, int64_t now, const input::device_frame* held, int64_t ahead );

	void joined_sample ( void* given, int64_t start, int64_t length, lathe::input& out );

	bool joined_ahead ( joined& of, const input::device_frame& held, int64_t now );

	void joined_presses ( const joined& of, play::delay_watch& presses, int64_t until, int64_t began, int64_t ended );

	double joined_part ( const joined& of, int64_t now );

	void joined_close ( joined& of, int64_t now );

}