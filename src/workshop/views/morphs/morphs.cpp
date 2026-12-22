#include "workshop/views/morphs/morphs.h"
#include "workshop/views/parameters/parameters.h"
#include "play/characters/characters.h"
#include "world/cells/cells.h"
#include "stock/strings/writer/writer.h"

void workshop::views_morphs ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, stock::text& pending ) {

	const animation::shelf_model* model = play::characters_model ( in, one );
	bool many = made.chosen.count ( ) > 1;
	bool any = model && !model->failed && !model->bones.morphs.empty ( );
	lathe::morph_3d kept;

	if ( !world::cells_read ( in, one, in.types.morph_3d, kept ) )
		return;

	views_parameters_title ( made, many ? "Select one model to see its morph targets" : any ? "Targets" : "The model has no morph targets" );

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

		if ( keying.shown ) {

			stock::list < stock::text > parts;

			row.field = stock::writer ( ).add ( "morph_3d." ).add ( row.name ).take ( );
			parts.push ( row.field );
			row.keyed = views_inspector_keyed ( made, in, one, keying, parts );

		}

		views_parameters_row ( made, row, pending );

	}

}