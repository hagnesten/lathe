#include "stock/numbers/reckoning/reckoning.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/strings/writer/writer.h"

void stock::reckon_fail ( reckoning_state& state, const char* why ) {

	if ( state.fine )
		state.why = text ( why );

	state.fine = false;

}

void stock::reckon_space ( reckoning_state& state ) {

	while ( state.at < state.size && ( state.letters [ state.at ] == ' ' || state.letters [ state.at ] == '\t' ) )
		state.at++;

}

bool stock::reckon_take ( reckoning_state& state, char letter ) {

	reckon_space ( state );

	if ( state.at < state.size && state.letters [ state.at ] == letter ) {

		state.at++;

		return true;

	}

	return false;

}

bool stock::reckon ( const char* letters, int32_t size, double current, double& out, text& why ) {

	reckoning_state state;
	char change = 0;

	state.letters = letters;
	state.size = letters ? size : 0;
	reckon_space ( state );

	if ( state.at + 1 < state.size && state.letters [ state.at + 1 ] == '=' ) {

		char first = state.letters [ state.at ];

		if ( first == '+' || first == '-' || first == '*' || first == '/' ) {

			change = first;
			state.at += 2;

		}

	}

	reckon_space ( state );

	if ( state.at >= state.size ) {

		why = text ( "there is nothing to work out" );

		return false;

	}

	double value = reckon_sum ( state );

	reckon_space ( state );

	if ( state.fine && state.at < state.size )
		reckon_fail ( state, "something is left over after the end" );

	if ( change == '+' )
		value = current + value;
	else if ( change == '-' )
		value = current - value;
	else if ( change == '*' )
		value = current * value;
	else if ( change == '/' && value == 0.0 )
		reckon_fail ( state, "it divides by zero" );
	else if ( change == '/' )
		value = current / value;

	if ( state.fine && !is_finite ( value ) )
		reckon_fail ( state, "the answer is not a finite number" );

	if ( !state.fine ) {

		why = state.why;

		return false;

	}

	out = value;

	return true;

}

double stock::reckon_sum ( reckoning_state& state ) {

	double value = reckon_product ( state );

	while ( state.fine ) {

		if ( reckon_take ( state, '+' ) )
			value += reckon_product ( state );
		else if ( reckon_take ( state, '-' ) )
			value -= reckon_product ( state );
		else
			break;

	}

	return value;

}

double stock::reckon_product ( reckoning_state& state ) {

	double value = reckon_unary ( state );

	while ( state.fine ) {

		if ( reckon_take ( state, '*' ) ) {

			value *= reckon_unary ( state );

		} else if ( reckon_take ( state, '/' ) ) {

			double divisor = reckon_unary ( state );

			if ( divisor == 0.0 )
				reckon_fail ( state, "it divides by zero" );
			else
				value /= divisor;

		} else if ( reckon_take ( state, '%' ) ) {

			double divisor = reckon_unary ( state );

			if ( divisor == 0.0 )
				reckon_fail ( state, "it divides by zero" );
			else
				value = fmod ( value, divisor );

		} else {

			break;

		}

	}

	return value;

}

double stock::reckon_power ( reckoning_state& state ) {

	double base = reckon_atom ( state );

	if ( state.fine && reckon_take ( state, '^' ) ) {

		state.depth++;

		if ( state.depth > RECKONING_DEPTH ) {

			reckon_fail ( state, "it nests too deeply" );

			return 0.0;

		}

		double power = reckon_unary ( state );

		state.depth--;

		return pow ( base, power );

	}

	return base;

}

double stock::reckon_unary ( reckoning_state& state ) {

	bool negative = reckon_take ( state, '-' );

	if ( negative || reckon_take ( state, '+' ) ) {

		state.depth++;

		if ( state.depth > RECKONING_DEPTH ) {

			reckon_fail ( state, "it nests too deeply" );

			return 0.0;

		}

		double value = reckon_unary ( state );

		state.depth--;

		return negative ? -value : value;

	}

	return reckon_power ( state );

}

