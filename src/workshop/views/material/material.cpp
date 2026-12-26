#include "workshop/views/material/material.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/browsing/browsing.h"
#include "workshop/naming/naming.h"
#include "workshop/blanks/blanks.h"
#include "workshop/views/picker/picker.h"
#include "workshop/views/space/space.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/viewport/viewport.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::material_group workshop::material_groups [ MATERIAL_VIEW_GROUPS ] = {
	{ "Color", { "color", "picture" }, 2 },
	{ "Surface", { "metal", "rough", "finish", "bumps", "bump_scale" }, 5 },
	{ "Glow and shade", { "glow", "glow_strength", "glow_picture", "shade", "shade_strength" }, 5 },
	{ "Placing", { "tiling", "offset", "edges", "packing" }, 4 },
	{ "Blending", { "blend", "sides", "cutout" }, 3 },
	{ "Clear coat", { "coat", "coat_rough" }, 2 },
	{ "Cloth", { "cloth", "cloth_rough" }, 2 },
	{ "Light inside", { "through", "soft", "soft_depth", "soft_spread" }, 4 },
	{ "Own answer to light", { "shading" }, 1 },
	{ "Own motion", { "moving", "moving_reach" }, 2 },
	{ "Stretched highlights", { "stretch", "stretch_turn" }, 2 },
	{ "Hair", { "hair", "hair_lift" }, 2 },
	{ "Eye", { "iris", "iris_deep" }, 2 },
	{ "Glass", { "glass", "bend", "thick" }, 3 },
	{ "Wind", { "sway", "flutter" }, 2 },
	{ "Layers", { "layer1", "layer2", "layer3", "layers", "layer_edge" }, 5 },
	{ "Painted on items", { "cover", "worn", "worn_edge", "vary_size", "vary_turn", "vary_place" }, 6 },
	{ "In 2D", { "flat_picture" }, 1 }
};

void workshop::views_material ( shell& made ) {

	gui::context& ui = made.ui;
	surfacing_sheet& sheet = made.surfacing;
	int32_t box = gui::panel ( ui, "material", gui::tone::PANEL, made.look.space, made.look.space );
	stock::text wanted;
	bool open = made.at && made.at->game && !made.at->game->folder.empty ( );

	gui::grow ( ui, box, 1.0f );
	surfacing_look ( sheet, open ? made.at->game : nullptr );

	if ( open )
		views_material_bar ( made );

	if ( !open || sheet.path.empty ( ) || !sheet.problem.empty ( ) ) {

		views_material_missing ( made, wanted );
		gui::end ( ui );

	} else {

		int32_t at = gui::viewport ( ui, "material preview", views_material_draw, &made );
		const gui::node* before = gui::nodes_before ( ui, ui.nodes [ at ].id );
		const gui::node* whole = gui::nodes_before ( ui, ui.nodes [ box ].id );

		ui.nodes [ at ].grow = 0.0f;
		ui.nodes [ at ].want_height = whole ? stock::clamp ( stock::floor ( whole->height * 0.4f ), MATERIAL_VIEW_PREVIEW_LEAST, MATERIAL_VIEW_PREVIEW ) : MATERIAL_VIEW_PREVIEW;

		if ( before )
			views_material_drag ( made, *before );

		views_material_shapes ( made, wanted );
		gui::grow ( ui, gui::scroller ( ui, "material rows", made.look.space_small ), 1.0f );
		views_material_from ( made, wanted );

		for ( const material_group& group : material_groups )
			views_material_group ( made, group, wanted );

		views_material_code ( made, wanted );
		views_material_title ( made, "New material" );
		views_material_blanks ( made, wanted );

		gui::end ( ui );
		gui::end ( ui );

	}

	if ( wanted.empty ( ) )
		return;

	shell_act ( made, wanted.get ( ) );
	sheet.shown = stock::text ( );

}

