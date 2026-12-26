#include "workshop/views/mixer/mixer.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/driving/driving.h"
#include "workshop/views/flow/flow.h"
#include "workshop/views/profiler/profiler.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/naming/naming.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/viewport/viewport.h"
#include "sound/mixing/levels/levels.h"
#include "sound/outputs/speakers/speakers.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const float workshop::mixer_stops [ MIXER_STOPS ] [ 2 ] = { { 0.0f, -96.0f }, { 0.125f, -48.0f }, { 0.35f, -24.0f }, { 0.5f, -12.0f }, { 0.75f, 0.0f }, { 1.0f, 24.0f } };

constinit const int32_t workshop::mixer_marks [ MIXER_MARKS ] = { 24, 12, 0, -6, -12, -24, -48 };

void workshop::views_mixer ( shell& made ) {

	gui::context& ui = made.ui;
	mixing_sheet& sheet = made.mixing;
	int32_t box = gui::panel ( ui, "mixer", gui::tone::PANEL, made.look.space, made.look.space );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );
	mixing_look ( sheet, made.at ? made.at->game : nullptr );

	if ( !sheet.ready ) {

		views_mixer_missing ( made, wanted );
		gui::end ( ui );

	} else {

		views_mixer_bar ( made, wanted );

		const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
		bool below = before && before->width < MIXER_STRIP * 2.0f + MIXER_SIDE + made.look.space * 5.0f;

		if ( below && sheet.page == mixing_page::STRIPS )
			gui::scroller ( ui, "mixer body", made.look.space );
		else
			gui::grow ( ui, gui::row ( ui, "mixer body", made.look.space ), 1.0f );

		if ( sheet.page == mixing_page::FLOW )
			views_flow ( made );
		else if ( sheet.page == mixing_page::LOG )
			views_flow_log ( made );
		else
			views_mixer_strips ( made, below, wanted );

		if ( sheet.page == mixing_page::STRIPS || ( sheet.page == mixing_page::FLOW && !below ) )
			views_mixer_side ( made, below, wanted );

		gui::end ( ui );
		gui::end ( ui );

	}

	if ( wanted.empty ( ) )
		return;

	shell_act ( made, wanted.get ( ) );

	if ( made.status_wrong )
		mixing_lay ( sheet );

}

void workshop::views_mixer_missing ( shell& made, stock::text& wanted ) {

	const mixing_sheet& sheet = made.mixing;
	bool open = made.at && made.at->game;

	if ( !sheet.problem.empty ( ) ) {

		gui::keep_start ( made.ui, gui::label ( made.ui, stock::writer ( ).add ( stock::path_name ( sheet.path ) ).add ( ", " ).add ( sheet.problem ).take ( ).get ( ), gui::tone::DANGER ) );

		return;

	}

	gui::keep_start ( made.ui, gui::label ( made.ui, open ? "This project has no mixer yet. A mixer groups sounds into buses with levels, sends and effects." : "Open a project to mix its sound", gui::tone::TEXT_DIM ) );

	if ( !open )
		return;

	gui::row ( made.ui, "mixer create" );

	if ( shell_button ( made, "Create mixer", "mixer_create" ) )
		wanted = stock::text ( "mixer_create" );

	gui::end ( made.ui );

}

void workshop::views_mixer_bar ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	mixing_sheet& sheet = made.mixing;
	int32_t bar = gui::row ( ui, "mixer bar", made.look.space );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ bar ].id );
	bool narrow = before && before->width < MIXER_BAR_WIDE;
	int32_t mood = sound::desk_find_mood ( sheet.file, sheet.mood.get ( ) );
	stock::list < stock::text > moods;
	stock::writer said;
	int32_t picked = -1;

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( views_space_tool_button ( made, "Add bus", "mixer_bus_add", gui::glyph::ADD, false ) )
		wanted = stock::writer ( ).add ( "mixer_bus_add name=" ).add ( views_mixer_free ( made, "bus" ) ).take ( );

	const char* pages [ 3 ] = { "Strips", "Flow", "Log" };

	for ( int32_t p = 0; p < 3; p++ )
		if ( views_space_mode_button ( made, pages [ p ], sheet.page == static_cast < mixing_page > ( p ) ) )
			sheet.page = static_cast < mixing_page > ( p );

	moods.push ( stock::text ( MIXER_NO_MOOD ) );

	for ( const sound::desk_mood& one : sheet.file.moods )
		moods.push ( one.name );

	moods.push ( stock::text ( MIXER_NEW_MOOD ) );

	if ( !narrow )
		gui::label ( ui, "Mood", gui::tone::TEXT_DIM );

	int32_t chosen = ui.nodes.count ( );

	if ( gui::choice ( ui, "mixer mood", mood < 0 ? MIXER_NO_MOOD : sheet.mood.get ( ), moods, picked ) ) {

		if ( picked == moods.count ( ) - 1 ) {

			wanted = stock::writer ( ).add ( "mixer_mood_add name=" ).add ( views_mixer_free ( made, "mood" ) ).take ( );

		} else {

			sheet.mood = picked > 0 ? moods [ picked ] : stock::text ( );
			mixing_lay ( sheet );

			if ( made.play.playing )
				wanted = stock::writer ( ).add ( "mixer_mood_play name=" ).add ( actions_quoted ( sheet.mood ) ).take ( );

		}

	}

	gui::tip ( ui, chosen, "A mood is a set of levels and effect settings the game glides into. While one is picked, levels and effects are changed in it alone." );

	if ( made.play.playing && narrow )
		said.number ( sheet.counts.mixed ).add ( " heard" );
	else if ( made.play.playing )
		said.number ( sheet.counts.mixed ).add ( " heard, " ).number ( sheet.counts.silent_voices ).add ( " silent, limiter " ).fixed ( static_cast < double > ( sound::gain_to_decibels ( sheet.counts.limiter_gain ) ), 1 ).add ( " dB" );
	else
		said.add ( stock::path_name ( sheet.path ) );

	int32_t words = gui::label ( ui, said.get ( ), gui::tone::TEXT_DIM );

	views_mixer_fill ( ui, words );
	ui.nodes [ words ].cut_end = true;
	gui::end ( ui );

}

