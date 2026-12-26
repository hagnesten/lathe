#include "workshop/viewing/viewing.h"
#include "workshop/views/ahead/ahead.h"
#include "workshop/views/animation/animation.h"
#include "workshop/views/assistant/assistant.h"
#include "workshop/views/cels/cels.h"
#include "workshop/views/changes/changes.h"
#include "workshop/views/chopping/chopping.h"
#include "workshop/views/stepping/stepping.h"
#include "workshop/views/code/code.h"
#include "workshop/views/console/console.h"
#include "workshop/views/content/content.h"
#include "workshop/views/errors/errors.h"
#include "workshop/views/game/game.h"
#include "workshop/views/graph/graph.h"
#include "workshop/views/hierarchy/hierarchy.h"
#include "workshop/views/history/history.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/interface/interface.h"
#include "workshop/views/languages/languages.h"
#include "workshop/views/layers/layers.h"
#include "workshop/views/log/log.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/material/material.h"
#include "workshop/views/mixer/mixer.h"
#include "workshop/views/network/network.h"
#include "workshop/views/notes/notes.h"
#include "workshop/views/auditing/auditing.h"
#include "workshop/views/directing/directing.h"
#include "workshop/views/order/order.h"
#include "workshop/views/output/output.h"
#include "workshop/views/panes/panes.h"
#include "workshop/views/physics/physics.h"
#include "workshop/views/presets/presets.h"
#include "workshop/views/profiler/profiler.h"
#include "workshop/views/references/references.h"
#include "workshop/views/roving/roving.h"
#include "workshop/views/deciding/deciding.h"
#include "workshop/views/enacting/enacting.h"
#include "workshop/views/paging/paging.h"
#include "workshop/views/proving/proving.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/settings/settings.h"
#include "workshop/views/sharing/sharing.h"
#include "workshop/views/ship/ship.h"
#include "workshop/views/sketches/sketches.h"
#include "workshop/views/shortcuts/shortcuts.h"
#include "workshop/views/states/states.h"
#include "workshop/views/input/input.h"
#include "workshop/views/table/table.h"
#include "workshop/views/tone/tone.h"
#include "workshop/views/tree/tree.h"
#include "workshop/views/trials/trials.h"
#include "workshop/views/turned/turned.h"
#include "workshop/views/tutorial/tutorial.h"
#include "workshop/views/viewer/viewer.h"
#include "workshop/views/wave/wave.h"
#include "workshop/views/wiring/wiring.h"

