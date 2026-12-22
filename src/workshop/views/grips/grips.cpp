#include "workshop/views/grips/grips.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/views/wiring/wiring.h"
#include "workshop/actions/actions.h"
#include "animation/skeletal/wiring/wiring.h"
#include "play/characters/characters.h"
#include "play/wiring/wiring.h"
#include "world/links/transforms/transforms.h"
#include "world/scenes/scenes.h"
#include "gui/layout/layout.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const animation::shelf_wiring* workshop::views_grips_rig ( const shell& made, const world::world& in, world::entity& one ) {

	one = made.selected && !made.play.playing ? world::scenes_find ( in, made.selected ) : world::entity ( );

	const animation::shelf_wiring* kept = one.valid ( ) ? play::wiring_of ( in, one ) : nullptr;

	return kept && !kept->failed && !kept->made.grips.empty ( ) ? kept : nullptr;

}

bool workshop::views_grips_center ( const world::world& in, world::entity one, const animation::shelf_wiring& rig, int32_t grip, double* out ) {

	const animation::wiring_grip& held = rig.made.grips [ grip ];
	animation::pose posed;

	if ( held.joint_at < 0 )
		return false;

	play::characters_pose_read ( in, one, rig.model->bones, posed );

	world::placed_transform placed = world::transforms_world ( in, one );
	stock::transform body;

	body.rotation = stock::normalize ( placed.rotation );
	body.scale = placed.scale;

	stock::vector3 at = stock::transform_point ( body, animation::grips_place ( held, rig.model->bones, posed ) );

	out [ 0 ] = placed.position.x + static_cast < double > ( at.x );
	out [ 1 ] = placed.position.y + static_cast < double > ( at.y );
	out [ 2 ] = placed.position.z + static_cast < double > ( at.z );

	return true;

}

int32_t workshop::views_grips_at ( const shell& made, const world::world& in, const handle_view& view, float px, float py ) {

	world::entity one;
	const animation::shelf_wiring* rig = views_grips_rig ( made, in, one );
	int32_t found = -1;
	float nearest = GRIPS_PICK;

	for ( int32_t g = 0; rig && g < rig->made.grips.count ( ); g++ ) {

		double center [ 3 ] = { };
		float sx = 0.0f;
		float sy = 0.0f;

		if ( !views_grips_center ( in, one, *rig, g, center ) || !handling_screen ( view, center, sx, sy ) )
			continue;

		float away = stock::max ( stock::abs ( px - sx ), stock::abs ( py - sy ) );

		if ( away > nearest )
			continue;

		nearest = away;
		found = g;

	}

	return found;

}

bool workshop::views_grips_point ( const handle_view& view, const stock::quaternion& turn, const animation::wiring_grip& held, const double* center, float px, float py, double* out ) {

	stock::vector3 axes [ GRIPS_AXES ];
	double from [ 3 ] = { };
	stock::vector3 toward;
	int32_t used = 0;

	for ( int32_t a = 0; a < GRIPS_AXES; a++ )
		if ( held.controls [ a ] >= 0 )
			axes [ used++ ] = handling_axis ( a, turn );

	handling_ray ( view, px, py, from, toward );

	stock::vector3 reach = { static_cast < float > ( center [ 0 ] - from [ 0 ] ), static_cast < float > ( center [ 1 ] - from [ 1 ] ), static_cast < float > ( center [ 2 ] - from [ 2 ] ) };

	if ( used == 1 ) {

		float both = stock::dot ( axes [ 0 ], toward );
		float flat = 1.0f - both * both;

		if ( flat < GRIPS_FLAT )
			return false;

		handling_offset ( center, axes [ 0 ], ( both * stock::dot ( toward, reach ) - stock::dot ( axes [ 0 ], reach ) ) / flat, out );

		return true;

	}

	stock::vector3 normal = used == 2 ? stock::normalize ( stock::cross ( axes [ 0 ], axes [ 1 ] ) ) : view.forward;
	float facing = stock::dot ( normal, toward );

	if ( stock::abs ( facing ) < GRIPS_FACING ) {

		normal = view.forward;
		facing = stock::dot ( normal, toward );

	}

	float distance = stock::dot ( normal, reach ) / facing;

	if ( distance <= 0.0f )
		return false;

	handling_offset ( from, toward, distance, out );

	return true;

}

