#include "workshop/views/physics/physics.h"
#include "workshop/choosing/choosing.h"
#include "workshop/naming/naming.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/views/network/network.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "gui/layout/layout.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/fold/fold.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/progress/progress.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/tab/tab.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_physics ( shell& made ) {

	gui::context& ui = made.ui;
	gauging_state& state = made.gauging;
	world::world* in = shell_world ( made );
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	bool narrow = last && last->width < PHYSICS_NARROW;
	int32_t box = gui::panel ( ui, "physics", gui::tone::PANEL, made.look.space_small, made.look.space );
	play::readout found;

	gui::grow ( ui, box, 1.0f );

	if ( in )
		play::readout_take ( *in, gauging_step ( made.play ), found );

	views_physics_bar ( made, found, narrow );

	if ( !in ) {

		gui::end ( ui );

		return;

	}

	if ( state.only )
		gauging_keep ( found, made.selected ? world::scenes_find ( *in, made.selected ) : world::entity ( ) );

	gauging_order_rows ( *in, found, state.order, state.down );

	if ( state.page == gauging_page::BODIES )
		views_physics_bodies ( made, *in, found, narrow );
	else if ( state.page == gauging_page::CONTACTS )
		views_physics_contacts ( made, *in, found, narrow );
	else
		views_physics_joints ( made, *in, found, narrow );

	gui::end ( ui );

}

void workshop::views_physics_bar ( shell& made, const play::readout& found, bool narrow ) {

	gui::context& ui = made.ui;
	gauging_state& state = made.gauging;
	const char* titles [ 3 ] = { "Bodies", "Contacts", "Joints" };
	stock::writer counted;

	gauging_counts ( found, counted );

	int32_t told = gui::label ( ui, counted.get ( ), gui::tone::TEXT_DIM );

	gui::keep_start ( ui, told );
	gui::tip ( ui, told, counted.get ( ) );

	int32_t pages = gui::row ( ui, "physics pages", 2.0f );

	gui::align ( ui, pages, gui::node_align::CENTER );

	for ( int32_t p = 0; p < 3; p++ )
		if ( gui::tab ( ui, gauging_pages [ p ], titles [ p ], state.page == static_cast < gauging_page > ( p ), false ) )
			state.page = static_cast < gauging_page > ( p );

	gui::space ( ui, "physics space", 1.0f );

	if ( !narrow )
		views_physics_layers ( made, 0, GAUGING_LAYERS );

	gui::align ( ui, gui::row ( ui, "physics only", made.look.space, made.look.space_small ), gui::node_align::CENTER );
	gui::label ( ui, "Selected only", gui::tone::TEXT_DIM );

	if ( gui::check ( ui, "physics only", state.only ) )
		state.only = !state.only;

	gui::end ( ui );
	gui::end ( ui );

	if ( !narrow )
		return;

	for ( int32_t half = 0; half < 2; half++ ) {

		gui::align ( ui, gui::row ( ui, "physics layers", 2.0f, 0.0f, half ), gui::node_align::CENTER );
		views_physics_layers ( made, half * 4, half == 0 ? 4 : GAUGING_LAYERS - 4 );
		gui::end ( ui );

	}

}

void workshop::views_physics_layers ( shell& made, int32_t first, int32_t count ) {

	gui::context& ui = made.ui;
	const char* titles [ GAUGING_LAYERS ] = { "Shapes", "Groups", "Contacts", "Speeds", "Centers", "Joints", "Boxes" };
	const char* tips [ GAUGING_LAYERS ] = {
		"Draws every collider: green awake, blue asleep, orange moved by something else, gray still",
		"Colors every moving body by the group it is solved and falls asleep with",
		"Draws every contact point with an arrow that grows by 10 cm each time its force doubles",
		"Draws where each body will be in a tenth of a second",
		"Marks every center of mass",
		"Draws every joint from one body's center through its two ends to the other's",
		"Draws the box each body is looked up by"
	};

	for ( int32_t l = first; l < first + count; l++ ) {

		int32_t at = ui.nodes.count ( );
		bool drawn = ( made.gauging.drawn & ( 1u << l ) ) != 0;

		if ( gui::selectable ( ui, titles [ l ], drawn, l ) )
			shell_act ( made, stock::writer ( ).add ( "physics_draw what=" ).add ( gauging_layers [ l ] ).add ( drawn ? " shown=false" : "" ).get ( ) );

		ui.nodes [ at ].padding = made.look.space;
		ui.nodes [ at ].want_height = made.look.control_height;
		gui::tip ( ui, at, tips [ l ] );

	}

}

