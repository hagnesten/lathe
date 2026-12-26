#include "workshop/equipping/equipping.h"
#include "animation/skeletal/shelf/shelf.h"
#include "play/breaking/breaking.h"
#include "play/drawing/drawing.h"
#include "play/forming/forming.h"
#include "play/heights/heights.h"
#include "play/bodies/bodies.h"
#include "play/strands/strands.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "world/links/transforms/transforms.h"
#include "world/store/store.h"
#include "workshop/browsing/browsing.h"
#include "workshop/journal/journal.h"
#include "workshop/making/making.h"
#include "workshop/measuring/measuring.h"
#include "workshop/playing/playing.h"
#include "workshop/rigging/rigging.h"
#include "graphics/solids/solids.h"
#include "models/lands/measures/measures.h"
#include "models/lands/plans/plans.h"
#include "models/lands/surveys/surveys.h"
#include "os/files/files/files.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::equipping_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "body_add",
			.title = "Add physics body",
			.description = "Gives an entity a rigid body and a collider fitted to what it shows: a box for a cube, a ball for a sphere, a cylinder or a cone for those, a thin static box for a plane, a model's own triangles when it is static and a hull around it when it moves, or convex pieces of it when asked, and a box or a circle for a 2D shape. A part gets only the collider, which moves with the body above it. It is one step.",
			.menu = "Entity/Physics/Physics body",
			.keywords = "physics rigid body collider collision gravity fall dynamic static kinematic part compound",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_body,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to give a body, as @id", .required = true },
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "How the body moves: dynamic falls and is pushed, kinematic moves only at its own velocity, static never moves, part joins the body of an entity above it", .fallback = "dynamic", .choices = "dynamic kinematic static part", .listed = true },
				{ .name = "pieces", .kind = argument_kind::TRUTH, .tip = "true splits its model into convex pieces, so hollows stay open while it moves", .fallback = "false" }
			}
		},
		{
			.name = "joint_add",
			.title = "Add joint",
			.description = "Joins an entity with a physics body to another or to the world, at the entity's center until the joint's anchor is moved. A gear is made as an entity of its own. A 2D body takes fixed, hinge, slider, distance, spring, pull, gear, wheel, rub and follow. It is one step.",
			.menu = "Entity/Physics/Joint",
			.keywords = "physics joint hinge door slider rope spring ball cone gear wheel motor limit connect attach",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_joint,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity whose body to join, as @id; for a gear, one that carries a hinge, wheel or slider", .required = true },
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What the joint leaves free: hinge turns about an axis, slider moves along one, ball turns every way, cone turns within a cone, wheel turns and springs, per_axis is set axis by axis, distance and spring hold a length, pull draws to a point, gear turns one joint with another, fixed leaves nothing; in 2D rub slows it against the other and follow draws it to a place and an angle", .fallback = "hinge", .choices = "fixed hinge slider ball distance spring cone pull gear wheel per_axis rub follow", .listed = true },
				{ .name = "to", .kind = argument_kind::ENTITY, .tip = "The entity to join it to, as @id; none for the world", .fallback = "none" }
			}
		},
		{
			.name = "walker_add",
			.title = "Add walker",
			.description = "Makes an entity walk, jump, climb steps and stand on what carries it, as a capsule from its origin up. With no entity it makes one 1.8 meters tall, shown as a cylinder. It is one step.",
			.menu = "Entity/Physics/Walker",
			.keywords = "physics walker player character move walk jump crouch steps slope feet capsule",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_walker,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity that walks, its origin at its feet, as @id; none to make one", .fallback = "none" } }
		},
		{
			.name = "thrown_add",
			.title = "Add thrown object",
			.description = "Makes an entity fly, bounce, slide and come to rest as a ball that fits what it shows, thrown at the velocity set in the inspector. It is one step.",
			.menu = "Entity/Physics/Thrown object",
			.keywords = "physics thrown throw grenade ball projectile arc bounce fly launch",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_thrown,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to throw, as @id", .required = true } }
		},
		{
			.name = "zone_add",
			.title = "Add force zone",
			.description = "Makes the space of an entity push, draw or float the bodies inside, or a ladder walkers climb, with a sensor collider that fits what it shows. With no entity it makes one: a push or a pull 4 meters wide, water 10 meters wide and 2 deep, a wind that blows everywhere, or a ladder 4 meters high. It is one step.",
			.menu = "Entity/Physics/Force zone",
			.keywords = "physics force zone field area wind fan gravity magnet explosion water buoyancy float swim river current drag ladder climb vine",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_zone,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What it does to the bodies inside: push drives them one way, draw pulls them to its middle, water floats the light ones, wind blows on cloth, climb is a ladder for walkers", .fallback = "push", .choices = "push draw water wind climb", .listed = true },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity whose space becomes the zone, as @id; none to make one", .fallback = "none" },
				{ .name = "flat", .kind = argument_kind::TRUTH, .tip = "With no entity, make it for the 2D world", .fallback = "false" }
			}
		},
		{
			.name = "enclosure_add",
			.title = "Add enclosure",
			.description = "Gives what is under an entity physics of its own that moves along with it: the inside of a ship, a train or a planet. It gathers what comes into its box, which fits the entity's collider, or is 10 meters wide and 4 high. It is one step.",
			.menu = "Entity/Physics/Enclosure",
			.keywords = "physics enclosure frame local space ship train elevator plane vehicle interior station planet gravity moving platform room world",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_enclosure,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity that carries it, as @id; none to make one", .fallback = "none" },
				{ .name = "flat", .kind = argument_kind::TRUTH, .tip = "With no entity, make it for the 2D world", .fallback = "false" }
			}
		},
		{
			.name = "surface_add",
			.title = "Add conveyor or one-way ground",
			.description = "Makes the collider of an entity a conveyor or one-way ground, and gives it a collider that fits what it shows when it has none. With no entity it makes a slab 4 meters wide. It is one step.",
			.menu = "Entity/Physics/Conveyor",
			.keywords = "physics surface conveyor belt treadmill turntable escalator one-way platform jump through pass drop",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_surface,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What its surface does: conveyor carries what lies on it, one_way holds bodies from above and lets them pass from every other side", .fallback = "conveyor", .choices = "conveyor one_way", .listed = true },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with a collider or a tile map, as @id; none to make one", .fallback = "none" },
				{ .name = "flat", .kind = argument_kind::TRUTH, .tip = "With no entity, make it for the 2D world", .fallback = "false" }
			}
		},
		{
			.name = "rope_add",
			.title = "Add rope",
			.description = "Ties a rope to an entity, with its far end on another entity or hanging free 2 meters long. With no entity it makes one 3 meters up. It is one step.",
			.menu = "Entity/Physics/Rope",
			.keywords = "physics rope cable chain wire cord string crane winch hang swing bridge cut snap",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_rope,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity it starts at, as @id; none to make one", .fallback = "none" },
				{ .name = "to", .kind = argument_kind::ENTITY, .tip = "The entity its far end is tied to, as @id; none to let it hang", .fallback = "none" },
				{ .name = "slack", .kind = argument_kind::NUMBER, .tip = "How much longer than the distance between the two it is, in percent", .fallback = "10" },
				{ .name = "along", .kind = argument_kind::ENTITY, .tip = "An entity with a path_3d to lay it along, as @id; with no id the rope goes on the path itself", .fallback = "none" },
				{ .name = "flat", .kind = argument_kind::TRUTH, .tip = "With no entity, make it for the 2D world", .fallback = "false" }
			}
		},
		{
			.name = "cloth_add",
			.title = "Add cloth",
			.description = "Makes an entity cloth: a sheet 2 meters wide, or the model it shows. With no entity it makes a sheet 3 meters up. It is one step.",
			.menu = "Entity/Physics/Cloth",
			.keywords = "physics cloth fabric flag curtain cape banner sail sheet tablecloth drape textile",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_cloth,
			.arguments = {
				{ .name = "hold", .kind = argument_kind::CHOICE, .tip = "What of a sheet stays with its entity: nothing, its top edge, its upper corners, its left edge or all four edges", .fallback = "top", .choices = "loose top corners side round" },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to make cloth, as @id; none to make a sheet", .fallback = "none" }
			}
		},
		{
			.name = "soft_add",
			.title = "Add soft body",
			.description = "Makes an entity a soft body: the ball, box or model it shows, in place of its rigid body and collider. With no entity it makes one 3 meters up. It is one step.",
			.menu = "Entity/Physics/Soft body",
			.keywords = "physics soft body jelly rubber foam squishy deform bounce flesh balloon tire",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_soft,
			.arguments = {
				{ .name = "shape", .kind = argument_kind::CHOICE, .tip = "What to make with no entity: a ball or a box", .fallback = "ball", .choices = "ball box" },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to make soft, as @id; none to make one a meter wide", .fallback = "none" }
			}
		},
		{
			.name = "liquid_add",
			.title = "Add liquid",
			.description = "Makes a pool of liquid a meter wide, or turns the box an entity shows into liquid. A spout pours into the liquid it is given, or into one of its own; a meter measures the liquid it is given, or all. It is one step.",
			.menu = "Entity/Physics/Liquid",
			.keywords = "physics liquid fluid water oil honey lava pour fill tank glass tap faucet drain splash particles",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_liquid,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What to make: a pool that fills a box, a spout that pours, or a meter that measures how much is inside it", .fallback = "pool", .choices = "pool spout meter", .listed = true },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "For a pool, the box to turn into liquid; for a spout or a meter, the liquid it belongs to, as @id", .fallback = "none" }
			}
		},
		{
			.name = "ahead_add",
			.title = "Let players push it at once",
			.description = "In a networked game, lets the computers of players near an entity move its body in the same tick they push it, and put it right when the server says otherwise. It gives the entity a net_entity too, so the server sends it. It is one step.",
			.menu = "Entity/Physics/Pushed by players at once",
			.keywords = "network multiplayer online physics predict crate ball push replicate client",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_ahead,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity, as @id", .required = true },
				{ .name = "reach", .kind = argument_kind::NUMBER, .tip = "How near a player has to be, in meters", .fallback = "8", .least = 0.0, .most = 1000.0 }
			}
		},
		{
			.name = "alike_add",
			.title = "Same shape for all players",
			.description = "In a networked game, lets the server send the shape of a cloth or a liquid again and again, so that its folds, tears and drops are the same for every player. It gives a net_entity to the entity and to the pins, spouts and meters that name it, so the server sends them. It is one step.",
			.menu = "Entity/Physics/Same shape for all players",
			.keywords = "network multiplayer online cloth flag curtain water liquid drops replicate sync tear",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_alike,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The cloth or liquid, as @id", .required = true },
				{ .name = "most", .kind = argument_kind::NUMBER, .tip = "The most it may cost each player, in kilobytes a second; 0 sets no limit", .fallback = "32", .least = 0.0, .most = 100000.0 }
			}
		},
		{
			.name = "heights_add",
			.title = "Add ground from heights",
			.description = "Makes ground that things stand and roll on from a gray picture: black is low, white is high, and clear parts are holes. It also takes height files: .r16, .raw, .r8, .r32, .hgt and .asc. It is as deep as the shape of the picture asks for. With shown it also writes a .land file beside the picture and shows the ground from it. It is one step.",
			.menu = "Entity/Physics/Ground from heights",
			.keywords = "physics terrain landscape heightmap height field hills ground collider raw r16 hgt asc elevation",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_heights,
			.arguments = {
				{ .name = "picture", .tip = "The picture's file in the game; none to pick one later in the inspector", .fallback = "none" },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to give it to, as @id; none to make one", .fallback = "none" },
				{ .name = "width", .kind = argument_kind::NUMBER, .tip = "How wide it is, in meters; 0 takes what the file says, or 100", .fallback = "0", .least = 0.0, .most = 100000.0 },
				{ .name = "height", .kind = argument_kind::NUMBER, .tip = "How high white stands above black, in meters; 0 takes what the file says, or 10", .fallback = "0", .least = 0.0, .most = 100000.0 },
				{ .name = "shown", .kind = argument_kind::TRUTH, .tip = "Show the ground too, in tiles that lose triangles far away", .fallback = "false" }
			}
		},
		{
			.name = "heights_write",
			.title = "Write heights to a file",
			.description = "Writes a picture or file of heights again in another form for other programs: a 16-bit .png, .r16 or .raw with the low byte first, or .r32.",
			.keywords = "terrain landscape heightmap export save raw r16 r32 png elevation",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = equipping_heights_write,
			.arguments = {
				{ .name = "picture", .tip = "The heights to read, in the game's folder", .required = true },
				{ .name = "path", .tip = "Where they go in the game's folder, ending .png, .r16, .raw or .r32", .required = true }
			}
		},
		{
			.name = "breakable_add",
			.title = "Add breakable",
			.description = "Makes an entity break into pieces when it is hit hard: the cube, ball, cylinder, cone or model it shows, with a collider that fits it when it has none. With no entity it makes a wall 4 meters wide, or a pane of glass in a frame's size. It is one step.",
			.menu = "Entity/Physics/Breakable",
			.keywords = "physics break destroy destruction shatter fracture smash glass wall debris rubble crumble explode",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_breakable,
			.arguments = {
				{ .name = "hold", .kind = argument_kind::CHOICE, .tip = "Where a thing that does not move is fixed: nowhere, at its bottom, top, two sides or all round; auto holds stone at its bottom and glass all round", .fallback = "auto", .choices = "auto loose bottom top sides round" },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to make breakable, as @id; none to make a wall or a pane", .fallback = "none" },
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What it breaks like: stone into lumps, glass at a light hit into shards that crowd around it", .fallback = "stone", .choices = "stone glass", .listed = true }
			}
		},
		{
			.name = "hit_send",
			.title = "Send a hit",
			.description = "While playing, hits an entity at a point as a shot would, on the next tick: a body is pushed and turned, a breakable thing breaks when the hit is harder than its strength, and a character reacts.",
			.menu = "Play/Network/Send a hit",
			.keywords = "hit shot bullet strike punch impulse push break glass ragdoll physics",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = equipping_hit,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to hit, as @id", .required = true },
				{ .name = "impulse", .tip = "Which way and how hard, in newton seconds, as \"x y z\"; a rifle shot is about 4", .fallback = "0 0 -4" },
				{ .name = "at", .tip = "Where in the world, as \"x y z\"; its middle when left out", .fallback = "none" }
			}
		},
		{
			.name = "arm_add",
			.title = "Add robot arm",
			.description = "Makes an arm of bars on hinges with servos, and a ball its last bar reaches for. In 3D it stands on a foot that turns. It is one step.",
			.menu = "Entity/Physics/Robot arm",
			.keywords = "physics robot arm servo motor crane gripper reach machine excavator articulation inverse kinematics",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_arm,
			.arguments = {
				{ .name = "joints", .kind = argument_kind::WHOLE, .tip = "How many joints it has, 2 to 12", .fallback = "5" },
				{ .name = "flat", .kind = argument_kind::TRUTH, .tip = "Make it for the 2D world", .fallback = "false" }
			}
		},
		{
			.name = "vehicle_add",
			.title = "Add vehicle",
			.description = "Makes an entity a vehicle that faces its -z: a dynamic body with a collider that fits what it shows, and wheels under it that fit its size. With no entity it makes a plain car. It is one step.",
			.menu = "Entity/Physics/Vehicle",
			.keywords = "physics vehicle car truck tank tracks hover wheels suspension tire engine gearbox drive steer",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = equipping_vehicle,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What carries it: four wheels, two tracks of five wheels, or air under its corners", .fallback = "wheels", .choices = "wheels tracks hover", .listed = true },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to drive, as @id; none to make one 4 meters long", .fallback = "none" }
			}
		}
	};

	actions_rows ( registry, rows );

}