void workshop::views_material_missing ( shell& made, stock::text& wanted ) {

	const surfacing_sheet& sheet = made.surfacing;
	bool open = made.at && made.at->game && !made.at->game->folder.empty ( );
	int32_t said = gui::label ( made.ui, !open ? "Open a project to make materials for its meshes, models and 2D pictures" : sheet.path.empty ( ) ? "A material says how a mesh, a model or a 2D picture looks: its color, pictures, metal, rough and glow." : sheet.problem.get ( ), open && !sheet.path.empty ( ) ? gui::tone::DANGER : gui::tone::TEXT_DIM );

	made.ui.nodes [ said ].wraps = true;

	if ( !open )
		return;

	gui::row ( made.ui, "material create" );

	if ( shell_button ( made, "New material", "material_new" ) )
		wanted = stock::writer ( ).add ( "material_new path=" ).add ( actions_quoted ( views_material_free ( made ) ) ).take ( );

	gui::end ( made.ui );
	views_material_blanks ( made, wanted );

}

void workshop::views_material_blanks ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > titles;
	int32_t picked = -1;

	for ( const material_blank& one : material_blanks )
		titles.push ( stock::text ( one.title ) );

	views_material_named ( made, "material starter", "Starter", "Makes a new material with a finished look to change", gui::tone::TEXT_DIM );

	int32_t at = ui.nodes.count ( );

	if ( gui::choice ( ui, "starter", "Pick a look", titles, picked ) && picked >= 0 )
		wanted = stock::writer ( ).add ( "material_new path=" ).add ( actions_quoted ( views_material_free_at ( made, stock::writer ( ).add ( "materials/" ).add ( material_blanks [ picked ].name ).take ( ) ) ) ).add ( " starter=" ).add ( material_blanks [ picked ].name ).take ( );

	gui::grow ( ui, at, 1.0f );
	gui::end ( ui );

}

void workshop::views_material_bar ( shell& made ) {

	gui::context& ui = made.ui;
	stock::text typed;

	views_material_named ( made, "material path", "Material", "The .material file shown here", gui::tone::TEXT_DIM );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "path", made.surfacing.path.get ( ), typed ) ) )
		made.surfacing.path = typed;

	gui::field_hint ( ui, field, "A .material file" );
	gui::grow ( ui, field, 1.0f );
	views_material_browse ( made, "path" );
	gui::end ( ui );

}

void workshop::views_material_shapes ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	surfacing_sheet& sheet = made.surfacing;
	const graphics::solid shapes [ MATERIAL_VIEW_SHAPES ] = { graphics::solid::SPHERE, graphics::solid::CUBE, graphics::solid::CYLINDER, graphics::solid::TORUS };
	const gui::glyph marks [ MATERIAL_VIEW_SHAPES ] = { gui::glyph::SPHERE, gui::glyph::BOX, gui::glyph::CYLINDER, gui::glyph::TORUS };
	const char* names [ MATERIAL_VIEW_SHAPES ] = { "Ball", "Cube", "Cylinder", "Ring" };
	int32_t row = gui::row ( ui, "material shapes", made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	for ( int32_t i = 0; i < MATERIAL_VIEW_SHAPES; i++ ) {

		int32_t at = ui.nodes.count ( );

		if ( views_space_tool_button ( made, names [ i ], "", marks [ i ], sheet.shape == shapes [ i ] ) )
			sheet.shape = shapes [ i ];

		gui::tip ( ui, at, names [ i ] );

	}

	gui::space ( ui, "material gap", 1.0f );

	if ( made.selected && !made.play.playing && shell_button ( made, "Use on selected", "material_use" ) )
		wanted = stock::writer ( ).add ( "material_use id=@" ).natural ( made.selected ).add ( " path=" ).add ( actions_quoted ( sheet.path ) ).take ( );

	if ( shell_button ( made, "New from this", "material_new" ) )
		wanted = stock::writer ( ).add ( "material_new path=" ).add ( actions_quoted ( views_material_free ( made ) ) ).add ( " from=" ).add ( actions_quoted ( sheet.path ) ).take ( );

	gui::end ( ui );

}

