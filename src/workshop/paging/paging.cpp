#include "workshop/paging/paging.h"
#include "workshop/docking/docking.h"
#include "workshop/journal/journal.h"
#include "workshop/machining/machining.h"
#include "workshop/rigging/rigging.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/placing/placing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::draft_kind workshop::paging_draft = {

	.noun = "page",
	.maker = "page_create",
	.component = "interface_page",
	.field = "interface_page.file",
	.size_most = PAGES_FILE_MOST

};

void workshop::paging_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The page in the game's folder, such as hud.page", .required = true };
	const argument_row which = { .name = "widget", .kind = argument_kind::NUMBER, .tip = "The widget, by its number in page_read", .required = true };
	const argument_row into = { .name = "into", .kind = argument_kind::NUMBER, .tip = "The widget that holds it; -1 is the page itself", .fallback = "-1" };
	const argument_row place = { .name = "at", .kind = argument_kind::NUMBER, .tip = "Its place among what the holder holds, from 0; last when left out" };
	const argument_row file = { .name = "file", .tip = "The picture or the page it shows" };

	const action_row rows [ ] = {

		{
			.name = "page_create",
			.title = "Create page",
			.description = "Writes a page of the game's interface to start from. With an entity it also gives that entity an interface page that shows it. Giving it to the entity is one step; the file stays.",
			.menu = "Component/Logic/Interface page",
			.keywords = "hud menu ui interface document layout widget canvas",
			.needs = editing,
			.run = paging_create,
			.arguments = {
				path,
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity that shows it, as @id; none makes only the file" }
			}
		},
		{
			.name = "panel_make",
			.title = "Create interface panel",
			.description = "Makes a surface in the 3D world that shows a page of the interface, flat or bent, and can be clicked while the game runs. It is selected and is one step.",
			.menu = "Entity/World/Interface panel",
			.keywords = "world space ui widget component screen monitor sign keypad terminal curved vr hud",
			.needs = editing,
			.run = paging_panel,
			.arguments = {
				{ .name = "file", .tip = "The page it shows, such as terminal.page" },
				{ .name = "curve", .kind = argument_kind::NUMBER, .tip = "How far it bends around whoever stands before it, in degrees", .fallback = "0", .least = -350.0, .most = 350.0 },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "1.5" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where toward the eye, in units", .fallback = "0" }
			}
		},
		{
			.name = "page_add",
			.title = "Add widget to page",
			.description = "Adds a widget to a page. It is one step to undo and gives the new widget's number.",
			.keywords = "ui interface widget button label panel",
			.needs = editing,
			.run = paging_add,
			.arguments = {
				path,
				{ .name = "kind", .tip = "column, row, panel, grid, scroller, list, screen, marker, tip, label, button, check, slider, picture, progress, prompt, space, part, rich, flow or menu", .required = true },
				into,
				place,
				{ .name = "words", .tip = "What a label, a button or a check says, or the action of a prompt" },
				file
			}
		},
		{
			.name = "page_set",
			.title = "Change widget of page",
			.description = "Changes one field of a widget, such as words, value, shown or width. page_read lists the fields that are set.",
			.keywords = "ui interface widget property bind",
			.needs = editing,
			.run = paging_set,
			.arguments = {
				path,
				which,
				{ .name = "field", .tip = "The field, as the page file names it", .required = true },
				{ .name = "value", .tip = "What it becomes; empty clears a text" }
			}
		},
		{
			.name = "page_place",
			.title = "Place widget of page",
			.description = "Moves a pinned widget away from its pin and sizes any widget, as one step. What is left out stays.",
			.keywords = "ui interface widget position size anchor drag",
			.needs = editing,
			.run = paging_place,
			.arguments = {
				path,
				which,
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Away from the pin, to the right" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Away from the pin, downward" },
				{ .name = "width", .kind = argument_kind::NUMBER, .tip = "In reference units; 0 fits what it holds" },
				{ .name = "height", .kind = argument_kind::NUMBER, .tip = "In reference units; 0 fits what it holds" }
			}
		},
		{
			.name = "page_move",
			.title = "Move widget of page",
			.description = "Moves a widget, with all it holds, into another holder or to another place in its own.",
			.keywords = "ui interface widget order parent",
			.needs = editing,
			.run = paging_move,
			.arguments = { path, which, into, place }
		},
		{
			.name = "page_copy",
			.title = "Copy widget of page",
			.description = "Puts a copy of a widget, with all it holds, right after it.",
			.keywords = "ui interface widget duplicate",
			.needs = editing,
			.run = paging_copy,
			.arguments = { path, which }
		},
		{
			.name = "page_wrap",
			.title = "Put widget in holder",
			.description = "Puts a new holder in the place of a widget and the widget inside it.",
			.keywords = "ui interface widget group panel row column",
			.needs = editing,
			.run = paging_wrap,
			.arguments = {
				path,
				which,
				{ .name = "kind", .tip = "column, row, panel, grid, scroller, screen, marker or tip", .required = true }
			}
		},
		{
			.name = "page_part",
			.title = "Turn widget into part",
			.description = "Writes a widget, with all it holds, to a page of its own and places that page here instead, so other pages can place it too. The new file stays when this is undone.",
			.keywords = "ui interface widget reusable component prefab",
			.needs = editing,
			.run = paging_part,
			.arguments = { path, which, { .name = "file", .tip = "The new page in the game's folder, such as slot.page", .required = true } }
		},
		{
			.name = "page_remove",
			.title = "Remove widget from page",
			.description = "Removes a widget and all it holds from a page.",
			.keywords = "ui interface widget delete",
			.needs = editing,
			.run = paging_remove,
			.arguments = { path, which }
		},
		{
			.name = "page_given",
			.title = "Set usual values of page",
			.description = "Changes the values a page uses for $ words when the page that places it gives none.",
			.keywords = "ui interface part parameter default",
			.needs = editing,
			.run = paging_given,
			.arguments = { path, { .name = "given", .tip = "Such as title=Bag; icon=bag" } }
		},
		{
			.name = "page_read",
			.title = "Read page",
			.description = "Lists the widgets of a page, one per line, each with its number and the fields that are set.",
			.keywords = "ui interface list outline",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = paging_read,
			.arguments = { path }
		},
		{
			.name = "page_edit",
			.title = "Edit page",
			.description = "Shows a page in the Page view, with one of its widgets selected.",
			.keywords = "ui interface designer open view",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = paging_show,
			.arguments = { path, { .name = "widget", .kind = argument_kind::NUMBER, .tip = "The widget to select", .fallback = "-1" } }
		}

	};

	actions_rows ( registry, rows );

}

