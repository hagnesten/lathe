#include "workshop/driving/driving.h"
#include "workshop/machining/machining.h"
#include "workshop/rigging/rigging.h"
#include "sound/mixing/drives/drives.h"
#include "stock/strings/writer/writer.h"

void workshop::driving_register ( action_registry& registry ) {

	const uint32_t edits = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT;
	const argument_row bus = { .name = "bus", .tip = "The bus whose gain or effect is driven", .required = true };
	const argument_row effect = { .name = "effect", .tip = "The effect on that bus; the bus's gain when left out" };
	const argument_row setting = { .name = "setting", .tip = "The setting of the effect, such as frequency" };
	const argument_row source = { .name = "source", .tip = "The value game code sets, or the bus whose level is followed" };
	const argument_row at = { .name = "at", .kind = argument_kind::NUMBER, .tip = "The place of the point: a value, a level in decibels, or a part of the round from 0 to 1", .required = true };
	const action_row rows [ ] = {
		{
			.name = "mixer_drive_add",
			.title = "Add drive",
			.description = "Makes a bus's gain or an effect's setting follow a value of the game, the level of a bus, or time. It starts with two points that keep the setting where it is. It is one step.",
			.keywords = "sound mixer automation follow parameter curve modulate",
			.needs = edits,
			.run = driving_add,
			.arguments = { bus, effect, setting, { .name = "follows", .tip = "value, level or time", .fallback = "value" }, source }
		},
		{
			.name = "mixer_drive_set",
			.title = "Change drive",
			.description = "Changes what a drive follows and how fast. It is one step.",
			.keywords = "sound mixer automation follow parameter",
			.needs = edits,
			.run = driving_set,
			.arguments = {
				bus,
				effect,
				setting,
				{ .name = "follows", .tip = "value, level or time, which puts its first and last points at the ends of what that can be; kept when left out" },
				source,
				{ .name = "every", .kind = argument_kind::NUMBER, .tip = "Seconds a drive that follows time takes to come round, from 0.05 to 3600; kept when left out" },
				{ .name = "over", .kind = argument_kind::NUMBER, .tip = "Seconds the setting takes to glide to where the drive puts it, from 0 to 60; kept when left out" }
			}
		},
		{
			.name = "mixer_drive_point",
			.title = "Set drive point",
			.description = "Adds a point to a drive's curve, changes the one at that place, or moves one there. It is one step.",
			.keywords = "sound mixer automation curve point",
			.needs = edits,
			.run = driving_point,
			.arguments = { bus, effect, setting, at, { .name = "to", .kind = argument_kind::NUMBER, .tip = "The gain or setting there", .required = true }, { .name = "from", .kind = argument_kind::NUMBER, .tip = "The place of the point to move; a new point when left out" } }
		},
		{
			.name = "mixer_drive_point_remove",
			.title = "Remove drive point",
			.description = "Takes a point out of a drive's curve, which keeps at least two. It is one step.",
			.keywords = "sound mixer automation curve point delete",
			.needs = edits,
			.run = driving_point_remove,
			.arguments = { bus, effect, setting, at }
		},
		{
			.name = "mixer_drive_remove",
			.title = "Remove drive",
			.description = "Lets a gain or setting stand still again. It is one step.",
			.keywords = "sound mixer automation follow delete",
			.needs = edits,
			.run = driving_remove,
			.arguments = { bus, effect, setting }
		}
	};

	actions_rows ( registry, rows );

}

int32_t workshop::driving_find ( action_context& at, const action_values& given, mixing_edit& edit, action_result& out ) {

	if ( !mixing_open ( at, edit, out.message ) )
		return -1;

	int32_t found = sound::drives_find ( edit.made, given.get ( "bus" ), given.get ( "effect" ), given.get ( "setting" ) );

	if ( found < 0 )
		out.message = stock::text ( "nothing drives that; mixer_drive_add does" );

	return found;

}

bool workshop::driving_add ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;
	sound::desk_drive made;

	if ( !mixing_open ( at, edit, out.message ) )
		return false;

	made.bus = stock::text ( given.get ( "bus" ) );
	made.effect = stock::text ( given.get ( "effect" ) );
	made.setting = stock::text ( given.get ( "setting" ) );
	made.source = stock::text ( given.get ( "source" ) );

	stock::text follows ( given.get ( "follows" ) );
	bool level = follows == "level";
	float now = driving_now ( edit.made, made );

	if ( !level && !( follows == "time" ) && !( follows == "value" ) ) {

		out.message = stock::text ( "a drive follows value, level or time" );

		return false;

	}

	if ( made.source.empty ( ) )
		made.source = stock::text ( level ? DESK_MASTER : "value" );

	made.points.push ( { 0.0f, now } );
	made.points.push ( { 1.0f, now } );
	driving_follow ( made, level ? sound::drive_by::LEVEL : follows == "time" ? sound::drive_by::TIME : sound::drive_by::VALUE );
	out.message = stock::writer ( ).add ( "drives " ).add ( sound::drives_name ( made ) ).take ( );
	edit.made.drives.push ( stock::move ( made ) );

	return mixing_store ( at, edit, "Add drive", out );

}

