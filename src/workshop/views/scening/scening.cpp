#include "workshop/views/scening/scening.h"
#include "workshop/scening/scening.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/fold/fold.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/menu/menu.h"
#include "gui/layout/layout.h"
#include "world/beside/beside.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_scening_open ( const document& doc, const world::world& in, stock::list < uint32_t >& scenes ) {

	world::own_beside played;

	scenes.push ( doc.scene );

	for ( const scene_beside& one : doc.beside )
		scenes.push ( one.scene );

	if ( &in == doc.in || !world::cells_resource ( in, in.types.beside, played ) )
		return;

	for ( uint64_t name : played.names )
		if ( name != 0 )
			scenes.push ( world::beside_number ( name ) );

}

stock::text workshop::views_scening_title ( const document& doc, const world::world& in, uint32_t scene, bool& coming ) {

	coming = false;

	if ( journal_holds ( doc, scene ) )
		return scening_name ( doc, scene );

	for ( const world::pattern_file& one : in.scene_files ) {

		uint64_t name = stock::hash_of ( one.name );

		if ( world::beside_number ( name ) != scene )
			continue;

		coming = world::beside_look ( in, name ) == world::beside_state::COMING;

		return stock::path_name ( one.name );

	}

	return stock::text ( );

}

void workshop::views_scening_groups ( shell& made, const world::world& in, const stock::list < uint32_t >& scenes, const stock::list < world::entity >& shown, bool tree ) {

	for ( int32_t i = 0; i < scenes.count ( ); i++ ) {

		uint32_t scene = scenes [ i ];
		int32_t count = 0;

		for ( world::entity one : shown )
			if ( world::scene_of ( in, one ) == scene )
				count++;

		if ( !views_scening_header ( made, scene, tree ? world::scenes_count ( in, scene ) : count, i ) )
			continue;

		for ( world::entity one : shown )
			if ( world::scene_of ( in, one ) == scene )
				views_hierarchy_row ( made, one, 0, tree );

		if ( count == 0 )
			gui::label ( made.ui, tree ? "Empty scene" : "Nothing matches", gui::tone::TEXT_DIM, i );

	}

}

bool workshop::views_scening_header ( shell& made, uint32_t scene, int32_t entities, int32_t index ) {

	gui::context& ui = made.ui;
	const document& doc = *made.doc;
	int32_t folded = made.hierarchy.scenes_folded.find ( scene );
	int32_t bar = ui.nodes.count ( );
	const char* told = "";
	const char* tip = "Right-click to make this scene active";
	bool authored = journal_holds ( doc, scene );
	bool coming = false;
	stock::text title = views_scening_title ( doc, *shell_world ( made ), scene, coming );

	if ( coming )
		told = "Coming";
	else if ( scene == journal_into ( doc ) )
		told = "Active";

	if ( made.play.playing )
		tip = authored ? "Open in the editor" : "Opened by the game";
	else if ( scene == journal_into ( doc ) )
		tip = "New entities go into this scene. Right-click for more";

	stock::writer total;

	if ( authored && journal_touched ( doc, scene ) )
		total.add ( "Unsaved" );
	else
		total.number ( entities );

	bool pressed = gui::fold ( ui, "scene group", title.get ( ), told, total.get ( ), folded < 0, index );

	gui::tip ( ui, bar, tip );

	if ( pressed && folded >= 0 )
		made.hierarchy.scenes_folded.remove ( folded );
	else if ( pressed )
		made.hierarchy.scenes_folded.push ( scene );

	if ( ui.nodes [ bar ].hovered && ui.pointer.right && !ui.was_right && !made.play.playing && !gui::nodes_over_block ( ui ) ) {

		made.hierarchy.scenes = scene_menu ( );
		made.hierarchy.scenes.open = true;
		made.hierarchy.scenes.x = ui.pointer.x;
		made.hierarchy.scenes.y = ui.pointer.y;
		made.hierarchy.scenes.scene = scene;

	}

	return folded < 0;

}

void workshop::views_scening_menu ( shell& made ) {

	gui::context& ui = made.ui;
	scene_menu& menu = made.hierarchy.scenes;

	if ( !menu.open )
		return;

	bool pressed = ( ui.pointer.down && !ui.was_down ) || ( ui.pointer.right && !ui.was_right );

	if ( !made.doc || made.play.playing || ui.keys.escape || !journal_holds ( *made.doc, menu.scene ) || ( menu.shown && pressed && !gui::nodes_over_block ( ui ) ) ) {

		menu = scene_menu ( );

		return;

	}

	const document& doc = *made.doc;
	const char* words [ SCENING_ROWS ] = { "Make active", "Close scene" };
	bool ready [ SCENING_ROWS ] = { menu.scene != journal_into ( doc ), menu.scene != doc.scene };
	float height = static_cast < float > ( SCENING_ROWS ) * made.look.control_height + made.look.space_small * 2.0f;
	gui::block room = gui::nodes_area ( ui, menu.x, menu.y );
	float x = stock::max ( room.x + made.look.space_small, stock::min ( menu.x, room.x + room.width - SCENING_WIDTH - made.look.space ) );
	float y = stock::max ( room.y + made.look.space_small, stock::min ( menu.y, room.y + room.height - height - made.look.space_small ) );
	int32_t picked = -1;
	int32_t box = gui::overlay ( ui, "scene menu", x, y, 0.0f, 0.0f, gui::tone::RAISED );

	menu.shown = true;
	ui.nodes [ box ].padding = made.look.space_small;
	gui::blocking ( ui, box );
	gui::size ( ui, gui::column ( ui, "least" ), SCENING_WIDTH, 0.0f );
	gui::end ( ui );

	for ( int32_t i = 0; i < SCENING_ROWS; i++ )
		if ( gui::menu_item ( ui, words [ i ], words [ i ], "", ready [ i ], i ) )
			picked = i;

	gui::end ( ui );

	if ( picked < 0 )
		return;

	stock::text path = doc.name;

	for ( const scene_beside& one : doc.beside )
		if ( one.scene == menu.scene )
			path = one.path;

	menu = scene_menu ( );
	shell_act ( made, action_line ( picked == 0 ? "scene_active" : "scene_beside_close" ).text ( "path", path ) );

}