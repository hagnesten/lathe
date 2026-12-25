#include "workshop/views/stepping/stepping.h"
#include "workshop/views/doll/doll.h"
#include "workshop/views/space/space.h"
#include "play/enclosing/enclosing.h"
#include "gui/layout/layout.h"
#include "gui/style/style.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/viewport/viewport.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool workshop::views_stepping_open ( const shell& made, const world::world& in, stepping_edit& out, stock::text& why ) {

	out.id = made.selected;

	return out.id && stepping_look_up ( in, world::scenes_find ( in, out.id ), out ) && physics::tailoring_read ( out.what.want.steps.get ( ), out.steps, why ) && stepping_make ( out, why );

}

void workshop::views_stepping ( shell& made ) {

	gui::context& ui = made.ui;
	stepping_sheet& sheet = made.stepping;
	const world::world* in = shell_world ( made );
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	bool narrow = last && last->width < STEPPING_NARROW;
	bool tight = last && last->width < STEPPING_TIGHT;
	int32_t box = gui::panel ( ui, "steps", gui::tone::PANEL, made.look.space_small, made.look.space );
	stepping_edit edit;
	stock::text wanted;
	stock::text why;

	gui::grow ( ui, box, 1.0f );

	if ( !in || made.play.playing || !views_stepping_open ( made, *in, edit, why ) ) {

		views_stepping_empty ( made, in, edit, why, wanted );
		gui::end ( ui );

		if ( !wanted.empty ( ) )
			shell_act ( made, wanted.get ( ) );

		return;

	}

	if ( sheet.step >= edit.steps.count ( ) )
		sheet.step = -1;

	views_stepping_bar ( made, edit, tight, wanted );

	int32_t columns = gui::row ( ui, "steps columns", made.look.space );

	gui::grow ( ui, columns, 1.0f );

	stepping_page page = sheet.page;

	if ( !tight || page == stepping_page::STEPS )
		views_stepping_list ( made, edit, tight ? 0.0f : narrow ? STEPPING_LIST_NARROW : STEPPING_LIST, wanted );

	if ( !tight || page == stepping_page::PART )
		views_stepping_fields ( made, edit, narrow, tight, wanted );

	if ( !tight || page == stepping_page::MAP )
		views_stepping_map ( made, edit );

	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_stepping_empty ( shell& made, const world::world* in, const stepping_edit& edit, const stock::text& why, stock::text& wanted ) {

	gui::context& ui = made.ui;
	world::entity one = in && made.selected ? world::scenes_find ( *in, made.selected ) : world::entity ( );
	const char* note = made.play.playing ? "Stop the game to change the steps" : "Select a cloth or a soft body to hold, firm, weigh or cut parts of it";

	if ( why.empty ( ) )
		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( note ), STEPPING_NOTE ).get ( ), gui::tone::TEXT_DIM );
	else
		gui::label ( ui, gui::floating_wrap ( ui, why, STEPPING_NOTE ).get ( ), gui::tone::WARNING );

	if ( made.play.playing || !one.valid ( ) )
		return;

	bool solid = world::world_has ( *in, one, in->types.model_3d ) || world::world_has ( *in, one, in->types.mesh_3d );

	if ( why.empty ( ) && !solid )
		return;

	gui::row ( ui, "steps make", made.look.space_small );

	if ( !why.empty ( ) ) {

		if ( gui::button ( ui, "Remove all steps" ) )
			wanted = stock::writer ( ).add ( "soft_steps_clear id=@" ).natural ( edit.id ).take ( );

	} else {

		if ( gui::button ( ui, "Make cloth" ) )
			wanted = stock::writer ( ).add ( "cloth_add id=@" ).natural ( made.selected ).take ( );

		if ( gui::button ( ui, "Make soft body" ) )
			wanted = stock::writer ( ).add ( "soft_add id=@" ).natural ( made.selected ).take ( );

	}

	gui::end ( ui );

}

