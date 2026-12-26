#include "code/compile/back/x64/x64_rules/x64_rules.h"

code::machine_rules code::x64_rules_of ( os::system_kind system ) {

	const int32_t xmm = MACHINE_XMM0;

	if ( system == os::system_kind::LINUX )
		return {
			{ MACHINE_RDI, MACHINE_RSI, MACHINE_RDX, MACHINE_RCX, MACHINE_R8, MACHINE_R9 }, 6, 8, false, 0, 0xFFFF0FC7ull, 0x0000F028ull,
			15, { MACHINE_RAX, MACHINE_RCX, MACHINE_RDX, MACHINE_RSI, MACHINE_RDI, MACHINE_R8, MACHINE_R9, MACHINE_R10, MACHINE_R11, MACHINE_RBX, MACHINE_RBP, MACHINE_R12, MACHINE_R13, MACHINE_R14, MACHINE_R15 },
			16, { xmm, xmm + 1, xmm + 2, xmm + 3, xmm + 4, xmm + 5, xmm + 6, xmm + 7, xmm + 8, xmm + 9, xmm + 10, xmm + 11, xmm + 12, xmm + 13, xmm + 14, xmm + 15 },
			os::processor_kind::X64, MACHINE_RSP, MACHINE_RBP, MACHINE_XMM0, X64_RULES_POOLED, 0
		};

	return {
		{ MACHINE_RCX, MACHINE_RDX, MACHINE_R8, MACHINE_R9 }, 4, 4, true, 32, 0x003F0F07ull, 0xFFC0F0E8ull,
		15, { MACHINE_RAX, MACHINE_RCX, MACHINE_RDX, MACHINE_R8, MACHINE_R9, MACHINE_R10, MACHINE_R11, MACHINE_RBX, MACHINE_RSI, MACHINE_RDI, MACHINE_RBP, MACHINE_R12, MACHINE_R13, MACHINE_R14, MACHINE_R15 },
		16, { xmm, xmm + 1, xmm + 2, xmm + 3, xmm + 4, xmm + 5, xmm + 6, xmm + 7, xmm + 8, xmm + 9, xmm + 10, xmm + 11, xmm + 12, xmm + 13, xmm + 14, xmm + 15 },
		os::processor_kind::X64, MACHINE_RSP, MACHINE_RBP, MACHINE_XMM0, X64_RULES_POOLED, 0
	};

}

int32_t code::x64_rules_note_register ( int32_t reg ) {

	const int32_t order [ 8 ] = { 0, 2, 1, 3, 7, 6, 4, 5 };
	int32_t number = reg >= MACHINE_XMM0 ? reg - MACHINE_XMM0 : reg;

	return number < 8 ? order [ number ] : number;

}