#include "sound/mixing/drives/drives.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/strings/writer/writer.h"

bool sound::drives_read ( desk_reader& reader ) {

	desk& into = *reader.into;
	desk_drive made;

	if ( !drives_read_target ( reader, made ) || !drives_read_source ( reader, made ) )
		return false;

	while ( stock::scan_more ( reader ) )
		if ( !drives_read_point ( reader, made ) )
			return false;

	if ( made.points.count ( ) < 2 )
		return stock::scan_fail ( reader, "a drive needs at least two points, as in at 0 400 at 1 20000" );

	if ( into.drives.count ( ) >= DESK_DRIVES_MOST )
		return stock::scan_fail ( reader, "a mixer holds at most 64 drives" );

	into.drives.push ( stock::move ( made ) );

	return true;

}

bool sound::drives_read_target ( desk_reader& reader, desk_drive& made ) {

	const desk& in = *reader.into;
	float least = 0.0f;
	float most = 0.0f;

	if ( !stock::scan_word ( reader, made.bus ) )
		return false;

	int32_t bus = desk_find ( in, made.bus.get ( ) );

	if ( bus < 0 )
		return stock::scan_fail ( reader, stock::writer ( ).add ( "there is no bus named " ).add ( made.bus ).add ( " above this line" ).get ( ) );

	if ( stock::scan_is ( reader, "gain" ) )
		reader.token++;
	else if ( !stock::scan_word ( reader, made.effect ) || !stock::scan_word ( reader, made.setting ) )
		return false;

	if ( !drives_range ( in, made, least, most ) )
		return stock::scan_fail ( reader, stock::writer ( ).add ( made.bus ).add ( " has no " ).add ( made.setting ).add ( " on an effect named " ).add ( made.effect ).get ( ) );

	if ( drives_find ( in, made.bus.get ( ), made.effect.get ( ), made.setting.get ( ) ) >= 0 )
		return stock::scan_fail ( reader, stock::writer ( ).add ( "something already drives " ).add ( drives_name ( made ) ).get ( ) );

	return true;

}

bool sound::drives_read_source ( desk_reader& reader, desk_drive& made ) {

	if ( stock::scan_is ( reader, "every" ) ) {

		reader.token++;
		made.by = drive_by::TIME;

		return stock::scan_number ( reader, DESK_EVERY_LEAST, DESK_EVERY_MOST, "a drive comes round every 0.05 to 3600 seconds", made.every );

	}

	bool level = stock::scan_is ( reader, "level" );

	if ( !level && !stock::scan_is ( reader, "value" ) )
		return stock::scan_fail ( reader, "a drive follows value and a name, level and a bus, or every and seconds" );

	reader.token++;
	made.by = level ? drive_by::LEVEL : drive_by::VALUE;

	if ( !stock::scan_word ( reader, made.source ) )
		return false;

	if ( level && desk_find ( *reader.into, made.source.get ( ) ) < 0 )
		return stock::scan_fail ( reader, stock::writer ( ).add ( "there is no bus named " ).add ( made.source ).add ( " above this line" ).get ( ) );

	return desk_name ( made.source ) || stock::scan_fail ( reader, "a value's name is letters, digits and _, starting with a letter" );

}

bool sound::drives_read_point ( desk_reader& reader, desk_drive& made ) {

	desk_point point;
	float least = 0.0f;
	float most = 0.0f;

	if ( stock::scan_is ( reader, "over" ) ) {

		reader.token++;

		return stock::scan_number ( reader, 0.0f, DESK_MOOD_SECONDS_MOST, "a drive glides over 0 to 60 seconds", made.over );

	}

	if ( !stock::scan_is ( reader, "at" ) )
		return stock::scan_fail ( reader, "a drive takes at, a place and a setting there, or over and seconds" );

	reader.token++;
	drives_range ( *reader.into, made, least, most );

	if ( made.points.count ( ) >= DESK_POINTS_MOST )
		return stock::scan_fail ( reader, "a drive has at most 16 points" );

	stock::writer range;

	range.add ( drives_name ( made ) ).add ( " is from " );
	desk_say ( range, least );
	range.add ( " to " );
	desk_say ( range, most );

	if ( !stock::scan_number ( reader, -DESK_CODE_MOST, DESK_CODE_MOST, "a point's place is a number", point.at ) || !stock::scan_number ( reader, least, most, range.get ( ), point.to ) )
		return false;

	if ( !made.points.empty ( ) && point.at <= made.points.back ( ).at )
		return stock::scan_fail ( reader, "each point of a drive comes after the one before it" );

	made.points.push ( point );

	return true;

}

