#include "workshop/dicing/dicing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/contouring/contouring.h"
#include "workshop/filling/filling.h"
#include "workshop/journal/journal.h"
#include "workshop/docking/docking.h"
#include "workshop/rigging/rigging.h"
#include "workshop/sheets/sheets.h"
#include "image/silhouette/silhouette.h"
#include "os/files/files/files.h"
#include "sdk/lathe/lathe.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"

void workshop::dicing_register ( action_registry& registry ) {

	const uint32_t edits = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT;
	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the cel sheet, as @id", .required = true };
	const argument_row cell = { .name = "cell", .tip = "The cell, by its name or its number from 0", .required = true };
	const action_row rows [ ] = {
		{
			.name = "cels_cut",
			.title = "Cut cel sheet",
			.description = "Cuts the picture of a cel sheet into cells, by a grid or at the clear gaps between what is drawn, from the top left. Cells with nothing in them are left out. A new cell takes the name, pivot, points and border of the old one it lies on, clips keep the steps that are still there, and cells without a name get the picture's with a number. It is one step.",
			.keywords = "sprite editor slice sheet grid automatic cells atlas props cut",
			.needs = edits,
			.run = dicing_cut,
			.arguments = {
				id,
				{ .name = "way", .kind = argument_kind::CHOICE, .tip = "By a grid, or at the clear gaps", .fallback = "gaps", .choices = "gaps grid" },
				{ .name = "width", .kind = argument_kind::WHOLE, .tip = "A grid cell's width in pixels", .fallback = "32", .least = 1.0, .most = CEL_PIXELS_MOST },
				{ .name = "height", .kind = argument_kind::WHOLE, .tip = "A grid cell's height in pixels; its width when left out", .least = 1.0, .most = CEL_PIXELS_MOST },
				{ .name = "margin", .kind = argument_kind::WHOLE, .tip = "Pixels before the first cell of a grid, across and down", .fallback = "0", .least = 0.0, .most = CEL_PIXELS_MOST },
				{ .name = "spacing", .kind = argument_kind::WHOLE, .tip = "Pixels between the cells of a grid", .fallback = "0", .least = 0.0, .most = CEL_PIXELS_MOST },
				{ .name = "empty", .kind = argument_kind::TRUTH, .tip = "Whether a grid keeps the cells with nothing in them", .fallback = "false" },
				{ .name = "apart", .kind = argument_kind::WHOLE, .tip = "Parts with fewer clear pixels than this between them become one cell", .fallback = "2", .least = 0.0, .most = 256.0 },
				{ .name = "least", .kind = argument_kind::WHOLE, .tip = "Leaves out what is smaller than this both ways, such as stray dots", .fallback = "4", .least = 1.0, .most = 1024.0 },
				{ .name = "pixels", .kind = argument_kind::NUMBER, .tip = "How many pixels make one unit; when left out the sheet's own, or the largest cell gets the height the sprite has", .least = 0.001, .most = CEL_PIXELS_MOST }
			}
		},
		{
			.name = "cels_cell",
			.title = "Change cel cell",
			.description = "Makes a cell of a cel sheet, or moves, sizes or names one that is there. An evenly cut sheet is turned into single cells first. It is one step.",
			.keywords = "sprite editor slice cell rectangle name rename move new",
			.needs = edits,
			.run = dicing_cell,
			.arguments = {
				id,
				{ .name = "cell", .tip = "The cell to change, by its name or its number from 0; a new one is made when left out" },
				{ .name = "name", .tip = "A name for it; an empty one takes the name off" },
				{ .name = "x", .kind = argument_kind::WHOLE, .tip = "Its left in the picture, in pixels", .least = 0.0, .most = CEL_PIXELS_MOST },
				{ .name = "y", .kind = argument_kind::WHOLE, .tip = "Its top in the picture, in pixels", .least = 0.0, .most = CEL_PIXELS_MOST },
				{ .name = "width", .kind = argument_kind::WHOLE, .tip = "Its width in pixels", .least = 1.0, .most = CEL_PIXELS_MOST },
				{ .name = "height", .kind = argument_kind::WHOLE, .tip = "Its height in pixels", .least = 1.0, .most = CEL_PIXELS_MOST }
			}
		},
		{
			.name = "cels_border",
			.title = "Set cel border",
			.description = "Sets the pixels at a cell's edges that keep their size when the sprite is stretched. An entity that shows the cell and has a stretch_2d takes them over. All of them 0 takes the border off. It is one step.",
			.keywords = "sprite editor nine slice 9-slice border stretch panel edge",
			.needs = edits,
			.run = dicing_border,
			.arguments = {
				id,
				cell,
				{ .name = "left", .kind = argument_kind::WHOLE, .tip = "Pixels at the left", .least = 0.0, .most = CEL_PIXELS_MOST },
				{ .name = "bottom", .kind = argument_kind::WHOLE, .tip = "Pixels at the bottom", .least = 0.0, .most = CEL_PIXELS_MOST },
				{ .name = "right", .kind = argument_kind::WHOLE, .tip = "Pixels at the right", .least = 0.0, .most = CEL_PIXELS_MOST },
				{ .name = "top", .kind = argument_kind::WHOLE, .tip = "Pixels at the top", .least = 0.0, .most = CEL_PIXELS_MOST }
			}
		},
		{
			.name = "cels_place",
			.title = "Place cel cell",
			.description = "Makes a new 2D sprite that shows one cell of a cel sheet. A cell with a border comes with a stretch_2d, and one with a shape with a collider that follows it. It is one step.",
			.keywords = "sprite cell prop put add new entity scene",
			.needs = edits,
			.run = dicing_place,
			.arguments = {
				id,
				cell,
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where it goes; right of the entity with the sheet when left out" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where it goes; as high as the entity with the sheet when left out" }
			}
		},
		{
			.name = "cels_show",
			.title = "Show cel sheet",
			.description = "Shows a .cels file in the Cel Sheet view. It selects a 2D sprite of the scene that uses the file; when there is none it makes one with the picture of the same name beside the file, which is one step.",
			.keywords = "sprite editor open sheet cells view",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT,
			.run = dicing_show,
			.arguments = {
				{ .name = "path", .tip = "The .cels file, in the game's folder", .required = true }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::dicing_picture ( action_context& at, const cels_edit& edit, image::picture& out, action_result& said ) {

	const world::world& in = *at.doc->in;
	lathe::sprite_2d shown;

	if ( world::cells_read ( in, edit.one, in.types.sprite_2d, shown ) && contouring_load ( browsing_root ( *at.game ), world::cells_text ( in, shown.picture ), out ) && out.width > 0 && out.height > 0 )
		return true;

	said.message = stock::text ( "the sprite's picture cannot be read" );

	return false;

}

bool workshop::dicing_size ( action_context& at, cels_edit& edit, image::picture& plain, action_result& out ) {

	if ( !dicing_picture ( at, edit, plain, out ) )
		return false;

	if ( edit.made.cells.empty ( ) ) {

		edit.made.width = plain.width;
		edit.made.height = plain.height;

		return true;

	}

	if ( edit.made.width == plain.width && edit.made.height == plain.height )
		return true;

	out.message = stock::writer ( ).add ( "the picture is " ).number ( plain.width ).add ( " x " ).number ( plain.height ).add ( ", but the cells are for one of " ).number ( edit.made.width ).add ( " x " ).number ( edit.made.height ).add ( "; cut it again" ).take ( );

	return false;

}

bool workshop::dicing_open ( action_context& at, cels_edit& edit, image::picture& plain, action_result& out ) {

	if ( !dicing_size ( at, edit, plain, out ) )
		return false;

	if ( !edit.made.cells.empty ( ) )
		return true;

	if ( play::cel_frame_count ( edit.made ) > CEL_CELLS_MOST || plain.width < edit.made.columns || plain.height < edit.made.rows ) {

		out.message = stock::writer ( ).add ( "the sheet has more cells than single ones can be made of, which is " ).number ( CEL_CELLS_MOST ).take ( );

		return false;

	}

	dicing_loosen ( edit.made, plain.width, plain.height );

	return true;

}

int32_t workshop::dicing_whole ( const action_values& given, const char* name, int32_t fallback ) {

	return static_cast < int32_t > ( rigging_number ( given, name, static_cast < double > ( fallback ) ) );

}

int32_t workshop::dicing_find ( const play::cel_sheet& from, const char* cell, action_result& out ) {

	int32_t size = cell ? stock::length ( cell ) : 0;
	int64_t number = 0;

	for ( int32_t i = 0; size > 0 && i < from.frames.count ( ); i++ )
		if ( from.frames [ i ].name == cell )
			return i;

	stock::scanned read = stock::scan_number ( cell ? cell : "", size, number );

	if ( read.fine && read.used == size && number >= 0 && number < play::cel_frame_count ( from ) )
		return static_cast < int32_t > ( number );

	out.message = stock::writer ( ).add ( "the cel sheet has no cell " ).add ( cell ? cell : "" ).add ( "; it has " ).number ( play::cel_frame_count ( from ) ).take ( );

	return CEL_NONE;

}

stock::text workshop::dicing_name ( const play::cel_sheet& from, int32_t cell ) {

	if ( cell < from.frames.count ( ) && !from.frames [ cell ].name.empty ( ) )
		return from.frames [ cell ].name;

	stock::text made = stock::writer ( ).add ( "cell_" ).number ( cell ).take ( );
	uint32_t key = lathe::event_key ( made.get ( ) );

	for ( int32_t i = 0; i < from.frames.count ( ); i++ )
		if ( from.frames [ i ].key == key )
			return stock::writer ( ).add ( made ).add ( "_" ).number ( from.frames.count ( ) ).take ( );

	return made;

}

void workshop::dicing_loosen ( play::cel_sheet& into, int32_t width, int32_t height ) {

	stock::list < play::cel_cell > made;

	into.width = width;
	into.height = height;

	for ( int32_t c = 0; c < play::cel_frame_count ( into ); c++ )
		made.push ( play::cel_cell_at ( into, c ) );

	into.cells = stock::move ( made );
	into.columns = 1;
	into.rows = 1;

}

bool workshop::dicing_grid ( const image::picture& from, const play::cel_cell& first, int32_t margin, int32_t spacing, bool empty, stock::list < play::cel_cell >& out ) {

	int32_t across = first.width + spacing;
	int32_t down = first.height + spacing;

	for ( int32_t y = margin; y <= from.height - first.height; y += down ) {

		for ( int32_t x = margin; x <= from.width - first.width; x += across ) {

			if ( !empty && image::silhouette_clear ( from, { x, y, first.width, first.height } ) )
				continue;

			if ( out.count ( ) >= CEL_CELLS_MOST )
				return false;

			out.push ( { x, y, first.width, first.height } );

		}

	}

	return true;

}

bool workshop::dicing_gaps ( const image::picture& from, int32_t apart, int32_t least, stock::list < play::cel_cell >& out ) {

	stock::list < image::silhouette_window > boxes;

	if ( !image::silhouette_boxes ( from, apart, least, boxes ) || boxes.count ( ) > CEL_CELLS_MOST )
		return false;

	for ( const image::silhouette_window& box : boxes )
		out.push ( { box.x, box.y, box.width, box.height } );

	return true;

}

int64_t workshop::dicing_area ( const play::cel_cell& of ) {

	return static_cast < int64_t > ( of.width ) * of.height;

}

int64_t workshop::dicing_shared ( const play::cel_cell& a, const play::cel_cell& b ) {

	int32_t wide = stock::min ( a.x + a.width, b.x + b.width ) - stock::max ( a.x, b.x );
	int32_t high = stock::min ( a.y + a.height, b.y + b.height ) - stock::max ( a.y, b.y );

	return wide > 0 && high > 0 ? static_cast < int64_t > ( wide ) * high : 0;

}

void workshop::dicing_carry ( const play::cel_sheet& before, play::cel_sheet& into ) {

	int32_t count = before.width > 0 ? play::cel_frame_count ( before ) : 0;
	stock::list < int32_t > places;

	places.fill ( play::cel_frame_count ( before ), CEL_NONE );
	into.frames.clear ( );

	for ( int32_t c = 0; c < into.cells.count ( ) && ( count > 1 || into.cells.count ( ) == 1 ); c++ ) {

		const play::cel_cell cell = into.cells [ c ];
		int32_t best = CEL_NONE;
		int64_t most = 0;

		for ( int32_t i = 0; i < count; i++ ) {

			play::cel_cell other = play::cel_cell_at ( before, i );
			int64_t shared = dicing_shared ( cell, other );

			if ( places [ i ] == CEL_NONE && shared > most && shared >= stock::min ( dicing_area ( cell ), dicing_area ( other ) ) / 2 ) {

				most = shared;
				best = i;

			}

		}

		if ( best == CEL_NONE )
			continue;

		play::cel_cell old = play::cel_cell_at ( before, best );

		places [ best ] = c;

		if ( best >= before.frames.count ( ) )
			continue;

		play::cel_frame& frame = play::cel_frame_at ( into, c );

		frame = before.frames [ best ];

		if ( old.width != cell.width || old.height != cell.height )
			frame.shape.clear ( );

		dicing_border_fit ( into, c );

	}

	dicing_steps ( into, places );

}

void workshop::dicing_steps ( play::cel_sheet& into, const stock::list < int32_t >& places ) {

	for ( int32_t c = into.clips.count ( ) - 1; c >= 0; c-- ) {

		stock::list < play::cel_step >& steps = into.clips [ c ].steps;

		for ( int32_t i = steps.count ( ) - 1; i >= 0; i-- ) {

			int32_t place = steps [ i ].frame < places.count ( ) ? places [ steps [ i ].frame ] : CEL_NONE;

			if ( place < 0 )
				steps.remove ( i );
			else
				steps [ i ].frame = place;

		}

		if ( steps.empty ( ) )
			into.clips.remove ( c );

	}

}

void workshop::dicing_names ( play::cel_sheet& into, const stock::text& stem ) {

	int32_t number = 1;
	stock::text start = stem.part ( 0, stock::min ( stem.size ( ), CEL_NAME_MOST - 8 ) );

	for ( int32_t c = 0; c < into.cells.count ( ); c++ ) {

		bool taken = true;

		if ( !play::cel_frame_at ( into, c ).name.empty ( ) )
			continue;

		while ( taken ) {

			stock::text name = stock::writer ( ).add ( start ).letter ( '_' ).number ( number++ ).take ( );
			uint32_t key = lathe::event_key ( name.get ( ) );

			taken = false;

			for ( const play::cel_frame& other : into.frames )
				taken = taken || other.key == key;

			into.frames [ c ].name = name;
			into.frames [ c ].key = key;

		}

	}

}

void workshop::dicing_scale ( action_context& at, const cels_edit& edit, const action_values& given, play::cel_sheet& into ) {

	const world::world& in = *at.doc->in;
	lathe::sprite_2d shown;
	int32_t tallest = 1;

	if ( cels_number ( given, "pixels", into.pixels ) || into.pixels > 0.0f || !world::cells_read ( in, edit.one, in.types.sprite_2d, shown ) )
		return;

	float high = stock::abs ( shown.size.y );

	for ( const play::cel_cell& cell : into.cells )
		tallest = stock::max ( tallest, cell.height );

	into.pixels = high > 0.0f ? stock::clamp ( static_cast < float > ( tallest ) / high, 0.001f, static_cast < float > ( CEL_PIXELS_MOST ) ) : static_cast < float > ( tallest );

}

void workshop::dicing_border_fit ( play::cel_sheet& into, int32_t cell ) {

	play::cel_frame& frame = into.frames [ cell ];
	const play::cel_cell& on = into.cells [ cell ];

	if ( frame.bordered && ( frame.border.x + frame.border.z > static_cast < float > ( on.width ) || frame.border.y + frame.border.w > static_cast < float > ( on.height ) ) ) {

		frame.bordered = false;
		frame.border = stock::vector4 ( );

	}

}

bool workshop::dicing_cut ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	image::picture plain;
	lathe::sprite_2d shown;
	play::cel_cell first;
	stock::list < play::cel_cell > cells;
	const char* way = given.get ( "way" );
	bool grid = way && stock::equal ( way, "grid" );
	const char* empty = given.get ( "empty" );

	if ( !cels_open ( at, given, edit, out ) || !dicing_picture ( at, edit, plain, out ) )
		return false;

	first.width = dicing_whole ( given, "width", DICING_SIDE );
	first.height = dicing_whole ( given, "height", first.width );

	bool fine = grid ? dicing_grid ( plain, first, dicing_whole ( given, "margin", 0 ), dicing_whole ( given, "spacing", 0 ), empty && stock::equal ( empty, "true" ), cells ) : dicing_gaps ( plain, dicing_whole ( given, "apart", DICING_APART ), dicing_whole ( given, "least", DICING_LEAST ), cells );

	if ( !fine || cells.empty ( ) ) {

		out.message = fine ? stock::text ( grid ? "no cell of that grid has anything in it" : "nothing in the picture is large enough for a cell" ) : stock::writer ( ).add ( "that makes more than " ).number ( CEL_CELLS_MOST ).add ( " cells" ).take ( );

		return false;

	}

	play::cel_sheet before = edit.made;

	if ( before.cells.empty ( ) ) {

		before.width = plain.width;
		before.height = plain.height;

	}

	edit.made.cells = stock::move ( cells );
	edit.made.width = plain.width;
	edit.made.height = plain.height;
	edit.made.columns = 1;
	edit.made.rows = 1;
	dicing_carry ( before, edit.made );
	world::cells_read ( *at.doc->in, edit.one, at.doc->in->types.sprite_2d, shown );
	dicing_names ( edit.made, stock::path_stem ( stock::text ( world::cells_text ( *at.doc->in, shown.picture ) ) ) );
	dicing_scale ( at, edit, given, edit.made );

	if ( !cels_store ( at, edit, "Cut cel sheet", out ) )
		return false;

	cels_show ( at, edit, "Cut cel sheet" );
	out.value = stock::writer ( ).number ( edit.made.cells.count ( ) ).take ( );
	out.message = stock::writer ( ).add ( "cut " ).number ( edit.made.cells.count ( ) ).add ( edit.made.cells.count ( ) == 1 ? " cell" : " cells" ).take ( );

	return true;

}

bool workshop::dicing_cell ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	image::picture plain;
	const char* asked = given.get ( "cell" );
	const char* name = given.get ( "name" );
	bool fresh = !asked || !asked [ 0 ];

	if ( !cels_open ( at, given, edit, out ) || !dicing_open ( at, edit, plain, out ) )
		return false;

	int32_t at_cell = fresh ? edit.made.cells.count ( ) : dicing_find ( edit.made, asked, out );

	if ( at_cell < 0 )
		return false;

	if ( fresh ) {

		if ( at_cell >= CEL_CELLS_MOST ) {

			out.message = stock::writer ( ).add ( "a cel sheet has at most " ).number ( CEL_CELLS_MOST ).add ( " cells" ).take ( );

			return false;

		}

		edit.made.cells.push ( { 0, 0, stock::min ( DICING_SIDE, plain.width ), stock::min ( DICING_SIDE, plain.height ) } );

	}

	play::cel_cell& cell = edit.made.cells [ at_cell ];
	const play::cel_cell old = cell;
	play::cel_frame& frame = play::cel_frame_at ( edit.made, at_cell );

	cell.x = dicing_whole ( given, "x", cell.x );
	cell.y = dicing_whole ( given, "y", cell.y );
	cell.width = dicing_whole ( given, "width", cell.width );
	cell.height = dicing_whole ( given, "height", cell.height );

	if ( cell.x + cell.width > plain.width || cell.y + cell.height > plain.height ) {

		out.message = stock::writer ( ).add ( "a cell lies inside the picture, which is " ).number ( plain.width ).add ( " x " ).number ( plain.height ).take ( );

		return false;

	}

	if ( old.width != cell.width || old.height != cell.height || old.x != cell.x || old.y != cell.y )
		frame.shape.clear ( );

	if ( given.has ( "name" ) ) {

		frame.name = stock::text ( name );
		frame.key = name [ 0 ] ? lathe::event_key ( name ) : 0;

	} else if ( fresh ) {

		frame.name = dicing_name ( edit.made, at_cell );
		frame.key = lathe::event_key ( frame.name.get ( ) );

	}

	dicing_border_fit ( edit.made, at_cell );
	dicing_scale ( at, edit, given, edit.made );

	if ( !cels_store ( at, edit, fresh ? "Add cel cell" : "Change cel cell", out ) )
		return false;

	cels_show ( at, edit, "Change cel cell" );
	out.value = stock::writer ( ).number ( at_cell ).take ( );
	out.message = stock::writer ( ).add ( fresh ? "made cell " : "changed cell " ).add ( dicing_name ( edit.made, at_cell ) ).take ( );

	return true;

}

bool workshop::dicing_border ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	image::picture plain;

	if ( !cels_open ( at, given, edit, out ) || !dicing_size ( at, edit, plain, out ) )
		return false;

	int32_t cell = dicing_find ( edit.made, given.get ( "cell" ), out );

	if ( cell < 0 )
		return false;

	play::cel_frame& frame = play::cel_frame_at ( edit.made, cell );
	const play::cel_cell on = play::cel_cell_at ( edit.made, cell );

	cels_number ( given, "left", frame.border.x );
	cels_number ( given, "bottom", frame.border.y );
	cels_number ( given, "right", frame.border.z );
	cels_number ( given, "top", frame.border.w );
	frame.bordered = frame.border.x + frame.border.y + frame.border.z + frame.border.w > 0.0f;

	if ( frame.border.x + frame.border.z > static_cast < float > ( on.width ) || frame.border.y + frame.border.w > static_cast < float > ( on.height ) ) {

		out.message = stock::writer ( ).add ( "a border fits inside its cell, which is " ).number ( on.width ).add ( " x " ).number ( on.height ).take ( );

		return false;

	}

	if ( !cels_store ( at, edit, "Set cel border", out ) )
		return false;

	cels_show ( at, edit, "Set cel border" );

	return true;

}