const char* workshop::equipping_model_of ( const world::world& in, world::entity one ) {

	world::store_handle handle;

	if ( in.types.model_3d < 0 || !world::world_has ( in, one, in.types.model_3d ) )
		return "";

	stock::bytes_copy ( &handle, world::world_read ( in, one, in.types.model_3d ), 8 );

	return world::store_text ( in.data, handle );

}

bool workshop::equipping_body ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* kinds [ EQUIPPING_BODY_KINDS ] = { "dynamic", "kinematic", "static", "part" };
	const char* asked = given.get ( "kind" );
	const char* split = given.get ( "pieces" );
	bool pieces = split && stock::equal ( split, "true" );
	int32_t kind = 0;

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	for ( int32_t i = 0; i < EQUIPPING_BODY_KINDS; i++ )
		if ( asked && stock::equal ( asked, kinds [ i ] ) )
			kind = i;

	bool flat = ( in.types.shape_2d >= 0 && world::world_has ( in, one, in.types.shape_2d ) ) || ( in.types.position_2d >= 0 && world::world_has ( in, one, in.types.position_2d ) );

	if ( kind == EQUIPPING_BODY_PART )
		return equipping_part ( at, id, flat, pieces, out );

	const char* named = "";

	if ( !equipping_collider ( at, id, flat, kind == lathe::BODY_STATIC, pieces, named, out ) )
		return false;

	if ( stock::equal ( named, EQUIPPING_THIN_BOX ) )
		kind = lathe::BODY_STATIC;

	stock::writer chosen;

	chosen.number ( kind );

	if ( !journal_set ( *at.doc, id, flat ? "rigid_body_2d.kind" : "rigid_body_3d.kind", chosen.get ( ) ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "gave it a " ).add ( kinds [ kind ] ).add ( flat ? " 2D body with a " : " body with a " ).add ( named ).get ( ) );

	return true;

}

