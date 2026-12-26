#include "workshop/views/driving/driving.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/mixer/mixer.h"
#include "workshop/views/space/space.h"
#include "workshop/naming/naming.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/selectable/selectable.h"
#include "sound/mixing/drives/drives.h"
#include "stock/strings/writer/writer.h"

const char* const workshop::driving_follows [ DRIVING_FOLLOWS ] = { "value", "level", "time" };

const char* const workshop::driving_follows_shown [ DRIVING_FOLLOWS ] = { "A game value", "A bus's level", "Time" };

void workshop::views_driving ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	mixing_sheet& sheet = made.mixing;

	gui::tip ( ui, gui::label ( ui, "Drives" ), "A drive turns a gain or an effect's setting by a value the game sets, by how loud a bus is, or by time." );

	for ( int32_t d = 0; d < sheet.file.drives.count ( ); d++ ) {

		const sound::desk_drive& one = sheet.file.drives [ d ];
		stock::text name = sound::drives_name ( one );
		bool shown = sheet.drive == name;
		int32_t row = gui::row ( ui, "drive row", made.look.space_small, 0.0f, d );

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, row, 0.0f, made.look.control_height );

		int32_t words = ui.nodes.count ( );

		if ( gui::selectable ( ui, views_driving_label ( one ).get ( ), shown ) )
			sheet.drive = shown ? stock::text ( ) : name;

		views_mixer_fill ( ui, words );
		ui.nodes [ words ].cut_end = true;

		if ( views_space_tool_button ( made, "Remove drive", "mixer_drive_remove", gui::glyph::REMOVE, false ) )
			wanted = views_driving_target ( "mixer_drive_remove", one );

		gui::end ( ui );

		if ( shown )
			views_driving_one ( made, one, wanted );

	}

	views_driving_add ( made, wanted );

}

void workshop::views_driving_add ( shell& made, stock::text& wanted ) {

	const sound::desk& in = made.mixing.file;
	stock::list < sound::desk_drive > free;
	stock::list < stock::text > choices;
	int32_t picked = -1;

	for ( const sound::desk_bus& bus : in.buses ) {

		sound::desk_drive one;

		one.bus = bus.name;
		free.push ( one );

		for ( const sound::desk_effect& effect : bus.effects ) {

			const sound::effect_about& about = sound::catalog_about ( effect.kind );

			one.effect = effect.name;

			for ( int32_t s = 0; s < ( about.coded ? effect.slots.count ( ) : about.count ); s++ ) {

				one.setting = about.coded ? effect.slots [ s ] : stock::text ( about.parameters [ s ].name );
				free.push ( one );

			}

		}

	}

	for ( int32_t f = free.count ( ) - 1; f >= 0; f-- )
		if ( sound::drives_find ( in, free [ f ].bus.get ( ), free [ f ].effect.get ( ), free [ f ].setting.get ( ) ) >= 0 )
			free.remove ( f );

	for ( const sound::desk_drive& one : free )
		choices.push ( views_driving_label ( one ) );

	if ( choices.empty ( ) || !gui::choice ( made.ui, "drive add", "Add drive", choices, picked ) )
		return;

	made.mixing.drive = sound::drives_name ( free [ picked ] );
	wanted = views_driving_target ( "mixer_drive_add", free [ picked ] );

}

void workshop::views_driving_one ( shell& made, const sound::desk_drive& one, stock::text& wanted ) {

	stock::text change = views_driving_target ( "mixer_drive_set", one );
	float over = one.over;
	mixer_dial how;

	views_driving_source ( made, one, change, wanted );
	how.most = DESK_MOOD_SECONDS_MOST;
	how.open = true;
	how.line = stock::writer ( ).add ( change ).add ( " over=" ).take ( );
	views_mixer_named ( made, "Glides over, s" );
	views_mixer_dial ( made, "drive over", over, how, wanted );
	gui::end ( made.ui );
	views_driving_points ( made, one, wanted );

}