void workshop::views_mixer_strips ( shell& made, bool below, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const sound::desk& shown = made.mixing.laid;
	int32_t effects = 0;
	int32_t sends = 0;

	for ( const sound::desk_bus& each : shown.buses ) {

		effects = stock::max ( effects, stock::min ( each.effects.count ( ) + 1, DESK_EFFECTS_MOST ) );
		sends = stock::max ( sends, stock::min ( each.sends.count ( ) + 1, DESK_SENDS_MOST ) );

	}

	if ( below )
		gui::column ( ui, "mixer strips" );
	else
		gui::scroller ( ui, "mixer strips" );

	int32_t row = gui::scroller_across ( ui, "mixer row", made.look.space );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ row ].id );
	float buses = static_cast < float > ( shown.buses.count ( ) );
	float share = before ? stock::floor ( ( before->width + made.look.space ) / buses ) - made.look.space : 0.0f;

	gui::grow ( ui, row, 1.0f );

	for ( int32_t b = 0; b < shown.buses.count ( ); b++ )
		views_mixer_strip ( made, b, stock::clamp ( share, MIXER_STRIP_LEAST, MIXER_STRIP ), effects, sends, wanted );

	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_mixer_strip ( shell& made, int32_t bus, float width, int32_t effects, int32_t sends, stock::text& wanted ) {

	gui::context& ui = made.ui;
	mixing_sheet& sheet = made.mixing;
	const sound::desk_bus& each = sheet.laid.buses [ bus ];
	float gap = made.look.space_small;
	stock::list < stock::text > choices;
	stock::text typed;
	int32_t picked = -1;

	int32_t strip = gui::panel ( ui, stock::writer ( ).add ( "strip " ).add ( each.name ).take ( ).get ( ), gui::tone::NONE, gap, gap );

	ui.nodes [ strip ].outlined = true;
	gui::size ( ui, strip, width, 0.0f );

	int32_t head = gui::row ( ui, "strip head", gap );

	gui::align ( ui, head, gui::node_align::CENTER );
	gui::size ( ui, head, 0.0f, made.look.control_height );

	int32_t name = ui.nodes.count ( );

	if ( bus == 0 )
		ui.nodes [ gui::label ( ui, "Master" ) ].inset = made.look.space;
	else if ( gui::field_kept ( gui::text_field ( ui, "strip name", each.name.get ( ), typed ) ) && !( typed == each.name ) )
		wanted = stock::writer ( ).add ( views_mixer_target ( made, "mixer_bus_set", bus ) ).add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );

	views_mixer_fill ( ui, name );

	if ( bus > 0 && views_space_tool_button ( made, "Remove bus", "mixer_bus_remove", gui::glyph::REMOVE, false ) )
		wanted = views_mixer_target ( made, "mixer_bus_remove", bus );

	gui::end ( ui );

	if ( bus == 0 ) {

		int32_t out = gui::row ( ui, "strip out" );

		gui::align ( ui, out, gui::node_align::CENTER );
		gui::size ( ui, out, 0.0f, made.look.control_height );

		int32_t words = gui::label ( ui, "to the speakers", gui::tone::TEXT_DIM );

		views_mixer_fill ( ui, words );
		ui.nodes [ words ].inset = made.look.space;
		ui.nodes [ words ].cut_end = true;
		gui::end ( ui );

	} else {

		for ( const sound::desk_bus& one : sheet.file.buses )
			if ( !sound::desk_reaches ( sheet.file, sound::desk_find ( sheet.file, one.name.get ( ) ), bus ) )
				choices.push ( one.name );

		if ( gui::choice ( ui, "strip parent", stock::writer ( ).add ( "to " ).add ( each.parent ).take ( ).get ( ), choices, picked ) )
			wanted = stock::writer ( ).add ( views_mixer_target ( made, "mixer_bus_set", bus ) ).add ( " parent=" ).add ( choices [ picked ] ).take ( );

	}

	for ( int32_t e = 0; e < effects; e++ ) {

		if ( e < each.effects.count ( ) ) {

			views_mixer_effect_row ( made, bus, e, wanted );

			continue;

		}

		if ( e > each.effects.count ( ) ) {

			views_mixer_blank ( made, "no effect", e );

			continue;

		}

		choices.clear ( );

		for ( int32_t k = 1; k < CATALOG_KINDS; k++ )
			choices.push ( naming_label ( sound::catalog_effects [ k ].name ) );

		if ( gui::choice ( ui, "strip effect", "Add effect", choices, picked ) )
			wanted = stock::writer ( ).add ( views_mixer_target ( made, "mixer_effect_add", bus ) ).add ( " kind=" ).add ( sound::catalog_effects [ picked + 1 ].name ).take ( );

	}

	choices.clear ( );

	for ( const sound::desk_bus& one : sheet.file.buses ) {

		bool taken = bus == 0 || sound::desk_reaches ( sheet.file, sound::desk_find ( sheet.file, one.name.get ( ) ), bus );

		for ( const sound::desk_send& send : each.sends )
			taken = taken || send.to == one.name;

		if ( !taken )
			choices.push ( one.name );

	}

	for ( int32_t s = 0; s < sends; s++ ) {

		if ( s < each.sends.count ( ) )
			views_mixer_send_row ( made, bus, s, wanted );
		else if ( s > each.sends.count ( ) || choices.empty ( ) )
			views_mixer_blank ( made, "no send", s );
		else if ( gui::choice ( ui, "strip send", "Add send", choices, picked ) )
			wanted = stock::writer ( ).add ( views_mixer_target ( made, "mixer_send_set", bus ) ).add ( " to=" ).add ( choices [ picked ] ).add ( " level=-12" ).take ( );

	}

	views_mixer_heard_row ( made, bus, wanted );
	sheet.faders [ bus ].made = &made;
	sheet.faders [ bus ].bus = bus;

	int32_t fader = gui::viewport ( ui, "strip fader", views_mixer_draw, &sheet.faders [ bus ] );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ fader ].id );

	gui::size ( ui, fader, 0.0f, MIXER_FADER_LEAST );

	if ( before ) {

		gui::node box = *before;

		box.hovered = ui.nodes [ fader ].hovered;
		views_mixer_fade ( made, bus, box, wanted );

	}

	views_mixer_level_row ( made, bus, wanted );
	gui::end ( ui );

}

