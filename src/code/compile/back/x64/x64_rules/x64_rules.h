#pragma once

#include "code/compile/back/machine/machine.h"

#define X64_RULES_POOLED 0xFFFFFFEFull

namespace code {

	machine_rules x64_rules_of ( os::system_kind system );

	int32_t x64_rules_note_register ( int32_t reg );

}