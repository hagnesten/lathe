#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "physics/dynamics/bodies/bodies.h"
#include "play/probing/probing.h"
#include "play/sharing/sharing.h"

#define READOUT_SHAPES 1u
#define READOUT_ISLANDS 2u
#define READOUT_CONTACTS 4u
#define READOUT_SPEEDS 8u
#define READOUT_CENTERS 16u
#define READOUT_JOINTS 32u
#define READOUT_BOXES 64u
#define READOUT_LINES_MOST 120000
#define READOUT_FACES_MOST 4096
#define READOUT_ARROW 0.1f
#define READOUT_CROSS 0.05f
#define READOUT_HUES 12

namespace play {

	inline constexpr float readout_still [ 4 ] = { 0.6f, 0.62f, 0.66f, 0.7f };
	inline constexpr float readout_carried [ 4 ] = { 0.98f, 0.72f, 0.26f, 0.95f };
	inline constexpr float readout_awake [ 4 ] = { 0.36f, 0.86f, 0.46f, 0.95f };
	inline constexpr float readout_asleep [ 4 ] = { 0.4f, 0.5f, 0.78f, 0.8f };
	inline constexpr float readout_touch [ 4 ] = { 0.98f, 0.36f, 0.32f, 1.0f };
	inline constexpr float readout_speed [ 4 ] = { 0.36f, 0.74f, 0.98f, 0.95f };
	inline constexpr float readout_center [ 4 ] = { 0.95f, 0.9f, 0.4f, 1.0f };
	inline constexpr float readout_joined [ 4 ] = { 0.86f, 0.5f, 0.92f, 1.0f };
	inline constexpr float readout_hues [ READOUT_HUES ] [ 4 ] = {
		{ 0.9f, 0.3f, 0.3f, 1.0f }, { 0.3f, 0.7f, 0.9f, 1.0f }, { 0.95f, 0.75f, 0.25f, 1.0f }, { 0.5f, 0.4f, 0.9f, 1.0f },
		{ 0.4f, 0.85f, 0.4f, 1.0f }, { 0.9f, 0.45f, 0.75f, 1.0f }, { 0.25f, 0.85f, 0.75f, 1.0f }, { 0.95f, 0.55f, 0.25f, 1.0f },
		{ 0.55f, 0.65f, 0.95f, 1.0f }, { 0.75f, 0.9f, 0.35f, 1.0f }, { 0.75f, 0.45f, 0.95f, 1.0f }, { 0.85f, 0.7f, 0.55f, 1.0f }
	};

	struct readout_body {

		world::entity one;
		stock::vector3d center;
		physics::body_kind kind = physics::body_kind::STATIC;
		bool flat = false;
		bool asleep = false;
		float mass = 0.0f;
		float speed = 0.0f;
		float spin = 0.0f;
		float force = 0.0f;
		int32_t touching = 0;
		int32_t island = -1;

	};

	struct readout_contact {

		world::entity a;
		world::entity b;
		stock::vector3d point;
		stock::vector3 normal;
		bool flat = false;
		bool sensor = false;
		int32_t points = 0;
		float force = 0.0f;
		float rubbing = 0.0f;
		float depth = 0.0f;

	};

	struct readout_joint {

		world::entity one;
		world::entity a;
		world::entity b;
		bool flat = false;
		bool broken = false;
		float force = 0.0f;
		float torque = 0.0f;
		float used = -1.0f;

	};

	struct readout {

		stock::list < readout_body > bodies;
		stock::list < readout_contact > contacts;
		stock::list < readout_joint > joints;
		int32_t awake = 0;
		int32_t asleep = 0;
		int32_t still = 0;
		int32_t islands = 0;
		int32_t pairs = 0;

	};

	struct readout_line {

		stock::vector3d from;
		stock::vector3d to;
		const float* color = nullptr;

	};

	void readout_take ( world::world& in, double step, readout& out );

	void readout_take_space ( world::world& in, bool flat, double step, readout& out );

	void readout_rooms ( const world::world& in, const shared_space& of, stock::list < probing_room >& out );

	float readout_rate ( const physics::space& space, double step );

	void readout_contacts ( const world::world& in, const shared_space& of, stock::list < physics::contact >& out );

	void readout_islands ( const physics::space& space, const stock::list < physics::contact >& contacts, stock::list < int32_t >& out );

	void readout_join ( stock::list < int32_t >& roots, int32_t a, int32_t b );

	int32_t readout_root ( stock::list < int32_t >& roots, int32_t at );

	probing_room readout_near ( const probing_room& room, stock::vector3 block );

	stock::vector3d readout_there ( const probing_room& room, stock::vector3 point );

	world::entity readout_owner ( const shared_space& of, int32_t body );

	const float* readout_color ( const physics::body& one, int32_t island, bool islands );

	void readout_lines ( world::world& in, bool flat, double step, uint32_t shown, stock::list < readout_line >& out );

	void readout_shape_lines ( const physics::space& space, const physics::body& one, const probing_room& room, stock::list < stock::vector3d >& out );

	void readout_arrow ( const probing_room& room, stock::vector3 from, stock::vector3 way, bool flat, stock::list < stock::vector3d >& out );

	void readout_cross ( const probing_room& room, stock::vector3 at, float size, bool flat, stock::list < stock::vector3d >& out );

	void readout_box ( const probing_room& room, const physics::bounds& box, bool flat, stock::list < stock::vector3d >& out );

	float readout_length ( float force );

}