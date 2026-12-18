#include "workshop/views/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/bytes/bytes.h"
#include "world/store/store.h"

void workshop::views_hierarchy ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t side = gui::panel ( ui, "hierarchy", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::size ( ui, side, SHELL_SIDE_WIDTH, 0.0f );
	gui::label ( ui, "Hierarchy", gui::tone::TEXT_DIM );
	gui::scroller ( ui, "rows", made.look.space_small );

	if ( made.doc ) {

		const world::world& in = *shell_world ( made );
		stock::list < world::entity > tops;

		for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

			world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

			if ( !one.valid ( ) || world::scene_of ( in, one ) != made.doc->scene )
				continue;

			if ( !world::hierarchy_parent ( in, one ).valid ( ) )
				tops.push ( one );

		}

		stock::sort_stable ( tops, [ & ] ( world::entity a, world::entity b ) {

			return world::scene_key ( in, a ) < world::scene_key ( in, b );

		} );

		for ( world::entity one : tops )
			views_hierarchy_row ( made, one, 0 );

		if ( tops.empty ( ) )
			gui::label ( ui, "Empty scene", gui::tone::TEXT_DIM );

	}

	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_hierarchy_row ( shell& made, world::entity one, int32_t depth ) {

	gui::context& ui = made.ui;
	const world::world& in = *shell_world ( made );
	uint64_t id = world::scene_key ( in, one );
	stock::text name = views_entity_title ( in, one );
	stock::writer key;

	key.add ( "row " ).natural ( id );

	gui::row ( ui, key.get ( ) );

	if ( depth > 0 ) {

		int32_t indent = gui::column ( ui, "indent" );

		gui::size ( ui, indent, HIERARCHY_INDENT * static_cast < float > ( depth ), 0.0f );
		gui::end ( ui );

	}

	int32_t before = ui.nodes.count ( );

	if ( gui::selectable ( ui, name.get ( ), made.selected == id ) ) {

		made.selected = id;
		made.status = stock::text ( stock::writer ( ).add ( "Selected " ).add ( name ).get ( ) );

	}

	if ( ui.nodes.count ( ) > before )
		gui::grow ( ui, before, 1.0f );

	gui::end ( ui );

	const world::entity* children = nullptr;
	int32_t count = world::hierarchy_children ( in, one, children );
	stock::list < world::entity > kept;

	for ( int32_t i = 0; i < count; i++ )
		kept.push ( children [ i ] );

	for ( world::entity child : kept )
		views_hierarchy_row ( made, child, depth + 1 );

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