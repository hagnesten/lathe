#include "play/deeds/deeds.h"
#include "sdk/lathe/lathe.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const char* play::deeds_start_name ( deed_start start ) {

	const char* names [ static_cast < int32_t > ( deed_start::COUNT ) ] = { "start", "every", "press", "touch", "leave", "hear", "become" };

	return names [ static_cast < int32_t > ( start ) ];

}

const char* play::deeds_act_name ( deed_act act ) {

	const char* names [ static_cast < int32_t > ( deed_act::COUNT ) ] = { "set", "add", "field", "grow", "make", "remove", "on", "off", "send", "wait", "scene", "say", "give", "take" };

	return names [ static_cast < int32_t > ( act ) ];

}

bool play::deeds_start_find ( const char* name, deed_start& out ) {

	for ( int32_t i = 0; name && i < static_cast < int32_t > ( deed_start::COUNT ); i++ ) {

		if ( !( stock::text ( deeds_start_name ( static_cast < deed_start > ( i ) ) ) == name ) )
			continue;

		out = static_cast < deed_start > ( i );

		return true;

	}

	return false;

}

bool play::deeds_act_find ( const char* name, deed_act& out ) {

	for ( int32_t i = 0; name && i < static_cast < int32_t > ( deed_act::COUNT ); i++ ) {

		if ( !( stock::text ( deeds_act_name ( static_cast < deed_act > ( i ) ) ) == name ) )
			continue;

		out = static_cast < deed_act > ( i );

		return true;

	}

	return false;

}

bool play::deeds_start_worded ( deed_start start ) {

	return start == deed_start::PRESS || start == deed_start::TOUCH || start == deed_start::LEAVE || start == deed_start::HEAR;

}

bool play::deeds_act_who ( deed_act act ) {

	return act == deed_act::FIELD || act == deed_act::GROW || act == deed_act::MAKE || act == deed_act::REMOVE || act == deed_act::ON || act == deed_act::OFF || act == deed_act::GIVE || act == deed_act::TAKE;

}

bool play::deeds_act_word ( deed_act act ) {

	return act == deed_act::SET || act == deed_act::ADD || act == deed_act::FIELD || act == deed_act::GROW || act == deed_act::MAKE || act == deed_act::SEND || act == deed_act::SCENE || act == deed_act::GIVE || act == deed_act::TAKE;

}

bool play::deeds_act_value ( deed_act act ) {

	return act == deed_act::FIELD || act == deed_act::SAY;

}

bool play::deeds_act_amount ( deed_act act ) {

	return act == deed_act::SET || act == deed_act::ADD || act == deed_act::GROW || act == deed_act::WAIT || act == deed_act::SEND || act == deed_act::GIVE || act == deed_act::TAKE;

}

bool play::deeds_read ( const char* letters, int32_t size, deed_book& out, stock::text& why ) {

	stock::json_document json;

	out = deed_book ( );

	if ( size > DEEDS_FILE_MOST || !stock::json_read ( letters, size, json ) ) {

		why = stock::text ( size > DEEDS_FILE_MOST ? "a deeds file is at most 1 MB" : "the deeds file is not JSON" );

		return false;

	}

	int32_t values = stock::json_member ( json, 0, "values" );
	int32_t deeds = stock::json_member ( json, 0, "deeds" );

	out.stamp = stock::hash_bytes ( letters, size );

	for ( int32_t i = 0; stock::json_item ( json, values, i ) >= 0; i++ ) {

		int32_t node = stock::json_item ( json, values, i );
		const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );

		out.values.push ( { stock::text ( name ? name : "" ), static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "value" ), 0.0 ) ) } );

	}

	for ( int32_t i = 0; stock::json_item ( json, deeds, i ) >= 0; i++ )
		if ( !deeds_read_deed ( json, stock::json_item ( json, deeds, i ), out, why ) )
			return false;

	deeds_settle ( out );

	return deeds_fine ( out, why );

}

bool play::deeds_read_deed ( const stock::json_document& json, int32_t node, deed_book& into, stock::text& why ) {

	const char* start = stock::json_text_of ( json, stock::json_member ( json, node, "when" ) );
	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	const char* word = stock::json_text_of ( json, stock::json_member ( json, node, "word" ) );
	int32_t steps = stock::json_member ( json, node, "do" );
	deed made;

	if ( !deeds_start_find ( start, made.start ) ) {

		why = stock::writer ( ).add ( "deed " ).number ( into.deeds.count ( ) ).add ( " starts at something that is not known: " ).add ( start ? start : "nothing" ).take ( );

		return false;

	}

	made.name = stock::text ( name ? name : "" );
	made.word = stock::text ( word ? word : "" );
	made.seconds = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "seconds" ), 1.0 ) );

	if ( !minds_read_tests ( json, stock::json_member ( json, node, "if" ), made.tests.when, why ) )
		return false;

	for ( int32_t i = 0; stock::json_item ( json, steps, i ) >= 0; i++ )
		if ( !deeds_read_step ( json, stock::json_item ( json, steps, i ), made, why ) )
			return false;

	into.deeds.push ( stock::move ( made ) );

	return true;

}

