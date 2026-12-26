#include "workshop/views/turned/turned.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/turning/turning.h"
#include "workshop/browsing/browsing.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/tab/tab.h"
#include "gui/widgets/viewport/viewport.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_turned ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "turned", gui::tone::PANEL, made.look.space_small, made.look.space );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !made.at || !made.at->game || made.at->game->file.empty ( ) ) {

		int32_t said = gui::label ( ui, "Turned sprites are kept in a project; open one to turn models into sprite sheets", gui::tone::TEXT_DIM );

		ui.nodes [ said ].wraps = true;
		gui::end ( ui );

		return;

	}

	turning_state& kept = made.turning;
	stock::text root = browsing_root ( *made.at->game );

	if ( !kept.ready ) {

		kept.ready = true;
		kept.angles = stock::text ( "0 90 180 270" );
		kept.pitch = stock::text ( "0" );
		kept.rate = stock::text ( "12" );
		kept.cell = stock::text ( "32" );

	}

	if ( !( kept.loaded_for == kept.path ) )
		turning_state_load ( kept, root );

	if ( !kept.checked )
		turning_state_check ( kept, root );

	int32_t list = gui::scroller ( ui, "turned rows", made.look.space_small );

	gui::grow ( ui, list, 1.0f );
	views_turned_field ( made, "sheet", "Sheet", "The .turned file; its pictures go beside it", kept.path, "sheet" );
	views_turned_field ( made, "model", "Model", "A .gltf, .glb, .fbx, .obj, .dae, .3ds, .dxf, .step, .stp, .ifc, .iges, .igs, .stl, .ply, .abc, .vdb, .usd, .usda, .usdc, .usdz, .blend or .kiln file", kept.model, "model" );
	views_turned_field ( made, "clips", "Clips", "Separated by commas; empty for every clip", kept.clips, nullptr );
	views_turned_field ( made, "angles", "Angles", "Degrees about the up axis; 0 faces the front", kept.angles, nullptr );
	views_turned_field ( made, "pitch", "Pitch", "Degrees the view looks down", kept.pitch, nullptr );
	views_turned_field ( made, "rate", "Frame rate", "Frames a second from each clip", kept.rate, nullptr );
	views_turned_field ( made, "cell", "Cell", "Pixels across one frame", kept.cell, nullptr );
	views_turned_light ( made );
	views_turned_field ( made, "palette", "Palette", "A picture of colors or a list like #1a1c2c; empty keeps every color", kept.palette, "palette" );
	views_turned_field ( made, "outline", "Outline", "A color like #000000; empty for none", kept.outline, nullptr );

	int32_t said = gui::label ( ui, kept.status.get ( ), kept.stale ? gui::tone::ACCENT : gui::tone::TEXT_DIM );

	ui.nodes [ said ].wraps = true;
	views_turned_buttons ( made, wanted );

	if ( kept.exists && kept.sheet.columns > 0 )
		views_turned_sheet ( made );

	gui::end ( ui );
	gui::end ( ui );

	if ( wanted.empty ( ) )
		return;

	shell_act ( made, wanted.get ( ) );
	kept.checked = false;

}

void workshop::views_turned_field ( shell& made, const char* key, const char* name, const char* note, stock::text& value, const char* browse ) {

	gui::context& ui = made.ui;
	stock::text typed;
	int32_t row = gui::row ( ui, key, made.look.space );
	int32_t named = gui::label ( ui, name, gui::tone::TEXT );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ named ].want_width = TURNED_VIEW_LABEL;

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "value", value.get ( ), typed ) ) )
		value = typed;

	gui::field_hint ( ui, field, note );
	gui::tip ( ui, field, note );
	gui::grow ( ui, field, 1.0f );

	if ( browse ) {

		int32_t pick = ui.nodes.count ( );

		if ( gui::button ( ui, "Browse..." ) )
			made.turning.browse = stock::text ( browse );

		gui::tip ( ui, pick, "Pick it with the system's file dialog" );

	}

	gui::end ( ui );

}

void workshop::views_turned_light ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > options;
	int32_t picked = -1;
	int32_t row = gui::row ( ui, "light", made.look.space );
	int32_t named = gui::label ( ui, "Light", gui::tone::TEXT );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ named ].want_width = TURNED_VIEW_LABEL;
	options.push ( stock::text ( "Lit from the upper left" ) );
	options.push ( stock::text ( "Flat, for 2D lights" ) );

	int32_t at = ui.nodes.count ( );

	if ( gui::choice ( ui, "light choice", options [ made.turning.lit ? 0 : 1 ].get ( ), options, picked ) && picked >= 0 && picked < 2 )
		made.turning.lit = picked == 0;

	gui::grow ( ui, at, 1.0f );
	gui::end ( ui );

}

