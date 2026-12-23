#include "net/sessions/rules/rules.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

constinit const net::rule_setting net::rules_settings [ RULES_COUNT ] = {
	{ "server_players", "Players", "Most players a server takes", 1.0, 1024.0, true, &session_rules::players },
	{ "server_watchers", "Watchers", "Most people a server lets watch besides its players", 0.0, 1024.0, true, &session_rules::watchers },
	{ "watch_delay", "Watch delay", "Seconds behind the players that watchers are shown the game", 0.0, 900.0, true, &session_rules::late },
	{ "seat_held", "Seat held", "Seconds the place of a player whose connection was lost is kept", 0.0, 3600.0, true, &session_rules::held },
	{ "hand_over", "Hand over", "Another player goes on hosting when the host leaves", 0.0, 1.0, true, &session_rules::hand_over },
	{ "relay_only", "Relay only", "Send a shared game through the relay alone, so that players never learn each other's addresses", 0.0, 1.0, true, &session_rules::relay_only },
	{ "snapshot_every", "Snapshot every", "Ticks between the snapshots a client is sent", 1.0, 64.0, true, &session_rules::every },
	{ "drawn_behind", "Drawn behind", "Snapshots other players are drawn behind the newest", 0.0, 16.0, false, &session_rules::behind },
	{ "drawn_behind_most", "Drawn behind at most", "Most milliseconds others are drawn behind for a player with an uneven connection", 0.0, 1000.0, true, &session_rules::furthest },
	{ "rewind_most", "Rewind", "Most milliseconds a shot puts others back, 0 to never", 0.0, 1000.0, true, &session_rules::rewind },
	{ "send_distance", "Send distance", "Meters around a player that are sent, 0 for all", 0.0, 1000000.0, false, &session_rules::distance },
	{ "client_rate", "Client rate", "Most kilobytes a second a client is sent", 8.0, 100000.0, true, &session_rules::rate },
	{ "level_rate", "Level rate", "Most kilobytes a second a joining player is sent of a level it does not have", 8.0, 100000.0, true, &session_rules::level_rate },
	{ "voice_rate", "Voice rate", "Kilobits a second of a player who talks, 0 for no voices", 0.0, 80.0, true, &session_rules::voice_rate },
	{ "voice_range", "Voice range", "Meters a voice carries from the player who talks, 0 for everywhere", 0.0, 10000.0, false, &session_rules::voice_range },
	{ "voices_heard", "Voices heard", "Most players one player hears within ten seconds, and never more than the server has room for", 1.0, 1024.0, true, &session_rules::voices_heard },
	{ "together", "Run together", "Every player's computer runs the whole game from everyone's input; otherwise the server runs it and sends what changed", 0.0, 1.0, true, &session_rules::together },
	{ "input_delay", "Input delay", "Ticks a press waits before it acts in a game run together", 0.0, FOLLOWING_TICKS_MOST, true, &session_rules::input_delay },
	{ "guess_most", "Guess most", "Most ticks a game run together goes on without the others' input, 0 to always wait for it", 0.0, FOLLOWING_TICKS_MOST, true, &session_rules::guess_most }
};

constinit const net::rule_words net::rules_worded [ RULES_WORDS ] = {
	{ "feed", "Match feed", "Components sent as JSON to other programs on this computer, with commas between them", "the names of components in one quoted text, with commas between them", &session_rules::feed },
	{ "relay", "Relay", "Address of the relay that shared games are joined through by a code, such as 203.0.113.4:27016", "the address of a relay in quotes", &session_rules::relay }
};

const net::rule_setting* net::rules_find ( const char* field ) {

	for ( const rule_setting& one : rules_settings )
		if ( stock::equal ( one.field, field ) )
			return &one;

	return nullptr;

}

bool net::rules_switch ( const rule_setting& one ) {

	return one.whole && one.least == 0.0 && one.most == 1.0;

}

bool net::rules_check ( const rule_setting& one, double value, stock::text& why ) {

	if ( value >= one.least && value <= one.most && ( !one.whole || value == stock::floor ( value ) ) )
		return true;

	why = stock::writer ( ).add ( one.field ).add ( one.whole ? " is a whole number from " : " is a number from " ).number ( static_cast < int64_t > ( one.least ) ).add ( " to " ).number ( static_cast < int64_t > ( one.most ) ).take ( );

	return false;

}

bool net::rules_set ( session_rules& into, const stock::text& field, const stock::text& value, stock::text& why ) {

	const rule_setting* one = rules_find ( field.get ( ) );
	double number = 0.0;
	stock::scanned read = stock::scan_real ( value.get ( ), value.size ( ), number );

	if ( !one || !rules_check ( *one, read.fine && read.used == value.size ( ) ? number : -1.0, why ) )
		return false;

	into.*one->value = number;

	return true;

}