bool workshop::equipping_part ( action_context& at, uint64_t id, bool flat, bool pieces, action_result& out ) {

	const world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, id );
	int32_t rigid = flat ? in.types.rigid_body_2d : in.types.rigid_body_3d;
	world::entity above = world::hierarchy_parent ( in, one );
	const char* named = "";
	uint32_t kind = 0;

	while ( above.valid ( ) && !world::world_has ( in, above, rigid ) )
		above = world::hierarchy_parent ( in, above );

	if ( !above.valid ( ) || world::world_has ( in, one, rigid ) ) {

		out.message = stock::text ( above.valid ( ) ? "the entity has a body of its own, so it cannot be part of another" : "no entity above this one has a body for it to be part of" );

		return false;

	}

	stock::bytes_copy ( &kind, world::world_read ( in, above, rigid ), 4 );

	if ( !equipping_collider ( at, id, flat, kind != lathe::BODY_DYNAMIC, pieces, named, out ) || !journal_set ( *at.doc, id, flat ? "collider_2d.part" : "collider_3d.part", "true" ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "made it part of the body above, with a " ).add ( named ).get ( ) );

	return true;

}

bool workshop::equipping_collider ( action_context& at, uint64_t id, bool flat, bool still, bool pieces, const char*& named, action_result& out ) {

	const world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, id );
	uint32_t look = 0;

	if ( pieces && ( flat || !equipping_model_of ( in, one ) [ 0 ] ) ) {

		out.message = stock::text ( "it shows no model to split into pieces" );

		return false;

	}

	if ( flat ) {

		if ( world::world_has ( in, one, in.types.shape_2d ) )
			stock::bytes_copy ( &look, world::world_read ( in, one, in.types.shape_2d ), 4 );

		named = look == lathe::SHAPE_2D_CIRCLE ? "circle collider" : "box collider";

		return journal_set ( *at.doc, id, "collider_2d.shape", look == lathe::SHAPE_2D_CIRCLE ? "1" : "0" );

	}

	if ( equipping_model_of ( in, one ) [ 0 ] ) {

		play::forming_form form;
		play::forming_want want;

		if ( !still || pieces )
			want.kind = pieces ? play::forming_kind::PIECES : play::forming_kind::WRAP;

		if ( !play::forming_find ( equipping_model_of ( in, one ), { 1.0f, 1.0f, 1.0f }, want, form ) ) {

			out.message = form.problem;

			return false;

		}

		const char* names [ 3 ] = { "collider of its model's triangles", "hull around its model as the collider", "collider of pieces of its model" };
		const char* shapes [ 3 ] = { "5", "6", "7" };
		int32_t kind = static_cast < int32_t > ( want.kind );

		named = names [ kind ];

		return journal_set ( *at.doc, id, "collider_3d.shape", shapes [ kind ] );

	}

	const char* shapes [ 8 ] = { "0", "1", "0", "3", "4", "2", "3", "0" };
	const char* names [ 8 ] = { "box collider", "ball collider", EQUIPPING_THIN_BOX, "cylinder collider", "cone collider", "capsule collider", "flat cylinder collider", "flat box collider" };

	look = lathe::MESH_3D_CUBE;

	if ( in.types.mesh_3d >= 0 && world::world_has ( in, one, in.types.mesh_3d ) )
		stock::bytes_copy ( &look, world::world_read ( in, one, in.types.mesh_3d ), 4 );

	if ( look > lathe::MESH_3D_CARD )
		look = lathe::MESH_3D_CUBE;

	named = names [ look ];

	if ( !journal_set ( *at.doc, id, "collider_3d.shape", shapes [ look ] ) )
		return false;

	if ( look == lathe::MESH_3D_CAPSULE )
		return journal_set ( *at.doc, id, "collider_3d.radius", "0.25" );

	if ( look == lathe::MESH_3D_TORUS )
		return journal_set ( *at.doc, id, "collider_3d.height", "0.25" );

	if ( look == lathe::MESH_3D_CARD )
		return journal_set ( *at.doc, id, "collider_3d.size", "1 1 0.02" );

	return look != lathe::MESH_3D_PLANE || ( journal_set ( *at.doc, id, "collider_3d.size", "1 0.02 1" ) && journal_set ( *at.doc, id, "collider_3d.center", "0 -0.01 0" ) );

}

