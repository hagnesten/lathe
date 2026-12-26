#pragma once

#include "code/compile/back/machine/machine.h"

#define ARM_X0 0
#define ARM_X1 1
#define ARM_X2 2
#define ARM_X8 8
#define ARM_X9 9
#define ARM_X10 10
#define ARM_X11 11
#define ARM_X15 15
#define ARM_X16 16
#define ARM_X17 17
#define ARM_X18 18
#define ARM_X19 19
#define ARM_X28 28
#define ARM_X29 29
#define ARM_X30 30
#define ARM_SP 31
#define ARM_V0 32
#define ARM_V8 40
#define ARM_V15 47
#define ARM_V16 48
#define ARM_V31 63
#define ARM_CC_EQ 0
#define ARM_CC_NE 1
#define ARM_CC_HS 2
#define ARM_CC_LO 3
#define ARM_CC_MI 4
#define ARM_CC_PL 5
#define ARM_CC_VS 6
#define ARM_CC_VC 7
#define ARM_CC_HI 8
#define ARM_CC_LS 9
#define ARM_CC_GE 10
#define ARM_CC_LT 11
#define ARM_CC_GT 12
#define ARM_CC_LE 13
#define ARM_CC_AL 14
#define ARM_RULES_VOLATILE 0xFFFF00FF0003FFFFull
#define ARM_RULES_SAVED 0x0000FF001FF80000ull
#define ARM_RULES_POOLED 0xFFFFFFFF1FF8FFFFull
#define ARM_RULES_HALVED 0x0000FF0000000000ull

namespace code {

	machine_rules arm_rules_of ( os::system_kind system );

	int32_t arm_rules_note_register ( int32_t reg );

}