bool play::deeds_read_step ( const stock::json_document& json, int32_t node, deed& into, stock::text& why ) {

	const char* act = stock::json_text_of ( json, stock::json_member ( json, node, "act" ) );
	const char* who = stock::json_text_of ( json, stock::json_member ( json, node, "who" ) );
	const char* word = stock::json_text_of ( json, stock::json_member ( json, node, "word" ) );
	deed_step made;

	if ( !deeds_act_find ( act, made.act ) ) {

		why = stock::writer ( ).add ( deeds_title ( into ) ).add ( " does something that is not known: " ).add ( act ? act : "nothing" ).take ( );

		return false;

	}

	made.who = stock::text ( who ? who : "" );
	made.word = stock::text ( word ? word : "" );
	made.value = deeds_worded ( json, stock::json_member ( json, node, "value" ) );
	made.amount = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "amount" ), 0.0 ) );
	into.steps.push ( stock::move ( made ) );

	return true;

}

stock::text play::deeds_worded ( const stock::json_document& json, int32_t node ) {

	const stock::json_node* found = node >= 0 ? stock::json_at ( json, node ) : nullptr;

	if ( !found )
		return stock::text ( );

	if ( found->kind == stock::json_kind::NUMBER )
		return found->whole ? stock::writer ( ).number ( found->integer ).take ( ) : stock::writer ( ).real ( found->number ).take ( );

	if ( found->kind == stock::json_kind::TRUTH )
		return stock::text ( found->truth ? "true" : "false" );

	const char* words = stock::json_text_of ( json, node );

	return stock::text ( words ? words : "" );

}

void play::deeds_settle ( deed_book& of ) {

	for ( deed& one : of.deeds )
		for ( mind_test& test : one.tests.when )
			test.key = lathe::event_key ( test.fact.get ( ) );

}

bool play::deeds_known ( const deed_book& of, const stock::text& value ) {

	for ( const mind_fact& one : of.values )
		if ( one.name == value )
			return true;

	return false;

}

