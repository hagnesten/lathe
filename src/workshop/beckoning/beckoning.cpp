#include "workshop/beckoning/beckoning.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/browsing/browsing.h"
#include "workshop/handling/handling.h"
#include "workshop/journal/journal.h"

void workshop::beckoning_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "link_open",
			.title = "Open link",
			.shape = gui::glyph::LINK,
			.description = "Follows a lathe: link: shows a file, goes to an entity, or asks in the window before it runs an action or opens another scene.",
			.keywords = "lathe url address follow go",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = beckoning_open,
			.arguments = { { .name = "link", .tip = "The link, such as lathe:file/scenes/yard.scene", .required = true } }
		},
		{
			.name = "link_copy",
			.title = "Copy link",
			.shape = gui::glyph::LINK,
			.description = "Copies a lathe: link to a file, an action or the selected entity, for notes, documents and messages.",
			.keywords = "lathe url address share",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = beckoning_copy,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity; the selected one when nothing is given" },
				{ .name = "path", .tip = "A file of the game instead" },
				{ .name = "line", .tip = "An action instead, with what it is given" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::beckoning_plain ( char letter ) {

	return ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || ( letter >= '0' && letter <= '9' ) || letter == '/' || letter == '.' || letter == '-' || letter == '_';

}

stock::text workshop::beckoning_write ( const char* kind, const stock::text& words ) {

	stock::writer out;

	out.add ( BECKONING_HEAD ).add ( kind ).letter ( '/' );

	for ( int32_t i = 0; i < words.size ( ); i++ ) {

		if ( beckoning_plain ( words [ i ] ) )
			out.letter ( words [ i ] );
		else
			out.letter ( '%' ).hex ( static_cast < uint8_t > ( words [ i ] ), 2 );

	}

	return out.take ( );

}

bool workshop::beckoning_read ( const stock::text& link, lead& out, stock::text& why ) {

	stock::writer plain;
	int32_t size = link.size ( );

	why = stock::text ( "that is not a lathe: link; they start with lathe:file/, lathe:entity/ or lathe:do/" );

	if ( size > BECKONING_MOST || !link.starts ( BECKONING_HEAD ) )
		return false;

	for ( int32_t i = BECKONING_HEAD_SIZE; i < size; i++ ) {

		int32_t letter = static_cast < uint8_t > ( link [ i ] );

		if ( letter == '%' ) {

			int32_t high = i + 2 < size ? stock::scan_hex_digit ( link [ i + 1 ] ) : -1;
			int32_t low = i + 2 < size ? stock::scan_hex_digit ( link [ i + 2 ] ) : -1;

			if ( high < 0 || low < 0 )
				return false;

			letter = high * 16 + low;
			i += 2;

		}

		if ( letter < 32 || letter == 127 )
			return false;

		plain.letter ( static_cast < char > ( letter ) );

	}

	stock::text whole = plain.take ( );
	int32_t slash = whole.find ( "/" );

	if ( slash < 0 || slash + 1 >= whole.size ( ) )
		return false;

	stock::text kind = whole.part ( 0, slash );

	out = lead ( );
	out.words = whole.part ( slash + 1, whole.size ( ) - slash - 1 );

	if ( kind == "file" )
		out.kind = lead_kind::FILE;
	else if ( kind == "do" )
		out.kind = lead_kind::RUN;
	else if ( kind == "entity" )
		out.kind = lead_kind::ENTITY;
	else
		return false;

	if ( out.kind != lead_kind::ENTITY )
		return true;

	int32_t next = out.words.find ( "/" );

	out.id = actions_id ( out.words.part ( 0, next < 0 ? out.words.size ( ) : next ).get ( ) );
	out.words = next < 0 ? stock::text ( ) : out.words.part ( next + 1, out.words.size ( ) - next - 1 );

	return out.id != 0;

}

stock::text workshop::beckoning_within ( const stock::text& words ) {

	int32_t from = words.find ( BECKONING_HEAD );
	int32_t end = from + BECKONING_HEAD_SIZE;
	lead read;
	stock::text why;

	if ( from < 0 )
		return stock::text ( );

	while ( end < words.size ( ) && ( beckoning_plain ( words [ end ] ) || words [ end ] == '%' ) )
		end++;

	while ( end > from && words [ end - 1 ] == '.' )
		end--;

	stock::text link = words.part ( from, end - from );

	return beckoning_read ( link, read, why ) ? link : stock::text ( );

}

bool workshop::beckoning_file ( const action_context& at, const stock::text& named, stock::text& path, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );
	stock::text inside;

	path = stock::path_under ( root, named );

	if ( stock::path_is_absolute ( named ) || named.find ( ":" ) >= 0 || !stock::path_within ( path, root, inside ) ) {

		why = stock::text ( "the link leads outside the game's folder" );

		return false;

	}

	if ( os::file_exists ( path ) )
		return true;

	why = stock::writer ( ).add ( "the game has no file " ).add ( named ).take ( );

	return false;

}

stock::text workshop::beckoning_name ( const action_context& at, const stock::text& path ) {

	stock::text root = browsing_root ( *at.game );
	stock::text inside;

	return !path.empty ( ) && stock::path_within ( stock::path_under ( root, path ), root, inside ) ? inside : stock::text ( );

}

bool workshop::beckoning_open ( action_context& at, const action_values& given, action_result& out ) {

	lead read;
	stock::text path;

	if ( !at.leads ) {

		out.message = stock::text ( "links open in the editor's window" );

		return false;

	}

	if ( !beckoning_read ( stock::text ( given.get ( "link" ) ), read, out.message ) )
		return false;

	if ( read.kind == lead_kind::RUN ) {

		stock::text name;
		action_values parsed;

		if ( !actions_parse ( read.words.get ( ), name, parsed, out.message ) )
			return false;

		const action_definition* one = at.registry ? actions_find ( *at.registry, name.get ( ) ) : nullptr;

		if ( !one || one->run == beckoning_open ) {

			out.message = stock::writer ( ).add ( "there is no action named " ).add ( name ).add ( " a link can run" ).take ( );

			return false;

		}

		*at.leads = lead_state ( );
		at.leads->asks = lead_kind::RUN;
		at.leads->line = read.words;
		at.leads->shown = one->title;
		out.message = stock::writer ( ).add ( "the window asks before it runs " ).add ( one->title ).take ( );

		return true;

	}

	if ( !read.words.empty ( ) && !beckoning_file ( at, read.words, path, out.message ) )
		return false;

	if ( read.kind == lead_kind::FILE ) {

		*at.leads = lead_state ( );
		at.leads->asks = lead_kind::FILE;
		at.leads->line = path;
		out.message = stock::writer ( ).add ( "showing " ).add ( read.words ).take ( );

		return true;

	}

	stock::text open = at.doc ? beckoning_name ( at, at.doc->name ) : stock::text ( );

	if ( !path.empty ( ) && !( open == beckoning_name ( at, path ) ) ) {

		*at.leads = lead_state ( );
		at.leads->asks = lead_kind::ENTITY;
		at.leads->line = path;
		at.leads->shown = read.words;
		at.leads->scene = beckoning_name ( at, path );
		at.leads->id = read.id;
		out.message = stock::writer ( ).add ( "the window asks before it opens " ).add ( read.words ).take ( );

		return true;

	}

	if ( !at.doc || !journal_entity ( *at.doc, read.id ).valid ( ) ) {

		out.message = stock::text ( "the scene has no such entity" );

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( read.id );

	if ( at.handles )
		at.handles->frame = true;

	out.message = stock::text ( "went to the entity" );

	return true;

}

bool workshop::beckoning_copy ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = given.has ( "id" ) ? actions_id ( given.get ( "id" ) ) : at.selection.empty ( ) ? 0 : at.selection [ 0 ];

	if ( given.has ( "line" ) ) {

		stock::text name;
		action_values parsed;

		if ( !actions_parse ( given.get ( "line" ), name, parsed, out.message ) )
			return false;

		out.value = beckoning_write ( "do", stock::text ( given.get ( "line" ) ) );

	} else if ( given.has ( "path" ) ) {

		stock::text named = beckoning_name ( at, stock::text ( given.get ( "path" ) ) );

		if ( named.empty ( ) ) {

			out.message = stock::text ( "that file is not in the game's folder" );

			return false;

		}

		out.value = beckoning_write ( "file", named );

	} else {

		if ( !at.doc || !journal_entity ( *at.doc, id ).valid ( ) ) {

			out.message = stock::text ( "pick an entity first, or give a path or a line" );

			return false;

		}

		stock::text scene = beckoning_name ( at, at.doc->name );
		stock::writer words;

		words.natural ( id );

		if ( !scene.empty ( ) )
			words.letter ( '/' ).add ( scene );

		out.value = beckoning_write ( "entity", words.take ( ) );

	}

	if ( out.value.size ( ) > BECKONING_MOST ) {

		out.message = stock::text ( "that is too long for a link" );

		return false;

	}

	if ( at.leads )
		at.leads->copied = out.value;

	out.message = stock::text ( "copied the link" );

	return true;

}