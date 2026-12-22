#include "workshop/weighting/weighting.h"
#include "workshop/rigging/rigging.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "animation/bones/bones.h"
#include "animation/skins/skins.h"
#include "animation/weights/weights.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::weighting_register ( action_registry& registry ) {

	const argument_row mode = { .name = "mode", .kind = argument_kind::CHOICE, .tip = "add leans the points under the brush on the bone, remove takes them off it, smooth evens them with their neighbors", .fallback = "add", .choices = "add remove smooth" };
	const action_row rows [ ] = {
		{
			.name = "weights_brush",
			.title = "Weight brush",
			.description = "Takes up the weight brush for the selected skin in the 2D scene view, or puts it down: dragging over the skin leans its points on the picked bone, takes them off it or smooths them.",
			.menu = "Edit/Weight brush",
			.keywords = "skin weights paint brush bones influence",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = weighting_brush,
			.arguments = { mode }
		},
		{
			.name = "weights_pick",
			.title = "Pick weight bone",
			.description = "Chooses the bone the weight brush paints, and its reach and strength when given, and takes up the brush.",
			.keywords = "skin weights bone brush radius strength choose",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = weighting_pick,
			.arguments = {
				{ .name = "bone", .kind = argument_kind::ENTITY, .tip = "The bone the brush paints, as @id", .required = true },
				{ .name = "radius", .kind = argument_kind::NUMBER, .tip = "The brush's reach, in units", .least = 0.001, .most = 1000.0 },
				{ .name = "strength", .kind = argument_kind::NUMBER, .tip = "How much one dab moves a point's weight at the brush's middle, 0 to 1", .least = 0.0, .most = 1.0 }
			}
		},
		{
			.name = "weights_paint",
			.title = "Paint weights",
			.description = "Dabs the weight brush once on a skin where it is drawn now: the points within the radius lean more on the bone, less on it, or toward their neighbors, most at the middle. It is one step.",
			.keywords = "skin weights paint dab brush bone",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = weighting_paint,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the skin_2d, as @id", .required = true },
				{ .name = "bone", .kind = argument_kind::ENTITY, .tip = "One of the skin's bones, as @id", .required = true },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across in the world, in units", .required = true },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up in the world, in units", .required = true },
				{ .name = "radius", .kind = argument_kind::NUMBER, .tip = "The brush's reach, in units", .fallback = "0.5", .least = 0.001, .most = 1000.0 },
				{ .name = "strength", .kind = argument_kind::NUMBER, .tip = "How much the dab moves a point's weight at its middle, 0 to 1", .fallback = "0.5", .least = 0.0, .most = 1.0 },
				mode
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::weighting_mode ( const char* name, int32_t& out ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( !stock::equal ( name ? name : "", weighting_mode_name ( i ) ) )
			continue;

		out = i;

		return true;

	}

	return false;

}

const char* workshop::weighting_mode_name ( int32_t mode ) {

	const char* names [ 3 ] = { "add", "remove", "smooth" };

	return mode >= 0 && mode < 3 ? names [ mode ] : "";

}

int32_t workshop::weighting_dab ( world::world& in, world::entity skin, world::entity bone, double x, double y, float radius, float amount, int32_t mode, stock::text& why ) {

	animation::skin_data data;
	animation::skin_mesh mesh;

	if ( !animation::skins_read ( in, skin, data, why ) )
		return -1;

	int32_t slot = animation::skins_slot_of ( data, bone );

	if ( slot < 0 ) {

		why = stock::text ( "the bone is not one of the skin's bones; bind the skin to it with skin_bind first" );

		return -1;

	}

	if ( !animation::skins_mesh ( in, skin, mesh ) ) {

		why = stock::text ( "the skin cannot be drawn" );

		return -1;

	}

	stock::list < animation::skin_vertex > vertices = data.vertices;

	if ( !data.weighted ) {

		int32_t first = 0;

		while ( first < SKINS_BONES && !data.bones [ first ].valid ( ) )
			first++;

		vertices.clear ( );

		for ( int32_t i = 0; i < animation::skins_vertex_count ( data.columns, data.rows ); i++ ) {

			animation::skin_vertex one;

			one.slots [ 0 ] = static_cast < uint8_t > ( first < SKINS_BONES ? first : 0 );
			one.weights [ 0 ] = static_cast < uint16_t > ( SKINS_WHOLE );
			vertices.push ( one );

		}

	}

	float signed_amount = mode == BRUSHES_WEIGHTS_REMOVE ? -amount : amount;

	if ( !animation::weights_stroke ( vertices, mesh.points, data.columns, slot, x, y, static_cast < double > ( radius ), signed_amount, mode == BRUSHES_WEIGHTS_SMOOTH ) )
		return 0;

	if ( !animation::skins_weights_write ( in, skin, data.columns, data.rows, vertices ) ) {

		why = stock::text ( "the weights could not be stored" );

		return -1;

	}

	return 1;

}

