#include "tests/saying_tests/saying_tests.h"
#include "play/hearing/hearing.h"
#include "sound/saying/pronouncing/pronouncing.h"
#include "sound/saying/sentence/sentence.h"
#include "sound/saying/spellings/spellings.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

stock::text tests::saying_heard ( const char* word ) {

	stock::list < sound::phone > heard;
	stock::writer out;

	sound::pronouncing_word ( stock::text ( word ), heard );

	for ( sound::phone one : heard ) {

		if ( !out.empty ( ) )
			out.letter ( ' ' );

		out.add ( sound::phone_of ( one ).name );

	}

	return out.take ( );

}

double tests::saying_strength ( const float* samples, int32_t count, double hertz, double rate ) {

	double across = 0.0;
	double up = 0.0;

	for ( int32_t i = 0; i < count; i++ ) {

		double turn = 2.0 * stock::pi * hertz * static_cast < double > ( i ) / rate;
		double window = 0.5 - 0.5 * stock::cos ( 2.0 * stock::pi * static_cast < double > ( i ) / static_cast < double > ( count ) );

		across += static_cast < double > ( samples [ i ] ) * window * stock::cos ( turn );
		up += static_cast < double > ( samples [ i ] ) * window * stock::sin ( turn );

	}

	return across * across + up * up;

}

void tests::saying_spells_words_as_they_sound ( check& report ) {

	const char* const pairs [ 16 ] [ 2 ] = {
		{ "start", "s t aa r t" },
		{ "save", "s ey v" },
		{ "back", "b ae k" },
		{ "light", "l ay t" },
		{ "knight", "n ay t" },
		{ "station", "s t ey sh ax n" },
		{ "jumped", "j uh m p t" },
		{ "loaded", "l oh d ih d" },
		{ "bridge", "b r ih j" },
		{ "phone", "f oh n" },
		{ "quick", "k w ih k" },
		{ "boxes", "b aa k s ih z" },
		{ "table", "t ey b ax l" },
		{ "making", "m ey k ih ng" },
		{ "world", "w er l d" },
		{ "the", "dh ax" }
	};

	for ( const char* const ( &one ) [ 2 ] : pairs ) {

		stock::text heard = saying_heard ( one [ 0 ] );
		stock::text why = stock::writer ( ).add ( one [ 0 ] ).add ( " sounds like " ).add ( heard ).take ( );

		report.expect ( heard == one [ 1 ], why.get ( ) );

	}

}

void tests::saying_knows_every_sound_it_names ( check& report ) {

	for ( const sound::spelling_rule& one : sound::spelling_rules ) {

		stock::list < sound::phone > heard;

		report.expect ( one.letters [ 0 ] != '\0' && sound::pronouncing_read ( one.phones, heard ), one.letters );

	}

	for ( const sound::spoken_word& one : sound::spoken_words ) {

		stock::list < sound::phone > heard;

		report.expect ( sound::pronouncing_read ( one.phones, heard ) && !heard.empty ( ), one.word );

	}

	for ( char letter = 'a'; letter <= 'z'; letter++ ) {

		stock::list < sound::phone > heard;
		char word [ 4 ] = { 'o', letter, 'a', '\0' };

		sound::pronouncing_word ( stock::text ( word ), heard );
		report.expect ( heard.count ( ) >= 1, word );

	}

}

void tests::saying_reads_numbers_and_marks ( check& report ) {

	stock::list < sound::sentence_word > words;
	stock::writer said;

	sound::sentence_words ( stock::text ( "Level 42, 1.5 of 2300 at 007%. Ready?" ), words );

	for ( const sound::sentence_word& one : words )
		said.add ( one.letters ).letter ( ' ' );

	stock::text all = said.take ( );

	report.expect ( all == "level forty two one point five of two thousand three hundred at zero zero seven percent ready ", all.get ( ) );

	if ( !report.expect ( words.count ( ) == 17, "each number is as many words as it is spoken in" ) )
		return;

	report.expect ( words [ 2 ].end == sound::sentence_end::COMMA, "a comma ends a part" );
	report.expect ( words [ 15 ].end == sound::sentence_end::STOP, "a full stop ends a sentence" );
	report.expect ( words [ 16 ].end == sound::sentence_end::QUESTION, "a question mark asks" );

}

