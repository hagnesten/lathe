#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/aseprite/reading/reading.h"

#define ASEPRITE_TESTS_MUTATIONS 3000

namespace tests {

	struct aseprite_writer {

		stock::list < uint8_t > bytes;
		int32_t frame_at = -1;
		int32_t chunk_at = -1;
		int32_t chunks = 0;

	};

	void aseprite_put ( aseprite_writer& to, uint32_t value, int32_t size );

	void aseprite_put_text ( aseprite_writer& to, const char* value );

	void aseprite_begin ( aseprite_writer& to, int32_t width, int32_t height, int32_t depth, int32_t frames, uint32_t flags, uint8_t transparent );

	void aseprite_close_chunk ( aseprite_writer& to );

	void aseprite_close_frame ( aseprite_writer& to );

	void aseprite_frame ( aseprite_writer& to, int32_t duration );

	void aseprite_chunk ( aseprite_writer& to, uint16_t kind );

	void aseprite_finish ( aseprite_writer& to );

	void aseprite_layer ( aseprite_writer& to, const char* name, uint16_t flags, uint16_t kind, uint16_t level, uint16_t blend, uint8_t opacity );

	void aseprite_cel ( aseprite_writer& to, int32_t layer, int32_t x, int32_t y, uint8_t opacity, int32_t width, int32_t height, const uint8_t* pixels, int32_t pixel_bytes, bool packed, int32_t z );

	void aseprite_link ( aseprite_writer& to, int32_t layer, int32_t frame );

	void aseprite_tag ( aseprite_writer& to, int32_t from, int32_t last, uint8_t direction, uint16_t repeat, const char* name );

	void aseprite_user ( aseprite_writer& to, const char* text );

	void aseprite_sample ( stock::list < uint8_t >& out );

	void aseprite_blended ( uint16_t blend, uint8_t opacity, const uint8_t* under, const uint8_t* over, uint8_t* got );

	bool aseprite_near ( const uint8_t* pixel, int32_t r, int32_t g, int32_t b, int32_t a );

	void aseprite_reads_the_header_frames_layers_and_tags ( check& report );

	void aseprite_cels_raw_packed_and_linked_draw ( check& report );

	void aseprite_grayscale_and_indexed_become_rgba ( check& report );

	void aseprite_layers_blend_with_opacity_and_modes ( check& report );

	void aseprite_sheet_lays_out_frames_and_clips ( check& report );

	void aseprite_pictures_load_through_the_engine ( check& report );

	void aseprite_refuses_damaged_files_with_reasons ( check& report );

	void aseprite_survives_mutated_files ( check& report );

	void aseprite_editor_makes_animated_sprites ( check& report );

	void aseprite_tests ( suite& into );

}