bool workshop::paging_open ( const action_values& given, page_edit& out, stock::text& why ) {

	const char* path = given.get ( "path" );

	out = page_edit ( );
	out.path = stock::text ( path );

	return drafting_load ( paging_draft, path, out.before, why ) && play::pages_read ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::paging_keep ( action_context& at, page_edit& edit, const char* title, int32_t node, action_result& out ) {

	play::page_sheet checked;
	stock::text after;

	play::pages_settle ( edit.made );
	play::pages_write ( edit.made, after );

	if ( !play::pages_read ( after.get ( ), after.size ( ), checked, out.message ) || !drafting_store ( at, edit.path, edit.before, after, title, out ) )
		return false;

	play::pages_forget ( animation::shelf_full ( edit.path.get ( ) ) );

	if ( at.paging && at.paging->path == edit.path )
		at.paging->node = node;

	return true;

}

bool workshop::paging_which ( const page_edit& edit, const action_values& given, const char* name, bool top, int32_t& node, action_result& out ) {

	double wanted = rigging_number ( given, name, -1.0 );

	node = wanted >= 0.0 && wanted < static_cast < double > ( edit.made.nodes.count ( ) ) ? static_cast < int32_t > ( wanted ) : PAGING_NONE;

	if ( node >= 0 || ( top && wanted == -1.0 ) )
		return true;

	out.message = stock::writer ( ).add ( edit.path ).add ( " has " ).number ( edit.made.nodes.count ( ) ).add ( " widgets, numbered from 0; page_read lists them" ).take ( );

	return false;

}

int32_t workshop::paging_parent ( const play::page_sheet& of, int32_t node ) {

	for ( int32_t i = node - 1; i >= 0; i-- )
		if ( of.nodes [ i ].depth < of.nodes [ node ].depth )
			return i;

	return PAGING_NONE;

}

int32_t workshop::paging_rank ( const play::page_sheet& of, int32_t node ) {

	int32_t rank = 0;

	for ( int32_t i = paging_parent ( of, node ) + 1; i < node; i = of.nodes [ i ].end )
		rank++;

	return rank;

}

int32_t workshop::paging_count ( const play::page_sheet& of, int32_t parent ) {

	int32_t end = parent >= 0 ? of.nodes [ parent ].end : of.nodes.count ( );
	int32_t count = 0;

	for ( int32_t i = parent + 1; i < end; i = of.nodes [ i ].end )
		count++;

	return count;

}

void workshop::paging_cut ( play::page_sheet& of, int32_t node, stock::list < play::page_node >& out ) {

	int32_t count = of.nodes [ node ].end - node;

	for ( int32_t i = 0; i < count; i++ ) {

		out.push ( stock::move ( of.nodes [ node ] ) );
		of.nodes.remove ( node );

	}

	play::pages_settle ( of );

}

int32_t workshop::paging_insert ( play::page_sheet& into, int32_t parent, int32_t place, const stock::list < play::page_node >& from ) {

	int32_t end = parent >= 0 ? into.nodes [ parent ].end : into.nodes.count ( );
	int32_t at = parent + 1;
	int32_t depth = parent >= 0 ? into.nodes [ parent ].depth + 1 : 0;

	for ( int32_t i = 0; i < place && at < end; i++ )
		at = into.nodes [ at ].end;

	for ( int32_t i = 0; i < from.count ( ); i++ ) {

		play::page_node one = from [ i ];

		one.depth = one.depth - from [ 0 ].depth + depth;
		into.nodes.insert ( at + i, stock::move ( one ) );

	}

	play::pages_settle ( into );

	return at;

}

bool workshop::paging_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );
	play::page_sheet made;
	play::page_node panel;
	play::page_node label;
	stock::text written;

	if ( !drafting_free ( paging_draft, path, out ) )
		return false;

	if ( ( id && !one.valid ( ) ) || !stock::text ( path ).ends ( PAGES_EXTENSION ) ) {

		out.message = stock::text ( id && !one.valid ( ) ? "there is no entity with that id in the document" : "a page ends in .page" );

		return false;

	}

	panel.kind = play::page_kind::PANEL;
	panel.pinned = true;
	panel.move_x = 24.0f;
	panel.move_y = 24.0f;
	label.kind = play::page_kind::LABEL;
	label.depth = 1;
	label.words = stock::text ( "New page" );
	made.nodes.push ( stock::move ( panel ) );
	made.nodes.push ( stock::move ( label ) );
	play::pages_settle ( made );
	play::pages_write ( made, written );

	if ( !machining_write ( stock::text ( path ), written, out.message ) )
		return false;

	play::pages_forget ( animation::shelf_full ( path ) );

	if ( id && !drafting_give ( at, paging_draft, path, id, world::world_has ( *at.doc->in, one, at.doc->in->types.interface_page ), out ) )
		return false;

	out.value = stock::text ( path );
	out.message = stock::writer ( ).add ( "wrote " ).add ( path ).add ( "; page_edit shows it" ).take ( );

	return true;

}

