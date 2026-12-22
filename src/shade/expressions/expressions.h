#pragma once

#include "stock/essentials/integers/integers.h"
#include "shade/checker/checker.h"

namespace shade {

	bool types_same ( const type* a, const type* b );

	const type* check_expression ( checker& state, node*& slot );

	bool convert_to ( checker& state, node*& slot, const type* wanted, bool arithmetic );

	node* convert_node ( checker& state, node* from, const type* to );

	node* value_node ( checker& state, const type* of, uint32_t bits, spot where );

	bool node_known ( const node* of, uint32_t& bits );

	bool is_lvalue ( const node* of );

	bool lvalue_check ( checker& state, node* of );

	const type* unify_numbers ( checker& state, node*& left, node*& right, spot where, const char* what );

	const type* check_binary ( checker& state, node*& slot );

	const type* binary_result ( checker& state, node* made, const type* a, const type* b );

	const type* comparison_result ( checker& state, node* made );

	const type* matrix_product ( checker& state, node* made, const type* a, const type* b );

	const type* shift_result ( checker& state, node* made, const type* a, const type* b );

	void fold_node ( checker& state, node*& slot );

	const type* check_unary ( checker& state, node*& slot );

	const type* check_assign ( checker& state, node*& slot );

	const type* check_step ( checker& state, node*& slot );

	const type* check_choose ( checker& state, node*& slot );

	const type* check_name ( checker& state, node*& slot );

	const type* check_member ( checker& state, node*& slot );

	const type* check_index ( checker& state, node*& slot );

	const type* check_call ( checker& state, node*& slot );

	const type* check_construct ( checker& state, node*& slot, const type* made_type );

	bool construct_scalar ( checker& state, node*& slot, int32_t count );

	bool construct_vector ( checker& state, node*& slot, int32_t count );

	bool construct_matrix ( checker& state, node* made, int32_t count );

	bool construct_structure ( checker& state, node* made, int32_t count );

	const type* check_invoke ( checker& state, node*& slot );

	const type* check_list ( checker& state, node*& slot, const type* wanted );

	bool fold_binary ( token_kind operation, uint32_t a, uint32_t b, scalar of, uint32_t& out );

	bool fold_convert ( uint32_t bits, scalar from, scalar to, uint32_t& out );

	float bits_float ( uint32_t bits );

	uint32_t float_bits_of ( float value );

	int32_t swizzle_lane ( char letter, int32_t& set );

}