#include "workshop/rehearsing/rehearsing.h"
#include "workshop/figures/figures.h"
#include "workshop/journal/journal.h"
#include "workshop/rigging/rigging.h"
#include "play/animating/animating.h"
#include "play/characters/characters.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/resources/resources.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"
#include "stock/codecs/packing/packing.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

workshop::rehearsal::~rehearsal ( ) {

	rehearsing_close ( *this );

}

void workshop::rehearsing_register ( action_registry& registry ) {

	const uint32_t shown = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_WINDOW;
	const argument_row view = { .name = "view", .kind = argument_kind::CHOICE, .tip = "Whose rehearsal: the State Machine view's or the Animation view's", .fallback = "machine", .choices = "machine animation" };
	const action_row rows [ ] = {
		{
			.name = "rehearse",
			.title = "Rehearse",
			.shape = gui::glyph::CAMERA,
			.description = "Shows the selected character alone, on a floor of its own with its own camera, beside the State Machine or the Animation view. In the State Machine view it plays its machine there without playing the game, so parameters can be tried on it. Nothing in the scene changes.",
			.keywords = "rehearsal preview character model alone world state machine parameters try",
			.needs = shown,
			.journaled = false,
			.run = rehearsing_show,
			.arguments = { view, { .name = "shown", .kind = argument_kind::CHOICE, .tip = "on or off; switches it over when left out", .choices = "on off" } }
		},
		{
			.name = "rehearse_play",
			.title = "Play rehearsal",
			.shape = gui::glyph::PLAY,
			.description = "Lets the State Machine view's rehearsal go on, or holds it still.",
			.keywords = "rehearsal play pause state machine",
			.needs = shown,
			.journaled = false,
			.run = rehearsing_play,
			.arguments = { { .name = "playing", .kind = argument_kind::TRUTH, .tip = "false holds it", .fallback = "true" } }
		},
		{
			.name = "rehearse_restart",
			.title = "Restart rehearsal",
			.shape = gui::glyph::REPLAY,
			.description = "Starts the State Machine view's rehearsal over: the machine in its first states and every parameter as the character has it in the scene.",
			.keywords = "rehearsal restart reset state machine parameters",
			.needs = shown,
			.journaled = false,
			.run = rehearsing_restart
		},
		{
			.name = "rehearse_step",
			.title = "Step rehearsal",
			.shape = gui::glyph::STEP,
			.description = "Holds the State Machine view's rehearsal and takes it a number of ticks on, 60 to a second.",
			.keywords = "rehearsal step tick frame state machine",
			.needs = shown,
			.journaled = false,
			.run = rehearsing_step,
			.arguments = { { .name = "ticks", .kind = argument_kind::WHOLE, .tip = "How many ticks", .fallback = "1", .least = 1.0, .most = REHEARSAL_TICKS_MOST } }
		},
		{
			.name = "rehearse_set",
			.title = "Set rehearsal parameter",
			.description = "Sets a parameter of the machine that the State Machine view's rehearsal plays. The character in the scene keeps its own.",
			.keywords = "rehearsal parameter value state machine try",
			.needs = shown,
			.journaled = false,
			.run = rehearsing_value,
			.arguments = {
				{ .name = "name", .tip = "The parameter", .required = true },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "Its value; a trigger is set by 1", .fallback = "1" }
			}
		},
		{
			.name = "rehearse_look",
			.title = "Look at rehearsal",
			.description = "Turns and moves the camera of a rehearsal. What is left out stays; with nothing given it frames the character.",
			.keywords = "rehearsal camera orbit turn frame distance",
			.needs = shown,
			.journaled = false,
			.run = rehearsing_look,
			.arguments = {
				view,
				{ .name = "yaw", .kind = argument_kind::NUMBER, .tip = "Degrees around the character; 0 is from its front" },
				{ .name = "pitch", .kind = argument_kind::NUMBER, .tip = "Degrees above it", .least = -85.0, .most = 85.0 },
				{ .name = "distance", .kind = argument_kind::NUMBER, .tip = "Meters from it", .least = 0.1, .most = 1000.0 }
			}
		}
	};

	actions_rows ( registry, rows );

}

void workshop::rehearsing_gather ( const world::world& in, world::entity root, stock::list < world::entity >& out ) {

	out.clear ( );
	out.push ( root );

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		const world::entity* children = nullptr;
		int32_t count = world::hierarchy_children ( in, out [ i ], children );

		for ( int32_t c = 0; c < count; c++ )
			out.push ( children [ c ] );

	}

}

