#include "workshop/introducing/introducing.h"
#include "films/files/reading/reading.h"
#include "stock/essentials/basics/basics.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/browsing/browsing.h"
#include "workshop/configuring/configuring.h"

void workshop::introducing_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "intro_list",
			.title = "Intro films",
			.description = "Lists the films a shipped game plays before its first scene, one per line as place, path, and hold when it cannot be skipped.",
			.keywords = "splash startup movie logo video film",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = introducing_list
		},
		{
			.name = "intro_set",
			.title = "Set an intro film",
			.description = "Adds a film a shipped game plays before its first scene. With at, changes the one in that place.",
			.keywords = "splash startup movie logo video film",
			.needs = ACTION_NEEDS_PROJECT,
			.run = introducing_set,
			.arguments = {
				{ .name = "path", .tip = "The film, named from the game's folder", .required = true },
				{ .name = "hold", .kind = argument_kind::TRUTH, .tip = "Plays it to its end; otherwise any key, button or click goes on", .fallback = "false" },
				{ .name = "at", .kind = argument_kind::NUMBER, .tip = "The place of the film to change, from 1; 0 adds one", .fallback = "0", .least = 0.0, .most = static_cast < double > ( INTROS_MOST ) }
			}
		},
		{
			.name = "intro_drop",
			.title = "Drop an intro film",
			.description = "Takes a film out of what a shipped game plays before its first scene. The file stays.",
			.keywords = "splash startup movie logo video film remove",
			.needs = ACTION_NEEDS_PROJECT,
			.run = introducing_drop,
			.arguments = {
				{ .name = "at", .kind = argument_kind::NUMBER, .tip = "Its place, from 1", .required = true, .least = 1.0, .most = static_cast < double > ( INTROS_MOST ) }
			}
		}
	};

	actions_rows ( registry, rows );

}

int32_t workshop::introducing_place ( const project& from, const char* given, stock::text& why ) {

	double number = 0.0;

	if ( given && stock::scan_real ( given, stock::length ( given ), number ).fine && number >= 1.0 && number <= static_cast < double > ( from.intros.count ( ) ) )
		return static_cast < int32_t > ( number ) - 1;

	why = stock::writer ( ).add ( "the game has " ).number ( from.intros.count ( ) ).add ( from.intros.count ( ) == 1 ? " intro film, not one at " : " intro films, not one at " ).add ( given ).take ( );

	return -1;

}

bool workshop::introducing_list ( action_context& at, const action_values&, action_result& out ) {

	stock::writer lines;
	int32_t count = at.game->intros.count ( );

	for ( int32_t i = 0; i < count; i++ )
		lines.number ( i + 1 ).letter ( '\t' ).add ( at.game->intros [ i ].path ).add ( at.game->intros [ i ].held ? "\t" INTROS_HOLD "\n" : "\n" );

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( count ).add ( count == 1 ? " intro film" : " intro films" ).take ( );

	return true;

}

bool workshop::introducing_set ( action_context& at, const action_values& given, action_result& out ) {

	project changed;
	films::reader film;
	stock::list < content::intro_film > alone;
	bool held = stock::equal ( given.get ( "hold" ) ? given.get ( "hold" ) : "", "true" );
	bool fresh = !given.get ( "at" ) || stock::equal ( given.get ( "at" ), "0" );

	if ( !project_open ( at.game->file, changed, out.message ) )
		return false;

	int32_t place = fresh ? changed.intros.count ( ) : introducing_place ( changed, given.get ( "at" ), out.message );

	if ( place < 0 || !content::intros_add ( fresh ? changed.intros : alone, stock::text ( given.get ( "path" ) ), held, out.message ) )
		return false;

	if ( !fresh )
		changed.intros [ place ] = alone [ 0 ];

	stock::text path = changed.intros [ place ].path;

	if ( !films::reader_open ( film, stock::path_join ( browsing_root ( *at.game ), path ), 0.0, out.message ) || !configuring_store ( *at.game, changed, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( path ).add ( " plays before the first scene, " ).fixed ( film.length, 1 ).add ( held ? " s, to its end" : " s, until a key is pressed" ).take ( );

	return true;

}

bool workshop::introducing_drop ( action_context& at, const action_values& given, action_result& out ) {

	project changed;

	if ( !project_open ( at.game->file, changed, out.message ) )
		return false;

	int32_t place = introducing_place ( changed, given.get ( "at" ), out.message );

	if ( place < 0 )
		return false;

	stock::text path = changed.intros [ place ].path;

	changed.intros.remove ( place );

	if ( !configuring_store ( *at.game, changed, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( path ).add ( " no longer plays before the first scene" ).take ( );

	return true;

}