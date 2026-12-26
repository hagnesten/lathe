#include "play/pages/pages.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/packs/mounting/mounting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

constinit play::page_hold play::pages_now;

constexpr const char* pages_kinds [ ] = { "column", "row", "panel", "grid", "scroller", "list", "screen", "marker", "tip", "label", "button", "check", "slider", "picture", "progress", "prompt", "space", "part", "rich", "flow", "menu" };

constexpr play::page_field pages_fields [ ] = {

	{ .name = "name", .title = "Name", .tip = "What it is called in the outline and by game code", .sort = play::page_sort::WORDS, .kinds = 0x1fffffu, .words = &play::page_node::name },
	{ .name = "words", .title = "Words", .tip = "What it says; {health.now} puts a value in, and #menu.play takes a line of the string tables. Rich text takes [accent]styled words[/], [icon coin.png], [prompt jump] and [link shop]a link[/]", .sort = play::page_sort::WORDS, .kinds = 0x40e00u, .words = &play::page_node::words },
	{ .name = "file", .title = "File", .tip = "The picture, or the page to place here; may hold values, as in icons/{$icon}.png", .sort = play::page_sort::FILE, .kinds = 0x22000u, .words = &play::page_node::file },
	{ .name = "action", .title = "Action", .tip = "The input action whose key it shows", .sort = play::page_sort::WORDS, .kinds = 0x8000u, .words = &play::page_node::words },
	{ .name = "value", .title = "Value", .tip = "What it shows: health.now / health.most, or choice.volume for a setting the player changes here", .sort = play::page_sort::WORDS, .kinds = 0x5800u, .words = &play::page_node::value },
	{ .name = "least", .title = "Least", .tip = "The value at the left end", .sort = play::page_sort::WORDS, .kinds = 0x5000u, .words = &play::page_node::least },
	{ .name = "most", .title = "Most", .tip = "The value at the right end; 1 when empty", .sort = play::page_sort::WORDS, .kinds = 0x5000u, .words = &play::page_node::most },
	{ .name = "press", .title = "Press", .tip = "The input action a click presses; empty on rich text presses the action a link is named after", .sort = play::page_sort::WORDS, .kinds = 0x41c00u, .words = &play::page_node::press },
	{ .name = "opens", .title = "Opens", .tip = "The screen a click opens", .sort = play::page_sort::WORDS, .kinds = 0x400u, .words = &play::page_node::opens },
	{ .name = "closes", .title = "Closes", .tip = "On closes the top screen with a click", .sort = play::page_sort::SWITCH, .kinds = 0x400u, .on = &play::page_node::closes },
	{ .name = "given", .title = "Given", .tip = "Values for the page placed here, as title=Bag; icon=bag", .sort = play::page_sort::WORDS, .kinds = 0x20000u, .words = &play::page_node::given },
	{ .name = "about", .title = "About", .tip = "Whose values it shows: a field that holds an entity, such as party.leader", .sort = play::page_sort::WORDS, .kinds = 0x1fffffu, .words = &play::page_node::about },
	{ .name = "repeat", .title = "Repeat", .tip = "How many times it is there, as a number or a value, or every enemy for each entity with that component", .sort = play::page_sort::WORDS, .kinds = 0x1fffffu, .words = &play::page_node::repeat },
	{ .name = "shown", .title = "Shown when", .tip = "It is there only while this holds, such as health.now < 20", .sort = play::page_sort::WORDS, .kinds = 0x1fffffu, .words = &play::page_node::shown },
	{ .name = "enabled", .title = "Works when", .tip = "It can be used only while this holds", .sort = play::page_sort::WORDS, .kinds = 0x1fffffu, .words = &play::page_node::enabled },
	{ .name = "view", .title = "Screens", .tip = "Every screen, or only wide or tall ones", .sort = play::page_sort::CHOICE, .kinds = 0x1fffffu, .choice = &play::page_node::view, .names = { "every", "wide", "tall" } },
	{ .name = "tip", .title = "Tip", .tip = "Words beside it while the pointer or the focus rests on it", .sort = play::page_sort::WORDS, .kinds = 0xcfe3fu, .words = &play::page_node::tip },
	{ .name = "style", .title = "Style", .tip = "A class of the style sheet", .sort = play::page_sort::WORDS, .kinds = 0x1effffu, .words = &play::page_node::style },
	{ .name = "width", .title = "Width", .tip = "In reference units; 0 fits what it holds", .sort = play::page_sort::NUMBER, .kinds = 0xcfe3fu, .number = &play::page_node::width },
	{ .name = "height", .title = "Height", .tip = "In reference units; 0 fits what it holds. For a list the height of one row", .sort = play::page_sort::NUMBER, .kinds = 0xcfe3fu, .number = &play::page_node::height },
	{ .name = "grow", .title = "Grow", .tip = "Its share of the room that is left", .sort = play::page_sort::NUMBER, .kinds = 0xffe3fu, .number = &play::page_node::grow },
	{ .name = "columns", .title = "Columns", .tip = "How many side by side; 0 fits as many as there is room for", .sort = play::page_sort::NUMBER, .kinds = 0x28u, .number = &play::page_node::columns },
	{ .name = "gap", .title = "Gap", .tip = "Between what it holds; -1 leaves it to the style", .sort = play::page_sort::NUMBER, .kinds = 0x1801ffu, .number = &play::page_node::gap },
	{ .name = "padding", .title = "Padding", .tip = "Around what it holds; -1 leaves it to the style", .sort = play::page_sort::NUMBER, .kinds = 0x1801ffu, .number = &play::page_node::padding },
	{ .name = "align", .title = "Align", .tip = "Where what it holds lies across its direction", .sort = play::page_sort::CHOICE, .kinds = 0x1801ffu, .choice = &play::page_node::align, .names = { "style", "start", "center", "end", "stretch" } },
	{ .name = "pinned", .title = "Pinned", .tip = "On pins it to a point of the holder instead of placing it in line", .sort = play::page_sort::SWITCH, .kinds = 0xcfe3fu, .on = &play::page_node::pinned },
	{ .name = "at_x", .title = "Pin across", .tip = "0 is the left edge, 1 the right", .sort = play::page_sort::NUMBER, .kinds = 0xcfe3fu, .number = &play::page_node::at_x },
	{ .name = "at_y", .title = "Pin down", .tip = "0 is the top edge, 1 the bottom", .sort = play::page_sort::NUMBER, .kinds = 0xcfe3fu, .number = &play::page_node::at_y },
	{ .name = "move_x", .title = "Move across", .tip = "Away from the pin, to the right", .sort = play::page_sort::NUMBER, .kinds = 0xcfe3fu, .number = &play::page_node::move_x },
	{ .name = "move_y", .title = "Move down", .tip = "Away from the pin, downward", .sort = play::page_sort::NUMBER, .kinds = 0xcfe3fu, .number = &play::page_node::move_y },
	{ .name = "fill_x", .title = "Fill across", .tip = "On makes it as wide as its holder", .sort = play::page_sort::SWITCH, .kinds = 0xcfe3fu, .on = &play::page_node::fill_x },
	{ .name = "fill_y", .title = "Fill down", .tip = "On makes it as high as its holder", .sort = play::page_sort::SWITCH, .kinds = 0xcfe3fu, .on = &play::page_node::fill_y },
	{ .name = "bleed", .title = "To the edges", .tip = "On lets it reach past the safe area", .sort = play::page_sort::SWITCH, .kinds = 0xcfe3fu, .on = &play::page_node::bleed },
	{ .name = "lift", .title = "Lift", .tip = "Meters above the entity", .sort = play::page_sort::NUMBER, .kinds = 0x80u, .number = &play::page_node::lift },
	{ .name = "edge", .title = "Edge", .tip = "On keeps it at the edge of the screen when the entity is out of view", .sort = play::page_sort::SWITCH, .kinds = 0x80u, .on = &play::page_node::edge }

};