void workshop::rehearsing_links ( const world::world& in, const world::type_record& record, const uint8_t* cell, const stock::list < world::entity >& family, stock::list < uint64_t >& out ) {

	for ( const world::field_record& field : record.fields ) {

		const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( in.types, field.record ) : nullptr;

		if ( world::field_lists ( field ) ) {

			world::store_handle handle;
			world::type_record listed;

			stock::bytes_copy ( &handle, cell + field.offset, sizeof ( handle ) );
			listed.fields.push ( world::field_items ( in.types, field, world::store_size ( in.data, handle ) ) );
			rehearsing_links ( in, listed, world::store_bytes ( in.data, handle ), family, out );

			continue;

		}

		if ( !nested && field.kind != world::field_kind::ENTITY )
			continue;

		for ( int32_t i = 0; i < field.count; i++ ) {

			const uint8_t* at = cell + field.offset + i * ( nested ? nested->size : static_cast < int32_t > ( sizeof ( world::entity ) ) );
			world::entity held;

			if ( nested ) {

				rehearsing_links ( in, *nested, at, family, out );

				continue;

			}

			stock::bytes_copy ( &held, at, sizeof ( world::entity ) );
			held = world::world_link ( in, held );

			uint64_t key = held.valid ( ) && !family.has ( held ) ? world::scene_key ( in, held ) : 0;

			if ( key && !out.has ( key ) )
				out.push ( key );

		}

	}

}

void workshop::rehearsing_outside ( rehearsal& kept, const world::world& from, world::entity one ) {

	world::placed_transform placed = world::transforms_world ( from, one );
	stock::quaternion back = stock::conjugate ( placed.rotation );

	for ( uint64_t key : kept.outside ) {

		world::entity made = world::scenes_find ( *kept.in, key );
		world::entity outside = world::scenes_find ( from, key );

		if ( !made.valid ( ) || !outside.valid ( ) )
			continue;

		world::placed_transform there = world::transforms_world ( from, outside );
		stock::vector3d apart = there.position - placed.position;
		stock::vector3 turned = stock::rotate ( back, stock::vector3 { static_cast < float > ( apart.x ), static_cast < float > ( apart.y ), static_cast < float > ( apart.z ) } );

		rehearsing_place ( *kept.in, made, { turned.x, turned.y, turned.z }, back * there.rotation, there.scale );

	}

}

stock::text workshop::rehearsing_source ( const world::world& like, const world::world& in, world::entity one, stock::list < uint64_t >& outside ) {

	stock::list < world::entity > family;
	stock::lines_writer out;
	uint64_t last = 0;

	outside.clear ( );

	rehearsing_gather ( in, one, family );
	out.out.add ( "lathe scene 1\n" );

	for ( world::entity member : family ) {

		uint64_t key = world::scene_key ( in, member );

		last = stock::max ( last, key );
		stock::lines_reference ( out, key );
		stock::lines_word ( out, "entity" );
		stock::lines_end ( out );

		for ( int32_t type = 0; type < like.types.types.count ( ) && type < in.types.types.count ( ); type++ ) {

			bool placed = type == in.types.parent || type == in.types.position || type == in.types.rotation || type == in.types.scale;

			if ( !world::scene_saved ( in, type ) || !world::world_has ( in, member, type ) || !( like.types.types [ type ].name == in.types.types [ type ].name ) || ( placed && member == one ) )
				continue;

			if ( type != in.types.skeleton_3d ) {

				world::scene_write_component ( in, member, type, out );
				rehearsing_links ( in, in.types.types [ type ], world::world_read ( in, member, type ), family, outside );

				continue;

			}

			stock::lines_reference ( out, key );
			stock::lines_word ( out, "skeleton_3d" );
			stock::lines_end ( out );

		}

	}

	for ( uint64_t key : outside ) {

		last = stock::max ( last, key );
		stock::lines_reference ( out, key );
		stock::lines_word ( out, "entity" );
		stock::lines_end ( out );

	}

	stock::text floor =stock::writer ( ).letter ( '@' ).natural ( last + 1 ).take ( );
	stock::text sun = stock::writer ( ).letter ( '@' ).natural ( last + 2 ).take ( );

	out.out.add ( floor ).add ( " entity\n" ).add ( floor ).add ( " mesh_3d.shape 0\n" ).add ( floor ).add ( " mesh_3d.color 0.36 0.37 0.39 1.0\n" ).add ( floor ).add ( " collider_3d.shape 0\n" ).add ( floor ).add ( " collider_3d.size 1.0 1.0 1.0\n" );
	out.out.add ( floor ).add ( " position.value 0.0 -0.5 0.0\n" ).add ( floor ).add ( " scale.value " ).real ( REHEARSAL_FLOOR ).add ( " 1.0 " ).real ( REHEARSAL_FLOOR ).add ( "\n" );
	out.out.add ( sun ).add ( " entity\n" ).add ( sun ).add ( " rotation.value -0.4215 -0.2223 -0.1074 0.8721\n" ).add ( sun ).add ( " light_3d.kind 0\n" );

	return out.out.take ( );

}

