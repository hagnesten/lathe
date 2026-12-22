#include "sound/mixing/altering/altering.h"
#include "stock/strings/writer/writer.h"

void sound::altering_bus_name ( desk& in, int32_t bus, const stock::text& name ) {

	stock::text old = in.buses [ bus ].name;

	in.buses [ bus ].name = name;

	for ( desk_bus& each : in.buses ) {

		if ( each.parent == old )
			each.parent = name;

		for ( desk_send& one : each.sends )
			if ( one.to == old )
				one.to = name;

		for ( desk_effect& one : each.effects )
			if ( one.key == old )
				one.key = name;

	}

	for ( desk_mood& mood : in.moods ) {

		for ( desk_mood_gain& one : mood.gains )
			if ( one.bus == old )
				one.bus = name;

		for ( desk_mood_effect& one : mood.effects )
			if ( one.bus == old )
				one.bus = name;

	}

	for ( desk_drive& one : in.drives ) {

		if ( one.bus == old )
			one.bus = name;

		if ( one.by == drive_by::LEVEL && one.source == old )
			one.source = name;

	}

}

bool sound::altering_bus_parent ( desk& in, int32_t bus, const stock::text& parent, stock::text& why ) {

	int32_t to = desk_find ( in, parent.get ( ) );

	if ( to < 0 ) {

		why = stock::writer ( ).add ( "there is no bus named " ).add ( parent ).take ( );

		return false;

	}

	for ( int32_t up = to; up > 0; up = desk_find ( in, in.buses [ up ].parent.get ( ) ) ) {

		if ( up != bus )
			continue;

		why = stock::writer ( ).add ( parent ).add ( " already plays into " ).add ( in.buses [ bus ].name ).take ( );

		return false;

	}

	in.buses [ bus ].parent = parent;

	desk ordered = in;

	ordered.buses.clear ( );
	ordered.buses.push ( in.buses [ 0 ] );

	while ( ordered.buses.count ( ) < in.buses.count ( ) )
		for ( int32_t b = 1; b < in.buses.count ( ); b++ )
			if ( desk_find ( ordered, in.buses [ b ].name.get ( ) ) < 0 && desk_find ( ordered, in.buses [ b ].parent.get ( ) ) >= 0 )
				ordered.buses.push ( in.buses [ b ] );

	in = stock::move ( ordered );

	return true;

}

void sound::altering_bus_remove ( desk& in, int32_t bus ) {

	desk_bus gone = in.buses [ bus ];

	in.buses.remove ( bus );

	for ( desk_bus& each : in.buses ) {

		if ( each.parent == gone.name )
			each.parent = gone.parent;

		for ( int32_t s = each.sends.count ( ) - 1; s >= 0; s-- )
			if ( each.sends [ s ].to == gone.name )
				each.sends.remove ( s );

		for ( desk_effect& one : each.effects )
			if ( one.key == gone.name )
				one.key = stock::text ( );

	}

	for ( desk_mood& mood : in.moods ) {

		for ( int32_t g = mood.gains.count ( ) - 1; g >= 0; g-- )
			if ( mood.gains [ g ].bus == gone.name )
				mood.gains.remove ( g );

		for ( int32_t e = mood.effects.count ( ) - 1; e >= 0; e-- )
			if ( mood.effects [ e ].bus == gone.name )
				mood.effects.remove ( e );

	}

	for ( int32_t d = in.drives.count ( ) - 1; d >= 0; d-- )
		if ( in.drives [ d ].bus == gone.name || ( in.drives [ d ].by == drive_by::LEVEL && in.drives [ d ].source == gone.name ) )
			in.drives.remove ( d );

}

void sound::altering_effect_name ( desk& in, int32_t bus, int32_t effect, const stock::text& name ) {

	stock::text old = in.buses [ bus ].effects [ effect ].name;

	in.buses [ bus ].effects [ effect ].name = name;

	for ( desk_mood& mood : in.moods )
		for ( desk_mood_effect& one : mood.effects )
			if ( one.bus == in.buses [ bus ].name && one.effect == old )
				one.effect = name;

	for ( desk_drive& one : in.drives )
		if ( one.bus == in.buses [ bus ].name && one.effect == old )
			one.effect = name;

}

void sound::altering_effect_remove ( desk& in, int32_t bus, int32_t effect ) {

	stock::text gone = in.buses [ bus ].effects [ effect ].name;

	in.buses [ bus ].effects.remove ( effect );

	for ( desk_mood& mood : in.moods )
		for ( int32_t e = mood.effects.count ( ) - 1; e >= 0; e-- )
			if ( mood.effects [ e ].bus == in.buses [ bus ].name && mood.effects [ e ].effect == gone )
				mood.effects.remove ( e );

	for ( int32_t d = in.drives.count ( ) - 1; d >= 0; d-- )
		if ( in.drives [ d ].bus == in.buses [ bus ].name && in.drives [ d ].effect == gone )
			in.drives.remove ( d );

}

sound::desk_mood_gain& sound::altering_mood_gain ( desk_mood& in, const stock::text& bus ) {

	for ( desk_mood_gain& one : in.gains )
		if ( one.bus == bus )
			return one;

	desk_mood_gain made;

	made.bus = bus;
	in.gains.push ( stock::move ( made ) );

	return in.gains.back ( );

}

sound::desk_mood_effect& sound::altering_mood_effect ( desk_mood& in, const stock::text& bus, const stock::text& effect ) {

	for ( desk_mood_effect& one : in.effects )
		if ( one.bus == bus && one.effect == effect )
			return one;

	desk_mood_effect made;

	made.bus = bus;
	made.effect = effect;
	in.effects.push ( stock::move ( made ) );

	return in.effects.back ( );

}