void tests::saying_vowels_ring_where_they_should ( check& report ) {

	const sound::phone vowels [ 3 ] = { sound::phone::EE, sound::phone::AA, sound::phone::OO };
	double low [ 3 ] = { };
	double high [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::list < sound::spoken_phone > line;
		stock::list < float > made;
		sound::spoken_phone one;

		one.which = vowels [ i ];
		one.seconds = 0.6f;
		line.push ( one );

		if ( !report.expect ( sound::mouth_say ( line, sound::mouth_voice ( ), 24000, made ) && made.count ( ) >= 14000, "a vowel is said" ) )
			return;

		for ( double hertz = 200.0; hertz < 3000.0; hertz += 20.0 ) {

			double strength = saying_strength ( made.data ( ) + 4800, 8192, hertz, 24000.0 );

			if ( hertz >= 500.0 && hertz < 1000.0 )
				low [ i ] += strength;

			if ( hertz >= 1900.0 )
				high [ i ] += strength;

		}

	}

	report.expect ( high [ 0 ] > low [ 0 ], "ee is bright" );
	report.expect ( low [ 1 ] > high [ 1 ] * 4.0, "ah is open and dark" );
	report.expect ( low [ 2 ] > high [ 2 ] * 4.0, "oo is dark" );

}

void tests::saying_a_sentence_makes_a_clip ( check& report ) {

	sound::say_settings how;
	sound::clip first;
	sound::clip again;
	sound::clip fast;
	stock::text line = stock::text ( "Press any button to start. Are you ready?" );

	bool fine = sound::say ( line, how, first ) && sound::say ( line, how, again );

	how.speed = 2.0f;
	fine = fine && sound::say ( line, how, fast );

	if ( !report.expect ( fine, "a sentence is said" ) )
		return;

	report.expect ( first.seconds ( ) > 2.0 && first.seconds ( ) < 5.5, "it takes about as long as a person" );
	report.close ( fast.seconds ( ), first.seconds ( ) / 2.0, 0.02, "twice the speed takes half the time" );

	bool same = first.frames == again.frames;
	bool bounded = true;
	float peak = 0.0f;

	for ( int32_t i = 0; i < first.frames; i++ ) {

		float one = first.plane ( 0 ) [ i ];

		same = same && one == again.plane ( 0 ) [ i ];
		bounded = bounded && stock::is_finite ( one ) && one >= -1.0f && one <= 1.0f;
		peak = stock::max ( peak, stock::abs ( one ) );

	}

	report.expect ( same, "the same words sound the same each time" );
	report.expect ( bounded && peak > 0.5f, "it is loud enough and never too loud" );

}

void tests::saying_refuses_what_it_cannot_say ( check& report ) {

	sound::say_settings how;
	sound::clip out;

	report.expect ( !sound::say ( stock::text ( ), how, out ), "nothing to say" );
	report.expect ( !sound::say ( stock::text ( " ... \n" ), how, out ), "only marks" );

	how.speed = 0.0f;
	report.expect ( !sound::say ( stock::text ( "hello" ), how, out ), "no speed" );

	how.speed = 1.0f;
	how.rate = 100;
	report.expect ( !sound::say ( stock::text ( "hello" ), how, out ), "a rate too low" );

	how.rate = 24000;
	how.voice.pitch = 0.0f;
	report.expect ( !sound::say ( stock::text ( "hello" ), how, out ), "no pitch" );

}

void tests::saying_plays_in_a_game ( check& report ) {

	play::hearing_state hearing;
	lathe::sound_request ask;

	if ( !report.expect ( play::hearing_start ( hearing, false ), "sound starts without a device" ) )
		return;

	ask.act = lathe::sound_act::SAY;
	ask.name = "Settings. Volume, 60 percent.";
	report.expect ( play::hearing_ask ( hearing, ask ) && hearing.saying.valid ( ), "a game says a line" );

	sound::voice_id first = hearing.saying;

	ask.name = "Back";
	report.expect ( play::hearing_ask ( hearing, ask ) && hearing.saying.valid ( ) && ( hearing.saying.slot != first.slot || hearing.saying.generation != first.generation ), "a new line takes over" );
	report.same ( hearing.retired.count ( ), 2, "both are kept while they may be heard" );

	ask.speed = 9.0f;
	report.expect ( !play::hearing_ask ( hearing, ask ), "a speed out of range says nothing" );

	ask.speed = 1.0f;
	ask.name = "";
	report.expect ( play::hearing_ask ( hearing, ask ) && !hearing.saying.valid ( ), "empty words stop it" );
	play::hearing_stop ( hearing );
	report.same ( hearing.retired.count ( ), 0, "nothing is left when the game stops" );

}

void tests::saying_tests ( suite& into ) {

	into.add ( "saying_spells_words_as_they_sound", saying_spells_words_as_they_sound );
	into.add ( "saying_knows_every_sound_it_names", saying_knows_every_sound_it_names );
	into.add ( "saying_reads_numbers_and_marks", saying_reads_numbers_and_marks );
	into.add ( "saying_vowels_ring_where_they_should", saying_vowels_ring_where_they_should );
	into.add ( "saying_a_sentence_makes_a_clip", saying_a_sentence_makes_a_clip );
	into.add ( "saying_refuses_what_it_cannot_say", saying_refuses_what_it_cannot_say );
	into.add ( "saying_plays_in_a_game", saying_plays_in_a_game );

}