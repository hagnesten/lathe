#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define FIGURE_ARM_RINGS 7
#define FIGURE_ARM_SIDES 8
#define FIGURE_ARM_RADIUS 0.2f
#define FIGURE_ARM_BULGE 0.1f
#define FIGURE_FLOAT 5126
#define FIGURE_UNSIGNED_BYTE 5121
#define FIGURE_UNSIGNED_SHORT 5123
#define FIGURE_GLOWING "{ \"pbrMetallicRoughness\": { \"baseColorFactor\": [ 0, 0, 0, 1 ], \"metallicFactor\": 0 }, \"emissiveFactor\": [ 1, 0, 0 ] }"

namespace tests {

	struct figure_gltf {

		stock::list < uint8_t > binary;
		stock::writer views;
		stock::writer accessors;
		int32_t view_count = 0;
		int32_t accessor_count = 0;

	};

	int32_t figure_accessor ( figure_gltf& into, const void* bytes, int32_t size, int32_t component, int32_t count, const char* type );

	void figure_finish ( figure_gltf& from, const char* rest, stock::list < uint8_t >& file );

	float figure_arm_ring ( int32_t ring );

	void figure_arm_points ( stock::list < float >& positions, stock::list < float >& normals, stock::list < uint16_t >& indices );

	void figure_arm ( const char* material, stock::list < uint8_t >& file );

	void figure_static ( const stock::list < float >& positions, const stock::list < uint16_t >& indices, const char* material, stock::list < uint8_t >& file );

}