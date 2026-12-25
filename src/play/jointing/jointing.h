#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "physics/dynamics/space/space.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"

#define JOINTING_GROUND 0xFFFFFFFFFFFFFFFFull
#define JOINTING_RECORD_BYTES 232
#define JOINTING_BLOCKS 1023

namespace play {

	struct jointing_record {

		uint64_t key = 0;
		uint64_t ends [ 2 ] = { };
		uint64_t placed = 0;
		uint64_t set = 0;
		float length = 0.0f;
		float phase = 0.0f;
		physics::joint_hold hold;
		physics::joint_memory memory;

	};

	void jointing_enter ( world::world& in, shared_space& of );

	void jointing_leave ( world::world& in, shared_space& of );

	void jointing_gather ( const world::world& in, shared_space& of );

	void jointing_read ( const world::world& in, world::entity one, bool flat, shared_joint& out );

	void jointing_read_3d ( const world::world& in, world::entity one, const uint8_t* cell, shared_joint& out );

	void jointing_read_2d ( const uint8_t* cell, shared_joint& out );

	void jointing_pull ( float hertz, float damping, float most, physics::joint_axes& out );

	void jointing_read_axes ( const world::world& in, world::entity one, shared_joint& out );

	const uint8_t* jointing_records ( const world::world& in, const shared_space& of, int32_t& count );

	bool jointing_find ( const uint8_t* records, int32_t count, uint64_t key, jointing_record& out );

	uint64_t jointing_ground_key ( stock::vector3 block );

	bool jointing_ground_named ( uint64_t key );

	stock::vector3 jointing_ground_block ( uint64_t key );

	int32_t jointing_ground ( shared_space& of, uint64_t key );

	stock::vector3 jointing_block ( const world::world& in, bool flat, const shared_joint& one, const jointing_record* kept );

	physics::joint jointing_make ( const physics::joint_definition& made, const physics::body& a, const physics::body& b );

	void jointing_put ( const world::world& in, shared_space& of, shared_joint& one, const uint8_t* records, int32_t count );

	void jointing_wake_left ( shared_space& of, const uint8_t* records, int32_t count );

	void jointing_place ( const world::world& in, bool flat, world::entity one, world::entity held, world::entity to, physics::joint_definition& made );

	void jointing_write ( world::world& in, bool flat, world::entity one, const physics::joint& link, float moved, bool broken );

	float jointing_moved ( const physics::space& in, const physics::joint& link );

}