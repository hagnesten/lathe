#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

#define SAVING_MAGIC 0x5641534Cu
#define SAVING_VERSION 1u
#define SAVING_EXTENSION ".save"
#define SAVING_SLOT_MOST 48
#define SAVING_TITLE_MOST 200
#define SAVING_PICTURE_MOST 4194304

namespace play {

	struct save_head {

		stock::text game;
		stock::text title;
		stock::text scene;
		uint64_t tick = 0;
		uint64_t written = 0;
		stock::list < uint8_t > picture;

	};

	bool saving_slot ( const stock::text& name );

	bool saving_pack ( const save_head& head, const world::world& from, stock::list < uint8_t >& out );

	bool saving_look ( const stock::list < uint8_t >& bytes, save_head& head, int64_t& body, uint64_t& seal, stock::text& why );

	bool saving_unpack ( const stock::list < uint8_t >& bytes, const stock::text& game, save_head& head, stock::list < uint8_t >& state, stock::text& why );

	bool saving_enter ( world::world& into, const stock::list < uint8_t >& state, stock::text& why );

	bool saving_leaves ( const world::type_registry& types, int32_t type );

	void saving_fresh ( world::world& into );

	void saving_fresh_cell ( world::world& into, int32_t type, uint8_t* cell );

}