void workshop::views_mixer_effect_row ( shell& made, int32_t bus, int32_t effect, stock::text& wanted ) {

	gui::context& ui = made.ui;
	mixing_sheet& sheet = made.mixing;
	const sound::desk_bus& each = sheet.laid.buses [ bus ];
	const sound::desk_effect& one = each.effects [ effect ];
	bool shown = sheet.bus == each.name && sheet.effect == one.name;
	int32_t row = gui::row ( ui, "strip effect row", made.look.space_small, 0.0f, effect );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	ui.nodes [ row ].inset = made.look.space_small;

	int32_t check = ui.nodes.count ( );

	if ( gui::check ( ui, "strip effect on", !one.off ) )
		wanted = stock::writer ( ).add ( views_mixer_target ( made, "mixer_effect_set", bus ) ).add ( " effect=" ).add ( one.name ).add ( one.off ? " on=true" : " on=false" ).add ( sheet.mood.empty ( ) ? "" : " mood=" ).add ( sheet.mood ).take ( );

	gui::tip ( ui, check, one.off ? "Turn the effect on" : "Turn the effect off" );

	int32_t name = ui.nodes.count ( );

	if ( gui::selectable ( ui, one.name.get ( ), shown ) ) {

		sheet.bus = shown ? stock::text ( ) : each.name;
		sheet.effect = shown ? stock::text ( ) : one.name;

	}

	views_mixer_fill ( ui, name );
	ui.nodes [ name ].cut_end = true;
	ui.nodes [ name ].ink = one.off ? gui::tone::TEXT_DIM : gui::tone::TEXT;
	gui::end ( ui );

}

void workshop::views_mixer_send_row ( shell& made, int32_t bus, int32_t send, stock::text& wanted ) {

	gui::context& ui = made.ui;
	sound::desk_send& one = made.mixing.laid.buses [ bus ].sends [ send ];
	mixer_dial how;
	int32_t row = gui::row ( ui, "strip send row", made.look.space_small, 0.0f, send );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	int32_t name = gui::label ( ui, one.to.get ( ), gui::tone::TEXT_DIM );

	views_mixer_fill ( ui, name );
	ui.nodes [ name ].inset = made.look.space;
	ui.nodes [ name ].cut_end = true;
	how.least = DESK_SILENT;
	how.most = DESK_LOUDEST;
	gui::tip ( ui, name, stock::writer ( ).add ( "Sends this bus to " ).add ( one.to ).take ( ).get ( ) );
	how.width = MIXER_LEVEL_WIDTH;
	how.line = stock::writer ( ).add ( views_mixer_target ( made, "mixer_send_set", bus ) ).add ( " to=" ).add ( one.to ).add ( " level=" ).take ( );
	views_mixer_dial ( made, "strip send level", one.decibels, how, wanted );

	if ( views_space_tool_button ( made, "Remove send", "mixer_send_remove", gui::glyph::REMOVE, false ) )
		wanted = stock::writer ( ).add ( views_mixer_target ( made, "mixer_send_remove", bus ) ).add ( " to=" ).add ( one.to ).take ( );

	gui::end ( ui );

}

