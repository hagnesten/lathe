#include "gui/languages/customs/writing/writing.h"
#include "gui/languages/plurals/plurals.h"
#include "stock/strings/text/text.h"

bool gui::customs_place ( const char* letters, int32_t size, int32_t at, custom_place& out ) {

	out = custom_place ( );

	if ( at + 2 >= size || letters [ at ] != '{' || letters [ at + 1 ] < '0' || letters [ at + 1 ] > '9' )
		return false;

	int32_t end = at + 2;

	while ( end < size && letters [ end ] != '}' && letters [ end ] != '{' )
		end++;

	if ( end >= size || letters [ end ] != '}' )
		return false;

	out.which = letters [ at + 1 ] - '0';
	out.size = end + 1 - at;

	if ( end == at + 2 )
		return true;

	return letters [ at + 2 ] == ':' && customs_shape ( letters + at + 3, end - at - 3, out );

}

bool gui::customs_shape ( const char* letters, int32_t size, custom_place& out ) {

	stock::text words ( letters, size );
	int32_t dot = words.find ( "." );
	stock::text name = dot < 0 ? words : words.part ( 0, dot );
	stock::text rest = dot < 0 ? stock::text ( ) : words.part ( dot + 1, size - dot - 1 );
	bool number = name == "number";

	if ( number || name == "percent" ) {

		bool digit = rest.size ( ) == 1 && rest [ 0 ] >= '0' && rest [ 0 ] <= '0' + CUSTOMS_DECIMALS_MOST;

		out.shape = number ? custom_shape::NUMBER : custom_shape::PERCENT;
		out.decimals = digit ? rest [ 0 ] - '0' : number ? -1 : 0;

		return digit || dot < 0;

	}

	if ( name == "date" ) {

		out.shape = dot < 0 ? custom_shape::DAY : custom_shape::DAY_LONG;

		return dot < 0 || rest == "long";

	}

	out.shape = custom_shape::TIME;

	return words == "time";

}

const gui::custom_row& gui::customs_of ( const char* code ) {

	const char* wanted = plurals_matches ( code, "zh-TW" ) || plurals_matches ( code, "zh-HK" ) ? "zh-Hant" : code;
	const custom_row* english = &customs_table [ 0 ];

	for ( const custom_row& one : customs_table ) {

		if ( plurals_matches ( wanted, one.code ) )
			return one;

		if ( stock::equal ( one.code, "en" ) )
			english = &one;

	}

	return *english;

}

void gui::customs_say ( const custom_row& row, const custom_place& place, const lathe::ui_argument& given, stock::writer& out ) {

	if ( given.words ) {

		out.add ( given.words );

		return;

	}

	bool dated = place.shape == custom_shape::DAY || place.shape == custom_shape::DAY_LONG || place.shape == custom_shape::TIME;

	if ( dated && given.number > -CUSTOMS_SECONDS_MOST && given.number < CUSTOMS_SECONDS_MOST ) {

		const char* pattern = place.shape == custom_shape::DAY ? row.day : place.shape == custom_shape::DAY_LONG ? row.day_long : row.time;

		customs_date ( row, pattern, stock::dates_split ( static_cast < int64_t > ( given.number ) * DATES_SECOND ), out );

		return;

	}

	if ( place.shape == custom_shape::NUMBER )
		customs_number ( row, given.number, place.decimals, out );
	else if ( place.shape == custom_shape::PERCENT )
		customs_percent ( row, given.number, place.decimals, out );
	else if ( given.whole )
		out.number ( static_cast < int64_t > ( given.number ) );
	else
		out.real ( given.number );

}

void gui::customs_number ( const custom_row& row, double value, int32_t decimals, stock::writer& out ) {

	if ( !( value > -1e15 && value < 1e15 ) ) {

		out.real ( value );

		return;

	}

	stock::text plain = stock::writer ( ).fixed ( value < 0.0 ? -value : value, decimals < 0 ? CUSTOMS_DECIMALS_USUAL : decimals ).take ( );
	int32_t dot = plain.find ( "." );
	int32_t whole = dot < 0 ? plain.size ( ) : dot;
	int32_t end = plain.size ( );
	bool grouped = whole >= 3 + row.least;
	bool some = false;

	while ( decimals < 0 && dot >= 0 && end > dot && ( plain [ end - 1 ] == '0' || end - 1 == dot ) )
		end--;

	for ( int32_t i = 0; i < end; i++ )
		some = some || ( plain [ i ] >= '1' && plain [ i ] <= '9' );

	if ( value < 0.0 && some )
		out.add ( row.minus );

	for ( int32_t i = 0; i < end; i++ ) {

		int32_t left = whole - i;

		if ( i == dot ) {

			out.add ( row.point );

			continue;

		}

		if ( grouped && i > 0 && left >= 3 && ( left == 3 || ( left - 3 ) % row.grouped == 0 ) )
			out.add ( row.group );

		out.code ( row.zero + static_cast < uint32_t > ( plain [ i ] - '0' ) );

	}

}

void gui::customs_percent ( const custom_row& row, double value, int32_t decimals, stock::writer& out ) {

	stock::writer said;

	customs_number ( row, value * 100.0, decimals, said );

	stock::text number = said.take ( );
	bool below = number.starts ( row.minus );
	int32_t from = below ? stock::length ( row.minus ) : 0;

	out.add ( below ? row.minus : "" ).add ( row.share_before ).add ( number.part ( from, number.size ( ) - from ) ).add ( row.share_after );

}

void gui::customs_date ( const custom_row& row, const char* pattern, const stock::date_parts& when, stock::writer& out ) {

	bool quoted = false;

	for ( int32_t i = 0; pattern [ i ]; ) {

		char letter = pattern [ i ];
		int32_t times = 1;

		if ( letter == '\'' ) {

			quoted = !quoted;
			i++;

			continue;

		}

		bool part = !quoted && ( letter == 'y' || letter == 'M' || letter == 'd' || letter == 'h' || letter == 'H' || letter == 'm' || letter == 'a' );

		while ( part && pattern [ i + times ] == letter )
			times++;

		if ( part )
			customs_date_part ( row, letter, times, when, out );
		else
			out.letter ( letter );

		i += times;

	}

}

void gui::customs_date_part ( const custom_row& row, char letter, int32_t times, const stock::date_parts& when, stock::writer& out ) {

	switch ( letter ) {

		case 'y': customs_digits ( row, times == 2 ? when.year % 100 : when.year, times == 2 ? 2 : 1, out ); break;
		case 'd': customs_digits ( row, when.day, times, out ); break;
		case 'H': customs_digits ( row, when.hour, times, out ); break;
		case 'h': customs_digits ( row, when.hour % 12 == 0 ? 12 : when.hour % 12, times, out ); break;
		case 'm': customs_digits ( row, when.minute, times, out ); break;
		case 'a': out.add ( when.hour < 12 ? row.morning : row.evening ); break;

		case 'M':

			if ( times > 2 )
				out.add ( row.months [ when.month - 1 ] );
			else
				customs_digits ( row, when.month, times, out );

			break;

	}

}

void gui::customs_digits ( const custom_row& row, int64_t value, int32_t least, stock::writer& out ) {

	stock::text plain = stock::writer ( ).padded ( value, least, '0' ).take ( );

	for ( int32_t i = 0; i < plain.size ( ); i++ )
		out.code ( row.zero + static_cast < uint32_t > ( plain [ i ] - '0' ) );

}