bool workshop::paging_panel ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	const char* file = given.get ( "file" );
	const char* curve = given.get ( "curve" );
	bool named = file && file [ 0 ];
	uint64_t id = journal_create ( doc );
	bool fine = id != 0 && journal_set ( doc, id, "name.value", "\"Interface panel\"" ) && placing_at ( at, id, given.get ( "x" ), given.get ( "y" ), given.get ( "z" ) ) && journal_add ( doc, id, "interface_panel" ) && journal_add ( doc, id, "interface_page" );

	if ( fine && named )
		fine = journal_set ( doc, id, "interface_page.file", actions_quoted ( file ).get ( ) );

	if ( fine && curve && curve [ 0 ] )
		fine = journal_set ( doc, id, "interface_panel.curve", curve );

	if ( !fine ) {

		out.message = doc.problem;

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( id );
	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( named ? "it shows the page while the game runs and in the scene view" : "name a page in interface_page.file, or make one with page_create" );

	return true;

}

bool workshop::paging_add ( action_context& at, const action_values& given, action_result& out ) {

	page_edit edit;
	play::page_node made;
	stock::list < play::page_node > fresh;
	int32_t into = PAGING_NONE;

	if ( !paging_open ( given, edit, out.message ) || !paging_which ( edit, given, "into", true, into, out ) )
		return false;

	if ( !play::pages_kind_find ( given.get ( "kind" ), made.kind ) ) {

		out.message = stock::writer ( ).add ( "a page has no widget called " ).add ( given.get ( "kind" ) ).take ( );

		return false;

	}

	if ( into >= 0 && !play::pages_holds ( edit.made.nodes [ into ].kind ) ) {

		out.message = stock::writer ( ).add ( "a " ).add ( play::pages_kind_name ( edit.made.nodes [ into ].kind ) ).add ( " holds nothing" ).take ( );

		return false;

	}

	made.words = stock::text ( given.has ( "words" ) ? given.get ( "words" ) : "" );
	made.file = stock::text ( given.has ( "file" ) ? given.get ( "file" ) : "" );

	if ( made.words.empty ( ) && ( made.kind == play::page_kind::LABEL || made.kind == play::page_kind::RICH || made.kind == play::page_kind::BUTTON || made.kind == play::page_kind::CHECK ) )
		made.words = stock::text ( made.kind == play::page_kind::RICH ? "Words with [accent]style[/]" : made.kind == play::page_kind::LABEL ? "Words" : made.kind == play::page_kind::BUTTON ? "Button" : "Check" );

	if ( made.words.empty ( ) && made.kind == play::page_kind::PROMPT )
		made.words = stock::text ( "jump" );

	if ( made.kind == play::page_kind::PICTURE || made.kind == play::page_kind::GRID )
		made.width = made.height = 64.0f;

	if ( made.kind == play::page_kind::SCROLLER )
		made.height = 200.0f;

	if ( made.kind == play::page_kind::LIST ) {

		made.repeat = stock::text ( "10" );
		made.height = 32.0f;
		made.grow = 1.0f;

	}

	if ( made.kind == play::page_kind::SCREEN )
		made.name = stock::text ( "menu" );

	if ( made.kind == play::page_kind::SPACE )
		made.grow = 1.0f;

	if ( made.kind == play::page_kind::PROGRESS )
		made.width = 160.0f;

	fresh.push ( stock::move ( made ) );

	int32_t count = paging_count ( edit.made, into );
	int32_t place = static_cast < int32_t > ( stock::clamp ( rigging_number ( given, "at", static_cast < double > ( count ) ), 0.0, static_cast < double > ( count ) ) );
	int32_t node = paging_insert ( edit.made, into, place, fresh );

	if ( !paging_keep ( at, edit, "add widget to page", node, out ) )
		return false;

	out.value = stock::writer ( ).number ( node ).take ( );
	out.message = stock::writer ( ).add ( "added widget " ).number ( node ).add ( ", a " ).add ( given.get ( "kind" ) ).take ( );

	return true;

}