void workshop::views_mixer_heard_row ( shell& made, int32_t bus, stock::text& wanted ) {

	gui::context& ui = made.ui;
	mixer_dial how;
	float heard = static_cast < float > ( made.mixing.laid.buses [ bus ].heard );
	int32_t row = gui::row ( ui, "strip heard row", made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	int32_t name = gui::label ( ui, "At once", gui::tone::TEXT_DIM );

	views_mixer_fill ( ui, name );
	ui.nodes [ name ].inset = made.look.space;
	ui.nodes [ name ].cut_end = true;
	gui::tip ( ui, name, "How many voices this bus plays at once, with the buses under it. Past that the highest priority is heard, then the loudest, then the newest." );
	how.most = static_cast < float > ( DESK_HEARD_MOST );
	how.width = MIXER_LEVEL_WIDTH;
	how.whole = true;
	how.none = MIXER_NO_LIMIT;
	how.line = stock::writer ( ).add ( views_mixer_target ( made, "mixer_bus_set", bus ) ).add ( " heard=" ).take ( );
	views_mixer_dial ( made, "strip heard", heard, how, wanted );
	gui::end ( ui );

}

void workshop::views_mixer_level_row ( shell& made, int32_t bus, stock::text& wanted ) {

	gui::context& ui = made.ui;
	mixing_sheet& sheet = made.mixing;
	sound::desk_bus& each = sheet.laid.buses [ bus ];
	int32_t mood = sound::desk_find_mood ( sheet.file, sheet.mood.get ( ) );
	int32_t row = gui::row ( ui, "strip level row", made.look.space_small );
	mixer_dial how;
	bool moved = false;

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	how.least = DESK_SILENT;
	how.most = DESK_LOUDEST;
	how.line = stock::writer ( ).add ( views_mixer_target ( made, "mixer_bus_set", bus ) ).add ( sheet.mood.empty ( ) ? "" : " mood=" ).add ( sheet.mood ).add ( " gain=" ).take ( );
	views_mixer_dial ( made, "strip level", each.decibels, how, wanted );

	for ( int32_t g = 0; mood >= 0 && g < sheet.file.moods [ mood ].gains.count ( ); g++ )
		moved = moved || sheet.file.moods [ mood ].gains [ g ].bus == each.name;

	if ( moved && views_space_tool_button ( made, "Leave this level out of the mood", "mixer_mood_clear", gui::glyph::UNDO, false ) )
		wanted = stock::writer ( ).add ( "mixer_mood_clear name=" ).add ( sheet.mood ).add ( " bus=" ).add ( each.name ).take ( );

	if ( views_mixer_letter ( made, "M", "Mute", each.mute ) )
		wanted = stock::writer ( ).add ( views_mixer_target ( made, "mixer_bus_set", bus ) ).add ( each.mute ? " mute=false" : " mute=true" ).take ( );

	if ( bus > 0 && views_mixer_letter ( made, "S", "Solo", each.solo ) )
		wanted = stock::writer ( ).add ( views_mixer_target ( made, "mixer_bus_set", bus ) ).add ( each.solo ? " solo=false" : " solo=true" ).take ( );

	gui::end ( ui );

}

void workshop::views_mixer_side ( shell& made, bool below, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const mixing_sheet& sheet = made.mixing;
	int32_t bus = sound::desk_find ( sheet.laid, sheet.bus.get ( ) );
	int32_t effect = bus < 0 ? -1 : sound::desk_find_effect ( sheet.laid.buses [ bus ], sheet.effect.get ( ) );
	int32_t side = below ? gui::column ( ui, "mixer side", made.look.space_small, made.look.space ) : gui::scroller ( ui, "mixer side", made.look.space_small, made.look.space );

	ui.nodes [ side ].outlined = true;
	ui.nodes [ side ].radius = made.look.radius;
	gui::size ( ui, side, below ? 0.0f : MIXER_SIDE, 0.0f );
	gui::grow ( ui, side, 0.0f );

	if ( effect >= 0 )
		views_mixer_effect ( made, bus, effect, wanted );

	if ( !sheet.mood.empty ( ) )
		views_mixer_mood ( made, wanted );

	if ( effect < 0 ) {

		views_mixer_limits ( made, wanted );
		views_mixer_output ( made, wanted );

	}

	if ( effect < 0 && sheet.mood.empty ( ) )
		views_driving ( made, wanted );

	if ( effect < 0 && made.play.playing ) {

		views_mixer_loudness ( made );
		views_mixer_voices ( made );

	}

	gui::end ( ui );

}

void workshop::views_mixer_effect ( shell& made, int32_t bus, int32_t effect, stock::text& wanted ) {

	gui::context& ui = made.ui;
	mixing_sheet& sheet = made.mixing;
	sound::desk_effect& one = sheet.laid.buses [ bus ].effects [ effect ];
	const sound::effect_about& about = sound::catalog_about ( one.kind );
	int32_t mood = sound::desk_find_mood ( sheet.file, sheet.mood.get ( ) );
	stock::text target = stock::writer ( ).add ( views_mixer_target ( made, "mixer_effect_set", bus ) ).add ( " effect=" ).add ( one.name ).take ( );
	stock::text move = stock::writer ( ).add ( views_mixer_target ( made, "mixer_effect_move", bus ) ).add ( " effect=" ).add ( one.name ).add ( " place=" ).take ( );
	stock::text typed;
	bool moved = false;

	gui::keep_start ( ui, gui::label ( ui, stock::writer ( ).add ( naming_label ( about.name ) ).add ( " on " ).add ( sheet.laid.buses [ bus ].name ).take ( ).get ( ) ) );
	views_mixer_named ( made, "Name" );

	int32_t name = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "effect name", one.name.get ( ), typed ) ) && !( typed == one.name ) )
		wanted = stock::writer ( ).add ( target ).add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );

	views_mixer_fill ( ui, name );
	gui::end ( ui );

	if ( about.keyed ) {

		stock::list < stock::text > choices;
		int32_t picked = -1;

		choices.push ( stock::text ( "Its own bus" ) );

		for ( int32_t b = 1; b < sheet.file.buses.count ( ); b++ )
			if ( !sound::desk_reaches ( sheet.file, bus, b, true ) )
				choices.push ( sheet.file.buses [ b ].name );

		views_mixer_named ( made, "Listens to" );

		int32_t key = ui.nodes.count ( );

		if ( gui::choice ( ui, "effect key", one.key.empty ( ) ? choices [ 0 ].get ( ) : one.key.get ( ), choices, picked ) )
			wanted = stock::writer ( ).add ( target ).add ( " key=" ).add ( picked == 0 ? stock::text ( "none" ) : choices [ picked ] ).take ( );

		views_mixer_fill ( ui, key );
		gui::end ( ui );

	}

	if ( about.filed ) {

		views_mixer_named ( made, "Recording" );

		int32_t file = ui.nodes.count ( );

		if ( gui::field_kept ( gui::text_field ( ui, "effect file", one.file.get ( ), typed ) ) && !( typed == one.file ) )
			wanted = stock::writer ( ).add ( target ).add ( " file=" ).add ( actions_quoted ( typed ) ).take ( );

		gui::field_hint ( ui, file, "sounds/hall.wav" );
		gui::tip ( ui, file, "A recorded clap or sweep of the place, from the game's folder; the bus sounds as if it played there" );
		views_mixer_fill ( ui, file );
		gui::end ( ui );
		views_mixer_named ( made, "" );

		int32_t pick = ui.nodes.count ( );

		if ( gui::button ( ui, "Browse..." ) )
			sheet.browse = stock::writer ( ).add ( target ).add ( " file=" ).take ( );

		gui::tip ( ui, pick, "Pick it with the system's file dialog" );
		gui::end ( ui );

	}

	if ( about.coded )
		views_mixer_code ( made, one, target, wanted );

	for ( int32_t p = 0; p < about.count; p++ ) {

		const sound::effect_parameter& each = about.parameters [ p ];
		mixer_dial how;

		how.least = each.least;
		how.most = each.most;
		how.line = stock::writer ( ).add ( target ).add ( sheet.mood.empty ( ) ? "" : " mood=" ).add ( sheet.mood ).add ( " setting=" ).add ( each.name ).add ( " value=" ).take ( );
		views_mixer_named ( made, stock::writer ( ).add ( naming_label ( each.name ) ).add ( each.unit [ 0 ] ? ", " : "" ).add ( each.unit ).take ( ).get ( ) );
		views_mixer_dial ( made, "effect value", one.values [ p ], how, wanted );
		gui::end ( ui );

	}

	int32_t buttons = gui::row ( ui, "effect buttons", made.look.space_small );

	gui::align ( ui, buttons, gui::node_align::CENTER );
	gui::size ( ui, buttons, 0.0f, made.look.control_height );

	if ( effect > 0 && shell_button ( made, "Earlier", "mixer_effect_move" ) )
		wanted = stock::writer ( ).add ( move ).number ( effect - 1 ).take ( );

	if ( effect + 1 < sheet.laid.buses [ bus ].effects.count ( ) && shell_button ( made, "Later", "mixer_effect_move" ) )
		wanted = stock::writer ( ).add ( move ).number ( effect + 1 ).take ( );

	if ( shell_button ( made, "Remove", "mixer_effect_remove" ) )
		wanted = stock::writer ( ).add ( views_mixer_target ( made, "mixer_effect_remove", bus ) ).add ( " effect=" ).add ( one.name ).take ( );

	gui::end ( ui );

	for ( int32_t e = 0; mood >= 0 && e < sheet.file.moods [ mood ].effects.count ( ); e++ )
		moved = moved || ( sheet.file.moods [ mood ].effects [ e ].bus == sheet.bus && sheet.file.moods [ mood ].effects [ e ].effect == sheet.effect );

	if ( !moved )
		return;

	gui::row ( ui, "effect mood" );

	if ( shell_button ( made, "Leave out of the mood", "mixer_mood_clear" ) )
		wanted = stock::writer ( ).add ( "mixer_mood_clear name=" ).add ( sheet.mood ).add ( " bus=" ).add ( sheet.bus ).add ( " effect=" ).add ( sheet.effect ).take ( );

	gui::end ( ui );

}

