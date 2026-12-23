#include "workshop/looking/looking.h"
#include "workshop/browsing/browsing.h"
#include "workshop/docking/docking.h"
#include "workshop/project/project.h"
#include "workshop/querying/querying.h"
#include "content/kinds/kinds.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::looking_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "content_look",
			.title = "Look at a picture or font",
			.description = "Shows a picture or a font of the game in the File Viewer: a picture at any size and one channel at a time, a font as a line of text in several sizes.",
			.keywords = "preview view image texture alpha channel zoom letters",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = looking_show,
			.arguments = { { .name = "path", .tip = "The picture or font in the game's folder, such as art/hero.png", .required = true } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::looking_takes ( const stock::text& path ) {

	content::asset_kind kind = content::kinds_of ( path );

	return kind == content::asset_kind::PICTURE || kind == content::asset_kind::FONT;

}

void workshop::looking_clear ( looking_sheet& sheet ) {

	uint32_t faces = sheet.faces;

	sheet = looking_sheet ( );
	sheet.faces = faces;

}

void workshop::looking_look ( looking_sheet& sheet, const project* game ) {

	stock::text full = game && !sheet.path.empty ( ) ? browsing_place ( *game, sheet.path ) : stock::text ( );
	os::file_facts facts;
	bool found = !full.empty ( ) && os::file_look ( full, facts ) == os::file_error::NONE;
	int64_t stamp = found ? facts.modified : -1;
	int64_t size = found ? facts.size : -1;

	if ( full == sheet.full && stamp == sheet.stamp && size == sheet.size )
		return;

	sheet.full = full;
	sheet.stamp = stamp;
	sheet.size = size;
	sheet.width = 0;
	sheet.height = 0;
	sheet.font = gui::stage_font ( );
	sheet.letters = content::kinds_of ( sheet.path ) == content::asset_kind::FONT;
	sheet.problem = stock::text ( full.empty ( ) || found ? "" : "The file is missing" );

	if ( !found || !sheet.letters )
		return;

	if ( os::file_load ( full, sheet.font.bytes ) != os::file_error::NONE )
		sheet.problem = stock::text ( "The file cannot be read" );
	else if ( !fonts::face_open ( fonts::view { sheet.font.bytes.data ( ), sheet.font.bytes.count ( ) }, 0, sheet.font.face ) )
		sheet.problem = stock::text ( "This is not a font Lathe reads" );
	else
		sheet.font.open = true;

	sheet.font.id = LOOKING_FACES + sheet.faces++;

}

stock::text workshop::looking_facts ( const looking_sheet& sheet ) {

	stock::writer words;

	if ( !sheet.problem.empty ( ) )
		return sheet.problem;

	if ( sheet.font.open )
		words.add ( fonts::face_family ( sheet.font.face ) ).letter ( ' ' ).add ( fonts::face_style ( sheet.font.face ) ).add ( ", " ).number ( sheet.font.face.glyph_count ).add ( " glyphs, " );

	if ( sheet.width > 0 )
		words.number ( sheet.width ).add ( " x " ).number ( sheet.height ).add ( ", " );

	return words.bytes ( sheet.size ).add ( ", " ).add ( sheet.path ).take ( );

}

bool workshop::looking_show ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = at.game ? querying_relative ( browsing_root ( *at.game ), stock::path_normalize ( browsing_place ( *at.game, stock::text ( given.get ( "path" ) ) ) ) ) : stock::text ( );

	if ( !at.looking || !at.layout ) {

		out.message = stock::text ( "there is no File Viewer here" );

		return false;

	}

	if ( !looking_takes ( path ) ) {

		out.message = stock::writer ( ).add ( path ).add ( " is neither a picture nor a font" ).take ( );

		return false;

	}

	stock::text full = browsing_place ( *at.game, path );
	os::file_facts facts;

	if ( os::file_look ( full, facts ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "there is no file " ).add ( path ).take ( );

		return false;

	}

	stock::text sample = at.looking->sample;

	looking_clear ( *at.looking );
	at.looking->sample = sample;
	at.looking->path = path;
	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::VIEWER ) );
	out.message = stock::writer ( ).add ( "showing " ).add ( path ).take ( );

	return true;

}