void workshop::views_material_group ( shell& made, const material_group& group, stock::text& wanted ) {

	views_material_title ( made, group.title );

	for ( int32_t i = 0; i < group.count; i++ )
		views_material_row ( made, models::material_field_find ( group.fields [ i ] ), wanted );

}

void workshop::views_material_title ( shell& made, const char* title ) {

	gui::context& ui = made.ui;
	int32_t header = gui::row ( ui, title );

	ui.nodes [ header ].fill = gui::tone::RAISED;
	ui.nodes [ header ].inset = made.look.space;
	gui::size ( ui, header, 0.0f, MATERIAL_VIEW_HEADER );
	gui::align ( ui, header, gui::node_align::CENTER );
	gui::label ( ui, title );
	gui::end ( ui );

}

void workshop::views_material_from ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	surfacing_sheet& sheet = made.surfacing;
	stock::text typed;
	stock::text line = stock::writer ( ).add ( "material_from path=" ).add ( actions_quoted ( sheet.path ) ).take ( );

	views_material_named ( made, "material from", "Made from", "The material that gives every part this one does not set", sheet.own.from.empty ( ) ? gui::tone::TEXT_DIM : gui::tone::TEXT );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "from", sheet.own.from.get ( ), typed ) ) && !( typed == sheet.own.from ) )
		wanted = stock::writer ( ).add ( line ).add ( " from=" ).add ( actions_quoted ( typed ) ).take ( );

	gui::field_hint ( ui, field, "None" );
	gui::grow ( ui, field, 1.0f );
	views_material_browse ( made, "from" );

	views_material_undo ( made, !sheet.own.from.empty ( ), "material_from", line, wanted );

	gui::end ( ui );

}

void workshop::views_material_row ( shell& made, int32_t field, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const models::material_field& known = models::material_fields [ field ];
	bool own = ( made.surfacing.own.set & 1ull << field ) != 0;

	views_material_named ( made, known.name, naming_label ( known.name ).get ( ), known.tip, own ? gui::tone::TEXT : gui::tone::TEXT_DIM );

	bool path = models::material_names_file ( known.kind );

	if ( path )
		views_material_picture ( made, views_material_line ( made, "material_set", field ), models::material_path ( made.surfacing.laid, known ), known.name, wanted );
	else if ( known.kind == models::material_kind::CHOICE )
		views_material_choice ( made, field, wanted );
	else
		views_material_numbers ( made, field, wanted );

	views_material_undo ( made, own, "material_clear", views_material_line ( made, "material_clear", field ), wanted );

	gui::end ( ui );

	if ( path || known.kind == models::material_kind::CHOICE )
		return;

	float* values = reinterpret_cast < float* > ( reinterpret_cast < uint8_t* > ( &made.surfacing.laid ) + known.offset );
	stock::text line = views_material_line ( made, "material_set", field );
	stock::text part ( known.name );

	if ( known.kind == models::material_kind::COLOR )
		views_material_color ( made, line, part, values, known.count, wanted );

	views_material_shared ( made, line, part, values, known.count, wanted );

}

void workshop::views_material_numbers ( shell& made, int32_t field, stock::text& wanted ) {

	const models::material_field& known = models::material_fields [ field ];
	float* values = reinterpret_cast < float* > ( reinterpret_cast < uint8_t* > ( &made.surfacing.laid ) + known.offset );

	views_material_value ( made, views_material_line ( made, "material_set", field ), stock::text ( known.name ), values, known.count, known.kind == models::material_kind::COLOR, known.least, known.most, wanted );

}

