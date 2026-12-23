#include "workshop/views/doll/doll.h"
#include "workshop/dolls/dolls.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/views/body/body.h"
#include "workshop/views/motion/motion.h"
#include "workshop/views/space/space.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/scroller/scroller.h"
#include "play/characters/characters.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_doll ( shell& made, world::entity one, const animation::shelf_model& model, stock::text& wanted ) {

	gui::context& ui = made.ui;
	uint64_t id = world::scene_key ( *made.doc->in, one );
	const char* path = dolls_path ( *made.doc->in, one );
	const animation::shelf_ragdoll* kept = path [ 0 ] ? animation::shelf_ragdoll_find ( model, path ) : nullptr;

	if ( !kept || kept->failed ) {

		gui::column ( ui, "doll none", made.look.space_small, made.look.space_small );
		gui::label ( ui, gui::floating_wrap ( ui, kept ? kept->problem : stock::text ( "This character has no ragdoll file. One is made from its skeleton, with a capsule for every bone long enough." ), DOLL_NOTE ).get ( ), kept ? gui::tone::WARNING : gui::tone::TEXT_DIM );
		gui::row ( ui, "doll make", made.look.space_small );

		if ( gui::button ( ui, "Create ragdoll" ) )
			wanted = stock::writer ( ).add ( "ragdoll_create id=@" ).natural ( id ).take ( );

		gui::end ( ui );
		gui::end ( ui );

		return;

	}

	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	bool narrow = last && last->width < DOLL_NARROW;
	int32_t part = dolls_find ( kept->plan, made.animation.doll.joint );
	int32_t columns = gui::row ( ui, "doll", made.look.space_small );

	gui::grow ( ui, columns, 1.0f );
	views_doll_parts ( made, model, kept->plan, narrow );

	int32_t side = gui::scroller ( ui, "doll part", made.look.space_small, made.look.space_small );

	gui::grow ( ui, side, 1.0f );

	if ( part >= 0 )
		views_doll_part ( made, id, model, kept->plan.parts [ part ], narrow, wanted );
	else
		gui::label ( ui, "Pick a part here or in the scene", gui::tone::TEXT_DIM );

	views_doll_more ( made, id, model, kept->plan, wanted );
	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_doll_parts ( shell& made, const animation::shelf_model& model, const animation::ragdoll_plan& plan, bool narrow ) {

	gui::context& ui = made.ui;
	int32_t list = gui::scroller ( ui, "doll parts", 0.0f, made.look.space_small );

	gui::grow ( ui, list, 0.0f );
	gui::size ( ui, list, narrow ? DOLL_PARTS_NARROW : DOLL_PARTS, 0.0f );
	gui::label ( ui, stock::writer ( ).number ( plan.parts.count ( ) ).add ( plan.parts.count ( ) == 1 ? " part, " : " parts, " ).fixed ( plan.mass, 1 ).add ( " kg" ).get ( ), gui::tone::TEXT_DIM );

	for ( int32_t p = 0; p < plan.parts.count ( ); p++ ) {

		const animation::ragdoll_part& part = plan.parts [ p ];
		bool chosen = made.animation.doll.joint == part.joint;
		int32_t row = gui::row ( ui, "doll row", made.look.space, made.look.space_small, p );

		if ( gui::nodes_press ( ui, row ) )
			made.animation.doll.joint = part.joint;

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].radius = made.look.radius;
		ui.nodes [ row ].fill = chosen ? gui::tone::ACCENT_SOFT : ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;

		const gui::node* shown = chosen && made.animation.doll.revealing ? gui::nodes_before ( ui, ui.nodes [ row ].id ) : nullptr;
		const gui::node* around = shown ? gui::nodes_before ( ui, ui.nodes [ list ].id ) : nullptr;

		if ( around ) {

			ui.nodes [ list ].scroll += stock::max ( shown->y + shown->height - around->y - around->height + made.look.space_small, 0.0f );
			ui.nodes [ list ].scroll += stock::min ( shown->y - around->y - made.look.space_small, 0.0f );
			made.animation.doll.revealing = false;

		}

		int32_t name = gui::label ( ui, views_body_joint ( model, part.joint ) );

		gui::grow ( ui, name, 1.0f );
		gui::keep_start ( ui, name );
		gui::size ( ui, gui::label ( ui, part.parent < 0 ? "Free" : part.kind == RAGDOLLS_HINGE ? "Hinge" : "Ball", gui::tone::TEXT_DIM, 1 ), DOLL_KIND, 0.0f );

		if ( !narrow )
			gui::size ( ui, gui::label ( ui, stock::writer ( ).fixed ( part.mass, 1 ).add ( " kg" ).get ( ), gui::tone::TEXT_DIM, 2 ), DOLL_MASS, 0.0f );

		gui::end ( ui );

	}

	gui::end ( ui );

}

