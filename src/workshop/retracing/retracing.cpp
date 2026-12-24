#include "workshop/retracing/retracing.h"

int32_t workshop::retracing_mark ( const document* doc ) {

	return doc ? doc->at : 0;

}

void workshop::retracing_note ( dock_past* past, const document* doc, const dock_layout& before, const dock_layout& after ) {

	if ( !past || dock_same ( before, after ) )
		return;

	dock_step step;

	step.before = before;
	step.after = after;
	step.mark = retracing_mark ( doc );

	if ( past->done.count ( ) >= RETRACING_MOST )
		past->done.remove ( 0 );

	past->done.push ( step );
	past->undone.clear ( );

}

void workshop::retracing_size ( dock_past& past, const dock_layout& layout, int64_t frame ) {

	if ( !past.sizing )
		past.sized = layout;

	past.sizing = true;
	past.sized_at = frame;

}

void workshop::retracing_size_end ( dock_past& past, const document* doc, const dock_layout& layout, int64_t frame ) {

	if ( !past.sizing || past.sized_at == frame )
		return;

	past.sizing = false;
	retracing_note ( &past, doc, past.sized, layout );

}

bool workshop::retracing_undoes ( const dock_past* past, const document* doc ) {

	return past && !past->done.empty ( ) && past->done.back ( ).mark >= retracing_mark ( doc );

}

bool workshop::retracing_redoes ( const dock_past* past, const document* doc ) {

	return past && !past->undone.empty ( ) && past->undone.back ( ).mark == retracing_mark ( doc );

}

void workshop::retracing_undo ( dock_past& past, dock_layout& layout ) {

	dock_step step = past.done.back ( );

	retracing_put ( layout, step.after, step.before );
	past.done.remove ( past.done.count ( ) - 1 );
	past.undone.push ( step );

}

void workshop::retracing_redo ( dock_past& past, dock_layout& layout ) {

	dock_step step = past.undone.back ( );

	retracing_put ( layout, step.before, step.after );
	past.undone.remove ( past.undone.count ( ) - 1 );
	past.done.push ( step );

}

void workshop::retracing_put ( dock_layout& layout, const dock_layout& expected, const dock_layout& wanted ) {

	dock_layout made = wanted;
	int32_t group = DOCK_NONE;
	int32_t index = 0;

	for ( int32_t view = 0; view < DOCK_VIEWS; view++ ) {

		bool opened = dock_where ( layout, view, group, index ) && !dock_where ( expected, view, group, index );
		bool picked = dock_is_shown ( layout, view ) && !dock_is_shown ( expected, view ) && dock_where ( made, view, group, index );

		if ( opened || picked )
			dock_show ( made, view );

	}

	layout = made;

}