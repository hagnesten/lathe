#include "workshop/views/chopping/chopping.h"
#include "workshop/views/doll/doll.h"
#include "workshop/views/physics/physics.h"
#include "workshop/views/space/space.h"
#include "physics/breaking/recipes/recipes.h"
#include "play/break_looks/break_looks.h"
#include "gui/layout/layout.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/progress/progress.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/slider/slider.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool workshop::views_chopping_open ( const shell& made, const world::world& in, chopping_edit& out ) {

	stock::text why;

	out.id = made.selected;

	return out.id && chopping_look_up ( in, world::scenes_find ( in, out.id ), out.what ) && !out.what.broken && physics::recipes_read ( out.what.cuts.get ( ), out.steps, why ) && play::breaking_cut ( out.what );

}

void workshop::views_chopping ( shell& made ) {

	gui::context& ui = made.ui;
	chopping_sheet& sheet = made.chopping;
	const world::world* in = shell_world ( made );
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	bool narrow = last && last->width < CHOPPING_NARROW;
	bool tight = last && last->width < CHOPPING_TIGHT;
	int32_t box = gui::panel ( ui, "cuts", gui::tone::PANEL, made.look.space_small, made.look.space );
	chopping_edit edit;
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !in || made.play.playing || !views_chopping_open ( made, *in, edit ) ) {

		world::entity one = in && made.selected ? world::scenes_find ( *in, made.selected ) : world::entity ( );
		const char* why = made.play.playing ? "Stop the game to cut" : "Select a breakable thing to cut it into pieces";

		if ( edit.what.cut.problem.empty ( ) )
			gui::label ( ui, gui::floating_wrap ( ui, stock::text ( why ), CHOPPING_NOTE ).get ( ), gui::tone::TEXT_DIM );
		else
			gui::label ( ui, gui::floating_wrap ( ui, edit.what.cut.problem, CHOPPING_NOTE ).get ( ), gui::tone::WARNING );

		play::break_thing what;

		if ( one.valid ( ) && !made.play.playing && !world::world_has ( *in, one, in->types.breakable_3d ) && play::breaking_state ( *in, one, what.state ) ) {

			gui::row ( ui, "cuts make", made.look.space_small );

			if ( gui::button ( ui, "Make breakable" ) )
				wanted = stock::writer ( ).add ( "breakable_add id=@" ).natural ( made.selected ).take ( );

			gui::end ( ui );

		}

		gui::end ( ui );

		if ( !wanted.empty ( ) )
			shell_act ( made, wanted.get ( ) );

		return;

	}

	if ( chopping_find ( edit.what, sheet.piece ) < 0 )
		sheet.piece = -1;

	if ( chopping_find ( edit.what, sheet.other ) < 0 || sheet.other == sheet.piece )
		sheet.other = -1;

	if ( sheet.step >= edit.steps.count ( ) )
		sheet.step = -1;

	views_chopping_bar ( made, edit, narrow, tight, wanted );

	int32_t columns = gui::row ( ui, "cuts columns", made.look.space );

	gui::grow ( ui, columns, 1.0f );

	if ( !tight || !sheet.listing ) {

		views_chopping_cuts ( made, edit, narrow, wanted );
		views_chopping_fields ( made, edit, narrow, tight, wanted );

	}

	if ( !tight || sheet.listing )
		views_chopping_pieces ( made, edit );

	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_chopping_sides ( shell& made, const stock::text& count ) {

	gui::context& ui = made.ui;
	chopping_sheet& sheet = made.chopping;
	int32_t cuts = ui.nodes.count ( );

	if ( gui::selectable ( ui, "Cuts", !sheet.listing ) )
		sheet.listing = false;

	int32_t pieces = ui.nodes.count ( );

	if ( gui::selectable ( ui, count.get ( ), sheet.listing ) )
		sheet.listing = true;

	gui::tip ( ui, cuts, "Show the cuts and their numbers" );
	gui::tip ( ui, pieces, "Show the list of pieces" );

}