bool workshop::driving_set ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;
	int32_t found = driving_find ( at, given, edit, out );

	if ( found < 0 )
		return false;

	sound::desk_drive& one = edit.made.drives [ found ];
	stock::text follows ( given.get ( "follows" ) );

	if ( machining_given ( given, "source" ) )
		one.source = stock::text ( given.get ( "source" ) );

	if ( follows == "level" ) {

		driving_follow ( one, sound::drive_by::LEVEL );

		if ( sound::desk_find ( edit.made, one.source.get ( ) ) < 0 )
			one.source = stock::text ( DESK_MASTER );

	} else if ( follows == "time" ) {

		driving_follow ( one, sound::drive_by::TIME );

	} else if ( follows == "value" ) {

		driving_follow ( one, sound::drive_by::VALUE );

		if ( one.source.empty ( ) )
			one.source = stock::text ( "value" );

	} else if ( !follows.empty ( ) ) {

		out.message = stock::text ( "a drive follows value, level or time" );

		return false;

	}

	one.every = static_cast < float > ( rigging_number ( given, "every", static_cast < double > ( one.every ) ) );
	one.over = static_cast < float > ( rigging_number ( given, "over", static_cast < double > ( one.over ) ) );
	out.message = stock::writer ( ).add ( "changed what drives " ).add ( sound::drives_name ( one ) ).take ( );

	return mixing_store ( at, edit, "Change drive", out );

}

bool workshop::driving_point ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;
	int32_t found = driving_find ( at, given, edit, out );

	if ( found < 0 )
		return false;

	sound::desk_drive& one = edit.made.drives [ found ];
	sound::desk_point point;

	point.at = static_cast < float > ( rigging_number ( given, "at", 0.0 ) );
	point.to = static_cast < float > ( rigging_number ( given, "to", 0.0 ) );

	if ( machining_given ( given, "from" ) ) {

		float from = static_cast < float > ( rigging_number ( given, "from", 0.0 ) );

		for ( int32_t p = one.points.count ( ) - 1; p >= 0; p-- )
			if ( one.points [ p ].at == from )
				one.points.remove ( p );

	}

	sound::drives_put ( one, point );
	out.message = stock::writer ( ).add ( "at " ).real ( point.at ).add ( " " ).add ( sound::drives_name ( one ) ).add ( " is " ).real ( point.to ).take ( );

	return mixing_store ( at, edit, "Set drive point", out );

}

bool workshop::driving_point_remove ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;
	int32_t found = driving_find ( at, given, edit, out );
	float place = static_cast < float > ( rigging_number ( given, "at", 0.0 ) );

	if ( found < 0 )
		return false;

	sound::desk_drive& one = edit.made.drives [ found ];

	for ( int32_t p = 0; p < one.points.count ( ); p++ ) {

		if ( one.points [ p ].at != place )
			continue;

		one.points.remove ( p );
		out.message = stock::writer ( ).add ( "removed the point at " ).real ( place ).take ( );

		return mixing_store ( at, edit, "Remove drive point", out );

	}

	out.message = stock::writer ( ).add ( "there is no point at " ).real ( place ).take ( );

	return false;

}

bool workshop::driving_remove ( action_context& at, const action_values& given, action_result& out ) {

	mixing_edit edit;
	int32_t found = driving_find ( at, given, edit, out );

	if ( found < 0 )
		return false;

	out.message = stock::writer ( ).add ( "nothing drives " ).add ( sound::drives_name ( edit.made.drives [ found ] ) ).add ( " now" ).take ( );
	edit.made.drives.remove ( found );

	return mixing_store ( at, edit, "Remove drive", out );

}

float workshop::driving_now ( const sound::desk& in, const sound::desk_drive& one ) {

	int32_t bus = sound::desk_find ( in, one.bus.get ( ) );
	int32_t effect = bus < 0 ? -1 : sound::desk_find_effect ( in.buses [ bus ], one.effect.get ( ) );

	if ( effect < 0 )
		return bus < 0 ? 0.0f : in.buses [ bus ].decibels;

	const sound::desk_effect& on = in.buses [ bus ].effects [ effect ];

	for ( int32_t s = 0; s < on.slots.count ( ); s++ )
		if ( on.slots [ s ] == one.setting )
			return on.values [ s ];

	int32_t setting = sound::catalog_about ( on.kind ).coded ? -1 : sound::catalog_parameter ( on.kind, one.setting.get ( ) );

	return setting < 0 ? 0.0f : on.values [ setting ];

}

void workshop::driving_follow ( sound::desk_drive& one, sound::drive_by by ) {

	bool level = by == sound::drive_by::LEVEL;
	float first = one.points [ 0 ].at;
	float span = one.points.back ( ).at - first;
	float start = level ? DRIVING_QUIET : 0.0f;
	float reach = level ? -DRIVING_QUIET : 1.0f;

	one.by = by;

	for ( sound::desk_point& point : one.points )
		point.at = start + ( point.at - first ) / span * reach;

}