const char* play::pages_kind_name ( page_kind kind ) {

	int32_t at = static_cast < int32_t > ( kind );

	return at >= 0 && at < static_cast < int32_t > ( page_kind::COUNT ) ? pages_kinds [ at ] : "";

}

bool play::pages_kind_find ( const char* name, page_kind& out ) {

	for ( int32_t i = 0; name && i < static_cast < int32_t > ( page_kind::COUNT ); i++ ) {

		if ( !stock::equal ( name, pages_kinds [ i ] ) )
			continue;

		out = static_cast < page_kind > ( i );

		return true;

	}

	return false;

}

bool play::pages_holds ( page_kind kind ) {

	return kind <= page_kind::TIP || kind == page_kind::FLOW || kind == page_kind::MENU;

}

int32_t play::pages_field_count ( ) {

	return static_cast < int32_t > ( sizeof ( pages_fields ) / sizeof ( pages_fields [ 0 ] ) );

}

const play::page_field& play::pages_field ( int32_t index ) {

	return pages_fields [ index ];

}

int32_t play::pages_field_find ( const char* name ) {

	for ( int32_t i = 0; name && i < pages_field_count ( ); i++ )
		if ( stock::equal ( name, pages_fields [ i ].name ) )
			return i;

	return -1;

}

bool play::pages_field_fits ( const page_field& field, page_kind kind ) {

	return ( field.kinds >> static_cast < int32_t > ( kind ) ) & 1u;

}