bool workshop::views_grips_move ( shell& made, const world::world& in, const handle_view& view, bool over ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	grip_drag& drag = made.scene.gripping;
	bool free = !made.scene.orbiting && made.scene.handling.id == 0 && made.scene.lifting.id == 0;

	if ( drag.id && ( !pointer.down || made.play.playing ) ) {

		stock::text said;

		if ( drag.moved && made.at ) {

			bool fine = grips_end ( *made.at, drag, said );

			shell_say ( made, fine ? said.get ( ) : made.doc->problem.get ( ) );

		}

		drag = grip_drag ( );

		return true;

	}

	if ( drag.id ) {

		views_grips_steer ( made, in, view );

		return true;

	}

	made.scene.grip_hot = over && free ? views_grips_at ( made, in, view, pointer.x, pointer.y ) : -1;

	if ( made.scene.grip_hot < 0 )
		return false;

	made.scene.hot = handle_part::NONE;

	if ( !pointer.down || made.ui.was_down || pointer.alt || !made.at )
		return false;

	world::entity one;
	const animation::shelf_wiring* rig = views_grips_rig ( made, in, one );

	if ( !rig || !grips_begin ( in, one, made.scene.grip_hot, drag ) || !views_grips_center ( in, one, *rig, made.scene.grip_hot, drag.center ) || !views_grips_point ( view, stock::normalize ( world::transforms_world ( in, one ).rotation ), rig->made.grips [ made.scene.grip_hot ], drag.center, pointer.x, pointer.y, drag.grabbed ) ) {

		drag = grip_drag ( );

		return true;

	}

	drag.from_x = pointer.x;
	drag.from_y = pointer.y;
	made.wiring.grip = made.scene.grip_hot;

	return true;

}

void workshop::views_grips_steer ( shell& made, const world::world& in, const handle_view& view ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	grip_drag& drag = made.scene.gripping;
	world::entity one = world::scenes_find ( in, drag.id );
	const animation::shelf_wiring* rig = one.valid ( ) ? play::wiring_of ( in, one ) : nullptr;
	double at [ 3 ] = { };

	if ( !rig || rig->failed || drag.grip >= rig->made.grips.count ( ) || ( !drag.moved && stock::abs ( pointer.x - drag.from_x ) + stock::abs ( pointer.y - drag.from_y ) < GRIPS_DRAG_START ) )
		return;

	world::placed_transform placed = world::transforms_world ( in, one );

	if ( !views_grips_point ( view, stock::normalize ( placed.rotation ), rig->made.grips [ drag.grip ], drag.center, pointer.x, pointer.y, at ) )
		return;

	stock::vector3 moved = { static_cast < float > ( at [ 0 ] - drag.grabbed [ 0 ] ), static_cast < float > ( at [ 1 ] - drag.grabbed [ 1 ] ), static_cast < float > ( at [ 2 ] - drag.grabbed [ 2 ] ) };

	moved = stock::rotate ( stock::conjugate ( stock::normalize ( placed.rotation ) ), moved );
	moved.x = placed.scale.x != 0.0f ? moved.x / placed.scale.x : 0.0f;
	moved.y = placed.scale.y != 0.0f ? moved.y / placed.scale.y : 0.0f;
	moved.z = placed.scale.z != 0.0f ? moved.z / placed.scale.z : 0.0f;
	grips_drag ( *made.at, drag, moved );

}

void workshop::views_grips_draw ( const shell& made, const world::world& in, const handle_view& view, graphics::canvas& paint ) {

	world::entity one;
	const animation::shelf_wiring* rig = views_grips_rig ( made, in, one );
	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	const float* panel = gui::style_color ( made.look, gui::tone::PANEL );
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	int32_t lit = made.scene.gripping.id ? made.scene.gripping.grip : made.scene.grip_hot;

	for ( int32_t g = 0; rig && g < rig->made.grips.count ( ); g++ ) {

		double center [ 3 ] = { };
		float sx = 0.0f;
		float sy = 0.0f;

		if ( !views_grips_center ( in, one, *rig, g, center ) || !handling_screen ( view, center, sx, sy ) || !gui::input_hits ( { .x = sx, .y = sy, .inside = true }, view.x, view.y, view.width, view.height ) )
			continue;

		float left = stock::round ( sx - GRIPS_SIDE * 0.5f );
		float top = stock::round ( sy - GRIPS_SIDE * 0.5f );

		graphics::canvas_rounded ( paint, left - 1.0f, top - 1.0f, GRIPS_SIDE + 2.0f, GRIPS_SIDE + 2.0f, GRIPS_RADIUS + 1.0f, panel );
		graphics::canvas_rounded ( paint, left, top, GRIPS_SIDE, GRIPS_SIDE, GRIPS_RADIUS, g == lit ? text : accent );

		if ( g != lit )
			continue;

		const stock::text& name = rig->made.grips [ g ].name;
		float wide = 0.0f;
		float tall = 0.0f;
		float inset = made.look.space_small;

		gui::layout_text ( made.ui, name.get ( ), made.look.text, wide, tall );

		float label = stock::min ( left + GRIPS_SIDE + made.look.space, view.x + view.width - wide - inset * 2.0f );

		graphics::canvas_rounded ( paint, label, stock::round ( sy - tall * 0.5f ) - inset, wide + inset * 2.0f, tall + inset * 2.0f, 4.0f, gui::style_color ( made.look, gui::tone::RAISED ) );
		views_scene_words ( made, paint, name.get ( ), label + inset, stock::round ( sy - tall * 0.5f ), text );

	}

}