void sound::drives_write ( const desk_drive& one, stock::lines_writer& out ) {

	stock::lines_word ( out, "drive" );
	stock::lines_word ( out, one.bus.get ( ) );
	stock::lines_word ( out, one.effect.empty ( ) ? "gain" : one.effect.get ( ) );

	if ( !one.effect.empty ( ) )
		stock::lines_word ( out, one.setting.get ( ) );

	if ( one.by == drive_by::TIME ) {

		stock::lines_word ( out, "every" );
		stock::lines_number ( out, one.every );

	} else {

		stock::lines_word ( out, one.by == drive_by::LEVEL ? "level" : "value" );
		stock::lines_word ( out, one.source.get ( ) );

	}

	for ( const desk_point& point : one.points ) {

		stock::lines_word ( out, "at" );
		stock::lines_number ( out, point.at );
		stock::lines_number ( out, point.to );

	}

	if ( one.over != DESK_DRIVE_OVER ) {

		stock::lines_word ( out, "over" );
		stock::lines_number ( out, one.over );

	}

	stock::lines_end ( out );

}

bool sound::drives_range ( const desk& in, const desk_drive& one, float& least, float& most ) {

	int32_t bus = desk_find ( in, one.bus.get ( ) );
	int32_t effect = bus < 0 ? -1 : desk_find_effect ( in.buses [ bus ], one.effect.get ( ) );

	if ( one.effect.empty ( ) ) {

		least = DESK_SILENT;
		most = DESK_LOUDEST;

		return bus >= 0;

	}

	if ( effect < 0 )
		return false;

	effect_kind kind = in.buses [ bus ].effects [ effect ].kind;

	if ( catalog_about ( kind ).coded ) {

		least = -DESK_CODE_MOST;
		most = DESK_CODE_MOST;

		return desk_name ( one.setting );

	}

	int32_t setting = catalog_parameter ( kind, one.setting.get ( ) );

	if ( setting < 0 )
		return false;

	least = catalog_about ( kind ).parameters [ setting ].least;
	most = catalog_about ( kind ).parameters [ setting ].most;

	return true;

}

bool sound::drives_even ( const desk& in, const desk_drive& one ) {

	int32_t bus = desk_find ( in, one.bus.get ( ) );
	int32_t effect = bus < 0 ? -1 : desk_find_effect ( in.buses [ bus ], one.effect.get ( ) );

	if ( effect < 0 )
		return false;

	const effect_about& about = catalog_about ( in.buses [ bus ].effects [ effect ].kind );
	int32_t setting = about.coded ? -1 : catalog_parameter ( in.buses [ bus ].effects [ effect ].kind, one.setting.get ( ) );

	return setting >= 0 && stock::equal ( about.parameters [ setting ].unit, "Hz" );

}

int32_t sound::drives_find ( const desk& in, const char* bus, const char* effect, const char* setting ) {

	for ( int32_t d = 0; d < in.drives.count ( ); d++ )
		if ( in.drives [ d ].bus == bus && in.drives [ d ].effect == effect && ( in.drives [ d ].effect.empty ( ) || in.drives [ d ].setting == setting ) )
			return d;

	return -1;

}

void sound::drives_put ( desk_drive& one, const desk_point& point ) {

	int32_t place = 0;

	while ( place < one.points.count ( ) && one.points [ place ].at < point.at )
		place++;

	if ( place < one.points.count ( ) && one.points [ place ].at == point.at )
		one.points [ place ] = point;
	else
		one.points.insert ( place, point );

}

float sound::drives_value ( const desk_drive& one, float at, bool even ) {

	if ( !( at > one.points [ 0 ].at ) )
		return one.points [ 0 ].to;

	for ( int32_t p = 1; p < one.points.count ( ); p++ ) {

		const desk_point& before = one.points [ p - 1 ];
		const desk_point& after = one.points [ p ];

		if ( at > after.at )
			continue;

		float share = ( at - before.at ) / ( after.at - before.at );

		if ( even && before.to > 0.0f && after.to > 0.0f )
			return before.to * stock::pow ( after.to / before.to, share );

		return before.to + ( after.to - before.to ) * share;

	}

	return one.points.back ( ).to;

}

stock::text sound::drives_name ( const desk_drive& one ) {

	stock::writer said;

	said.add ( one.bus ).letter ( ' ' );

	if ( one.effect.empty ( ) )
		said.add ( "gain" );
	else
		said.add ( one.effect ).letter ( ' ' ).add ( one.setting );

	return said.take ( );

}