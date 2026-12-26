#include "workshop/views/landscaping/landscaping.h"
#include "workshop/views/space/space.h"
#include "workshop/browsing/browsing.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/number/number.h"
#include "gui/input/input.h"
#include "os/time/clock/clock.h"
#include "play/forming/forming.h"
#include "play/ground_looks/ground_looks.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

world::entity workshop::views_landscaping_ground ( const shell& made, const world::world& in ) {

	if ( !made.doc || !made.selected || made.play.playing || made.network.running || !made.scene.space )
		return world::entity ( );

	world::entity one = world::scenes_find ( in, made.selected );

	return one.valid ( ) && in.types.heights_3d >= 0 && world::world_has ( in, one, in.types.heights_3d ) ? one : world::entity ( );

}

bool workshop::views_landscaping_shown ( const world::world& in, world::entity one ) {

	lathe::heights_3d rule;

	return in.types.heights_3d >= 0 && world::cells_read ( in, one, in.types.heights_3d, rule ) && rule.shown;

}

bool workshop::views_landscaping_box ( const world::world& in, world::entity one, world::placed_transform& out ) {

	world::placed_transform placed;
	stock::vector3 size;
	stock::shared < play::forming_relief > relief;

	if ( !views_landscaping_shown ( in, one ) || !play::ground_looks_place ( in, one, placed, size, relief ) )
		return false;

	stock::vector3 up = stock::rotate ( placed.rotation, { 0.0f, size.y * 0.5f, 0.0f } );

	out.position = { placed.position.x + up.x, placed.position.y + up.y, placed.position.z + up.z };
	out.rotation = placed.rotation;
	out.scale = size;

	return true;

}

bool workshop::views_landscaping_met ( const world::world& in, world::entity one, const double* from, const float* toward, float& distance ) {

	world::placed_transform placed;
	stock::vector3 size;
	stock::shared < play::forming_relief > relief;

	if ( !views_landscaping_shown ( in, one ) || !play::ground_looks_place ( in, one, placed, size, relief ) )
		return true;

	stock::quaternion back = stock::conjugate ( placed.rotation );

	return play::sculpting_ray ( *relief.get ( ), size, stock::rotate ( back, stock::relative ( { from [ 0 ], from [ 1 ], from [ 2 ] }, placed.position ) ), stock::rotate ( back, { toward [ 0 ], toward [ 1 ], toward [ 2 ] } ), distance );

}

bool workshop::views_landscaping_scene ( const shell& made, const world::world& in ) {

	return made.scene.grounds.held && !made.scene.measure.held && views_landscaping_ground ( made, in ).valid ( );

}

bool workshop::views_landscaping_aim ( ground_brush& brush, const landscape_place& place, const handle_view& view, float x, float y ) {

	double from [ 3 ] = { };
	stock::vector3 toward;
	stock::quaternion back = stock::conjugate ( place.placed.rotation );
	stock::shared < play::forming_relief > relief = play::forming_relief_share ( place.picture.get ( ) );
	float distance = 0.0f;

	handling_ray ( view, x, y, from, toward );
	brush.aimed = relief.get ( ) && play::sculpting_ray ( *relief.get ( ), place.size, stock::rotate ( back, stock::relative ( { from [ 0 ], from [ 1 ], from [ 2 ] }, place.placed.position ) ), stock::rotate ( back, toward ), distance );

	if ( brush.aimed )
		brush.at = { from [ 0 ] + static_cast < double > ( toward.x * distance ), from [ 1 ] + static_cast < double > ( toward.y * distance ), from [ 2 ] + static_cast < double > ( toward.z * distance ) };

	return brush.aimed;

}

bool workshop::views_landscaping_begin ( shell& made, const world::world& in, const landscape_place& place ) {

	ground_brush& brush = made.scene.grounds;
	stock::text why;
	bool fine = false;

	brush.ground = play::sculpt_ground ( );
	brush.paint = play::sculpt_paint ( );
	brush.path = place.picture;

	if ( brush.mode == play::sculpt_mode::PAINT )
		fine = landscaping_paint_find ( in, place.one, browsing_root ( *made.at->game ), brush.path, why ) && landscaping_paint_load ( brush.path, brush.before, brush.paint, why );
	else
		fine = landscaping_load ( place, brush.before, brush.ground, why );

	if ( !fine ) {

		shell_say ( made, why.get ( ) );

		return false;

	}

	stock::vector3 spot = landscaping_into ( place, brush.at );

	brush.level = place.size.y > 0.0f ? stock::saturate ( spot.y / place.size.y ) : 0.0f;
	brush.id = made.selected;
	brush.changed = 0;
	brush.stroking = true;
	brush.last = static_cast < double > ( os::clock_now ( ) ) * 1.0e-9 - LANDSCAPING_VIEW_FIRST;
	brush.shown = brush.last;

	return true;

}