void workshop::views_physics_head ( shell& made, const char* words, gauging_order by, float width ) {

	gui::context& ui = made.ui;
	const gauging_state& state = made.gauging;
	bool sorted = state.order == by;
	int32_t at = ui.nodes.count ( );

	if ( gui::selectable ( ui, stock::writer ( ).add ( words ).add ( !sorted ? "" : state.down ? " \xE2\x86\x93" : " \xE2\x86\x91" ).get ( ), false ) )
		shell_act ( made, stock::writer ( ).add ( "physics_show order=" ).add ( gauging_orders [ static_cast < int32_t > ( by ) ] ).add ( ( sorted ? state.down : by == gauging_order::NAME ) ? " down=false" : "" ).get ( ) );

	ui.nodes [ at ].flat = true;
	ui.nodes [ at ].padding = 0.0f;
	ui.nodes [ at ].ink = sorted ? gui::tone::TEXT : gui::tone::TEXT_DIM;
	ui.nodes [ at ].cut_end = true;
	gui::tip ( ui, at, "Sorts by this column; click again to turn the order around" );
	gui::size ( ui, at, width > 0.0f ? width : 1.0f, made.look.control_height );
	gui::grow ( ui, at, width > 0.0f ? 0.0f : 1.0f );

}

void workshop::views_physics_cell ( shell& made, const char* words, float width, gui::tone ink ) {

	views_network_cell ( made, words, width > 0.0f ? width : 1.0f, width > 0.0f ? 0.0f : 1.0f, ink );

}

void workshop::views_physics_name ( shell& made, const world::world& in, world::entity one, const char* words, const float* color ) {

	gui::context& ui = made.ui;
	int32_t at = gui::label_name ( ui, words, gui::tone::TEXT );

	gui::with_icon ( ui, at, one.valid ( ) ? views_hierarchy_glyph ( in, one ) : gui::glyph::GLOBE, gui::tone::TEXT_DIM );
	gui::size ( ui, at, 1.0f, 0.0f );
	gui::grow ( ui, at, 1.0f );
	gui::keep_start ( ui, at );
	gui::tip ( ui, at, words );
	ui.nodes [ at ].tinted = color != nullptr;

	for ( int32_t c = 0; color && c < 4; c++ )
		ui.nodes [ at ].color [ c ] = color [ c ];

}

void workshop::views_physics_force ( shell& made, float force, float most, const char* unit, bool narrow ) {

	gui::context& ui = made.ui;
	stock::text words = views_physics_newtons ( force, unit );

	if ( narrow ) {

		views_physics_cell ( made, words.get ( ), PHYSICS_WIDE, gui::tone::TEXT );

		return;

	}

	int32_t cell = gui::row ( ui, "force", made.look.space );

	gui::size ( ui, cell, PHYSICS_FORCE, 0.0f );
	gui::align ( ui, cell, gui::node_align::CENTER );
	gui::size ( ui, gui::progress ( ui, "share", most > 0.0f ? force / most : 0.0f ), PHYSICS_TRACK, PHYSICS_BAR );
	views_physics_cell ( made, words.get ( ), PHYSICS_FORCE - PHYSICS_TRACK - made.look.space, gui::tone::TEXT );
	gui::end ( ui );

}

int32_t workshop::views_physics_state ( const play::readout_body& one ) {

	if ( one.kind == physics::body_kind::DYNAMIC )
		return one.asleep ? 1 : 0;

	return one.kind == physics::body_kind::KINEMATIC ? 2 : 3;

}

const float* workshop::views_physics_state_color ( int32_t state ) {

	const float* colors [ PHYSICS_STATES ] = { play::readout_awake, play::readout_asleep, play::readout_carried, play::readout_still };

	return colors [ stock::clamp ( state, 0, PHYSICS_STATES - 1 ) ];

}

