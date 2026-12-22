#include "workshop/roving/roving.h"
#include "workshop/docking/docking.h"
#include "workshop/figures/figures.h"
#include "workshop/journal/journal.h"
#include "workshop/machining/machining.h"
#include "workshop/rigging/rigging.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "stock/strings/writer/writer.h"

void workshop::roving_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The rove file in the game's folder, such as hero.rove", .required = true };
	const argument_row clip = { .name = "clip", .tip = "The clip, by its name in the model", .required = true };
	const action_row rows [ ] = {
		{
			.name = "rove_create",
			.title = "Create rove file",
			.description = "Writes a rove file that lists the clips of a character's model that move its hips, and gives the character a rove_3d that uses it. Clips that end as they begin loop. Giving it to the character is one step; the file stays.",
			.menu = "Component/Rove",
			.keywords = "rove motion search walk run locomotion clips",
			.needs = editing,
			.run = roving_create,
			.arguments = {
				path,
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character whose clips are listed, as @id", .required = true }
			}
		},
		{
			.name = "rove_set",
			.title = "Change rove settings",
			.description = "Changes how often a rove file is searched, how it fades and what counts in a search. What is left out stays. It is one step.",
			.keywords = "rove search fade response weight joints",
			.needs = editing,
			.run = roving_change,
			.arguments = {
				path,
				{ .name = "every", .kind = argument_kind::NUMBER, .tip = "Seconds between searches; kept when left out" },
				{ .name = "fade", .kind = argument_kind::NUMBER, .tip = "Seconds it takes to go over to a new place; kept when left out" },
				{ .name = "response", .kind = argument_kind::NUMBER, .tip = "How soon the character is expected to go as asked, in seconds; kept when left out" },
				{ .name = "keep", .kind = argument_kind::NUMBER, .tip = "How much closer another place has to be, as a share below 1; kept when left out" },
				{ .name = "travel", .kind = argument_kind::NUMBER, .tip = "How much going where it is asked counts; kept when left out" },
				{ .name = "pose", .kind = argument_kind::NUMBER, .tip = "How much looking like it does now counts; kept when left out" },
				{ .name = "joints", .tip = "The joints that are compared, split by commas; none compares both feet; kept when left out" }
			}
		},
		{
			.name = "rove_clip_add",
			.title = "Add clip to rove file",
			.description = "Adds a clip to the ones a rove file chooses from. It is one step.",
			.keywords = "rove clip list",
			.needs = editing,
			.run = roving_clip_add,
			.arguments = {
				path,
				clip,
				{ .name = "loop", .kind = argument_kind::TRUTH, .tip = "Whether it repeats; off for one that plays once", .fallback = "true" },
				{ .name = "bias", .kind = argument_kind::NUMBER, .tip = "Added to its cost, so that it is taken less often", .fallback = "0" },
				{ .name = "sideways", .kind = argument_kind::NUMBER, .tip = "Meters a second it goes sideways, for a clip that stays on the spot", .fallback = "0" },
				{ .name = "forward", .kind = argument_kind::NUMBER, .tip = "Meters a second it goes forward, for a clip that stays on the spot", .fallback = "0" }
			}
		},
		{
			.name = "rove_clip_set",
			.title = "Change clip of rove file",
			.description = "Changes how a rove file uses one of its clips. What is left out stays. It is one step.",
			.keywords = "rove clip loop bias speed",
			.needs = editing,
			.run = roving_clip_set,
			.arguments = {
				path,
				clip,
				{ .name = "loop", .kind = argument_kind::TRUTH, .tip = "Whether it repeats; kept when left out" },
				{ .name = "bias", .kind = argument_kind::NUMBER, .tip = "Added to its cost, so that it is taken less often; kept when left out" },
				{ .name = "sideways", .kind = argument_kind::NUMBER, .tip = "Meters a second it goes sideways, for a clip that stays on the spot; kept when left out" },
				{ .name = "forward", .kind = argument_kind::NUMBER, .tip = "Meters a second it goes forward, for a clip that stays on the spot; kept when left out" }
			}
		},
		{
			.name = "rove_clip_remove",
			.title = "Remove clip from rove file",
			.description = "Takes a clip out of the ones a rove file chooses from. It is one step.",
			.keywords = "rove clip delete",
			.needs = editing,
			.run = roving_clip_remove,
			.arguments = { path, clip }
		},
		{
			.name = "rove_edit",
			.title = "Edit rove file",
			.description = "Shows a rove file in the Rove view, with one of its clips selected and a speed tried on it.",
			.keywords = "rove edit open view search inspect",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = roving_show,
			.arguments = {
				path,
				{ .name = "clip", .tip = "A clip to select" },
				{ .name = "sideways", .kind = argument_kind::NUMBER, .tip = "The speed to try sideways, in meters a second" },
				{ .name = "forward", .kind = argument_kind::NUMBER, .tip = "The speed to try forward, in meters a second" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::roving_load ( const char* path, roving_edit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	out = roving_edit ( );

	if ( !path [ 0 ] ) {

		why = stock::text ( "the rove file needs a path" );

		return false;

	}

	out.path = stock::text ( path );

	if ( os::file_load ( animation::shelf_full ( path ), bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "there is no rove file at " ).add ( path ).add ( "; rove_create makes one" ).take ( );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return animation::roving_read ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::roving_store ( action_context& at, roving_edit& edit, const char* title, action_result& out ) {

	stock::text after;

	if ( !animation::roving_fine ( edit.made, out.message ) )
		return false;

	animation::roving_write ( edit.made, after );

	if ( after == edit.before || journal_file ( *at.doc, edit.path.get ( ), edit.before, after, machining_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

int32_t workshop::roving_clip_pick ( const roving_edit& edit, const char* name, action_result& out ) {

	int32_t found = animation::roving_clip_find ( edit.made, name );

	if ( found < 0 )
		out.message = stock::writer ( ).add ( "the rove file does not list a clip named " ).add ( name ).take ( );

	return found;

}

void workshop::roving_clip_values ( const action_values& given, animation::rove_clip& into ) {

	if ( machining_given ( given, "loop" ) )
		into.loop = stock::equal ( given.get ( "loop" ), "true" );

	into.bias = static_cast < float > ( rigging_number ( given, "bias", static_cast < double > ( into.bias ) ) );
	into.going [ 0 ] = static_cast < float > ( rigging_number ( given, "sideways", static_cast < double > ( into.going [ 0 ] ) ) );
	into.going [ 1 ] = static_cast < float > ( rigging_number ( given, "forward", static_cast < double > ( into.going [ 1 ] ) ) );

}

void workshop::roving_joints_read ( const char* typed, stock::list < stock::text >& out ) {

	stock::text all = stock::text ( typed );
	int32_t at = 0;

	out.clear ( );

	while ( !( all == "none" ) && at < all.size ( ) ) {

		int32_t comma = all.find ( ",", at );
		int32_t next = comma < 0 ? all.size ( ) : comma;
		int32_t end = next;

		while ( at < end && typed [ at ] == ' ' )
			at++;

		while ( end > at && typed [ end - 1 ] == ' ' )
			end--;

		if ( end > at )
			out.push ( all.part ( at, end - at ) );

		at = next + 1;

	}

}

bool workshop::roving_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );
	animation::roving made;
	stock::text written;

	if ( !path [ 0 ] || os::file_exists ( animation::shelf_full ( path ) ) ) {

		out.message = path [ 0 ] ? stock::writer ( ).add ( "there is already a file at " ).add ( path ).take ( ) : stock::text ( "the rove file needs a path" );

		return false;

	}

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	const animation::shelf_model* model = figures_model ( *at.doc->in, one, out );

	if ( !model )
		return false;

	animation::roving_list ( *model, made );

	if ( made.clips.empty ( ) ) {

		out.message = stock::text ( "the model has no clips that move its hips" );

		return false;

	}

	animation::roving_write ( made, written );

	if ( !machining_write ( stock::text ( path ), written, out.message ) )
		return false;

	if ( ( !world::world_has ( *at.doc->in, one, at.doc->in->types.rove_3d ) && !journal_add ( *at.doc, id, "rove_3d" ) ) || !journal_set ( *at.doc, id, "rove_3d.rove", actions_quoted ( stock::text ( path ) ).get ( ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::text ( path );
	out.message = stock::writer ( ).add ( "listed " ).number ( made.clips.count ( ) ).add ( made.clips.count ( ) == 1 ? " clip in " : " clips in " ).add ( path ).take ( );

	return true;

}

bool workshop::roving_change ( action_context& at, const action_values& given, action_result& out ) {

	roving_edit edit;

	if ( !roving_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	const char* names [ 6 ] = { "every", "fade", "response", "keep", "travel", "pose" };
	float* values [ 6 ] = { &edit.made.every, &edit.made.fade, &edit.made.response, &edit.made.keep, &edit.made.travel, &edit.made.pose };

	for ( int32_t v = 0; v < 6; v++ )
		*values [ v ] = static_cast < float > ( rigging_number ( given, names [ v ], static_cast < double > ( *values [ v ] ) ) );

	if ( machining_given ( given, "joints" ) )
		roving_joints_read ( given.get ( "joints" ), edit.made.joints );

	out.message = stock::writer ( ).add ( "changed " ).add ( edit.path ).take ( );

	return roving_store ( at, edit, "Change rove settings", out );

}

bool workshop::roving_clip_add ( action_context& at, const action_values& given, action_result& out ) {

	roving_edit edit;
	animation::rove_clip made;

	if ( !roving_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	made.clip = stock::text ( given.get ( "clip" ) );
	roving_clip_values ( given, made );
	out.value = made.clip;
	out.message = stock::writer ( ).add ( "added " ).add ( made.clip ).take ( );
	edit.made.clips.push ( stock::move ( made ) );

	return roving_store ( at, edit, "Add clip to rove file", out );

}

bool workshop::roving_clip_set ( action_context& at, const action_values& given, action_result& out ) {

	roving_edit edit;

	if ( !roving_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = roving_clip_pick ( edit, given.get ( "clip" ), out );

	if ( found < 0 )
		return false;

	roving_clip_values ( given, edit.made.clips [ found ] );
	out.value = edit.made.clips [ found ].clip;
	out.message = stock::writer ( ).add ( "changed " ).add ( out.value ).take ( );

	return roving_store ( at, edit, "Change clip of rove file", out );

}

bool workshop::roving_clip_remove ( action_context& at, const action_values& given, action_result& out ) {

	roving_edit edit;

	if ( !roving_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = roving_clip_pick ( edit, given.get ( "clip" ), out );

	if ( found < 0 )
		return false;

	edit.made.clips.remove ( found );
	out.message = stock::writer ( ).add ( "removed " ).add ( given.get ( "clip" ) ).take ( );

	return roving_store ( at, edit, "Remove clip from rove file", out );

}

bool workshop::roving_show ( action_context& at, const action_values& given, action_result& out ) {

	roving_edit edit;
	int32_t clip = -1;

	if ( !at.roving ) {

		out.message = stock::text ( "there is no Rove view here" );

		return false;

	}

	roving_sheet& sheet = *at.roving;

	if ( !roving_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	if ( machining_given ( given, "clip" ) && ( clip = roving_clip_pick ( edit, given.get ( "clip" ), out ) ) < 0 )
		return false;

	if ( !( sheet.path == edit.path ) ) {

		sheet.path = edit.path;
		sheet.frame = -1;

	}

	sheet.clip = clip;
	sheet.tried [ 0 ] = static_cast < float > ( rigging_number ( given, "sideways", static_cast < double > ( sheet.tried [ 0 ] ) ) );
	sheet.tried [ 1 ] = static_cast < float > ( rigging_number ( given, "forward", static_cast < double > ( sheet.tried [ 1 ] ) ) );

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::ROVE ) );

	out.message = stock::writer ( ).add ( "editing " ).add ( edit.path ).take ( );

	return true;

}