void workshop::views_landscaping_stroke ( shell& made, const landscape_place& place ) {

	ground_brush& brush = made.scene.grounds;
	double now = static_cast < double > ( os::clock_now ( ) ) * 1.0e-9;
	float passed = static_cast < float > ( stock::clamp ( now - brush.last, 0.0, LANDSCAPING_VIEW_LONGEST ) );
	stock::vector3 spot = landscaping_into ( place, brush.at );
	play::sculpt_touch touch;

	brush.last = now;

	if ( !brush.aimed )
		return;

	touch.mode = brush.mode;
	touch.x = spot.x;
	touch.z = spot.z;
	touch.radius = brush.radius;
	touch.level = brush.level;
	touch.layer = brush.layer;
	touch.size = place.size;

	bool moves = brush.mode == play::sculpt_mode::RAISE || brush.mode == play::sculpt_mode::LOWER;

	touch.share = brush.strength * passed * ( moves ? 1.0f : LANDSCAPING_VIEW_PACE );

	if ( moves && made.ui.pointer.shift )
		touch.mode = brush.mode == play::sculpt_mode::RAISE ? play::sculpt_mode::LOWER : play::sculpt_mode::RAISE;

	if ( brush.mode != play::sculpt_mode::PAINT ) {

		int32_t changed = play::sculpting_dab ( brush.ground, touch );

		brush.changed += changed;

		if ( changed > 0 )
			play::forming_relief_put ( brush.path.get ( ), play::sculpting_relief ( brush.ground ) );

		return;

	}

	brush.changed += play::sculpting_brush ( brush.paint, touch );

	if ( now - brush.shown < LANDSCAPING_VIEW_AGAIN || brush.changed == 0 )
		return;

	stock::text whole;
	stock::text why;

	brush.shown = now;

	if ( play::sculpting_paint_write ( brush.paint, whole ) )
		landscaping_write ( brush.path, whole, why );

}

bool workshop::views_landscaping_input ( shell& made, const handle_view& view, bool over ) {

	gui::context& ui = made.ui;
	ground_brush& brush = made.scene.grounds;
	landscape_place place;
	stock::text why;

	if ( !made.doc || !made.doc->in || made.play.playing || made.network.running ) {

		if ( brush.stroking && made.doc && made.doc->in )
			views_landscaping_finish ( made );

		brush.stroking = false;
		brush.aimed = false;

		return false;

	}

	world::world& in = *made.doc->in;

	if ( brush.stroking ) {

		if ( ui.pointer.down && landscaping_find ( in, world::scenes_find ( in, brush.id ), place, why ) ) {

			views_landscaping_aim ( brush, place, view, ui.pointer.x, ui.pointer.y );
			views_landscaping_stroke ( made, place );

		} else {

			views_landscaping_finish ( made );

		}

		return true;

	}

	brush.aimed = false;

	if ( !over || made.scene.orbiting || ui.pointer.alt || made.scene.handling.id || made.scene.lifting.id || !views_landscaping_scene ( made, in ) )
		return false;

	if ( !landscaping_find ( in, views_landscaping_ground ( made, in ), place, why ) || !views_landscaping_aim ( brush, place, view, ui.pointer.x, ui.pointer.y ) )
		return false;

	if ( ui.pointer.down && !ui.was_down && views_landscaping_begin ( made, in, place ) )
		views_landscaping_stroke ( made, place );

	return true;

}

void workshop::views_landscaping_finish ( shell& made ) {

	ground_brush& brush = made.scene.grounds;
	stock::text after;
	bool fine = brush.mode == play::sculpt_mode::PAINT ? play::sculpting_paint_write ( brush.paint, after ) : play::sculpting_ground_write ( brush.ground, after );

	brush.stroking = false;

	if ( brush.changed > 0 && fine && after != brush.before && !journal_file ( *made.doc, brush.path.get ( ), brush.before, after, landscaping_write, landscaping_title ( brush.mode ) ) ) {

		play::forming_forget ( brush.path.get ( ) );
		shell_say ( made, made.doc->problem.get ( ) );

	}

	brush.ground = play::sculpt_ground ( );
	brush.paint = play::sculpt_paint ( );
	brush.before = stock::text ( );

}