void net::rules_write ( const session_rules& with, stock::lines_writer& out ) {

	const session_rules plain;
	bool changed = false;

	for ( const rule_words& one : rules_worded ) {

		const stock::text& value = with.*one.value;

		if ( value.empty ( ) )
			continue;

		stock::lines_word ( out, one.field );
		stock::lines_text ( out, value.get ( ), value.size ( ) );
		stock::lines_end ( out );

	}
	for ( const rule_setting& one : rules_settings )
		changed = changed || with.*one.value != plain.*one.value;

	if ( !changed )
		return;

	stock::lines_word ( out, "network" );

	for ( const rule_setting& one : rules_settings ) {

		stock::lines_word ( out, one.field );

		if ( one.whole )
			stock::lines_integer ( out, static_cast < int64_t > ( with.*one.value ) );
		else
			stock::lines_number ( out, with.*one.value );

	}

	stock::lines_end ( out );

}

bool net::rules_line ( const stock::lines_document& document, int32_t line ) {

	bool mine = stock::lines_word_is ( document, line, 0, "network" );

	for ( const rule_words& one : rules_worded )
		mine = mine || stock::lines_word_is ( document, line, 0, one.field );

	return mine;

}

bool net::rules_read ( const stock::lines_document& document, int32_t line, session_rules& out, stock::text& why ) {

	for ( const rule_words& one : rules_worded ) {

		const stock::lines_token* given = stock::lines_token_at ( document, line, 1 );

		if ( !stock::lines_word_is ( document, line, 0, one.field ) )
			continue;

		if ( !given || given->kind != stock::lines_kind::TEXT || stock::lines_tokens ( document, line ) != 2 ) {

			why = stock::writer ( ).add ( one.field ).add ( " takes " ).add ( one.takes ).take ( );

			return false;

		}

		out.*one.value = stock::text ( stock::lines_letters ( document, given ), given->text_size );

		return true;

	}
	for ( int32_t at = 1; at < stock::lines_tokens ( document, line ); at += 2 ) {

		const stock::lines_token* value = stock::lines_token_at ( document, line, at + 1 );
		const rule_setting* found = nullptr;

		for ( const rule_setting& one : rules_settings )
			if ( stock::lines_word_is ( document, line, at, one.field ) )
				found = &one;

		if ( !found || !value || value->kind != stock::lines_kind::NUMBER ) {

			why = stock::text ( "network takes the names of its settings, each with a number" );

			return false;

		}

		double number = value->whole ? static_cast < double > ( value->integer ) : value->number;

		if ( !rules_check ( *found, number, why ) )
			return false;

		out.*found->value = number;

	}

	return true;

}

net::speaking_rules net::rules_voice ( const session_rules& with ) {

	int32_t bytes = static_cast < int32_t > ( with.voice_rate * 1000.0 / 8.0 * SPEAKING_FRAME_SECONDS + 0.5 );

	return { bytes > 0 ? stock::max ( bytes, SPEAKING_BYTES_LEAST ) : 0, static_cast < float > ( with.voice_range ), static_cast < int32_t > ( with.voices_heard ) };

}

void net::rules_serve ( const session_rules& with, server_settings& out ) {

	out.players = static_cast < int32_t > ( with.players );
	out.watchers = static_cast < int32_t > ( with.watchers );
	out.watch_delay = with.late;
	out.held = static_cast < int64_t > ( with.held * 1.0e9 );
	out.link.rate_most = static_cast < int32_t > ( with.rate * 1000.0 );
	out.link.rate_start = stock::min ( out.link.rate_start, out.link.rate_most );
	out.link.rate_least = stock::min ( out.link.rate_least, out.link.rate_most );
	out.level_rate = static_cast < int32_t > ( with.level_rate * 1000.0 );
	out.hand_over = with.hand_over > 0.0;
	out.snapshot_every = static_cast < int32_t > ( with.every );
	out.relevance = static_cast < float > ( with.distance );
	out.history = static_cast < int64_t > ( with.rewind * 1.0e6 );
	out.together = with.together > 0.0;
	out.input_delay = static_cast < int32_t > ( with.input_delay );
	out.guesses = static_cast < int32_t > ( with.guess_most );
	out.voice = rules_voice ( with );

}

void net::rules_join ( const session_rules& with, client_settings& out ) {

	out.may_host = with.hand_over > 0.0;
	out.voice = rules_voice ( with );
	out.delay = with.behind;
	out.delay_most = with.furthest / 1000.0;

}