void workshop::rehearsing_place ( world::world& in, world::entity one, const stock::vector3d& position, const stock::quaternion& rotation, const stock::vector3& scale ) {

	stock::bytes_copy ( world::world_add ( in, one, in.types.position ), &position, 24 );
	stock::bytes_copy ( world::world_add ( in, one, in.types.rotation ), &rotation, 16 );
	stock::bytes_copy ( world::world_add ( in, one, in.types.scale ), &scale, 12 );

}

void workshop::rehearsing_close ( rehearsal& kept ) {

	if ( kept.in )
		stock::destroy ( kept.in );

	kept.in = nullptr;
	kept.plan = world::schedule ( );
	kept.id = 0;
	kept.source = stock::text ( );
	kept.hero = world::entity ( );
	kept.owed = 0.0;
	kept.ticks = 0;
	kept.problem = stock::text ( );

}

bool workshop::rehearsing_open ( rehearsal& kept, const world::world& from, uint64_t id ) {

	world::entity one = world::scenes_find ( from, id );
	stock::text why;

	rehearsing_close ( kept );
	kept.id = id;

	if ( !one.valid ( ) )
		return false;

	kept.in = stock::create < world::world > ( stock::memory_tag::WORLD );
	world::world_start ( *kept.in );

	world::world& in = *kept.in;

	kept.source = rehearsing_source ( in, from, one, kept.outside );
	play::animating_add ( kept.plan );

	if ( !world::schedule_build ( kept.plan ) || !world::scene_read_scene ( in, kept.source.get ( ), kept.source.size ( ), REHEARSAL_SCENE, why ) ) {

		rehearsing_close ( kept );
		kept.id = id;
		kept.source = rehearsing_source ( from, from, one, kept.outside );
		kept.problem = why;

		return false;

	}

	const lathe::tick step = { .step = REHEARSAL_STEP };
	world::placed_transform placed = world::transforms_world ( from, one );

	stock::bytes_copy ( world::resource_add ( in, in.types.tick ), &step, sizeof ( lathe::tick ) );
	kept.hero = world::scenes_find ( in, id );
	rehearsing_place ( in, kept.hero, stock::vector3d ( ), stock::quaternion ( ), placed.scale );
	rehearsing_outside ( kept, from, one );
	play::animating_repose ( in );
	kept.seen = stock::vector3d ( );

	if ( !kept.orbit.framed )
		rehearsing_frame ( kept );

	return true;

}

bool workshop::rehearsing_follow ( rehearsal& kept, const world::world& from, uint64_t id ) {

	world::entity one = id ? world::scenes_find ( from, id ) : world::entity ( );

	if ( !one.valid ( ) ) {

		rehearsing_close ( kept );

		return false;

	}

	if ( kept.id != id ) {

		kept.orbit.framed = false;

		return rehearsing_open ( kept, from, id );

	}

	if ( rehearsing_source ( kept.in ? *kept.in : from, from, one, kept.outside ) == kept.source ) {

		if ( !kept.in )
			return false;

		rehearsing_outside ( kept, from, one );

		return true;

	}

	if ( !kept.in )
		return rehearsing_open ( kept, from, id );

	play::character_work before;
	play::character_work after;
	world::placed_transform placed = world::transforms_world ( *kept.in, kept.hero );
	bool known = play::characters_work_read ( *kept.in, kept.hero, before );
	int64_t ticks = kept.ticks;

	if ( !rehearsing_open ( kept, from, id ) )
		return false;

	if ( !known || !play::characters_work_read ( *kept.in, kept.hero, after ) || after.model != before.model || after.made != before.made )
		return true;

	after.run = before.run;
	after.gesture = before.gesture;
	after.input.time = before.input.time;
	stock::bytes_copy ( after.input.keys, before.input.keys, sizeof ( after.input.keys ) );
	stock::bytes_copy ( after.input.values, before.input.values, sizeof ( after.input.values ) );
	play::characters_work_state ( *kept.in, after );
	stock::bytes_copy ( world::world_write ( *kept.in, kept.hero, kept.in->types.position ), &placed.position, 24 );
	kept.seen = placed.position;
	kept.ticks = ticks;
	play::animating_repose ( *kept.in );

	return true;

}

