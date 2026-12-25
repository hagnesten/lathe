#pragma once

#include "tests/suite/suite.h"
#include "gui/nodes/nodes.h"
#include "gui/widgets/field/field.h"
#include "graphics/canvas/canvas.h"

#define GUI_TEST_WIDTH 320
#define GUI_TEST_HEIGHT 160

namespace tests {

	struct gui_picture {

		gui::context* ui = nullptr;

	};

	bool gui_picture_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool gui_frame ( gui::context& ui, const gui::theme& look, const fonts::face* font, float x, float y, bool down );

	void gui_lays_out_rows_and_columns ( check& report );

	void gui_buttons_click_once ( check& report );

	void gui_ids_follow_keys ( check& report );

	void gui_paints_on_the_reference ( check& report );

	void gui_drawn_icons_sit_in_the_middle ( check& report );

	void gui_every_icon_has_a_picture_of_its_own ( check& report );

	gui::field_end gui_field_frame ( gui::context& ui, const gui::theme& look, const fonts::face* font, bool over, bool down, const gui::keyboard_state& keys, const char* shown, stock::text& out );

	void gui_fields_edit_and_commit ( check& report );

	struct gui_clip_bench {

		stock::text held;
		int32_t reads = 0;
		int32_t writes = 0;
		stock::text shared;
		int32_t shares = 0;
		stock::text picked;

	};

	bool gui_clip_read ( void* given, stock::text& out );

	bool gui_clip_write ( void* given, const stock::text& words );

	bool gui_clip_select ( void* given, const stock::text& words );

	bool gui_clip_selection ( void* given, stock::text& out );

	bool gui_field_middle ( gui::context& ui, const gui::theme& look, const fonts::face* font, const char* shown, stock::text& out );

	void gui_fields_share_their_selection_and_paste_it_on_a_middle_click ( check& report );

	bool gui_field_keys ( gui::context& ui, const gui::theme& look, const fonts::face* font, const gui::keyboard_state& keys, bool shift, bool control, stock::text& out );

	const gui::node* gui_field_point ( gui::context& ui, const gui::theme& look, const fonts::face* font, float x, bool down, bool twice, const char* shown );

	void gui_fields_place_the_caret_by_pointer ( check& report );

	void gui_fields_select_copy_cut_and_paste ( check& report );

	bool gui_pixel_near ( const uint8_t* at, const float* want );

	bool gui_hint_picture ( gpu::device on, const fonts::face* font, const char* shown, int32_t& dim, int32_t& bright );

	void gui_fields_show_a_hint_while_empty ( check& report );

	double gui_slider_frame ( gui::context& ui, const gui::theme& look, float x, bool down, double value );

	void gui_sliders_follow_the_pointer ( check& report );

	void gui_scroll_frame ( gui::context& ui, const gui::theme& look, float x, float y, float wheel );

	void gui_across_frame ( gui::context& ui, const gui::theme& look, float wheel, float wheel_across, bool shift );

	void gui_scrollers_go_sideways ( check& report );

	void gui_headings_line_up_with_scrolled_rows ( check& report );

	void gui_scrollers_scroll_and_clip ( check& report );

	struct gui_viewport_seen {

		gui::context* ui = nullptr;
		float x = -1.0f;
		float width = -1.0f;

	};

	void gui_viewport_paint ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	bool gui_viewport_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void gui_viewports_draw_inside_their_box ( check& report );

	void gui_long_words_end_in_dots ( check& report );

	void gui_tab_frame ( gui::context& ui, const gui::theme& look, float x, float y, bool down, bool& clicked, bool& held );

	void gui_tabs_grips_and_overlays ( check& report );

	bool gui_block_frame ( gui::context& ui, const gui::theme& look, float x, float y, bool down, bool blocking, bool& item );

	void gui_blocking_overlays_hold_the_pointer ( check& report );

	void gui_tabs_shrink_to_fit ( check& report );

	int32_t gui_grid_frame ( gui::context& ui, const gui::theme& look, const fonts::face* font, float x, float y, bool down, bool twice );

	void gui_grids_wrap_tiles ( check& report );

	void gui_pictures_show_in_tiles ( check& report );

	void gui_audit_finds_trouble ( check& report );

	bool gui_float_frame ( gui::context& ui, const gui::theme& look, const fonts::face* font, float x, float y, bool down, double time, bool escape, int32_t& picked );

	void gui_tips_and_choices ( check& report );

	void gui_paragraphs_break_between_words ( check& report );

	void gui_numbers_start_where_other_fields_do ( check& report );

	void gui_tests ( suite& into );

}