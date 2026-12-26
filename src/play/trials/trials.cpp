#include "play/trials/trials.h"
#include "play/deeds/deeds.h"
#include "stock/formats/json/json.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const char* play::trials_act_name ( trial_act act ) {

	const char* names [ static_cast < int32_t > ( trial_act::COUNT ) ] = { "hold", "send", "expect" };

	return names [ static_cast < int32_t > ( act ) ];

}

const char* play::trials_test_name ( trial_test test ) {

	const char* names [ static_cast < int32_t > ( trial_test::COUNT ) ] = { "above", "below", "at_least", "at_most", "equal", "not_equal", "exists", "gone" };

	return names [ static_cast < int32_t > ( test ) ];

}

bool play::trials_act_find ( const char* name, trial_act& out ) {

	for ( int32_t i = 0; name && i < static_cast < int32_t > ( trial_act::COUNT ); i++ ) {

		if ( !( stock::text ( trials_act_name ( static_cast < trial_act > ( i ) ) ) == name ) )
			continue;

		out = static_cast < trial_act > ( i );

		return true;

	}

	return false;

}

bool play::trials_test_find ( const char* name, trial_test& out ) {

	for ( int32_t i = 0; name && i < static_cast < int32_t > ( trial_test::COUNT ); i++ ) {

		if ( !( stock::text ( trials_test_name ( static_cast < trial_test > ( i ) ) ) == name ) )
			continue;

		out = static_cast < trial_test > ( i );

		return true;

	}

	return false;

}

bool play::trials_read ( const char* letters, int32_t size, trial& out, stock::text& why ) {

	stock::json_document json;

	out = trial ( );

	if ( size > TRIALS_FILE_MOST || !stock::json_read ( letters, size, json ) ) {

		why = stock::text ( size > TRIALS_FILE_MOST ? "a trial file is at most 1 MB" : "the trial file is not JSON" );

		return false;

	}

	auto text = [ & ] ( int32_t node, const char* name ) {

		const char* found = stock::json_text_of ( json, stock::json_member ( json, node, name ) );

		return stock::text ( found ? found : "" );

	};

	auto number = [ & ] ( int32_t node, const char* name, float fallback ) {

		return static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, name ), static_cast < double > ( fallback ) ) );

	};

	int32_t steps = stock::json_member ( json, 0, "steps" );

	out.scene = text ( 0, "scene" );
	out.seconds = number ( 0, "seconds", out.seconds );
	out.faults = stock::json_truth_of ( json, stock::json_member ( json, 0, "faults" ), false );

	for ( int32_t i = 0; stock::json_item ( json, steps, i ) >= 0; i++ ) {

		int32_t node = stock::json_item ( json, steps, i );
		stock::text act = text ( node, "act" );
		stock::text test = text ( node, "test" );
		trial_step made;

		if ( !trials_act_find ( act.get ( ), made.act ) || ( !test.empty ( ) && !trials_test_find ( test.get ( ), made.test ) ) ) {

			why = stock::writer ( ).add ( "step " ).number ( i ).add ( " has an act or a test that is not known: " ).add ( act ).letter ( ' ' ).add ( test ).take ( );

			return false;

		}

		made.at = number ( node, "at", 0.0f );
		made.until = number ( node, "until", made.at );
		made.always = stock::json_truth_of ( json, stock::json_member ( json, node, "always" ), false );
		made.word = text ( node, "word" );
		made.x = number ( node, "x", 1.0f );
		made.y = number ( node, "y", 0.0f );
		made.player = static_cast < int32_t > ( stock::clamp ( number ( node, "player", 1.0f ), 1.0f, 64.0f ) );
		made.who = text ( node, "who" );
		made.field = text ( node, "field" );
		made.value = deeds_worded ( json, stock::json_member ( json, node, "value" ) );
		out.steps.push ( stock::move ( made ) );

	}

	trials_settle ( out );

	return trials_fine ( out, why );

}

int32_t play::trials_settle ( trial& of, int32_t followed ) {

	for ( trial_step& one : of.steps )
		one.until = stock::max ( one.until, one.at );

	for ( int32_t i = 1; i < of.steps.count ( ); i++ ) {

		for ( int32_t k = i; k > 0 && of.steps [ k ].at < of.steps [ k - 1 ].at; k-- ) {

			stock::swap ( of.steps [ k ], of.steps [ k - 1 ] );
			followed = followed == k ? k - 1 : followed == k - 1 ? k : followed;

		}

	}

	return followed;

}

