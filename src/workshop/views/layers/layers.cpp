#include "workshop/views/layers/layers.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/layering/layering.h"
#include "workshop/naming/naming.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/floating/floating.h"
#include "stock/strings/writer/writer.h"

void workshop::views_layers ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "layers", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	const world::world* shown = shell_world ( made );
	stock::list < int32_t > tags;

	gui::grow ( ui, box, 1.0f );

	if ( shown )
		layering_tags ( *shown, tags );

	if ( !shown || !made.doc ) {

		gui::label ( ui, "No scene is open", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	if ( tags.empty ( ) ) {

		const gui::node* last = gui::nodes_before ( ui, ui.nodes [ box ].id );
		float most = last && last->width > 0.0f ? last->width - made.look.space_small * 2.0f : LAYERS_TEXT_MOST;

		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "No layers yet. A layer is a tag in the game's code, a component with no fields: struct [[lathe::tag]] scenery { };" ), most ).get ( ), gui::tone::TEXT_DIM );
		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "Add it to entities in the inspector, then hide, lock or select them here." ), most ).get ( ), gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	int32_t list = gui::scroller ( ui, "layer rows", 0.0f );

	gui::grow ( ui, list, 1.0f );

	for ( int32_t type : tags )
		views_layers_row ( made, *shown, type );

	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_layers_row ( shell& made, const world::world& in, int32_t type ) {

	gui::context& ui = made.ui;
	const stock::text& name = in.types.types [ type ].name;
	bool hidden = false;
	bool locked = false;
	stock::writer key;
	stock::writer hide;
	stock::writer lock;
	stock::writer pick;

	for ( const stock::text& one : made.hiding.hidden_layers )
		hidden = hidden || one == name.get ( );

	for ( const stock::text& one : made.hiding.locked_layers )
		locked = locked || one == name.get ( );

	key.add ( "layer " ).add ( name );
	hide.add ( "layer_hide layer=" ).add ( name );
	lock.add ( "layer_lock layer=" ).add ( name );
	pick.add ( "layer_select layer=" ).add ( name );

	int32_t line = gui::row ( ui, key.get ( ), made.look.space_small );

	gui::align ( ui, line, gui::node_align::CENTER );
	views_hierarchy_mark ( made, "eye", true, hidden ? "Show the layer in the scene views" : "Hide the layer in the scene views", "layer_hide", hide.get ( ), hidden ? gui::glyph::HIDDEN : gui::glyph::EYE, hidden );
	views_hierarchy_mark ( made, "lock", true, locked ? "Unlock the layer in the scene views" : "Lock the layer in the scene views", "layer_lock", lock.get ( ), gui::glyph::LOCK, locked );

	int32_t title = ui.nodes.count ( );

	if ( gui::selectable ( ui, layering_label ( name ).get ( ), false, type ) )
		shell_act ( made, pick.get ( ) );

	gui::grow ( ui, title, 1.0f );
	ui.nodes [ title ].cut_end = true;

	int32_t count = layering_count ( in, made.doc->scene, type );

	gui::label ( ui, stock::text ( stock::writer ( ).number ( count ).add ( count == 1 ? " entity" : " entities" ).get ( ) ).get ( ), gui::tone::TEXT_DIM );
	gui::end ( ui );

}