bool workshop::paging_set ( action_context& at, const action_values& given, action_result& out ) {

	page_edit edit;
	int32_t node = 0;
	int32_t field = play::pages_field_find ( given.get ( "field" ) );

	if ( !paging_open ( given, edit, out.message ) || !paging_which ( edit, given, "widget", false, node, out ) )
		return false;

	play::page_node& one = edit.made.nodes [ node ];

	if ( field < 0 || !play::pages_field_fits ( play::pages_field ( field ), one.kind ) ) {

		stock::writer said;

		said.add ( "a " ).add ( play::pages_kind_name ( one.kind ) ).add ( " has no " ).add ( given.get ( "field" ) ).add ( "; it has " );

		for ( int32_t i = 0, shown = 0; i < play::pages_field_count ( ); i++ )
			if ( play::pages_field_fits ( play::pages_field ( i ), one.kind ) )
				said.add ( shown++ ? ", " : "" ).add ( play::pages_field ( i ).name );

		out.message = said.take ( );

		return false;

	}

	if ( !play::pages_put ( one, play::pages_field ( field ), given.has ( "value" ) ? given.get ( "value" ) : "", out.message ) || !paging_keep ( at, edit, "change widget of page", node, out ) )
		return false;

	out.message = stock::writer ( ).add ( "changed " ).add ( play::pages_field ( field ).name ).add ( " of widget " ).number ( node ).take ( );

	return true;

}

