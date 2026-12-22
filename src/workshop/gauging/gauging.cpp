#include "workshop/gauging/gauging.h"
#include "workshop/machining/machining.h"
#include "workshop/playing/playing.h"
#include "world/lines/lines.h"
#include "stock/formats/json/json.h"
#include "stock/strings/writer/writer.h"

void workshop::gauging_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "physics_show",
			.title = "Show Physics",
			.description = "Opens the Physics view on its bodies, contacts or joints, sorted by a column.",
			.menu = "Profile/Physics",
			.keywords = "physics debugger bodies contacts joints forces islands sleeping",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = gauging_show,
			.arguments = {
				{ .name = "page", .kind = argument_kind::CHOICE, .tip = "What to list; the page it was on when left out", .choices = "bodies contacts joints" },
				{ .name = "order", .kind = argument_kind::CHOICE, .tip = "The column to sort by", .choices = "name force speed mass touching group depth torque" },
				{ .name = "down", .kind = argument_kind::TRUTH, .tip = "Largest first", .fallback = "true" },
				{ .name = "only", .kind = argument_kind::TRUTH, .tip = "Lists only what the selection takes part in" }
			}
		},
		{
			.name = "physics_draw",
			.title = "Draw physics",
			.description = "Draws a part of the physics over the scene view: shapes by state or by group, contacts with their force, speeds, centers of mass, joints or boxes.",
			.keywords = "physics debug draw colliders contacts forces velocity islands joints bounds overlay",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = gauging_draw,
			.arguments = {
				{ .name = "what", .kind = argument_kind::CHOICE, .tip = "What to draw; all turns every part on or off", .required = true, .choices = "shapes groups contacts speeds centers joints boxes all" },
				{ .name = "shown", .kind = argument_kind::TRUTH, .tip = "false takes it away", .fallback = "true" }
			}
		},
		{
			.name = "physics_read",
			.title = "Read physics",
			.description = "Gives the bodies, contacts or joints of the scene, or of the game at the tick it is on while it plays, as JSON with forces in newtons.",
			.keywords = "physics bodies contacts joints forces speed json debug",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = gauging_read,
			.arguments = {
				{ .name = "what", .kind = argument_kind::CHOICE, .tip = "What to list", .fallback = "bodies", .choices = "bodies contacts joints" },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "Only what this entity takes part in, as @id", .fallback = "none" },
				{ .name = "order", .kind = argument_kind::CHOICE, .tip = "What to sort by, largest first", .fallback = "force", .choices = "name force speed mass touching group depth torque" },
				{ .name = "most", .kind = argument_kind::WHOLE, .tip = "How many rows to give", .fallback = "50", .least = 1.0, .most = 10000.0 }
			}
		}
	};

	actions_rows ( registry, rows );

}

double workshop::gauging_step ( const play::play_state& of ) {

	return of.playing ? play::timing_step ( of.time ) : 0.0;

}

double workshop::gauging_value ( const play::readout_body& one, gauging_order by ) {

	switch ( by ) {

		case gauging_order::SPEED:

			return static_cast < double > ( one.speed );

		case gauging_order::MASS:

			return static_cast < double > ( one.mass );

		case gauging_order::TOUCHING:

			return one.touching;

		case gauging_order::GROUP:

			return one.island;

		default:

			return static_cast < double > ( one.force );

	}

}

double workshop::gauging_value ( const play::readout_contact& one, gauging_order by ) {

	return static_cast < double > ( by == gauging_order::DEPTH ? one.depth : one.force );

}

double workshop::gauging_value ( const play::readout_joint& one, gauging_order by ) {

	return static_cast < double > ( by == gauging_order::TORQUE ? one.torque : one.force );

}

world::entity workshop::gauging_first ( const play::readout_body& one ) {

	return one.one;

}

world::entity workshop::gauging_first ( const play::readout_contact& one ) {

	return one.a;

}

