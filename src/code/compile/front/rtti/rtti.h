#pragma once

#include "code/compile/front/unit/unit.h"

#define RTTI_LOCATOR_SIZE 24
#define RTTI_HIERARCHY_SIZE 16
#define RTTI_BASE_SIZE 28
#define RTTI_DESCRIPTOR_NAME 16
#define RTTI_HAS_HIERARCHY 0x40
#define RTTI_VIRTUAL 0x10
#define RTTI_PRIVATE 0x04
#define RTTI_PRIVATE_PATH 0x09
#define RTTI_AMBIGUOUS 0x02
#define RTTI_BRANCHING 1
#define RTTI_VIRTUAL_BRANCHING 2
#define RTTI_AMBIGUOUS_BASES 4
#define RTTI_LOCATOR_OFFSET 4
#define RTTI_LOCATOR_DESCRIPTOR 12
#define RTTI_LOCATOR_HIERARCHY 16
#define RTTI_LOCATOR_SELF 20
#define RTTI_HIERARCHY_COUNT 8
#define RTTI_HIERARCHY_ARRAY 12
#define RTTI_BASE_MEMBER 8
#define RTTI_BASE_VBPTR 12
#define RTTI_BASE_VBTABLE 16
#define RTTI_BASE_ATTRIBUTES 20

namespace code {

	struct rtti_class {

		int32_t record = -1;
		uint32_t flags = 0;
		int32_t contained = 0;
		int64_t displacement = 0;
		int32_t virtual_root = -1;

	};

	void rtti_put32 ( translation& t, int32_t symbol, int64_t at, int64_t value );

	void rtti_image ( translation& t, int32_t symbol, int64_t at, int32_t target );

	int32_t rtti_data ( translation& t, const stock::writer& name, const stock::writer& shown, ir_symbol_kind kind, int64_t size, bool internal, bool& fresh );

	int32_t rtti_info_table ( translation& t );

	int32_t rtti_descriptor ( translation& t, int32_t type );

	int32_t rtti_serialize ( translation& t, int32_t record_index, int32_t parent, bool virtual_edge, uint8_t access, int64_t offset, stock::list < rtti_class >& out );

	int32_t rtti_hierarchy ( translation& t, int32_t record_index );

	int32_t rtti_base ( translation& t, const rtti_class& one, int32_t holder );

	int32_t rtti_locator ( translation& t, int32_t record_index, int32_t k );

	bool rtti_polymorphic ( const translation& t, int32_t record_index );

	int32_t rtti_vfptr_address ( translation& t, int32_t address, int32_t record_index );

	int32_t rtti_image_value ( translation& t, int32_t base, int32_t address );

	int32_t rtti_dynamic_descriptor ( translation& t, int32_t vfptr_address );

	int32_t rtti_complete_object ( translation& t, int32_t vfptr_address );

	void rtti_refuse ( translation& t, const char* name, int32_t first, int32_t second );

	int32_t rtti_cast_helper ( translation& t );

	int32_t rtti_helper_entry ( ir_function& made, int32_t base, int32_t array, int32_t index );

	int32_t rtti_helper_descriptor ( ir_function& made, int32_t base, int32_t entry );

	int32_t rtti_helper_hidden ( ir_function& made, int32_t entry );

	int32_t rtti_helper_address ( ir_function& made, int32_t complete, int32_t entry );

	int32_t rtti_type_info ( translation& t, int32_t place );

	operand rtti_typeid ( translation& t );

	operand rtti_dynamic_cast ( translation& t );

}