bool workshop::paging_place ( action_context& at, const action_values& given, action_result& out ) {

	page_edit edit;
	int32_t node = 0;

	if ( !paging_open ( given, edit, out.message ) || !paging_which ( edit, given, "widget", false, node, out ) )
		return false;

	play::page_node& one = edit.made.nodes [ node ];
	const char* names [ 4 ] = { "x", "y", "width", "height" };
	float* values [ 4 ] = { &one.move_x, &one.move_y, &one.width, &one.height };

	if ( ( given.has ( "x" ) || given.has ( "y" ) ) && !one.pinned ) {

		out.message = stock::text ( "only a pinned widget has a place of its own; page_set field=pinned value=true pins it" );

		return false;

	}

	for ( int32_t i = 0; i < 4; i++ )
		*values [ i ] = static_cast < float > ( stock::clamp ( rigging_number ( given, names [ i ], static_cast < double > ( *values [ i ] ) ), i < 2 ? -100000.0 : 0.0, 100000.0 ) );

	if ( !paging_keep ( at, edit, "place widget of page", node, out ) )
		return false;

	out.message = stock::writer ( ).add ( "placed widget " ).number ( node ).take ( );

	return true;

}

bool workshop::paging_move ( action_context& at, const action_values& given, action_result& out ) {

	page_edit edit;
	stock::list < play::page_node > moved;
	int32_t node = 0;
	int32_t into = PAGING_NONE;

	if ( !paging_open ( given, edit, out.message ) || !paging_which ( edit, given, "widget", false, node, out ) || !paging_which ( edit, given, "into", true, into, out ) )
		return false;

	int32_t end = edit.made.nodes [ node ].end;

	if ( into >= 0 && ( !play::pages_holds ( edit.made.nodes [ into ].kind ) || ( into >= node && into < end ) ) ) {

		out.message = stock::text ( into >= node && into < end ? "a widget cannot go into itself" : "that widget holds nothing" );

		return false;

	}

	paging_cut ( edit.made, node, moved );
	into = into >= end ? into - moved.count ( ) : into;

	int32_t count = paging_count ( edit.made, into );
	int32_t place = static_cast < int32_t > ( stock::clamp ( rigging_number ( given, "at", static_cast < double > ( count ) ), 0.0, static_cast < double > ( count ) ) );
	int32_t now = paging_insert ( edit.made, into, place, moved );

	if ( !paging_keep ( at, edit, "move widget of page", now, out ) )
		return false;

	out.value = stock::writer ( ).number ( now ).take ( );
	out.message = stock::writer ( ).add ( "it is now widget " ).number ( now ).take ( );

	return true;

}

bool workshop::paging_copy ( action_context& at, const action_values& given, action_result& out ) {

	page_edit edit;
	stock::list < play::page_node > made;
	int32_t node = 0;

	if ( !paging_open ( given, edit, out.message ) || !paging_which ( edit, given, "widget", false, node, out ) )
		return false;

	for ( int32_t i = node; i < edit.made.nodes [ node ].end; i++ )
		made.push ( edit.made.nodes [ i ] );

	int32_t now = paging_insert ( edit.made, paging_parent ( edit.made, node ), paging_rank ( edit.made, node ) + 1, made );

	if ( !paging_keep ( at, edit, "copy widget of page", now, out ) )
		return false;

	out.value = stock::writer ( ).number ( now ).take ( );
	out.message = stock::writer ( ).add ( "the copy is widget " ).number ( now ).take ( );

	return true;

}