void workshop::views_stepping_bar ( shell& made, const stepping_edit& edit, bool tight, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stepping_sheet& sheet = made.stepping;
	const physics::soft_form& form = *edit.made.form.get ( );
	int32_t bar = gui::row ( ui, "steps bar", made.look.space );
	int32_t held = 0;

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( tight ) {

		const char* names [ 3 ] = { "Steps", "Part", "Map" };

		for ( int32_t i = 0; i < 3; i++ )
			if ( gui::selectable ( ui, names [ i ], sheet.page == static_cast < stepping_page > ( i ) ) )
				sheet.page = static_cast < stepping_page > ( i );

	}

	for ( int32_t i = 0; i < form.rest.count ( ); i++ )
		held += play::draping_held ( edit.what, edit.made, i ) ? 1 : 0;

	stock::text sums = stock::writer ( ).number ( form.rest.count ( ) ).add ( " points, " ).number ( held ).add ( " held, " ).fixed ( static_cast < double > ( stepping_mass ( edit ) ), 2 ).add ( " kg" ).take ( );

	int32_t total = gui::label ( ui, sums.get ( ), gui::tone::TEXT_DIM );

	gui::keep_start ( ui, total );
	gui::grow ( ui, total, 1.0f );
	gui::tip ( ui, total, sums.get ( ) );

	if ( !edit.steps.empty ( ) ) {

		int32_t away = ui.nodes.count ( );

		if ( gui::button ( ui, "Remove all" ) )
			wanted = stock::writer ( ).add ( "soft_steps_clear id=@" ).natural ( edit.id ).take ( );

		if ( tight ) {

			gui::with_icon ( ui, away, gui::glyph::REMOVE );
			gui::icon_only ( ui, away );

		}

		gui::tip ( ui, away, "Remove all steps" );

	}

	gui::end ( ui );

}

const char* workshop::views_stepping_name ( physics::tailor_way way ) {

	const char* names [ TAILORING_WAYS ] = { "Hold", "Free", "Firm", "Bend", "Weigh", "Strong", "Cut", "Finer" };

	return names [ static_cast < int32_t > ( way ) ];

}

stock::text workshop::views_stepping_title ( const physics::tailor_step& step ) {

	stock::writer out;

	out.add ( views_stepping_name ( step.way ) );

	bool counts = physics::tailoring_scales ( step.way ) || step.way == physics::tailor_way::FINER;
	int32_t whole = stock::floor_to_int32 ( step.amount );

	if ( counts && static_cast < float > ( whole ) == step.amount )
		out.letter ( ' ' ).number ( whole ).add ( whole == 1 ? " time" : " times" );
	else if ( counts )
		out.letter ( ' ' ).real ( step.amount ).add ( " times" );

	return out.add ( step.rim ? ", rim" : "" ).take ( );

}

gui::glyph workshop::views_stepping_glyph ( physics::tailor_way way ) {

	const gui::glyph glyphs [ TAILORING_WAYS ] = { gui::glyph::PIN, gui::glyph::LINK, gui::glyph::SIZE, gui::glyph::CURVE, gui::glyph::MAGNET, gui::glyph::LOCK, gui::glyph::ERASER, gui::glyph::SCATTER };

	return glyphs [ static_cast < int32_t > ( way ) ];

}

