#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "world/world/world.h"
#include "world/links/smoothing/smoothing.h"
#include "physics/dynamics/joints/joints.h"

#define STRANDS_PIECES_MOST 256
#define STRANDS_CUT 1u
#define STRANDS_ASLEEP 2u
#define STRANDS_FREE_LENGTH 2.0f
#define STRANDS_HALVINGS 40
#define STRANDS_PATH_FINE 16
#define STRANDS_BEND_SETTLES 0.02f
#define STRANDS_HEAD_BYTES 216
#define STRANDS_PIECE_BYTES 216

namespace play {

	struct strand_settings {

		world::entity to;
		world::entity along;
		stock::vector3 from_at;
		stock::vector3 to_at;
		float length = -1.0f;
		int32_t pieces = 16;
		float radius = 0.03f;
		float mass = 1.0f;
		float friction = 0.6f;
		float bend = 0.0f;
		float damping = 0.5f;
		float strength = 0.0f;
		float cut_at = -1.0f;
		uint32_t layer = 0;
		bool collide = true;

	};

	struct strand_head {

		uint64_t key = 0;
		uint64_t set = 0;
		uint64_t held [ 2 ] = { };
		int32_t count = 0;
		uint32_t flags = 0;
		float length = 0.0f;
		uint32_t spare [ 2 ] = { };
		stock::vector3 block;
		stock::vector3 ends [ 2 ];
		physics::joint_memory end_memory;

	};

	struct strand_piece {

		stock::vector3 position;
		stock::quaternion rotation;
		stock::vector3 velocity;
		stock::vector3 spin;
		stock::vector3 before;
		stock::quaternion turned_before;
		float sleep_time = 0.0f;
		uint32_t flags = 0;
		physics::joint_memory memory;

	};

	struct strand {

		strand_head head;
		stock::list < strand_piece > pieces;

	};

	struct strand_spot {

		stock::vector3d point;
		bool start = false;

	};

	void strands_settings ( const world::world& in, world::entity one, bool flat, strand_settings& out );

	uint64_t strands_hash ( const strand_settings& how );

	stock::vector3 strands_end ( const world::world& in, world::entity within, world::entity one, bool flat, stock::vector3 block, stock::vector3 at );

	void strands_lay ( stock::vector3 from, stock::vector3 to, float length, int32_t count, strand& out );

	bool strands_path ( const world::world& in, world::entity within, world::entity along, stock::vector3 block, stock::list < stock::vector3 >& out );

	bool strands_walk ( const stock::list < stock::vector3 >& line, float piece, int32_t count, strand* out );

	void strands_follow ( const stock::list < stock::vector3 >& line, float length, int32_t count, strand& out );

	void strands_start ( const world::world& in, world::entity one, bool flat, const strand_settings& how, strand& out );

	void strands_read ( const world::world& in, bool flat, stock::list < strand >& out );

	void strands_shown ( const world::world& in, world::entity one, bool flat, const stock::list < strand >& all, stock::list < strand_spot >& out );

	void strands_outside ( const world::world& in, world::entity one, stock::list < strand_spot >& out );

	void strands_save ( world::world& in, bool flat, const stock::list < strand >& from );

	stock::vector3 strands_half ( const strand& of );

	void strands_spots ( const strand& of, float blend, stock::list < strand_spot >& out );

}