void workshop::views_material_value ( shell& made, const stock::text& line, const stock::text& part, float* values, int32_t count, bool color, float least, float most, stock::text& wanted ) {

	gui::context& ui = made.ui;

	if ( color ) {

		int32_t swatch = gui::swatch ( ui, "swatch", values, CHECK_SIZE + 4.0f );

		if ( ui.pointer.down && !ui.was_down && ui.nodes [ swatch ].hovered ) {

			bool same = made.picking.open && made.picking.key == line;

			made.picking = color_picking ( );
			made.picking.open = !same;
			made.picking.key = line;

		}

	}

	for ( int32_t i = 0; i < count; i++ ) {

		double out = 0.0;
		int32_t at = ui.nodes.count ( );
		int32_t done = gui::number ( ui, "value", stock::writer ( ).real ( values [ i ] ).take ( ).get ( ), static_cast < double > ( values [ i ] ), MATERIAL_VIEW_STEP, out, i );

		gui::grow ( ui, at, 1.0f );
		ui.nodes [ at ].want_width = 1.0f;

		if ( ui.nodes [ at ].hovered && !ui.nodes [ at ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( done != NUMBER_DRAGGING && done != NUMBER_DONE )
			continue;

		values [ i ] = stock::clamp ( static_cast < float > ( stock::round ( out * 1000.0 ) / 1000.0 ), least, most );

		if ( done == NUMBER_DONE )
			wanted = views_material_numbered ( made, line, part, values, count );

	}

	views_material_link ( made, part );

}

stock::text workshop::views_material_numbered ( const shell& made, const stock::text& line, const stock::text& part, const float* values, int32_t count ) {

	const models::material_link* link = models::material_link_find ( made.surfacing.laid, part );
	stock::writer out;

	out.add ( line ).add ( " value=\"" );

	for ( int32_t i = 0; i < count; i++ )
		out.add ( i > 0 ? " " : "" ).real ( values [ i ] );

	if ( link )
		out.add ( " shared " ).add ( link->value );

	return out.letter ( '"' ).take ( );

}

void workshop::views_material_link ( shell& made, const stock::text& part ) {

	surfacing_sheet& sheet = made.surfacing;
	bool linked = models::material_link_find ( sheet.laid, part ) != nullptr;
	int32_t at = made.ui.nodes.count ( );

	if ( shell_icon_tool ( made, "Shared value", "", gui::glyph::LINK, linked ? gui::tone::ACCENT : gui::tone::NONE ) )
		sheet.linking = sheet.linking == part ? stock::text ( ) : part;

	gui::size ( made.ui, at, made.look.control_height, made.look.control_height );
	gui::tip ( made.ui, at, "Follow a shared value of the scene" );

}

void workshop::views_material_shared ( shell& made, const stock::text& line, const stock::text& part, const float* values, int32_t count, stock::text& wanted ) {

	gui::context& ui = made.ui;
	surfacing_sheet& sheet = made.surfacing;
	const models::material_link* link = models::material_link_find ( sheet.laid, part );
	stock::text shown = link ? link->value : stock::text ( );
	stock::text typed;

	if ( !link && !( sheet.linking == part ) )
		return;

	views_material_named ( made, stock::writer ( ).add ( part ).add ( " shared" ).take ( ).get ( ), "Shared value", "The name of a Shared Value in the scene; the numbers above are used when there is none", gui::tone::TEXT_DIM );

	int32_t at = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "shared name", shown.get ( ), typed ) ) && !( typed == shown ) ) {

		models::material_link_put ( sheet.laid, part, typed );
		wanted = views_material_numbered ( made, line, part, values, count );
		sheet.linking = stock::text ( );

	}

	gui::field_hint ( ui, at, "None" );
	gui::grow ( ui, at, 1.0f );
	gui::size ( ui, gui::space ( ui, "no undo", 0.0f ), made.look.control_height, 0.0f );
	gui::end ( ui );

}

void workshop::views_material_color ( shell& made, const stock::text& line, const stock::text& part, float* values, int32_t count, stock::text& wanted ) {

	double rgba [ 4 ] = { values [ 0 ], values [ 1 ], values [ 2 ], count > 3 ? values [ 3 ] : 1.0 };

	if ( !made.picking.open || !( made.picking.key == line ) )
		return;

	int32_t done = views_picker ( made, rgba );

	if ( done == PICKER_NONE )
		return;

	for ( int32_t i = 0; i < count; i++ )
		values [ i ] = static_cast < float > ( stock::clamp ( rgba [ i ], 0.0, 1.0 ) );

	if ( done == PICKER_DONE )
		wanted = views_material_numbered ( made, line, part, values, count );

}

