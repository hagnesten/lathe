#include "program/recounting/recounting.h"

os::told_kind program::recounting_kind ( gui::narrated_role role ) {

	switch ( role ) {

		case gui::narrated_role::WORDS:
			return os::told_kind::WORDS;

		case gui::narrated_role::BUTTON:
		case gui::narrated_role::CONTROL:
			return os::told_kind::BUTTON;

		case gui::narrated_role::CHECK:
			return os::told_kind::CHECK;

		case gui::narrated_role::SLIDER:
			return os::told_kind::SLIDER;

		case gui::narrated_role::FIELD:
			return os::told_kind::FIELD;

		case gui::narrated_role::PICTURE:
			return os::told_kind::PICTURE;

		case gui::narrated_role::PROGRESS:
			return os::told_kind::PROGRESS;

		default:
			return os::told_kind::GROUP;

	}

}

void program::recounting_tree ( const gui::stage& on, stock::list < os::told >& out ) {

	stock::list < gui::narrated > tree;

	gui::narrating_tree ( on, tree );
	out.clear ( );

	for ( const gui::narrated& one : tree ) {

		os::told made;

		made.id = one.id;
		made.parent = one.parent;
		made.kind = recounting_kind ( one.role );
		made.name = one.name;
		made.value = one.value;
		made.amount = one.amount;
		made.on = one.on;
		made.focused = one.focused;
		made.focusable = made.kind == os::told_kind::BUTTON || made.kind == os::told_kind::CHECK || made.kind == os::told_kind::SLIDER || made.kind == os::told_kind::FIELD;
		made.disabled = one.disabled;
		made.x = one.x;
		made.y = one.y;
		made.width = one.width;
		made.height = one.height;
		out.push ( stock::move ( made ) );

	}

}

gui::stage_wish program::recounting_wish ( const os::told_act& act ) {

	gui::stage_wish made;

	made.id = act.id;
	made.amount = act.amount;
	made.words = act.words;

	if ( act.kind == os::told_act_kind::FOCUS )
		made.kind = gui::stage_wish_kind::FOCUS;
	else if ( act.kind == os::told_act_kind::SLIDE )
		made.kind = gui::stage_wish_kind::SLIDE;
	else if ( act.kind == os::told_act_kind::WRITE )
		made.kind = gui::stage_wish_kind::WRITE;

	return made;

}

void program::recounting_begin ( os::telling_desk* desk, gui::stage& on ) {

	os::told_act act;

	on.traced = os::telling_wanted ( desk );

	if ( on.traced && os::telling_take ( desk, act ) )
		on.wish = recounting_wish ( act );

}

void program::recounting_end ( os::telling_desk* desk, const gui::stage& on ) {

	stock::list < os::told > tree;

	if ( !os::telling_wanted ( desk ) )
		return;

	recounting_tree ( on, tree );
	os::telling_set ( desk, tree );

}