void workshop::views_mixer_code ( shell& made, const sound::desk_effect& one, const stock::text& target, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const code::module_host* host = made.play.playing ? &made.play.host : made.authoring_host;
	const code::module_block* block = nullptr;
	stock::list < stock::text > choices;
	int32_t picked = -1;

	for ( int32_t b = 0; host && b < host->blocks.count ( ); b++ ) {

		choices.push ( host->blocks [ b ].name );
		block = host->blocks [ b ].name == one.code ? &host->blocks [ b ] : block;

	}

	views_mixer_named ( made, "Runs" );

	int32_t code = ui.nodes.count ( );

	if ( gui::choice ( ui, "effect code", one.code.empty ( ) ? "Pick a block" : one.code.get ( ), choices, picked ) )
		wanted = stock::writer ( ).add ( target ).add ( " code=" ).add ( choices [ picked ] ).take ( );

	gui::tip ( ui, code, "A sound block of the game's code; the bus goes through it" );
	views_mixer_fill ( ui, code );
	gui::end ( ui );

	if ( !block ) {

		gui::keep_start ( ui, gui::label ( ui, choices.empty ( ) ? "The code has no sound blocks" : "The code has no block of that name" ) );

		return;

	}

	for ( const code::module_knob& knob : block->knobs ) {

		float value = knob.usual;
		mixer_dial how;

		for ( int32_t s = 0; s < one.slots.count ( ); s++ )
			if ( one.slots [ s ] == knob.name )
				value = one.values [ s ];

		how.least = knob.least;
		how.most = knob.most;
		how.line = stock::writer ( ).add ( target ).add ( made.mixing.mood.empty ( ) ? "" : " mood=" ).add ( made.mixing.mood ).add ( " setting=" ).add ( knob.name ).add ( " value=" ).take ( );
		views_mixer_named ( made, naming_label ( knob.name.get ( ) ).get ( ) );
		views_mixer_dial ( made, "effect value", value, how, wanted );
		gui::end ( ui );

	}

}