const workshop::view_row workshop::viewing_rows [ DOCK_VIEWS ] = {
	{ dock_view::HIERARCHY, "hierarchy", "Hierarchy", "", gui::glyph::HIERARCHY, view_home::MIDDLE, views_hierarchy },
	{ dock_view::SCENE, "scene", "Scene", "", gui::glyph::SCENE, view_home::MIDDLE, views_scene },
	{ dock_view::GAME, "game", "Game", "", gui::glyph::GAME, view_home::MIDDLE, views_game },
	{ dock_view::CODE, "code", "Code", "Code", gui::glyph::CODE, view_home::MIDDLE, views_code },
	{ dock_view::CONSOLE, "console", "Console", "", gui::glyph::CONSOLE, view_home::MIDDLE, views_console },
	{ dock_view::INSPECTOR, "inspector", "Inspector", "", gui::glyph::INSPECTOR, view_home::MIDDLE, views_inspector },
	{ dock_view::SHIP, "ship", "Ship", "Project", gui::glyph::SHIP, view_home::MIDDLE, views_ship },
	{ dock_view::CONTENT, "content", "Content", "", gui::glyph::CONTENT, view_home::MIDDLE, views_content },
	{ dock_view::SHORTCUTS, "shortcuts", "Shortcuts", "Project", gui::glyph::KEYS, view_home::MIDDLE, views_shortcuts },
	{ dock_view::ERRORS, "errors", "Error List", "Code", gui::glyph::ERROR, view_home::BELOW, views_errors },
	{ dock_view::OUTPUT, "output", "Output", "Code", gui::glyph::TEXT_FILE, view_home::BELOW, views_output },
	{ dock_view::REFERENCES, "references", "References", "Code", gui::glyph::SEARCH, view_home::BELOW, views_references },
	{ dock_view::CHANGES, "changes", "Git Changes", "Code", gui::glyph::BRANCH, view_home::MIDDLE, views_changes },
	{ dock_view::HISTORY, "history", "History", "Project", gui::glyph::UNDO, view_home::BELOW, views_history },
	{ dock_view::SETTINGS, "settings", "Settings", "Project", gui::glyph::SETTINGS, view_home::MIDDLE, views_settings },
	{ dock_view::ANIMATION, "animation", "Animation", "Animation", gui::glyph::REPLAY, view_home::BELOW, views_animation },
	{ dock_view::TABLE, "table", "Table", "Project", gui::glyph::TABLE, view_home::BELOW, views_table },
	{ dock_view::PROFILER, "profiler", "Profiler", "Debug", gui::glyph::CHART, view_home::BELOW, views_profiler },
	{ dock_view::LAYERS, "layers", "Layers", "Art", gui::glyph::LAYERS, view_home::LEFT, views_layers },
	{ dock_view::STATES, "states", "States", "Project", gui::glyph::SAVE, view_home::BELOW, views_states },
	{ dock_view::MACHINE, "machine", "State Machine", "Animation", gui::glyph::MACHINE, view_home::MIDDLE, views_machine },
	{ dock_view::PRESETS, "presets", "Presets", "Project", gui::glyph::PIN, view_home::RIGHT, views_presets },
	{ dock_view::TUTORIAL, "tutorial", "Tutorial", "Help", gui::glyph::INFO, view_home::BELOW, views_tutorial },
	{ dock_view::TURNED, "turned", "Turned Sprites", "Art", gui::glyph::ORBIT, view_home::MIDDLE, views_turned },
	{ dock_view::INTERFACE, "interface", "Interface", "Art", gui::glyph::TEMPLATE, view_home::MIDDLE, views_interface },
	{ dock_view::MIXER, "mixer", "Mixer", "Sound", gui::glyph::MIXER, view_home::MIDDLE, views_mixer },
	{ dock_view::NETWORK, "network", "Network", "Debug", gui::glyph::NETWORK, view_home::BELOW, views_network },
	{ dock_view::SHARING, "sharing", "Sharing", "Project", gui::glyph::SHARE, view_home::BELOW, views_sharing },
	{ dock_view::ASSISTANT, "assistant", "Assistant", "Help", gui::glyph::SPEECH, view_home::BELOW, views_assistant },
	{ dock_view::TONE, "tone", "Tone", "Sound", gui::glyph::PULSE, view_home::MIDDLE, views_tone },
	{ dock_view::WAVE, "wave", "Wave", "Sound", gui::glyph::SOUND, view_home::MIDDLE, views_wave },
	{ dock_view::RIG, "rig", "Rig", "Animation", gui::glyph::BONE, view_home::MIDDLE, views_wiring },
	{ dock_view::ROVE, "rove", "Rove", "Animation", gui::glyph::ROUTE, view_home::MIDDLE, views_roving },
	{ dock_view::MATERIAL, "material", "Material", "Art", gui::glyph::MATERIAL, view_home::MIDDLE, views_material },
	{ dock_view::GRAPH, "graph", "Material Graph", "Art", gui::glyph::NODES, view_home::MIDDLE, views_graph },
	{ dock_view::LOG, "log", "Log", "Debug", gui::glyph::SPEECH, view_home::BELOW, views_log },
	{ dock_view::PHYSICS, "physics", "Physics", "Debug", gui::glyph::FALL, view_home::BELOW, views_physics },
	{ dock_view::VIEWER, "viewer", "File Viewer", "Art", gui::glyph::EYE, view_home::MIDDLE, views_viewer },
	{ dock_view::ORDER, "order", "System Order", "Debug", gui::glyph::LIST, view_home::BELOW, views_order },
	{ dock_view::INPUT, "input", "Input", "Project", gui::glyph::GAME, view_home::MIDDLE, views_input },
	{ dock_view::CELS, "cels", "Cel Sheet", "Art", gui::glyph::COPIES, view_home::MIDDLE, views_cels },
	{ dock_view::CUTS, "cuts", "Cuts", "Art", gui::glyph::CRACK, view_home::BELOW, views_chopping },
	{ dock_view::STEPS, "steps", "Soft Steps", "Debug", gui::glyph::BRUSH, view_home::BELOW, views_stepping },
	{ dock_view::AHEAD, "ahead", "Loaded Ahead", "Debug", gui::glyph::CONTENT, view_home::BELOW, views_ahead },
	{ dock_view::TREE, "tree", "Tree", "Art", gui::glyph::TREE, view_home::MIDDLE, views_tree },
	{ dock_view::LANGUAGES, "languages", "Languages", "Project", gui::glyph::GLOBE, view_home::MIDDLE, views_languages },
	{ dock_view::NOTES, "notes", "Notes", "Project", gui::glyph::FLAG, view_home::BELOW, views_notes },
	{ dock_view::TESTS, "tests", "Tests", "Code", gui::glyph::CHECK, view_home::BELOW, views_trials },
	{ dock_view::SKETCHES, "sketches", "Sketches", "Debug", gui::glyph::OUTLINE, view_home::BELOW, views_sketches },
	{ dock_view::MIND, "mind", "Mind", "Project", gui::glyph::BRANCH, view_home::BELOW, views_deciding },
	{ dock_view::DEEDS, "deeds", "Deeds", "Project", gui::glyph::BRANCH, view_home::BELOW, views_enacting },
	{ dock_view::TRIALS, "trials", "Trials", "Project", gui::glyph::PLAY, view_home::BELOW, views_proving },
	{ dock_view::WINDOWS, "windows", "Game Windows", "Project", gui::glyph::LIST, view_home::RIGHT, views_panes },
	{ dock_view::PAGE, "page", "Page", "Project", gui::glyph::LAYERS, view_home::MIDDLE, views_paging },
	{ dock_view::CHECKUP, "checkup", "Checkup", "Project", gui::glyph::SCAN, view_home::BELOW, views_auditing },
	{ dock_view::CUTSCENE, "cutscene", "Cutscene", "Animation", gui::glyph::FILM, view_home::BELOW, views_directing }
};

const workshop::view_row* workshop::viewing_row ( int32_t view ) {

	return view >= 0 && view < DOCK_VIEWS ? &viewing_rows [ view ] : nullptr;

}