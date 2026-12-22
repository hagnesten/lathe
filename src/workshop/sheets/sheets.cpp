#include "workshop/sheets/sheets.h"
#include "workshop/browsing/browsing.h"
#include "workshop/making/making.h"
#include "workshop/journal/journal.h"
#include "image/decoding/decoding.h"
#include "os/files/files/files.h"
#include "world/store/store.h"
#include "stock/formats/json/json.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::sheets_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;

	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "An Aseprite file (.ase or .aseprite) or an animated GIF in the game's folder, relative to it", true, nullptr ) );
	made.arguments.push ( actions_argument ( "clip", argument_kind::TEXT, "The tag to play; every frame when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "pixels", argument_kind::NUMBER, "How many of the file's pixels make one unit", false, "16" ) );
	made.arguments.push ( actions_argument ( "x", argument_kind::NUMBER, "Where across, in units", false, "0" ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::NUMBER, "Where up, in units", false, "0" ) );
	made.arguments.push ( actions_argument ( "parent", argument_kind::ENTITY, "The entity to make it under, as @id; none for the top", false, "none" ) );
	made.name = stock::text ( "entity_create_sheet" );
	made.title = stock::text ( "Create animated sprite" );
	made.description = stock::text ( "Makes a 2D entity named after an Aseprite or GIF file that shows its frames as a sprite sheet and plays one of its tags with a flipbook, at the tag's speed and direction. It is selected and is one step." );
	made.keywords = stock::text ( "aseprite ase gif sprite sheet animation flipbook tag pixel art import place add" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT;
	made.journaled = true;
	made.run = sheets_create;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity with a sprite_2d showing an Aseprite or GIF file, as @id", true, nullptr ) );
	made.arguments.push ( actions_argument ( "clip", argument_kind::TEXT, "The tag to play; every frame when left out", false, "" ) );
	made.name = stock::text ( "flipbook_clip" );
	made.title = stock::text ( "Play clip" );
	made.description = stock::text ( "Sets an entity's flipbook to play one tag of the Aseprite or GIF file its sprite shows, from its start. It is one step." );
	made.keywords = stock::text ( "aseprite tag clip animation flipbook play switch" );
	made.run = sheets_clip;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "An Aseprite file (.ase or .aseprite) or an animated GIF in the game's folder, relative to it", true, nullptr ) );
	made.name = stock::text ( "sheet_clips" );
	made.title = stock::text ( "List clips" );
	made.description = stock::text ( "Lists the clips and slices of an Aseprite or GIF file as Lathe lays it out: each clip's first cell, cell count, rate and whether it loops, and each slice's rectangle." );
	made.keywords = stock::text ( "aseprite tags clips slices frames sheet list" );
	made.needs = ACTION_NEEDS_PROJECT;
	made.journaled = false;
	made.run = sheets_list;
	actions_register ( registry, made, why );

}

bool workshop::sheets_load ( const stock::text& path, image::aseprite_file& file, image::aseprite_sheet& sheet, stock::text& why ) {

	stock::list < uint8_t > bytes;
	int64_t size = 0;

	if ( os::file_size ( path, size ) != os::file_error::NONE || size <= 0 || size > SHEETS_FILE_MOST || os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

		return false;

	}

	return image::decoding_frames ( bytes.data ( ), bytes.count ( ), file, why ) && image::aseprite_sheet_make ( file, -1, sheet, why );

}

bool workshop::sheets_pixels ( const action_values& given, double fallback, double& out, stock::text& why ) {

	const char* value = given.get ( "pixels" );

	out = fallback;

	if ( !value || !value [ 0 ] )
		return true;

	stock::text letters ( value );
	stock::scanned got = stock::scan_real ( letters.get ( ), letters.size ( ), out );

	if ( !got.fine || got.used != letters.size ( ) || !( out >= 0.01 ) || !( out <= 100000.0 ) ) {

		why = stock::text ( "pixels is how many of the file's pixels make one unit, from 0.01 up" );

		return false;

	}

	return true;

}

stock::text workshop::sheets_quoted ( const stock::text& value ) {

	stock::writer out;

	stock::json_escape ( out, value.get ( ), value.size ( ) );

	return stock::text ( out.get ( ), out.size ( ) );

}

bool workshop::sheets_flipbook ( document& doc, uint64_t id, const image::aseprite_clip& clip ) {

	stock::writer first;
	stock::writer count;
	stock::writer rate;

	first.number ( clip.first );
	count.number ( clip.count );
	rate.real ( clip.rate );

	return journal_set ( doc, id, "flipbook.first", first.get ( ) ) && journal_set ( doc, id, "flipbook.count", count.get ( ) ) && journal_set ( doc, id, "flipbook.rate", rate.get ( ) ) && journal_set ( doc, id, "flipbook.time", "0" ) && journal_set ( doc, id, "flipbook.loop", clip.loop ? "true" : "false" ) && journal_set ( doc, id, "flipbook.playing", "true" ) && journal_set ( doc, id, "sprite_2d.frame", first.get ( ) );

}

