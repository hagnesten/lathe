#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/sharing/sharing.h"
#include "workshop/views/scening/scening.h"
#include "gui/widgets/floating/floating.h"
#include "workshop/choosing/choosing.h"
#include "workshop/columning/columning.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/tree/tree.h"
#include "gui/widgets/icon/icon.h"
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

	const gui::node* spot = gui::nodes_before ( ui, ui.nodes [ side ].id );

	if ( spot ) {

		made.tree_drop.seen = true;
		made.tree_drop.x = spot->x;
		made.tree_drop.y = spot->y;
		made.tree_drop.width = spot->width;
		made.tree_drop.height = spot->height;

	}

	int32_t bar = gui::row ( ui, "hierarchy bar", made.look.space_small );
	int32_t field = ui.nodes.count ( );
	stock::text typed;

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( gui::field_kept ( gui::text_field ( ui, "hierarchy search", made.hierarchy.search.get ( ), typed ) ) )
		made.hierarchy.search = typed;

	gui::field_hint ( ui, field, "Search" );
	gui::with_icon ( ui, field, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	gui::grow ( ui, field, 1.0f );

	stock::text filter = ui.nodes [ field ].focused ? ui.editing : made.hierarchy.search;

	views_hierarchy_columns ( made );
	gui::end ( ui );

	int32_t shows = views_hierarchy_room ( made, spot ? spot->width : 0.0f );
	int32_t last = shows > 0 ? views_hierarchy_heading ( made, shows ) : -1;
	int32_t list = gui::scroller ( ui, "rows" );

	if ( last >= 0 )
		gui::scroller_heading ( ui, list, last );

	if ( made.doc ) {

		const world::world& in = *shell_world ( made );
		stock::list < world::entity > shown;
		stock::list < uint32_t > scenes;

		views_scening_open ( *made.doc, in, scenes );

		for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

			world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

			if ( !one.valid ( ) || scenes.find ( world::scene_of ( in, one ) ) < 0 )
				continue;

			if ( filter.empty ( ) ? !world::hierarchy_parent ( in, one ).valid ( ) : stock::contains_folded ( naming_title ( in, one ).get ( ), filter.get ( ) ) )
				shown.push ( one );

		}

		views_hierarchy_sort ( *made.doc, in, shown );

		if ( scenes.count ( ) > 1 )
			views_scening_groups ( made, in, scenes, shown, filter.empty ( ) );
		else
			for ( world::entity one : shown )
				views_hierarchy_row ( made, one, 0, filter.empty ( ) );

		if ( shown.empty ( ) && scenes.count ( ) == 1 )
			gui::label ( ui, filter.empty ( ) ? "Empty scene" : "Nothing matches", gui::tone::TEXT_DIM );

	}

	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_hierarchy_columns ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > offered;
	stock::list < stock::text > options;
	int32_t at = ui.nodes.count ( );
	int32_t picked = -1;

	if ( !made.doc )
		return;

	const world::world& in = *shell_world ( made );

	columning_offer ( in, world::scenes_find ( in, made.selected ), made.hierarchy.columns, offered );

	for ( int32_t i = 0; i < offered.count ( ); i++ )
		options.push ( stock::writer ( ).add ( i < made.hierarchy.columns.count ( ) ? "Hide " : "Show " ).add ( offered [ i ] ).take ( ) );

	if ( gui::choice ( ui, "hierarchy columns", "", options, picked ) && picked >= 0 && picked < offered.count ( ) )
		shell_act ( made, action_line ( "hierarchy_columns" ).text ( "columns", columning_toggled ( made.hierarchy.columns, offered [ picked ] ) ) );

	gui::with_icon ( ui, at, gui::glyph::COLUMNS, gui::tone::TEXT_DIM );

	int32_t hidden = made.hierarchy.columns.count ( ) - views_hierarchy_room ( made, made.tree_drop.seen ? made.tree_drop.width : 0.0f );

	gui::tip ( ui, at, hidden > 0 ? "Columns: widen the panel to see them all" : "Columns: pick what to show beside the names" );

}

