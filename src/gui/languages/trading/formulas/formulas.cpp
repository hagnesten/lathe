#include "gui/languages/trading/formulas/formulas.h"
#include "stock/strings/text/text.h"

constinit const char* const gui::formulas_rules [ PLURALS_RULES ] = {
	"n != 1",
	"n > 1",
	"0",
	"n%10==1 && n%100!=11 ? 0 : n%10>=2 && n%10<=4 && (n%100<12 || n%100>14) ? 1 : 2",
	"n==1 ? 0 : n%10>=2 && n%10<=4 && (n%100<12 || n%100>14) ? 1 : 2",
	"n==1 ? 0 : n>=2 && n<=4 ? 1 : 2",
	"n==0 ? 0 : n==1 ? 1 : n==2 ? 2 : n%100>=3 && n%100<=10 ? 3 : n%100>=11 ? 4 : 5",
	"n%10==1 && n%100!=11 ? 0 : n%10>=2 && n%10<=4 && (n%100<12 || n%100>14) ? 1 : 2",
	"n%100==1 ? 0 : n%100==2 ? 1 : n%100==3 || n%100==4 ? 2 : 3",
	"n%10==1 && (n%100<11 || n%100>19) ? 0 : n%10>=2 && (n%100<11 || n%100>19) ? 1 : 2",
	"n%10==0 || (n%100>=11 && n%100<=19) ? 0 : n%10==1 ? 1 : 2",
	"n==1 ? 0 : n==0 || (n%100>=1 && n%100<=19) ? 1 : 2",
	"n==1 ? 0 : n==2 ? 1 : 2",
	"n<2 ? 0 : n%1000000==0 ? 1 : 2",
	"n==1 ? 0 : n!=0 && n%1000000==0 ? 1 : 2",
	"n%10!=1 || n%100==11"
};

bool gui::formulas_pick ( const char* letters, int32_t size, int64_t count, int64_t& out ) {

	formula_reader reader;

	reader.letters = letters;
	reader.size = size;
	reader.count = count;
	out = formulas_choice ( reader );
	formulas_take ( reader, ' ' );

	return reader.fine && reader.at == size;

}

int64_t gui::formulas_choice ( formula_reader& reader ) {

	if ( ++reader.depth > FORMULAS_DEPTH_MOST )
		reader.fine = false;

	if ( !reader.fine )
		return 0;

	int64_t asked = formulas_pair ( reader, 0 );

	if ( formulas_take ( reader, '?' ) ) {

		int64_t yes = formulas_choice ( reader );

		reader.fine = formulas_take ( reader, ':' ) && reader.fine;

		int64_t no = formulas_choice ( reader );

		asked = asked ? yes : no;

	}

	reader.depth--;

	return asked;

}

int64_t gui::formulas_pair ( formula_reader& reader, int32_t level ) {

	if ( level >= FORMULAS_LEVELS )
		return formulas_value ( reader );

	int64_t left = formulas_pair ( reader, level + 1 );

	while ( reader.fine ) {

		const char* sign = formulas_sign ( reader, level );

		if ( !sign )
			break;

		int64_t right = formulas_pair ( reader, level + 1 );

		left = formulas_work ( reader, sign, left, right );

	}

	return left;

}

int64_t gui::formulas_value ( formula_reader& reader ) {

	int64_t value = 0;

	if ( formulas_take ( reader, '(' ) ) {

		value = formulas_choice ( reader );
		reader.fine = formulas_take ( reader, ')' ) && reader.fine;

		return value;

	}

	if ( formulas_take ( reader, 'n' ) )
		return reader.count;

	int32_t from = reader.at;

	while ( reader.at < reader.size && reader.at - from < 9 && reader.letters [ reader.at ] >= '0' && reader.letters [ reader.at ] <= '9' )
		value = value * 10 + ( reader.letters [ reader.at++ ] - '0' );

	reader.fine = reader.fine && reader.at > from;

	return value;

}

int64_t gui::formulas_work ( formula_reader& reader, const char* sign, int64_t left, int64_t right ) {

	switch ( sign [ 0 ] ) {

		case '|': return left || right;
		case '&': return left && right;
		case '=': return left == right;
		case '!': return left != right;
		case '<': return sign [ 1 ] ? left <= right : left < right;
		case '>': return sign [ 1 ] ? left >= right : left > right;
		case '+': return left + right;
		case '-': return left - right;

	}

	if ( right == 0 ) {

		reader.fine = false;

		return 0;

	}

	return sign [ 0 ] == '%' ? left % right : left / right;

}

const char* gui::formulas_sign ( formula_reader& reader, int32_t level ) {

	const formula_sign signs [ ] = { { "||", 0 }, { "&&", 1 }, { "==", 2 }, { "!=", 2 }, { "<=", 3 }, { ">=", 3 }, { "<", 3 }, { ">", 3 }, { "+", 4 }, { "-", 4 }, { "%", 5 }, { "/", 5 } };

	formulas_take ( reader, ' ' );

	for ( const formula_sign& one : signs ) {

		int32_t size = stock::length ( one.letters );
		bool same = one.level == level && reader.at + size <= reader.size;

		for ( int32_t i = 0; same && i < size; i++ )
			same = reader.letters [ reader.at + i ] == one.letters [ i ];

		if ( !same )
			continue;

		reader.at += size;

		return one.letters;

	}

	return nullptr;

}

bool gui::formulas_take ( formula_reader& reader, char letter ) {

	while ( reader.at < reader.size && ( reader.letters [ reader.at ] == ' ' || reader.letters [ reader.at ] == '\t' ) )
		reader.at++;

	if ( reader.at >= reader.size || reader.letters [ reader.at ] != letter )
		return false;

	reader.at++;

	return true;

}

int32_t gui::formulas_forms ( int32_t rule, int32_t* order ) {

	bool found [ PLURALS_FORMS ] = { };
	int32_t count = 0;

	for ( int64_t n = 0; n < FORMULAS_COUNTS; n++ )
		found [ plurals_form ( rule, n ) ] = true;

	found [ plurals_form ( rule, PLURALS_MILLION ) ] = true;

	for ( int32_t i = 0; i < PLURALS_FORMS; i++ )
		if ( found [ i ] )
			order [ count++ ] = i;

	return count;

}

int32_t gui::formulas_form ( const char* letters, int32_t size, int32_t rule, int32_t index ) {

	int32_t seen [ PLURALS_FORMS ] = { };
	int32_t best = -1;

	for ( int64_t n = 0; n <= FORMULAS_COUNTS; n++ ) {

		int64_t count = n < FORMULAS_COUNTS ? n : PLURALS_MILLION;
		int64_t picked = 0;

		if ( !formulas_pick ( letters, size, count, picked ) )
			return -1;

		if ( picked == index )
			seen [ plurals_form ( rule, count ) ]++;

	}

	for ( int32_t i = 0; i < PLURALS_FORMS; i++ )
		if ( seen [ i ] > 0 && ( best < 0 || seen [ i ] > seen [ best ] ) )
			best = i;

	return best;

}