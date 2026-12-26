#pragma once

#include "stock/essentials/integers/integers.h"
#include "shade/spirv/emit/emit.h"

namespace shade {

	void emit_label ( emitter& out, uint32_t id );

	void emit_branch ( emitter& out, uint32_t target );

	void emit_statement ( emitter& out, node* statement );

	uint32_t emit_value ( emitter& out, node* of );

	uint32_t emit_inside ( emitter& out, uint32_t buffer, uint32_t at, const type* of );

	uint32_t emit_pointer_to ( emitter& out, node* of, uint32_t& storage );

	void emit_store_to ( emitter& out, node* target, uint32_t value );

	uint32_t emit_load ( emitter& out, const type* of, uint32_t pointer );

	uint32_t emit_load_place ( emitter& out, const type* of, uint32_t pointer, uint32_t storage );

	int32_t emit_layout_of ( uint32_t storage );

	uint32_t emit_column_part ( emitter& out, uint32_t matrix, int32_t column, int32_t row );

	uint32_t emit_temporary ( emitter& out, const type* of );

	uint32_t emit_convert ( emitter& out, node* made );

	uint32_t emit_change ( emitter& out, const type* from, const type* to, uint32_t value );

	int32_t emit_scalars_of ( emitter& out, node* item, uint32_t* into, int32_t room );

	uint32_t emit_composite ( emitter& out, const type* of, const uint32_t* parts, int32_t count );

	uint32_t emit_construct ( emitter& out, node* made );

	uint32_t emit_binary ( emitter& out, node* made );

	uint32_t emit_arithmetic ( emitter& out, token_kind operation, const type* of, uint32_t a, uint32_t b );

	uint32_t emit_logic ( emitter& out, node* made );

	uint32_t emit_choose ( emitter& out, node* made );

	uint32_t emit_unary ( emitter& out, node* made );

	uint32_t emit_assign ( emitter& out, node* made );

	uint32_t emit_step ( emitter& out, node* made );

	uint32_t emit_invoke ( emitter& out, node* made );

	uint32_t emit_intrinsic ( emitter& out, node* made );

	uint32_t emit_extended ( emitter& out, const type* of, uint32_t instruction, uint32_t a, uint32_t b, uint32_t c );

	uint32_t emit_texture_call ( emitter& out, node* made );

	uint32_t emit_ray_call ( emitter& out, node* made );

	uint32_t emit_list ( emitter& out, node* made, const type* of );

	uint32_t emit_list_value ( emitter& out, node* made, const type* of );

	uint32_t emit_operation ( emitter& out, uint32_t code, uint32_t type_id, uint32_t a, uint32_t b );

}