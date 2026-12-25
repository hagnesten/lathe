#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "image/luminaire/luminaire.h"
#include "stock/containers/list/list.h"

namespace tests {

	bool lampshades_begin ( check& report, materials_case& one );

	bool lampshades_quarters ( const materials_case& one, const char* name );

	bool lampshades_even_profile ( const materials_case& one, const char* name );

	graphics::mesh_lamp& lampshades_lamp ( materials_case& one, int32_t kind, const char* shade, float away );

	bool lampshades_near ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t red, int32_t green, int32_t blue );

	bool lampshades_quartered ( check& report, const stock::list < uint8_t >& pixels, const char* what );

	void lampshades_profiles_read ( check& report );

	void lampshades_aimed_profiles_read ( check& report );

	void lampshades_profiles_dim_when_they_lean ( check& report );

	void lampshades_broken_profiles_say_why ( check& report );

	void lampshades_spots_throw_pictures ( check& report );

	void lampshades_points_throw_pictures_all_around ( check& report );

	void lampshades_suns_repeat_pictures ( check& report );

	void lampshades_profiles_keep_their_lumens ( check& report );

	bool lampshades_beam_profile ( const materials_case& one, const char* name );

	void lampshades_panels_take_profiles ( check& report );

	void lampshades_are_read_from_a_pack_and_again ( check& report );

	void lampshades_come_from_the_component ( check& report );

	float lampshades_light_apart ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b );

	bool lampshades_draw_each ( check& report, gpu::device on, materials_case& one, stock::list < uint8_t >* pixels );

	void lampshades_match_on_the_graphics_card ( check& report );

	bool lampshades_live ( check& report, materials_case& one );

	void lampshades_shine_through_live_pictures ( check& report );

	void lampshades_shine_through_graphs ( check& report );

	void lampshades_live_ones_match_on_the_graphics_card ( check& report );

	void lampshades_tests ( suite& into );

}