void workshop::views_material_picture ( shell& made, const stock::text& line, const stock::text& shown, const char* browse, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text typed;
	int32_t at = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "picture", shown.get ( ), typed ) ) && !( typed == shown ) )
		wanted = stock::writer ( ).add ( line ).add ( " value=" ).add ( actions_quoted ( typed ) ).take ( );

	gui::field_hint ( ui, at, "None" );
	gui::grow ( ui, at, 1.0f );
	views_material_browse ( made, browse );

}

void workshop::views_material_code ( shell& made, stock::text& wanted ) {

	surfacing_sheet& sheet = made.surfacing;
	stock::text line = stock::writer ( ).add ( "material_code path=" ).add ( actions_quoted ( sheet.path ) ).take ( );

	views_material_title ( made, "Code" );
	views_material_named ( made, "code", "Code", "A .shade file whose paint function changes the surface at each pixel, or a .wires graph", sheet.own.code.empty ( ) ? gui::tone::TEXT_DIM : gui::tone::TEXT );
	views_material_picture ( made, line, sheet.laid.code, "code", wanted );
	views_material_undo ( made, !sheet.own.code.empty ( ), "material_code", line, wanted );
	gui::end ( made.ui );

	if ( models::wires_is ( sheet.laid.code ) ) {

		gui::row ( made.ui, "material graph", made.look.space_small );
		gui::size ( made.ui, gui::space ( made.ui, "material graph name", 0.0f ), MATERIAL_VIEW_NAME, 0.0f );

		if ( shell_button ( made, "Open graph", "graph_open" ) )
			wanted = stock::writer ( ).add ( "graph_open path=" ).add ( actions_quoted ( sheet.laid.code ) ).take ( );

		gui::end ( made.ui );

	}

	if ( !sheet.paint.problem.empty ( ) )
		made.ui.nodes [ gui::label ( made.ui, sheet.paint.problem.get ( ), gui::tone::DANGER ) ].wraps = true;

	for ( const graphics::paint_knob& knob : sheet.paint.knobs )
		views_material_knob ( made, knob, wanted );

	for ( const graphics::paint_picture& picture : sheet.paint.pictures )
		if ( !picture.name.starts ( WEAVING_PICTURE ) )
			views_material_knob_picture ( made, picture, wanted );

}

void workshop::views_material_knob ( shell& made, const graphics::paint_knob& knob, stock::text& wanted ) {

	surfacing_sheet& sheet = made.surfacing;
	const models::material_knob* set = models::material_knob_find ( sheet.laid, knob.name );
	bool own = models::material_knob_find ( sheet.own, knob.name ) != nullptr;
	stock::text line = views_material_knob_line ( made, knob.name );
	models::material_knob shown;

	if ( set )
		shown = *set;
	else
		stock::bytes_copy ( shown.values, knob.usual, 16 );

	shown.name = knob.name;
	shown.count = knob.count;
	views_material_named ( made, knob.name.get ( ), naming_label ( knob.name.get ( ) ).get ( ), "A value the code reads", own ? gui::tone::TEXT : gui::tone::TEXT_DIM );
	views_material_value ( made, line, knob.name, shown.values, knob.count, knob.color, -MATERIAL_VIEW_KNOB_MOST, MATERIAL_VIEW_KNOB_MOST, wanted );
	views_material_undo ( made, own, "material_knob", line, wanted );
	gui::end ( made.ui );

	if ( knob.color )
		views_material_color ( made, line, knob.name, shown.values, knob.count, wanted );

	views_material_shared ( made, line, knob.name, shown.values, knob.count, wanted );

	if ( set )
		models::material_knob_put ( sheet.laid, shown );
	else
		for ( int32_t i = 0; i < 4; i++ )
			if ( shown.values [ i ] != knob.usual [ i ] )
				models::material_knob_put ( sheet.laid, shown );

}

