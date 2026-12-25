#include "workshop/views/adding/adding.h"
#include "workshop/finding/finding.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/menu/menu.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/layout/layout.h"
#include "workshop/naming/naming.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

void workshop::views_adding ( shell& made ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );
	adding_view& adding = made.adding;

	if ( !adding.open )
		return;

	if ( !in || !made.selected || made.play.playing || ui.keys.escape || adding.seen != ui.frame ) {

		views_adding_close ( made );

		return;

	}

	stock::list < adding_hit > hits;

	views_adding_hits ( made, *in, adding.query.get ( ), hits );

	if ( ui.keys.down || ui.keys.up ) {

		adding.at += ui.keys.down ? 1 : -1;
		adding.steered = true;

	}

	adding.at = hits.empty ( ) ? 0 : stock::clamp ( adding.at, 0, hits.count ( ) - 1 );
	adding.best = hits.empty ( ) ? stock::text ( ) : hits [ adding.at ].type;

	float row = made.look.control_height;
	float edge = made.look.space_small;
	int32_t rows = stock::max ( 1, stock::min ( hits.count ( ), ADDING_ROWS ) );
	float height = static_cast < float > ( rows ) * row + edge * 2.0f;
	float width = stock::max ( adding.width, ADDING_LEAST_WIDTH );
	float below = adding.y + adding.height + edge;
	gui::block room = gui::nodes_area ( ui, adding.x, adding.y );

	if ( !adding.placed ) {

		adding.placed = true;
		adding.above = below + height > room.y + room.height - edge;

	}

	float x = stock::max ( room.x + edge, stock::min ( adding.x, room.x + room.width - width - edge ) );
	float y = adding.above ? stock::max ( room.y + edge, adding.y - edge - height ) : below;
	bool started = ui.pointer.down && !ui.was_down;
	bool inside = gui::input_hits ( ui.pointer, x, y, width, height ) || gui::input_hits ( ui.pointer, adding.x, adding.y, adding.width, adding.height );

	if ( started && !inside ) {

		views_adding_close ( made );

		return;

	}

	int32_t box = gui::overlay ( ui, "adding", x, y, width, height, gui::tone::RAISED );
	int32_t picked = -1;

	ui.nodes [ box ].padding = edge;
	gui::blocking ( ui, box );

	int32_t list = gui::scroller ( ui, "kinds" );

	ui.nodes [ list ].grow = 1.0f;

	for ( int32_t i = 0; i < hits.count ( ); i++ ) {

		int32_t at = ui.nodes.count ( );

		if ( gui::menu_item ( ui, hits [ i ].type.get ( ), hits [ i ].words.get ( ), views_adding_group ( hits [ i ].type ), true, i ) )
			picked = i;

		gui::with_icon ( ui, at, views_adding_glyph ( hits [ i ].type ) );

		if ( i == adding.at )
			ui.nodes [ at ].fill = gui::tone::ACCENT_SOFT;

	}

	if ( hits.empty ( ) )
		gui::label ( ui, "No component has that name", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::end ( ui );

	if ( picked < 0 )
		return;

	stock::text type = hits [ picked ].type;

	views_adding_close ( made );
	shell_act ( made, made.chosen.count ( ) > 1 ? action_line ( "selection_component_add" ).text ( "type", type ) : action_line ( "component_add" ).entity ( "id", made.selected ).text ( "type", type ) );

}

void workshop::views_adding_hits ( const shell& made, const world::world& in, const char* query, stock::list < adding_hit >& out ) {

	out.clear ( );

	for ( int32_t type = 0; type < in.types.types.count ( ); type++ ) {

		if ( !world::scene_saved ( in, type ) || views_adding_held ( made, in, type ) )
			continue;

		adding_hit one;

		one.type = in.types.types [ type ].name;
		one.words = naming_label ( one.type.get ( ) );
		one.rank = query [ 0 ] ? finding_rank ( one.words.get ( ), query ) : 0;

		one.near = views_adding_near ( in, made.selected, one.type );

		if ( one.rank == FINDING_KEYWORD && query [ 0 ] )
			one.rank = finding_rank ( one.type.get ( ), query );

		if ( one.rank != FINDING_KEYWORD || !query [ 0 ] )
			out.push ( one );

	}

	stock::sort_stable ( out, [ ] ( const adding_hit& a, const adding_hit& b ) {

		return a.rank != b.rank ? a.rank < b.rank : a.near != b.near ? a.near < b.near : views_adding_before ( a.words, b.words );

	} );

}