void workshop::views_mixer_mood ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const mixing_sheet& sheet = made.mixing;
	float seconds = sheet.file.moods [ sound::desk_find_mood ( sheet.file, sheet.mood.get ( ) ) ].seconds;
	stock::text target = stock::writer ( ).add ( "mixer_mood_set name=" ).add ( sheet.mood ).take ( );
	stock::text typed;
	mixer_dial how;

	how.most = DESK_MOOD_SECONDS_MOST;
	how.line = stock::writer ( ).add ( target ).add ( " seconds=" ).take ( );
	gui::column ( ui, "mood side", made.look.space_small );
	gui::keep_start ( ui, gui::label ( ui, stock::writer ( ).add ( "Mood " ).add ( sheet.mood ).take ( ).get ( ) ) );
	views_mixer_named ( made, "Name" );

	int32_t name = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "mood name", sheet.mood.get ( ), typed ) ) && !( typed == sheet.mood ) )
		wanted = stock::writer ( ).add ( target ).add ( " rename=" ).add ( actions_quoted ( typed ) ).take ( );

	views_mixer_fill ( ui, name );
	gui::end ( ui );
	views_mixer_named ( made, "Glides in, s" );
	views_mixer_dial ( made, "mood seconds", seconds, how, wanted );
	gui::end ( ui );
	gui::row ( ui, "mood buttons" );

	if ( shell_button ( made, "Remove mood", "mixer_mood_remove" ) )
		wanted = stock::writer ( ).add ( "mixer_mood_remove name=" ).add ( sheet.mood ).take ( );

	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_mixer_limits ( shell& made, stock::text& wanted ) {

	sound::desk& shown = made.mixing.laid;
	float voices = static_cast < float > ( shown.voices );
	float mixed = static_cast < float > ( shown.mixed_voices );
	const char* names [ 4 ] = { "Voices", "Heard at once", "Ceiling, dB", "Release, s" };
	const char* settings [ 4 ] = { "voices", "mixed", "ceiling", "release" };
	const float ranges [ 4 ] [ 2 ] = { { 1.0f, static_cast < float > ( DESK_VOICES_MOST ) }, { 1.0f, voices }, { -24.0f, 0.0f }, { 0.001f, 5.0f } };
	float* values [ 4 ] = { &voices, &mixed, &shown.ceiling, &shown.release };

	gui::label ( made.ui, "Limits" );

	for ( int32_t i = 0; i < 4; i++ ) {

		mixer_dial how;

		how.least = ranges [ i ] [ 0 ];
		how.most = ranges [ i ] [ 1 ];
		how.whole = i < 2;
		how.line = stock::writer ( ).add ( "mixer_limits " ).add ( settings [ i ] ).letter ( '=' ).take ( );
		views_mixer_named ( made, names [ i ] );
		views_mixer_dial ( made, "limit", *values [ i ], how, wanted );
		gui::end ( made.ui );

	}

	shown.voices = static_cast < int32_t > ( voices );
	shown.mixed_voices = static_cast < int32_t > ( mixed );

}

void workshop::views_mixer_output ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const sound::desk& shown = made.mixing.laid;
	stock::list < stock::text > choices;
	int32_t picked = -1;

	choices.push ( stock::text ( MIXER_DEVICE ) );

	for ( const sound::speaker_layout& one : sound::speakers_layouts )
		choices.push ( stock::text ( one.name ) );

	gui::label ( ui, "Output" );
	views_mixer_named ( made, "Speakers" );

	int32_t speakers = ui.nodes.count ( );

	if ( gui::choice ( ui, "output speakers", shown.speakers.empty ( ) ? MIXER_DEVICE : shown.speakers.get ( ), choices, picked ) )
		wanted = stock::writer ( ).add ( "mixer_limits speakers=" ).add ( picked == 0 ? SPEAKERS_DEVICE : choices [ picked ].get ( ) ).take ( );

	gui::tip ( ui, speakers, "The speakers the game is mixed for, from the next Play. A device with others gets the mix folded to fit." );
	views_mixer_fill ( ui, speakers );
	gui::end ( ui );
	views_mixer_named ( made, "Follow system" );

	int32_t follow = ui.nodes.count ( );

	if ( gui::check ( ui, "output follow", !shown.stays ) )
		wanted = stock::text ( shown.stays ? "mixer_limits follow=true" : "mixer_limits follow=false" );

	gui::tip ( ui, follow, "Moves the sound when another device becomes the system's output. A device that is unplugged is always left." );
	gui::end ( ui );

}

void workshop::views_mixer_loudness ( shell& made ) {

	const char* names [ MIXING_LOUDS ] = { "Now", "Last 3 seconds", "Since the start" };

	gui::tip ( made.ui, gui::label ( made.ui, "Loudness, LUFS" ), "How loud the whole mix sounds, measured as broadcasters do. Moments under a tenth of the loudness around them do not count toward the last line." );

	for ( int32_t i = 0; i < MIXING_LOUDS; i++ ) {

		stock::writer said;

		if ( made.mixing.louds [ i ] > LOUDNESS_SILENT )
			said.fixed ( static_cast < double > ( made.mixing.louds [ i ] ), 1 );
		else
			said.add ( "silent" );

		views_mixer_read ( made, "loudness", i, names [ i ], said.get ( ), gui::tone::TEXT_DIM );

	}

}