world::entity workshop::gauging_first ( const play::readout_joint& one ) {

	return one.one;

}

void workshop::gauging_order_rows ( const world::world& in, play::readout& of, gauging_order by, bool down ) {

	gauging_sort_rows ( in, of.bodies, by, down );
	gauging_sort_rows ( in, of.contacts, by, down );
	gauging_sort_rows ( in, of.joints, by, down );

}

void workshop::gauging_keep ( play::readout& of, world::entity one ) {

	gauging_drop ( of.bodies, [ & ] ( const play::readout_body& row ) {

		return !( row.one == one );

	} );

	gauging_drop ( of.contacts, [ & ] ( const play::readout_contact& row ) {

		return !( row.a == one ) && !( row.b == one );

	} );

	gauging_drop ( of.joints, [ & ] ( const play::readout_joint& row ) {

		return !( row.one == one ) && !( row.a == one ) && !( row.b == one );

	} );

}

const char* workshop::gauging_kind ( const play::readout_body& one ) {

	if ( one.kind == physics::body_kind::STATIC )
		return "still";

	if ( one.kind == physics::body_kind::KINEMATIC )
		return "moved";

	return one.asleep ? "asleep" : "awake";

}

void workshop::gauging_counts ( const play::readout& of, stock::writer& out ) {

	out.number ( of.awake ).add ( " awake, " ).number ( of.asleep ).add ( " asleep in " ).number ( of.islands ).add ( of.islands == 1 ? " group, " : " groups, " ).number ( of.still ).add ( " still or moved, " ).number ( of.contacts.count ( ) ).add ( " touching of " ).number ( of.pairs ).add ( of.pairs == 1 ? " pair near, " : " pairs near, " ).number ( of.joints.count ( ) ).add ( of.joints.count ( ) == 1 ? " joint" : " joints" );

}

bool workshop::gauging_show ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.gauging || !at.layout ) {

		out.message = stock::text ( "the Physics view is part of the editor" );

		return false;

	}

	gauging_state& state = *at.gauging;

	for ( int32_t p = 0; p < 3; p++ )
		if ( stock::equal ( given.get ( "page" ), gauging_pages [ p ] ) )
			state.page = static_cast < gauging_page > ( p );

	for ( int32_t o = 0; o < 8 && machining_given ( given, "order" ); o++ ) {

		if ( !stock::equal ( given.get ( "order" ), gauging_orders [ o ] ) )
			continue;

		state.order = static_cast < gauging_order > ( o );
		state.down = stock::equal ( given.get ( "down" ), "true" );

	}

	if ( machining_given ( given, "only" ) )
		state.only = stock::equal ( given.get ( "only" ), "true" );

	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::PHYSICS ) );
	out.message = stock::text ( "shown in the Physics view" );

	return true;

}

bool workshop::gauging_draw ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.gauging ) {

		out.message = stock::text ( "there is no scene view here" );

		return false;

	}

	const char* what = given.get ( "what" );
	bool shown = stock::equal ( given.get ( "shown" ), "true" );
	uint32_t parts = 0;

	for ( int32_t l = 0; l < GAUGING_LAYERS; l++ )
		if ( stock::equal ( what, "all" ) || stock::equal ( what, gauging_layers [ l ] ) )
			parts |= 1u << l;

	at.gauging->drawn = shown ? at.gauging->drawn | parts : at.gauging->drawn & ~parts;
	out.message = stock::writer ( ).add ( shown ? "drawing " : "no longer drawing " ).add ( stock::equal ( what, "all" ) ? "every part of the physics" : what ).take ( );

	return true;

}