void workshop::views_material_knob_picture ( shell& made, const graphics::paint_picture& picture, stock::text& wanted ) {

	const surfacing_sheet& sheet = made.surfacing;
	bool own = models::material_knob_find ( sheet.own, picture.name ) != nullptr;
	stock::text line = views_material_knob_line ( made, picture.name );

	views_material_named ( made, picture.name.get ( ), naming_label ( picture.name.get ( ) ).get ( ), picture.row_bytes > 0 ? "A live_buffer the code reads, live: and its name" : "A picture the code reads", own ? gui::tone::TEXT : gui::tone::TEXT_DIM );
	views_material_picture ( made, line, graphics::paints_picture ( sheet.laid, picture ), picture.name.get ( ), wanted );
	views_material_undo ( made, own, "material_knob", line, wanted );
	gui::end ( made.ui );

}

stock::text workshop::views_material_knob_line ( const shell& made, const stock::text& name ) {

	return stock::writer ( ).add ( "material_knob path=" ).add ( actions_quoted ( made.surfacing.path ) ).add ( " name=" ).add ( name ).take ( );

}
void workshop::views_material_choice ( shell& made, int32_t field, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const models::material_field& known = models::material_fields [ field ];
	int32_t now = *reinterpret_cast < const int32_t* > ( reinterpret_cast < const uint8_t* > ( &made.surfacing.laid ) + known.offset );
	stock::list < stock::text > choices;
	int32_t picked = -1;

	for ( int32_t i = 0; i < MATERIAL_CHOICES && known.choices [ i ]; i++ )
		choices.push ( naming_label ( known.choices [ i ] ) );

	int32_t at = ui.nodes.count ( );

	if ( gui::choice ( ui, "choice", choices [ now ].get ( ), choices, picked ) && picked >= 0 && picked != now )
		wanted = stock::writer ( ).add ( views_material_line ( made, "material_set", field ) ).add ( " value=" ).add ( known.choices [ picked ] ).take ( );

	gui::grow ( ui, at, 1.0f );
	ui.nodes [ at ].want_width = 1.0f;

}

void workshop::views_material_named ( shell& made, const char* key, const char* words, const char* tip, gui::tone ink ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );

	int32_t name = gui::label ( ui, words, ink );

	ui.nodes [ name ].want_width = MATERIAL_VIEW_NAME;
	ui.nodes [ name ].cut_end = true;
	gui::tip ( ui, name, tip );

}

void workshop::views_material_undo ( shell& made, bool shown, const char* action, const stock::text& line, stock::text& wanted ) {

	if ( !shown )
		gui::size ( made.ui, gui::space ( made.ui, "no undo", 0.0f ), made.look.control_height, 0.0f );
	else if ( views_material_tool ( made, "Clear", action, gui::glyph::UNDO ) )
		wanted = line;

}

bool workshop::views_material_tool ( shell& made, const char* words, const char* action, gui::glyph shape ) {

	int32_t at = made.ui.nodes.count ( );
	bool clicked = shell_icon_tool ( made, words, action, shape, gui::tone::NONE );

	gui::size ( made.ui, at, made.look.control_height, made.look.control_height );

	return clicked;

}

bool workshop::views_material_browse ( shell& made, const char* field ) {

	int32_t at = made.ui.nodes.count ( );
	bool clicked = views_material_tool ( made, "Browse", "", gui::glyph::FOLDER );

	gui::tip ( made.ui, at, "Pick it with the system's file dialog" );

	if ( clicked )
		made.surfacing.browse = stock::text ( field );

	return clicked;

}

stock::text workshop::views_material_line ( const shell& made, const char* action, int32_t field ) {

	return stock::writer ( ).add ( action ).add ( " path=" ).add ( actions_quoted ( made.surfacing.path ) ).add ( " field=" ).add ( models::material_fields [ field ].name ).take ( );

}

stock::text workshop::views_material_free ( const shell& made ) {

	stock::text path = made.surfacing.path;
	stock::text stem = models::material_is ( path ) ? path.part ( 0, path.size ( ) - 9 ) : stock::text ( "materials/plain" );

	return views_material_free_at ( made, stem );

}

