#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"
#include "world/world/world.h"

#define MATERIALS_TEST_SIZE 64

namespace tests {

	struct materials_case {

		stock::text root;
		stock::list < graphics::mesh_item > items;
		graphics::solid_batch kept;
		graphics::mesh_light light;
		stock::vector3 eye = { 0.0f, 0.0f, 3.0f };
		const char* later = nullptr;
		int32_t later_from = 1;
		int32_t frame = 0;
		stock::list < models::material_shared > shared;
		graphics::wind_state wind;
		double blowing = 0.0;
		int32_t shadow_draws = 0;
		int32_t anti_aliasing = POST_SAMPLES_4;
		int32_t see_through = POST_SORTED;
		graphics::crease_settings crease;
		graphics::mirror_settings mirror;
		graphics::spill_settings spill;
		graphics::focus_settings focus;
		graphics::streak_settings motion;
		graphics::detail_settings detail;
		graphics::scaling_settings scaling;
		int32_t drawn_wide = 0;
		int32_t triangles = 0;
		int32_t draws = 0;
		int32_t kept_draws = 0;
		bool apart = false;
		bool hued = false;
		int32_t levels = 0;
		stock::list < graphics::streak_mover > movers;
		stock::list < graphics::decal_item > decals;
		stock::list < graphics::filter_item > filters;
		stock::list < graphics::living_item > living;
		graphics::haze_scene haze;
		graphics::cloud_layer clouds;
		stock::list < graphics::surround_item > surrounds;
		bool running = false;
		int64_t surrounds_drawn = 0;
		stock::list < graphics::flare_item > flares;
		graphics::flare_screen flare;
		stock::list < graphics::ribbon_point > ribbons;
		stock::list < graphics::shaped_mesh > shaped;
		int32_t shaped_frames = 0;
		int32_t files = 0;
		double origin_step = 0.0;
		double time_step = 0.0;
		double moved_over = 0.0;
		float slide = 0.0f;
		int32_t size = MATERIALS_TEST_SIZE;
		float grain = 0.0f;
		float grain_size = 1.0f;
		float playing = 0.0f;
		stock::list < stock::shared < graphics::mesh_sheet > > waving;
		int32_t sheets_kept = 0;
		bool lacking = false;

	};

	bool materials_begin ( check& report, materials_case& one );

	bool materials_write ( const materials_case& one, const char* name, const char* words );

	bool materials_picture ( const materials_case& one, const char* name, const char* order, const uint8_t* a, const uint8_t* b );

	graphics::mesh_item materials_pane ( const char* material, float across, float away );

	world::entity materials_kept ( world::world& in, const char* material, float away, const float* color );

	bool materials_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool materials_draw ( check& report, gpu::device on, materials_case& one, stock::list < uint8_t >& pixels, int32_t frames = 1, int32_t last = 1 );

	bool materials_near ( const stock::list < uint8_t >& pixels, int32_t x, int32_t red, int32_t green, int32_t blue, int32_t off );

	int32_t materials_apart ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b );

	void materials_say_a_pixel ( const stock::list < uint8_t >& pixels, int32_t x, stock::writer& said );

	void materials_files_read_and_write_the_same ( check& report );

	void materials_take_what_they_leave_out_from_another ( check& report );

	void materials_repeat_color_and_glow ( check& report );

	void materials_look_the_same_on_every_mesh ( check& report );

	void materials_see_through_mix_from_the_back ( check& report );

	void materials_cut_holes_in_shadows_too ( check& report );

	void materials_hold_their_pictures_at_the_edge ( check& report );

	void materials_leave_no_gap_around_a_cut ( check& report );

	void materials_solid_surfaces_take_no_opacity_from_a_picture ( check& report );

	void materials_change_when_their_file_does ( check& report );

	void materials_match_on_the_graphics_card ( check& report );

	void materials_are_painted_by_code ( check& report );

	void materials_read_numbers_of_each_entity ( check& report );

	void materials_follow_shared_values ( check& report );

	void materials_lie_in_layers ( check& report );

	void materials_face_right_on_squashed_shapes ( check& report );

	void materials_ship_with_what_they_name ( check& report );

	void materials_say_what_is_wrong_with_code ( check& report );

	void materials_say_when_a_file_is_too_large ( check& report );

	void materials_problems_are_told_once ( check& report );

	void materials_leave_nothing_open ( check& report );

	void materials_tests ( suite& into );

}