double stock::reckon_atom ( reckoning_state& state ) {

	reckon_space ( state );

	if ( !state.fine || state.at >= state.size ) {

		reckon_fail ( state, "a number is missing" );

		return 0.0;

	}

	if ( reckon_take ( state, '(' ) ) {

		state.depth++;

		if ( state.depth > RECKONING_DEPTH ) {

			reckon_fail ( state, "it nests too deeply" );

			return 0.0;

		}

		double value = reckon_sum ( state );

		state.depth--;

		if ( !reckon_take ( state, ')' ) )
			reckon_fail ( state, "a ( is not closed" );

		return value;

	}

	char letter = state.letters [ state.at ];

	if ( ( letter >= '0' && letter <= '9' ) || letter == '.' ) {

		int32_t end = state.at;

		while ( end < state.size ) {

			char one = state.letters [ end ];
			bool exponent_sign = ( one == '+' || one == '-' ) && end > state.at && ( state.letters [ end - 1 ] == 'e' || state.letters [ end - 1 ] == 'E' );

			if ( !( ( one >= '0' && one <= '9' ) || one == '.' || one == 'e' || one == 'E' || exponent_sign ) )
				break;

			end++;

		}

		double value = 0.0;
		scanned read = scan_real ( state.letters + state.at, end - state.at, value );

		if ( !read.fine || read.used != end - state.at ) {

			reckon_fail ( state, "a number is written wrong" );

			return 0.0;

		}

		state.at = end;

		return value;

	}

	if ( !( ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || letter == '_' ) ) {

		reckon_fail ( state, "a number or a name is missing" );

		return 0.0;

	}

	int32_t end = state.at;

	while ( end < state.size && ( ( state.letters [ end ] >= 'a' && state.letters [ end ] <= 'z' ) || ( state.letters [ end ] >= 'A' && state.letters [ end ] <= 'Z' ) || ( state.letters [ end ] >= '0' && state.letters [ end ] <= '9' ) || state.letters [ end ] == '_' ) )
		end++;

	text name ( state.letters + state.at, end - state.at );

	state.at = end;

	if ( !reckon_take ( state, '(' ) )
		return reckon_call ( state, name, nullptr, -1 );

	double given [ RECKONING_ARGUMENTS ] = { };
	int32_t count = 0;

	if ( !reckon_take ( state, ')' ) ) {

		state.depth++;

		if ( state.depth > RECKONING_DEPTH ) {

			reckon_fail ( state, "it nests too deeply" );

			return 0.0;

		}

		do {

			double value = reckon_sum ( state );

			if ( count < RECKONING_ARGUMENTS )
				given [ count ] = value;

			count++;

		} while ( state.fine && reckon_take ( state, ',' ) );

		state.depth--;

		if ( !reckon_take ( state, ')' ) )
			reckon_fail ( state, "a ( is not closed" );

	}

	return reckon_call ( state, name, given, count );

}

double stock::reckon_call ( reckoning_state& state, const text& name, const double* given, int32_t count ) {

	if ( count < 0 ) {

		if ( name == "pi" )
			return pi;

		if ( name == "tau" )
			return 2.0 * pi;

		if ( name == "e" )
			return exp ( 1.0 );

		reckon_fail ( state, "it names something that is not a number" );

		return 0.0;

	}

	const char* ones [ 17 ] = { "sin", "cos", "tan", "asin", "acos", "atan", "sqrt", "abs", "floor", "ceil", "round", "exp", "ln", "log", "log2", "deg", "rad" };
	const char* twos [ 5 ] = { "min", "max", "pow", "atan2", "mod" };
	const char* threes [ 2 ] = { "clamp", "lerp" };
	int32_t wanted = -1;

	for ( const char* one : ones )
		if ( name == one )
			wanted = 1;

	for ( const char* two : twos )
		if ( name == two )
			wanted = 2;

	for ( const char* three : threes )
		if ( name == three )
			wanted = 3;

	if ( wanted < 0 ) {

		reckon_fail ( state, "it calls something that is not a function" );

		return 0.0;

	}

	if ( count != wanted ) {

		reckon_fail ( state, "a function is given the wrong number of values" );

		return 0.0;

	}

	double a = given [ 0 ];
	double b = count > 1 ? given [ 1 ] : 0.0;
	double c = count > 2 ? given [ 2 ] : 0.0;

	double results [ 24 ] = { };
	const char* named [ 24 ] = { "sin", "cos", "tan", "asin", "acos", "atan", "sqrt", "abs", "floor", "ceil", "round", "exp", "ln", "log", "log2", "deg", "rad", "min", "max", "pow", "atan2", "mod", "clamp", "lerp" };

	if ( name == "mod" && b == 0.0 ) {

		reckon_fail ( state, "it divides by zero" );

		return 0.0;

	}

	results [ 0 ] = sin ( a );
	results [ 1 ] = cos ( a );
	results [ 2 ] = tan ( a );
	results [ 3 ] = asin ( a );
	results [ 4 ] = acos ( a );
	results [ 5 ] = atan ( a );
	results [ 6 ] = sqrt ( a );
	results [ 7 ] = abs ( a );
	results [ 8 ] = floor ( a );
	results [ 9 ] = ceil ( a );
	results [ 10 ] = round ( a );
	results [ 11 ] = exp ( a );
	results [ 12 ] = log ( a );
	results [ 13 ] = log10 ( a );
	results [ 14 ] = log2 ( a );
	results [ 15 ] = a * 180.0 / pi;
	results [ 16 ] = a * pi / 180.0;
	results [ 17 ] = min ( a, b );
	results [ 18 ] = max ( a, b );
	results [ 19 ] = pow ( a, b );
	results [ 20 ] = atan2 ( a, b );
	results [ 21 ] = b == 0.0 ? 0.0 : fmod ( a, b );
	results [ 22 ] = clamp ( a, b, c );
	results [ 23 ] = a + ( b - a ) * c;

	for ( int32_t i = 0; i < 24; i++ )
		if ( name == named [ i ] )
			return results [ i ];

	return 0.0;

}