bool workshop::dicing_remove ( action_context& at, cels_edit& edit, const char* cell, action_result& out ) {

	int32_t gone = dicing_find ( edit.made, cell, out );
	int32_t count = play::cel_frame_count ( edit.made );
	stock::list < int32_t > places;
	image::picture plain;

	if ( gone < 0 || ( edit.made.cells.empty ( ) && !dicing_open ( at, edit, plain, out ) ) )
		return false;

	if ( count < 2 ) {

		out.message = stock::text ( "a cel sheet keeps at least one cell" );

		return false;

	}

	for ( int32_t i = 0; i < count; i++ )
		places.push ( i == gone ? CEL_NONE : i > gone ? i - 1 : i );

	edit.made.cells.remove ( gone );

	if ( gone < edit.made.frames.count ( ) )
		edit.made.frames.remove ( gone );

	dicing_steps ( edit.made, places );

	return true;

}

bool workshop::dicing_place ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	cels_edit edit;
	cels_edit placed;
	lathe::cels_2d held;
	lathe::sprite_2d shown;
	lathe::outline_2d outline;

	if ( !cels_open ( at, given, edit, out ) )
		return false;

	int32_t cell = dicing_find ( edit.made, given.get ( "cell" ), out );

	if ( cell < 0 || !world::cells_read ( in, edit.one, in.types.cels_2d, held ) )
		return false;

	if ( !world::cells_read ( in, edit.one, in.types.sprite_2d, shown ) ) {

		out.message = stock::text ( "the entity has no sprite_2d" );

		return false;

	}

	play::cel_frame& frame = play::cel_frame_at ( edit.made, cell );
	stock::text sheet = stock::text ( world::cells_text ( in, held.sheet ) );
	stock::text wears = stock::text ( world::cells_text ( in, held.wears ) );
	stock::text picture = stock::text ( world::cells_text ( in, shown.picture ) );
	stock::text normals = stock::text ( world::cells_text ( in, shown.normals ) );
	lathe::position_2d stands;

	if ( frame.name.empty ( ) ) {

		stock::text name = dicing_name ( edit.made, cell );

		frame.name = name;
		frame.key = lathe::event_key ( name.get ( ) );

		if ( !cels_store ( at, edit, "Place cel cell", out ) )
			return false;

	}

	world::cells_read ( in, edit.one, in.types.position_2d, stands );
	placed.id = journal_create ( *at.doc );

	entity_filler made ( *at.doc, placed.id );
	double x = rigging_number ( given, "x", static_cast < double > ( stands.value.x + stock::abs ( shown.size.x ) * 1.25f ) );
	double y = rigging_number ( given, "y", static_cast < double > ( stands.value.y ) );

	made.text ( "name.value", frame.name ).pair ( "position_2d.value", x, y ).text ( "sprite_2d.picture", picture ).pair ( "sprite_2d.size", stock::abs ( shown.size.x ), stock::abs ( shown.size.y ) ).truth ( "sprite_2d.smooth", shown.smooth );

	if ( !normals.empty ( ) )
		made.text ( "sprite_2d.normals", normals );

	made.text ( "cels_2d.sheet", sheet ).text ( "cels_2d.shows", frame.name );

	if ( !wears.empty ( ) )
		made.text ( "cels_2d.wears", wears );

	if ( edit.made.pixels > 0.0f ) {

		play::cel_cell on = play::cel_cell_at ( edit.made, cell );

		made.pair ( "sprite_2d.size", static_cast < float > ( on.width ) / edit.made.pixels, static_cast < float > ( on.height ) / edit.made.pixels );

	}

	if ( made.fine && !frame.shape.empty ( ) )
		made.fine = journal_set ( *at.doc, placed.id, "collider_2d.shape", "3" ) && contouring_write ( *at.doc, placed.id, outline );

	if ( made.fine && frame.bordered )
		made.fine = journal_add ( *at.doc, placed.id, "stretch_2d" );

	if ( !made.fine ) {

		out.message = at.doc->problem;

		return false;

	}

	placed.one = journal_entity ( *at.doc, placed.id );
	cels_show ( at, placed, "Place cel cell" );
	out.value = stock::writer ( ).letter ( '@' ).natural ( placed.id ).take ( );
	out.message = stock::writer ( ).add ( "placed " ).add ( frame.name ).take ( );

	return true;

}

