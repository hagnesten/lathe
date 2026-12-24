#pragma once

#include "basics.h"
#include "graphics.h"
#include "network.h"

namespace lathe {

	enum class web_act : int32_t {
		ASK,
		LOOK,
		SAY,
		HEAR,
		END

	};

	enum class web_state : int32_t {

		NONE,
		WAITING,
		OPEN,
		DONE,
		FAILED

	};

	struct web_request {

		const char* address = nullptr;
		const char* method = "GET";
		const char* headers = nullptr;
		const void* body = nullptr;
		int64_t size = 0;
		bool words = false;
		const char* trusted = nullptr;
		float seconds = 30.0f;
		int64_t most = 16777216;

	};

	struct web_answer {

		web_state state = web_state::NONE;
		int32_t status = 0;
		const char* headers = "";
		const char* body = "";
		int64_t size = 0;
		bool words = false;
		const char* problem = "";

	};

	enum class seat_act : int32_t {

		ALLOWED,
		ALLOW,
		FORBID,
		REMOVE,
		VOICE

	};

	struct seat_request {

		seat_act act = seat_act::ALLOWED;
		int32_t slot = -1;
		const char* right = "";
		uint32_t talks = 1;
		uint32_t hears = 1;

	};

	struct bus_facts {

		bool heard = false;
		float level = 0.0f;
		float peak = 0.0f;
		float loudness = -100.0f;
		float loudness_short = -100.0f;
		float loudness_whole = -100.0f;
		float bands [ 24 ] = { };
		float rise = 0.0f;
		int32_t strikes = 0;
		int64_t struck = -1;

	};

	enum class microphone_act : int32_t {

		LOOK,
		OPEN,
		CLOSE,
		READ,
		HEAR,
		QUIET,
		PLAY,
		SAVE,
		NAME

	};

	struct microphone_request {

		microphone_act act = microphone_act::LOOK;
		const char* name = nullptr;
		float value = 1.0f;
		float* samples = nullptr;
		char* text = nullptr;
		int32_t room = 0;
		int32_t index = 0;

	};

	struct microphone_facts {

		bool open = false;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		float level = 0.0f;
		float peak = 0.0f;
		int64_t frames = 0;

	};

	enum class osc_kind : int32_t {

		NOTHING,
		NUMBER,
		WHOLE,
		WORDS,
		SWITCH

	};

	struct osc_value {

		osc_kind kind = osc_kind::NOTHING;
		float number = 0.0f;
		int32_t whole = 0;
		int32_t words = 0;

	};

	struct osc_message {

		char address [ LATHE_OSC_ADDRESS_MOST ] = { };
		osc_value values [ LATHE_OSC_VALUES_MOST ];
		int32_t count = 0;
		char words [ LATHE_OSC_WORDS_MOST ] = { };

		osc_message ( ) = default;

		explicit osc_message ( const char* where ) {

			for ( int32_t i = 0; i + 1 < LATHE_OSC_ADDRESS_MOST && where [ i ]; i++ )
				address [ i ] = where [ i ];

		}

		bool is ( const char* where ) const {

			int32_t i = 0;

			while ( address [ i ] && address [ i ] == where [ i ] )
				i++;

			return address [ i ] == where [ i ];

		}

		osc_message& add ( float number ) {

			if ( count < LATHE_OSC_VALUES_MOST )
				values [ count++ ] = { osc_kind::NUMBER, number, static_cast < int32_t > ( number ), 0 };

			return *this;

		}

		osc_message& add_whole ( int32_t whole ) {

			if ( count < LATHE_OSC_VALUES_MOST )
				values [ count++ ] = { osc_kind::WHOLE, static_cast < float > ( whole ), whole, 0 };

			return *this;

		}

		float number ( int32_t index ) const {

			return index >= 0 && index < count ? values [ index ].number : 0.0f;

		}

		const char* text ( int32_t index ) const {

			return index >= 0 && index < count && values [ index ].kind == osc_kind::WORDS ? words + values [ index ].words : "";

		}

	};

	enum class osc_act : int32_t {

		LISTEN,
		READ,
		SEND,
		CLOSE

	};

	struct osc_request {

		osc_act act = osc_act::LISTEN;
		int32_t port = 0;
		bool network = false;
		const char* to = nullptr;
		const osc_message* from = nullptr;
		osc_message* into = nullptr;

	};

}