void workshop::rehearsing_tick ( rehearsal& kept ) {

	if ( !kept.in )
		return;

	lathe::tick step = { .step = REHEARSAL_STEP, .number = ++kept.ticks };

	stock::bytes_copy ( world::resource_write ( *kept.in, kept.in->types.tick ), &step, sizeof ( lathe::tick ) );
	world::schedule_run_phase ( kept.plan, *kept.in, world::phase::TICK, nullptr );
	world::events_advance ( *kept.in );
	rehearsing_pivot ( kept );

}

void workshop::rehearsing_run ( rehearsal& kept, double now ) {

	double passed = kept.clock > 0.0 ? stock::clamp ( now - kept.clock, 0.0, REHEARSAL_BEHIND_MOST ) : 0.0;

	kept.clock = now;

	if ( !kept.playing || !kept.in )
		return;

	kept.owed += passed;

	while ( kept.owed >= REHEARSAL_STEP ) {

		kept.owed -= REHEARSAL_STEP;
		rehearsing_tick ( kept );

	}

}

bool workshop::rehearsing_copy ( rehearsal& kept, const world::world& from, world::entity one ) {

	const animation::shelf_model* model = kept.in ? play::characters_model ( *kept.in, kept.hero ) : nullptr;
	animation::pose posed;

	if ( !model || model->failed || !one.valid ( ) || !play::characters_pose_read ( from, one, model->bones, posed ) )
		return false;

	play::characters_pose_room ( *kept.in, kept.hero, model->bones.joints.count ( ), model->bones.weight_count );
	play::characters_pose_write ( *kept.in, kept.hero, posed );

	return true;

}

void workshop::rehearsing_frame ( rehearsal& kept ) {

	world::placed_transform body;

	if ( !kept.in || !figures_box ( *kept.in, kept.hero, body ) )
		return;

	float reach = stock::max ( stock::max ( body.scale.x, body.scale.y ), body.scale.z );

	kept.orbit.pivot [ 0 ] = body.position.x;
	kept.orbit.pivot [ 1 ] = body.position.y;
	kept.orbit.pivot [ 2 ] = body.position.z;
	kept.orbit.distance = stock::max ( reach * REHEARSAL_REACH, REHEARSAL_NEAREST );

	if ( !kept.orbit.framed ) {

		kept.orbit.yaw = REHEARSAL_YAW;
		kept.orbit.pitch = REHEARSAL_PITCH;

	}

	kept.orbit.framed = true;

}

void workshop::rehearsing_pivot ( rehearsal& kept ) {

	stock::vector3d now = world::transforms_world ( *kept.in, kept.hero ).position;

	kept.orbit.pivot [ 0 ] += now.x - kept.seen.x;
	kept.orbit.pivot [ 1 ] += now.y - kept.seen.y;
	kept.orbit.pivot [ 2 ] += now.z - kept.seen.z;
	kept.seen = now;

}

workshop::rehearsal* workshop::rehearsing_pick ( action_context& at, const action_values& given, action_result& out ) {

	const char* view = given.get ( "view" );
	int32_t which = view && stock::equal ( view, "animation" ) ? REHEARSAL_ANIMATION : REHEARSAL_MACHINE;

	if ( !at.rehearsals ) {

		out.message = stock::text ( "rehearsals need the editor's window" );

		return nullptr;

	}

	rehearsal& kept = at.rehearsals [ which ];

	if ( kept.on && !kept.in && !at.selection.empty ( ) )
		rehearsing_follow ( kept, *at.doc->in, at.selection [ 0 ] );

	return &kept;

}

bool workshop::rehearsing_show ( action_context& at, const action_values& given, action_result& out ) {

	rehearsal* kept = rehearsing_pick ( at, given, out );
	const char* shown = given.get ( "shown" );

	if ( !kept )
		return false;

	kept->on = shown && shown [ 0 ] ? stock::equal ( shown, "on" ) : !kept->on;
	kept->clock = 0.0;

	if ( !kept->on )
		rehearsing_close ( *kept );

	out.message = stock::text ( kept->on ? "the selected character is shown alone" : "the rehearsal is closed" );

	return true;

}

