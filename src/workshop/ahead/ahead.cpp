#include "workshop/ahead/ahead.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/browsing/browsing.h"

void workshop::ahead_read ( ahead_sheet& sheet, int64_t now ) {

	if ( sheet.read != 0 && now - sheet.read < AHEAD_FRESH )
		return;

	content::holding_lines ( sheet.lines );
	sheet.read = now;
	sheet.first = 0;
	sheet.last = 0;
	sheet.bytes = 0;
	sheet.grace = content::holding_now.grace;

	for ( const content::held_line& one : sheet.lines ) {

		sheet.bytes += one.bytes;

		if ( one.began == 0 )
			continue;

		sheet.first = sheet.first == 0 ? one.began : stock::min ( sheet.first, one.began );
		sheet.last = stock::max ( sheet.last, one.began + one.took );

	}

}

int32_t workshop::ahead_group ( const content::held_line& one ) {

	for ( int32_t i = 0; i < AHEAD_GROUPS - 1 && one.kind; i++ )
		if ( stock::equal ( one.kind->name, ahead_title ( i ) ) )
			return i;

	return AHEAD_GROUPS - 1;

}

const char* workshop::ahead_title ( int32_t group ) {

	const char* titles [ AHEAD_GROUPS ] = { "Pictures", "Models", "Sounds", "Data", "Files" };

	return titles [ group ];

}

stock::text workshop::ahead_name ( const stock::text& root, const stock::text& path ) {

	stock::text folder = stock::writer ( ).add ( root ).letter ( '/' ).take ( );

	if ( root.empty ( ) || !path.starts ( folder.get ( ) ) )
		return path;

	return path.part ( folder.size ( ), path.size ( ) - folder.size ( ) );

}

stock::text workshop::ahead_state ( const content::held_line& one, int64_t now, int64_t grace ) {

	if ( one.state == content::held_state::FAILED )
		return one.why.empty ( ) ? stock::text ( "Cannot be read" ) : one.why;

	if ( one.let_go > 0 ) {

		int64_t left = stock::max ( one.let_go + grace - now, static_cast < int64_t > ( 0 ) );

		return stock::writer ( ).add ( "Let go, freed in " ).number ( ( left + 999999999ll ) / 1000000000ll ).add ( " s" ).take ( );

	}

	return stock::text ( one.state == content::held_state::WAITING ? "Loading" : "Ready" );

}

stock::text workshop::ahead_wanted ( const content::held_line& one, const stock::text& root ) {

	stock::writer out;

	if ( one.wanted > one.by.count ( ) )
		out.add ( "The game" );

	for ( const stock::text& other : one.by )
		out.add ( out.size ( ) > 0 ? ", " : "" ).add ( ahead_name ( root, other ) );

	return out.size ( ) > 0 ? out.take ( ) : stock::text ( "Nothing" );

}

bool workshop::ahead_files ( action_context& at, const action_values&, action_result& out ) {

	ahead_sheet sheet;
	stock::writer value;
	int64_t now = os::clock_now ( );
	stock::text root = at.game ? browsing_root ( *at.game ) : stock::text ( );

	ahead_read ( sheet, now );

	for ( const content::held_line& one : sheet.lines ) {

		value.add ( value.size ( ) > 0 ? "\n" : "" ).add ( ahead_name ( root, one.path ) ).add ( ": " ).add ( ahead_state ( one, now, sheet.grace ) );
		value.add ( ", " ).number ( one.bytes ).add ( " bytes in " ).fixed ( static_cast < double > ( one.took ) / 1.0e6, 1 ).add ( " ms, wanted by " ).add ( ahead_wanted ( one, root ) );

	}

	out.value = value.take ( );
	out.message = stock::writer ( ).number ( sheet.lines.count ( ) ).add ( sheet.lines.count ( ) == 1 ? " file" : " files" ).take ( );

	return true;

}

void workshop::ahead_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "files_ahead",
			.title = "List files loaded ahead",
			.shape = gui::glyph::CONTENT,
			.description = "Lists the files the running game loaded ahead, one per line, with their state, size, the time they took and what wants them.",
			.keywords = "files ahead loaded loading memory assets",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = ahead_files
		}
	};

	actions_rows ( registry, rows );

}