bool play::deeds_fine ( const deed_book& of, stock::text& why ) {

	if ( of.deeds.count ( ) > DEEDS_MOST || of.values.count ( ) > MINDS_FACTS_MOST ) {

		why = stock::text ( of.deeds.count ( ) > DEEDS_MOST ? "a deeds file has at most 128 deeds" : "a deeds file has at most 16 values" );

		return false;

	}

	for ( int32_t i = 0; i < of.values.count ( ); i++ ) {

		bool twice = false;

		for ( int32_t k = 0; k < i; k++ )
			twice = twice || of.values [ k ].name == of.values [ i ].name;

		if ( !of.values [ i ].name.empty ( ) && !twice && stock::is_finite ( of.values [ i ].value ) )
			continue;

		why = stock::writer ( ).add ( "value " ).number ( i ).add ( of.values [ i ].name.empty ( ) ? " needs a name" : twice ? " has the name of another" : " starts at something that is not a number" ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < of.deeds.count ( ); i++ ) {

		const char* wrong = deeds_wrong ( of, of.deeds [ i ] );

		if ( !wrong )
			continue;

		why = stock::writer ( ).add ( "deed " ).number ( i ).add ( ", " ).add ( deeds_title ( of.deeds [ i ] ) ).add ( ", " ).add ( wrong ).take ( );

		return false;

	}

	return true;

}

const char* play::deeds_wrong ( const deed_book& of, const deed& one ) {

	if ( one.steps.count ( ) > DEEDS_STEPS_MOST )
		return "does more than 32 things";

	if ( one.tests.when.count ( ) > MINDS_WHEN_MOST )
		return "has more than 8 tests";

	if ( ( one.start == deed_start::PRESS || one.start == deed_start::HEAR ) && one.word.empty ( ) )
		return one.start == deed_start::PRESS ? "needs the name of an input action" : "needs the word it hears";

	if ( one.start == deed_start::BECOME && one.tests.when.empty ( ) )
		return "starts when its tests become true and has no tests";

	if ( one.start == deed_start::EVERY && !( one.seconds >= DEEDS_SECONDS_LEAST && one.seconds <= MINDS_SECONDS_MOST ) )
		return "has a time that is not between 0.01 and 86400 seconds";

	for ( const mind_test& test : one.tests.when )
		if ( !deeds_known ( of, test.fact ) || !stock::is_finite ( test.value ) )
			return "tests a value the file does not have";

	for ( const deed_step& step : one.steps )
		if ( const char* wrong = deeds_wrong_step ( of, step ) )
			return wrong;

	return nullptr;

}

const char* play::deeds_wrong_step ( const deed_book& of, const deed_step& one ) {

	if ( !stock::is_finite ( one.amount ) )
		return "has an amount that is not a number";

	if ( ( one.act == deed_act::SET || one.act == deed_act::ADD ) && !deeds_known ( of, one.word ) )
		return "changes a value the file does not have";

	if ( ( one.act == deed_act::FIELD || one.act == deed_act::GROW ) && one.word.find ( "." ) < 1 )
		return "needs a field written as component.field, such as light_3d.intensity";

	if ( one.act == deed_act::MAKE && one.word.empty ( ) )
		return "needs the pattern it makes";

	if ( one.act == deed_act::SEND && one.word.empty ( ) )
		return "needs the word it sends";

	if ( one.act == deed_act::SCENE && one.word.empty ( ) )
		return "needs the scene it opens";

	if ( one.act == deed_act::WAIT && !( one.amount >= 0.0f && one.amount <= MINDS_SECONDS_MOST ) )
		return "waits a time that is not between 0 and 86400 seconds";

	return nullptr;

}

void play::deeds_write ( const deed_book& from, stock::text& out ) {

	stock::json_writer to;

	stock::json_begin_object ( to );
	stock::json_key ( to, "values" );
	stock::json_begin_list ( to );

	for ( const mind_fact& one : from.values ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, one.name.get ( ) );
		stock::json_key ( to, "value" );
		stock::json_write_number ( to, one.value );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_key ( to, "deeds" );
	stock::json_begin_list ( to );

	for ( const deed& one : from.deeds )
		deeds_write_deed ( one, to );

	stock::json_end ( to );
	stock::json_end ( to );
	out = to.out.take ( );

}

void play::deeds_write_deed ( const deed& from, stock::json_writer& to ) {

	auto text = [ & ] ( const char* key, const stock::text& value ) {

		if ( value.empty ( ) )
			return;

		stock::json_key ( to, key );
		stock::json_write_text ( to, value.get ( ) );

	};

	stock::json_begin_object ( to );
	text ( "name", from.name );
	stock::json_key ( to, "when" );
	stock::json_write_text ( to, deeds_start_name ( from.start ) );
	text ( "word", from.word );

	if ( from.start == deed_start::EVERY ) {

		stock::json_key ( to, "seconds" );
		stock::json_write_number ( to, from.seconds );

	}

	if ( !from.tests.when.empty ( ) ) {

		stock::json_key ( to, "if" );
		stock::json_begin_list ( to );

		for ( const mind_test& test : from.tests.when ) {

			stock::json_begin_object ( to );
			text ( "fact", test.fact );
			stock::json_key ( to, "test" );
			stock::json_write_text ( to, minds_check_name ( test.check ) );

			if ( test.check != mind_check::SET && test.check != mind_check::UNSET ) {

				stock::json_key ( to, "value" );
				stock::json_write_number ( to, test.value );

			}

			stock::json_end ( to );

		}

		stock::json_end ( to );

	}

	stock::json_key ( to, "do" );
	stock::json_begin_list ( to );

	for ( const deed_step& step : from.steps ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "act" );
		stock::json_write_text ( to, deeds_act_name ( step.act ) );

		if ( deeds_act_who ( step.act ) )
			text ( "who", step.who );

		if ( deeds_act_word ( step.act ) )
			text ( "word", step.word );

		if ( deeds_act_value ( step.act ) )
			text ( "value", step.value );

		if ( deeds_act_amount ( step.act ) ) {

			stock::json_key ( to, "amount" );
			stock::json_write_number ( to, step.amount );

		}

		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );

}

stock::text play::deeds_title ( const deed& of ) {

	if ( !of.name.empty ( ) )
		return of.name;

	stock::writer made;

	made.add ( deeds_start_name ( of.start ) );

	if ( of.start == deed_start::EVERY )
		made.letter ( ' ' ).real ( of.seconds ).add ( " s" );
	else if ( deeds_start_worded ( of.start ) && !of.word.empty ( ) )
		made.letter ( ' ' ).add ( of.word );

	return made.take ( );

}

stock::text play::deeds_step_title ( const deed_step& of ) {

	stock::writer made;

	made.add ( deeds_act_name ( of.act ) );

	if ( deeds_act_who ( of.act ) )
		made.letter ( ' ' ).add ( of.who.empty ( ) ? "self" : of.who.get ( ) );

	if ( deeds_act_word ( of.act ) )
		made.letter ( ' ' ).add ( of.word );

	if ( deeds_act_value ( of.act ) )
		made.letter ( ' ' ).add ( of.value );

	if ( deeds_act_amount ( of.act ) && ( of.act != deed_act::SEND || of.amount != 0.0f ) )
		made.letter ( ' ' ).real ( of.amount );

	if ( of.act == deed_act::WAIT )
		made.add ( " s" );

	return made.take ( );

}