void workshop::views_chopping_bar ( shell& made, const chopping_edit& edit, bool narrow, bool tight, stock::text& wanted ) {

	gui::context& ui = made.ui;
	chopping_sheet& sheet = made.chopping;
	int32_t pieces = chopping_count ( edit.what );
	int32_t bar = gui::row ( ui, "cuts bar", made.look.space );
	double apart = 0.0;

	gui::align ( ui, bar, gui::node_align::CENTER );

	stock::text count = stock::writer ( ).number ( pieces ).add ( pieces == 1 ? " piece" : " pieces" ).add ( edit.steps.empty ( ) && !tight ? " by seed" : "" ).take ( );

	if ( tight )
		views_chopping_sides ( made, count );
	else
		gui::keep_start ( ui, gui::label ( ui, count.get ( ), gui::tone::TEXT_DIM ) );

	gui::space ( ui, "cuts space", 1.0f );

	if ( !tight )
		gui::label ( ui, "Apart", gui::tone::TEXT_DIM );

	int32_t slider = ui.nodes.count ( );

	if ( gui::slider ( ui, "cuts apart", static_cast < double > ( sheet.apart ), 0.0, 1.0, apart ) )
		sheet.apart = static_cast < float > ( apart );

	if ( narrow )
		gui::size ( ui, slider, CHOPPING_APART_NARROW, 0.0f );

	gui::tip ( ui, slider, "Draw the pieces apart in the scene" );

	int32_t knife = ui.nodes.count ( );

	if ( gui::selectable ( ui, "Knife", sheet.knife ) )
		sheet.knife = !sheet.knife;

	ui.nodes [ knife ].padding = made.look.space;
	ui.nodes [ knife ].want_height = made.look.control_height;
	gui::tip ( ui, knife, "Drag a line over the thing in the scene to cut through it, or through the picked piece" );

	if ( tight ) {

		gui::with_icon ( ui, knife, gui::glyph::CURVE );
		gui::icon_only ( ui, knife );

	}

	if ( !edit.steps.empty ( ) ) {

		int32_t away = ui.nodes.count ( );

		if ( gui::button ( ui, "Remove all" ) )
			wanted = stock::writer ( ).add ( "cuts_clear id=@" ).natural ( edit.id ).take ( );

		if ( tight ) {

			gui::with_icon ( ui, away, gui::glyph::REMOVE );
			gui::icon_only ( ui, away );
			gui::tip ( ui, away, "Remove all cuts" );

		}

	}

	gui::end ( ui );

}

stock::text workshop::views_chopping_title ( const physics::cut_step& step ) {

	const char* titles [ RECIPES_WAYS ] = { "Shards", "Slabs", "Bricks", "Wedges", "Knife", "Join" };
	stock::writer out;

	out.add ( titles [ static_cast < int32_t > ( step.way ) ] );

	if ( step.way == physics::cut_way::SHARDS || step.way == physics::cut_way::SLABS || step.way == physics::cut_way::WEDGES )
		out.letter ( ' ' ).number ( step.count );

	if ( step.way == physics::cut_way::JOIN )
		return out.letter ( ' ' ).number ( step.piece ).add ( " and " ).number ( step.with ).take ( );

	if ( step.piece >= 0 )
		out.add ( ", piece " ).number ( step.piece );

	return out.take ( );

}

gui::glyph workshop::views_chopping_glyph ( physics::cut_way way ) {

	const gui::glyph glyphs [ RECIPES_WAYS ] = { gui::glyph::SCATTER, gui::glyph::LAYERS, gui::glyph::BOX, gui::glyph::CONE, gui::glyph::CURVE, gui::glyph::LINK };

	return glyphs [ static_cast < int32_t > ( way ) ];

}

