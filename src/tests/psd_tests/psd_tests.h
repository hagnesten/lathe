#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define PSD_TESTS_SIDE 4
#define PSD_TESTS_LAYERS 6
#define PSD_TESTS_MUTATIONS 2000
#define PSD_TESTS_LONG 3221225472ll

namespace tests {

	struct psd_writer {

		stock::list < uint8_t > bytes;
		bool wide = false;

	};

	struct psd_spec {

		const char* name = "";
		const char* unicode = nullptr;
		int32_t top = 0;
		int32_t left = 0;
		int32_t bottom = 0;
		int32_t right = 0;
		uint8_t color [ 4 ] = { 0, 0, 0, 255 };
		bool pattern = false;
		uint8_t opacity = 255;
		uint8_t flags = 0;
		int32_t section = 0;
		const char* blend = "norm";
		int32_t compression = 1;

	};

	struct psd_shape {

		int32_t version = 1;
		int32_t depth = 8;
		int32_t mode = 3;
		int32_t merged = 1;
		bool real = true;
		bool in_block = false;

	};

	void psd_put ( stock::list < uint8_t >& out, uint64_t value, int32_t size );

	void psd_specs ( psd_spec* out );

	uint8_t psd_value ( const psd_spec& spec, int32_t slot, int32_t x, int32_t y );

	void psd_expected ( const psd_shape& shape, int32_t x, int32_t y, uint8_t* out );

	void psd_pack ( const uint8_t* row, int32_t size, stock::list < uint8_t >& out );

	void psd_plane_bytes ( const psd_shape& shape, const uint8_t* values, int32_t width, int32_t height, int32_t compression, stock::list < uint8_t >& out );

	void psd_layer_bytes ( const psd_shape& shape, stock::list < uint8_t >& out );

	void psd_build ( const psd_shape& shape, stock::list < uint8_t >& out );

	bool psd_matches ( const psd_shape& shape, const uint8_t* rgba, int32_t width, int32_t height );

	void psd_reads_layers_groups_and_names ( check& report );

	void psd_layer_pixels_decode_from_every_packing ( check& report );

	void psd_merged_image_is_the_default ( check& report );

	void psd_sixteen_bit_grayscale_psb_and_indexed_read ( check& report );

	void psd_pictures_load_layers_by_name ( check& report );

	void psd_refuses_damaged_files_with_reasons ( check& report );

	void psd_survives_mutated_files ( check& report );

	void psd_editor_makes_characters_from_layers ( check& report );

	void psd_tests ( suite& into );

}