bool workshop::gauging_read ( action_context& at, const action_values& given, action_result& out ) {

	bool playing = at.play && at.play->playing && at.play->in;
	world::world& in = playing ? *at.play->in : *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	int64_t most = playing_whole ( given.get ( "most" ) );
	const char* what = given.get ( "what" );
	play::readout found;
	stock::json_writer to;
	stock::writer counted;
	gauging_order by = gauging_order::FORCE;

	for ( int32_t o = 0; o < 8; o++ )
		if ( stock::equal ( given.get ( "order" ), gauging_orders [ o ] ) )
			by = static_cast < gauging_order > ( o );

	play::readout_take ( in, playing ? gauging_step ( *at.play ) : 0.0, found );
	gauging_counts ( found, counted );
	out.message = counted.take ( );

	if ( id ) {

		world::entity one = world::scenes_find ( in, id );

		if ( !one.valid ( ) ) {

			out.message = stock::text ( "there is no entity with that id" );

			return false;

		}

		gauging_keep ( found, one );

	}

	gauging_order_rows ( in, found, by, by != gauging_order::NAME );
	stock::json_begin_list ( to );

	auto entity = [ & ] ( const char* key, world::entity one ) {

		stock::json_key ( to, key );
		stock::json_write_text ( to, one.valid ( ) ? stock::writer ( ).letter ( '@' ).natural ( world::scene_key ( in, one ) ).letter ( ' ' ).add ( naming_title ( in, one ) ).take ( ).get ( ) : "" );

	};

	auto number = [ & ] ( const char* key, double value ) {

		stock::json_key ( to, key );
		stock::json_write_number ( to, value );

	};

	auto place = [ & ] ( const char* key, double x, double y, double z ) {

		stock::json_key ( to, key );
		stock::json_begin_list ( to );
		stock::json_write_number ( to, x );
		stock::json_write_number ( to, y );
		stock::json_write_number ( to, z );
		stock::json_end ( to );

	};

	if ( stock::equal ( what, "bodies" ) ) {

		for ( int32_t i = 0; i < found.bodies.count ( ) && i < most; i++ ) {

			const play::readout_body& one = found.bodies [ i ];

			stock::json_begin_object ( to );
			entity ( "entity", one.one );
			stock::json_key ( to, "state" );
			stock::json_write_text ( to, gauging_kind ( one ) );
			place ( "center", one.center.x, one.center.y, one.center.z );
			number ( "mass", static_cast < double > ( one.mass ) );
			number ( "speed", static_cast < double > ( one.speed ) );
			number ( "spin", static_cast < double > ( one.spin ) );
			number ( "touching", one.touching );
			number ( "force", static_cast < double > ( one.force ) );
			number ( "group", one.island );
			stock::json_end ( to );

		}

	} else if ( stock::equal ( what, "contacts" ) ) {

		for ( int32_t i = 0; i < found.contacts.count ( ) && i < most; i++ ) {

			const play::readout_contact& one = found.contacts [ i ];

			stock::json_begin_object ( to );
			entity ( "a", one.a );
			entity ( "b", one.b );
			place ( "point", one.point.x, one.point.y, one.point.z );
			place ( "normal", static_cast < double > ( one.normal.x ), static_cast < double > ( one.normal.y ), static_cast < double > ( one.normal.z ) );
			number ( "points", one.points );
			number ( "force", static_cast < double > ( one.force ) );
			number ( "friction", static_cast < double > ( one.rubbing ) );
			number ( "depth", static_cast < double > ( one.depth ) );
			stock::json_key ( to, "sensor" );
			stock::json_write_truth ( to, one.sensor );
			stock::json_end ( to );

		}

	} else {

		for ( int32_t i = 0; i < found.joints.count ( ) && i < most; i++ ) {

			const play::readout_joint& one = found.joints [ i ];

			stock::json_begin_object ( to );
			entity ( "entity", one.one );
			entity ( "a", one.a );
			entity ( "b", one.b );
			number ( "force", static_cast < double > ( one.force ) );
			number ( "torque", static_cast < double > ( one.torque ) );
			stock::json_key ( to, "broken" );
			stock::json_write_truth ( to, one.broken );
			stock::json_end ( to );

		}

	}

	stock::json_end ( to );
	out.value = to.out.take ( );

	return true;

}