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
#define FIGURE_JOINTS 60
#define FIGURE_HIPS 1
#define FIGURE_SPINE 2
#define FIGURE_CHEST 3
#define FIGURE_HEAD 6
#define FIGURE_ARM_L 8
#define FIGURE_FOREARM_L 9
#define FIGURE_HAND_L 10
#define FIGURE_ARM_R 27
#define FIGURE_FOREARM_R 28
#define FIGURE_HAND_R 29
#define FIGURE_THIGH_L 45
#define FIGURE_SHIN_L 46
#define FIGURE_FOOT_L 47
#define FIGURE_THIGH_R 49
#define FIGURE_SHIN_R 50
#define FIGURE_FOOT_R 51
#define FIGURE_HIP_HEIGHT 0.95f
#define FIGURE_KEYS_A_SECOND 10
#define FIGURE_LIVELY_KEYS_A_SECOND 30
#define FIGURE_WALK_SPEED 1.4f
#define FIGURE_RUN_SPEED 4.0f
#define FIGURE_WALK_LENGTH 1.0f
#define FIGURE_RUN_LENGTH 0.6f

namespace tests {

	struct figure_body {

		stock::text names [ FIGURE_JOINTS ];
		int32_t parents [ FIGURE_JOINTS ] = { };
		float offsets [ FIGURE_JOINTS ] [ 3 ] = { };
		float worlds [ FIGURE_JOINTS ] [ 3 ] = { };
		stock::list < float > positions;
		stock::list < float > normals;
		stock::list < uint8_t > joints;
		stock::list < float > weights;
		stock::list < uint16_t > indices;

	};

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

	void figure_joints ( figure_body& out );

	void figure_box ( const float* center, float half, uint8_t joint, figure_body& into );

	void figure_turn ( float x, float y, float z, float angle, float* out );

	void figure_clip ( figure_gltf& made, const char* name, float length, float forward, float side, float swing, bool lively, stock::writer& animations );

	void figure_pose_clip ( figure_gltf& made, const char* name, const int32_t* joints, const float* turns, int32_t count, stock::writer& animations );

	void figure_falling_clip ( figure_gltf& made, stock::writer& animations );

	void figure_humanoid ( stock::list < uint8_t >& file, bool lively = false );

}