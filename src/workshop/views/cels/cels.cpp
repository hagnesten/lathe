#include "workshop/views/cels/cels.h"
#include "workshop/naming/naming.h"
#include "workshop/views/inspector/inspector.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "play/cels/shelf/shelf.h"
#include "world/cells/cells.h"

bool workshop::views_cels_key ( shell& made, const world::world& in, world::entity one, const world::field_record& field, stock::text& pending ) {

	gui::context& ui = made.ui;
	lathe::cels_2d held;
	bool clips = field.name == "first";

	if ( field.name == "clip" || field.name == "look" )
		return true;

	if ( made.chosen.count ( ) > 1 || !( clips || field.name == "wears" ) || !world::cells_read ( in, one, in.types.cels_2d, held ) )
		return false;

	const play::cel_file* file = play::cel_find ( world::cells_text ( in, held.sheet ) );

	if ( !file )
		return false;

	if ( !file->problem.empty ( ) ) {

		if ( clips )
			ui.nodes [ gui::label ( ui, file->problem.get ( ), gui::tone::DANGER ) ].wraps = true;

		return true;

	}

	stock::list < stock::text > names;
	const play::cel_clip* clip = play::cel_clip_of ( file->made, held.clip, world::cells_text ( in, held.first ) );
	const play::cel_look* look = play::cel_look_of ( file->made, held.look, world::cells_text ( in, held.wears ) );
	int32_t picked = -1;

	for ( const play::cel_clip& other : file->made.clips )
		if ( clips )
			names.push ( other.name );

	for ( const play::cel_look& other : file->made.looks )
		if ( !clips )
			names.push ( other.name );

	if ( names.empty ( ) )
		return true;

	const char* shown = clips ? clip ? clip->name.get ( ) : "No such clip" : look ? look->name.get ( ) : "No such look";
	int32_t row = gui::row ( ui, field.name.get ( ), made.look.space );
	int32_t name = gui::label ( ui, clips ? "Clip" : "Look", gui::tone::TEXT_DIM );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
	gui::keep_start ( ui, name );
	ui.nodes [ name ].inset = PAINT_ARROW + made.look.space_small;
	gui::tip ( ui, name, field.tip );

	int32_t place = ui.nodes.count ( );

	if ( made.play.playing )
		gui::label ( ui, shown, gui::tone::TEXT, 1 );
	else if ( gui::choice ( ui, field.name.get ( ), shown, names, picked ) && picked >= 0 && picked < names.count ( ) && !( names [ picked ] == shown ) )
		pending = action_line ( "cels_use" ).entity ( "id", made.selected ).text ( clips ? "clip" : "look", names [ picked ] ).take ( );

	gui::grow ( ui, place, 1.0f );
	gui::end ( ui );

	return true;

}