bool workshop::views_physics_row ( shell& made, const char* key, int32_t index, bool picked ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space_large, made.look.space_small, index );
	bool hovered = ui.nodes [ row ].hovered;

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].ruled = true;
	ui.nodes [ row ].fill = picked ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;

	return hovered && ui.pointer.down && !ui.was_down && !gui::nodes_over_block ( ui );

}

void workshop::views_physics_more ( shell& made, int32_t count ) {

	gui::context& ui = made.ui;

	if ( count == 0 )
		gui::label ( ui, made.play.playing ? "None at this tick" : "None; contacts and forces are there once the game plays", gui::tone::TEXT_DIM );
	else if ( count > GAUGING_ROWS )
		gui::label ( ui, stock::writer ( ).add ( "The first " ).number ( GAUGING_ROWS ).add ( " of " ).number ( count ).add ( "; sort by another column or list the selected only" ).get ( ), gui::tone::TEXT_DIM );

	gui::end ( ui );

}

stock::text workshop::views_physics_between ( const world::world& in, world::entity a, world::entity b ) {

	stock::text first = a.valid ( ) ? naming_title ( in, a ) : stock::text ( "The world" );
	stock::text second = b.valid ( ) ? naming_title ( in, b ) : stock::text ( "The world" );

	return stock::writer ( ).add ( first ).add ( " and " ).add ( second ).take ( );

}

stock::text workshop::views_physics_newtons ( float force, const char* unit ) {

	if ( force >= 10000.0f )
		return stock::writer ( ).fixed ( static_cast < double > ( force ) * 0.001, 1 ).add ( " k" ).add ( unit ).take ( );

	return stock::writer ( ).fixed ( static_cast < double > ( force ), 1 ).letter ( ' ' ).add ( unit ).take ( );

}

void workshop::views_physics_pick ( shell& made, const world::world& in, world::entity one ) {

	if ( one.valid ( ) )
		choosing_only ( made, world::scene_key ( in, one ) );

}

void workshop::views_physics_bodies ( shell& made, const world::world& in, const play::readout& found, bool narrow ) {

	const char* titles [ PHYSICS_STATES ] = { "Awake", "Asleep", "Moved", "Still" };
	const char* told [ PHYSICS_STATES ] = { "Moves under the forces on it", "At rest until something touches it", "Moved by code or by an animation", "Never moves" };
	gui::context& ui = made.ui;
	world::entity pick;
	int32_t counts [ PHYSICS_STATES ] = { };
	int32_t shown = 0;
	float most = 0.0f;

	for ( const play::readout_body& one : found.bodies ) {

		counts [ views_physics_state ( one ) ]++;
		most = stock::max ( most, one.force );

	}

	views_network_head ( made, "physics head", "physics rows" );
	views_physics_head ( made, "Body", gauging_order::NAME, 0.0f );

	if ( !narrow )
		views_physics_head ( made, "Mass", gauging_order::MASS, PHYSICS_WIDE );

	views_physics_head ( made, "Speed", gauging_order::SPEED, PHYSICS_WIDE );
	views_physics_head ( made, "Force", gauging_order::FORCE, narrow ? PHYSICS_WIDE : PHYSICS_FORCE );

	if ( !narrow ) {

		views_physics_head ( made, "Touching", gauging_order::TOUCHING, PHYSICS_WIDE );
		views_physics_head ( made, "Group", gauging_order::GROUP, PHYSICS_WIDE );

	}

	gui::end ( ui );
	gui::grow ( ui, gui::scroller ( ui, "physics rows" ), 1.0f );

	for ( int32_t state = 0; state < PHYSICS_STATES; state++ ) {

		bool open = ( made.gauging.folded & 1u << state ) == 0;

		if ( counts [ state ] == 0 )
			continue;

		if ( gui::fold ( ui, "physics state", titles [ state ], told [ state ], stock::writer ( ).number ( counts [ state ] ).get ( ), open, state ) )
			made.gauging.folded ^= 1u << state;

		for ( int32_t i = 0; open && i < found.bodies.count ( ) && shown < GAUGING_ROWS; i++ ) {

			const play::readout_body& one = found.bodies [ i ];
			bool moves = one.kind == physics::body_kind::DYNAMIC;

			if ( views_physics_state ( one ) != state )
				continue;

			shown++;

			if ( views_physics_row ( made, "physics body", i, made.selected && world::scene_key ( in, one.one ) == made.selected ) )
				pick = one.one;

			views_physics_name ( made, in, one.one, naming_title ( in, one.one ).get ( ), views_physics_state_color ( state ) );

			if ( !narrow )
				views_physics_cell ( made, moves ? stock::writer ( ).fixed ( static_cast < double > ( one.mass ), 2 ).add ( " kg" ).get ( ) : "", PHYSICS_WIDE, gui::tone::TEXT );

			views_physics_cell ( made, stock::writer ( ).fixed ( static_cast < double > ( one.speed ), 2 ).add ( " m/s" ).get ( ), PHYSICS_WIDE, one.speed > 0.0f ? gui::tone::TEXT : gui::tone::TEXT_DIM );
			views_physics_force ( made, one.force, most, "N", narrow );

			if ( !narrow ) {

				views_physics_cell ( made, stock::writer ( ).number ( one.touching ).get ( ), PHYSICS_WIDE, one.touching > 0 ? gui::tone::TEXT : gui::tone::TEXT_DIM );
				views_physics_cell ( made, moves ? stock::writer ( ).number ( one.island + 1 ).get ( ) : "", PHYSICS_WIDE, gui::tone::TEXT );

			}

			gui::end ( ui );

		}

	}

	views_physics_more ( made, found.bodies.count ( ) );
	views_physics_pick ( made, in, pick );

}

