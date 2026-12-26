#include "workshop/paning/paning.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"
#include "workshop/docking/docking.h"

workshop::pane_state::~pane_state ( ) {

	for ( pane_number* one : numbers )
		stock::destroy ( one );

	for ( pane_words* one : words )
		stock::destroy ( one );

	for ( pane_words* one : answers )
		stock::destroy ( one );

}

void workshop::paning_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "window_show",
			.title = "Show game window",
			.description = "Shows a window that this game's code draws, by its name.",
			.keywords = "own custom game code window view tool",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = paning_show,
			.arguments = { { .name = "name", .tip = "Its name, or its title", .required = true } }
		}
	};

	actions_rows ( registry, rows );

}

void workshop::paning_list ( stock::list < stock::text >& names, stock::list < stock::text >& titles ) {

	names.clear ( );
	titles.clear ( );

	for ( int32_t i = 0; i < code::errands_count ( ); i++ ) {

		const code::errand* one = code::errands_at ( i );

		if ( !one->show || !one->parts.empty ( ) || code::errands_find ( one->name ) != one )
			continue;

		names.push ( one->name );
		titles.push ( one->title );

	}

}

const code::errand* workshop::paning_inspector ( const stock::text& type ) {

	for ( int32_t i = code::errands_count ( ) - 1; i >= 0; i-- ) {

		const code::errand* one = code::errands_at ( i );

		if ( one->show && one->parts.count ( ) == 1 && one->parts [ 0 ] == type )
			return one;

	}

	return nullptr;

}

double* workshop::paning_keep ( pane_state& state, const stock::text& pane, const char* key, double fallback ) {

	for ( pane_number* one : state.numbers )
		if ( one->pane == pane && one->key == key )
			return &one->value;

	if ( state.numbers.count ( ) >= PANING_KEPT_MOST ) {

		state.spare = fallback;

		return &state.spare;

	}

	pane_number* made = stock::create < pane_number > ( stock::memory_tag::EDITOR );

	made->pane = pane;
	made->key = stock::text ( key );
	made->value = fallback;
	state.numbers.push ( made );

	return &made->value;

}

workshop::pane_words* workshop::paning_words ( stock::list < pane_words* >& list, const stock::text& pane, const char* key, const char* fallback ) {

	for ( pane_words* one : list )
		if ( one->pane == pane && one->key == key )
			return one;

	if ( list.count ( ) >= PANING_KEPT_MOST ) {

		stock::destroy ( list [ 0 ] );
		list.remove ( 0 );

	}

	pane_words* made = stock::create < pane_words > ( stock::memory_tag::EDITOR );

	made->pane = pane;
	made->key = stock::text ( key );
	made->value = stock::text ( fallback );
	list.push ( made );

	return made;

}

bool workshop::paning_show ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > names;
	stock::list < stock::text > titles;
	stock::text wanted ( given.get ( "name" ) );

	paning_list ( names, titles );

	int32_t found = names.find ( wanted );

	if ( found < 0 )
		found = titles.find ( wanted );

	if ( found < 0 || !at.panes ) {

		out.message = stock::writer ( ).add ( "the game's code has no window named " ).add ( wanted ).take ( );

		return false;

	}

	at.panes->shown = names [ found ];
	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::WINDOWS ) );
	out.message = stock::writer ( ).add ( "showing " ).add ( titles [ found ] ).take ( );

	return true;

}