bool workshop::sheets_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	const char* asked = given.get ( "clip" );
	uint64_t parent = actions_id ( given.get ( "parent" ) );
	stock::text root = browsing_root ( *at.game );
	stock::text relative;
	image::aseprite_file file;
	image::aseprite_sheet sheet;
	stock::text why;
	double pixels = SHEETS_PIXELS;

	if ( !path || !making_relative ( root, stock::text ( path ), relative ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the file must be inside the game's folder, " ).add ( root ).get ( ) );

		return false;

	}

	if ( !sheets_pixels ( given, SHEETS_PIXELS, pixels, out.message ) )
		return false;

	if ( !sheets_load ( stock::path_join ( root, relative ), file, sheet, why ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the file cannot be read: " ).add ( why ).get ( ) );

		return false;

	}

	int32_t chosen = asked && asked [ 0 ] ? image::aseprite_clip_named ( sheet, asked ) : 0;

	if ( chosen < 0 || chosen >= sheet.clips.count ( ) ) {

		stock::writer said;

		said.add ( "the file has no tag named " ).add ( asked ).add ( "; it has" );

		for ( int32_t i = 0; i < sheet.clips.count ( ); i++ )
			said.add ( i == 0 ? " " : ", " ).add ( sheet.clips [ i ].name );

		out.message = stock::text ( said.get ( ) );

		return false;

	}

	const image::aseprite_clip& clip = sheet.clips [ chosen ];
	uint64_t id = journal_create ( *at.doc );
	stock::writer place;
	stock::writer size;
	stock::writer columns;
	stock::writer rows;
	const char* x = given.get ( "x" );
	const char* y = given.get ( "y" );

	place.add ( x && x [ 0 ] ? x : "0" ).letter ( ' ' ).add ( y && y [ 0 ] ? y : "0" ).add ( " 0" );
	size.real ( static_cast < double > ( file.width ) / pixels ).letter ( ' ' ).real ( static_cast < double > ( file.height ) / pixels );
	columns.number ( sheet.columns );
	rows.number ( sheet.rows );

	bool fine = journal_set ( *at.doc, id, "name.value", sheets_quoted ( stock::path_stem ( relative ) ).get ( ) ) && journal_set ( *at.doc, id, "position.value", place.get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.picture", sheets_quoted ( relative ).get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.color", "1 1 1 1" ) && journal_set ( *at.doc, id, "sprite_2d.size", size.get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.columns", columns.get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.rows", rows.get ( ) ) && sheets_flipbook ( *at.doc, id, clip );

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	if ( !fine ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "made " ).add ( stock::path_stem ( relative ) ).add ( " playing " ).add ( clip.name ).add ( ", " ).number ( clip.count ).add ( clip.count == 1 ? " cell at " : " cells at " ).real ( clip.rate ).add ( " a second, from a " ).number ( sheet.columns ).letter ( 'x' ).number ( sheet.rows ).add ( " sheet" ).get ( ) );

	return true;

}

bool workshop::sheets_clip ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* asked = given.get ( "clip" );
	const world::world& in = *at.doc->in;

	if ( !one.valid ( ) || in.types.sprite_2d < 0 || !world::world_has ( in, one, in.types.sprite_2d ) ) {

		out.message = stock::text ( "the entity has no sprite_2d" );

		return false;

	}

	world::store_handle handle;

	stock::bytes_copy ( &handle, world::world_read ( in, one, in.types.sprite_2d ), 8 );

	const char* picture = world::store_text ( in.data, handle );
	stock::text root = browsing_root ( *at.game );
	image::aseprite_file file;
	image::aseprite_sheet sheet;
	stock::text why;

	if ( !picture || !picture [ 0 ] || !sheets_load ( stock::path_join ( root, stock::text ( picture ) ), file, sheet, why ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the sprite does not show an Aseprite or GIF file Lathe can read: " ).add ( why.empty ( ) ? "it shows no picture" : why.get ( ) ).get ( ) );

		return false;

	}

	int32_t chosen = asked && asked [ 0 ] ? image::aseprite_clip_named ( sheet, asked ) : 0;

	if ( chosen < 0 ) {

		out.message = stock::text ( stock::writer ( ).add ( "the file has no tag named " ).add ( asked ).get ( ) );

		return false;

	}

	if ( !sheets_flipbook ( *at.doc, id, sheet.clips [ chosen ] ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "playing " ).add ( sheet.clips [ chosen ].name ).get ( ) );

	return true;

}

bool workshop::sheets_list ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	stock::text root = browsing_root ( *at.game );
	stock::text relative;
	image::aseprite_file file;
	image::aseprite_sheet sheet;
	stock::text why;
	stock::writer lines;

	if ( !path || !making_relative ( root, stock::text ( path ), relative ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the file must be inside the game's folder, " ).add ( root ).get ( ) );

		return false;

	}

	if ( !sheets_load ( stock::path_join ( root, relative ), file, sheet, why ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the file cannot be read: " ).add ( why ).get ( ) );

		return false;

	}

	for ( const image::aseprite_clip& clip : sheet.clips )
		lines.add ( "clip\t" ).add ( clip.name ).letter ( '\t' ).number ( clip.first ).letter ( '\t' ).number ( clip.count ).letter ( '\t' ).real ( clip.rate ).letter ( '\t' ).add ( clip.loop ? "loop" : "once" ).letter ( '\n' );

	for ( const image::aseprite_slice& slice : file.slices ) {

		if ( slice.keys.empty ( ) )
			continue;

		const image::aseprite_slice_key& key = slice.keys [ 0 ];

		lines.add ( "slice\t" ).add ( slice.name ).letter ( '\t' ).number ( key.x ).letter ( '\t' ).number ( key.y ).letter ( '\t' ).number ( key.width ).letter ( '\t' ).number ( key.height ).letter ( '\n' );

	}

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( sheet.clips.count ( ) ).add ( sheet.clips.count ( ) == 1 ? " clip and " : " clips and " ).number ( file.slices.count ( ) ).add ( file.slices.count ( ) == 1 ? " slice in a " : " slices in a " ).number ( sheet.columns ).letter ( 'x' ).number ( sheet.rows ).add ( " sheet of " ).number ( file.width ).letter ( 'x' ).number ( file.height ).add ( " cells" ).get ( ) );

	return true;

}