stock::text workshop::views_doll_line ( const shell& made, const char* action, uint64_t id, const animation::shelf_model& model, int32_t joint ) {

	return stock::writer ( ).add ( action ).add ( " id=@" ).natural ( id ).add ( " joint=" ).add ( actions_quoted ( model.bones.joints [ joint ].name ) ).add ( made.animation.doll.mirror ? " mirror=true" : "" ).take ( );

}

bool workshop::views_doll_numbers ( shell& made, const doll_field& field, int32_t row, bool narrow, bool& trying ) {

	gui::context& ui = made.ui;
	const char* axes [ 3 ] = { "x", "y", "z" };
	bool done = false;
	bool under = narrow && field.numbers > 1;

	if ( under )
		gui::label ( ui, field.label, gui::tone::TEXT_DIM, DOLL_KEYS + 10 + row );

	int32_t line = gui::row ( ui, "doll field", made.look.space_small, 0.0f, row );

	gui::align ( ui, line, gui::node_align::CENTER );

	if ( !under )
		gui::size ( ui, gui::label ( ui, field.label, gui::tone::TEXT_DIM, DOLL_KEYS ), DOLL_LABEL, 0.0f );

	for ( int32_t n = 0; n < field.numbers; n++ ) {

		float& kept = field.value [ n ];
		double now = static_cast < double > ( field.angle ? stock::degrees ( kept ) : kept );
		double changed = now;

		if ( field.numbers > 1 )
			gui::label ( ui, axes [ n ], gui::tone::TEXT_DIM, DOLL_KEYS + 1 + n );

		int32_t box = ui.nodes.count ( );
		int32_t how = gui::number ( ui, field.name, stock::writer ( ).fixed ( now, field.decimals ).get ( ), now, field.step, changed, n );

		if ( under )
			gui::grow ( ui, box, 1.0f );
		else
			gui::size ( ui, box, DOLL_FIELD, 0.0f );

		if ( ui.nodes [ box ].hovered && !ui.nodes [ box ].focused )
			made.cursor = SHELL_CURSOR_ACROSS;

		if ( how != NUMBER_DRAGGING && how != NUMBER_DONE )
			continue;

		kept = field.angle ? stock::radians ( static_cast < float > ( changed ) ) : static_cast < float > ( changed );
		trying = trying || how == NUMBER_DRAGGING;
		done = done || how == NUMBER_DONE;

	}

	gui::end ( ui );

	return done;

}