void workshop::views_mixer_voices ( shell& made ) {

	const mixing_sheet& sheet = made.mixing;
	int32_t shown = stock::min ( sheet.voices.count ( ), MIXER_VOICES_SHOWN );

	gui::tip ( made.ui, gui::label ( made.ui, "Voices, dB" ), "Every sound that is playing and its level before its bus. Dim ones play on unheard because louder ones took the room." );

	for ( int32_t i = 0; i < shown; i++ ) {

		const play::hearing_line& one = sheet.voices [ i ];
		stock::writer said;

		said.fixed ( static_cast < double > ( stock::max ( one.decibels, DESK_SILENT ) ), 1 );
		gui::tip ( made.ui, views_mixer_read ( made, "voice", i, one.name.get ( ), said.get ( ), one.heard ? gui::tone::TEXT : gui::tone::TEXT_DIM ), stock::writer ( ).add ( "On " ).add ( one.bus ).take ( ).get ( ) );

	}

	if ( shown == 0 )
		gui::label ( made.ui, "Nothing plays", gui::tone::TEXT_DIM );

	if ( shown < sheet.voices.count ( ) )
		gui::label ( made.ui, stock::writer ( ).add ( "and " ).number ( sheet.voices.count ( ) - shown ).add ( " more" ).take ( ).get ( ), gui::tone::TEXT_DIM );

}

int32_t workshop::views_mixer_read ( shell& made, const char* key, int32_t index, const char* name, const char* value, gui::tone tone ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space, 0.0f, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	int32_t words = gui::label ( ui, name, tone );

	views_mixer_fill ( ui, words );
	ui.nodes [ words ].cut_end = true;
	gui::label ( ui, value, tone );
	gui::end ( ui );

	return row;

}

void workshop::views_mixer_named ( shell& made, const char* words ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, words, made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	int32_t name = gui::label ( ui, words, gui::tone::TEXT_DIM );

	ui.nodes [ name ].want_width = MIXER_NAME_WIDTH;
	ui.nodes [ name ].cut_end = true;

}

void workshop::views_mixer_dial ( shell& made, const char* key, float& value, const mixer_dial& how, stock::text& wanted ) {

	gui::context& ui = made.ui;
	float span = how.most - how.least;
	double from = ui.dragging ? ui.drag_value : static_cast < double > ( value );
	bool whole = how.whole || ( value == stock::floor ( value ) && span > 200.0f );
	int32_t decimals = how.fine ? 3 : whole ? 0 : span >= 24.0f ? 1 : 2;
	double step = how.fine ? 0.001 : how.open ? 0.01 * stock::max ( 1.0, stock::abs ( from ) ) : how.whole ? 1.0 : span > 200.0f ? stock::max ( 1.0, stock::floor ( stock::abs ( from ) / 100.0 ) ) : span >= 24.0f ? 0.1 : 0.01;
	double out = 0.0;
	int32_t at = ui.nodes.count ( );
	stock::text shown = how.none && value == 0.0f ? stock::text ( how.none ) : stock::writer ( ).fixed ( static_cast < double > ( value ), decimals ).take ( );

	if ( how.open )
		shown = stock::writer ( ).real ( value ).take ( );
	int32_t result = gui::number ( ui, key, shown.get ( ), static_cast < double > ( value ), step, out );

	ui.nodes [ at ].want_width = how.width > 0.0f ? how.width : 1.0f;
	gui::grow ( ui, at, how.width > 0.0f ? 0.0f : 1.0f );

	if ( result != NUMBER_DRAGGING && result != NUMBER_DONE )
		return;

	float set = stock::clamp ( static_cast < float > ( out ), how.least, how.most );

	if ( result == NUMBER_DRAGGING ) {

		value = set;
		mixing_preview ( made.mixing, made.play );

		return;

	}

	wanted = stock::writer ( ).add ( how.line ).real ( set ).take ( );

}

bool workshop::views_mixer_letter ( shell& made, const char* letter, const char* tip, bool on ) {

	gui::context& ui = made.ui;
	int32_t at = ui.nodes.count ( );
	bool clicked = gui::selectable ( ui, letter, on );

	gui::size ( ui, at, MIXER_LETTER, made.look.control_height );
	ui.nodes [ at ].padding = stock::floor ( ( MIXER_LETTER - views_profiler_measure ( made, letter ) ) * 0.5f );
	gui::tip ( ui, at, tip );

	return clicked;

}

void workshop::views_mixer_blank ( shell& made, const char* key, int32_t index ) {

	gui::size ( made.ui, gui::row ( made.ui, key, 0.0f, 0.0f, index ), 0.0f, made.look.control_height );
	gui::end ( made.ui );

}

void workshop::views_mixer_fill ( gui::context& ui, int32_t at ) {

	gui::grow ( ui, at, 1.0f );
	ui.nodes [ at ].want_width = 1.0f;

}

stock::text workshop::views_mixer_target ( const shell& made, const char* action, int32_t bus ) {

	return stock::writer ( ).add ( action ).add ( " bus=" ).add ( made.mixing.laid.buses [ bus ].name ).take ( );

}

stock::text workshop::views_mixer_free ( const shell& made, const char* stem ) {

	const sound::desk& in = made.mixing.file;

	for ( int32_t number = 1; ; number++ ) {

		stock::text name = stock::writer ( ).add ( stem ).number ( number ).take ( );

		if ( sound::desk_find ( in, name.get ( ) ) < 0 && sound::desk_find_mood ( in, name.get ( ) ) < 0 )
			return name;

	}

}