bool workshop::paging_wrap ( action_context& at, const action_values& given, action_result& out ) {

	page_edit edit;
	play::page_node holder;
	stock::list < play::page_node > moved;
	stock::list < play::page_node > fresh;
	int32_t node = 0;

	if ( !paging_open ( given, edit, out.message ) || !paging_which ( edit, given, "widget", false, node, out ) )
		return false;

	if ( !play::pages_kind_find ( given.get ( "kind" ), holder.kind ) || !play::pages_holds ( holder.kind ) || holder.kind == play::page_kind::LIST ) {

		out.message = stock::writer ( ).add ( "a widget cannot be put in a " ).add ( given.get ( "kind" ) ).take ( );

		return false;

	}

	int32_t parent = paging_parent ( edit.made, node );
	int32_t rank = paging_rank ( edit.made, node );

	if ( holder.kind == play::page_kind::SCREEN )
		holder.name = stock::text ( "menu" );

	if ( holder.kind == play::page_kind::GRID )
		holder.width = holder.height = 64.0f;

	fresh.push ( stock::move ( holder ) );
	paging_cut ( edit.made, node, moved );

	int32_t now = paging_insert ( edit.made, parent, rank, fresh );

	paging_insert ( edit.made, now, 0, moved );

	if ( !paging_keep ( at, edit, "put widget in holder", now, out ) )
		return false;

	out.value = stock::writer ( ).number ( now ).take ( );
	out.message = stock::writer ( ).add ( "the holder is widget " ).number ( now ).take ( );

	return true;

}

bool workshop::paging_part ( action_context& at, const action_values& given, action_result& out ) {

	page_edit edit;
	play::page_sheet part;
	play::page_node made;
	stock::list < play::page_node > moved;
	stock::list < play::page_node > fresh;
	stock::text written;
	const char* file = given.get ( "file" );
	int32_t node = 0;

	if ( !paging_open ( given, edit, out.message ) || !paging_which ( edit, given, "widget", false, node, out ) || !drafting_free ( paging_draft, file, out ) )
		return false;

	if ( !stock::text ( file ).ends ( PAGES_EXTENSION ) ) {

		out.message = stock::text ( "a page ends in .page" );

		return false;

	}

	int32_t parent = paging_parent ( edit.made, node );
	int32_t rank = paging_rank ( edit.made, node );

	paging_cut ( edit.made, node, moved );
	made.kind = play::page_kind::PART;
	made.file = stock::text ( file );
	made.about = moved [ 0 ].about;
	made.repeat = moved [ 0 ].repeat;
	made.shown = moved [ 0 ].shown;
	made.enabled = moved [ 0 ].enabled;
	made.view = moved [ 0 ].view;
	made.grow = moved [ 0 ].grow;
	moved [ 0 ].about = stock::text ( );
	moved [ 0 ].repeat = moved [ 0 ].kind == play::page_kind::LIST ? moved [ 0 ].repeat : stock::text ( );
	made.repeat = moved [ 0 ].kind == play::page_kind::LIST ? stock::text ( ) : made.repeat;
	moved [ 0 ].shown = stock::text ( );
	moved [ 0 ].enabled = stock::text ( );
	moved [ 0 ].view = 0;

	if ( moved [ 0 ].pinned ) {

		made.pinned = true;
		made.at_x = moved [ 0 ].at_x;
		made.at_y = moved [ 0 ].at_y;
		made.move_x = moved [ 0 ].move_x;
		made.move_y = moved [ 0 ].move_y;
		made.fill_x = moved [ 0 ].fill_x;
		made.fill_y = moved [ 0 ].fill_y;
		made.bleed = moved [ 0 ].bleed;
		moved [ 0 ].pinned = false;
		moved [ 0 ].fill_x = false;
		moved [ 0 ].fill_y = false;
		moved [ 0 ].bleed = false;

	}

	part.given = edit.made.given;
	paging_insert ( part, PAGING_NONE, 0, moved );
	play::pages_write ( part, written );
	fresh.push ( stock::move ( made ) );

	int32_t now = paging_insert ( edit.made, parent, rank, fresh );

	if ( !machining_write ( stock::text ( file ), written, out.message ) )
		return false;

	play::pages_forget ( animation::shelf_full ( file ) );

	if ( !paging_keep ( at, edit, "turn widget into part", now, out ) )
		return false;

	out.value = stock::text ( file );
	out.message = stock::writer ( ).add ( "wrote " ).add ( file ).add ( " and placed it as widget " ).number ( now ).take ( );

	return true;

}