void workshop::views_doll_part ( shell& made, uint64_t id, const animation::shelf_model& model, const animation::ragdoll_part& part, bool narrow, stock::text& wanted ) {

	gui::context& ui = made.ui;
	doll_sheet& sheet = made.animation.doll;
	bool held = sheet.hold != DOLLS_HOLD_NONE;
	bool trying = false;
	animation::ragdoll_part shown = sheet.trying && sheet.tried.joint == part.joint ? sheet.tried : part;
	bool hinge = shown.kind == RAGDOLLS_HINGE;
	stock::text line = views_doll_line ( made, "ragdoll_part_set", id, model, part.joint );
	const doll_field fields [ ] = {
		{ .label = "One end", .name = "a", .numbers = 3, .step = 0.002, .decimals = 3, .value = &shown.a.x },
		{ .label = "Other end", .name = "b", .numbers = 3, .step = 0.002, .decimals = 3, .value = &shown.b.x },
		{ .label = "Radius", .name = "radius", .step = 0.002, .decimals = 3, .value = &shown.radius },
		{ .label = "Mass, kg", .name = "mass", .step = 0.05, .decimals = 2, .value = &shown.mass },
		{ .label = "Muscle", .name = "muscle", .step = 0.01, .decimals = 2, .value = &shown.muscle },
		{ .label = "Swing", .name = "swing", .step = 0.5, .decimals = 1, .angle = true, .value = &shown.swing },
		{ .label = "Axis", .name = "axis", .numbers = 3, .step = 0.01, .decimals = 2, .value = &shown.axis.x },
		{ .label = "Lower", .name = "lower", .step = 0.5, .decimals = 1, .angle = true, .value = &shown.lower },
		{ .label = "Upper", .name = "upper", .step = 0.5, .decimals = 1, .angle = true, .value = &shown.upper }
	};

	for ( int32_t f = 0; f < 9; f++ ) {

		bool joint = f >= 4;

		if ( joint && ( part.parent < 0 || ( f > 4 && hinge == ( f == 5 ) ) ) )
			continue;

		if ( !views_doll_numbers ( made, fields [ f ], f, narrow, trying ) )
			continue;

		stock::writer value;

		for ( int32_t n = 0; n < fields [ f ].numbers; n++ )
			value.add ( n > 0 ? " " : "" ).real ( fields [ f ].angle ? stock::degrees ( fields [ f ].value [ n ] ) : fields [ f ].value [ n ] );

		wanted = stock::writer ( ).add ( line ).letter ( ' ' ).add ( fields [ f ].name ).letter ( '=' ).add ( actions_quoted ( value.take ( ) ) ).take ( );

	}

	if ( part.parent >= 0 ) {

		stock::list < stock::text > kinds;
		int32_t picked = hinge ? 1 : 0;
		int32_t row = gui::row ( ui, "doll kind row", made.look.space_small );

		kinds.push ( stock::text ( "Ball" ) );
		kinds.push ( stock::text ( "Hinge" ) );
		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, gui::label ( ui, "Joint", gui::tone::TEXT_DIM, DOLL_KEYS ), DOLL_LABEL, 0.0f );

		if ( gui::choice ( ui, "doll kind", kinds [ picked ].get ( ), kinds, picked ) && picked != ( hinge ? 1 : 0 ) )
			wanted = stock::writer ( ).add ( line ).add ( picked == 1 ? " kind=hinge" : " kind=ball" ).take ( );

		gui::end ( ui );

	}

	int32_t row = gui::row ( ui, "doll mirror row", made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Both sides", gui::tone::TEXT_DIM, DOLL_KEYS ), DOLL_LABEL, 0.0f );

	int32_t box = ui.nodes.count ( );

	if ( gui::check ( ui, "doll mirror", sheet.mirror ) )
		sheet.mirror = !sheet.mirror;

	gui::tip ( ui, box, "Changes the part on the other side of the body as well" );
	gui::end ( ui );
	gui::row ( ui, "doll buttons", made.look.space_small );

	int32_t fit = ui.nodes.count ( );

	if ( gui::button ( ui, "Fit to skin" ) )
		wanted = views_doll_line ( made, "ragdoll_fit", id, model, part.joint );

	gui::tip ( ui, fit, "Sizes the capsule to the skin its joint moves" );

	if ( gui::button ( ui, "Remove part" ) )
		wanted = views_doll_line ( made, "ragdoll_part_remove", id, model, part.joint );

	gui::end ( ui );

	if ( held )
		return;

	sheet.trying = trying;
	sheet.tried = shown;

}

void workshop::views_doll_more ( shell& made, uint64_t id, const animation::shelf_model& model, const animation::ragdoll_plan& plan, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > names;
	stock::list < int32_t > joints;
	int32_t picked = -1;

	for ( int32_t joint : model.bones.skinned ) {

		if ( dolls_find ( plan, joint ) >= 0 )
			continue;

		joints.push ( joint );
		names.push ( stock::text ( views_body_joint ( model, joint ) ) );

	}

	if ( joints.empty ( ) )
		return;

	gui::row ( ui, "doll add row", made.look.space_small );

	if ( gui::choice ( ui, "doll add", "Add a part for", names, picked ) && picked >= 0 && picked < joints.count ( ) )
		wanted = views_doll_line ( made, "ragdoll_part_add", id, model, joints [ picked ] );

	gui::end ( ui );

}

bool workshop::views_doll_scene ( const shell& made, const world::world& in, doll_scene& out ) {

	const doll_sheet& sheet = made.animation.doll;
	world::entity one = made.animation.page == figure_page::RAGDOLL && !made.play.playing ? views_motion_figure ( made ) : world::entity ( );
	const char* path = one.valid ( ) ? dolls_path ( in, one ) : "";

	out.model = path [ 0 ] ? play::characters_model ( in, one ) : nullptr;

	if ( !out.model || out.model->failed )
		return false;

	const animation::shelf_ragdoll* kept = animation::shelf_ragdoll_find ( *out.model, path );

	if ( !kept || kept->failed )
		return false;

	out.plan = kept->plan;
	out.id = world::scene_key ( in, one );
	out.part = dolls_find ( out.plan, sheet.joint );

	if ( out.part >= 0 && sheet.trying && sheet.tried.joint == sheet.joint ) {

		out.plan.parts [ out.part ] = sheet.tried;
		animation::ragdolls_plan_finish ( *out.model, out.plan );

	}

	return play::doll_lines_stand ( in, one, *out.model, out.plan, out.at );

}