bool workshop::weighting_brush ( action_context& at, const action_values& given, action_result& out ) {

	int32_t mode = BRUSHES_WEIGHTS_ADD;
	const char* named = given.get ( "mode" );

	if ( !at.weights ) {

		out.message = stock::text ( "there is no 2D scene view here" );

		return false;

	}

	weighting_mode ( named && named [ 0 ] ? named : "add", mode );

	if ( at.weights->held && at.weights->mode == mode )
		at.weights->held = false;
	else
		at.weights->held = true;

	at.weights->mode = mode;

	if ( at.weights->held && at.brush )
		at.brush->tool = BRUSHES_NONE;

	out.message = stock::text ( at.weights->held ? stock::writer ( ).add ( "holding the weight brush to " ).add ( weighting_mode_name ( mode ) ).get ( ) : "back to selecting and moving" );

	return true;

}

bool workshop::weighting_pick ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "bone" ) );
	world::entity bone = at.doc && at.doc->in ? journal_entity ( *at.doc, id ) : world::entity ( );

	if ( !at.weights ) {

		out.message = stock::text ( "there is no 2D scene view here" );

		return false;

	}

	if ( !bone.valid ( ) || !animation::bones_is ( *at.doc->in, bone ) ) {

		out.message = stock::text ( "that is not a bone in the scene" );

		return false;

	}

	const char* radius = given.get ( "radius" );
	const char* strength = given.get ( "strength" );

	at.weights->bone = id;

	if ( radius && radius [ 0 ] )
		at.weights->radius = static_cast < float > ( rigging_number ( given, "radius", at.weights->radius ) );

	if ( strength && strength [ 0 ] )
		at.weights->strength = static_cast < float > ( rigging_number ( given, "strength", at.weights->strength ) );

	at.weights->held = true;

	if ( at.brush )
		at.brush->tool = BRUSHES_NONE;

	out.message = stock::text ( stock::writer ( ).add ( "painting weights for " ).add ( naming_title ( *at.doc->in, bone ) ).get ( ) );

	return true;

}

bool workshop::weighting_paint ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	uint64_t bone_id = 0;
	world::entity skin = rigging_entity ( at, given, "id", id, out );
	world::entity bone = rigging_entity ( at, given, "bone", bone_id, out );
	world::world& in = *at.doc->in;
	int32_t mode = BRUSHES_WEIGHTS_ADD;
	stock::text why;

	if ( !skin.valid ( ) || !bone.valid ( ) )
		return false;

	weighting_mode ( given.get ( "mode" ), mode );

	stock::text before = journal_capture ( in, skin, in.types.skin_2d );
	int32_t done = weighting_dab ( in, skin, bone, rigging_number ( given, "x", 0.0 ), rigging_number ( given, "y", 0.0 ), static_cast < float > ( rigging_number ( given, "radius", 0.5 ) ), static_cast < float > ( rigging_number ( given, "strength", 0.5 ) ), mode, why );

	if ( done < 0 ) {

		out.message = why;

		return false;

	}

	if ( done == 0 ) {

		out.message = stock::text ( "no point of the skin is under the brush" );

		return false;

	}

	journal_record ( *at.doc, id, in.types.skin_2d, before, "Paint weights" );
	out.message = stock::text ( stock::writer ( ).add ( "painted " ).add ( naming_title ( in, skin ) ).add ( "'s weights for " ).add ( naming_title ( in, bone ) ).get ( ) );

	return true;

}