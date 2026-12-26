#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"

#define COMMANDS_FRESH 0xFFFFFFFFu

namespace world {

	enum class command_kind : uint8_t {

		CREATE,
		PLACE,
		OPEN,
		DESTROY,
		ATTACH,
		ADD,
		REMOVE,
		SET,
		FILL,
		EMIT,
		FORGET,
		BESIDE,
		SHUT,
		BELONG

	};

	struct command {

		command_kind kind = command_kind::CREATE;
		entity target;
		entity other;
		bool stay = false;
		int32_t type = TYPES_NONE;
		int32_t data_from = 0;
		int32_t data_size = 0;
		int32_t types_from = 0;
		int32_t types_count = 0;
		int32_t field_offset = 0;
		int64_t ticks = 0;
		uint32_t system = 0;
		uint32_t chunk = 0;
		uint32_t row = 0;
		int32_t sequence = 0;

	};

	struct command_list {

		stock::list < command > commands;
		stock::list < uint8_t > data;
		stock::list < int32_t > types;
		uint32_t system = 0;
		uint32_t chunk = 0;
		uint32_t row = 0;
		uint32_t fresh = 0;
		uint64_t scene = 0;

	};

	struct command_order {

		int32_t list = 0;
		int32_t at = 0;

	};

	void commands_at ( command_list& into, uint32_t system, uint32_t chunk, uint32_t row );

	command& commands_push ( command_list& into, command_kind kind, entity target, int32_t type );

	void commands_bytes ( command_list& into, command& made, const void* bytes, int32_t size );

	entity commands_create ( command_list& into, const int32_t* types, int32_t count );

	entity commands_place ( command_list& into, uint64_t pattern );

	void commands_open ( command_list& into, int32_t scene );

	void commands_beside ( command_list& into, int32_t scene, int32_t pace );

	void commands_shut ( command_list& into, uint64_t scene );

	void commands_attach ( command_list& into, entity child, entity parent, bool stay );

	void commands_belong ( command_list& into, entity which, entity with );

	void commands_destroy ( command_list& into, entity which );

	void commands_add ( command_list& into, entity which, int32_t type, const void* bytes = nullptr, int32_t size = 0 );

	void commands_remove ( command_list& into, entity which, int32_t type );

	void commands_set ( command_list& into, entity which, int32_t type, const void* bytes, int32_t size );

	void commands_fill ( command_list& into, entity which, int32_t type, int32_t field_offset, const void* bytes, int32_t size );

	void commands_emit ( command_list& into, int32_t type, const void* bytes, int32_t size, int64_t ticks = 0, entity who = entity ( ) );

	void commands_forget ( command_list& into, int32_t type, entity who );

	bool commands_fresh ( entity which );

	entity commands_made ( const stock::list < entity >& created, entity which );

	void commands_fill_apply ( world& in, entity target, const command& one, const uint8_t* bytes );

	void commands_apply ( world& in, command_list* const* lists, int32_t count, stock::list < entity >* made = nullptr );

	void commands_join ( command_list& into, command_list& from );

	void commands_clear ( command_list& list );

}