void workshop::views_chopping_cuts ( shell& made, const chopping_edit& edit, bool narrow, stock::text& wanted ) {

	gui::context& ui = made.ui;
	chopping_sheet& sheet = made.chopping;
	int32_t list = gui::scroller ( ui, "cuts list", 0.0f, made.look.space_small );

	gui::grow ( ui, list, 0.0f );
	gui::size ( ui, list, narrow ? CHOPPING_CUTS_NARROW : CHOPPING_CUTS, 0.0f );

	for ( int32_t s = -1; s < edit.steps.count ( ); s++ ) {

		int32_t row = gui::row ( ui, "cuts row", made.look.space_small, 0.0f, s + 1 );
		bool over = ui.nodes [ row ].hovered;

		if ( gui::nodes_press ( ui, row ) ) {

			sheet.step = s;
			sheet.trying = false;

		}

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].inset = made.look.space_small;
		ui.nodes [ row ].radius = made.look.radius;
		ui.nodes [ row ].fill = sheet.step == s ? gui::tone::ACCENT_SOFT : over ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;

		gui::icon ( ui, "cuts way", s < 0 ? gui::glyph::ADD : views_chopping_glyph ( edit.steps [ s ].way ), CHOPPING_ICON, gui::tone::TEXT_DIM );

		int32_t name = gui::label ( ui, s < 0 ? "New cut" : views_chopping_title ( edit.steps [ s ] ).get ( ), s < 0 ? gui::tone::TEXT_DIM : gui::tone::TEXT );

		gui::grow ( ui, name, 1.0f );
		gui::keep_start ( ui, name );

		if ( s >= 0 ) {

			int32_t away = ui.nodes.count ( );

			if ( gui::button ( ui, "Remove cut", s ) )
				wanted = stock::writer ( ).add ( "cut_remove id=@" ).natural ( edit.id ).add ( " index=" ).number ( s ).take ( );

			gui::with_icon ( ui, away, gui::glyph::CLOSE );
			gui::icon_only ( ui, away );
			ui.nodes [ away ].flat = true;
			ui.nodes [ away ].want_width = made.look.control_height;
			ui.nodes [ away ].want_height = made.look.control_height;

		}

		gui::end ( ui );

	}

	gui::end ( ui );

}

stock::text workshop::views_chopping_line ( const physics::cut_step& step ) {

	bool counted = step.way == physics::cut_way::SHARDS || step.way == physics::cut_way::SLABS || step.way == physics::cut_way::WEDGES;
	stock::writer out;

	auto vector = [ & ] ( const char* name, stock::vector3 value ) {

		out.letter ( ' ' ).add ( name ).add ( "=\"" ).real ( value.x ).letter ( ' ' ).real ( value.y ).letter ( ' ' ).real ( value.z ).letter ( '"' );

	};

	if ( step.piece >= 0 )
		out.add ( " piece=" ).number ( step.piece );

	if ( step.way == physics::cut_way::JOIN )
		return out.add ( " with=" ).number ( step.with ).take ( );

	if ( counted )
		out.add ( " count=" ).number ( step.count ).add ( " seed=" ).natural ( step.seed );

	if ( step.way != physics::cut_way::SHARDS )
		vector ( "along", step.along );

	if ( step.way == physics::cut_way::SLABS || step.way == physics::cut_way::WEDGES )
		out.add ( " uneven=" ).real ( step.uneven );

	if ( step.way == physics::cut_way::KNIFE || step.way == physics::cut_way::WEDGES )
		vector ( "at", step.at );

	if ( step.way == physics::cut_way::BRICKS ) {

		vector ( "size", step.size );
		out.add ( " shift=" ).real ( step.shift );

	}

	return out.take ( );

}