void workshop::views_physics_contacts ( shell& made, const world::world& in, const play::readout& found, bool narrow ) {

	gui::context& ui = made.ui;
	world::entity pick;
	float most = 0.0f;

	for ( const play::readout_contact& one : found.contacts )
		most = stock::max ( most, one.force );

	views_network_head ( made, "physics head", "physics rows" );
	views_physics_head ( made, "Between", gauging_order::NAME, 0.0f );

	if ( !narrow )
		views_physics_cell ( made, "And", 0.0f, gui::tone::TEXT_DIM );

	views_physics_head ( made, "Force", gauging_order::FORCE, narrow ? PHYSICS_WIDE : PHYSICS_FORCE );

	if ( !narrow ) {

		views_physics_cell ( made, "Friction", PHYSICS_WIDE, gui::tone::TEXT_DIM );
		views_physics_cell ( made, "Points", PHYSICS_WIDE, gui::tone::TEXT_DIM );

	}

	views_physics_head ( made, "Depth", gauging_order::DEPTH, PHYSICS_WIDE );
	gui::end ( ui );
	gui::grow ( ui, gui::scroller ( ui, "physics rows" ), 1.0f );

	for ( int32_t i = 0; i < found.contacts.count ( ) && i < GAUGING_ROWS; i++ ) {

		const play::readout_contact& one = found.contacts [ i ];
		uint64_t first = world::scene_key ( in, one.a );

		if ( views_physics_row ( made, "physics contact", i, made.selected && ( first == made.selected || world::scene_key ( in, one.b ) == made.selected ) ) )
			pick = first == made.selected ? one.b : one.a;

		if ( narrow ) {

			views_physics_name ( made, in, one.a, views_physics_between ( in, one.a, one.b ).get ( ), nullptr );

		} else {

			views_physics_name ( made, in, one.a, one.a.valid ( ) ? naming_title ( in, one.a ).get ( ) : "The world", nullptr );
			views_physics_name ( made, in, one.b, one.b.valid ( ) ? naming_title ( in, one.b ).get ( ) : "The world", nullptr );

		}

		if ( one.sensor )
			views_physics_cell ( made, "Sensor", narrow ? PHYSICS_WIDE : PHYSICS_FORCE, gui::tone::TEXT_DIM );
		else
			views_physics_force ( made, one.force, most, "N", narrow );

		if ( !narrow ) {

			views_physics_cell ( made, one.sensor ? "" : views_physics_newtons ( one.rubbing, "N" ).get ( ), PHYSICS_WIDE, gui::tone::TEXT );
			views_physics_cell ( made, stock::writer ( ).number ( one.points ).get ( ), PHYSICS_WIDE, gui::tone::TEXT );

		}

		views_physics_cell ( made, stock::writer ( ).fixed ( static_cast < double > ( one.depth ) * 1000.0, 1 ).add ( " mm" ).get ( ), PHYSICS_WIDE, gui::tone::TEXT );
		gui::end ( ui );

	}

	views_physics_more ( made, found.contacts.count ( ) );
	views_physics_pick ( made, in, pick );

}