void workshop::views_stepping_list ( shell& made, const stepping_edit& edit, float wide, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stepping_sheet& sheet = made.stepping;
	int32_t list = gui::scroller ( ui, "steps list", 0.0f, made.look.space_small );

	gui::grow ( ui, list, wide > 0.0f ? 0.0f : 1.0f );
	gui::size ( ui, list, wide, 0.0f );

	auto tool = [ & ] ( const char* name, gui::glyph mark, int32_t index ) {

		int32_t at = ui.nodes.count ( );
		bool pressed = gui::button ( ui, name, index );

		gui::with_icon ( ui, at, mark );
		gui::icon_only ( ui, at );
		gui::tip ( ui, at, name );
		ui.nodes [ at ].flat = true;
		ui.nodes [ at ].want_width = made.look.control_height;
		ui.nodes [ at ].want_height = made.look.control_height;

		return pressed;

	};

	for ( int32_t s = -1; s < edit.steps.count ( ); s++ ) {

		int32_t row = gui::row ( ui, "steps row", made.look.space_small, 0.0f, s + 1 );
		bool over = ui.nodes [ row ].hovered;

		if ( gui::nodes_press ( ui, row ) ) {

			sheet.step = s;
			sheet.trying = false;
			sheet.page = stepping_page::PART;

		}

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].inset = made.look.space_small;
		ui.nodes [ row ].radius = made.look.radius;
		ui.nodes [ row ].fill = sheet.step == s ? gui::tone::ACCENT_SOFT : over ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;
		gui::icon ( ui, "steps way", s < 0 ? gui::glyph::ADD : views_stepping_glyph ( edit.steps [ s ].way ), STEPPING_ICON, gui::tone::TEXT_DIM );

		int32_t name = gui::label ( ui, s < 0 ? "New step" : views_stepping_title ( edit.steps [ s ] ).get ( ), s < 0 ? gui::tone::TEXT_DIM : gui::tone::TEXT );

		gui::grow ( ui, name, 1.0f );
		gui::keep_start ( ui, name );

		if ( s >= 0 && s + 1 < edit.steps.count ( ) && tool ( "Move later", gui::glyph::DOWN, s ) ) {

			wanted = stock::writer ( ).add ( "soft_step_move id=@" ).natural ( edit.id ).add ( " index=" ).number ( s ).add ( " place=" ).number ( s + 1 ).take ( );
			sheet.step = s + 1;

		}

		if ( s >= 0 && tool ( "Remove step", gui::glyph::CLOSE, s ) )
			wanted = stock::writer ( ).add ( "soft_step_remove id=@" ).natural ( edit.id ).add ( " index=" ).number ( s ).take ( );

		gui::end ( ui );

	}

	gui::end ( ui );

}

bool workshop::views_stepping_offers ( const stepping_edit& edit, physics::tailor_way way ) {

	stock::list < physics::tailor_step > one;
	stock::text why;

	one.push ( { .way = way } );

	return physics::tailoring_suits ( one, edit.cloth, edit.what.model [ 0 ] != 0, why );

}