int32_t workshop::views_hierarchy_room ( const shell& made, float width ) {

	int32_t most = static_cast < int32_t > ( ( width - HIERARCHY_NAME_LEAST ) / HIERARCHY_COLUMN );

	return stock::clamp ( most, 0, made.hierarchy.columns.count ( ) );

}

int32_t workshop::views_hierarchy_heading ( shell& made, int32_t shows ) {

	gui::context& ui = made.ui;
	int32_t head = gui::row ( ui, "hierarchy head" );

	gui::align ( ui, head, gui::node_align::CENTER );
	ui.nodes [ head ].want_height = TREE_ROW;

	int32_t name = gui::label ( ui, "Name", gui::tone::TEXT_DIM );

	gui::grow ( ui, name, 1.0f );
	ui.nodes [ name ].inset = made.look.space_small;

	for ( int32_t i = 0; i < shows; i++ ) {

		stock::text title = made.doc ? columning_title ( *shell_world ( made ), made.hierarchy.columns [ i ] ) : made.hierarchy.columns [ i ];
		int32_t at = gui::label ( ui, title.get ( ), gui::tone::TEXT_DIM, i );

		gui::size ( ui, at, HIERARCHY_COLUMN, 0.0f );
		ui.nodes [ at ].cut_end = true;
		ui.nodes [ at ].tip = made.hierarchy.columns [ i ];

	}

	int32_t gap = gui::column ( ui, "marks room" );

	gui::size ( ui, gap, HIERARCHY_MARK_SIDE * 2.0f, 0.0f );
	gui::end ( ui );
	gui::end ( ui );

	return gap;

}

void workshop::views_hierarchy_cells ( shell& made, world::entity one ) {

	gui::context& ui = made.ui;
	int32_t shows = views_hierarchy_room ( made, made.tree_drop.seen ? made.tree_drop.width : 0.0f );

	for ( int32_t i = 0; i < shows; i++ ) {

		stock::text words = columning_cell ( *shell_world ( made ), one, made.hierarchy.columns [ i ] );
		int32_t at = gui::label ( ui, words.get ( ), gui::tone::TEXT_DIM, i );

		gui::size ( ui, at, HIERARCHY_COLUMN, 0.0f );
		ui.nodes [ at ].cut_end = true;
		ui.nodes [ at ].tip = words;

	}

}

void workshop::views_hierarchy_sort ( const document& doc, const world::world& in, stock::list < world::entity >& shown ) {

	if ( &in == doc.in ) {

		stock::sort_stable ( shown, [ & ] ( world::entity a, world::entity b ) {

			return world::scene_before ( in, a, b );

		} );

		return;

	}

	stock::table < uint64_t, world::entity > authored;
	stock::list < hierarchy_place > places;

	world::scene_index ( *doc.in, authored );

	for ( world::entity one : shown ) {

		uint64_t key = world::scene_key ( in, one );
		const world::entity* same = authored.find ( key );

		places.push ( hierarchy_place { one, key, same ? world::scene_order ( *doc.in, *same ) : SCENE_ORDER_MOST + 1 } );

	}

	stock::sort_stable ( places, [ ] ( const hierarchy_place& a, const hierarchy_place& b ) {

		return a.order != b.order ? a.order < b.order : a.key < b.key;

	} );

	for ( int32_t i = 0; i < places.count ( ); i++ )
		shown [ i ] = places [ i ].one;

}

