#include "workshop/revealing/revealing.h"
#include "graphics/meshes/meshes.h"
#include "graphics/reveals/reveals.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::revealing_row workshop::revealing_rows [ REVEALING_ROWS ] = {
	{ "lit", "Lit", MESH_OUTPUT_LIT },
	{ "light", "Light alone", graphics::REVEAL_GRAY },
	{ "color", "Color", graphics::REVEAL_COLOR },
	{ "glow", "Glow", graphics::REVEAL_GLOW },
	{ "metal", "Metal", graphics::REVEAL_METAL },
	{ "rough", "Roughness", graphics::REVEAL_ROUGH },
	{ "shade", "Shade picture", graphics::REVEAL_SHADE },
	{ "normals", "Normals", graphics::REVEAL_NORMALS },
	{ "facets", "Facets", graphics::REVEAL_FACETS },
	{ "rings", "Shadow rings", graphics::REVEAL_RINGS },
	{ "lamps", "Lamps", graphics::REVEAL_LAMPS },
	{ "levels", "Detail levels", graphics::REVEAL_LEVELS },
	{ "edges", "Triangle edges", graphics::REVEAL_EDGES },
	{ "layers", "Overdraw", graphics::REVEAL_LAYERS },
	{ "baked", "Baked light", graphics::REVEAL_BAKED },
	{ "texels", "Baked texels", graphics::REVEAL_TEXELS },
	{ "hidden", "Hidden things", graphics::REVEAL_HIDDEN }
};

void workshop::revealing_register ( action_registry& registry ) {

	stock::writer names;

	for ( const revealing_row& one : revealing_rows )
		names.add ( names.empty ( ) ? "" : " " ).add ( one.name );

	const action_row rows [ ] = {
		{
			.name = "scene_show",
			.title = "Show in the Scene view",
			.shape = gui::glyph::EYE,
			.description = "Draws the 3D Scene view as it is lit, or one part of how it is drawn: the light alone, a value of the materials, the facets of the meshes, which shadow ring or how many lamps reach each pixel, the detail level of each model, the edges of the triangles, how many times each pixel is drawn, the baked light by itself, how fine it is, or the boxes of what is left out.",
			.keywords = "debug draw mode view normals roughness albedo light complexity cascades lod wireframe overdraw bake lightmap texel density occlusion culling",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = revealing_pick,
			.arguments = { { .name = "part", .kind = argument_kind::CHOICE, .tip = "lit shows the finished picture", .required = true, .choices = names.get ( ) } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::revealing_pick ( action_context& at, const action_values& given, action_result& out ) {

	for ( int32_t i = 0; i < REVEALING_ROWS; i++ )
		if ( stock::equal ( given.get ( "part" ), revealing_rows [ i ].name ) )
			*at.scene_part = i;

	out.message = stock::writer ( ).add ( "the Scene view shows: " ).add ( revealing_rows [ *at.scene_part ].title ).take ( );

	return true;

}

void workshop::revealing_view ( int32_t picked, graphics::scene_view& view ) {

	view.outlined = revealing_rows [ picked ].output == graphics::REVEAL_HIDDEN;
	view.light.output = view.outlined ? MESH_OUTPUT_LIT : revealing_rows [ picked ].output;

	if ( view.light.output > graphics::REVEAL_GRAY )
		view.light.sky = false;

	for ( int32_t i = 0; view.light.output == graphics::REVEAL_LAYERS && i < 3; i++ )
		view.clear [ i ] = 0.0f;

}

void workshop::revealing_choice ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > titles;
	int32_t picked = -1;
	int32_t at = ui.nodes.count ( );

	for ( const revealing_row& one : revealing_rows )
		titles.push ( stock::text ( one.title ) );

	if ( gui::choice ( ui, "scene part", revealing_rows [ made.scene_part ].title, titles, picked ) && picked >= 0 )
		shell_act ( made, action_line ( "scene_show" ).text ( "part", revealing_rows [ picked ].name ) );

	gui::tip ( ui, at, shell_tip ( made, "scene_show" ).get ( ) );
	ui.nodes [ at ].want_height = made.look.control_height - 2.0f;

}

stock::text workshop::revealing_step_words ( int32_t output, int32_t step ) {

	stock::writer words;

	if ( step == REVEAL_STEPS )
		return stock::text ( "Picture" );

	if ( output == graphics::REVEAL_TEXELS ) {

		if ( step == 0 )
			return stock::text ( "None" );

		if ( step == 1 )
			return stock::text ( "0-2" );

		words.number ( 1 << ( step - 1 ) );

		return ( step == REVEAL_STEPS - 1 ? words.letter ( '+' ) : words.letter ( '-' ).number ( 1 << step ) ).take ( );

	}

	if ( output == graphics::REVEAL_RINGS )
		words.add ( step == 0 ? "None" : "Ring " );
	else if ( output == graphics::REVEAL_LEVELS )
		words.add ( step == 0 ? "Whole" : "" );
	else if ( step == 0 )
		words.letter ( '0' );

	if ( step == 0 )
		return words.take ( );

	if ( output == graphics::REVEAL_RINGS )
		return words.number ( step ).add ( ", " ).number ( step + REVEAL_STEPS - 1 ).take ( );

	if ( output == graphics::REVEAL_LAYERS )
		return words.number ( 1 << ( step - 1 ) ).add ( step == REVEAL_STEPS - 1 ? "+" : "" ).take ( );

	if ( output != graphics::REVEAL_LAMPS )
		return words.number ( step ).take ( );

	words.number ( 1 << ( step - 1 ) );

	if ( step == REVEAL_STEPS - 1 )
		words.letter ( '+' );
	else if ( step > 1 )
		words.letter ( '-' ).number ( ( 1 << step ) - 1 );

	return words.take ( );

}

bool workshop::revealing_keyed ( const shell& made ) {

	int32_t output = revealing_rows [ made.scene_part ].output;

	return output >= graphics::REVEAL_RINGS && output != graphics::REVEAL_EDGES && output != graphics::REVEAL_BAKED && output != graphics::REVEAL_HIDDEN;

}

void workshop::revealing_key ( shell& made, float x, float y ) {

	gui::context& ui = made.ui;
	int32_t output = revealing_rows [ made.scene_part ].output;

	if ( !revealing_keyed ( made ) )
		return;

	int32_t bar = gui::overlay ( ui, "part key", x, y, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ bar ].axis = gui::node_axis::ROW;
	ui.nodes [ bar ].padding = made.look.space;
	ui.nodes [ bar ].gap = made.look.space * 2.0f;
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::blocking ( ui, bar );

	for ( int32_t i = 0; i < REVEAL_STEPS + ( output == graphics::REVEAL_LEVELS ? 1 : 0 ); i++ ) {

		float color [ 4 ];

		graphics::reveals_step_color ( output, i, color );
		gui::align ( ui, gui::row ( ui, "step", made.look.space, 0.0f, i ), gui::node_align::CENTER );
		gui::swatch ( ui, "color", color, REVEALING_SWATCH );
		gui::label ( ui, revealing_step_words ( output, i ).get ( ), gui::tone::TEXT );
		gui::end ( ui );

	}

	gui::end ( ui );

}