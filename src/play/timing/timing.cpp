#include "play/timing/timing.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

double play::timing_step ( const timing& with ) {

	return 1.0 / static_cast < double > ( with.rate > 0 ? with.rate : TIMING_RATE );

}

int64_t play::timing_interval ( const timing& with ) {

	double speed = with.speed > 0.0 ? with.speed : 1.0;

	return static_cast < int64_t > ( TIMING_SECOND * timing_step ( with ) / speed + 0.5 );

}

bool play::timing_default ( const timing& with ) {

	timing plain;

	return with.rate == plain.rate && with.catch_up == plain.catch_up && with.speed == plain.speed && with.smooth == plain.smooth;

}

bool play::timing_check ( const timing& with, stock::text& why ) {

	if ( with.rate < TIMING_RATE_LEAST || with.rate > TIMING_RATE_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "the tick rate is a whole number of ticks a second from " ).number ( TIMING_RATE_LEAST ).add ( " to " ).number ( TIMING_RATE_MOST ).get ( ) );

		return false;

	}

	if ( with.catch_up < 1 || with.catch_up > TIMING_CATCH_UP_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "catching up runs from 1 to " ).number ( TIMING_CATCH_UP_MOST ).add ( " ticks a frame" ).get ( ) );

		return false;

	}

	if ( !( with.speed >= TIMING_SPEED_LEAST && with.speed <= TIMING_SPEED_MOST ) ) {

		why = stock::text ( "the speed is from 0.01 to 100 times real time" );

		return false;

	}

	return true;

}

void play::timing_write ( const timing& with, stock::lines_writer& out ) {

	if ( timing_default ( with ) )
		return;

	stock::lines_word ( out, "simulation" );
	stock::lines_word ( out, "rate" );
	stock::lines_integer ( out, with.rate );
	stock::lines_word ( out, "catch_up" );
	stock::lines_integer ( out, with.catch_up );
	stock::lines_word ( out, "speed" );
	stock::lines_number ( out, with.speed );
	stock::lines_word ( out, "smooth" );
	stock::lines_integer ( out, with.smooth ? 1 : 0 );
	stock::lines_end ( out );

}

bool play::timing_read ( const stock::lines_document& document, int32_t line, timing& out, stock::text& why ) {

	int32_t count = stock::lines_tokens ( document, line );

	if ( count % 2 != 1 ) {

		why = stock::text ( "simulation takes pairs of a setting and its value" );

		return false;

	}

	for ( int32_t at = 1; at + 1 < count; at += 2 ) {

		const stock::lines_token* key = stock::lines_token_at ( document, line, at );
		const stock::lines_token* value = stock::lines_token_at ( document, line, at + 1 );

		if ( !key || key->kind != stock::lines_kind::WORD || !value || value->kind != stock::lines_kind::NUMBER ) {

			why = stock::text ( "simulation takes a setting's name, then a number" );

			return false;

		}

		bool whole = value->whole;

		if ( stock::lines_word_is ( document, line, at, "rate" ) && whole ) {

			out.rate = static_cast < int32_t > ( value->integer );

		} else if ( stock::lines_word_is ( document, line, at, "catch_up" ) && whole ) {

			out.catch_up = static_cast < int32_t > ( value->integer );

		} else if ( stock::lines_word_is ( document, line, at, "speed" ) ) {

			out.speed = whole ? static_cast < double > ( value->integer ) : value->number;

		} else if ( stock::lines_word_is ( document, line, at, "smooth" ) && whole && ( value->integer == 0 || value->integer == 1 ) ) {

			out.smooth = value->integer == 1;

		} else {

			why = stock::text ( "simulation knows rate and catch_up as whole numbers, speed, and smooth as 0 or 1" );

			return false;

		}

	}

	return timing_check ( out, why );

}

bool play::timing_field ( const stock::text& field ) {

	return field == "tick_rate" || field == "catch_up" || field == "speed" || field == "smooth";

}

bool play::timing_set ( timing& into, const stock::text& field, const stock::text& value, stock::text& why ) {

	timing changed = into;
	int64_t whole = 0;
	double real = 0.0;
	bool counted = stock::scan_number ( value.get ( ), value.size ( ), whole ).fine;

	if ( field == "smooth" ) {

		if ( !( value == "on" ) && !( value == "off" ) ) {

			why = stock::text ( "smooth is on or off" );

			return false;

		}

		into.smooth = value == "on";

		return true;

	}

	if ( field == "speed" ) {

		if ( !stock::scan_real ( value.get ( ), value.size ( ), real ).fine ) {

			why = stock::text ( "the speed is a number, 1 for real time" );

			return false;

		}

		changed.speed = real;

	} else if ( !counted ) {

		why = stock::text ( stock::writer ( ).add ( "the " ).add ( field ).add ( " is a whole number" ).get ( ) );

		return false;

	} else if ( field == "tick_rate" ) {

		changed.rate = static_cast < int32_t > ( whole );

	} else if ( field == "catch_up" ) {

		changed.catch_up = static_cast < int32_t > ( whole );

	} else {

		why = stock::text ( "the simulation settings are tick_rate, catch_up, speed and smooth" );

		return false;

	}

	if ( !timing_check ( changed, why ) )
		return false;

	into = changed;

	return true;

}