gui::glyph workshop::views_hierarchy_glyph ( const world::world& in, world::entity one ) {

	if ( ( in.types.camera_2d >= 0 && world::world_has ( in, one, in.types.camera_2d ) ) || ( in.types.camera_3d >= 0 && world::world_has ( in, one, in.types.camera_3d ) ) )
		return gui::glyph::CAMERA;

	if ( ( in.types.light_2d >= 0 && world::world_has ( in, one, in.types.light_2d ) ) || ( in.types.flood_2d >= 0 && world::world_has ( in, one, in.types.flood_2d ) ) || ( in.types.light_3d >= 0 && world::world_has ( in, one, in.types.light_3d ) ) )
		return gui::glyph::LIGHT;

	if ( in.types.model_3d >= 0 && world::world_has ( in, one, in.types.model_3d ) )
		return gui::glyph::ENTITY;

	const hierarchy_mark marks [ ] = {
		{ &world::type_registry::nested_scene, gui::glyph::SCENE },
		{ &world::type_registry::scene_region, gui::glyph::SCENE },
		{ &world::type_registry::splats_3d, gui::glyph::POINTS },
		{ &world::type_registry::scene_physics, gui::glyph::FALL },
		{ &world::type_registry::sky_3d, gui::glyph::SKY },
		{ &world::type_registry::wind_3d, gui::glyph::WIND },
		{ &world::type_registry::fog_3d, gui::glyph::FOG },
		{ &world::type_registry::mist_3d, gui::glyph::MIST },
		{ &world::type_registry::cloud_3d, gui::glyph::CLOUD },
		{ &world::type_registry::surround_3d, gui::glyph::SURROUND },
		{ &world::type_registry::decal_3d, gui::glyph::DECAL },
		{ &world::type_registry::zone_3d, gui::glyph::ZONE }
	};

	for ( const hierarchy_mark& mark : marks )
		if ( world::world_has ( in, one, in.types.*mark.type ) )
			return mark.shape;

	const uint8_t* solid = in.types.mesh_3d >= 0 ? world::world_read ( in, one, in.types.mesh_3d ) : nullptr;
	const uint8_t* look = in.types.shape_2d >= 0 ? world::world_read ( in, one, in.types.shape_2d ) : nullptr;
	uint32_t kind = 0;

	if ( solid ) {

		stock::bytes_copy ( &kind, solid, 4 );

		return kind == lathe::MESH_3D_SPHERE ? gui::glyph::SPHERE : gui::glyph::ENTITY;

	}

	if ( !look )
		return world::world_has ( in, one, in.types.scene_note ) ? gui::glyph::FLAG : gui::glyph::ENTITY;

	stock::bytes_copy ( &kind, look, 4 );

	return kind == lathe::SHAPE_2D_CIRCLE ? gui::glyph::CIRCLE : gui::glyph::BOX;

}

void workshop::views_hierarchy_drag ( shell& made ) {

	gui::context& ui = made.ui;
	row_drag& drag = made.hierarchy.dragging;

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

	made.hierarchy.dragging = row_drag ( );

	if ( !moving || made.play.playing || !made.doc )
		return;

	const world::world& in = *shell_world ( made );
	world::entity one = world::scenes_find ( in, moved );

	for ( const row_place& place : made.rows ) {

		if ( !dock_box_hit ( place.box, ui.pointer.x, ui.pointer.y ) )
			continue;

		if ( place.id == moved )
			return;

		int32_t edge = views_hierarchy_edge ( made, place, ui.pointer.y );

		if ( edge == 0 ) {

			shell_act ( made, action_line ( "entity_move" ).entity ( "id", moved ).entity ( "parent", place.id ) );

			return;

		}

		shell_act ( made, action_line ( "entity_reorder" ).entity ( "id", moved ).entity ( "beside", place.id ).truth ( "after", edge > 0 ) );

		return;

	}

	if ( one.valid ( ) && world::hierarchy_parent ( in, one ).valid ( ) && dock_box_hit ( made.rows_box, ui.pointer.x, ui.pointer.y ) )
		shell_act ( made, action_line ( "entity_move" ).entity ( "id", moved ) );

}