float workshop::views_mixer_place ( float decibels ) {

	for ( int32_t s = 1; s < MIXER_STOPS; s++ )
		if ( decibels <= mixer_stops [ s ] [ 1 ] )
			return stock::max ( 0.0f, mixer_stops [ s - 1 ] [ 0 ] + ( decibels - mixer_stops [ s - 1 ] [ 1 ] ) / ( mixer_stops [ s ] [ 1 ] - mixer_stops [ s - 1 ] [ 1 ] ) * ( mixer_stops [ s ] [ 0 ] - mixer_stops [ s - 1 ] [ 0 ] ) );

	return 1.0f;

}

float workshop::views_mixer_decibels ( float place ) {

	for ( int32_t s = 1; s < MIXER_STOPS; s++ )
		if ( place <= mixer_stops [ s ] [ 0 ] )
			return stock::max ( DESK_SILENT, mixer_stops [ s - 1 ] [ 1 ] + ( place - mixer_stops [ s - 1 ] [ 0 ] ) / ( mixer_stops [ s ] [ 0 ] - mixer_stops [ s - 1 ] [ 0 ] ) * ( mixer_stops [ s ] [ 1 ] - mixer_stops [ s - 1 ] [ 1 ] ) );

	return DESK_LOUDEST;

}

void workshop::views_mixer_fade ( shell& made, int32_t bus, const gui::node& box, stock::text& wanted ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	mixing_sheet& sheet = made.mixing;
	sound::desk_bus& each = sheet.laid.buses [ bus ];
	bool started = pointer.down && !made.ui.was_down && box.hovered;
	float travel = box.height - MIXER_THUMB;
	stock::text line = stock::writer ( ).add ( views_mixer_target ( made, "mixer_bus_set", bus ) ).add ( sheet.mood.empty ( ) ? "" : " mood=" ).add ( sheet.mood ).add ( " gain=" ).take ( );

	if ( started && pointer.twice ) {

		wanted = stock::writer ( ).add ( line ).number ( 0 ).take ( );

		return;

	}

	if ( started ) {

		float thumb = box.y + ( 1.0f - views_mixer_place ( each.decibels ) ) * travel;
		bool grabbed = pointer.y >= thumb && pointer.y <= thumb + MIXER_THUMB;

		sheet.held = each.name;
		sheet.grip = grabbed ? pointer.y - thumb : MIXER_THUMB * 0.5f;

	}

	if ( !( sheet.held == each.name ) )
		return;

	if ( pointer.down ) {

		float place = 1.0f - ( pointer.y - sheet.grip - box.y ) / travel;
		float decibels = stock::round ( views_mixer_decibels ( stock::clamp ( place, 0.0f, 1.0f ) ) * 10.0f ) / 10.0f;

		if ( decibels == each.decibels )
			return;

		each.decibels = decibels;
		mixing_preview ( sheet, made.play );

		return;

	}

	sheet.held = stock::text ( );
	wanted = stock::writer ( ).add ( line ).real ( each.decibels ).take ( );

}

void workshop::views_mixer_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const mixing_fader& fader = *static_cast < const mixing_fader* > ( given );
	const shell& made = *fader.made;
	const mixing_sheet& sheet = made.mixing;

	if ( fader.bus >= sheet.laid.buses.count ( ) )
		return;

	const sound::desk_bus& each = sheet.laid.buses [ fader.bus ];
	const mixing_level* level = mixing_level_of ( sheet, each.name );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* groove = gui::style_color ( made.look, gui::tone::CONTROL_PRESS );
	float gap = made.look.space;
	float left = stock::round ( x + ( width - MIXER_MARK_WIDTH - MIXER_THUMB_WIDTH - MIXER_METER - gap * 2.0f ) * 0.5f );
	float slot = left + MIXER_MARK_WIDTH + gap;
	float meter = slot + MIXER_THUMB_WIDTH + gap;
	float top = y + MIXER_THUMB * 0.5f;
	float travel = height - MIXER_THUMB;

	graphics::canvas_rounded ( paint, slot + ( MIXER_THUMB_WIDTH - MIXER_TRACK ) * 0.5f, top, MIXER_TRACK, travel, MIXER_TRACK * 0.5f, groove );
	graphics::canvas_rectangle ( paint, meter, top, MIXER_METER, travel, groove );

	for ( int32_t mark : mixer_marks ) {

		stock::text words = stock::writer ( ).number ( mark ).take ( );
		float line = stock::round ( top + ( 1.0f - views_mixer_place ( static_cast < float > ( mark ) ) ) * travel );
		float words_y = stock::clamp ( views_words_top ( made, line, 1.0f ), y - 2.0f, y + height - made.look.text - 4.0f );

		views_profiler_words ( made, paint, words.get ( ), stock::round ( left + MIXER_MARK_WIDTH - views_profiler_measure ( made, words.get ( ) ) ), words_y, dim, MIXER_MARK_WIDTH );

	}

	if ( level && level->shown > DESK_SILENT ) {

		float loud = stock::round ( views_mixer_place ( level->shown ) * travel );

		graphics::canvas_rectangle ( paint, meter, top + travel - loud, MIXER_METER, loud, gui::style_color ( made.look, level->shown > 0.0f ? gui::tone::DANGER : gui::tone::ACCENT ) );

	}

	float thumb = stock::round ( y + ( 1.0f - views_mixer_place ( each.decibels ) ) * travel );

	graphics::canvas_rounded ( paint, slot, thumb, MIXER_THUMB_WIDTH, MIXER_THUMB, 2.0f, gui::style_color ( made.look, each.mute ? gui::tone::TEXT_DIM : gui::tone::TEXT ) );
	graphics::canvas_rectangle ( paint, slot, thumb + MIXER_THUMB * 0.5f - 1.0f, MIXER_THUMB_WIDTH, 2.0f, gui::style_color ( made.look, gui::tone::PANEL ) );

}