#include "workshop/fleshing/fleshing.h"
#include "workshop/bodies/bodies.h"
#include "workshop/figures/figures.h"
#include "workshop/machining/machining.h"
#include "workshop/rigging/rigging.h"
#include "animation/flesh/growing/growing.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "stock/formats/json/json.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::fleshing_register ( action_registry& registry ) {

	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, as @id", .required = true };

	const action_row rows [ ] = {
		{
			.name = "flesh_make",
			.title = "Make flesh",
			.description = "Works out how a character's skin should bulge and crease when its joints bend, so elbows and shoulders keep their volume and twisted arms do not thin. It bends every joint many ways, lets the skin settle, and teaches a small network the shapes. Kept in the .flesh file beside the model; it is one step.",
			.keywords = "corrective shapes deform skin volume elbow candy wrapper collapse learn train muscle flesh",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = fleshing_make,
			.arguments = {
				id,
				{ .name = "poses", .kind = argument_kind::NUMBER, .tip = "How many ways each joint is bent, 16 to 512", .fallback = "256" },
				{ .name = "shapes", .kind = argument_kind::NUMBER, .tip = "The most shapes a joint may have, 1 to 12", .fallback = "8" }
			}
		},
		{
			.name = "flesh_remove",
			.title = "Remove flesh",
			.description = "Takes away what was learned of how a character's skin bends; the skin follows the joints alone again. It is one step.",
			.keywords = "corrective shapes deform skin remove flesh",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = fleshing_remove,
			.arguments = { id }
		},
		{
			.name = "flesh_read",
			.title = "Read flesh",
			.description = "Gives what was learned of a character's skin as JSON: each joint, how many points and shapes it moves, the farthest a point moves, and how much of the error is left in poses the network was not shown.",
			.keywords = "corrective shapes deform skin list error flesh",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = fleshing_read,
			.arguments = { id }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::fleshing_open ( action_context& at, const action_values& given, flesh_edit& out, action_result& result ) {

	world::entity one = journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) );
	stock::list < uint8_t > bytes;

	if ( !one.valid ( ) ) {

		result.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	out.model = figures_model ( *at.doc->in, one, result );

	if ( !out.model )
		return false;

	out.path = models::flesh_path ( out.model->path );

	if ( os::file_load ( animation::shelf_full ( out.path.get ( ) ), bytes ) == os::file_error::NONE )
		out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}

int32_t workshop::fleshing_count ( const action_values& given, const char* name, int32_t usual, int32_t least, int32_t most ) {

	if ( !machining_given ( given, name ) )
		return usual;

	return stock::clamp ( stock::round_to_int32 ( rigging_number ( given, name, static_cast < double > ( usual ) ) ), least, most );

}

stock::text workshop::fleshing_counts ( const models::flesh& of ) {

	return stock::writer ( ).number ( of.regions.count ( ) ).add ( of.regions.count ( ) == 1 ? " joint, " : " joints, " ).number ( models::flesh_shapes ( of ) ).add ( " shapes" ).take ( );

}

stock::text workshop::fleshing_kept ( const models::flesh& of ) {

	double total = 0.0;

	for ( const models::flesh_region& region : of.regions )
		total += static_cast < double > ( region.left );

	int32_t kept = of.regions.empty ( ) ? 0 : stock::round_to_int32 ( ( 1.0 - total / static_cast < double > ( of.regions.count ( ) ) ) * 100.0 );

	return stock::writer ( ).number ( kept ).add ( "% as settled" ).take ( );

}

stock::text workshop::fleshing_said ( const models::flesh& of ) {

	return stock::writer ( ).add ( fleshing_counts ( of ) ).add ( ", " ).add ( fleshing_kept ( of ) ).take ( );

}

bool workshop::fleshing_make ( action_context& at, const action_values& given, action_result& out ) {

	flesh_edit edit;
	models::model data;
	models::flesh made;
	animation::growing_choice with;
	stock::pack_writer packed;
	stock::text after;
	jobs::pool on;

	if ( !fleshing_open ( at, given, edit, out ) || !models::model_load ( edit.model->full, data, out.message ) )
		return false;

	with.poses = fleshing_count ( given, "poses", GROWING_POSES, GROWING_POSES_LEAST, GROWING_POSES_MOST );
	with.shapes = fleshing_count ( given, "shapes", with.shapes, 1, FLESH_SHAPES_MOST );
	on.start ( );

	bool fine = animation::growing_make ( data, with, on.running ( ) ? &on : nullptr, made, out.message );

	on.stop ( );

	if ( !fine )
		return false;

	models::flesh_write ( made, packed );
	after.set ( reinterpret_cast < const char* > ( packed.bytes.data ( ) ), packed.bytes.count ( ) );
	out.message = fleshing_said ( made );

	if ( after == edit.before || journal_file ( *at.doc, edit.path.get ( ), edit.before, after, bodies_write, "Make flesh" ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

bool workshop::fleshing_remove ( action_context& at, const action_values& given, action_result& out ) {

	flesh_edit edit;

	if ( !fleshing_open ( at, given, edit, out ) )
		return false;

	if ( edit.before.empty ( ) ) {

		out.message = stock::text ( "the character has no flesh to remove" );

		return false;

	}

	if ( journal_file ( *at.doc, edit.path.get ( ), edit.before, stock::text ( ), bodies_write, "Remove flesh" ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

bool workshop::fleshing_read ( action_context& at, const action_values& given, action_result& out ) {

	flesh_edit edit;
	stock::json_writer to;

	if ( !fleshing_open ( at, given, edit, out ) )
		return false;

	const models::flesh& flesh = edit.model->flesh;

	stock::json_begin_object ( to );
	stock::json_key ( to, "problem" );
	stock::json_write_text ( to, edit.model->flesh_problem.get ( ) );
	stock::json_key ( to, "joints" );
	stock::json_begin_list ( to );

	for ( const models::flesh_region& region : flesh.regions ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "joint" );
		stock::json_write_text ( to, region.joint.get ( ) );
		stock::json_key ( to, "points" );
		stock::json_write_integer ( to, region.points.count ( ) );
		stock::json_key ( to, "shapes" );
		stock::json_write_integer ( to, region.shapes.count ( ) );
		stock::json_key ( to, "farthest" );
		stock::json_write_number ( to, static_cast < double > ( region.most ) );
		stock::json_key ( to, "left" );
		stock::json_write_number ( to, static_cast < double > ( region.left ) );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out.value = to.out.take ( );
	out.message = out.value;

	return true;

}