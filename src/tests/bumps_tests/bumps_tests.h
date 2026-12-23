#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "gpu/device/device.h"

#define BUMPS_SIDE 64

namespace tests {

	struct bumps_file {

		const char* name;
		const char* says;
		bool mirrored = false;
		bool own = false;
		bool lacks = false;
		bool skinned = false;

	};

	bool bumps_dome ( const materials_case& one );

	stock::text bumps_obj ( const bumps_file& file );

	stock::text bumps_dae ( const bumps_file& file );

	stock::text bumps_usd ( const bumps_file& file );

	stock::text bumps_fbx ( const bumps_file& file );

	stock::text bumps_gltf ( const materials_case& one, const bumps_file& file );

	stock::text bumps_words ( const materials_case& one, const bumps_file& file );

	graphics::mesh_item bumps_item ( const char* file, float across );

	stock::shared < graphics::mesh_sheet > bumps_sheet ( bool mirrored );

	void bumps_judge ( check& report, gpu::device on, materials_case& one, const graphics::mesh_item& item, const char* says );

	void bumps_look ( check& report, gpu::device on );

	void bumps_rise_toward_green_on_every_mesh ( check& report );

	void bumps_rise_toward_green_on_the_graphics_card ( check& report );

	void bumps_tests ( suite& into );

}