void workshop::views_grips_side ( shell& made, const animation::wiring& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	wiring_sheet& sheet = made.wiring;
	int32_t head = gui::row ( ui, "grips head", made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	gui::label ( ui, "Grips" );
	gui::space ( ui, "grips gap", 1.0f );

	if ( views_space_tool_button ( made, "Add grip", "rig_grip_add", gui::glyph::ADD, false ) ) {

		const animation::wiring_node* posed = sheet.node >= 0 && sheet.node < shown.nodes.count ( ) ? &shown.nodes [ sheet.node ] : nullptr;
		const animation::shelf_model* model = views_wiring_model ( made );
		stock::text joint = posed && !posed->joint.empty ( ) ? posed->joint : model && !model->bones.joints.empty ( ) ? model->bones.joints [ 0 ].name : stock::text ( "Hips" );
		stock::text name = views_machine_free_name ( "grip ", shown.grips.count ( ) + 1, [ & ] ( const char* tried ) {

			return animation::grips_find ( shown, tried ) >= 0;

		} );

		wanted = stock::writer ( ).add ( views_wiring_line ( made, "rig_grip_add" ) ).add ( " name=" ).add ( actions_quoted ( name ) ).add ( " joint=" ).add ( actions_quoted ( joint ) ).take ( );
		sheet.grip = shown.grips.count ( );

	}

	gui::end ( ui );

	for ( int32_t g = 0; g < shown.grips.count ( ); g++ )
		if ( gui::selectable ( ui, shown.grips [ g ].name.get ( ), g == sheet.grip, g ) )
			sheet.grip = g == sheet.grip ? -1 : g;

	if ( shown.grips.empty ( ) )
		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "A grip sits on a joint in the scene view; dragging it sets controls" ), MACHINE_SIDE_LEAST - made.look.space * 4.0f ).get ( ), gui::tone::TEXT_DIM );

	if ( sheet.grip >= 0 && sheet.grip < shown.grips.count ( ) )
		views_grips_picked ( made, shown, wanted );

}

void workshop::views_grips_picked ( shell& made, const animation::wiring& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	wiring_sheet& sheet = made.wiring;
	const animation::wiring_grip& one = shown.grips [ sheet.grip ];
	const char* labels [ GRIPS_AXES ] = { "Along x", "Along y", "Along z" };
	const char* names [ GRIPS_AXES ] = { " x=", " y=", " z=" };
	stock::text line = stock::writer ( ).add ( views_wiring_line ( made, "rig_grip_set" ) ).add ( " grip=" ).add ( actions_quoted ( one.name ) ).take ( );
	stock::list < stock::text > controls;
	stock::text typed;

	controls.push ( stock::text ( "none" ) );

	for ( const animation::wiring_control& control : shown.controls )
		controls.push ( control.name );

	if ( views_wiring_field ( made, "Name", one.name.get ( ), RIG_GRIP_INDEX, typed ) && !typed.empty ( ) )
		wanted = stock::writer ( ).add ( line ).add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );

	views_wiring_joint ( made, "Joint", " joint=", one.joint, line, RIG_GRIP_INDEX + 1, wanted );

	for ( int32_t a = 0; a < GRIPS_AXES; a++ ) {

		int32_t row = gui::row ( ui, labels [ a ], made.look.space_small, 0.0f, RIG_GRIP_INDEX );
		int32_t picked = one.controls [ a ] + 1;

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, gui::label ( ui, labels [ a ], gui::tone::TEXT_DIM, RIG_GRIP_INDEX ), RIG_LABEL_WIDTH, 0.0f );

		if ( gui::choice ( ui, labels [ a ], controls [ picked ].get ( ), controls, picked ) && picked >= 0 && picked < controls.count ( ) )
			wanted = stock::writer ( ).add ( line ).add ( names [ a ] ).add ( actions_quoted ( controls [ picked ] ) ).take ( );

		gui::end ( ui );

	}

	const float* vectors [ 2 ] = { one.travel, one.offset };
	const char* titles [ 2 ] = { "Travel", "Offset" };
	const char* fields [ 2 ] = { " travel=", " offset=" };

	for ( int32_t v = 0; v < 2; v++ ) {

		stock::text now = stock::writer ( ).real ( vectors [ v ] [ 0 ] ).add ( " " ).real ( vectors [ v ] [ 1 ] ).add ( " " ).real ( vectors [ v ] [ 2 ] ).take ( );

		if ( views_wiring_field ( made, titles [ v ], now.get ( ), RIG_GRIP_INDEX + 2 + v, typed ) && !typed.empty ( ) )
			wanted = stock::writer ( ).add ( line ).add ( fields [ v ] ).add ( actions_quoted ( typed ) ).take ( );

	}

	gui::row ( ui, "rig grip buttons", made.look.space_small );

	if ( gui::button ( ui, "Remove", RIG_GRIP_INDEX ) ) {

		wanted = stock::writer ( ).add ( views_wiring_line ( made, "rig_grip_remove" ) ).add ( " grip=" ).add ( actions_quoted ( one.name ) ).take ( );
		sheet.grip = -1;

	}

	gui::end ( ui );

}