bool play::pages_put ( page_node& into, const page_field& field, const char* word, stock::text& why ) {

	float value = 0.0f;

	if ( field.words ) {

		into.*field.words = stock::text ( word );

		return true;

	}

	if ( field.on && ( stock::equal ( word, "true" ) || stock::equal ( word, "false" ) ) ) {

		into.*field.on = stock::equal ( word, "true" );

		return true;

	}

	for ( int32_t i = 0; field.choice && field.names [ i ]; i++ ) {

		if ( !stock::equal ( word, field.names [ i ] ) )
			continue;

		into.*field.choice = i;

		return true;

	}

	if ( field.number && stock::scan_real ( word, stock::length ( word ), value ).fine && stock::is_finite ( value ) ) {

		into.*field.number = value;

		return true;

	}

	stock::writer said;

	said.add ( field.name ).add ( field.number ? " takes a number" : field.on ? " is true or false" : " is one of " );

	for ( int32_t i = 0; field.choice && field.names [ i ]; i++ )
		said.add ( i ? ", " : "" ).add ( field.names [ i ] );

	why = said.take ( );

	return false;

}

stock::text play::pages_said ( const page_node& from, const page_field& field ) {

	if ( field.words )
		return from.*field.words;

	if ( field.number )
		return stock::writer ( ).real ( from.*field.number ).take ( );

	return stock::text ( field.on ? ( from.*field.on ? "true" : "false" ) : field.names [ from.*field.choice ] );

}

void play::pages_settle ( page_sheet& of ) {

	int32_t count = of.nodes.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t end = i + 1;

		while ( end < count && of.nodes [ end ].depth > of.nodes [ i ].depth )
			end++;

		of.nodes [ i ].end = end;

	}

}

bool play::pages_read ( const char* letters, int32_t size, page_sheet& out, stock::text& why ) {

	stock::json_document json;

	out = page_sheet ( );

	if ( size > PAGES_FILE_MOST || !stock::json_read ( letters, size, json ) ) {

		why = stock::text ( size > PAGES_FILE_MOST ? "a page is at most 1 MB" : "the page is not JSON" );

		return false;

	}

	const char* given = stock::json_text_of ( json, stock::json_member ( json, 0, "given" ) );
	int32_t holds = stock::json_member ( json, 0, "page" );

	out.given = stock::text ( given ? given : "" );

	if ( stock::json_kind_of ( json, holds ) != stock::json_kind::LIST ) {

		why = stock::text ( "the file has no list named page" );

		return false;

	}

	for ( int32_t i = 0; stock::json_item ( json, holds, i ) >= 0; i++ )
		if ( !pages_read_node ( json, stock::json_item ( json, holds, i ), 0, out, why ) )
			return false;

	pages_settle ( out );

	return true;

}

bool play::pages_read_node ( const stock::json_document& json, int32_t node, int32_t depth, page_sheet& into, stock::text& why ) {

	const char* kind = stock::json_text_of ( json, stock::json_member ( json, node, "kind" ) );
	page_node made;

	if ( depth >= PAGES_DEPTH_MOST || into.nodes.count ( ) >= PAGES_NODES_MOST ) {

		why = stock::text ( depth >= PAGES_DEPTH_MOST ? "a page is at most 32 widgets deep" : "a page has at most 2048 widgets" );

		return false;

	}

	if ( !pages_kind_find ( kind, made.kind ) ) {

		why = stock::writer ( ).add ( "widget " ).number ( into.nodes.count ( ) ).add ( " has a kind that is not known: " ).add ( kind ? kind : "none" ).take ( );

		return false;

	}

	made.depth = depth;

	for ( const page_field& field : pages_fields ) {

		int32_t at = pages_field_fits ( field, made.kind ) ? stock::json_member ( json, node, field.name ) : JSON_NO_NODE;

		if ( at < 0 )
			continue;

		if ( field.number ) {

			float value = static_cast < float > ( stock::json_number_of ( json, at, static_cast < double > ( made.*field.number ) ) );

			made.*field.number = stock::is_finite ( value ) ? value : made.*field.number;

			continue;

		}

		if ( field.on ) {

			made.*field.on = stock::json_truth_of ( json, at, made.*field.on );

			continue;

		}

		const char* word = stock::json_text_of ( json, at );

		if ( !word || !pages_put ( made, field, word, why ) ) {

			why = stock::writer ( ).add ( "widget " ).number ( into.nodes.count ( ) ).add ( ": " ).add ( word ? why.get ( ) : field.name ).add ( word ? "" : " is not text" ).take ( );

			return false;

		}

	}

	int32_t holds = stock::json_member ( json, node, "holds" );
	bool open = pages_holds ( made.kind );

	into.nodes.push ( stock::move ( made ) );

	for ( int32_t i = 0; open && stock::json_item ( json, holds, i ) >= 0; i++ )
		if ( !pages_read_node ( json, stock::json_item ( json, holds, i ), depth + 1, into, why ) )
			return false;

	return true;

}