bool workshop::rehearsing_play ( action_context& at, const action_values& given, action_result& out ) {

	rehearsal* kept = rehearsing_pick ( at, given, out );

	if ( !kept )
		return false;

	kept->playing = stock::equal ( given.get ( "playing" ), "true" );
	kept->clock = 0.0;
	kept->owed = 0.0;
	out.message = stock::text ( kept->playing ? "the rehearsal goes on" : "the rehearsal is held" );

	return true;

}

bool workshop::rehearsing_restart ( action_context& at, const action_values& given, action_result& out ) {

	rehearsal* kept = rehearsing_pick ( at, given, out );

	if ( !kept )
		return false;

	uint64_t id = kept->id;

	if ( !kept->in || !rehearsing_open ( *kept, *at.doc->in, id ) ) {

		out.message = stock::text ( "nothing is rehearsed; show it with rehearse and select a character" );

		return false;

	}

	kept->clock = 0.0;
	rehearsing_frame ( *kept );
	out.message = stock::text ( "started over" );

	return true;

}

bool workshop::rehearsing_step ( action_context& at, const action_values& given, action_result& out ) {

	rehearsal* kept = rehearsing_pick ( at, given, out );
	int32_t ticks = static_cast < int32_t > ( rigging_number ( given, "ticks", 1.0 ) );

	if ( !kept )
		return false;

	if ( !kept->in ) {

		out.message = stock::text ( "nothing is rehearsed; show it with rehearse and select a character" );

		return false;

	}

	kept->playing = false;

	for ( int32_t t = 0; t < ticks; t++ )
		rehearsing_tick ( *kept );

	out.message = stock::writer ( ).add ( "at " ).fixed ( static_cast < double > ( kept->ticks ) * REHEARSAL_STEP, 2 ).add ( " s" ).take ( );

	return true;

}

bool workshop::rehearsing_value ( action_context& at, const action_values& given, action_result& out ) {

	rehearsal* kept = rehearsing_pick ( at, given, out );
	const char* name = given.get ( "name" );
	play::character_work read;

	if ( !kept )
		return false;

	if ( !kept->in || !play::characters_work_read ( *kept->in, kept->hero, read ) || !read.made ) {

		out.message = stock::text ( "no state machine is rehearsed; show it with rehearse and select a character that has one" );

		return false;

	}

	int32_t found = animation::machines_parameter_find ( *read.made, name );

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( "the machine has no parameter named " ).add ( name ).take ( );

		return false;

	}

	uint32_t key = read.made->parameters [ found ].key;

	animation::animators_value_set ( read.input, key, static_cast < float > ( rigging_number ( given, "value", 1.0 ) ) );

	if ( !animation::animators_value_own ( read.input, key ) ) {

		out.message = stock::text ( "the character already keeps a value for 16 parameters, the most it can" );

		return false;

	}

	play::characters_input_write ( *kept->in, kept->hero, read.input );
	out.message = stock::writer ( ).add ( name ).add ( " is " ).real ( animation::animators_value ( read.input, *read.made, found ) ).take ( );

	return true;

}

bool workshop::rehearsing_look ( action_context& at, const action_values& given, action_result& out ) {

	rehearsal* kept = rehearsing_pick ( at, given, out );
	const char* yaw = given.get ( "yaw" );
	const char* pitch = given.get ( "pitch" );
	const char* distance = given.get ( "distance" );

	if ( !kept )
		return false;

	if ( !( yaw && yaw [ 0 ] ) && !( pitch && pitch [ 0 ] ) && !( distance && distance [ 0 ] ) )
		rehearsing_frame ( *kept );

	kept->orbit.yaw = static_cast < float > ( rigging_number ( given, "yaw", kept->orbit.yaw * REHEARSAL_TURN ) / REHEARSAL_TURN );
	kept->orbit.pitch = static_cast < float > ( rigging_number ( given, "pitch", kept->orbit.pitch * REHEARSAL_TURN ) / REHEARSAL_TURN );
	kept->orbit.distance = static_cast < float > ( rigging_number ( given, "distance", kept->orbit.distance ) );
	out.message = stock::text ( "looking" );

	return true;

}