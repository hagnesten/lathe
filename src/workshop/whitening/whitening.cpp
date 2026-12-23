#include "workshop/whitening/whitening.h"
#include "graphics/grading/grading.h"
#include "graphics/probing/probing.h"
#include "workshop/filling/filling.h"
#include "workshop/journal/journal.h"
#include "workshop/playing/playing.h"
#include "stock/strings/writer/writer.h"

void workshop::whitening_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "white_pick",
			.title = "Pick white",
			.description = "Sets the temperature and tint of an entity's color grading so that light of the given color shows as gray. In the editor, the dropper on a Grading 3D takes the color from where the Game view is clicked. It is one step.",
			.keywords = "white balance color temperature tint gray dropper grading",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = whitening_pick,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the grading, as @id; it is given one when it has none", .required = true },
				{ .name = "red", .kind = argument_kind::NUMBER, .tip = "How much red light there is, before any grading; only the shares of the three matter", .required = true },
				{ .name = "green", .kind = argument_kind::NUMBER, .tip = "How much green light there is", .required = true },
				{ .name = "blue", .kind = argument_kind::NUMBER, .tip = "How much blue light there is", .required = true }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::whitening_pick ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	const float light [ 3 ] = { static_cast < float > ( playing_real ( given.get ( "red" ) ) ), static_cast < float > ( playing_real ( given.get ( "green" ) ) ), static_cast < float > ( playing_real ( given.get ( "blue" ) ) ) };
	float temperature = 0.0f;
	float tint = 0.0f;

	if ( !journal_entity ( *at.doc, id ).valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	if ( light [ 0 ] <= 0.0f || light [ 1 ] <= 0.0f || light [ 2 ] <= 0.0f ) {

		out.message = stock::text ( "there must be some red, green and blue light to make gray of" );

		return false;

	}

	bool gray = graphics::grading_white_find ( light, temperature, tint );
	stock::writer said;

	said.add ( "white is at " ).fixed ( static_cast < double > ( temperature ), 0 ).add ( " K with a tint of " ).fixed ( static_cast < double > ( tint ), 3 );

	if ( !gray )
		said.add ( ", as near to gray as that color gets" );

	out.message = said.take ( );

	return entity_filler ( *at.doc, id ).real ( "grading_3d.temperature", temperature ).real ( "grading_3d.tint", tint ).fine;

}

void workshop::whitening_aim ( shell& made, bool on ) {

	made.whitening = white_aim ( );
	made.whitening.id = on ? made.selected : 0;

	if ( !on )
		return;

	shell_show ( made, dock_view::GAME );
	shell_say ( made, "Click something white or gray in the Game view; Escape stops" );

}

bool workshop::whitening_point ( shell& made, bool hovered, bool started ) {

	white_aim& aim = made.whitening;

	if ( aim.id == 0 )
		return false;

	if ( made.play.playing || made.ui.keys.escape || aim.missed ) {

		if ( aim.missed )
			shell_say ( made, "There is no 3D picture there to pick white from" );

		aim = white_aim ( );

		return false;

	}

	if ( aim.found ) {

		stock::writer line;

		line.add ( "white_pick id=@" ).natural ( aim.id ).add ( " red=" ).fixed ( static_cast < double > ( aim.light [ 0 ] ), 6 ).add ( " green=" ).fixed ( static_cast < double > ( aim.light [ 1 ] ), 6 ).add ( " blue=" ).fixed ( static_cast < double > ( aim.light [ 2 ] ), 6 );
		aim = white_aim ( );
		shell_act ( made, line.get ( ) );

		return true;

	}

	if ( hovered )
		made.cursor = SHELL_CURSOR_AIM;

	if ( hovered && started ) {

		aim.pressed = true;
		aim.x = made.ui.pointer.x;
		aim.y = made.ui.pointer.y;

	}

	return hovered;

}

void workshop::whitening_look ( shell& made, graphics::canvas& paint ) {

	white_aim& aim = made.whitening;

	if ( aim.id == 0 )
		return;

	if ( aim.pressed ) {

		float x = 0.0f;
		float y = 0.0f;

		graphics::canvas_place ( paint, aim.x, aim.y, x, y );
		graphics::probing_ask ( paint.probe, x, y );
		aim.pressed = false;

		return;

	}

	graphics::probe_state state = graphics::probing_take ( paint.on, paint.probe, aim.light );

	aim.found = state == graphics::probe_state::FOUND;
	aim.missed = state == graphics::probe_state::MISSED;

}