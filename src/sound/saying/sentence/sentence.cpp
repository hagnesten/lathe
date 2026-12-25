#include "sound/saying/sentence/sentence.h"
#include "sound/saying/pronouncing/pronouncing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void sound::sentence_number ( int64_t value, stock::list < sentence_word >& out ) {

	const char* const small [ 20 ] = { "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen" };
	const char* const tens [ 10 ] = { "", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety" };
	const char* const names [ 3 ] = { "million", "thousand", "hundred" };
	const int64_t sizes [ 3 ] = { 1000000, 1000, 100 };

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( value < sizes [ i ] )
			continue;

		sentence_number ( value / sizes [ i ], out );
		out.push ( sentence_word { stock::text ( names [ i ] ) } );
		value %= sizes [ i ];

		if ( value == 0 )
			return;

	}

	if ( value < 20 ) {

		out.push ( sentence_word { stock::text ( small [ value ] ) } );

		return;

	}

	out.push ( sentence_word { stock::text ( tens [ value / 10 ] ) } );

	if ( value % 10 != 0 )
		out.push ( sentence_word { stock::text ( small [ value % 10 ] ) } );

}

void sound::sentence_digits ( const stock::text& digits, stock::list < sentence_word >& out ) {

	bool apart = digits.size ( ) > SENTENCE_DIGITS_MOST || ( digits.size ( ) > 1 && digits [ 0 ] == '0' );
	int64_t value = 0;

	for ( int32_t i = 0; i < digits.size ( ); i++ ) {

		int64_t digit = digits [ i ] - '0';

		if ( apart )
			sentence_number ( digit, out );
		else
			value = value * 10 + digit;

	}

	if ( !apart )
		sentence_number ( value, out );

}

void sound::sentence_words ( const stock::text& from, stock::list < sentence_word >& out ) {

	int32_t size = stock::min ( from.size ( ), SENTENCE_LETTERS_MOST );
	int32_t at = 0;
	bool point = false;

	while ( at < size ) {

		char letter = from [ at ];
		int32_t start = at;

		if ( letter >= '0' && letter <= '9' ) {

			while ( at < size && from [ at ] >= '0' && from [ at ] <= '9' )
				at++;

			stock::text digits = from.part ( start, at - start );

			if ( point ) {

				for ( int32_t i = 0; i < digits.size ( ); i++ )
					sentence_number ( digits [ i ] - '0', out );

			} else {

				sentence_digits ( digits, out );

			}

			point = at + 1 < size && from [ at ] == '.' && from [ at + 1 ] >= '0' && from [ at + 1 ] <= '9';

			if ( point ) {

				out.push ( sentence_word { stock::text ( "point" ) } );
				at++;

			}

			continue;

		}

		if ( ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) ) {

			char lower [ 64 ];
			int32_t count = 0;

			while ( at < size && count < 63 ) {

				char one = from [ at ];

				if ( one >= 'A' && one <= 'Z' )
					one = static_cast < char > ( one + 32 );

				if ( one != '\'' && !( one >= 'a' && one <= 'z' ) )
					break;

				if ( one != '\'' )
					lower [ count++ ] = one;

				at++;

			}

			out.push ( sentence_word { stock::text ( lower, count ) } );

			continue;

		}

		at++;

		if ( letter == '%' )
			out.push ( sentence_word { stock::text ( "percent" ) } );

		if ( letter == '&' || letter == '+' )
			out.push ( sentence_word { stock::text ( letter == '+' ? "plus" : "and" ) } );

		if ( out.empty ( ) )
			continue;

		sentence_word& last = out.back ( );

		if ( letter == '?' )
			last.end = sentence_end::QUESTION;
		else if ( ( letter == '.' || letter == '!' || letter == '\n' ) && last.end != sentence_end::QUESTION )
			last.end = sentence_end::STOP;
		else if ( ( letter == ',' || letter == ';' || letter == ':' || letter == '(' || letter == ')' ) && last.end == sentence_end::NONE )
			last.end = sentence_end::COMMA;

	}

}

bool sound::sentence_light ( const stock::text& word ) {

	const char* const light [ 24 ] = { "a", "an", "the", "of", "to", "and", "or", "in", "on", "at", "is", "was", "are", "for", "from", "with", "as", "it", "its", "be", "by", "your", "you", "that" };

	for ( const char* one : light ) {

		if ( word == one )
			return true;

	}

	return false;

}

void sound::sentence_phones ( const stock::list < sentence_word >& words, float speed, stock::list < spoken_phone >& out ) {

	int32_t first = 0;

	while ( first < words.count ( ) ) {

		int32_t last = first;

		while ( last + 1 < words.count ( ) && words [ last ].end == sentence_end::NONE )
			last++;

		sentence_end end = words [ last ].end;
		float span = static_cast < float > ( stock::max ( last - first, 1 ) );

		for ( int32_t i = first; i <= last; i++ ) {

			stock::list < phone > heard;
			bool light = sentence_light ( words [ i ].letters ) && i != last;
			bool stressed = false;
			float pitch = SENTENCE_HIGH + ( SENTENCE_LOW - SENTENCE_HIGH ) * static_cast < float > ( i - first ) / span;

			pronouncing_word ( words [ i ].letters, heard );

			for ( int32_t k = 0; k < heard.count ( ); k++ ) {

				const phone_shape& shape = phone_of ( heard [ k ] );
				spoken_phone one;

				one.which = heard [ k ];
				one.seconds = shape.seconds;
				one.pitch = pitch;
				one.weight = light ? 0.75f : 0.9f;

				if ( phone_rings ( one.which ) && one.which != phone::AX && !light && !stressed ) {

					stressed = true;
					one.seconds *= 1.15f;
					one.pitch *= 1.08f;
					one.weight = 1.0f;

				} else if ( light ) {

					one.seconds *= 0.8f;

				}

				if ( i == last && k + 3 >= heard.count ( ) ) {

					one.seconds *= phone_rings ( one.which ) ? 1.35f : 1.15f;

					if ( end == sentence_end::QUESTION )
						one.pitch = SENTENCE_ASKING;

				}

				one.seconds /= speed;
				out.push ( one );

			}

		}

		spoken_phone rest;

		rest.seconds = ( end == sentence_end::COMMA ? SENTENCE_COMMA : SENTENCE_STOP ) / speed;
		out.push ( rest );
		first = last + 1;

	}

}

bool sound::say ( const stock::text& from, const say_settings& how, clip& out ) {

	stock::list < sentence_word > words;
	stock::list < spoken_phone > line;
	stock::list < float > made;

	if ( !( how.speed >= 0.4f && how.speed <= 4.0f ) )
		return false;

	sentence_words ( from, words );
	sentence_phones ( words, how.speed, line );

	if ( line.empty ( ) || !mouth_say ( line, how.voice, how.rate, made ) || made.empty ( ) || !out.make ( 1, how.rate, made.count ( ) ) )
		return false;

	for ( int32_t i = 0; i < made.count ( ); i++ )
		out.plane ( 0 ) [ i ] = made [ i ];

	return true;

}