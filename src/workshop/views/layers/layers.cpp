#include "workshop/views/layers/layers.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/layering/layering.h"
#include "workshop/project/project.h"
#include "workshop/tagging/tagging.h"
#include "world/tags/tags.h"
#include "gui/widgets/field/field.h"
#include "workshop/naming/naming.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/floating/floating.h"
#include "stock/strings/writer/writer.h"

void workshop::views_layers ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "layers", gui::tone::PANEL, made.look.space_small, made.look.space );
	const world::world* shown = shell_world ( made );
	stock::list < int32_t > tags;

	gui::grow ( ui, box, 1.0f );

	const project* game = made.at ? made.at->game : nullptr;
	bool listed = game && !game->file.empty ( );

	if ( shown && made.doc ) {

		stock::list < int32_t > all;

		layering_tags ( *shown, all );

		for ( int32_t type : all )
			if ( tagging_shown ( game, *shown, journal_span ( *made.doc ), type ) )
				tags.push ( type );

	}

	if ( !shown || !made.doc ) {

		gui::label ( ui, "No scene is open", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	if ( listed && !made.play.playing )
		views_layers_adding ( made );

	if ( tags.empty ( ) ) {

		const gui::node* last = gui::nodes_before ( ui, ui.nodes [ box ].id );
		float most = last && last->width > 0.0f ? last->width - made.look.space * 2.0f : LAYERS_TEXT_MOST;

		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "No layers yet. A layer is a tag: one named here, or in the game's code a component with no fields, struct [[lathe::tag]] scenery { };" ), most ).get ( ), gui::tone::TEXT_DIM );
		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "Give it to the selected entities with the mark at the end of its row, then hide, lock or select them here." ), most ).get ( ), gui::tone::TEXT_DIM );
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

void workshop::views_layers_adding ( shell& made ) {

	gui::context& ui = made.ui;
	stock::text typed;
	int32_t place = ui.nodes.count ( );
	bool adding = gui::text_field ( ui, "new tag", "", typed ) == gui::field_end::ENTERED;

	gui::field_hint ( ui, place, "New tag" );

	if ( adding && !typed.empty ( ) )
		shell_act ( made, action_line ( "tag_make" ).text ( "name", typed ) );

}

void workshop::views_layers_row ( shell& made, const world::world& in, int32_t type ) {

	gui::context& ui = made.ui;
	const stock::text& name = in.types.types [ type ].name;
	bool hidden = false;
	bool locked = false;
	stock::writer key;

	for ( const stock::text& one : made.hiding.hidden_layers )
		hidden = hidden || one == name.get ( );

	for ( const stock::text& one : made.hiding.locked_layers )
		locked = locked || one == name.get ( );

	key.add ( "layer " ).add ( name );

	int32_t line = gui::row ( ui, key.get ( ), made.look.space_small );

	gui::align ( ui, line, gui::node_align::CENTER );
	views_hierarchy_mark ( made, "eye", true, hidden ? "Show the layer in the scene views" : "Hide the layer in the scene views", "layer_hide", action_line ( "layer_hide" ).text ( "layer", name ), hidden ? gui::glyph::HIDDEN : gui::glyph::EYE, hidden );
	views_hierarchy_mark ( made, "lock", true, locked ? "Unlock the layer in the scene views" : "Lock the layer in the scene views", "layer_lock", action_line ( "layer_lock" ).text ( "layer", name ), gui::glyph::LOCK, locked );

	int32_t title = ui.nodes.count ( );

	if ( gui::selectable ( ui, layering_label ( name ).get ( ), false, type ) )
		shell_act ( made, action_line ( "layer_select" ).text ( "layer", name ) );

	gui::grow ( ui, title, 1.0f );
	ui.nodes [ title ].cut_end = true;

	int32_t count = layering_count ( in, journal_span ( *made.doc ), type );

	gui::label ( ui, stock::writer ( ).number ( count ).add ( count == 1 ? " entity" : " entities" ).take ( ).get ( ), gui::tone::TEXT_DIM );

	if ( !made.play.playing ) {

		const project* game = made.at ? made.at->game : nullptr;
		bool own = world::tags_own ( name );
		stock::text plain = own ? name.part ( stock::length ( TAGS_SPACE ), name.size ( ) - stock::length ( TAGS_SPACE ) ) : name;
		bool every = !made.chosen.empty ( ) && views_inspector_shared ( made, in, type );

		views_hierarchy_mark ( made, "tag", !made.chosen.empty ( ), every ? "Take the tag from the selection" : "Tag the selection", "entity_tag", action_line ( "entity_tag" ).text ( "name", name ), every ? gui::glyph::CHECK : gui::glyph::CIRCLE, every );
		views_hierarchy_mark ( made, "drop", own && count == 0 && game && game->tags.has ( plain ), "Remove from the project", "tag_drop", action_line ( "tag_drop" ).text ( "name", plain ), gui::glyph::REMOVE, false );

	}	gui::end ( ui );

}