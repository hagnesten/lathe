#include "workshop/views/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/field/field.h"
#include "stock/formats/lines/lines.h"
#include "world/scenes/scenes.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/bytes/bytes.h"
#include "world/store/store.h"

void workshop::views_hierarchy ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t side = gui::panel ( ui, "hierarchy", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::grow ( ui, side, 1.0f );
	made.rows_panel = side;
	views_hierarchy_drag ( made );

	int32_t field = ui.nodes.count ( );
	stock::text typed;

	if ( gui::text_field ( ui, "hierarchy search", made.hierarchy_search.get ( ), typed ) )
		made.hierarchy_search = typed;

	gui::field_hint ( ui, field, "Search" );

	stock::text filter = ui.nodes [ field ].focused ? ui.editing : made.hierarchy_search;

	gui::scroller ( ui, "rows", made.look.space_small );

	if ( made.doc ) {

		const world::world& in = *shell_world ( made );
		stock::list < world::entity > shown;

		for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

			world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

			if ( !one.valid ( ) || world::scene_of ( in, one ) != made.doc->scene )
				continue;

			if ( filter.empty ( ) ? !world::hierarchy_parent ( in, one ).valid ( ) : stock::contains_folded ( views_entity_title ( in, one ).get ( ), filter.get ( ) ) )
				shown.push ( one );

		}

		stock::sort_stable ( shown, [ & ] ( world::entity a, world::entity b ) {

			return world::scene_key ( in, a ) < world::scene_key ( in, b );

		} );

		for ( world::entity one : shown )
			views_hierarchy_row ( made, one, 0, filter.empty ( ) );

		if ( shown.empty ( ) )
			gui::label ( ui, filter.empty ( ) ? "Empty scene" : "Nothing matches", gui::tone::TEXT_DIM );

	}

	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_hierarchy_drag ( shell& made ) {

	gui::context& ui = made.ui;
	row_drag& drag = made.row_dragging;

	if ( drag.id == 0 )
		return;

	if ( ui.pointer.down ) {

		float across = ui.pointer.x - drag.from_x;
		float down = ui.pointer.y - drag.from_y;

		if ( across * across + down * down >= SHELL_DRAG_START * SHELL_DRAG_START )
			drag.moving = true;

		return;

	}

	uint64_t moved = drag.id;
	bool moving = drag.moving;

	made.row_dragging = row_drag ( );

	if ( !moving || made.play.playing || !made.doc )
		return;

	const world::world& in = *shell_world ( made );
	world::entity one = world::scenes_find ( in, moved );

	for ( const row_place& place : made.rows ) {

		if ( !dock_box_hit ( place.box, ui.pointer.x, ui.pointer.y ) )
			continue;

		if ( place.id != moved )
			shell_act ( made, stock::text ( stock::writer ( ).add ( "entity_move id=@" ).natural ( moved ).add ( " parent=@" ).natural ( place.id ).get ( ) ).get ( ) );

		return;

	}

	if ( one.valid ( ) && world::hierarchy_parent ( in, one ).valid ( ) && dock_box_hit ( made.rows_box, ui.pointer.x, ui.pointer.y ) )
		shell_act ( made, stock::text ( stock::writer ( ).add ( "entity_move id=@" ).natural ( moved ).get ( ) ).get ( ) );

}

void workshop::views_hierarchy_row ( shell& made, world::entity one, int32_t depth, bool tree ) {

	gui::context& ui = made.ui;
	const world::world& in = *shell_world ( made );
	uint64_t id = world::scene_key ( in, one );
	stock::text name = views_entity_title ( in, one );
	stock::writer key;
	bool started = ui.pointer.down && !ui.was_down;
	bool right = ui.pointer.right && !ui.was_right;

	key.add ( "row " ).natural ( id );

	int32_t row = gui::row ( ui, key.get ( ) );
	row_place place;

	place.id = id;
	place.node = row;
	made.rows_building.push ( place );

	if ( depth > 0 ) {

		int32_t indent = gui::column ( ui, "indent" );

		gui::size ( ui, indent, HIERARCHY_INDENT * static_cast < float > ( depth ), 0.0f );
		gui::end ( ui );

	}

	int32_t before = ui.nodes.count ( );

	if ( made.renaming == id && !made.play.playing ) {

		stock::text typed;
		bool committed = gui::text_field ( ui, "rename", name.get ( ), typed );

		gui::grow ( ui, before, 1.0f );

		if ( made.rename_focus ) {

			ui.focus = ui.nodes [ before ].id;
			ui.editing = name;
			ui.caret = name.size ( );
			made.rename_focus = false;

		} else if ( ui.focus != ui.nodes [ before ].id ) {

			made.renaming = 0;

		}

		if ( committed ) {

			made.renaming = 0;

			if ( !typed.empty ( ) && !( typed == name ) ) {

				stock::lines_writer quoted;

				stock::lines_text ( quoted, typed.get ( ) );
				shell_act ( made, stock::text ( stock::writer ( ).add ( "entity_rename id=@" ).natural ( id ).add ( " name=" ).add ( quoted.out.get ( ) ).get ( ) ).get ( ) );

			}

		}

		gui::end ( ui );

	} else {

		if ( gui::selectable ( ui, name.get ( ), made.selected == id ) ) {

			made.selected = id;
			made.status = stock::text ( stock::writer ( ).add ( "Selected " ).add ( name ).get ( ) );

		}

		bool hovered = ui.nodes [ before ].hovered;

		gui::grow ( ui, before, 1.0f );
		gui::end ( ui );

		if ( started && hovered && !made.play.playing ) {

			made.row_dragging = row_drag ( );
			made.row_dragging.id = id;
			made.row_dragging.from_x = ui.pointer.x;
			made.row_dragging.from_y = ui.pointer.y;

			if ( ui.pointer.twice ) {

				made.renaming = id;
				made.rename_focus = true;
				made.row_dragging = row_drag ( );

			}

		}

		if ( right && hovered && !made.play.playing ) {

			made.selected = id;
			made.context.open = true;
			made.context.x = ui.pointer.x;
			made.context.y = ui.pointer.y;
			made.context.id = id;

		}

	}

	if ( !tree )
		return;

	const world::entity* children = nullptr;
	int32_t count = world::hierarchy_children ( in, one, children );
	stock::list < world::entity > kept;

	for ( int32_t i = 0; i < count; i++ )
		kept.push ( children [ i ] );

	for ( world::entity child : kept )
		views_hierarchy_row ( made, child, depth + 1, true );

}

stock::text workshop::views_entity_name ( const world::world& in, world::entity one ) {

	stock::writer name;
	int32_t shown = 0;

	name.add ( views_entity_title ( in, one ) );

	for ( int32_t type = 0; type < in.types.types.count ( ) && shown < 2; type++ ) {

		if ( !world::scene_saved ( in, type ) || type == in.types.parent || type == in.types.name || !world::world_has ( in, one, type ) )
			continue;

		name.add ( shown == 0 ? "  " : ", " ).add ( in.types.types [ type ].name );
		shown++;

	}

	return stock::text ( name.get ( ), name.size ( ) );

}

stock::text workshop::views_entity_title ( const world::world& in, world::entity one ) {

	const uint8_t* cell = in.types.name >= 0 ? world::world_read ( in, one, in.types.name ) : nullptr;

	if ( cell ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, cell, sizeof ( world::store_handle ) );

		const char* written = world::store_text ( in.data, handle );

		if ( written && written [ 0 ] )
			return stock::text ( written );

	}

	return stock::text ( stock::writer ( ).add ( "Entity " ).natural ( world::scene_key ( in, one ) % 100000ull ).get ( ) );

}