bool workshop::views_chopping_numbers ( shell& made, physics::cut_step& step, bool narrow, bool& trying ) {

	float count = static_cast < float > ( step.count );
	float seed = static_cast < float > ( step.seed );
	uint32_t way = 1u << static_cast < uint32_t > ( step.way );
	const uint32_t shards = 1u << static_cast < uint32_t > ( physics::cut_way::SHARDS );
	const uint32_t slabs = 1u << static_cast < uint32_t > ( physics::cut_way::SLABS );
	const uint32_t bricks = 1u << static_cast < uint32_t > ( physics::cut_way::BRICKS );
	const uint32_t wedges = 1u << static_cast < uint32_t > ( physics::cut_way::WEDGES );
	const uint32_t knife = 1u << static_cast < uint32_t > ( physics::cut_way::KNIFE );
	const doll_field fields [ 7 ] = {
		{ .label = "Count", .name = "cut count", .step = 0.2, .decimals = 0, .value = &count },
		{ .label = "Size", .name = "cut size", .numbers = 3, .step = 0.01, .decimals = 2, .value = &step.size.x },
		{ .label = "Shift", .name = "cut shift", .step = 0.01, .decimals = 2, .value = &step.shift },
		{ .label = "Along", .name = "cut along", .numbers = 3, .step = 0.01, .decimals = 2, .value = &step.along.x },
		{ .label = "At", .name = "cut at", .numbers = 3, .step = 0.01, .decimals = 2, .value = &step.at.x },
		{ .label = "Uneven", .name = "cut uneven", .step = 0.01, .decimals = 2, .value = &step.uneven },
		{ .label = "Seed", .name = "cut seed", .step = 0.2, .decimals = 0, .value = &seed }
	};
	const uint32_t shown [ 7 ] = { shards | slabs | wedges, bricks, bricks, slabs | bricks | wedges | knife, wedges | knife, slabs | wedges, shards | slabs | wedges };
	bool done = false;

	for ( int32_t f = 0; f < 7; f++ )
		if ( shown [ f ] & way )
			done = views_doll_numbers ( made, fields [ f ], f, narrow, trying ) || done;

	step.count = static_cast < int32_t > ( stock::round ( stock::clamp ( count, 2.0f, static_cast < float > ( SHARDS_MOST ) ) ) );
	step.seed = static_cast < uint32_t > ( stock::round ( stock::clamp ( seed, 0.0f, 1.0e6f ) ) );
	step.uneven = stock::clamp ( step.uneven, 0.0f, 1.0f );
	step.shift = stock::clamp ( step.shift, 0.0f, 1.0f );
	step.size = { stock::max ( step.size.x, 0.01f ), stock::max ( step.size.y, 0.01f ), stock::max ( step.size.z, 0.01f ) };

	return done;

}

void workshop::views_chopping_fields ( shell& made, const chopping_edit& edit, bool narrow, bool tight, stock::text& wanted ) {

	gui::context& ui = made.ui;
	chopping_sheet& sheet = made.chopping;
	bool fresh = sheet.step < 0;
	bool trying = false;
	physics::cut_step step = fresh ? sheet.draft : sheet.trying ? sheet.tried : edit.steps [ sheet.step ];
	int32_t side = gui::scroller ( ui, "cuts fields", made.look.space_small, made.look.space_small );

	gui::grow ( ui, side, tight ? 1.0f : 0.0f );
	gui::size ( ui, side, tight ? 0.0f : narrow ? CHOPPING_FIELDS_NARROW : CHOPPING_FIELDS, 0.0f );

	if ( fresh ) {

		const char* titles [ RECIPES_WAYS ] = { "Shards", "Slabs", "Bricks", "Wedges", "Knife", "Join" };
		stock::list < stock::text > ways;
		int32_t picked = static_cast < int32_t > ( step.way );
		int32_t row = gui::row ( ui, "cut way row", made.look.space_small );

		for ( const char* title : titles )
			ways.push ( stock::text ( title ) );

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, gui::label ( ui, "Cut into", gui::tone::TEXT_DIM ), DOLL_LABEL, 0.0f );

		int32_t way = ui.nodes.count ( );

		if ( gui::choice ( ui, "cut way", ways [ picked ].get ( ), ways, picked ) )
			step.way = static_cast < physics::cut_way > ( picked );

		if ( tight ) {

			ui.nodes [ way ].want_width = 0.0f;
			gui::grow ( ui, way, 1.0f );

		}

		gui::end ( ui );

		step.piece = sheet.piece;
		step.with = sheet.other;

	}

	bool joins = step.way == physics::cut_way::JOIN;
	bool done = views_chopping_numbers ( made, step, narrow, trying );
	stock::writer of;

	if ( joins && step.piece < 0 )
		of.add ( "Pick a piece, then another with Shift" );
	else if ( joins && step.with < 0 )
		of.add ( "Pick the other piece with Shift" );
	else if ( joins )
		of.add ( "Pieces " ).number ( step.piece ).add ( " and " ).number ( step.with );
	else if ( step.piece >= 0 )
		of.add ( "Piece " ).number ( step.piece );
	else
		of.add ( "Every piece" );

	gui::label ( ui, gui::floating_wrap ( ui, of.take ( ), narrow ? CHOPPING_FIELDS_NARROW - made.look.space * 3.0f : CHOPPING_FIELDS ).get ( ), gui::tone::TEXT_DIM );

	if ( fresh ) {

		sheet.draft = step;

		if ( !joins || ( step.piece >= 0 && step.with >= 0 ) ) {

			gui::row ( ui, "cut go", made.look.space_small );

			if ( gui::button ( ui, joins ? "Join" : "Cut" ) )
				wanted = stock::writer ( ).add ( "cut_add id=@" ).natural ( edit.id ).add ( " way=" ).add ( physics::recipes_ways [ static_cast < int32_t > ( step.way ) ] ).add ( views_chopping_line ( step ) ).take ( );

			gui::end ( ui );

		}

	} else {

		sheet.trying = trying;
		sheet.tried = step;

		if ( done )
			wanted = stock::writer ( ).add ( "cut_change id=@" ).natural ( edit.id ).add ( " index=" ).number ( sheet.step ).add ( views_chopping_line ( step ) ).take ( );

	}

	gui::end ( ui );

}