bool workshop::paging_remove ( action_context& at, const action_values& given, action_result& out ) {

	page_edit edit;
	stock::list < play::page_node > gone;
	int32_t node = 0;

	if ( !paging_open ( given, edit, out.message ) || !paging_which ( edit, given, "widget", false, node, out ) )
		return false;

	int32_t parent = paging_parent ( edit.made, node );

	paging_cut ( edit.made, node, gone );

	if ( !paging_keep ( at, edit, "remove widget from page", parent, out ) )
		return false;

	out.message = stock::writer ( ).add ( "removed widget " ).number ( node ).take ( );

	return true;

}

bool workshop::paging_given ( action_context& at, const action_values& given, action_result& out ) {

	page_edit edit;

	if ( !paging_open ( given, edit, out.message ) )
		return false;

	edit.made.given = stock::text ( given.has ( "given" ) ? given.get ( "given" ) : "" );

	if ( !paging_keep ( at, edit, "set usual values of page", PAGING_NONE, out ) )
		return false;

	out.message = stock::text ( "changed the usual values" );

	return true;

}

bool workshop::paging_read ( action_context&, const action_values& given, action_result& out ) {

	page_edit edit;
	const play::page_node plain;
	stock::writer lines;

	if ( !paging_open ( given, edit, out.message ) )
		return false;

	if ( !edit.made.given.empty ( ) )
		lines.add ( "given " ).add ( edit.made.given ).letter ( '\n' );

	for ( int32_t i = 0; i < edit.made.nodes.count ( ); i++ ) {

		const play::page_node& one = edit.made.nodes [ i ];

		lines.repeat ( ' ', one.depth * 2 ).number ( i ).letter ( ' ' ).add ( play::pages_kind_name ( one.kind ) );

		for ( int32_t f = 0; f < play::pages_field_count ( ); f++ ) {

			const play::page_field& field = play::pages_field ( f );

			if ( play::pages_field_fits ( field, one.kind ) && !( play::pages_said ( one, field ) == play::pages_said ( plain, field ) ) )
				lines.letter ( ' ' ).add ( field.name ).letter ( '=' ).add ( actions_quoted ( play::pages_said ( one, field ) ) );

		}

		lines.letter ( '\n' );

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( edit.made.nodes.count ( ) ).add ( edit.made.nodes.count ( ) == 1 ? " widget" : " widgets" ).take ( );

	return true;

}

bool workshop::paging_show ( action_context& at, const action_values& given, action_result& out ) {

	page_edit edit;

	if ( !at.paging ) {

		out.message = stock::text ( "there is no Page view here" );

		return false;

	}

	if ( !paging_open ( given, edit, out.message ) )
		return false;

	at.paging->path = edit.path;
	at.paging->grip = paging_grip::NONE;
	at.paging->node = static_cast < int32_t > ( stock::clamp ( rigging_number ( given, "widget", -1.0 ), -1.0, static_cast < double > ( edit.made.nodes.count ( ) - 1 ) ) );

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::PAGE ) );

	out.message = stock::writer ( ).add ( "editing " ).add ( edit.path ).take ( );

	return true;

}