void workshop::views_physics_joints ( shell& made, const world::world& in, const play::readout& found, bool narrow ) {

	gui::context& ui = made.ui;
	world::entity pick;
	float most = 0.0f;

	for ( const play::readout_joint& one : found.joints )
		most = stock::max ( most, one.force );

	views_network_head ( made, "physics head", "physics rows" );
	views_physics_head ( made, "Joint", gauging_order::NAME, 0.0f );

	if ( !narrow )
		views_physics_cell ( made, "Between", 0.0f, gui::tone::TEXT_DIM );

	views_physics_head ( made, "Force", gauging_order::FORCE, narrow ? PHYSICS_WIDE : PHYSICS_FORCE );
	views_physics_head ( made, "Torque", gauging_order::TORQUE, PHYSICS_WIDE );

	if ( !narrow )
		views_physics_cell ( made, "Of its limit", PHYSICS_WIDE, gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::grow ( ui, gui::scroller ( ui, "physics rows" ), 1.0f );

	for ( int32_t i = 0; i < found.joints.count ( ) && i < GAUGING_ROWS; i++ ) {

		const play::readout_joint& one = found.joints [ i ];

		if ( views_physics_row ( made, "physics joint", i, made.selected && world::scene_key ( in, one.one ) == made.selected ) )
			pick = one.one;

		views_physics_name ( made, in, one.one, naming_title ( in, one.one ).get ( ), nullptr );

		if ( !narrow )
			views_physics_cell ( made, views_physics_between ( in, one.a, one.b ).get ( ), 0.0f, gui::tone::TEXT );

		views_physics_force ( made, one.force, most, "N", narrow );
		views_physics_cell ( made, views_physics_newtons ( one.torque, "Nm" ).get ( ), PHYSICS_WIDE, gui::tone::TEXT );

		if ( !narrow )
			views_physics_cell ( made, one.broken ? "Broken" : one.used < 0.0f ? "" : stock::writer ( ).fixed ( static_cast < double > ( one.used ) * 100.0, 0 ).add ( " %" ).get ( ), PHYSICS_WIDE, one.broken || one.used > 0.8f ? gui::tone::WARNING : gui::tone::TEXT );

		gui::end ( ui );

	}

	views_physics_more ( made, found.joints.count ( ) );
	views_physics_pick ( made, in, pick );

}

void workshop::views_physics_draw_solid ( const shell& made, world::world& in, const double* eye, stock::list < graphics::mesh_line >& out ) {

	stock::list < play::readout_line > lines;

	if ( made.gauging.drawn == 0 )
		return;

	play::readout_lines ( in, false, gauging_step ( made.play ), made.gauging.drawn, lines );

	for ( const play::readout_line& line : lines ) {

		const double from [ 3 ] = { line.from.x, line.from.y, line.from.z };
		const double to [ 3 ] = { line.to.x, line.to.y, line.to.z };

		views_space_line ( out, eye, from, to, line.color );

	}

}

void workshop::views_physics_draw_flat ( const shell& made, world::world& in, graphics::canvas& paint, float x, float y, float width, float height ) {

	stock::list < play::readout_line > lines;

	if ( made.gauging.drawn == 0 )
		return;

	play::readout_lines ( in, true, gauging_step ( made.play ), made.gauging.drawn, lines );

	for ( const play::readout_line& line : lines ) {

		float ends [ 4 ] = { };

		views_scene_to_screen ( made.scene.camera, x, y, width, height, line.from.x, line.from.y, ends [ 0 ], ends [ 1 ] );
		views_scene_to_screen ( made.scene.camera, x, y, width, height, line.to.x, line.to.y, ends [ 2 ], ends [ 3 ] );
		graphics::canvas_line ( paint, ends [ 0 ], ends [ 1 ], ends [ 2 ], ends [ 3 ], 1.0f, line.color );

	}

}