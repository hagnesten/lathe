#include "workshop/views/content/content.h"
#include "workshop/browsing/browsing.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/tile/tile.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_content ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "content", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::grow ( ui, box, 1.0f );

	if ( !made.at || !made.at->game ) {

		gui::label ( ui, "The Content view shows a project's folder; open one from the start page or with --project", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	stock::text root = browsing_root ( *made.at->game );

	if ( made.content_folder.empty ( ) || !listing_inside ( root, made.content_folder ) )
		made.content_folder = root;

	if ( !( made.content_listed == made.content_folder ) || ui.frame - made.content_read_at >= CONTENT_REFRESH ) {

		stock::text why;

		if ( !listing_read ( made.content_folder, made.content_entries, why ) )
			made.content_entries.clear ( );

		made.content_listed = made.content_folder;
		made.content_read_at = ui.frame;

	}

	views_content_crumbs ( made, root );
	gui::scroller ( ui, "tiles", made.look.space_small );
	gui::grid ( ui, "grid", CONTENT_TILE_WIDTH, CONTENT_TILE_HEIGHT, made.look.space_small );

	stock::text opened;

	for ( int32_t i = 0; i < made.content_entries.count ( ); i++ ) {

		const listing_entry& one = made.content_entries [ i ];
		int32_t done = gui::tile ( ui, one.path.get ( ), one.name.get ( ), views_content_glyph ( one.kind ), made.content_picked == one.path, i, one.kind == listing_kind::PICTURE ? one.path.get ( ) : nullptr );

		if ( done == TILE_PICKED )
			made.content_picked = one.path;

		if ( done == TILE_OPENED && one.kind == listing_kind::FOLDER )
			opened = one.path;

	}

	gui::end ( ui );
	gui::end ( ui );
	views_content_details ( made );
	gui::end ( ui );

	if ( opened.empty ( ) )
		return;

	stock::writer line;

	line.add ( "content_show folder=\"" );

	for ( int32_t i = 0; i < opened.size ( ); i++ ) {

		if ( opened [ i ] == '"' || opened [ i ] == '\\' )
			line.letter ( '\\' );

		line.letter ( opened [ i ] );

	}

	line.letter ( '"' );
	shell_act ( made, line.get ( ) );

}

void workshop::views_content_crumbs ( shell& made, const stock::text& root ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > folders;
	stock::text at = made.content_folder;
	int32_t row = gui::row ( ui, "crumbs", made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );

	while ( listing_inside ( root, at ) ) {

		folders.push ( at );

		if ( at == root )
			break;

		at = stock::path_parent ( at );

	}

	for ( int32_t i = folders.count ( ) - 1; i >= 0; i-- ) {

		stock::text name = stock::path_name ( folders [ i ] );

		if ( i == 0 ) {

			int32_t here = gui::label ( ui, name.get ( ), gui::tone::TEXT, i );

			ui.nodes [ here ].padding = made.look.space;
			ui.nodes [ here ].want_height = made.look.control_height;

			break;

		}

		if ( gui::selectable ( ui, name.get ( ), false, i ) )
			made.content_folder = folders [ i ];

		gui::label ( ui, "/", gui::tone::TEXT_DIM, i );

	}

	gui::end ( ui );

}

void workshop::views_content_details ( shell& made ) {

	gui::context& ui = made.ui;
	const listing_entry* picked = nullptr;

	for ( const listing_entry& one : made.content_entries )
		if ( one.path == made.content_picked )
			picked = &one;

	int32_t row = gui::row ( ui, "details", made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );

	if ( !picked ) {

		gui::label ( ui, stock::text ( stock::writer ( ).number ( made.content_entries.count ( ) ).add ( made.content_entries.count ( ) == 1 ? " item" : " items" ).get ( ) ).get ( ), gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	gui::label ( ui, picked->name.get ( ) );
	gui::label ( ui, listing_kind_name ( picked->kind ), gui::tone::TEXT_DIM );

	if ( picked->kind != listing_kind::FOLDER )
		gui::label ( ui, stock::text ( stock::writer ( ).bytes ( picked->size ).get ( ) ).get ( ), gui::tone::TEXT_DIM );

	int32_t path = gui::label ( ui, picked->path.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, path, 1.0f );
	gui::keep_end ( ui, path );
	gui::end ( ui );

}

gui::glyph workshop::views_content_glyph ( listing_kind kind ) {

	gui::glyph shapes [ LISTING_KINDS ] = { gui::glyph::FOLDER, gui::glyph::GAME, gui::glyph::SCENE, gui::glyph::CODE, gui::glyph::PICTURE, gui::glyph::SOUND, gui::glyph::LIST, gui::glyph::REPLAY, gui::glyph::LIST, gui::glyph::GAME, gui::glyph::SCENE, gui::glyph::FILE };
	int32_t at = static_cast < int32_t > ( kind );

	return at >= 0 && at < LISTING_KINDS ? shapes [ at ] : gui::glyph::FILE;

}