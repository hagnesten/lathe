#include "workshop/sheets/sheets.h"
#include "workshop/filling/filling.h"
#include "workshop/browsing/browsing.h"
#include "workshop/making/making.h"
#include "workshop/journal/journal.h"
#include "image/atlas/atlas.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "os/files/files/files.h"
#include "world/store/store.h"
#include "image/ktx/ktx.h"
#include "image/webp/reading/reading.h"
#include "stock/formats/json/json.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::sheets_register ( action_registry& registry ) {

	const argument_row path = { .name = "path", .tip = "An Aseprite file, a GIF, a moving WebP or KTX2 file, or a sprite sheet's .json, .plist, .xml, .atlas, .tpsheet or .paper2dsprites file in the game's folder, relative to it", .required = true };
	const argument_row clip = { .name = "clip", .tip = "The tag to play; every frame when left out" };
	const action_row rows [ ] = {
		{
			.name = "entity_create_sheet",
			.title = "Create animated sprite",
			.description = "Makes a 2D entity named after an Aseprite, GIF or sprite sheet file that shows its frames as a sprite sheet and plays one of its tags with a flipbook, at the tag's speed and direction. It is selected and is one step.",
			.keywords = "aseprite ase gif json plist xml tpsheet paper2dsprites texturepacker cocos starling sparrow libgdx spine atlas sprite sheet animation flipbook tag pixel art import place add",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = sheets_create,
			.arguments = {
				path,
				clip,
				{ .name = "pixels", .kind = argument_kind::NUMBER, .tip = "How many of the file's pixels make one unit", .fallback = "16" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
				{ .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to make it under, as @id; none for the top", .fallback = "none" }
			}
		},
		{
			.name = "flipbook_clip",
			.title = "Play clip",
			.description = "Sets an entity's flipbook to play one tag of the file its sprite shows, from its start. It is one step.",
			.keywords = "aseprite tag clip animation flipbook play switch",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = sheets_clip,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with a sprite_2d showing an animated file or a sprite sheet, as @id", .required = true }, clip }
		},
		{
			.name = "sheet_clips",
			.title = "List clips",
			.description = "Lists the clips and slices of an Aseprite, GIF or sprite sheet file as Lathe lays it out: each clip's first cell, cell count, rate and whether it loops, and each slice's rectangle.",
			.keywords = "aseprite tags clips slices frames sheet list",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = sheets_list,
			.arguments = { path }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::sheets_bytes ( const stock::text& path, stock::list < uint8_t >& out, stock::text& why ) {

	int64_t size = 0;

	if ( os::file_size ( path, size ) == os::file_error::NONE && size > 0 && size <= SHEETS_FILE_MOST && os::file_load ( path, out ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

	return false;

}

bool workshop::sheets_moves ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );
	stock::list < uint8_t > bytes;
	stock::text why;

	if ( !stock::equal_folded ( ending.get ( ), "webp" ) && !stock::equal_folded ( ending.get ( ), "ktx2" ) )
		return false;

	return sheets_bytes ( path, bytes, why ) && ( image::webp_moves ( bytes.data ( ), bytes.count ( ) ) || image::ktx_moves ( bytes.data ( ), bytes.count ( ) ) );

}

bool workshop::sheets_find_picture ( const stock::text& root, stock::text& relative, stock::text& why ) {

	stock::list < uint8_t > bytes;
	image::atlas cuts;
	stock::text own;
	stock::text folder = stock::path_parent ( relative );

	if ( !sheets_bytes ( stock::path_join ( root, relative ), bytes, why ) || !image::atlas_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), cuts, why ) )
		return false;

	stock::text picture = stock::path_normalize ( stock::path_join ( folder, cuts.image ) );

	if ( cuts.image.empty ( ) || !os::file_exists ( stock::path_join ( root, picture ) ) )
		picture = stock::path_join ( folder, stock::writer ( ).add ( stock::path_stem ( relative ) ).add ( ".png" ).take ( ) );

	if ( !os::file_exists ( stock::path_join ( root, picture ) ) ) {

		why = stock::writer ( ).add ( "its picture " ).add ( cuts.image.empty ( ) ? stock::path_name ( picture ) : cuts.image ).add ( " is not there; put it beside " ).add ( stock::path_name ( relative ) ).take ( );

		return false;

	}

	folder = stock::path_parent ( picture );

	if ( folder.empty ( ) )
		own = relative;
	else if ( !stock::path_relative_to ( relative, folder, own ) ) {

		why = stock::writer ( ).add ( "it has to be in the folder of its picture, " ).add ( picture ).add ( ", or in one below it" ).take ( );

		return false;

	}

	relative = stock::writer ( ).add ( picture ).add ( "#frames=" ).add ( own ).take ( );

	return true;

}

bool workshop::sheets_load ( const stock::text& root, stock::text& relative, image::aseprite_file& file, image::aseprite_sheet& sheet, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::text named;
	stock::text part;

	if ( image::atlas_ending ( relative ) && !image::decoding_split ( relative, named, part ) && !sheets_find_picture ( root, relative, why ) )
		return false;

	image::decoding_split ( relative, named, part );

	stock::text side = image::decoding_side ( named, part );
	stock::text path = stock::path_join ( root, named );
	bool fine = side.empty ( ) ? sheets_bytes ( path, bytes, why ) && image::decoding_frames ( bytes.data ( ), bytes.count ( ), file, why ) : sheets_load_atlas ( path, part, file, why );

	return fine && image::aseprite_sheet_make ( file, -1, sheet, why );

}

bool workshop::sheets_beside ( const stock::text& picture, const stock::text& part, stock::list < image::decoding_file >& out, stock::text& why ) {

	stock::list < stock::text > wanted;

	out.clear ( );

	for ( image::decoding_wanted ( picture, part, out, wanted ); !wanted.empty ( ); image::decoding_wanted ( picture, part, out, wanted ) ) {

		for ( const stock::text& one : wanted ) {

			image::decoding_file made;

			made.path = one;

			if ( !sheets_bytes ( one, made.bytes, why ) )
				return false;

			out.push ( stock::move ( made ) );

		}

	}

	return true;

}

bool workshop::sheets_load_atlas ( const stock::text& picture, const stock::text& part, image::aseprite_file& out, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::list < image::decoding_file > held;
	stock::list < image::picture > sheets;
	image::atlas cuts;
	image::picture read;
	image::picture plain;

	if ( !sheets_bytes ( picture, bytes, why ) || !sheets_beside ( picture, part, held, why ) || !image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, read, why ) )
		return false;

	if ( image::convert ( read, image::layout::RGBA8, plain ) )
		return image::decoding_pages ( plain, held, cuts, sheets, why ) && image::atlas_frames ( cuts, sheets.data ( ), sheets.count ( ), out, why );

	why = stock::text ( "its picture cannot be turned into RGBA" );

	return false;

}

bool workshop::sheets_pixels ( const action_values& given, double fallback, double& out, stock::text& why ) {

	const char* value = given.get ( "pixels" );

	out = fallback;

	if ( !value || !value [ 0 ] )
		return true;

	stock::text letters ( value );
	stock::scanned got = stock::scan_real ( letters.get ( ), letters.size ( ), out );

	if ( !got.fine || got.used != letters.size ( ) || !( out >= SHEETS_PIXELS_LEAST ) || !( out <= SHEETS_PIXELS_MOST ) ) {

		why = stock::writer ( ).add ( "pixels is how many of the file's pixels make one unit, from " ).real ( SHEETS_PIXELS_LEAST ).add ( " to " ).number ( SHEETS_PIXELS_MOST ).take ( );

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

	entity_filler made ( doc, id );

	made.number ( "flipbook.first", clip.first ).number ( "flipbook.count", clip.count ).real ( "flipbook.rate", clip.rate ).set ( "flipbook.time", "0" );
	made.truth ( "flipbook.loop", clip.loop ).truth ( "flipbook.playing", true ).number ( "sprite_2d.frame", clip.first );

	return made.fine;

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

		out.message = stock::writer ( ).add ( "the file must be inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	if ( !sheets_pixels ( given, SHEETS_PIXELS, pixels, out.message ) )
		return false;

	stock::text name = stock::path_stem ( relative.part ( 0, relative.find ( "#" ) < 0 ? relative.size ( ) : relative.find ( "#" ) ) );

	if ( !sheets_load ( root, relative, file, sheet, why ) ) {

		out.message = stock::writer ( ).add ( "the file cannot be read: " ).add ( why ).take ( );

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
	entity_filler made ( *at.doc, id );
	const char* x = given.get ( "x" );
	const char* y = given.get ( "y" );

	place.add ( x && x [ 0 ] ? x : "0" ).letter ( ' ' ).add ( y && y [ 0 ] ? y : "0" ).add ( " 0" );
	made.text ( "name.value", name ).set ( "position.value", place.get ( ) );
	made.text ( "sprite_2d.picture", relative ).set ( "sprite_2d.color", "1 1 1 1" );
	made.pair ( "sprite_2d.size", static_cast < double > ( file.width ) / pixels, static_cast < double > ( file.height ) / pixels );

	if ( file.pivot [ 0 ] != 0.5 || file.pivot [ 1 ] != 0.5 )
		made.pair ( "sprite_2d.pivot", file.pivot [ 0 ], file.pivot [ 1 ] );

	made.number ( "sprite_2d.columns", sheet.columns ).number ( "sprite_2d.rows", sheet.rows );

	bool fine = made.fine && sheets_flipbook ( *at.doc, id, clip );

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	if ( !fine ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::writer ( ).add ( "made " ).add ( name ).add ( " playing " ).add ( clip.name ).add ( ", " ).number ( clip.count ).add ( clip.count == 1 ? " cell at " : " cells at " ).real ( clip.rate ).add ( " a second, from a " ).number ( sheet.columns ).letter ( 'x' ).number ( sheet.rows ).add ( " sheet" ).take ( );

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

	stock::text picture ( world::store_text ( in.data, handle ) );
	stock::text root = browsing_root ( *at.game );
	image::aseprite_file file;
	image::aseprite_sheet sheet;
	stock::text why;

	if ( picture.empty ( ) || !sheets_load ( root, picture, file, sheet, why ) ) {

		out.message = stock::writer ( ).add ( "the sprite does not show an animated file or sprite sheet Lathe can read: " ).add ( why.empty ( ) ? "it shows no picture" : why.get ( ) ).take ( );

		return false;

	}

	int32_t chosen = asked && asked [ 0 ] ? image::aseprite_clip_named ( sheet, asked ) : 0;

	if ( chosen < 0 ) {

		out.message = stock::writer ( ).add ( "the file has no tag named " ).add ( asked ).take ( );

		return false;

	}

	if ( !sheets_flipbook ( *at.doc, id, sheet.clips [ chosen ] ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.message = stock::writer ( ).add ( "playing " ).add ( sheet.clips [ chosen ].name ).take ( );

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

		out.message = stock::writer ( ).add ( "the file must be inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	if ( !sheets_load ( root, relative, file, sheet, why ) ) {

		out.message = stock::writer ( ).add ( "the file cannot be read: " ).add ( why ).take ( );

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
	out.message = stock::writer ( ).number ( sheet.clips.count ( ) ).add ( sheet.clips.count ( ) == 1 ? " clip and " : " clips and " ).number ( file.slices.count ( ) ).add ( file.slices.count ( ) == 1 ? " slice in a " : " slices in a " ).number ( sheet.columns ).letter ( 'x' ).number ( sheet.rows ).add ( " sheet of " ).number ( file.width ).letter ( 'x' ).number ( file.height ).add ( " cells" ).take ( );

	return true;

}