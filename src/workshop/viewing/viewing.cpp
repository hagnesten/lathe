#include "workshop/viewing/viewing.h"
#include "workshop/views/animation/animation.h"
#include "workshop/views/changes/changes.h"
#include "workshop/views/code/code.h"
#include "workshop/views/console/console.h"
#include "workshop/views/content/content.h"
#include "workshop/views/errors/errors.h"
#include "workshop/views/game/game.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/views/history/history.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/interface/interface.h"
#include "workshop/views/layers/layers.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/mixer/mixer.h"
#include "workshop/views/network/network.h"
#include "workshop/views/output/output.h"
#include "workshop/views/presets/presets.h"
#include "workshop/views/profiler/profiler.h"
#include "workshop/views/references/references.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/settings/settings.h"
#include "workshop/views/ship/ship.h"
#include "workshop/views/shortcuts/shortcuts.h"
#include "workshop/views/states/states.h"
#include "workshop/views/table/table.h"
#include "workshop/views/turned/turned.h"
#include "workshop/views/tutorial/tutorial.h"

const workshop::view_row workshop::viewing_rows [ DOCK_VIEWS ] = {
	{ dock_view::HIERARCHY, "hierarchy", "Hierarchy", gui::glyph::HIERARCHY, views_hierarchy },
	{ dock_view::SCENE, "scene", "Scene", gui::glyph::SCENE, views_scene },
	{ dock_view::GAME, "game", "Game", gui::glyph::GAME, views_game },
	{ dock_view::CODE, "code", "Code", gui::glyph::CODE, views_code },
	{ dock_view::CONSOLE, "console", "Console", gui::glyph::CONSOLE, views_console },
	{ dock_view::INSPECTOR, "inspector", "Inspector", gui::glyph::INSPECTOR, views_inspector },
	{ dock_view::SHIP, "ship", "Ship", gui::glyph::SHIP, views_ship },
	{ dock_view::CONTENT, "content", "Content", gui::glyph::CONTENT, views_content },
	{ dock_view::SHORTCUTS, "shortcuts", "Shortcuts", gui::glyph::KEYS, views_shortcuts },
	{ dock_view::ERRORS, "errors", "Error List", gui::glyph::ERROR, views_errors },
	{ dock_view::OUTPUT, "output", "Output", gui::glyph::TEXT_FILE, views_output },
	{ dock_view::REFERENCES, "references", "References", gui::glyph::SEARCH, views_references },
	{ dock_view::CHANGES, "changes", "Git Changes", gui::glyph::BRANCH, views_changes },
	{ dock_view::HISTORY, "history", "History", gui::glyph::UNDO, views_history },
	{ dock_view::SETTINGS, "settings", "Settings", gui::glyph::SETTINGS, views_settings },
	{ dock_view::ANIMATION, "animation", "Animation", gui::glyph::REPLAY, views_animation },
	{ dock_view::TABLE, "table", "Table", gui::glyph::LIST, views_table },
	{ dock_view::PROFILER, "profiler", "Profiler", gui::glyph::CHART, views_profiler },
	{ dock_view::LAYERS, "layers", "Layers", gui::glyph::LAYERS, views_layers },
	{ dock_view::STATES, "states", "States", gui::glyph::SAVE, views_states },
	{ dock_view::MACHINE, "machine", "State Machine", gui::glyph::BRANCH, views_machine },
	{ dock_view::PRESETS, "presets", "Presets", gui::glyph::PIN, views_presets },
	{ dock_view::TUTORIAL, "tutorial", "Tutorial", gui::glyph::INFO, views_tutorial },
	{ dock_view::TURNED, "turned", "Turned Sprites", gui::glyph::PICTURE, views_turned },
	{ dock_view::INTERFACE, "interface", "Interface", gui::glyph::BOX, views_interface },
	{ dock_view::MIXER, "mixer", "Mixer", gui::glyph::SOUND, views_mixer },
	{ dock_view::NETWORK, "network", "Network", gui::glyph::SPHERE, views_network }
};

const workshop::view_row* workshop::viewing_row ( int32_t view ) {

	return view >= 0 && view < DOCK_VIEWS ? &viewing_rows [ view ] : nullptr;

}