void workshop::views_turned_buttons ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	turning_state& kept = made.turning;
	int32_t row = gui::row ( ui, "turned actions", made.look.space );
	bool named = content::turned_is ( kept.path ) && !kept.model.empty ( );

	gui::align ( ui, row, gui::node_align::CENTER );

	if ( shell_button ( made, "Turn", "turned_make" ) && named )
		wanted = turning_command ( kept );

	if ( kept.exists && shell_button ( made, "Turn again", "turned_update" ) )
		wanted = action_line ( "turned_update" ).text ( "path", kept.path ).truth ( "processor", kept.processor ).take ( );

	if ( kept.exists && kept.sheet.columns > 0 && made.selected && !made.play.playing && shell_button ( made, "Use on selected", "turned_use" ) )
		wanted = action_line ( "turned_use" ).entity ( "id", made.selected ).text ( "path", kept.path ).number ( "row", kept.row ).take ( );

	gui::space ( ui, "turned gap", 1.0f );

	int32_t box = ui.nodes.count ( );

	if ( gui::check ( ui, "processor", kept.processor ) )
		kept.processor = !kept.processor;

	gui::tip ( ui, box, "Draw on the processor's reference renderer, the same bits on every machine, instead of the graphics card" );
	gui::label ( ui, "On the processor", gui::tone::TEXT_DIM );
	gui::end ( ui );

}

void workshop::views_turned_sheet ( shell& made ) {

	gui::context& ui = made.ui;
	turning_state& kept = made.turning;
	const char* names [ 3 ] = { "Color", "Normals", "Depth" };

	gui::row ( ui, "turned pictures", 2.0f );

	for ( int32_t i = 0; i < 3; i++ )
		if ( gui::tab ( ui, names [ i ], names [ i ], kept.shown == i, false ) )
			kept.shown = i;

	gui::end ( ui );

	for ( int32_t r = 0; r < kept.sheet.made.count ( ); r++ ) {

		const content::turned_row& one = kept.sheet.made [ r ];
		stock::writer words;

		words.add ( one.clip.empty ( ) ? stock::text ( "At rest" ) : one.clip ).add ( " from " ).real ( one.yaw ).add ( " degrees, " ).number ( one.frames ).add ( one.frames == 1 ? " frame" : " frames" );

		if ( gui::selectable ( ui, words.get ( ), kept.row == r, r ) )
			kept.row = r;

	}

	float tall = static_cast < float > ( kept.sheet.rows * kept.sheet.cell ) * 2.0f;
	int32_t at = gui::viewport ( ui, "turned preview", views_turned_preview, &made );

	ui.nodes [ at ].grow = 0.0f;
	ui.nodes [ at ].want_height = stock::clamp ( tall, TURNED_VIEW_PREVIEW_LEAST, TURNED_VIEW_PREVIEW_MOST );

	stock::writer facts;

	facts.number ( kept.sheet.columns ).add ( " by " ).number ( kept.sheet.rows ).add ( " cells of " ).number ( kept.sheet.cell ).add ( " pixels, " ).real ( kept.sheet.pixels ).add ( " pixels a meter, pivot " ).real ( kept.sheet.pivot [ 0 ] ).add ( ", " ).real ( kept.sheet.pivot [ 1 ] ).add ( ", depth from " ).real ( kept.sheet.near ).add ( " to " ).real ( kept.sheet.far ).add ( " m" );

	int32_t said = gui::label ( ui, facts.get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ said ].wraps = true;

}

void workshop::views_turned_preview ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const turning_state& kept = made.turning;
	const char* endings [ 3 ] = { TURNED_COLOR, TURNED_NORMALS, TURNED_DEPTH };
	const float* back = gui::style_color ( made.look, gui::tone::BACKGROUND );
	const float* mark = gui::style_color ( made.look, gui::tone::MARK );
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float whole [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	float wide = static_cast < float > ( kept.sheet.columns * kept.sheet.cell );
	float high = static_cast < float > ( kept.sheet.rows * kept.sheet.cell );

	graphics::canvas_rectangle ( paint, x, y, width, height, back );

	if ( !( wide > 0.0f ) || !( high > 0.0f ) )
		return;

	float fit = stock::min ( width / wide, height / high );
	float zoom = fit >= 1.0f ? stock::floor ( fit ) : fit;
	float size [ 2 ] = { wide * zoom, high * zoom };
	float left = stock::round ( x + ( width - size [ 0 ] ) * 0.5f );
	float top = stock::round ( y + ( height - size [ 1 ] ) * 0.5f );
	float center [ 2 ] = { left + size [ 0 ] * 0.5f, top + size [ 1 ] * 0.5f };
	stock::text path = content::turned_output ( kept.path, endings [ stock::clamp ( kept.shown, 0, 2 ) ] );

	graphics::canvas_game_picture ( paint, path, center, size, 0.0f, whole, white, false, false, true );

	if ( kept.row >= 0 && kept.row < kept.sheet.rows ) {

		float cell = static_cast < float > ( kept.sheet.cell ) * zoom;

		graphics::canvas_frame ( paint, left, top + cell * static_cast < float > ( kept.row ), size [ 0 ], cell, 0.0f, 1.0f, mark );

	}

}