void workshop::views_chopping_pieces ( shell& made, const chopping_edit& edit ) {

	gui::context& ui = made.ui;
	chopping_sheet& sheet = made.chopping;
	const stock::list < physics::shard_piece >& pieces = edit.what.cut.set.get ( )->pieces;
	const char* heads [ 3 ] = { "Volume", "Weight", "Touches" };

	gui::grow ( ui, gui::column ( ui, "cuts table", 0.0f, 0.0f ), 1.0f );
	gui::row ( ui, "cuts top" );

	int32_t top = gui::row ( ui, "cuts heads", made.look.space, made.look.space_small * 2.0f );

	gui::grow ( ui, top, 1.0f );
	gui::align ( ui, top, gui::node_align::CENTER );
	views_physics_cell ( made, "Piece", CHOPPING_PIECE, gui::tone::TEXT_DIM );
	views_physics_cell ( made, "Size", 0.0f, gui::tone::TEXT_DIM );

	for ( const char* head : heads )
		views_physics_cell ( made, head, CHOPPING_CELL, gui::tone::TEXT_DIM );

	gui::end ( ui );

	if ( sheet.barred ) {

		ui.nodes [ gui::column ( ui, "cuts bar room" ) ].want_width = LAYOUT_SCROLL_ROOM;
		gui::end ( ui );

	}

	gui::end ( ui );

	int32_t list = gui::scroller ( ui, "cuts pieces", 0.0f, made.look.space_small );
	const gui::node* held = gui::nodes_before ( ui, ui.nodes [ list ].id );

	float largest = 0.0f;

	sheet.barred = held && held->content > held->height - held->padding * 2.0f;

	for ( const physics::shard_piece& piece : pieces )
		largest = stock::max ( largest, piece.volume );

	for ( int32_t i = 0; i < pieces.count ( ); i++ ) {

		const physics::shard_piece& piece = pieces [ i ];
		int32_t row = gui::row ( ui, "cuts piece", made.look.space, made.look.space_small, i );
		bool chosen = piece.number == sheet.piece || piece.number == sheet.other;

		if ( gui::nodes_press ( ui, row ) )
			chopping_pick ( sheet, piece.number, ui.pointer.shift );

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].radius = made.look.radius;
		ui.nodes [ row ].fill = chosen ? gui::tone::ACCENT_SOFT : ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;

		const gui::node* shown = sheet.revealing && piece.number == sheet.piece ? gui::nodes_before ( ui, ui.nodes [ row ].id ) : nullptr;
		const gui::node* around = shown ? gui::nodes_before ( ui, ui.nodes [ list ].id ) : nullptr;

		if ( around ) {

			ui.nodes [ list ].scroll += stock::max ( shown->y + shown->height - around->y - around->height + made.look.space_small, 0.0f );
			ui.nodes [ list ].scroll += stock::min ( shown->y - around->y - made.look.space_small, 0.0f );
			sheet.revealing = false;

		}

		double liters = static_cast < double > ( piece.volume ) * 1000.0;

		gui::icon ( ui, "cuts piece mark", gui::glyph::BOX, CHOPPING_ICON, gui::tone::TEXT_DIM );
		views_physics_cell ( made, stock::writer ( ).number ( piece.number ).get ( ), CHOPPING_PIECE - CHOPPING_ICON - made.look.space, gui::tone::TEXT );

		int32_t share = gui::progress ( ui, "cuts share", piece.volume / largest );

		ui.nodes [ share ].want_width = 0.0f;
		gui::grow ( ui, share, 1.0f );
		views_physics_cell ( made, stock::writer ( ).fixed ( liters, liters < 10.0 ? 2 : 0 ).add ( " l" ).get ( ), CHOPPING_CELL, gui::tone::TEXT );
		views_physics_cell ( made, stock::writer ( ).fixed ( static_cast < double > ( piece.volume * edit.what.rule.density ), 1 ).add ( " kg" ).get ( ), CHOPPING_CELL, gui::tone::TEXT );
		views_physics_cell ( made, stock::writer ( ).number ( piece.next.count ( ) ).get ( ), CHOPPING_CELL, gui::tone::TEXT );
		gui::end ( ui );

	}

	gui::end ( ui );
	gui::end ( ui );

}

