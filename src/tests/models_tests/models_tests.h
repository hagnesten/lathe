#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"

#define MODELS_DRAW_SIZE 48

namespace tests {

	struct models_posed {

		stock::text root;
		float time = 0.0f;
		bool loop = true;

	};

	struct models_surface {

		stock::text root;
		stock::text file;
		bool behind = false;

	};

	void models_quad_glb ( const char* material, const stock::list < uint8_t >* png, stock::list < uint8_t >& file );

	bool models_surface_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void models_draw_glow_and_shade ( check& report );

	void models_thin_parts_let_light_through ( check& report );

	void models_draw_from_files ( check& report );

	void models_draw_textures ( check& report );

	void models_draw_bumps ( check& report );

	void models_door_glb ( stock::list < uint8_t >& file );

	void models_read_and_pose_clips ( check& report );

	void models_play_clips ( check& report );

	bool models_draw_posed_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void models_draw_posed ( check& report );

	void models_skin_glb ( bool broken, stock::list < uint8_t >& file );

	bool models_near ( const float* got, float x, float y );

	void models_read_and_bend_skins ( check& report );

	bool models_draw_skin_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void models_draw_skins ( check& report );

	void models_place_and_ship_from_files ( check& report );

	bool models_draw_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void models_read_gltf_with_a_data_buffer ( check& report );

	void models_read_glb_with_nodes_and_materials ( check& report );

	void models_refuse_broken_gltf ( check& report );

	void models_triangle_bytes ( stock::list < uint8_t >& out );

	stock::text models_triangle_json ( const char* buffer_uri, int32_t length, const char* extra );

	void models_glb ( const stock::text& json, const stock::list < uint8_t >& binary, stock::list < uint8_t >& out );

	void models_tests ( suite& into );

}