int32_t workshop::views_adding_near ( const world::world& in, uint64_t id, const stock::text& type ) {

	world::entity one = world::scenes_find ( in, id );
	bool flat = false;
	bool deep = false;

	if ( type.find ( "::" ) >= 0 )
		return 0;

	for ( int32_t i = 0; one.valid ( ) && i < in.types.types.count ( ); i++ ) {

		const stock::text& name = in.types.types [ i ].name;

		if ( !name.ends ( "_2d" ) && !name.ends ( "_3d" ) )
			continue;

		if ( !world::world_has ( in, one, i ) )
			continue;

		flat = flat || name.ends ( "_2d" );
		deep = deep || name.ends ( "_3d" );

	}

	if ( flat == deep )
		return 1;

	return type.ends ( flat ? "_3d" : "_2d" ) ? 2 : 1;

}

bool workshop::views_adding_held ( const shell& made, const world::world& in, int32_t type ) {

	if ( made.chosen.count ( ) < 2 ) {

		world::entity one = world::scenes_find ( in, made.selected );

		return one.valid ( ) && world::world_has ( in, one, type );

	}

	for ( uint64_t id : made.chosen ) {

		world::entity one = world::scenes_find ( in, id );

		if ( one.valid ( ) && !world::world_has ( in, one, type ) )
			return false;

	}

	return true;

}

const char* workshop::views_adding_group ( const stock::text& name ) {

	return name.find ( "::" ) >= 0 ? "Game" : name.ends ( "_2d" ) ? "2D" : name.ends ( "_3d" ) ? "3D" : "";

}

gui::glyph workshop::views_adding_glyph ( const stock::text& name ) {

	const adding_mark marks [ ADDING_MARKS ] = { { "::", gui::glyph::CODE }, { "camera", gui::glyph::CAMERA }, { "lens", gui::glyph::CAMERA }, { "photo", gui::glyph::CAMERA }, { "exposure", gui::glyph::CAMERA }, { "light", gui::glyph::LIGHT }, { "lit", gui::glyph::LIGHT }, { "sky", gui::glyph::MOON }, { "sprite", gui::glyph::PICTURE }, { "sound", gui::glyph::SOUND }, { "listener", gui::glyph::SOUND }, { "echo", gui::glyph::SOUND }, { "ambience", gui::glyph::SOUND }, { "anim", gui::glyph::REPLAY }, { "clip", gui::glyph::REPLAY }, { "take", gui::glyph::REPLAY }, { "collision", gui::glyph::SIDES }, { "collider", gui::glyph::SIDES }, { "one_way", gui::glyph::SIDES }, { "body", gui::glyph::SPHERE }, { "ragdoll", gui::glyph::SPHERE }, { "joint", gui::glyph::LINK }, { "rope", gui::glyph::LINK }, { "tie", gui::glyph::LINK }, { "bone", gui::glyph::BRANCH }, { "ik", gui::glyph::BRANCH }, { "skeleton", gui::glyph::BRANCH }, { "skin", gui::glyph::BRANCH }, { "rig", gui::glyph::BRANCH }, { "tile_map", gui::glyph::CONTENT }, { "text", gui::glyph::TEXT_FILE }, { "label", gui::glyph::TEXT_FILE }, { "name", gui::glyph::RENAME }, { "position", gui::glyph::MOVE }, { "rotation", gui::glyph::TURN }, { "scale", gui::glyph::SIZE }, { "network", gui::glyph::NETWORK }, { "nav", gui::glyph::NETWORK }, { "layer", gui::glyph::LAYERS }, { "shape", gui::glyph::CIRCLE }, { "outline", gui::glyph::CIRCLE }, { "mesh", gui::glyph::ENTITY }, { "model", gui::glyph::ENTITY }, { "material", gui::glyph::BRUSH }, { "surface", gui::glyph::BRUSH }, { "finish", gui::glyph::BRUSH }, { "grading", gui::glyph::BRUSH }, { "wind", gui::glyph::CURVE }, { "force", gui::glyph::MAGNET } };

	for ( const adding_mark& mark : marks )
		if ( name.find ( mark.part ) >= 0 )
			return mark.shape;

	return gui::glyph::BOX;

}

void workshop::views_adding_close ( shell& made ) {

	made.adding = adding_view ( );

}

bool workshop::views_adding_before ( const stock::text& a, const stock::text& b ) {

	int32_t at = 0;

	while ( at < a.size ( ) && at < b.size ( ) && stock::lower ( a [ at ] ) == stock::lower ( b [ at ] ) )
		at++;

	if ( at == a.size ( ) || at == b.size ( ) )
		return a.size ( ) < b.size ( );

	return stock::lower ( a [ at ] ) < stock::lower ( b [ at ] );

}