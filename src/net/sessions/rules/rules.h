#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "net/sessions/server_side/server_side.h"
#include "net/sessions/client_side/client_side.h"

#define RULES_COUNT 19
#define RULES_WORDS 2

namespace net {

	struct session_rules {

		double players = 16.0;
		double watchers = 0.0;
		double late = 0.0;
		double held = 60.0;
		double hand_over = 0.0;
		double level_rate = 4000.0;
		double every = 1.0;
		double behind = 2.0;
		double furthest = 150.0;
		double rewind = 300.0;
		double distance = 0.0;
		double rate = 128.0;
		double together = 0.0;
		double input_delay = 2.0;
		double guess_most = 8.0;
		double relay_only = 0.0;
		double voice_rate = 24.0;
		double voice_range = 0.0;
		double voices_heard = 128.0;
		stock::text feed;
		stock::text relay;

	};

	struct rule_setting {

		const char* field;
		const char* title;
		const char* note;
		double least;
		double most;
		bool whole;
		double session_rules::* value;

	};

	struct rule_words {

		const char* field;
		const char* title;
		const char* note;
		const char* takes;
		stock::text session_rules::* value;

	};

	extern const rule_setting rules_settings [ RULES_COUNT ];

	extern const rule_words rules_worded [ RULES_WORDS ];

	const rule_setting* rules_find ( const char* field );

	bool rules_switch ( const rule_setting& one );

	bool rules_check ( const rule_setting& one, double value, stock::text& why );

	bool rules_set ( session_rules& into, const stock::text& field, const stock::text& value, stock::text& why );

	void rules_write ( const session_rules& with, stock::lines_writer& out );

	bool rules_line ( const stock::lines_document& document, int32_t line );

	bool rules_read ( const stock::lines_document& document, int32_t line, session_rules& out, stock::text& why );

	speaking_rules rules_voice ( const session_rules& with );

	void rules_serve ( const session_rules& with, server_settings& out );

	void rules_join ( const session_rules& with, client_settings& out );

}