bool workshop::views_chopping_scene ( const shell& made, const world::world& in, chopping_edit& out ) {

	return !made.play.playing && dock_is_shown ( made.layout, static_cast < int32_t > ( dock_view::CUTS ) ) && views_chopping_open ( made, in, out );

}

stock::vector3 workshop::views_chopping_offset ( const shell& made, const play::break_thing& what, const physics::shard_piece& piece ) {

	const physics::bounds& box = what.cut.set.get ( )->box;

	return ( piece.center - ( box.least + box.most ) * 0.5f ) * ( made.chopping.apart * CHOPPING_REACH );

}

void workshop::views_chopping_items ( const shell& made, const world::world& in, const chopping_edit& edit, const stock::vector3d& origin, stock::list < graphics::mesh_item >& out ) {

	const stock::list < physics::shard_piece >& pieces = edit.what.cut.set.get ( )->pieces;
	play::break_thing what = edit.what;

	for ( int32_t i = 0; i < pieces.count ( ); i++ ) {

		play::break_mask held;
		stock::transform shaped;
		graphics::mesh_item item;

		held.add ( i );
		stock::bytes_copy ( what.state.held, &held, sizeof ( held ) );
		shaped.rotation = what.placed.rotation;
		shaped.position = stock::relative ( play::breaking_out ( what, views_chopping_offset ( made, what, pieces [ i ] ) ), origin );

		stock::matrix4 model = stock::transform_matrix ( shaped );

		stock::bytes_copy ( item.model, &model, 64 );
		play::break_looks_thing ( in, what, item, out );

	}

}

void workshop::views_chopping_draw ( const shell& made, const chopping_edit& edit, const double* eye, stock::list < graphics::mesh_line >& out ) {

	const float plain [ 4 ] = { 0.36f, 0.74f, 0.98f, 0.55f };
	const float picked [ 4 ] = { 0.98f, 0.72f, 0.26f, 1.0f };
	const stock::list < physics::shard_piece >& pieces = edit.what.cut.set.get ( )->pieces;
	stock::list < stock::vector3d > outline;
	stock::list < stock::vector3d > chosen;

	for ( const physics::shard_piece& piece : pieces ) {

		stock::vector3 offset = views_chopping_offset ( made, edit.what, piece );
		bool lit = piece.number == made.chopping.piece || piece.number == made.chopping.other;

		for ( const physics::hull& solid : piece.solids )
			play::break_looks_edges ( edit.what, solid, offset, lit ? chosen : outline );

	}

	views_space_outline ( out, eye, outline, plain );
	views_space_outline ( out, eye, chosen, picked );

}

void workshop::views_chopping_blade ( const shell& made, graphics::canvas& paint ) {

	const chopping_sheet& sheet = made.chopping;

	if ( sheet.slicing )
		graphics::canvas_line ( paint, sheet.from_x, sheet.from_y, made.ui.pointer.x, made.ui.pointer.y, 2.0f, gui::style_color ( made.look, gui::tone::ACCENT ) );

}