void workshop::views_landscaping_draw ( const shell& made, const world::world& in, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	const ground_brush& brush = made.scene.grounds;
	landscape_place place;
	stock::text why;
	stock::list < stock::vector3d > outline;

	if ( !brush.aimed || !views_landscaping_scene ( made, in ) || !landscaping_find ( in, views_landscaping_ground ( made, in ), place, why ) )
		return;

	stock::shared < play::forming_relief > relief = play::forming_relief_share ( place.picture.get ( ) );
	stock::vector3 middle = landscaping_into ( place, brush.at );

	if ( !relief.get ( ) || !relief.get ( )->problem.empty ( ) || relief.get ( )->columns < 1 )
		return;

	auto spot = [ & ] ( int32_t side ) {

		float turn = static_cast < float > ( side ) / static_cast < float > ( LANDSCAPING_VIEW_SIDES ) * 6.2831853f;
		stock::vector3 point = { stock::clamp ( middle.x + stock::cos ( turn ) * brush.radius, place.size.x * -0.5f, place.size.x * 0.5f ), 0.0f, stock::clamp ( middle.z + stock::sin ( turn ) * brush.radius, place.size.z * -0.5f, place.size.z * 0.5f ) };

		point.y = play::sculpting_height ( *relief.get ( ), place.size, point.x, point.z );
		point = stock::rotate ( place.placed.rotation, point );

		return stock::vector3d { place.placed.position.x + point.x, place.placed.position.y + point.y, place.placed.position.z + point.z };

	};

	for ( int32_t side = 0; side < LANDSCAPING_VIEW_SIDES; side++ ) {

		outline.push ( spot ( side ) );
		outline.push ( spot ( side + 1 ) );

	}

	views_space_outline ( out, eye, outline, color );

}

bool workshop::views_landscaping_tools ( shell& made, float x, float y ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );

	if ( !in || !views_landscaping_ground ( made, *in ).valid ( ) )
		return false;

	const gui::glyph marks [ SCULPTING_MODES ] = { gui::glyph::ADD, gui::glyph::DOWN, gui::glyph::CURVE, gui::glyph::PLANE, gui::glyph::ERASER, gui::glyph::BUCKET, gui::glyph::BRUSH };
	ground_brush& brush = made.scene.grounds;
	bool held = views_landscaping_scene ( made, *in );
	int32_t bar = gui::overlay ( ui, "ground", x, y, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ bar ].axis = gui::node_axis::ROW;
	ui.nodes [ bar ].padding = 2.0f;
	ui.nodes [ bar ].gap = 2.0f;
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::blocking ( ui, bar );

	for ( int32_t i = 0; i < SCULPTING_MODES; i++ ) {

		play::sculpt_mode mode = static_cast < play::sculpt_mode > ( i );

		if ( views_space_tool_button ( made, landscaping_title ( mode ), "terrain_brush", marks [ i ], held && brush.mode == mode ) )
			shell_act ( made, action_line ( "terrain_brush" ).text ( "mode", landscaping_modes [ i ] ) );

	}

	auto number = [ & ] ( const char* name, const char* tip, float& value, double drag, double least, double most ) {

		double shown = stock::round ( static_cast < double > ( value ) * 1000.0 ) / 1000.0;
		double typed = shown;
		int32_t field = ui.nodes.count ( );
		int32_t done = gui::number ( ui, name, stock::writer ( ).real ( shown ).get ( ), shown, drag, typed );

		gui::size ( ui, field, LANDSCAPING_VIEW_NUMBER, made.look.control_height - 2.0f );
		gui::tip ( ui, field, tip );

		if ( ui.nodes [ field ].hovered && !ui.nodes [ field ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( done == NUMBER_DRAGGING || done == NUMBER_DONE )
			value = static_cast < float > ( stock::clamp ( typed, least, most ) );

	};

	if ( held && brush.mode == play::sculpt_mode::PAINT ) {

		const char* titles [ SCULPTING_LAYERS + 1 ] = { "Lowest layer", "Layer 1", "Layer 2", "Layer 3" };
		stock::list < stock::text > names;
		int32_t layer = brush.layer;
		int32_t field = ui.nodes.count ( );

		for ( const char* title : titles )
			names.push ( stock::text ( title ) );

		bool picked = gui::choice ( ui, "ground layer", names [ layer ].get ( ), names, layer );

		gui::size ( ui, field, 0.0f, made.look.control_height - 2.0f );

		if ( picked )
			shell_act ( made, action_line ( "terrain_brush" ).number ( "layer", layer ) );

	}

	if ( held ) {

		number ( "ground reach", "How far the brush reaches from its middle, in meters", brush.radius, LANDSCAPING_VIEW_DRAG, LANDSCAPING_RADIUS_LEAST, LANDSCAPING_RADIUS_MOST );
		number ( "ground strength", "How fast the brush works, 0 to 1", brush.strength, LANDSCAPING_VIEW_FINE, 0.0, 1.0 );

	}

	gui::end ( ui );

	return true;

}