void workshop::views_doll_knobs ( const doll_scene& shown, const handle_view& view, stock::vector3d* out ) {

	const animation::ragdoll_part& part = shown.plan.parts [ shown.part ];
	const stock::transform& joint = shown.at.joints [ shown.part ];
	const stock::transform& body = shown.at.bodies [ shown.part ];
	stock::vector3 along = stock::rotate ( body.rotation, { 0.0f, 1.0f, 0.0f } );
	stock::vector3 across = stock::cross ( along, view.forward );

	if ( stock::length_squared ( across ) < HANDLING_FLAT )
		across = view.right;

	out [ 0 ] = stock::offset ( shown.at.origin, stock::transform_point ( joint, part.a ) );
	out [ 1 ] = stock::offset ( shown.at.origin, stock::transform_point ( joint, part.b ) );
	out [ 2 ] = stock::offset ( shown.at.origin, body.position + stock::normalize ( across ) * part.radius );

}

void workshop::views_doll_focus ( const shell& made, const world::world& in, stock::vector3d& middle, float& reach ) {

	doll_scene shown;

	if ( !views_doll_scene ( made, in, shown ) || shown.part < 0 )
		return;

	const animation::ragdoll_part& part = shown.plan.parts [ shown.part ];

	middle = stock::offset ( shown.at.origin, shown.at.bodies [ shown.part ].position );
	reach = ( stock::length ( part.b - part.a ) + part.radius * 2.0f ) * DOLL_FOCUS_REACH;

}

bool workshop::views_doll_draw ( const shell& made, const world::world& in, const handle_view& view, stock::list < graphics::mesh_line >& out ) {

	const float plain [ 4 ] = { 0.36f, 0.86f, 0.46f, 0.45f };
	const float acting [ 4 ] = { 0.36f, 0.74f, 0.98f, 0.95f };
	const float picked [ 4 ] = { 0.98f, 0.72f, 0.26f, 1.0f };
	stock::list < stock::vector3d > outline;
	stock::vector3d knobs [ 3 ];
	doll_scene shown;

	if ( !views_doll_scene ( made, in, shown ) )
		return false;

	for ( int32_t p = 0; p < shown.plan.parts.count ( ); p++ )
		if ( p != shown.part )
			play::doll_lines_shape ( shown.plan, shown.at, p, outline );

	views_space_outline ( out, view.eye, outline, plain );
	outline.clear ( );

	if ( shown.part < 0 )
		return true;

	play::doll_lines_limits ( shown.plan, shown.at, shown.part, outline );
	views_space_outline ( out, view.eye, outline, acting );
	outline.clear ( );
	play::doll_lines_shape ( shown.plan, shown.at, shown.part, outline );
	views_space_outline ( out, view.eye, outline, picked );
	views_doll_knobs ( shown, view, knobs );

	for ( const stock::vector3d& knob : knobs ) {

		const double at [ 3 ] = { knob.x, knob.y, knob.z };
		world::placed_transform placed;

		placed.position = knob;
		views_space_box ( placed, handling_arm ( view, at ) * DOLL_KNOB / HANDLING_ARM, view.eye, picked, out );

	}

	return true;

}

int32_t workshop::views_doll_under ( const doll_scene& shown, const handle_view& view, float px, float py ) {

	int32_t found = -1;
	double nearest = 0.0;

	for ( int32_t p = 0; p < shown.plan.parts.count ( ); p++ ) {

		const animation::ragdoll_part& part = shown.plan.parts [ p ];
		stock::vector3d ends [ 2 ] = { stock::offset ( shown.at.origin, stock::transform_point ( shown.at.joints [ p ], part.a ) ), stock::offset ( shown.at.origin, stock::transform_point ( shown.at.joints [ p ], part.b ) ) };
		stock::vector3d middle = stock::offset ( shown.at.origin, shown.at.bodies [ p ].position );
		const double at [ 3 ] = { middle.x, middle.y, middle.z };
		float xs [ 2 ] = { };
		float ys [ 2 ] = { };
		bool seen = true;

		for ( int32_t e = 0; e < 2; e++ ) {

			const double end [ 3 ] = { ends [ e ].x, ends [ e ].y, ends [ e ].z };

			seen = handling_screen ( view, end, xs [ e ], ys [ e ] ) && seen;

		}

		if ( !seen || handling_segment ( px, py, xs [ 0 ], ys [ 0 ], xs [ 1 ], ys [ 1 ] ) > part.radius / handling_arm ( view, at ) * HANDLING_ARM )
			continue;

		double away = ( at [ 0 ] - view.eye [ 0 ] ) * view.forward.x + ( at [ 1 ] - view.eye [ 1 ] ) * view.forward.y + ( at [ 2 ] - view.eye [ 2 ] ) * view.forward.z;

		if ( found >= 0 && away >= nearest )
			continue;

		found = p;
		nearest = away;

	}

	return found;

}