uint64_t workshop::dicing_wearer ( const action_context& at, const stock::text& file ) {

	world::world& in = *at.doc->in;
	world::query_walk walk;
	world::query_chunk chunk;
	uint64_t found = 0;

	while ( world::query_each ( in, in.types.cels_2d, walk, chunk ) )
		for ( int32_t i = 0; i < chunk.count; i++ ) {

			lathe::cels_2d held;

			if ( !world::cells_read ( in, chunk.ids [ i ], in.types.cels_2d, held ) || !world::world_has ( in, chunk.ids [ i ], in.types.sprite_2d ) )
				continue;

			if ( !( stock::path_normalize ( browsing_place ( *at.game, stock::text ( world::cells_text ( in, held.sheet ) ) ) ) == file ) )
				continue;

			uint64_t id = world::scene_key ( in, chunk.ids [ i ] );

			if ( !at.selection.empty ( ) && at.selection.back ( ) == id )
				return id;

			found = found == 0 ? id : stock::min ( found, id );

		}

	return found;

}

bool workshop::dicing_beside ( const action_context& at, const stock::text& file, stock::text& picture, image::picture& out ) {

	const char* endings [ ] = { ".png", ".webp", ".jpg", ".jpeg", ".tga", ".bmp", ".qoi", ".psd" };
	stock::text root = browsing_root ( *at.game );
	stock::text stem = stock::path_join ( stock::path_parent ( file ), stock::path_stem ( file ) );

	for ( const char* one : endings ) {

		picture = browsing_within ( *at.game, stock::writer ( ).add ( stem ).add ( one ).take ( ).get ( ) );

		if ( contouring_load ( root, picture.get ( ), out ) && out.width > 0 && out.height > 0 )
			return true;

	}

	return false;

}