bool play::trials_fine ( const trial& of, stock::text& why ) {

	if ( of.scene.empty ( ) || !( of.seconds > 0.0f && of.seconds <= TRIALS_SECONDS_MOST ) || of.steps.count ( ) > TRIALS_STEPS_MOST ) {

		why = stock::text ( of.scene.empty ( ) ? "a trial needs the scene it plays" : of.steps.count ( ) > TRIALS_STEPS_MOST ? "a trial has at most 512 steps" : "a trial lasts more than 0 and at most 600 seconds" );

		return false;

	}

	for ( int32_t i = 0; i < of.steps.count ( ); i++ ) {

		const char* wrong = trials_wrong ( of, of.steps [ i ] );

		if ( !wrong )
			continue;

		why = stock::writer ( ).add ( "step " ).number ( i ).add ( ", " ).add ( trials_title ( of.steps [ i ] ) ).add ( ", " ).add ( wrong ).take ( );

		return false;

	}

	return true;

}

const char* play::trials_wrong ( const trial& of, const trial_step& one ) {

	if ( !( one.at >= 0.0f && one.at <= of.seconds ) || !( one.until <= of.seconds ) )
		return "is not within the seconds of the trial";

	if ( !stock::is_finite ( one.x ) || !stock::is_finite ( one.y ) )
		return "has an amount that is not a number";

	if ( one.act != trial_act::EXPECT )
		return one.word.empty ( ) ? one.act == trial_act::HOLD ? "needs the input action it holds" : "needs the word it sends" : nullptr;

	if ( one.who.empty ( ) )
		return "needs the name of an entity";

	if ( one.test != trial_test::EXISTS && one.test != trial_test::GONE && one.field.find ( "." ) < 1 )
		return "needs a field written as component.field, such as position.value.y";

	return nullptr;

}

void play::trials_write ( const trial& from, stock::text& out ) {

	stock::json_writer to;

	auto text = [ & ] ( const char* name, const stock::text& value ) {

		if ( value.empty ( ) )
			return;

		stock::json_key ( to, name );
		stock::json_write_text ( to, value.get ( ) );

	};

	auto number = [ & ] ( const char* name, float value ) {

		stock::json_key ( to, name );
		stock::json_write_number ( to, value );

	};

	stock::json_begin_object ( to );
	text ( "scene", from.scene );
	number ( "seconds", from.seconds );

	if ( from.faults ) {

		stock::json_key ( to, "faults" );
		stock::json_write_truth ( to, true );

	}

	stock::json_key ( to, "steps" );
	stock::json_begin_list ( to );

	for ( const trial_step& one : from.steps ) {

		bool still = one.test == trial_test::EXISTS || one.test == trial_test::GONE;

		stock::json_begin_object ( to );
		number ( "at", one.at );
		stock::json_key ( to, "act" );
		stock::json_write_text ( to, trials_act_name ( one.act ) );

		if ( one.act != trial_act::SEND && one.until > one.at )
			number ( "until", one.until );

		if ( one.act != trial_act::EXPECT )
			text ( "word", one.word );

		if ( one.act == trial_act::HOLD ) {

			if ( one.x != 1.0f )
				number ( "x", one.x );

			if ( one.y != 0.0f )
				number ( "y", one.y );

			if ( one.player != 1 )
				number ( "player", static_cast < float > ( one.player ) );

		}

		if ( one.act == trial_act::SEND )
			number ( "x", one.x );

		if ( one.act == trial_act::EXPECT ) {

			text ( "who", one.who );

			if ( !still )
				text ( "field", one.field );

			stock::json_key ( to, "test" );
			stock::json_write_text ( to, trials_test_name ( one.test ) );

			if ( !still )
				text ( "value", one.value );

			if ( one.always ) {

				stock::json_key ( to, "always" );
				stock::json_write_truth ( to, true );

			}

		}

		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out = to.out.take ( );

}

stock::text play::trials_title ( const trial_step& of ) {

	stock::writer made;

	made.add ( trials_act_name ( of.act ) ).letter ( ' ' );

	if ( of.act != trial_act::EXPECT )
		return made.add ( of.word ).take ( );

	made.add ( of.who );

	if ( of.test != trial_test::EXISTS && of.test != trial_test::GONE )
		made.letter ( ' ' ).add ( of.field ).letter ( ' ' ).add ( trials_test_name ( of.test ) ).letter ( ' ' ).add ( of.value );
	else
		made.letter ( ' ' ).add ( trials_test_name ( of.test ) );

	return made.take ( );

}