void play::pages_write ( const page_sheet& from, stock::text& out ) {

	stock::json_writer to;

	to.pretty = true;
	stock::json_begin_object ( to );

	if ( !from.given.empty ( ) ) {

		stock::json_key ( to, "given" );
		stock::json_write_text ( to, from.given.get ( ) );

	}

	stock::json_key ( to, "page" );
	stock::json_begin_list ( to );

	for ( int32_t i = 0; i < from.nodes.count ( ); i = from.nodes [ i ].end )
		pages_write_node ( from, i, to );

	stock::json_end ( to );
	stock::json_end ( to );
	out = to.out.take ( );

}

void play::pages_write_node ( const page_sheet& from, int32_t node, stock::json_writer& to ) {

	const page_node& one = from.nodes [ node ];
	const page_node plain;

	stock::json_begin_object ( to );
	stock::json_key ( to, "kind" );
	stock::json_write_text ( to, pages_kind_name ( one.kind ) );

	for ( const page_field& field : pages_fields ) {

		if ( !pages_field_fits ( field, one.kind ) )
			continue;

		if ( field.number && one.*field.number != plain.*field.number ) {

			stock::json_key ( to, field.name );
			stock::json_write_number ( to, static_cast < double > ( one.*field.number ) );

		} else if ( field.on && one.*field.on ) {

			stock::json_key ( to, field.name );
			stock::json_write_truth ( to, true );

		} else if ( ( field.words && !( one.*field.words ).empty ( ) ) || ( field.choice && one.*field.choice != 0 ) ) {

			stock::json_key ( to, field.name );
			stock::json_write_text ( to, pages_said ( one, field ).get ( ) );

		}

	}

	if ( one.end > node + 1 ) {

		stock::json_key ( to, "holds" );
		stock::json_begin_list ( to );

		for ( int32_t i = node + 1; i < one.end; i = from.nodes [ i ].end )
			pages_write_node ( from, i, to );

		stock::json_end ( to );

	}

	stock::json_end ( to );

}

play::page_file* play::pages_find ( const char* path ) {

	if ( !path || !path [ 0 ] )
		return nullptr;

	stock::text full = animation::shelf_full ( path );
	stock::spin_hold held ( pages_now.guard );

	if ( !pages_now.open )
		pages_now.open = stock::create < page_shelf > ( stock::memory_tag::ASSETS );

	for ( page_file* one : pages_now.open->files )
		if ( one->full == full )
			return one;

	page_file* made = stock::create < page_file > ( stock::memory_tag::ASSETS );
	stock::list < uint8_t > bytes;

	made->full = full;
	made->path = stock::text ( path );

	if ( content::mounting_fetch ( full, "a page", PAGES_FILE_MOST, bytes, made->problem ) && !pages_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made->made, made->problem ) )
		made->problem = stock::writer ( ).add ( path ).add ( ": " ).add ( made->problem ).take ( );

	if ( !made->problem.empty ( ) )
		made->made = page_sheet ( );

	pages_now.open->files.push ( made );

	return made;

}

void play::pages_forget ( const stock::text& full ) {

	stock::spin_hold held ( pages_now.guard );

	for ( int32_t i = 0; pages_now.open && i < pages_now.open->files.count ( ); i++ ) {

		if ( !( pages_now.open->files [ i ]->full == full ) )
			continue;

		stock::destroy ( pages_now.open->files [ i ] );
		pages_now.open->files.remove_fast ( i );
		i--;

	}

}

void play::pages_close ( ) {

	stock::spin_hold held ( pages_now.guard );

	if ( !pages_now.open )
		return;

	for ( page_file* one : pages_now.open->files )
		stock::destroy ( one );

	stock::destroy ( pages_now.open );
	pages_now.open = nullptr;

}

void play::pages_say ( page_file& of, const stock::text& words ) {

	stock::spin_hold held ( pages_now.guard );

	for ( const stock::text& one : of.told )
		if ( one == words )
			return;

	of.told.push ( words );

	if ( pages_now.open )
		pages_now.open->waiting.push ( stock::writer ( ).add ( of.path ).add ( ": " ).add ( words ).take ( ) );

}

bool play::pages_waiting ( stock::list < stock::text >& out ) {

	stock::spin_hold held ( pages_now.guard );

	if ( !pages_now.open )
		return false;

	for ( page_file* one : pages_now.open->files ) {

		if ( one->said || one->problem.empty ( ) )
			continue;

		one->said = true;
		out.push ( one->problem );

	}

	for ( stock::text& one : pages_now.open->waiting )
		out.push ( stock::move ( one ) );

	pages_now.open->waiting.clear ( );

	return !out.empty ( );

}