bool workshop::dicing_show ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = browsing_within ( *at.game, given.get ( "path" ) );
	stock::text file = stock::path_normalize ( browsing_place ( *at.game, path ) );
	stock::text name = stock::path_name ( path );
	stock::list < uint8_t > bytes;
	play::cel_sheet sheet;
	stock::text picture;
	image::picture plain;

	if ( !path.ends ( ".cels" ) || !stock::path_holds ( browsing_root ( *at.game ), file ) || os::file_load ( file, bytes ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "there is no cel sheet at " ).add ( path ).add ( " in the game's folder" ).take ( );

		return false;

	}

	if ( !play::cel_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), sheet, out.message ) )
		return false;

	uint64_t id = dicing_wearer ( at, file );

	out.message = stock::writer ( ).add ( "showing " ).add ( name ).take ( );

	if ( id == 0 ) {

		if ( at.playing ) {

			out.message = stock::writer ( ).add ( "no sprite of the scene uses " ).add ( name ).add ( "; stop the game to make one" ).take ( );

			return false;

		}

		if ( !dicing_beside ( at, file, picture, plain ) ) {

			out.message = stock::writer ( ).add ( "no sprite of the scene uses " ).add ( name ).add ( ", and there is no picture of that name beside it to make one with" ).take ( );

			return false;

		}

		cels_edit placed;
		play::cel_cell first = play::cel_cell_at ( sheet, 0 );
		float pixels = sheet.pixels > 0.0f ? sheet.pixels : static_cast < float > ( SHEETS_PIXELS );
		int32_t width = sheet.cells.empty ( ) ? stock::max ( plain.width / stock::max ( sheet.columns, 1 ), 1 ) : first.width;
		int32_t height = sheet.cells.empty ( ) ? stock::max ( plain.height / stock::max ( sheet.rows, 1 ), 1 ) : first.height;

		id = journal_create ( *at.doc );

		entity_filler made ( *at.doc, id );

		made.text ( "name.value", stock::path_stem ( path ) ).pair ( "position_2d.value", 0.0, 0.0 ).text ( "sprite_2d.picture", picture ).pair ( "sprite_2d.size", static_cast < float > ( width ) / pixels, static_cast < float > ( height ) / pixels ).text ( "cels_2d.sheet", path );

		if ( !made.fine ) {

			out.message = at.doc->problem;

			return false;

		}

		placed.id = id;
		placed.one = journal_entity ( *at.doc, id );
		cels_show ( at, placed, "Show cel sheet" );
		out.message = stock::writer ( ).add ( "made a sprite for " ).add ( name ).take ( );

	}

	at.selection.clear ( );
	at.selection.push ( id );

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::CELS ) );

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );

	return true;

}