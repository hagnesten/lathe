#pragma once

#include "tests/suite/suite.h"
#include "gui/game/stage/stage.h"
#include "play/session/session.h"
#include "code/live/screen/screen.h"
#include "code/loader/host/host.h"
#include "graphics/canvas/canvas.h"
#include "fonts/file/face/face.h"
#include "gpu/device/device.h"

#define INTERFACE_TEST_WIDTH 320
#define INTERFACE_TEST_HEIGHT 180
#define INTERFACE_BENCH_WIDTH 480
#define INTERFACE_BENCH_HEIGHT 360
#define INTERFACE_TEST_NAME 8

namespace tests {

	struct interface_ids {

		int32_t tick = -1;

	};

	extern interface_ids interface_known;

	struct interface_job {

		play::play_state* play = nullptr;
		code::live_screen screen;

	};

	struct interface_bench {

		gui::stage on;
		lathe::engine calls;
		lathe::context at;
		lathe::ui screen;
		stock::list < uint8_t > font_bytes;
		fonts::face font;
		bool checked = false;
		float volume = 0.5f;
		char name [ INTERFACE_TEST_NAME ] = { };
		int32_t clicks = 0;
		int32_t checks = 0;
		int32_t slides = 0;
		int32_t typed = 0;
		int32_t picked = -1;

	};

	struct interface_menu {

		world::world authored;
		world::schedule plan;
		code::module_host authoring;
		play::play_state play;
		stock::list < uint8_t > font_bytes;
		fonts::face font;
		interface_job job;

	};

	void interface_menu_glue ( lathe::context& at );

	int32_t interface_menu_entry ( lathe::registry* into );

	bool interface_menu_start ( interface_menu& menu, check& report );

	bool interface_job_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool interface_frame ( gpu::device on, interface_job& job, float x, float y, bool down, stock::list < uint8_t >& pixels );

	const gui::node* interface_find ( const gui::stage& on, gui::node_kind kind, const char* words );

	bool interface_bench_add ( lathe::context* at, const lathe::ui_item* item, lathe::ui_result* out );

	void interface_bench_set ( lathe::context* at, lathe::ui_property what, const float* values, int32_t count );

	bool interface_bench_press ( lathe::context* at, const char* action );

	bool interface_bench_style ( lathe::context* at, const char* name );

	bool interface_bench_start ( interface_bench& bench );

	void interface_bench_frame ( interface_bench& bench, float x, float y, bool down );

	void interface_run_frame ( world::world& game, world::schedule& plan, gui::stage& stage, const fonts::face& font, float x, float y, bool down );

	void interface_layout_frame ( interface_bench& bench, float width, float height );

	int32_t interface_child ( const gui::stage& on, int32_t parent, int32_t nth );

	bool interface_layout_found ( const gui::stage& on, int32_t* out );

	void interface_layout_anchors_at_every_size ( check& report );

	void interface_layout_scales_from_a_reference_size ( check& report );

	void interface_words_frame ( interface_bench& bench );

	void interface_text_grows_for_the_player ( check& report );

	void interface_layout_grids_split_the_width ( check& report );

	const char* interface_sheet_text ( );

	bool interface_refuses ( const char* letters, const char* says );

	bool interface_bench_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void interface_styled_frame ( interface_bench& bench, float x, float y, bool down );

	bool interface_near ( const stock::list < uint8_t >& pixels, int32_t width, float x, float y, const float* want );

	void interface_styles_read_and_refuse_with_lines ( check& report );

	void interface_styles_dress_widgets_and_states ( check& report );

	void interface_styles_reload_when_the_file_changes ( check& report );

	int32_t interface_bench_stack ( lathe::context* at, lathe::ui_verb verb, const char* name );

	void interface_grid_frame ( interface_bench& bench, float x, float y, bool down );

	void interface_key ( interface_bench& bench, int32_t which );

	int32_t interface_navigated ( const gui::stage& on );

	void interface_screen_frame ( interface_bench& bench, float x, float y, bool down );

	void interface_focus_moves_through_a_grid_by_keys ( check& report );

	void interface_focus_follows_the_pad_and_hands_over ( check& report );

	void interface_screens_stack_and_take_input ( check& report );

	const char* interface_bench_say ( lathe::context* at, const char* key, const lathe::ui_argument* given, int32_t given_count, bool counted, int64_t amount );

	const char* interface_bench_language ( lathe::context* at, const char* wanted );

	const char* interface_bench_case ( lathe::context* at, const char* words, bool capitals );

	int32_t interface_bench_order ( lathe::context* at, const char* a, const char* b );

	const char* interface_english ( );

	const char* interface_french ( );

	bool interface_table ( const char* letters, gui::language_table& out );

	bool interface_strings_refuse ( const char* letters, const char* says );

	void interface_strings_read_refuse_and_count ( check& report );

	void interface_strings_say_fall_back_and_list_missing ( check& report );

	void interface_strings_load_from_the_game_and_switch ( check& report );

	void interface_stage_builds_every_widget ( check& report );

	void interface_stage_clicks_checks_slides_and_types ( check& report );

	void interface_menu_presses_an_action_for_one_tick ( check& report );

	void interface_menu_draws_the_same_on_vulkan ( check& report );

	void interface_module_builds_a_menu ( check& report );

	void interface_generator_keeps_it_to_frames ( check& report );

	void interface_tests ( suite& into );

}