int32_t workshop::views_hierarchy_edge ( const shell& made, const row_place& place, float y ) {

	const world::world* in = shell_world ( made );
	world::entity target = in ? world::scenes_find ( *in, place.id ) : world::entity ( );

	if ( !target.valid ( ) )
		return 0;

	float edge = place.box.height * HIERARCHY_EDGE;

	return y < place.box.y + edge ? -1 : y > place.box.y + place.box.height - edge ? 1 : 0;

}

void workshop::views_hierarchy_marks ( shell& made, int32_t row, uint64_t id ) {

	gui::context& ui = made.ui;
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ row ].id );
	bool near = last && ui.pointer.inside && ui.pointer.x >= last->x && ui.pointer.x < last->x + last->width && ui.pointer.y >= last->y && ui.pointer.y < last->y + last->height;
	bool hidden = made.hiding.hidden.find ( id ) >= 0;
	bool locked = made.hiding.locked.find ( id ) >= 0;

	views_hierarchy_mark ( made, "eye", near || hidden, hidden ? "Show in the scene views" : "Hide in the scene views", "entity_hide", action_line ( "entity_hide" ).entity ( "ids", id ), hidden ? gui::glyph::HIDDEN : gui::glyph::EYE, hidden );
	views_hierarchy_mark ( made, "lock", near || locked, locked ? "Unlock in the scene views" : "Lock in the scene views", "entity_lock", action_line ( "entity_lock" ).entity ( "ids", id ), gui::glyph::LOCK, locked );

}

void workshop::views_hierarchy_mark ( shell& made, const char* key, bool shown, const char* words, const char* name, const action_line& command, gui::glyph shape, bool on ) {

	gui::context& ui = made.ui;

	if ( !shown ) {

		int32_t gap = gui::column ( ui, key );

		gui::size ( ui, gap, HIERARCHY_MARK_SIDE, HIERARCHY_MARK_SIDE );
		gui::end ( ui );

		return;

	}

	int32_t at = ui.nodes.count ( );
	bool clicked = shell_icon_tool ( made, words, name, shape, on ? gui::tone::ACCENT : gui::tone::TEXT_DIM );

	ui.nodes [ at ].want_width = HIERARCHY_MARK_SIDE;
	ui.nodes [ at ].want_height = HIERARCHY_MARK_SIDE;

	if ( clicked )
		shell_act ( made, command );

}

void workshop::views_hierarchy_rename ( shell& made, uint64_t id, const stock::text& name, int32_t depth ) {

	gui::context& ui = made.ui;
	int32_t before = ui.nodes.count ( );
	stock::text typed;
	bool committed = gui::field_kept ( gui::text_field ( ui, "rename", name.get ( ), typed ) );

	gui::grow ( ui, before, 1.0f );
	ui.nodes [ before ].inset = gui::tree_lead ( depth ) + ICON_SIZE + ICON_GAP - ui.nodes [ before ].padding + ui.look->space_small;
	ui.nodes [ before ].want_height = TREE_ROW;

	if ( made.hierarchy.rename_focus ) {

		ui.focus = ui.nodes [ before ].id;
		ui.editing = name;
		ui.caret = name.size ( );
		made.hierarchy.rename_focus = false;

	} else if ( ui.focus != ui.nodes [ before ].id ) {

		made.hierarchy.renaming = 0;

	}

	if ( committed ) {

		made.hierarchy.renaming = 0;

		if ( !typed.empty ( ) && !( typed == name ) )
			shell_act ( made, action_line ( "entity_rename" ).entity ( "id", id ).text ( "name", typed ) );

	}

	gui::end ( ui );

}