bool workshop::equipping_walker ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );

	if ( id && !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	if ( id && ( world::world_has ( in, one, in.types.walker ) || world::world_has ( in, one, in.types.rigid_body_3d ) || world::world_has ( in, one, in.types.rigid_body_2d ) ) ) {

		out.message = stock::text ( "the entity already walks or has a physics body, which would move it too" );

		return false;

	}

	bool fine = true;

	if ( !id ) {

		id = journal_create ( *at.doc );

		uint64_t look = journal_create ( *at.doc );

		fine = journal_set ( *at.doc, id, "name.value", "\"Walker\"" ) && journal_set ( *at.doc, id, "position.value", "0 0 0" );
		fine = fine && journal_set ( *at.doc, look, "name.value", "\"Body\"" ) && journal_set ( *at.doc, look, "position.value", "0 0.9 0" ) && journal_set ( *at.doc, look, "scale.value", "0.7 1.8 0.7" );
		fine = fine && journal_set ( *at.doc, look, "mesh_3d.shape", "3" ) && journal_set ( *at.doc, look, "mesh_3d.color", "0.82 0.82 0.84 1" ) && journal_move ( *at.doc, look, id, 0 );

	}

	if ( !fine || !journal_add ( *at.doc, id, "walker" ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( "it walks when a system sets its wish" );

	return true;

}

bool workshop::equipping_thrown ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	if ( world::world_has ( in, one, in.types.thrown ) || world::world_has ( in, one, in.types.rigid_body_3d ) || world::world_has ( in, one, in.types.rigid_body_2d ) ) {

		out.message = stock::text ( "the entity is already thrown or has a physics body, which would move it too" );

		return false;

	}

	stock::vector3 sizes = stock::abs ( play::drawing_place ( in, one ).scale );
	stock::writer radius;

	radius.fixed ( static_cast < double > ( stock::max ( stock::max ( sizes.x, sizes.y ), sizes.z ) ) * 0.5, 3 );

	if ( !journal_set ( *at.doc, id, "thrown.radius", radius.get ( ) ) || !journal_set ( *at.doc, id, "thrown.velocity", "4 5 0" ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "it is thrown as a ball of radius " ).add ( radius.get ( ) ).get ( ) );

	return true;

}

bool workshop::equipping_zone ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	const char* words [ EQUIPPING_ZONE_KINDS ] = { "0", "1", "2", "0", "3" };
	const char* names [ EQUIPPING_ZONE_KINDS ] = { "\"Push\"", "\"Pull\"", "\"Water\"", "\"Wind\"", "\"Ladder\"" };
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	bool flat = id ? world::world_has ( in, one, in.types.position_2d ) : stock::equal ( given.get ( "flat" ), "true" );
	int32_t kind = 0;

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	auto set = [ & ] ( const char* solid, const char* plain, const char* value ) {

		return journal_set ( *at.doc, id, flat ? plain : solid, value );

	};

	if ( id && !one.valid ( ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id && world::world_has ( in, one, flat ? in.types.force_zone_2d : in.types.force_zone_3d ) )
		return refuse ( "the entity is already a force zone" );

	if ( id && world::world_has ( in, one, flat ? in.types.rigid_body_2d : in.types.rigid_body_3d ) )
		return refuse ( "the entity has a physics body; put the zone on an entity under it" );

	for ( int32_t i = 0; i < EQUIPPING_ZONE_KINDS; i++ )
		if ( stock::equal ( given.get ( "kind" ), equipping_zone_kinds [ i ] ) )
			kind = i;

	bool water = kind == lathe::ZONE_WATER;
	bool wind = kind == EQUIPPING_ZONE_WIND;
	bool climb = kind == EQUIPPING_ZONE_CLIMB;
	bool fine = true;

	if ( flat && wind )
		return refuse ( "wind blows on cloth, which is only in the 3D world" );

	if ( !id ) {

		id = journal_create ( *at.doc );
		fine = journal_set ( *at.doc, id, "name.value", names [ kind ] ) && set ( "position.value", "position_2d.value", flat ? ( water ? "0 -1" : "0 2" ) : ( water ? "0 -1 0" : "0 2 0" ) );
		fine = fine && ( wind || set ( "collider_3d.size", "collider_2d.size", flat ? ( water ? "10 2" : climb ? "0.8 4" : "4 4" ) : ( water ? "10 2 10" : climb ? "0.8 4 0.2" : "4 4 4" ) ) );

	} else if ( !world::world_has ( in, one, flat ? in.types.collider_2d : in.types.collider_3d ) ) {

		const char* named = "";

		fine = equipping_collider ( at, id, flat, false, false, named, out );

	}

	fine = fine && ( ( wind && !one.valid ( ) ) || set ( "collider_3d.sensor", "collider_2d.sensor", "true" ) ) && set ( "force_zone_3d.kind", "force_zone_2d.kind", words [ kind ] );

	if ( wind )
		fine = fine && journal_set ( *at.doc, id, "force_zone_3d.push", "0 0 0" ) && journal_set ( *at.doc, id, "force_zone_3d.flow", "4 0 0" ) && journal_set ( *at.doc, id, "force_zone_3d.gust", "0.4" );

	if ( climb && !flat )
		fine = fine && journal_set ( *at.doc, id, "force_zone_3d.push", "0 0 1" );

	if ( water )
		fine = fine && set ( "force_zone_3d.drag", "force_zone_2d.drag", "2" ) && set ( "force_zone_3d.turn_drag", "force_zone_2d.turn_drag", "2" );

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( water ? "bodies lighter than its density float in it" : wind ? "cloth blows along its arrow" : climb ? "walkers climb it from the side of its arrow" : kind == lathe::ZONE_DRAW ? "bodies inside are pulled to its middle" : "bodies inside are pushed along its arrow" );

	return true;

}

bool workshop::equipping_enclosure ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	bool flat = id ? world::world_has ( in, one, in.types.position_2d ) : stock::equal ( given.get ( "flat" ), "true" );
	stock::vector3 size = { 10.0f, 4.0f, flat ? 0.0f : 10.0f };
	stock::vector3 center;
	physics::bounds box;
	stock::writer wide;
	stock::writer middle;

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	if ( id && !one.valid ( ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id && world::world_has ( in, one, in.types.enclosure ) )
		return refuse ( "the entity is already an enclosure" );

	if ( id && play::bodies_extent ( in, one, { 1.0f, 1.0f, 1.0f }, flat, box ) ) {

		size = box.most - box.least;
		center = ( box.most + box.least ) * 0.5f;

	}

	if ( !id ) {

		id = journal_create ( *at.doc );

		if ( !journal_set ( *at.doc, id, "name.value", "\"Enclosure\"" ) || !journal_set ( *at.doc, id, flat ? "position_2d.value" : "position.value", flat ? "0 2" : "0 2 0" ) )
			return false;

	}

	wide.real ( size.x ).letter ( ' ' ).real ( size.y ).letter ( ' ' ).real ( flat ? 0.0f : size.z );
	middle.real ( center.x ).letter ( ' ' ).real ( center.y ).letter ( ' ' ).real ( flat ? 0.0f : center.z );

	if ( !journal_set ( *at.doc, id, "enclosure.size", wide.get ( ) ) || !journal_set ( *at.doc, id, "enclosure.center", middle.get ( ) ) || !journal_set ( *at.doc, id, "enclosure.gathers", "true" ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( "what is under it moves with it, and it takes in what comes into its box" );

	return true;

}

bool workshop::equipping_surface ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	bool flat = id ? world::world_has ( in, one, in.types.position_2d ) : stock::equal ( given.get ( "flat" ), "true" );
	bool one_way = stock::equal ( given.get ( "kind" ), "one_way" );
	const char* named = "";

	if ( id && !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	if ( !id ) {

		id = journal_create ( *at.doc );

		if ( !journal_set ( *at.doc, id, "name.value", one_way ? "\"One-way ground\"" : "\"Conveyor\"" ) || !journal_set ( *at.doc, id, flat ? "position_2d.value" : "position.value", flat ? "0 0" : "0 0 0" ) || !journal_set ( *at.doc, id, flat ? "collider_2d.size" : "collider_3d.size", flat ? "4 0.25" : "4 0.25 2" ) )
			return false;

	} else if ( !world::world_has ( in, one, flat ? in.types.collider_2d : in.types.collider_3d ) && !world::world_has ( in, one, in.types.tile_map_2d ) && !equipping_collider ( at, id, flat, false, false, named, out ) ) {

		return false;

	}

	if ( !( one_way ? journal_set ( *at.doc, id, flat ? "one_way_2d.open" : "one_way_3d.open", flat ? "0 1" : "0 1 0" ) : journal_set ( *at.doc, id, flat ? "conveyor_2d.speed" : "conveyor_3d.speed", flat ? "1 0" : "1 0 0" ) ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( one_way ? "bodies stand on it and pass through it from below" : "it carries what lies on it along its arrow" );

	return true;

}

bool workshop::equipping_rope ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	uint64_t to = actions_id ( given.get ( "to" ) );
	uint64_t along = actions_id ( given.get ( "along" ) );
	world::entity line = journal_entity ( *at.doc, along );

	if ( !id && along )
		id = along;

	world::entity one = journal_entity ( *at.doc, id );
	world::entity other = journal_entity ( *at.doc, to );
	bool flat = id ? world::world_has ( in, one, in.types.position_2d ) : stock::equal ( given.get ( "flat" ), "true" );
	const char* extra = given.get ( "slack" );
	double slack = 0.0;
	stock::vector3d from = { 0.0, 3.0, 0.0 };
	float length = STRANDS_FREE_LENGTH;

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	if ( ( id && !one.valid ( ) ) || ( to && !other.valid ( ) ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id && id == to )
		return refuse ( "a rope needs two different entities" );

	if ( id && world::world_has ( in, one, flat ? in.types.rope_2d : in.types.rope_3d ) )
		return refuse ( "the entity already carries a rope" );

	if ( along && ( flat || !line.valid ( ) || !world::world_has ( in, line, in.types.path_3d ) ) )
		return refuse ( "along needs a 3D rope and an entity with a path_3d" );

	stock::scan_real ( extra, stock::length ( extra ), slack );

	if ( slack < 0.0 )
		return refuse ( "slack is a percentage of 0 or more" );

	if ( !id ) {

		id = journal_create ( *at.doc );

		if ( !journal_set ( *at.doc, id, "name.value", "\"Rope\"" ) || !journal_set ( *at.doc, id, flat ? "position_2d.value" : "position.value", flat ? "0 3" : "0 3 0" ) )
			return false;

	} else {

		from = play::drawing_place ( in, one ).position;

	}

	if ( to )
		length = stock::length ( stock::relative ( play::drawing_place ( in, other ).position, from ) ) * ( 1.0f + static_cast < float > ( slack ) * 0.01f );

	stock::text start;
	int32_t pieces = 0;

	if ( along ) {

		stock::list < stock::vector3 > points;
		world::placed_transform own = play::drawing_place ( in, one );
		stock::vector3 block = stock::rough ( own.position );
		stock::vector3 scale = own.scale;

		length = 0.0f;

		if ( !play::strands_path ( in, world::entity ( ), line, block, points ) || scale.x * scale.y * scale.z == 0.0f )
			return refuse ( "the path needs two points" );

		for ( int32_t i = 1; i < points.count ( ); i++ )
			length += stock::length ( points [ i ] - points [ i - 1 ] );

		stock::vector3 first = stock::rotate ( stock::conjugate ( own.rotation ), points [ 0 ] - stock::relative ( own.position, stock::precise ( block ) ) );

		start = stock::writer ( ).real ( first.x / scale.x ).letter ( ' ' ).real ( first.y / scale.y ).letter ( ' ' ).real ( first.z / scale.z ).take ( );
		pieces = static_cast < int32_t > ( stock::clamp ( length / EQUIPPING_ROPE_PIECE, 16.0f, static_cast < float > ( STRANDS_PIECES_MOST ) ) );
		length = -1.0f;

	}

	auto set = [ & ] ( const char* field, const stock::text& value ) {

		return journal_set ( *at.doc, id, stock::writer ( ).add ( flat ? "rope_2d." : "rope_3d." ).add ( field ).get ( ), value.get ( ) );

	};

	if ( !set ( "length", stock::text ( stock::writer ( ).fixed ( static_cast < double > ( length ), 3 ).get ( ) ) ) || ( to && !set ( "to", stock::text ( stock::writer ( ).letter ( '@' ).natural ( to ).get ( ) ) ) ) )
		return false;

	if ( along && ( !set ( "along", stock::writer ( ).letter ( '@' ).natural ( along ).take ( ) ) || !set ( "start", start ) || !set ( "pieces", stock::writer ( ).number ( pieces ).take ( ) ) ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( along ? "laid a rope along the path, held at its start" : to ? "tied the two with a rope" : "tied a rope that hangs free" );

	return true;

}

bool workshop::equipping_cloth ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	int32_t hold = 0;
	bool fine = true;

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	if ( id && !one.valid ( ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id && world::world_has ( in, one, in.types.cloth_3d ) )
		return refuse ( "the entity is already cloth" );

	if ( id && !world::world_has ( in, one, in.types.position ) )
		return refuse ( "cloth is a 3D entity" );

	for ( int32_t i = 0; i < EQUIPPING_CLOTH_HOLDS; i++ )
		if ( stock::equal ( given.get ( "hold" ), equipping_cloth_holds [ i ] ) )
			hold = i;

	if ( !id ) {

		id = journal_create ( *at.doc );
		fine = journal_set ( *at.doc, id, "name.value", "\"Cloth\"" ) && journal_set ( *at.doc, id, "position.value", "0 3 0" );

	} else if ( world::world_has ( in, one, in.types.model_3d ) ) {

		stock::writer path;

		path.letter ( '"' ).add ( equipping_model_of ( in, one ) ).letter ( '"' );
		fine = journal_set ( *at.doc, id, "cloth_3d.model", path.get ( ) ) && journal_remove ( *at.doc, id, "model_3d" );

	}

	if ( !fine || !journal_set ( *at.doc, id, "cloth_3d.hold", stock::writer ( ).number ( hold ).get ( ) ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( "hold it at more places with entities that carry a soft_pin_3d" );

	return true;

}

bool workshop::equipping_ahead ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	if ( !world::world_has ( in, one, in.types.rigid_body_3d ) && !world::world_has ( in, one, in.types.rigid_body_2d ) && !world::world_has ( in, one, in.types.soft_body_3d ) && !world::world_has ( in, one, in.types.walker ) ) {

		out.message = stock::text ( "the entity has no physics body, is not soft and is no walker, so nobody can push it" );

		return false;

	}

	bool fine = world::world_has ( in, one, in.types.net_entity ) || journal_add ( *at.doc, id, "net_entity" );

	fine = fine && journal_set ( *at.doc, id, "net_ahead.reach", stock::writer ( ).real ( rigging_number ( given, "reach", 8.0 ) ).get ( ) );
	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( "players within the circles push it at once" );

	return fine;

}

void workshop::equipping_beside ( const world::world& in, world::entity one, stock::list < uint64_t >& out ) {

	uint32_t scene = world::scene_of ( in, one );
	lathe::entity wanted = world::cells_entity ( one );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity other = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		lathe::soft_pin_3d pin;
		lathe::liquid_spout_3d spout;
		lathe::liquid_meter_3d meter;

		if ( !other.valid ( ) || world::scene_of ( in, other ) != scene || world::world_has ( in, other, in.types.net_entity ) )
			continue;

		bool names = world::cells_read ( in, other, in.types.soft_pin_3d, pin ) && pin.held == wanted;

		names = names || ( world::cells_read ( in, other, in.types.liquid_spout_3d, spout ) && spout.liquid == wanted );
		names = names || ( world::cells_read ( in, other, in.types.liquid_meter_3d, meter ) && meter.liquid == wanted );

		if ( names )
			out.push ( world::scene_key ( in, other ) );

	}

}

bool workshop::equipping_alike ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	if ( !world::world_has ( in, one, in.types.cloth_3d ) && !world::world_has ( in, one, in.types.drops_3d ) ) {

		out.message = stock::text ( "the entity is neither a cloth nor a liquid" );

		return false;

	}

	bool fine = world::world_has ( in, one, in.types.net_entity ) || journal_add ( *at.doc, id, "net_entity" );

	fine = fine && journal_set ( *at.doc, id, "net_soft.most", stock::writer ( ).real ( rigging_number ( given, "most", 32.0 ) ).get ( ) );

	stock::list < uint64_t > beside;

	equipping_beside ( in, one, beside );

	for ( uint64_t other : beside )
		fine = fine && journal_add ( *at.doc, other, "net_entity" );

	stock::writer told;

	told.add ( "every player sees it in the same shape" );

	if ( !beside.empty ( ) )
		told.add ( "; the server now also sends " ).number ( beside.count ( ) ).add ( beside.count ( ) == 1 ? " entity that belongs to it" : " entities that belong to it" );

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = told.take ( );

	return fine;

}

bool workshop::equipping_heights ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* picture = stock::equal ( given.get ( "picture" ), "none" ) ? "" : given.get ( "picture" );
	stock::text inside;
	double width = rigging_number ( given, "width", 0.0 );
	double height = rigging_number ( given, "height", 0.0 );
	double depth = 0.0;
	bool shown = stock::equal ( given.get ( "shown" ), "true" );
	bool fine = true;
	stock::text land;
	models::land_plan plan;

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	auto set = [ & ] ( const char* field, const char* value ) {

		fine = fine && journal_set ( *at.doc, id, field, value );

	};

	if ( id && !one.valid ( ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id && !play::heights_still ( in, one ) )
		return refuse ( "the entity has a dynamic body, and ground does not fall" );

	if ( at.game && stock::path_is_absolute ( stock::text ( picture ) ) ) {

		if ( !making_relative ( browsing_root ( *at.game ), stock::text ( picture ), inside ) )
			return refuse ( "the picture must be a file inside the game's folder" );

		picture = inside.get ( );

	}

	if ( picture [ 0 ] ) {

		stock::shared < models::land_survey > read;
		stock::text why;

		if ( !models::surveys_find ( animation::shelf_path ( picture ), read, why ) )
			return refuse ( why.get ( ) );

		const models::land_survey& ground = *read.get ( );

		bool measured = ground.cell [ 0 ] >= EQUIPPING_CELL_LEAST && ground.cell [ 1 ] >= EQUIPPING_CELL_LEAST;

		if ( width <= 0.0 )
			width = measured ? static_cast < double > ( ground.cell [ 0 ] ) * ground.columns : 100.0;

		if ( height <= 0.0 )
			height = ground.high > ground.low ? static_cast < double > ( ground.high - ground.low ) : 10.0;

		depth = width * ground.rows / ground.columns * ( measured ? ground.cell [ 1 ] / ground.cell [ 0 ] : 1.0f );
		plan.heights = stock::path_name ( stock::text ( picture ) );
		plan.detail = static_cast < float > ( stock::max ( height, 1.0 ) * EQUIPPING_LAND_DETAIL );
		plan.size [ 0 ] = static_cast < float > ( width );
		plan.size [ 1 ] = static_cast < float > ( height );
		plan.size [ 2 ] = static_cast < float > ( depth );
		plan.tiles [ 0 ] = stock::clamp ( ( ground.columns + EQUIPPING_LAND_CELLS - 1 ) / EQUIPPING_LAND_CELLS, 1, LAND_TILES_MOST );
		plan.tiles [ 1 ] = stock::clamp ( ( ground.rows + EQUIPPING_LAND_CELLS - 1 ) / EQUIPPING_LAND_CELLS, 1, LAND_TILES_MOST );

	} else if ( shown ) {

		return refuse ( "pick the picture first; ground without one has nothing to show" );

	} else {

		width = width > 0.0 ? width : 100.0;
		height = height > 0.0 ? height : 10.0;
		depth = width;

	}

	if ( shown && !equipping_land ( stock::text ( picture ), plan, land ) )
		return refuse ( "the .land file cannot be written beside the picture" );

	if ( !id ) {

		id = journal_create ( *at.doc );
		set ( "name.value", "\"Ground\"" );
		set ( "position.value", "0 0 0" );

	}

	set ( "heights_3d.picture", actions_quoted ( picture ).get ( ) );
	set ( "heights_3d.size", stock::writer ( ).real ( width ).letter ( ' ' ).real ( height ).letter ( ' ' ).real ( depth ).get ( ) );
	set ( "collider_3d.shape", "8" );

	uint64_t ground = id;

	for ( int32_t i = 0; shown && i < plan.tiles [ 0 ] * plan.tiles [ 1 ]; i++ ) {

		int32_t column = i % plan.tiles [ 0 ];
		int32_t row = i / plan.tiles [ 0 ];

		if ( plan.tiles [ 0 ] * plan.tiles [ 1 ] == 1 ) {

			set ( "model_3d.path", actions_quoted ( land ).get ( ) );

			break;

		}

		id = journal_create ( *at.doc );
		set ( "name.value", actions_quoted ( stock::writer ( ).add ( "Tile " ).number ( column ).letter ( ' ' ).number ( row ).take ( ) ).get ( ) );
		set ( "parent.entity", stock::writer ( ).letter ( '@' ).natural ( ground ).get ( ) );
		set ( "parent.order", stock::writer ( ).number ( i ).get ( ) );
		set ( "model_3d.path", actions_quoted ( models::lands_tile ( land, column, row ) ).get ( ) );

	}

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( ground ).get ( ) );
	out.message = shown ? stock::writer ( ).add ( "it is shown from " ).add ( land ).take ( ) : stock::text ( picture [ 0 ] ? "it is outlined while it is selected" : "pick its picture in the inspector" );

	return fine;

}

bool workshop::equipping_land ( const stock::text& picture, const models::land_plan& plan, stock::text& land ) {

	stock::text text = models::lands_write ( plan );
	stock::text stem = stock::path_join ( stock::path_parent ( picture ), stock::path_stem ( picture ) );

	for ( int32_t i = 1; i < EQUIPPING_LANDS_MOST; i++ ) {

		stock::writer named;

		named.add ( stem );

		if ( i > 1 )
			named.letter ( '_' ).number ( i );

		land = named.add ( LAND_ENDING ).take ( );

		stock::list < uint8_t > held;
		stock::text full = animation::shelf_path ( land.get ( ) );

		if ( !os::file_exists ( full ) )
			return os::file_replace ( full, text.get ( ), text.size ( ) ) == os::file_error::NONE;

		if ( os::file_load ( full, held ) == os::file_error::NONE && text == stock::text ( reinterpret_cast < const char* > ( held.data ( ) ), held.count ( ) ) )
			return true;

	}

	return false;

}

bool workshop::equipping_heights_write ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = browsing_within ( *at.game, given.get ( "path" ) );
	stock::text from = browsing_within ( *at.game, given.get ( "picture" ) );
	stock::shared < models::land_survey > read;
	stock::list < uint8_t > bytes;

	if ( stock::path_is_absolute ( path ) || path.starts ( ".." ) || path == from ) {

		out.message = stock::text ( "the file goes inside the game's folder, under another name than the one it is read from" );

		return false;

	}

	if ( !models::surveys_find ( browsing_place ( *at.game, from ), read, out.message ) || !models::measures_write ( *read.get ( ), path, bytes, out.message ) )
		return false;

	if ( os::file_replace ( browsing_place ( *at.game, path ), bytes ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

		return false;

	}

	out.value = path;
	out.message = stock::writer ( ).add ( "wrote " ).number ( read.get ( )->columns + 1 ).add ( " by " ).number ( read.get ( )->rows + 1 ).add ( " heights to " ).add ( path ).take ( );

	return true;

}

bool workshop::equipping_breakable ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	lathe::broken_3d shown;
	bool glass = stock::equal ( given.get ( "kind" ), "glass" );
	uint32_t hold = glass ? lathe::BREAK_ROUND : lathe::BREAK_BOTTOM;
	const char* named = "";
	bool fine = true;

	auto set = [ & ] ( const char* field, const char* value ) {

		fine = fine && journal_set ( *at.doc, id, field, value );

	};

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	for ( uint32_t i = 0; i < EQUIPPING_BREAK_HOLDS; i++ )
		if ( stock::equal ( given.get ( "hold" ), equipping_break_holds [ i ] ) )
			hold = i;

	if ( id && !one.valid ( ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id && world::world_has ( in, one, in.types.breakable_3d ) )
		return refuse ( "the entity is already breakable" );

	if ( id && !play::breaking_state ( in, one, shown ) )
		return refuse ( "the entity shows no cube, ball, cylinder, cone or model to break" );

	if ( !id ) {

		id = journal_create ( *at.doc );

		set ( "name.value", glass ? "\"Pane\"" : "\"Wall\"" );
		set ( "position.value", glass ? "0 1.5 0" : "0 1.25 0" );
		set ( "scale.value", glass ? "1.6 1.2 0.02" : "4 2.5 0.25" );
		set ( "mesh_3d.shape", "0" );
		set ( "collider_3d.shape", "0" );

		if ( glass ) {

			set ( "mesh_3d.color", "0.55 0.78 0.8 1" );
			set ( "mesh_3d.rough", "0.1" );

		}

	} else if ( !world::world_has ( in, one, in.types.collider_3d ) && !equipping_collider ( at, id, false, false, false, named, out ) ) {

		return false;

	}

	set ( "breakable_3d.hold", stock::writer ( ).natural ( hold ).get ( ) );

	if ( glass ) {

		set ( "breakable_3d.pieces", "120" );
		set ( "breakable_3d.crowd", "0.8" );
		set ( "breakable_3d.strength", "2" );
		set ( "breakable_3d.reach", "0.12" );
		set ( "breakable_3d.density", "2500" );
		set ( "breakable_3d.keep", "10" );
		set ( "breakable_3d.inside_color", "0.35 0.6 0.6 1" );

	}

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( "its strength says how hard a hit it withstands" );

	return true;

}

bool workshop::equipping_hit ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.play->in;
	world::entity one = world::scenes_find ( in, actions_id ( given.get ( "id" ) ) );
	bool aimed = !stock::equal ( given.get ( "at" ), "none" );
	double impulse [ 3 ] = { };
	double point [ 3 ] = { };
	lathe::hit_3d told;

	if ( !one.valid ( ) || in.types.hit_3d < 0 ) {

		out.message = stock::text ( "there is no entity with that id in the play world" );

		return false;

	}

	if ( !measuring_numbers ( given.get ( "impulse" ), impulse ) || ( aimed && !measuring_numbers ( given.get ( "at" ), point ) ) ) {

		out.message = stock::text ( "impulse and at are three numbers each, as \"x y z\"" );

		return false;

	}

	stock::vector3d middle = world::transforms_world ( in, one ).position;

	told.who = world::cells_entity ( one );
	told.point = aimed ? lathe::vector3 { static_cast < float > ( point [ 0 ] ), static_cast < float > ( point [ 1 ] ), static_cast < float > ( point [ 2 ] ) } : lathe::vector3 { static_cast < float > ( middle.x ), static_cast < float > ( middle.y ), static_cast < float > ( middle.z ) };
	told.impulse = { static_cast < float > ( impulse [ 0 ] ), static_cast < float > ( impulse [ 1 ] ), static_cast < float > ( impulse [ 2 ] ) };

	if ( !world::events_post ( in, in.types.hit_3d, &told, sizeof ( told ) ) ) {

		out.message = stock::text ( "the play world takes no hits" );

		return false;

	}

	out.message = stock::text ( "it is hit on the next tick" );

	return true;

}

bool workshop::equipping_soft ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	uint32_t shape = stock::equal ( given.get ( "shape" ), equipping_soft_shapes [ lathe::SOFT_BOX ] ) ? lathe::SOFT_BOX : lathe::SOFT_BALL;
	bool fine = true;

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	auto set = [ & ] ( const char* field, const char* value ) {

		fine = fine && journal_set ( *at.doc, id, field, value );

	};

	if ( id && !one.valid ( ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id && ( world::world_has ( in, one, in.types.soft_body_3d ) || world::world_has ( in, one, in.types.cloth_3d ) ) )
		return refuse ( "the entity is already soft" );

	if ( !id ) {

		id = journal_create ( *at.doc );
		set ( "name.value", "\"Soft body\"" );
		set ( "position.value", "0 3 0" );

	} else if ( world::world_has ( in, one, in.types.model_3d ) ) {

		shape = lathe::SOFT_MODEL;
		set ( "soft_body_3d.model", stock::writer ( ).letter ( '"' ).add ( equipping_model_of ( in, one ) ).letter ( '"' ).get ( ) );

	} else {

		const uint8_t* bytes = world::world_read ( in, one, in.types.mesh_3d );
		lathe::mesh_3d shown;

		if ( bytes )
			stock::bytes_copy ( &shown, bytes, sizeof ( shown ) );

		if ( !bytes || ( shown.shape != lathe::MESH_3D_SPHERE && shown.shape != lathe::MESH_3D_CUBE ) )
			return refuse ( "the entity shows no ball, box or model to make soft" );

		shape = shown.shape == lathe::MESH_3D_SPHERE ? lathe::SOFT_BALL : lathe::SOFT_BOX;
		set ( "soft_body_3d.color", stock::writer ( ).real ( shown.color.x ).letter ( ' ' ).real ( shown.color.y ).letter ( ' ' ).real ( shown.color.z ).letter ( ' ' ).real ( shown.color.w ).get ( ) );
		set ( "soft_body_3d.metal", stock::writer ( ).real ( shown.metal ).get ( ) );
		set ( "soft_body_3d.rough", stock::writer ( ).real ( shown.rough ).get ( ) );

	}

	const int32_t types [ EQUIPPING_SOFT_PARTS ] = { in.types.model_3d, in.types.mesh_3d, in.types.rigid_body_3d, in.types.collider_3d };
	const char* parts [ EQUIPPING_SOFT_PARTS ] = { "model_3d", "mesh_3d", "rigid_body_3d", "collider_3d" };

	for ( int32_t i = 0; i < EQUIPPING_SOFT_PARTS; i++ )
		if ( one.valid ( ) && world::world_has ( in, one, types [ i ] ) )
			fine = fine && journal_remove ( *at.doc, id, parts [ i ] );

	set ( "soft_body_3d.shape", stock::writer ( ).natural ( shape ).get ( ) );

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( "its stiffness says how hard it is to squeeze" );

	return true;

}

bool workshop::equipping_liquid ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	bool pool = stock::equal ( given.get ( "kind" ), equipping_liquid_kinds [ 0 ] );
	bool spout = stock::equal ( given.get ( "kind" ), equipping_liquid_kinds [ 1 ] );
	stock::text liquid = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	bool fine = true;

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	auto set = [ & ] ( const char* field, const char* value ) {

		fine = fine && journal_set ( *at.doc, id, field, value );

	};

	if ( id && !one.valid ( ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id && pool == world::world_has ( in, one, in.types.drops_3d ) )
		return refuse ( pool ? "the entity is already liquid" : "the entity is no liquid" );

	if ( id && pool ) {

		const uint8_t* bytes = world::world_read ( in, one, in.types.mesh_3d );
		lathe::mesh_3d shown;

		if ( bytes )
			stock::bytes_copy ( &shown, bytes, sizeof ( shown ) );

		if ( !bytes || shown.shape != lathe::MESH_3D_CUBE )
			return refuse ( "the entity shows no box to turn into liquid" );

		const int32_t types [ EQUIPPING_SOFT_PARTS - 1 ] = { in.types.mesh_3d, in.types.rigid_body_3d, in.types.collider_3d };
		const char* parts [ EQUIPPING_SOFT_PARTS - 1 ] = { "mesh_3d", "rigid_body_3d", "collider_3d" };

		for ( int32_t i = 0; i < EQUIPPING_SOFT_PARTS - 1; i++ )
			if ( world::world_has ( in, one, types [ i ] ) )
				fine = fine && journal_remove ( *at.doc, id, parts [ i ] );

		set ( "drops_3d.color", stock::writer ( ).real ( shown.color.x ).letter ( ' ' ).real ( shown.color.y ).letter ( ' ' ).real ( shown.color.z ).letter ( ' ' ).real ( shown.color.w ).get ( ) );

	} else {

		uint64_t under = pool ? 0 : id;

		id = journal_create ( *at.doc );
		set ( "name.value", pool ? "\"Liquid\"" : spout ? "\"Spout\"" : "\"Meter\"" );
		set ( "position.value", pool ? "0 1 0" : spout ? "0 3 0" : "0 0.5 0" );

		if ( pool )
			set ( "drops_3d.size", "1 1 1" );
		else if ( spout && !under )
			set ( "drops_3d.size", "0 0 0" );

		if ( under )
			set ( spout ? "liquid_spout_3d.liquid" : "liquid_meter_3d.liquid", liquid.get ( ) );
		else if ( !pool )
			set ( spout ? "liquid_spout_3d.flow" : "liquid_meter_3d.size", spout ? "10" : "1 1 1" );

	}

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( pool ? "it needs a tank or a floor to lie in" : spout ? "it pours along its arrow while the game runs" : "its liters say how much is inside" );

	return true;

}

bool workshop::equipping_vehicle ( action_context& at, const action_values& given, action_result& out ) {

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	physics::bounds box = { { -0.9f, -0.25f, -2.0f }, { 0.9f, 0.25f, 2.0f } };
	int32_t kind = stock::equal ( given.get ( "kind" ), "tracks" ) ? lathe::VEHICLE_TRACKS : stock::equal ( given.get ( "kind" ), "hover" ) ? lathe::VEHICLE_HOVER : lathe::VEHICLE_WHEELS;

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	if ( id && !one.valid ( ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id && world::world_has ( in, one, in.types.vehicle ) )
		return refuse ( "the entity is already a vehicle" );

	if ( id && !world::world_has ( in, one, in.types.position ) )
		return refuse ( "a vehicle is a 3D entity" );

	auto set = [ & ] ( uint64_t to, const char* field, const char* value ) {

		return journal_set ( *at.doc, to, field, value );

	};

	if ( !id ) {

		id = journal_create ( *at.doc );

		uint64_t look = journal_create ( *at.doc );
		bool fine = set ( id, "name.value", "\"Vehicle\"" ) && set ( id, "position.value", "0 0.6 0" ) && set ( id, "collider_3d.size", "1.8 0.5 4" );

		fine = fine && set ( look, "name.value", "\"Body\"" ) && set ( look, "scale.value", "1.8 0.5 4" ) && set ( look, "mesh_3d.shape", "0" ) && set ( look, "mesh_3d.color", "0.82 0.82 0.84 1" );

		if ( !fine || !journal_move ( *at.doc, look, id, 0 ) )
			return false;

	} else {

		const char* named = "";

		if ( !world::world_has ( in, one, in.types.collider_3d ) && !equipping_collider ( at, id, false, false, false, named, out ) )
			return false;

		play::bodies_extent ( in, one, play::drawing_place ( in, one ).scale, false, box );

	}

	if ( !set ( id, "rigid_body_3d.kind", "0" ) || !set ( id, "rigid_body_3d.mass", kind == lathe::VEHICLE_TRACKS ? "8000" : "1200" ) || !set ( id, "vehicle.kind", stock::writer ( ).number ( kind ).get ( ) ) )
		return false;

	if ( kind == lathe::VEHICLE_TRACKS && ( !set ( id, "vehicle.torque", "900" ) || !set ( id, "vehicle.turn_torque", "60000" ) || !set ( id, "vehicle.turn_speed", "40" ) || !set ( id, "vehicle.final_gear", "8" ) ) )
		return false;

	for ( int32_t i = 0; i < ( kind == lathe::VEHICLE_TRACKS ? EQUIPPING_TRACK_WHEELS * 2 : 4 ); i++ )
		if ( !equipping_vehicle_wheel ( at, id, kind, box, i ) )
			return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( "set throttle, steer and brake on its vehicle to drive it" );

	return true;

}

bool workshop::equipping_vehicle_wheel ( action_context& at, uint64_t car, int32_t kind, const physics::bounds& box, int32_t place ) {

	const world::world& in = *at.doc->in;
	stock::vector3 scale = play::drawing_place ( in, journal_entity ( *at.doc, car ) ).scale;
	stock::vector3 size = box.most - box.least;
	bool hover = kind == lathe::VEHICLE_HOVER;
	bool tracks = kind == lathe::VEHICLE_TRACKS;
	int32_t rows = tracks ? EQUIPPING_TRACK_WHEELS : 2;
	float radius = size.z * ( tracks ? 0.09f : hover ? 0.03f : 0.0875f );
	float width = size.x * ( tracks ? 0.2f : 0.12f );
	float inset = hover ? radius : tracks ? radius : size.z * 0.17f;
	float along = box.least.z + inset + ( size.z - 2.0f * inset ) * static_cast < float > ( place / 2 ) / static_cast < float > ( rows - 1 );
	float across = place % 2 == 0 ? box.least.x + width * 0.5f : box.most.x - width * 0.5f;
	uint64_t id = journal_create ( *at.doc );
	uint64_t look = 0;

	auto set = [ & ] ( uint64_t to, const char* field, stock::vector3 value, int32_t count ) {

		const float parts [ 3 ] = { value.x, value.y, value.z };
		stock::writer text;

		for ( int32_t i = 0; i < count; i++ )
			text.add ( i > 0 ? " " : "" ).fixed ( static_cast < double > ( parts [ i ] ), 4 );

		return journal_set ( *at.doc, to, field, text.get ( ) );

	};

	auto number = [ & ] ( const char* field, float value ) {

		return set ( id, field, { value, 0.0f, 0.0f }, 1 );

	};

	bool front = place / 2 == 0;
	bool fine = journal_set ( *at.doc, id, "name.value", hover ? "\"Lift\"" : "\"Wheel\"" ) && set ( id, "position.value", { across / scale.x, ( hover ? box.least.y - radius : box.least.y ) / scale.y, along / scale.z }, 3 );

	fine = fine && journal_move ( *at.doc, id, car, place ) && number ( "vehicle_wheel.radius", radius ) && number ( "vehicle_wheel.width", width );

	if ( hover )
		return fine && number ( "vehicle_wheel.up", radius * 2.0f ) && number ( "vehicle_wheel.down", radius * 6.0f ) && number ( "vehicle_wheel.hertz", 1.0f );

	if ( tracks )
		fine = fine && journal_set ( *at.doc, id, "vehicle_wheel.driven", "true" ) && number ( "vehicle_wheel.mass", 60.0f ) && number ( "vehicle_wheel.brake", 8000.0f ) && number ( "vehicle_wheel.side_grip", 0.6f );
	else if ( front )
		fine = fine && number ( "vehicle_wheel.turn", 35.0f );
	else
		fine = fine && journal_set ( *at.doc, id, "vehicle_wheel.driven", "true" ) && number ( "vehicle_wheel.hold", 3000.0f );

	look = journal_create ( *at.doc );
	fine = fine && journal_set ( *at.doc, look, "name.value", "\"Tire\"" ) && journal_set ( *at.doc, look, "rotation.value", "0 0 0.70710677 0.70710677" ) && set ( look, "scale.value", { radius * 2.0f / scale.y, width / scale.x, radius * 2.0f / scale.z }, 3 );
	fine = fine && journal_set ( *at.doc, look, "mesh_3d.shape", stock::writer ( ).number ( static_cast < int32_t > ( graphics::solid::CYLINDER ) ).get ( ) ) && journal_set ( *at.doc, look, "mesh_3d.color", "0.12 0.12 0.13 1" );

	return fine && journal_move ( *at.doc, look, id, 0 );

}

bool workshop::equipping_arm ( action_context& at, const action_values& given, action_result& out ) {

	const char* asked = given.get ( "joints" );
	bool flat = stock::equal ( given.get ( "flat" ), "true" );
	double joints = 0.0;

	stock::scan_real ( asked, stock::length ( asked ), joints );

	if ( !( joints >= EQUIPPING_ARM_LEAST && joints <= EQUIPPING_ARM_MOST ) ) {

		out.message = stock::text ( "an arm has 2 to 12 joints" );

		return false;

	}

	int32_t count = static_cast < int32_t > ( joints );
	uint64_t hand = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		hand = equipping_arm_part ( at, flat, i, hand );

		if ( !hand )
			return false;

	}

	uint64_t goal = equipping_arm_goal ( at, flat, EQUIPPING_ARM_BAR * count * 0.6 );
	stock::text named = stock::text ( stock::writer ( ).letter ( '@' ).natural ( goal ).get ( ) );

	if ( !goal || !journal_set ( *at.doc, hand, "servo_reach.tip", "0 0.5 0" ) || !journal_set ( *at.doc, hand, "servo_reach.to", named.get ( ) ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( hand ).get ( ) );
	out.message = stock::text ( "made an arm; move its ball and play to see it reach" );

	return true;

}

uint64_t workshop::equipping_arm_part ( action_context& at, bool flat, int32_t place, uint64_t holder ) {

	uint64_t id = journal_create ( *at.doc );
	bool foot = place == 0 && !flat;
	double bottom = flat ? EQUIPPING_ARM_BAR * place : EQUIPPING_ARM_FOOT + EQUIPPING_ARM_BAR * ( place - 1 );
	stock::writer where;
	stock::writer named;

	auto set = [ & ] ( const char* field, const char* value ) {

		return journal_set ( *at.doc, id, field, value );

	};

	if ( foot )
		named.add ( "\"Arm foot\"" );
	else
		named.add ( "\"Arm bar " ).number ( flat ? place + 1 : place ).letter ( '"' );

	where.add ( "0 " ).fixed ( foot ? EQUIPPING_ARM_FOOT * 0.5 : bottom + EQUIPPING_ARM_BAR * 0.5, 3 ).add ( flat ? "" : " 0" );

	bool fine = set ( "name.value", named.get ( ) );

	if ( flat )
		fine = fine && set ( "position_2d.value", where.get ( ) ) && set ( "scale_2d.value", "0.14 0.6" ) && set ( "shape_2d.kind", "0" ) && set ( "shape_2d.color", "0.82 0.82 0.84 1" ) && set ( "rigid_body_2d.kind", "0" ) && set ( "collider_2d.shape", "0" ) && set ( "joint_2d.kind", "1" ) && set ( "joint_2d.anchor", "0 -0.5" );
	else
		fine = fine && set ( "position.value", where.get ( ) ) && set ( "scale.value", foot ? "0.5 0.3 0.5" : "0.14 0.6 0.14" ) && set ( "mesh_3d.shape", foot ? "3" : "0" ) && set ( "mesh_3d.color", foot ? "0.3 0.31 0.33 1" : "0.82 0.82 0.84 1" ) && set ( "rigid_body_3d.kind", "0" ) && set ( "collider_3d.shape", foot ? "3" : "0" ) && set ( "joint_3d.kind", "1" ) && set ( "joint_3d.anchor", "0 -0.5 0" ) && set ( "joint_3d.axis", foot ? "0 1 0" : "0 0 1" );

	if ( fine && holder )
		fine = set ( flat ? "joint_2d.to" : "joint_3d.to", stock::writer ( ).letter ( '@' ).natural ( holder ).get ( ) );

	return fine && set ( "servo.speed", "120" ) ? id : 0;

}

uint64_t workshop::equipping_arm_goal ( action_context& at, bool flat, double height ) {

	uint64_t id = journal_create ( *at.doc );
	stock::writer where;

	where.add ( "1 " ).fixed ( height, 3 ).add ( flat ? "" : " 0.6" );

	if ( !journal_set ( *at.doc, id, "name.value", "\"Arm goal\"" ) || !journal_set ( *at.doc, id, flat ? "position_2d.value" : "position.value", where.get ( ) ) || !journal_set ( *at.doc, id, flat ? "scale_2d.value" : "scale.value", flat ? "0.16 0.16" : "0.16 0.16 0.16" ) )
		return 0;

	bool fine = flat ? journal_set ( *at.doc, id, "shape_2d.kind", "1" ) && journal_set ( *at.doc, id, "shape_2d.color", "0.95 0.55 0.15 1" ) : journal_set ( *at.doc, id, "mesh_3d.shape", "1" ) && journal_set ( *at.doc, id, "mesh_3d.color", "0.95 0.55 0.15 1" );

	return fine ? id : 0;

}

bool workshop::equipping_joint ( action_context& at, const action_values& given, action_result& out ) {

	const char* names [ EQUIPPING_JOINT_KINDS ] = { "fixed", "hinge", "slider", "ball", "distance", "spring", "cone", "pull", "gear", "wheel", "per_axis", "rub", "follow" };
	const char* solid_words [ EQUIPPING_JOINT_KINDS ] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", nullptr, nullptr };
	const char* flat_words [ EQUIPPING_JOINT_KINDS ] = { "0", "1", "2", nullptr, "3", "4", nullptr, "7", "5", "6", nullptr, "8", "9" };
	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	uint64_t to = actions_id ( given.get ( "to" ) );
	world::entity one = journal_entity ( *at.doc, id );
	world::entity other = journal_entity ( *at.doc, to );
	const char* asked = given.get ( "kind" );
	int32_t kind = lathe::JOINT_HINGE;

	auto refuse = [ & ] ( const char* why ) {

		out.message = stock::text ( why );

		return false;

	};

	if ( !one.valid ( ) || ( to && !other.valid ( ) ) )
		return refuse ( "there is no entity with that id in the document" );

	if ( id == to )
		return refuse ( "a body cannot be joined to itself" );

	bool flat = world::world_has ( in, one, in.types.rigid_body_2d );

	if ( !flat && !world::world_has ( in, one, in.types.rigid_body_3d ) )
		return refuse ( "the entity has no physics body; add one first" );

	for ( int32_t i = 0; i < EQUIPPING_JOINT_KINDS; i++ )
		if ( asked && stock::equal ( asked, names [ i ] ) )
			kind = i;

	const char* word = flat ? flat_words [ kind ] : solid_words [ kind ];
	int32_t type = flat ? in.types.joint_2d : in.types.joint_3d;
	bool gear = kind == lathe::JOINT_GEAR;

	if ( !word )
		return refuse ( flat ? "a 2D joint is fixed, hinge, slider, distance, spring, pull, gear, wheel, rub or follow" : "rub and follow are for 2D bodies; per_axis with springs does the same in 3D" );

	if ( gear && ( !other.valid ( ) || !world::world_has ( in, one, type ) || !world::world_has ( in, other, type ) ) )
		return refuse ( "a gear joins two entities that each carry a hinge, wheel or slider" );

	if ( !gear && world::world_has ( in, one, type ) )
		return refuse ( "the entity already carries a joint" );

	uint64_t holder = gear ? journal_create ( *at.doc ) : id;
	stock::vector3d place = play::drawing_place ( in, one ).position;

	auto set = [ & ] ( const char* field, const char* value ) {

		return journal_set ( *at.doc, holder, stock::writer ( ).add ( flat ? "joint_2d." : "joint_3d." ).add ( field ).get ( ), value );

	};

	auto named = [ ] ( uint64_t which ) {

		return stock::text ( stock::writer ( ).letter ( '@' ).natural ( which ).get ( ) );

	};

	bool fine = ( !gear || ( journal_set ( *at.doc, holder, "name.value", "\"Gear\"" ) && set ( "body", named ( id ).get ( ) ) ) ) && set ( "kind", word );

	if ( fine && to )
		fine = set ( "to", named ( to ).get ( ) );

	if ( fine && !to && ( kind == lathe::JOINT_DISTANCE || kind == lathe::JOINT_SPRING || kind == lathe::JOINT_PULL ) ) {

		stock::writer above;

		above.fixed ( place.x, 3 ).letter ( ' ' ).fixed ( place.y + 1.0, 3 );

		if ( !flat )
			above.letter ( ' ' ).fixed ( place.z, 3 );

		fine = set ( "far_end", above.get ( ) );

	}

	if ( fine && kind == EQUIPPING_JOINT_FOLLOW ) {

		world::placed_transform own = play::drawing_place ( in, one );
		world::placed_transform from = to ? play::drawing_place ( in, other ) : world::placed_transform ( );
		stock::quaternion back = stock::conjugate ( stock::normalize ( from.rotation ) );
		stock::vector3 apart = stock::rotate ( back, stock::relative ( own.position, from.position ) );
		stock::quaternion turned = back * stock::normalize ( own.rotation );
		stock::writer where;
		stock::writer angle;

		where.fixed ( apart.x / from.scale.x, 3 ).letter ( ' ' ).fixed ( apart.y / from.scale.y, 3 );
		angle.fixed ( stock::degrees ( 2.0f * stock::atan2 ( turned.z, turned.w ) ), 2 );
		fine = set ( "far_end", where.get ( ) ) && set ( "angle", angle.get ( ) );

	}

	if ( fine && kind == lathe::JOINT_WHEEL )
		fine = set ( "limited", "true" ) && set ( "lower", "-0.1" ) && set ( "upper", "0.1" ) && ( flat || ( set ( "axis", "0 0 1" ) && set ( "side", "0 1 0" ) ) );

	if ( fine && kind == lathe::JOINT_CONE )
		fine = set ( "swing", "30 30" );

	if ( fine && kind == lathe::JOINT_PER_AXIS )
		fine = journal_add ( *at.doc, holder, "joint_axes_3d" );

	if ( !fine )
		return false;

	out.value = named ( holder );
	out.message = stock::text ( stock::writer ( ).add ( "joined it with a " ).add ( asked ).add ( to ? " joint to the other body" : " joint to the world" ).get ( ) );

	return true;

}