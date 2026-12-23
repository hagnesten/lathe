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
	float x = stock::max ( edge, stock::min ( adding.x, ui.width - width - edge ) );
	float y = below + height <= ui.height - edge ? below : stock::max ( edge, adding.y - edge - height );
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

		if ( one.rank == FINDING_KEYWORD && query [ 0 ] )
			one.rank = finding_rank ( one.type.get ( ), query );

		if ( one.rank != FINDING_KEYWORD || !query [ 0 ] )
			out.push ( one );

	}

	stock::sort_stable ( out, [ ] ( const adding_hit& a, const adding_hit& b ) {

		return a.rank != b.rank ? a.rank < b.rank : views_adding_before ( a.words, b.words );

	} );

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

	const adding_mark marks [ 14 ] = { { "::", gui::glyph::CODE }, { "camera", gui::glyph::CAMERA }, { "light", gui::glyph::LIGHT }, { "sprite", gui::glyph::PICTURE }, { "sound", gui::glyph::SOUND }, { "listener", gui::glyph::SOUND }, { "text", gui::glyph::TEXT_FILE }, { "position", gui::glyph::MOVE }, { "rotation", gui::glyph::TURN }, { "scale", gui::glyph::SIZE }, { "joint", gui::glyph::LINK }, { "network", gui::glyph::NETWORK }, { "layer", gui::glyph::LAYERS }, { "shape", gui::glyph::CIRCLE } };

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