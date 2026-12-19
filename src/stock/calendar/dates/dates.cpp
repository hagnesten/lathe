#include "stock/calendar/dates/dates.h"

stock::date_parts stock::dates_split ( int64_t nanoseconds ) {

	date_parts out;
	int64_t seconds = nanoseconds >= 0 ? nanoseconds / DATES_SECOND : -( ( -nanoseconds + DATES_SECOND - 1 ) / DATES_SECOND );
	int64_t days = seconds >= 0 ? seconds / DATES_DAY_SECONDS : -( ( -seconds + DATES_DAY_SECONDS - 1 ) / DATES_DAY_SECONDS );
	int64_t left = seconds - days * DATES_DAY_SECONDS;
	int64_t shifted = days + DATES_EPOCH_SHIFT;
	int64_t era = ( shifted >= 0 ? shifted : shifted - DATES_ERA_DAYS + 1 ) / DATES_ERA_DAYS;
	int64_t of_era = shifted - era * DATES_ERA_DAYS;
	int64_t year_of_era = ( of_era - of_era / 1460 + of_era / 36524 - of_era / 146096 ) / 365;
	int64_t of_year = of_era - ( 365 * year_of_era + year_of_era / 4 - year_of_era / 100 );
	int64_t moved = ( 5 * of_year + 2 ) / 153;
	int64_t month = moved < 10 ? moved + 3 : moved - 9;
	int64_t weekday = ( days + 4 ) % 7;

	out.year = year_of_era + era * 400 + ( month <= 2 ? 1 : 0 );
	out.month = static_cast < int32_t > ( month );
	out.day = static_cast < int32_t > ( of_year - ( 153 * moved + 2 ) / 5 + 1 );
	out.hour = static_cast < int32_t > ( left / 3600 );
	out.minute = static_cast < int32_t > ( left / 60 % 60 );
	out.second = static_cast < int32_t > ( left % 60 );
	out.weekday = static_cast < int32_t > ( weekday < 0 ? weekday + 7 : weekday );

	return out;

}

int64_t stock::dates_days ( int64_t year, int32_t month, int32_t day ) {

	int64_t shifted_year = year - ( month <= 2 ? 1 : 0 );
	int64_t era = ( shifted_year >= 0 ? shifted_year : shifted_year - 399 ) / 400;
	int64_t year_of_era = shifted_year - era * 400;
	int64_t of_year = ( 153 * ( month > 2 ? month - 3 : month + 9 ) + 2 ) / 5 + day - 1;
	int64_t of_era = year_of_era * 365 + year_of_era / 4 - year_of_era / 100 + of_year;

	return era * DATES_ERA_DAYS + of_era - DATES_EPOCH_SHIFT;

}

int64_t stock::dates_join ( const date_parts& when ) {

	int64_t seconds = dates_days ( when.year, when.month, when.day ) * DATES_DAY_SECONDS + when.hour * 3600ll + when.minute * 60ll + when.second;

	return seconds * DATES_SECOND;

}

void stock::dates_write_day ( const date_parts& when, writer& out ) {

	const char* months [ 12 ] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

	out.add ( when.month >= 1 && when.month <= 12 ? months [ when.month - 1 ] : "?" ).letter ( ' ' ).number ( when.day ).add ( ", " ).number ( when.year );

}

void stock::dates_write_time ( const date_parts& when, writer& out ) {

	int32_t hour = when.hour % 12 == 0 ? 12 : when.hour % 12;

	out.number ( hour ).letter ( ':' );

	if ( when.minute < 10 )
		out.letter ( '0' );

	out.number ( when.minute ).add ( when.hour < 12 ? " AM" : " PM" );

}