void workshop::views_stepping_way ( shell& made, const stepping_edit& edit, physics::tailor_step& step ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > names;
	stock::list < physics::tailor_way > ways;
	int32_t picked = 0;

	for ( int32_t i = 0; i < TAILORING_WAYS; i++ ) {

		physics::tailor_way way = static_cast < physics::tailor_way > ( i );

		if ( !views_stepping_offers ( edit, way ) )
			continue;

		if ( way == step.way )
			picked = ways.count ( );

		ways.push ( way );
		names.push ( stock::text ( views_stepping_name ( way ) ) );

	}

	step.way = ways [ picked ];

	int32_t row = gui::row ( ui, "step way row", made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Do", gui::tone::TEXT_DIM ), DOLL_LABEL, 0.0f );

	int32_t box = ui.nodes.count ( );

	if ( gui::choice ( ui, "step way", names [ picked ].get ( ), names, picked ) )
		step.way = ways [ picked ];

	ui.nodes [ box ].want_width = 0.0f;
	gui::grow ( ui, box, 1.0f );
	gui::end ( ui );

}

bool workshop::views_stepping_numbers ( shell& made, const stepping_edit& edit, physics::tailor_step& step, bool narrow, bool& trying ) {

	gui::context& ui = made.ui;
	bool finer = step.way == physics::tailor_way::FINER;
	bool done = false;
	const doll_field fields [ 5 ] = {
		{ .label = "Times", .name = "step amount", .step = finer ? 0.05 : 0.02, .decimals = finer ? 0 : 2, .value = &step.amount },
		{ .label = "From", .name = "step from", .numbers = 3, .step = 0.005, .decimals = 2, .value = &step.from.x },
		{ .label = "To", .name = "step to", .numbers = 3, .step = 0.005, .decimals = 2, .value = &step.to.x },
		{ .label = "Facing", .name = "step facing", .numbers = 3, .step = 0.01, .decimals = 2, .value = &step.facing.x },
		{ .label = "Fade", .name = "step fade", .step = 0.005, .decimals = 2, .value = &step.fade }
	};

	for ( int32_t f = 0; f < 5; f++ )
		if ( f == 0 ? finer || physics::tailoring_scales ( step.way ) : !finer )
			done = views_doll_numbers ( made, fields [ f ], f, narrow, trying ) || done;

	step.amount = finer ? stock::round ( stock::clamp ( step.amount, 1.0f, static_cast < float > ( TAILORING_FINER_MOST ) ) ) : stock::clamp ( step.amount, 1.0f / TAILORING_MOST, TAILORING_MOST );
	step.fade = stock::clamp ( step.fade, 0.0f, 1.0f );
	step.to = stock::max ( step.to, step.from );

	if ( !edit.cloth || finer )
		return done;

	int32_t row = gui::row ( ui, "step rim row", made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Rim only", gui::tone::TEXT_DIM ), DOLL_LABEL, 0.0f );

	int32_t box = ui.nodes.count ( );

	if ( gui::check ( ui, "step rim", step.rim ) ) {

		step.rim = !step.rim;
		done = true;

	}

	gui::tip ( ui, box, "Only the open edges of the cloth within the part" );
	gui::end ( ui );

	return done;

}

stock::text workshop::views_stepping_line ( const physics::tailor_step& step ) {

	stock::writer out;

	auto vector = [ & ] ( const char* name, stock::vector3 value ) {

		out.letter ( ' ' ).add ( name ).add ( "=\"" ).real ( value.x ).letter ( ' ' ).real ( value.y ).letter ( ' ' ).real ( value.z ).letter ( '"' );

	};

	if ( physics::tailoring_scales ( step.way ) || step.way == physics::tailor_way::FINER )
		out.add ( " amount=" ).real ( step.amount );

	if ( step.way == physics::tailor_way::FINER )
		return out.take ( );

	vector ( "from", step.from );
	vector ( "to", step.to );
	vector ( "facing", step.facing );

	return out.add ( " fade=" ).real ( step.fade ).add ( step.rim ? " rim=true" : " rim=false" ).take ( );

}

void workshop::views_stepping_fields ( shell& made, const stepping_edit& edit, bool narrow, bool tight, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stepping_sheet& sheet = made.stepping;
	bool fresh = sheet.step < 0;
	bool trying = false;
	physics::tailor_step step = views_stepping_shown ( made, edit );
	int32_t side = gui::scroller ( ui, "steps fields", made.look.space_small, made.look.space_small );

	gui::grow ( ui, side, tight ? 1.0f : 0.0f );
	gui::size ( ui, side, tight ? 0.0f : narrow ? STEPPING_FIELDS_NARROW : STEPPING_FIELDS, 0.0f );

	if ( fresh )
		views_stepping_way ( made, edit, step );

	bool done = views_stepping_numbers ( made, edit, step, narrow, trying );
	int32_t reached = step.way == physics::tailor_way::FINER ? edit.made.form.get ( )->rest.count ( ) : stepping_reached ( edit, step );
	stock::writer note;

	note.number ( reached ).add ( " of " ).number ( edit.made.form.get ( )->rest.count ( ) ).add ( " points" );
	gui::label ( ui, note.get ( ), reached ? gui::tone::TEXT_DIM : gui::tone::WARNING );

	if ( fresh ) {

		sheet.draft = step;
		gui::row ( ui, "step go", made.look.space_small );

		if ( gui::button ( ui, "Add step" ) && reached )
			wanted = stock::writer ( ).add ( "soft_step_add id=@" ).natural ( edit.id ).add ( " way=" ).add ( physics::tailoring_ways [ static_cast < int32_t > ( step.way ) ] ).add ( views_stepping_line ( step ) ).take ( );

		gui::end ( ui );

	} else {

		sheet.trying = trying;
		sheet.tried = step;

		if ( done )
			wanted = stock::writer ( ).add ( "soft_step_change id=@" ).natural ( edit.id ).add ( " index=" ).number ( sheet.step ).add ( views_stepping_line ( step ) ).take ( );

	}

	gui::end ( ui );

}

const physics::tailor_step& workshop::views_stepping_shown ( const shell& made, const stepping_edit& edit ) {

	const stepping_sheet& sheet = made.stepping;

	if ( sheet.step < 0 || sheet.step >= edit.steps.count ( ) )
		return sheet.draft;

	return sheet.trying ? sheet.tried : edit.steps [ sheet.step ];

}

void workshop::views_stepping_map ( shell& made, const stepping_edit& edit ) {

	gui::context& ui = made.ui;
	stepping_map& map = made.stepping.map;
	const physics::soft_form& form = *edit.made.form.get ( );
	const physics::tailor_step& step = views_stepping_shown ( made, edit );
	physics::tailor_base base;

	physics::tailoring_measure ( form, base );

	stock::vector3 size = base.box.most - base.box.least;
	int32_t axis = size.z <= size.x && size.z <= size.y ? 2 : size.x <= size.y ? 0 : 1;
	const char* names [ 3 ] = { "From the side", "From above", "From the front" };
	int32_t stride = form.rest.count ( ) / STEPPING_KEPT + 1;

	map.dots.clear ( );
	map.wide = axis == 0 ? size.z : size.x;
	map.tall = axis == 1 ? size.z : size.y;

	for ( int32_t i = 0; i < form.rest.count ( ); i += stride ) {

		stock::vector3 inside = form.rest [ i ] - base.box.least;
		stepping_dot& dot = map.dots.emplace ( );

		dot.x = axis == 0 ? size.z - inside.z : inside.x;
		dot.y = axis == 1 ? inside.z : size.y - inside.y;
		dot.share = physics::tailoring_reach ( step, base, form, i );
		dot.held = play::draping_held ( edit.what, edit.made, i );

	}

	stock::bytes_copy ( map.back, gui::style_color ( made.look, gui::tone::BACKGROUND ), 16 );
	stock::bytes_copy ( map.edge, gui::style_color ( made.look, gui::tone::BORDER ), 16 );
	stock::bytes_copy ( map.plain, gui::style_color ( made.look, gui::tone::TEXT_DIM ), 16 );
	stock::bytes_copy ( map.lit, gui::style_color ( made.look, gui::tone::ACCENT ), 16 );
	stock::bytes_copy ( map.held, gui::style_color ( made.look, gui::tone::WARNING ), 16 );

	gui::grow ( ui, gui::column ( ui, "steps map side", made.look.space_small, 0.0f ), 1.0f );

	int32_t heads = gui::row ( ui, "steps map heads", made.look.space );

	gui::align ( ui, heads, gui::node_align::CENTER );
	gui::keep_start ( ui, gui::label ( ui, names [ axis ], gui::tone::TEXT_DIM ) );
	gui::space ( ui, "steps map space", 1.0f );
	gui::label ( ui, "Reached", gui::tone::ACCENT );
	gui::label ( ui, "Held", gui::tone::WARNING );
	gui::end ( ui );

	int32_t view = gui::viewport ( ui, "steps map", views_stepping_paint, &map );

	gui::grow ( ui, view, 1.0f );
	gui::end ( ui );

}

void workshop::views_stepping_paint ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const stepping_map& map = *static_cast < const stepping_map* > ( given );
	float wide = stock::max ( width - STEPPING_MARGIN * 2.0f, 1.0f );
	float tall = stock::max ( height - STEPPING_MARGIN * 2.0f, 1.0f );
	float scale = stock::min ( wide / stock::max ( map.wide, FRAMES_TINY ), tall / stock::max ( map.tall, FRAMES_TINY ) );
	float left = x + ( width - map.wide * scale ) * 0.5f;
	float top = y + ( height - map.tall * scale ) * 0.5f;

	graphics::canvas_rounded ( paint, x, y, width, height, 4.0f, map.back );

	for ( const stepping_dot& dot : map.dots ) {

		float across = left + dot.x * scale;
		float down = top + dot.y * scale;
		float color [ 4 ] = { };

		if ( dot.held )
			graphics::canvas_circle ( paint, across, down, STEPPING_LIT + 2.0f, map.held );

		for ( int32_t c = 0; c < 4; c++ )
			color [ c ] = stock::lerp ( map.plain [ c ], map.lit [ c ], dot.share );

		graphics::canvas_circle ( paint, across, down, dot.share > 0.0f ? STEPPING_LIT : STEPPING_DOT, color );

	}

	graphics::canvas_frame ( paint, x, y, width, height, 4.0f, 1.0f, map.edge );

}

bool workshop::views_stepping_scene ( const shell& made, const world::world& in, stepping_edit& out ) {

	stock::text why;

	return !made.play.playing && dock_is_shown ( made.layout, static_cast < int32_t > ( dock_view::STEPS ) ) && views_stepping_open ( made, in, out, why );

}

void workshop::views_stepping_draw ( const shell& made, const world::world& in, const stepping_edit& edit, const double* eye, stock::list < graphics::mesh_line >& out ) {

	const float frame [ 4 ] = { 0.98f, 0.72f, 0.26f, 1.0f };
	const float whole [ 4 ] = { 0.36f, 0.74f, 0.98f, 1.0f };
	const float faint [ 4 ] = { 0.36f, 0.74f, 0.98f, 0.4f };
	const physics::soft_form& form = *edit.made.form.get ( );
	const physics::tailor_step& step = views_stepping_shown ( made, edit );
	world::entity one = world::scenes_find ( in, edit.id );
	world::entity within = play::enclosing_of ( in, one );
	physics::far_pose place = play::draping_place ( in, within, one );
	physics::tailor_base base;
	stock::list < stock::vector3d > lines [ 3 ];

	physics::tailoring_measure ( form, base );

	stock::vector3 size = base.box.most - base.box.least;
	float mark = stock::max ( size.x, stock::max ( size.y, size.z ) ) * STEPPING_MARK;
	int32_t stride = form.rest.count ( ) / STEPPING_KEPT + 1;

	auto segment = [ & ] ( stock::vector3 from, stock::vector3 to, stock::list < stock::vector3d >& into ) {

		into.push ( physics::frames_whole ( physics::pose_point ( place.at, from ), place.block ) );
		into.push ( physics::frames_whole ( physics::pose_point ( place.at, to ), place.block ) );

	};

	auto corner = [ & ] ( int32_t which ) {

		return base.box.least + stock::vector3 { ( which & 1 ? step.to.x : step.from.x ) * size.x, ( which & 2 ? step.to.y : step.from.y ) * size.y, ( which & 4 ? step.to.z : step.from.z ) * size.z };

	};

	for ( int32_t i = 0; i < 8 && step.way != physics::tailor_way::FINER; i++ )
		for ( int32_t axis = 1; axis < 8; axis *= 2 )
			if ( !( i & axis ) )
				segment ( corner ( i ), corner ( i | axis ), lines [ 0 ] );

	for ( int32_t i = 0; i < form.rest.count ( ) && step.way != physics::tailor_way::FINER; i += stride ) {

		float share = physics::tailoring_reach ( step, base, form, i );
		stock::vector3 at = form.rest [ i ];

		if ( !( share > 0.0f ) )
			continue;

		segment ( at - stock::vector3 { mark, 0.0f, 0.0f }, at + stock::vector3 { mark, 0.0f, 0.0f }, lines [ share >= TAILORING_HALF ? 1 : 2 ] );
		segment ( at - stock::vector3 { 0.0f, mark, 0.0f }, at + stock::vector3 { 0.0f, mark, 0.0f }, lines [ share >= TAILORING_HALF ? 1 : 2 ] );

	}

	const float* colors [ 3 ] = { frame, whole, faint };

	for ( int32_t i = 0; i < 3; i++ ) {

		play::enclosing_lines ( in, within, 0, lines [ i ] );
		views_space_outline ( out, eye, lines [ i ], colors [ i ] );

	}

}