void workshop::views_driving_source ( shell& made, const sound::desk_drive& one, const stock::text& change, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t by = static_cast < int32_t > ( one.by );
	stock::list < stock::text > choices;
	stock::text typed;
	int32_t picked = -1;

	for ( const char* each : driving_follows_shown )
		choices.push ( stock::text ( each ) );

	views_mixer_named ( made, "Follows" );

	int32_t follows = ui.nodes.count ( );

	if ( gui::choice ( ui, "drive follows", driving_follows_shown [ by ], choices, picked ) )
		wanted = stock::writer ( ).add ( change ).add ( " follows=" ).add ( driving_follows [ picked ] ).take ( );

	views_mixer_fill ( ui, follows );
	gui::end ( ui );

	if ( one.by == sound::drive_by::TIME ) {

		float every = one.every;
		mixer_dial how;

		how.least = DESK_EVERY_LEAST;
		how.most = DESK_EVERY_MOST;
		how.open = true;
		how.line = stock::writer ( ).add ( change ).add ( " every=" ).take ( );
		views_mixer_named ( made, "Every, s" );
		views_mixer_dial ( made, "drive every", every, how, wanted );
		gui::end ( ui );

		return;

	}

	views_mixer_named ( made, one.by == sound::drive_by::LEVEL ? "Bus" : "Value" );

	int32_t source = ui.nodes.count ( );

	if ( one.by == sound::drive_by::LEVEL ) {

		choices.clear ( );

		for ( const sound::desk_bus& bus : made.mixing.file.buses )
			choices.push ( bus.name );

		if ( gui::choice ( ui, "drive bus", one.source.get ( ), choices, picked ) )
			wanted = stock::writer ( ).add ( change ).add ( " source=" ).add ( choices [ picked ] ).take ( );

	} else {

		if ( gui::field_kept ( gui::text_field ( ui, "drive value", one.source.get ( ), typed ) ) && !( typed == one.source ) )
			wanted = stock::writer ( ).add ( change ).add ( " source=" ).add ( actions_quoted ( typed ) ).take ( );

		gui::tip ( ui, source, "The name game code gives sounds.value" );

	}

	views_mixer_fill ( ui, source );
	gui::end ( ui );

}

void workshop::views_driving_points ( shell& made, const sound::desk_drive& one, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text point = views_driving_target ( "mixer_drive_point", one );
	float least = 0.0f;
	float most = 0.0f;
	const char* places [ DRIVING_FOLLOWS ] = { "Points: value, setting", "Points: dB, setting", "Points: part of the round, setting" };

	sound::drives_range ( made.mixing.file, one, least, most );
	gui::keep_start ( ui, gui::label ( ui, places [ static_cast < int32_t > ( one.by ) ], gui::tone::TEXT_DIM ) );

	for ( int32_t p = 0; p < one.points.count ( ); p++ ) {

		sound::desk_point each = one.points [ p ];
		mixer_dial at;
		mixer_dial to;
		int32_t row = gui::row ( ui, "drive point", made.look.space_small, 0.0f, p );

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, row, 0.0f, made.look.control_height );
		at.least = one.by == sound::drive_by::VALUE ? -DESK_CODE_MOST : one.by == sound::drive_by::LEVEL ? DESK_SILENT : 0.0f;
		at.most = one.by == sound::drive_by::VALUE ? DESK_CODE_MOST : one.by == sound::drive_by::LEVEL ? DESK_LOUDEST : 1.0f;
		at.open = one.by == sound::drive_by::VALUE;
		at.line = stock::writer ( ).add ( point ).add ( " from=" ).real ( each.at ).add ( " to=" ).real ( each.to ).add ( " at=" ).take ( );
		to.least = least;
		to.most = most;
		to.line = stock::writer ( ).add ( point ).add ( " at=" ).real ( each.at ).add ( " to=" ).take ( );
		views_mixer_dial ( made, "drive point at", each.at, at, wanted );
		views_mixer_dial ( made, "drive point to", each.to, to, wanted );

		if ( one.points.count ( ) > 2 && views_space_tool_button ( made, "Remove point", "mixer_drive_point_remove", gui::glyph::REMOVE, false ) )
			wanted = stock::writer ( ).add ( views_driving_target ( "mixer_drive_point_remove", one ) ).add ( " at=" ).real ( one.points [ p ].at ).take ( );

		gui::end ( ui );

	}

	if ( one.points.count ( ) >= DESK_POINTS_MOST )
		return;

	const sound::desk_point& before = one.points [ one.points.count ( ) - 2 ];
	const sound::desk_point& last = one.points.back ( );

	gui::row ( ui, "drive buttons" );

	if ( shell_button ( made, "Add point", "mixer_drive_point" ) )
		wanted = stock::writer ( ).add ( point ).add ( " at=" ).real ( ( before.at + last.at ) * 0.5f ).add ( " to=" ).real ( ( before.to + last.to ) * 0.5f ).take ( );

	gui::end ( ui );

}

stock::text workshop::views_driving_target ( const char* action, const sound::desk_drive& one ) {

	stock::writer said;

	said.add ( action ).add ( " bus=" ).add ( one.bus );

	if ( !one.effect.empty ( ) )
		said.add ( " effect=" ).add ( one.effect ).add ( " setting=" ).add ( one.setting );

	return said.take ( );

}

stock::text workshop::views_driving_label ( const sound::desk_drive& one ) {

	if ( one.effect.empty ( ) )
		return stock::writer ( ).add ( one.bus ).add ( ": gain" ).take ( );

	return stock::writer ( ).add ( one.bus ).add ( ": " ).add ( one.effect ).letter ( ' ' ).add ( one.setting ).take ( );

}