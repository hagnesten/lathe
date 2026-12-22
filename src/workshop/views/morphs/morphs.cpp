#include "workshop/views/morphs/morphs.h"
#include "workshop/views/parameters/parameters.h"
#include "play/characters/characters.h"
#include "world/cells/cells.h"
#include "gui/widgets/label/label.h"
#include "gui/paint/paint.h"
#include "stock/strings/writer/writer.h"

void workshop::views_morphs ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	gui::context& ui = made.ui;
	const animation::shelf_model* model = play::characters_model ( in, one );
	bool many = made.chosen.count ( ) > 1;
	bool any = model && !model->failed && !model->bones.morphs.empty ( );
	lathe::morph_3d kept;

	if ( !world::cells_read ( in, one, in.types.morph_3d, kept ) )
		return;

	int32_t title = gui::label ( ui, many ? "Select one model to see its morph targets" : any ? "Targets" : "The model has no morph targets", gui::tone::TEXT_DIM );

	ui.nodes [ title ].inset = PAINT_ARROW + made.look.space_small;

	if ( many || !any )
		return;

	const stock::list < animation::skeleton_morph >& morphs = model->bones.morphs;

	for ( int32_t m = 0; m < morphs.count ( ); m++ ) {

		int32_t at = kept.find ( morphs [ m ].key );
		value_row row;

		if ( animation::skeletons_morph_find ( model->bones, morphs [ m ].key ) != m )
			continue;

		row.name = morphs [ m ].name;
		row.value = at >= 0 ? kept.values [ at ] : morphs [ m ].rest;
		row.own = at >= 0;
		row.index = m;
		row.action = "morph_set";
		row.reset = "Leave it to the clips";
		views_parameters_row ( made, row, pending );

	}

}