bool workshop::views_doll_drag ( shell& made, const world::world& in, const handle_view& view, bool started ) {

	doll_sheet& sheet = made.animation.doll;
	const gui::pointer_state& pointer = made.ui.pointer;
	doll_scene shown;

	if ( ( !started && sheet.hold == DOLLS_HOLD_NONE ) || !views_doll_scene ( made, in, shown ) ) {

		sheet.hold = DOLLS_HOLD_NONE;

		return false;

	}

	if ( started ) {

		stock::vector3d knobs [ 3 ];

		if ( shown.part >= 0 )
			views_doll_knobs ( shown, view, knobs );

		for ( int32_t k = 0; shown.part >= 0 && k < 3; k++ ) {

			const double at [ 3 ] = { knobs [ k ].x, knobs [ k ].y, knobs [ k ].z };
			float sx = 0.0f;
			float sy = 0.0f;

			if ( !handling_screen ( view, at, sx, sy ) || stock::abs ( sx - pointer.x ) > DOLL_KNOB || stock::abs ( sy - pointer.y ) > DOLL_KNOB )
				continue;

			sheet.hold = DOLLS_HOLD_A + k;
			sheet.tried = shown.plan.parts [ shown.part ];

			for ( int32_t a = 0; a < 3; a++ )
				sheet.held [ a ] = at [ a ];

			return true;

		}

		int32_t under = views_doll_under ( shown, view, pointer.x, pointer.y );

		if ( under < 0 )
			return false;

		sheet.joint = shown.plan.parts [ under ].joint;
		sheet.revealing = true;
		sheet.trying = false;

		return true;

	}

	if ( !pointer.down || shown.part < 0 ) {

		views_doll_drop ( made, shown );

		return true;

	}

	double now [ 3 ] = { };

	if ( !handling_point ( view, handle_part::ALL, stock::quaternion ( ), sheet.held, pointer.x, pointer.y, now ) )
		return true;

	stock::vector3 local = stock::transform_point ( stock::transform_inverse ( shown.at.joints [ shown.part ] ), stock::relative ( { now [ 0 ], now [ 1 ], now [ 2 ] }, shown.at.origin ) );

	if ( sheet.hold == DOLLS_HOLD_A )
		sheet.tried.a = local;
	else if ( sheet.hold == DOLLS_HOLD_B )
		sheet.tried.b = local;
	else
		sheet.tried.radius = stock::max ( stock::length ( local - animation::hitboxes_closest ( sheet.tried.a, sheet.tried.b, local ) ), HITBOXES_LEAST_RADIUS );

	sheet.trying = true;

	return true;

}

void workshop::views_doll_drop ( shell& made, const doll_scene& shown ) {

	doll_sheet& sheet = made.animation.doll;
	const char* names [ 2 ] = { "a", "b" };
	bool changed = sheet.trying && shown.part >= 0;
	int32_t hold = sheet.hold;

	sheet.hold = DOLLS_HOLD_NONE;
	sheet.trying = false;

	if ( !changed )
		return;

	stock::writer line;

	line.add ( views_doll_line ( made, "ragdoll_part_set", shown.id, *shown.model, sheet.joint ) );

	if ( hold == DOLLS_HOLD_RADIUS ) {

		line.add ( " radius=" ).fixed ( sheet.tried.radius, 4 );

	} else {

		const stock::vector3& end = hold == DOLLS_HOLD_A ? sheet.tried.a : sheet.tried.b;

		line.letter ( ' ' ).add ( names [ hold - DOLLS_HOLD_A ] ).add ( "=\"" ).fixed ( end.x, 4 ).letter ( ' ' ).fixed ( end.y, 4 ).letter ( ' ' ).fixed ( end.z, 4 ).letter ( '"' );

	}

	shell_act ( made, line.get ( ) );

}