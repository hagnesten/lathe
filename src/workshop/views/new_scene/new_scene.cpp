#include "workshop/views/new_scene/new_scene.h"
#include "workshop/templating/templating.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/menu/menu.h"
#include "gui/widgets/icon/icon.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

stock::text workshop::views_new_scene_name ( const shell& made ) {

	stock::text folder = made.at && made.at->game ? made.at->game->folder : stock::text ( );

	for ( int32_t i = 1; i < 1000; i++ ) {

		stock::writer name;

		name.add ( NEW_SCENE_NAME );

		if ( i > 1 )
			name.letter ( ' ' ).number ( i );

		stock::text named ( name.get ( ) );

		if ( !os::file_exists ( templating_scene_path ( folder, named ) ) )
			return named;

	}

	return stock::text ( NEW_SCENE_NAME );

}

void workshop::views_new_scene ( shell& made ) {

	if ( !made.scene_asked ) {

		made.scene_shown = false;

		return;

	}

	gui::context& ui = made.ui;
	bool opening = !made.scene_shown;
	stock::list < scene_template > all;

	made.scene_shown = true;
	templating_list ( made.at && made.at->game ? made.at->game->folder : stock::text ( ), all );

	if ( opening ) {

		made.scene_template = made.scene_3d ? 2 : 1;
		made.scene_name = views_new_scene_name ( made );

	}

	made.scene_template = stock::clamp ( made.scene_template, 0, all.count ( ) - 1 );

	int32_t shade = gui::overlay ( ui, "new scene shade", 0.0f, 0.0f, ui.width, ui.height, gui::tone::NONE );

	gui::blocking ( ui, shade );

	int32_t box = gui::overlay ( ui, "new scene", stock::max ( 0.0f, stock::round ( ( ui.width - NEW_SCENE_WIDTH ) * 0.5f ) ), stock::round ( ui.height * NEW_SCENE_TOP ), NEW_SCENE_WIDTH, 0.0f, gui::tone::PANEL );

	ui.nodes [ box ].padding = made.look.space_large;
	ui.nodes [ box ].gap = made.look.space;
	ui.nodes [ box ].outlined = true;
	gui::blocking ( ui, box );
	gui::label ( ui, "New scene", gui::tone::TEXT );
	gui::label ( ui, "Pick what it starts with and give it a name", gui::tone::TEXT_DIM );

	int32_t list = gui::panel ( ui, "templates", gui::tone::BACKGROUND, made.look.space_small, made.look.space_small );

	ui.nodes [ list ].radius = made.look.radius;

	for ( int32_t i = 0; i < all.count ( ); i++ ) {

		int32_t at = ui.nodes.count ( );

		if ( gui::menu_item ( ui, all [ i ].name.get ( ), all [ i ].name.get ( ), all [ i ].about.get ( ), true, i ) )
			made.scene_template = i;

		ui.nodes [ at ].selected = i == made.scene_template;
		gui::with_icon ( ui, at, i == made.scene_template ? gui::glyph::CHECK : gui::glyph::BLANK, gui::tone::ACCENT );

	}

	gui::end ( ui );

	int32_t named = gui::row ( ui, "name", made.look.space );

	gui::align ( ui, named, gui::node_align::CENTER );
	gui::label ( ui, "Name", gui::tone::TEXT_DIM );

	int32_t field = ui.nodes.count ( );
	stock::text typed;

	if ( gui::field_kept ( gui::text_field ( ui, "scene name", made.scene_name.get ( ), typed ) ) )
		made.scene_name = typed;

	gui::grow ( ui, field, 1.0f );
	gui::field_hint ( ui, field, NEW_SCENE_NAME );

	if ( opening ) {

		ui.focus = ui.nodes [ field ].id;
		ui.editing = made.scene_name;
		ui.caret = ui.editing.size ( );
		ui.anchor = 0;

	}

	gui::end ( ui );
	gui::row ( ui, "answers", made.look.space );
	gui::space ( ui, "gap", 1.0f );

	bool create = gui::button ( ui, "Create scene" );
	bool cancel = gui::button ( ui, "Cancel" );

	gui::end ( ui );
	gui::end ( ui );

	stock::text name = ui.focus == ui.nodes [ field ].id ? ui.editing : made.scene_name;

	if ( cancel || ui.keys.escape ) {

		made.scene_asked = false;
		made.scene_shown = false;
		ui.focus = 0;

		return;

	}

	if ( !create && !ui.keys.enter )
		return;

	made.scene_asked = false;
	made.scene_shown = false;
	ui.focus = 0;
	shell_act ( made, stock::text ( stock::writer ( ).add ( "scene_new path=" ).add ( actions_quoted ( name ) ).add ( " template=" ).add ( actions_quoted ( all [ made.scene_template ].name ) ).get ( ) ).get ( ) );

}