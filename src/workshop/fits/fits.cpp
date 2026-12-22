#include "workshop/fits/fits.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/machining/machining.h"
#include "workshop/rigging/rigging.h"
#include "stock/strings/writer/writer.h"

void workshop::fits_register ( action_registry& registry ) {

	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The character that has the clips, as @id", .required = true };
	const argument_row path = { .name = "path", .tip = "The model it borrows from, as body_read lists it", .required = true };
	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;

	const action_row rows [ ] = {
		{
			.name = "body_fit_set",
			.title = "Set clip fit",
			.description = "Changes how the clips borrowed from one model are fitted to a character: how far it travels, how high the hips are, how far apart the feet stand and how closely hands keep to what they touch. What is left out stays as it is. Kept in the .body file beside the model; it is one step.",
			.keywords = "retarget borrow fit stride hips feet hands contact touch adjust",
			.needs = editing,
			.run = fits_set,
			.arguments = {
				id,
				path,
				{ .name = "travel", .kind = argument_kind::NUMBER, .tip = "Times the hips and feet travel along the ground; 1 goes by the length of the legs" },
				{ .name = "rise", .kind = argument_kind::NUMBER, .tip = "Meters the hips are higher, the feet staying where they are" },
				{ .name = "apart", .kind = argument_kind::NUMBER, .tip = "Meters the feet are farther apart" },
				{ .name = "touch", .kind = argument_kind::NUMBER, .tip = "How much of the way hands are moved to touch this body where they touch the other, 0 to 1" }
			}
		},
		{
			.name = "body_fit_part_set",
			.title = "Set clip fit of a part",
			.description = "Changes how one part of a character follows the clips borrowed from one model: how much of the movement it takes, and a turn added to it and everything below it. What is left out stays as it is. It is one step.",
			.keywords = "retarget borrow fit part offset turn weight adjust",
			.needs = editing,
			.run = fits_part_set,
			.arguments = {
				id,
				path,
				{ .name = "part", .tip = "The part, such as left arm or neck", .required = true },
				{ .name = "weight", .kind = argument_kind::NUMBER, .tip = "How much of the movement it takes, from 0 for none to 1" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Degrees it is turned about the model's x axis" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Degrees it is turned about the model's y axis" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Degrees it is turned about the model's z axis" }
			}
		},
		{
			.name = "body_fit_reset",
			.title = "Reset clip fit",
			.description = "Drops every change to how the clips borrowed from one model are fitted. It is one step.",
			.keywords = "retarget borrow fit reset default",
			.needs = editing,
			.run = fits_reset,
			.arguments = { id, path }
		},
		{
			.name = "body_fit_edit",
			.title = "Show clip fit",
			.description = "Shows how the clips borrowed from one model are fitted, in the Animation view's Body page.",
			.keywords = "retarget borrow fit view edit",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = fits_show,
			.arguments = { { .name = "path", .tip = "The model borrowed from; empty goes back to the parts" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::fits_open ( action_context& at, const action_values& given, body_edit& edit, animation::body_fit& out, action_result& result ) {

	const char* path = given.get ( "path" );

	if ( !bodies_open ( at, given, edit, result ) )
		return false;

	if ( edit.body.borrowed.find ( stock::text ( path ) ) < 0 ) {

		result.message = stock::writer ( ).add ( "the model borrows no clips from " ).add ( path ).take ( );

		return false;

	}

	int32_t found = animation::fits_find ( edit.body.fits, path );

	if ( found >= 0 )
		out = edit.body.fits [ found ];

	out.path = stock::text ( path );

	return true;

}

bool workshop::fits_numbers ( const action_values& given, const fit_number* numbers, int32_t count ) {

	bool any = false;

	for ( int32_t n = 0; n < count; n++ ) {

		if ( !machining_given ( given, numbers [ n ].name ) )
			continue;

		*numbers [ n ].value = static_cast < float > ( rigging_number ( given, numbers [ n ].name, 0.0 ) );
		any = true;

	}

	return any;

}

bool workshop::fits_store ( action_context& at, body_edit& edit, const animation::body_fit& fit, const char* title, action_result& out ) {

	stock::list < animation::body_fit >& kept = edit.body.fits;
	int32_t found = animation::fits_find ( kept, fit.path.get ( ) );

	if ( !animation::fits_right ( fit, out.message ) )
		return false;

	if ( found >= 0 )
		kept.remove ( found );

	if ( !animation::fits_usual ( fit ) )
		kept.push ( fit );

	return bodies_store ( at, edit, title, out );

}

bool workshop::fits_set ( action_context& at, const action_values& given, action_result& out ) {

	body_edit edit;
	animation::body_fit fit;
	const fit_number numbers [ 4 ] = { { "travel", &fit.travel }, { "rise", &fit.rise }, { "apart", &fit.apart }, { "touch", &fit.touch } };

	if ( !fits_open ( at, given, edit, fit, out ) )
		return false;

	if ( !fits_numbers ( given, numbers, 4 ) ) {

		out.message = stock::text ( "give travel, rise, apart or touch" );

		return false;

	}

	return fits_store ( at, edit, fit, "Set clip fit", out );

}

bool workshop::fits_part_set ( action_context& at, const action_values& given, action_result& out ) {

	int32_t part = bodies_part ( given.get ( "part" ), out );
	body_edit edit;
	animation::body_fit fit;
	animation::body_fit_part one;
	const fit_number numbers [ 4 ] = { { "weight", &one.weight }, { "x", &one.turn.x }, { "y", &one.turn.y }, { "z", &one.turn.z } };

	if ( part < 0 || !fits_open ( at, given, edit, fit, out ) )
		return false;

	int32_t found = animation::fits_part_find ( fit, part );

	if ( found >= 0 ) {

		one = fit.parts [ found ];
		fit.parts.remove ( found );

	}

	one.part = part;

	if ( !fits_numbers ( given, numbers, 4 ) ) {

		out.message = stock::text ( "give weight, x, y or z" );

		return false;

	}

	if ( one.weight != 1.0f || stock::length ( one.turn ) != 0.0f )
		fit.parts.push ( one );

	return fits_store ( at, edit, fit, "Set clip fit of a part", out );

}

bool workshop::fits_reset ( action_context& at, const action_values& given, action_result& out ) {

	body_edit edit;
	animation::body_fit fit;

	if ( !fits_open ( at, given, edit, fit, out ) )
		return false;

	int32_t found = animation::fits_find ( edit.body.fits, fit.path.get ( ) );

	if ( found < 0 ) {

		out.message = stock::text ( "nothing about the fit is changed" );

		return false;

	}

	edit.body.fits.remove ( found );

	return bodies_store ( at, edit, "Reset clip fit", out );

}

bool workshop::fits_show ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.animation ) {

		out.message = stock::text ( "there is no Animation view here" );

		return false;

	}

	at.animation->face = face_sheet ( );
	at.animation->fit = stock::text ( given.get ( "path" ) );
	at.animation->page = figure_page::BODY;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::ANIMATION ) );

	return true;

}