stock::text workshop::views_material_free_at ( const shell& made, const stock::text& stem ) {

	if ( !os::file_exists ( browsing_place ( *made.at->game, stock::writer ( ).add ( stem ).add ( MATERIAL_ENDING ).take ( ) ) ) )
		return stock::writer ( ).add ( stem ).add ( MATERIAL_ENDING ).take ( );

	for ( int32_t i = 2; ; i++ ) {

		stock::text tried = stock::writer ( ).add ( stem ).letter ( ' ' ).number ( i ).add ( MATERIAL_ENDING ).take ( );

		if ( !os::file_exists ( browsing_place ( *made.at->game, tried ) ) )
			return tried;

	}

}

void workshop::views_material_drag ( shell& made, const gui::node& box ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	surfacing_sheet& sheet = made.surfacing;
	bool inside = pointer.x >= box.x && pointer.y >= box.y && pointer.x < box.x + box.width && pointer.y < box.y + box.height;

	if ( pointer.down && !made.ui.was_down && inside )
		sheet.turning = true;

	if ( !pointer.down )
		sheet.turning = false;

	if ( sheet.turning )
		sheet.turn += ( pointer.x - sheet.grip ) * MATERIAL_VIEW_TURN;

	sheet.grip = pointer.x;

}

void workshop::views_material_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	surfacing_sheet& sheet = made.surfacing;
	graphics::scene_view& view = sheet.view;
	graphics::mesh_item item;
	graphics::mesh_item floor;
	const float bright = made.dark ? 1.0f : 2.2f;
	const stock::vector3 eye = { 0.0f, 0.9f, 3.0f };

	if ( width < 1.0f || height < 1.0f )
		return;

	graphics::canvas_material ( paint, stock::name ( sheet.path ), sheet.laid );
	graphics::canvas_scene_clear ( view );

	stock::matrix4 both = stock::perspective ( 0.5f, width / height, 0.1f, 50.0f ) * stock::look_at ( eye, { 0.0f, 0.5f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 turn = stock::translation ( { 0.0f, 0.5f, 0.0f } ) * stock::rotation_y ( sheet.turn );
	stock::matrix4 ground = stock::scaling ( { 8.0f, 1.0f, 8.0f } );

	stock::bytes_copy ( view.view_projection, &both, 64 );
	stock::bytes_copy ( view.eye, &eye, 12 );
	stock::bytes_copy ( item.model, &turn, 64 );
	stock::bytes_copy ( floor.model, &ground, 64 );
	item.shape = sheet.shape;
	item.metal = 1.0f;
	item.rough = 1.0f;
	item.material = stock::name ( sheet.path );
	floor.shape = graphics::solid::PLANE;
	floor.rough = 1.0f;

	const float top [ 3 ] = { 0.05f, 0.06f, 0.08f };
	const float middle [ 3 ] = { 0.32f, 0.33f, 0.35f };

	for ( int32_t i = 0; i < 3; i++ ) {

		floor.color [ i ] = 0.12f * bright;
		view.light.sky_top [ i ] = top [ i ] * bright;
		view.light.sky_horizon [ i ] = middle [ i ] * bright;
		view.light.sky_ground [ i ] = top [ i ] * bright;

	}

	view.light.time = static_cast < float > ( os::clock_now ( ) / 1000000 % MATERIAL_VIEW_LOOP ) * 0.001f;
	view.wind.toward [ 0 ] = 1.0f;
	view.wind.strength = 1.0f;
	view.wind.gusts = 0.5f;
	view.wind.turns = static_cast < double > ( view.light.time ) * 0.3;
	view.light.sky = true;
	view.light.sky_light = 1.0f;
	view.light.sun_shadows = true;
	view.light.rings = 1;
	view.light.shadow_reach = 8.0f;
	view.items.push ( floor );
	view.items.push ( item );
	graphics::canvas_scene ( paint, view, x, y, width, height );

}