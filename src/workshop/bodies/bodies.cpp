#include "workshop/bodies/bodies.h"
#include "workshop/figures/figures.h"
#include "workshop/keyframes/keyframes.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "stock/formats/json/json.h"
#include "stock/strings/writer/writer.h"

void workshop::bodies_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "body_part_set",
			.title = "Set body part",
			.description = "Says which joint of a character's skeleton is a part of the body, such as the left hand, where its name does not tell. Kept in the .body file beside the model; it is one step.",
			.keywords = "body map humanoid skeleton joint retarget part",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = bodies_part_set,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, as @id", .required = true },
				{ .name = "part", .tip = "The part, such as hips, left hand or right index 2", .required = true },
				{ .name = "joint", .tip = "The joint's name; empty when the skeleton has none" }
			}
		},
		{
			.name = "body_borrow",
			.title = "Borrow clips",
			.description = "Gives a character the clips of another model with a body, fitted to its own proportions and rest pose. Kept in the .body file beside the model; it is one step.",
			.keywords = "retarget borrow share clips animation other model body",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = bodies_borrow,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character that gets the clips, as @id", .required = true },
				{ .name = "path", .tip = "The model with the clips, in the game's folder", .required = true }
			}
		},
		{
			.name = "body_borrow_stop",
			.title = "Stop borrowing clips",
			.description = "Takes the clips of another model away from a character again. It is one step.",
			.keywords = "retarget borrow remove clips animation body",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = bodies_borrow_stop,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, as @id", .required = true },
				{ .name = "path", .tip = "The model it borrows from, as body_read lists it", .required = true }
			}
		},
		{
			.name = "body_read",
			.title = "Read body",
			.description = "Gives a character's body as JSON: the joint of every part, the spine from the hips up, the models it borrows clips from and what keeps it from borrowing.",
			.keywords = "body map humanoid skeleton joints list retarget",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = bodies_read,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, as @id", .required = true } }
		},
		{
			.name = "body_edit",
			.title = "Show body",
			.description = "Shows a character's body in the Animation view, the joint of every part and the models it borrows clips from, in place of its keys.",
			.keywords = "body map humanoid skeleton joints retarget view",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = bodies_show,
			.arguments = { { .name = "shown", .kind = argument_kind::TRUTH, .tip = "false goes back to the keys", .fallback = "true" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::bodies_write ( const stock::text& path, const stock::text& text, stock::text& why ) {

	stock::text full = animation::shelf_full ( path.get ( ) );
	os::file_error error = text.empty ( ) ? os::file_remove ( full ) : os::file_replace ( full, text.get ( ), text.size ( ) );

	if ( error != os::file_error::NONE ) {

		why = stock::writer ( ).add ( text.empty ( ) ? "cannot remove " : "cannot write " ).add ( full ).take ( );

		return false;

	}

	animation::shelf_forget ( path.get ( ) );

	return true;

}

bool workshop::bodies_open ( action_context& at, const action_values& given, body_edit& out, action_result& result ) {

	world::entity one = journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) );
	stock::list < uint8_t > bytes;

	if ( !one.valid ( ) ) {

		result.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	out.model = figures_model ( *at.doc->in, one, result );

	if ( !out.model )
		return false;

	out.body = out.model->body;
	out.path = animation::shelf_beside ( out.model->path, ".body" );

	if ( os::file_exists ( animation::shelf_full ( out.path.get ( ) ) ) && !content::mounting_fetch ( animation::shelf_full ( out.path.get ( ) ), "a body file", ANATOMY_FILE_MOST, bytes, result.message ) )
		return false;

	if ( !bytes.empty ( ) )
		out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}

bool workshop::bodies_store ( action_context& at, const body_edit& edit, const char* title, action_result& out ) {

	stock::text after;

	animation::anatomy_write ( edit.body, edit.model->bones, after );

	if ( after == edit.before || journal_file ( *at.doc, edit.path.get ( ), edit.before, after, bodies_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

int32_t workshop::bodies_part ( const char* name, action_result& out ) {

	int32_t part = animation::anatomy_part_find ( name );

	if ( part < 0 )
		out.message = stock::writer ( ).add ( "a body has no part named " ).add ( name ).add ( "; parts are hips, neck and head, and left or right shoulder, arm, forearm, hand, thigh, shin, foot, toe and thumb, index, middle, ring or little 1 to 3" ).take ( );

	return part;

}

bool workshop::bodies_part_set ( action_context& at, const action_values& given, action_result& out ) {

	const char* joint = given.get ( "joint" );
	int32_t part = bodies_part ( given.get ( "part" ), out );
	body_edit edit;

	if ( part < 0 || !bodies_open ( at, given, edit, out ) )
		return false;

	int32_t found = animation::skeletons_find ( edit.model->bones, joint );

	if ( joint [ 0 ] && found < 0 ) {

		out.message = stock::writer ( ).add ( "the model has no joint named " ).add ( joint ).take ( );

		return false;

	}

	edit.body.parts [ part ] = found;

	if ( !bodies_store ( at, edit, "Set body part", out ) )
		return false;

	out.message = stock::writer ( ).add ( "the " ).add ( animation::anatomy_part_name ( part ) ).add ( found >= 0 ? " is " : " is no joint" ).add ( joint ).take ( );

	return true;

}

bool workshop::bodies_borrow ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path ( given.get ( "path" ) );
	stock::list < models::model_clip > fitted;
	animation::shelf_face face;
	body_edit edit;

	if ( !bodies_open ( at, given, edit, out ) )
		return false;

	if ( path == edit.model->path || edit.body.borrowed.find ( path ) >= 0 ) {

		out.message = stock::writer ( ).add ( "the model already has the clips of " ).add ( path ).take ( );

		return false;

	}

	if ( !animation::shelf_borrow ( *edit.model, edit.body, path, fitted, face, out.message ) )
		return false;

	edit.body.borrowed.push ( path );

	if ( !bodies_store ( at, edit, "Borrow clips", out ) )
		return false;

	out.message = stock::writer ( ).add ( "borrowed " ).number ( fitted.count ( ) ).add ( fitted.count ( ) == 1 ? " clip of " : " clips of " ).add ( path ).take ( );

	return true;

}

bool workshop::bodies_borrow_stop ( action_context& at, const action_values& given, action_result& out ) {

	body_edit edit;

	if ( !bodies_open ( at, given, edit, out ) )
		return false;

	int32_t found = edit.body.borrowed.find ( stock::text ( given.get ( "path" ) ) );

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( "the model borrows no clips from " ).add ( given.get ( "path" ) ).take ( );

		return false;

	}

	int32_t face = animation::faces_find ( edit.body.faces, given.get ( "path" ) );
	int32_t fit = animation::fits_find ( edit.body.fits, given.get ( "path" ) );

	edit.body.borrowed.remove ( found );

	if ( face >= 0 )
		edit.body.faces.remove ( face );

	if ( fit >= 0 )
		edit.body.fits.remove ( fit );

	return bodies_store ( at, edit, "Stop borrowing clips", out );

}

bool workshop::bodies_read ( action_context& at, const action_values& given, action_result& out ) {

	body_edit edit;
	stock::json_writer to;

	if ( !bodies_open ( at, given, edit, out ) )
		return false;

	const stock::list < animation::skeleton_joint >& joints = edit.model->bones.joints;

	stock::json_begin_object ( to );
	stock::json_key ( to, "parts" );
	stock::json_begin_object ( to );

	for ( int32_t p = 0; p < ANATOMY_PARTS; p++ ) {

		stock::json_key ( to, animation::anatomy_part_name ( p ).get ( ) );
		stock::json_write_text ( to, edit.body.parts [ p ] >= 0 ? joints [ edit.body.parts [ p ] ].name.get ( ) : "" );

	}

	stock::json_end ( to );
	stock::json_key ( to, "spine" );
	stock::json_begin_list ( to );

	for ( int32_t joint : edit.body.spine )
		stock::json_write_text ( to, joints [ joint ].name.get ( ) );

	stock::json_end ( to );
	stock::json_key ( to, "borrow" );
	stock::json_begin_list ( to );

	for ( const stock::text& path : edit.body.borrowed )
		stock::json_write_text ( to, path.get ( ) );

	stock::json_end ( to );
	stock::json_key ( to, "fits" );
	animation::fits_write ( edit.body.fits, to );
	stock::json_key ( to, "problem" );
	stock::json_write_text ( to, edit.model->body_problem.get ( ) );
	stock::json_end ( to );
	out.value = to.out.take ( );
	out.message = out.value;

	return true;

}

bool workshop::bodies_show ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.animation ) {

		out.message = stock::text ( "there is no Animation view here" );

		return false;

	}

	at.animation->page = stock::equal ( given.get ( "shown" ), "true" ) ? figure_page::BODY : figure_page::KEYS;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::ANIMATION ) );

	return true;

}