void workshop::views_hierarchy_pick ( shell& made, world::entity one, const stock::text& name, int32_t row, int32_t depth, int32_t fold ) {

	gui::context& ui = made.ui;
	const world::world& in = *shell_world ( made );
	uint64_t id = world::scene_key ( in, one );
	bool started = ui.pointer.down && !ui.was_down;
	bool right = ui.pointer.right && !ui.was_right;
	int32_t before = ui.nodes.count ( );
	int32_t clicked = gui::tree_row ( ui, name.get ( ), views_hierarchy_glyph ( in, one ), depth, fold, choosing_has ( made, id ) );

	if ( clicked == TREE_PICKED ) {

		choosing_click ( made, id, ui.pointer.control, ui.pointer.shift );
		made.status = made.chosen.count ( ) > 1 ? stock::writer ( ).number ( made.chosen.count ( ) ).add ( " entities selected" ).take ( ) : stock::writer ( ).add ( "Selected " ).add ( name ).take ( );

	}

	if ( clicked == TREE_FOLDED ) {

		int32_t at = made.hierarchy.folded.find ( id );

		if ( at >= 0 )
			made.hierarchy.folded.remove ( at );
		else
			made.hierarchy.folded.push ( id );

	}

	world::pattern_tag tag;

	if ( world::patterns_tag ( in, one, tag ) && tag.instance == id )
		gui::with_icon ( ui, before, views_hierarchy_glyph ( in, one ), gui::tone::MARK );

	bool hovered = ui.nodes [ before ].hovered && clicked != TREE_FOLDED;
	stock::text others = views_sharing_choosers ( made, id );

	if ( world::world_has ( in, one, in.types.resting ) )
		ui.nodes [ before ].ink = gui::tone::TEXT_DIM;

	gui::grow ( ui, before, 1.0f );
	ui.nodes [ before ].across = true;

	if ( !others.empty ( ) ) {

		int32_t choosers = gui::label ( ui, others.get ( ), gui::tone::TEXT_DIM );

		ui.nodes [ choosers ].inset = made.look.space;
		gui::tip ( ui, choosers, "Selected by" );

	}

	views_hierarchy_cells ( made, one );
	views_hierarchy_marks ( made, row, id );
	gui::end ( ui );

	if ( started && hovered && !made.play.playing ) {

		made.hierarchy.dragging = row_drag ( );
		made.hierarchy.dragging.id = id;
		made.hierarchy.dragging.from_x = ui.pointer.x;
		made.hierarchy.dragging.from_y = ui.pointer.y;

		if ( ui.pointer.twice ) {

			made.hierarchy.renaming = id;
			made.hierarchy.rename_focus = true;
			made.hierarchy.dragging = row_drag ( );

		}

	}

	if ( right && hovered && !made.play.playing ) {

		if ( !choosing_has ( made, id ) )
			choosing_only ( made, id );
		else
			made.selected = id;

		made.context.open = true;
		made.context.x = ui.pointer.x;
		made.context.y = ui.pointer.y;
		made.context.id = id;

	}

}

void workshop::views_hierarchy_row ( shell& made, world::entity one, int32_t depth, bool tree ) {

	gui::context& ui = made.ui;
	const world::world& in = *shell_world ( made );
	uint64_t id = world::scene_key ( in, one );
	stock::text name = naming_title ( in, one );
	stock::writer key;

	key.add ( "row " ).natural ( id );

	int32_t row = gui::row ( ui, key.get ( ) );
	row_place place;
	const world::entity* children = nullptr;
	int32_t count = world::hierarchy_children ( in, one, children );
	bool open = made.hierarchy.folded.find ( id ) < 0;
	int32_t fold = !tree || count == 0 ? TREE_LEAF : open ? TREE_OPEN : TREE_CLOSED;

	place.id = id;
	place.node = row;
	made.rows_building.push ( place );

	if ( made.hierarchy.renaming == id && !made.play.playing )
		views_hierarchy_rename ( made, id, name, depth );
	else
		views_hierarchy_pick ( made, one, name, row, depth, fold );

	if ( !tree || !open )
		return;

	stock::list < world::entity > kept;

	count = world::hierarchy_children ( in, one, children );

	for ( int32_t i = 0; i < count; i++ )
		kept.push ( children [ i ] );

	for ( world::entity child : kept )
		views_hierarchy_row ( made, child, depth + 1, true );

}