int32_t workshop::views_chopping_under ( const shell& made, const chopping_edit& edit, const handle_view& view, float px, float py ) {

	const stock::list < physics::shard_piece >& pieces = edit.what.cut.set.get ( )->pieces;
	stock::quaternion back = stock::conjugate ( edit.what.placed.rotation );
	double from [ 3 ] = { };
	stock::vector3 toward;
	float nearest = stock::float_most;
	int32_t found = -1;

	handling_ray ( view, px, py, from, toward );

	stock::vector3 start = stock::rotate ( back, stock::relative ( { from [ 0 ], from [ 1 ], from [ 2 ] }, edit.what.placed.position ) );
	stock::vector3 way = stock::rotate ( back, toward );

	for ( const physics::shard_piece& piece : pieces ) {

		stock::vector3 here = start - views_chopping_offset ( made, edit.what, piece );

		for ( const physics::hull& solid : piece.solids ) {

			float enter = 0.0f;
			float leave = stock::float_most;

			for ( const physics::hull_face& face : solid.faces ) {

				float above = stock::dot ( face.normal, here ) - face.offset;
				float along = stock::dot ( face.normal, way );

				if ( along < 0.0f )
					enter = stock::max ( enter, -above / along );
				else if ( along > 0.0f )
					leave = stock::min ( leave, -above / along );
				else if ( above > 0.0f )
					leave = -1.0f;

			}

			if ( enter > leave || enter >= nearest )
				continue;

			nearest = enter;
			found = piece.number;

		}

	}

	return found;

}

bool workshop::views_chopping_drag ( shell& made, const world::world& in, const handle_view& view, bool started ) {

	chopping_sheet& sheet = made.chopping;
	const gui::pointer_state& pointer = made.ui.pointer;
	chopping_edit edit;

	if ( ( !started && !sheet.slicing ) || !views_chopping_scene ( made, in, edit ) ) {

		sheet.slicing = false;

		return false;

	}

	if ( !started ) {

		if ( pointer.down )
			return true;

		sheet.slicing = false;
		views_chopping_slice ( made, edit, view );

		return true;

	}

	if ( sheet.knife ) {

		sheet.slicing = true;
		sheet.from_x = pointer.x;
		sheet.from_y = pointer.y;

		return true;

	}

	int32_t under = views_chopping_under ( made, edit, view, pointer.x, pointer.y );

	if ( under < 0 )
		return false;

	chopping_pick ( sheet, under, pointer.shift );
	sheet.revealing = true;

	return true;

}

void workshop::views_chopping_slice ( shell& made, const chopping_edit& edit, const handle_view& view ) {

	const chopping_sheet& sheet = made.chopping;
	const gui::pointer_state& pointer = made.ui.pointer;
	stock::quaternion back = stock::conjugate ( edit.what.placed.rotation );
	physics::cut_step step;
	double from [ 3 ] = { };
	stock::vector3 first;
	stock::vector3 second;

	if ( stock::abs ( pointer.x - sheet.from_x ) + stock::abs ( pointer.y - sheet.from_y ) < CHOPPING_SHORTEST )
		return;

	handling_ray ( view, sheet.from_x, sheet.from_y, from, first );
	handling_ray ( view, pointer.x, pointer.y, from, second );

	int32_t under = chopping_find ( edit.what, sheet.piece );
	stock::vector3 moved = under >= 0 ? views_chopping_offset ( made, edit.what, edit.what.cut.set.get ( )->pieces [ under ] ) : stock::vector3 ( );
	stock::vector3 eye = stock::rotate ( back, stock::relative ( { from [ 0 ], from [ 1 ], from [ 2 ] }, edit.what.placed.position ) ) - moved;
	stock::vector3 way = stock::rotate ( back, stock::normalize ( first + second ) );

	step.way = physics::cut_way::KNIFE;
	step.piece = sheet.piece;
	step.along = stock::rotate ( back, stock::normalize ( stock::cross ( first, second ) ) );
	step.at = eye + way * stock::dot ( eye * -1.0f, way );
	shell_act ( made, stock::writer ( ).add ( "cut_add id=@" ).natural ( edit.id ).add ( " way=knife" ).add ( views_chopping_line ( step ) ).get ( ) );

}