#include "code/compile/back/arm64/arm_rules/arm_rules.h"

code::machine_rules code::arm_rules_of ( os::system_kind ) {

	machine_rules made = { { 0, 1, 2, 3, 4, 5, 6, 7 }, 8, 8, false, 0, ARM_RULES_VOLATILE, ARM_RULES_SAVED };

	for ( int32_t i = 0; i < 8; i++ )
		made.integer_pool [ made.integer_pool_count++ ] = ARM_X8 + i;

	for ( int32_t i = 7; i >= 0; i-- )
		made.integer_pool [ made.integer_pool_count++ ] = i;

	for ( int32_t reg = ARM_X19; reg <= ARM_X28; reg++ )
		made.integer_pool [ made.integer_pool_count++ ] = reg;

	for ( int32_t reg = ARM_V16; reg <= ARM_V31; reg++ )
		made.float_pool [ made.float_pool_count++ ] = reg;

	for ( int32_t reg = ARM_V8 - 1; reg >= ARM_V0; reg-- )
		made.float_pool [ made.float_pool_count++ ] = reg;

	for ( int32_t reg = ARM_V8; reg <= ARM_V15; reg++ )
		made.float_pool [ made.float_pool_count++ ] = reg;

	made.processor = os::processor_kind::ARM64;
	made.stack = ARM_SP;
	made.frame = ARM_X29;
	made.first_float = ARM_V0;
	made.pooled = ARM_RULES_POOLED;
	made.halved = ARM_RULES_HALVED;

	return made;

}

int32_t code::arm_rules_note_register ( int32_t reg ) {

	return reg >= ARM_V0 ? reg - ARM_V0 + 64 : reg;

}