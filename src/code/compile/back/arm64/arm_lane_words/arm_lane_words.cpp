#include "code/compile/back/arm64/arm_lane_words/arm_lane_words.h"
#include "stock/essentials/bits/bits.h"

constinit const code::arm_lane_words_form code::arm_lane_words_forms [ ARM_LANE_WORDS_FORM_COUNT ] = {

	{ "add", arm_lane_words_shape::SAME, 0x0E208400u, ARM_LANE_WORDS_LONG },
	{ "sub", arm_lane_words_shape::SAME, 0x2E208400u, ARM_LANE_WORDS_LONG },
	{ "mul", arm_lane_words_shape::SAME, 0x0E209C00u },
	{ "mla", arm_lane_words_shape::SAME, 0x0E209400u },
	{ "mls", arm_lane_words_shape::SAME, 0x2E209400u },
	{ "pmul", arm_lane_words_shape::SAME, 0x2E209C00u },
	{ "addp", arm_lane_words_shape::SAME, 0x0E20BC00u },
	{ "cmtst", arm_lane_words_shape::SAME, 0x0E208C00u, ARM_LANE_WORDS_LONG },
	{ "cmhi", arm_lane_words_shape::SAME, 0x2E203400u, ARM_LANE_WORDS_LONG },
	{ "cmhs", arm_lane_words_shape::SAME, 0x2E203C00u, ARM_LANE_WORDS_LONG },
	{ "cmeq", arm_lane_words_shape::SAME_OR_ZERO, 0x2E208C00u, 0x0E209800u },
	{ "cmgt", arm_lane_words_shape::SAME_OR_ZERO, 0x0E203400u, 0x0E208800u },
	{ "cmge", arm_lane_words_shape::SAME_OR_ZERO, 0x0E203C00u, 0x2E208800u },
	{ "cmle", arm_lane_words_shape::SAME_ZERO, 0, 0x2E209800u },
	{ "cmlt", arm_lane_words_shape::SAME_ZERO, 0, 0x0E20A800u },
	{ "smax", arm_lane_words_shape::SAME, 0x0E206400u },
	{ "smin", arm_lane_words_shape::SAME, 0x0E206C00u },
	{ "umax", arm_lane_words_shape::SAME, 0x2E206400u },
	{ "umin", arm_lane_words_shape::SAME, 0x2E206C00u },
	{ "smaxp", arm_lane_words_shape::SAME, 0x0E20A400u },
	{ "sminp", arm_lane_words_shape::SAME, 0x0E20AC00u },
	{ "umaxp", arm_lane_words_shape::SAME, 0x2E20A400u },
	{ "uminp", arm_lane_words_shape::SAME, 0x2E20AC00u },
	{ "sabd", arm_lane_words_shape::SAME, 0x0E207400u },
	{ "uabd", arm_lane_words_shape::SAME, 0x2E207400u },
	{ "saba", arm_lane_words_shape::SAME, 0x0E207C00u },
	{ "uaba", arm_lane_words_shape::SAME, 0x2E207C00u },
	{ "sshl", arm_lane_words_shape::SAME, 0x0E204400u, ARM_LANE_WORDS_LONG },
	{ "ushl", arm_lane_words_shape::SAME, 0x2E204400u, ARM_LANE_WORDS_LONG },
	{ "srshl", arm_lane_words_shape::SAME, 0x0E205400u, ARM_LANE_WORDS_LONG },
	{ "urshl", arm_lane_words_shape::SAME, 0x2E205400u, ARM_LANE_WORDS_LONG },
	{ "sqadd", arm_lane_words_shape::SAME, 0x0E200C00u, ARM_LANE_WORDS_ANY },
	{ "uqadd", arm_lane_words_shape::SAME, 0x2E200C00u, ARM_LANE_WORDS_ANY },
	{ "sqsub", arm_lane_words_shape::SAME, 0x0E202C00u, ARM_LANE_WORDS_ANY },
	{ "uqsub", arm_lane_words_shape::SAME, 0x2E202C00u, ARM_LANE_WORDS_ANY },
	{ "shadd", arm_lane_words_shape::SAME, 0x0E200400u },
	{ "uhadd", arm_lane_words_shape::SAME, 0x2E200400u },
	{ "srhadd", arm_lane_words_shape::SAME, 0x0E201400u },
	{ "urhadd", arm_lane_words_shape::SAME, 0x2E201400u },
	{ "shsub", arm_lane_words_shape::SAME, 0x0E202400u },
	{ "uhsub", arm_lane_words_shape::SAME, 0x2E202400u },
	{ "sqdmulh", arm_lane_words_shape::SAME, 0x0E20B400u, ARM_LANE_WORDS_MIDDLE },
	{ "sqrdmulh", arm_lane_words_shape::SAME, 0x2E20B400u, ARM_LANE_WORDS_MIDDLE },
	{ "and", arm_lane_words_shape::BITS, 0x0E201C00u },
	{ "bic", arm_lane_words_shape::BITS, 0x0E601C00u },
	{ "orr", arm_lane_words_shape::BITS, 0x0EA01C00u },
	{ "orn", arm_lane_words_shape::BITS, 0x0EE01C00u },
	{ "eor", arm_lane_words_shape::BITS, 0x2E201C00u },
	{ "bsl", arm_lane_words_shape::BITS, 0x2E601C00u },
	{ "bit", arm_lane_words_shape::BITS, 0x2EA01C00u },
	{ "bif", arm_lane_words_shape::BITS, 0x2EE01C00u },
	{ "fadd", arm_lane_words_shape::REAL, 0x0E20D400u, 0x1E202800u },
	{ "fsub", arm_lane_words_shape::REAL, 0x0EA0D400u, 0x1E203800u },
	{ "fmul", arm_lane_words_shape::REAL, 0x2E20DC00u, 0x1E200800u },
	{ "fdiv", arm_lane_words_shape::REAL, 0x2E20FC00u, 0x1E201800u },
	{ "fmax", arm_lane_words_shape::REAL, 0x0E20F400u, 0x1E204800u },
	{ "fmin", arm_lane_words_shape::REAL, 0x0EA0F400u, 0x1E205800u },
	{ "fmaxnm", arm_lane_words_shape::REAL, 0x0E20C400u, 0x1E206800u },
	{ "fminnm", arm_lane_words_shape::REAL, 0x0EA0C400u, 0x1E207800u },
	{ "fnmul", arm_lane_words_shape::REAL, 0, 0x1E208800u },
	{ "fmla", arm_lane_words_shape::REAL, 0x0E20CC00u },
	{ "fmls", arm_lane_words_shape::REAL, 0x0EA0CC00u },
	{ "faddp", arm_lane_words_shape::REAL, 0x2E20D400u },
	{ "fmaxp", arm_lane_words_shape::REAL, 0x2E20F400u },
	{ "fminp", arm_lane_words_shape::REAL, 0x2EA0F400u },
	{ "fabd", arm_lane_words_shape::REAL, 0x2EA0D400u, ARM_LANE_WORDS_ANY },
	{ "fcmeq", arm_lane_words_shape::REAL, 0x0E20E400u, ARM_LANE_WORDS_ANY },
	{ "fcmge", arm_lane_words_shape::REAL, 0x2E20E400u, ARM_LANE_WORDS_ANY },
	{ "fcmgt", arm_lane_words_shape::REAL, 0x2EA0E400u, ARM_LANE_WORDS_ANY },
	{ "frecps", arm_lane_words_shape::REAL, 0x0E20FC00u, ARM_LANE_WORDS_ANY },
	{ "frsqrts", arm_lane_words_shape::REAL, 0x0EA0FC00u, ARM_LANE_WORDS_ANY },
	{ "zip1", arm_lane_words_shape::SAME, 0x0E003800u },
	{ "zip2", arm_lane_words_shape::SAME, 0x0E007800u },
	{ "uzp1", arm_lane_words_shape::SAME, 0x0E001800u },
	{ "uzp2", arm_lane_words_shape::SAME, 0x0E005800u },
	{ "trn1", arm_lane_words_shape::SAME, 0x0E002800u },
	{ "trn2", arm_lane_words_shape::SAME, 0x0E006800u },
	{ "smull", arm_lane_words_shape::LONG, 0x0E20C000u },
	{ "umull", arm_lane_words_shape::LONG, 0x2E20C000u },
	{ "smlal", arm_lane_words_shape::LONG, 0x0E208000u },
	{ "umlal", arm_lane_words_shape::LONG, 0x2E208000u },
	{ "smlsl", arm_lane_words_shape::LONG, 0x0E20A000u },
	{ "umlsl", arm_lane_words_shape::LONG, 0x2E20A000u },
	{ "saddl", arm_lane_words_shape::LONG, 0x0E200000u },
	{ "uaddl", arm_lane_words_shape::LONG, 0x2E200000u },
	{ "ssubl", arm_lane_words_shape::LONG, 0x0E202000u },
	{ "usubl", arm_lane_words_shape::LONG, 0x2E202000u },
	{ "sabdl", arm_lane_words_shape::LONG, 0x0E207000u },
	{ "uabdl", arm_lane_words_shape::LONG, 0x2E207000u },
	{ "pmull", arm_lane_words_shape::LONG, 0x0E20E000u },
	{ "saddw", arm_lane_words_shape::LONG, 0x0E201000u },
	{ "uaddw", arm_lane_words_shape::LONG, 0x2E201000u },
	{ "addhn", arm_lane_words_shape::NARROW, 0x0E204000u },
	{ "subhn", arm_lane_words_shape::NARROW, 0x0E206000u },
	{ "raddhn", arm_lane_words_shape::NARROW, 0x2E204000u },
	{ "rsubhn", arm_lane_words_shape::NARROW, 0x2E206000u },
	{ "xtn", arm_lane_words_shape::NARROW_ONE, 0x0E212800u },
	{ "sqxtn", arm_lane_words_shape::NARROW_ONE, 0x0E214800u, ARM_LANE_WORDS_ANY },
	{ "uqxtn", arm_lane_words_shape::NARROW_ONE, 0x2E214800u, ARM_LANE_WORDS_ANY },
	{ "sqxtun", arm_lane_words_shape::NARROW_ONE, 0x2E212800u, ARM_LANE_WORDS_ANY },
	{ "rev64", arm_lane_words_shape::ONE, 0x0E200800u },
	{ "rev32", arm_lane_words_shape::ONE, 0x2E200800u },
	{ "rev16", arm_lane_words_shape::ONE, 0x0E201800u },
	{ "cnt", arm_lane_words_shape::ONE, 0x0E205800u },
	{ "not", arm_lane_words_shape::ONE, 0x2E205800u },
	{ "mvn", arm_lane_words_shape::ONE, 0x2E205800u },
	{ "rbit", arm_lane_words_shape::ONE_BITS, 0x2E605800u },
	{ "cls", arm_lane_words_shape::ONE, 0x0E204800u },
	{ "clz", arm_lane_words_shape::ONE, 0x2E204800u },
	{ "abs", arm_lane_words_shape::ONE, 0x0E20B800u, ARM_LANE_WORDS_LONG },
	{ "neg", arm_lane_words_shape::ONE, 0x2E20B800u, ARM_LANE_WORDS_LONG },
	{ "saddlp", arm_lane_words_shape::ONE_WIDER, 0x0E202800u },
	{ "uaddlp", arm_lane_words_shape::ONE_WIDER, 0x2E202800u },
	{ "sadalp", arm_lane_words_shape::ONE_WIDER, 0x0E206800u },
	{ "uadalp", arm_lane_words_shape::ONE_WIDER, 0x2E206800u },
	{ "addv", arm_lane_words_shape::ACROSS, 0x0E31B800u },
	{ "saddlv", arm_lane_words_shape::ACROSS, 0x0E303800u },
	{ "uaddlv", arm_lane_words_shape::ACROSS, 0x2E303800u },
	{ "smaxv", arm_lane_words_shape::ACROSS, 0x0E30A800u },
	{ "sminv", arm_lane_words_shape::ACROSS, 0x0E31A800u },
	{ "umaxv", arm_lane_words_shape::ACROSS, 0x2E30A800u },
	{ "uminv", arm_lane_words_shape::ACROSS, 0x2E31A800u },
	{ "fabs", arm_lane_words_shape::REAL_ONE, 0x0EA0F800u, 0x1E20C000u },
	{ "fneg", arm_lane_words_shape::REAL_ONE, 0x2EA0F800u, 0x1E214000u },
	{ "fsqrt", arm_lane_words_shape::REAL_ONE, 0x2EA1F800u, 0x1E21C000u },
	{ "frintn", arm_lane_words_shape::REAL_ONE, 0x0E218800u, 0x1E244000u },
	{ "frintm", arm_lane_words_shape::REAL_ONE, 0x0E219800u, 0x1E254000u },
	{ "frintp", arm_lane_words_shape::REAL_ONE, 0x0EA18800u, 0x1E24C000u },
	{ "frintz", arm_lane_words_shape::REAL_ONE, 0x0EA19800u, 0x1E25C000u },
	{ "frinta", arm_lane_words_shape::REAL_ONE, 0x2E218800u, 0x1E264000u },
	{ "frintx", arm_lane_words_shape::REAL_ONE, 0x2E219800u, 0x1E274000u },
	{ "frinti", arm_lane_words_shape::REAL_ONE, 0x2EA19800u, 0x1E27C000u },
	{ "frecpe", arm_lane_words_shape::REAL_ONE, 0x0EA1D800u, ARM_LANE_WORDS_ANY },
	{ "frsqrte", arm_lane_words_shape::REAL_ONE, 0x2EA1D800u, ARM_LANE_WORDS_ANY },
	{ "fcvtns", arm_lane_words_shape::CONVERT, 0x0E21A800u, 0x1E200000u },
	{ "fcvtnu", arm_lane_words_shape::CONVERT, 0x2E21A800u, 0x1E210000u },
	{ "fcvtas", arm_lane_words_shape::CONVERT, 0x0E21C800u, 0x1E240000u },
	{ "fcvtau", arm_lane_words_shape::CONVERT, 0x2E21C800u, 0x1E250000u },
	{ "fcvtps", arm_lane_words_shape::CONVERT, 0x0EA1A800u, 0x1E280000u },
	{ "fcvtpu", arm_lane_words_shape::CONVERT, 0x2EA1A800u, 0x1E290000u },
	{ "fcvtms", arm_lane_words_shape::CONVERT, 0x0E21B800u, 0x1E300000u },
	{ "fcvtmu", arm_lane_words_shape::CONVERT, 0x2E21B800u, 0x1E310000u },
	{ "fcvtzs", arm_lane_words_shape::CONVERT, 0x0EA1B800u, 0x1E380000u },
	{ "fcvtzu", arm_lane_words_shape::CONVERT, 0x2EA1B800u, 0x1E390000u },
	{ "scvtf", arm_lane_words_shape::CONVERT, 0x0E21D800u, 0x1E220000u },
	{ "ucvtf", arm_lane_words_shape::CONVERT, 0x2E21D800u, 0x1E230000u },
	{ "fcvt", arm_lane_words_shape::RESIZE, 0x1E224000u },
	{ "fcvtn", arm_lane_words_shape::REAL_NARROW, 0x0E216800u },
	{ "fcvtl", arm_lane_words_shape::REAL_WIDEN, 0x0E217800u },
	{ "fcmp", arm_lane_words_shape::REAL_COMPARE, 0x1E202000u },
	{ "fcmpe", arm_lane_words_shape::REAL_COMPARE, 0x1E202010u },
	{ "fcsel", arm_lane_words_shape::REAL_CHOOSE, 0x1E200C00u },
	{ "fmadd", arm_lane_words_shape::REAL_FOUR, 0x1F000000u },
	{ "fmsub", arm_lane_words_shape::REAL_FOUR, 0x1F008000u },
	{ "fnmadd", arm_lane_words_shape::REAL_FOUR, 0x1F200000u },
	{ "fnmsub", arm_lane_words_shape::REAL_FOUR, 0x1F208000u },
	{ "fmov", arm_lane_words_shape::REAL_MOVE, 0x1E204000u },
	{ "sshr", arm_lane_words_shape::SHIFT_RIGHT, 0x0F000400u },
	{ "ushr", arm_lane_words_shape::SHIFT_RIGHT, 0x2F000400u },
	{ "ssra", arm_lane_words_shape::SHIFT_RIGHT, 0x0F001400u },
	{ "usra", arm_lane_words_shape::SHIFT_RIGHT, 0x2F001400u },
	{ "srshr", arm_lane_words_shape::SHIFT_RIGHT, 0x0F002400u },
	{ "urshr", arm_lane_words_shape::SHIFT_RIGHT, 0x2F002400u },
	{ "sri", arm_lane_words_shape::SHIFT_RIGHT, 0x2F004400u },
	{ "shl", arm_lane_words_shape::SHIFT_LEFT, 0x0F005400u },
	{ "sli", arm_lane_words_shape::SHIFT_LEFT, 0x2F005400u },
	{ "sshll", arm_lane_words_shape::SHIFT_WIDEN, 0x0F00A400u },
	{ "ushll", arm_lane_words_shape::SHIFT_WIDEN, 0x2F00A400u },
	{ "sxtl", arm_lane_words_shape::SHIFT_WIDEN, 0x0F00A400u },
	{ "uxtl", arm_lane_words_shape::SHIFT_WIDEN, 0x2F00A400u },
	{ "shrn", arm_lane_words_shape::SHIFT_NARROW, 0x0F008400u },
	{ "rshrn", arm_lane_words_shape::SHIFT_NARROW, 0x0F008C00u },
	{ "ext", arm_lane_words_shape::JOIN, 0x2E000000u },
	{ "tbl", arm_lane_words_shape::LOOK, 0x0E000000u },
	{ "tbx", arm_lane_words_shape::LOOK, 0x0E001000u },
	{ "dup", arm_lane_words_shape::SPREAD, 0x0E000400u },
	{ "ins", arm_lane_words_shape::PUT, 0x4E001C00u },
	{ "mov", arm_lane_words_shape::MOVE, 0 },
	{ "umov", arm_lane_words_shape::TAKE, 0x0E003C00u },
	{ "smov", arm_lane_words_shape::TAKE, 0x0E002C00u },
	{ "movi", arm_lane_words_shape::NUMBER, 0x0F000400u },
	{ "mvni", arm_lane_words_shape::NUMBER, 0x2F000400u },
	{ "aese", arm_lane_words_shape::FIXED_TWO, 0x4E284800u },
	{ "aesd", arm_lane_words_shape::FIXED_TWO, 0x4E285800u },
	{ "aesmc", arm_lane_words_shape::FIXED_TWO, 0x4E286800u },
	{ "aesimc", arm_lane_words_shape::FIXED_TWO, 0x4E287800u },
	{ "sha1h", arm_lane_words_shape::FIXED_TWO, 0x5E280800u },
	{ "sha1su1", arm_lane_words_shape::FIXED_TWO, 0x5E281800u },
	{ "sha256su0", arm_lane_words_shape::FIXED_TWO, 0x5E282800u },
	{ "sha1c", arm_lane_words_shape::FIXED_THREE, 0x5E000000u },
	{ "sha1p", arm_lane_words_shape::FIXED_THREE, 0x5E001000u },
	{ "sha1m", arm_lane_words_shape::FIXED_THREE, 0x5E002000u },
	{ "sha1su0", arm_lane_words_shape::FIXED_THREE, 0x5E003000u },
	{ "sha256h", arm_lane_words_shape::FIXED_THREE, 0x5E004000u },
	{ "sha256h2", arm_lane_words_shape::FIXED_THREE, 0x5E005000u },
	{ "sha256su1", arm_lane_words_shape::FIXED_THREE, 0x5E006000u },
	{ "ld1", arm_lane_words_shape::BLOCK, 0x0C400000u, 1 },
	{ "ld2", arm_lane_words_shape::BLOCK, 0x0C400000u, 2 },
	{ "ld3", arm_lane_words_shape::BLOCK, 0x0C400000u, 3 },
	{ "ld4", arm_lane_words_shape::BLOCK, 0x0C400000u, 4 },
	{ "st1", arm_lane_words_shape::BLOCK, 0x0C000000u, 1 },
	{ "st2", arm_lane_words_shape::BLOCK, 0x0C000000u, 2 },
	{ "st3", arm_lane_words_shape::BLOCK, 0x0C000000u, 3 },
	{ "st4", arm_lane_words_shape::BLOCK, 0x0C000000u, 4 },
	{ "ld1r", arm_lane_words_shape::BLOCK_SPREAD, 0x0D40C000u, 1 },
	{ "sqshl", arm_lane_words_shape::SAME, 0x0E204C00u, ARM_LANE_WORDS_ANY },
	{ "uqshl", arm_lane_words_shape::SAME, 0x2E204C00u, ARM_LANE_WORDS_ANY },
	{ "sqrshl", arm_lane_words_shape::SAME, 0x0E205C00u, ARM_LANE_WORDS_ANY },
	{ "uqrshl", arm_lane_words_shape::SAME, 0x2E205C00u, ARM_LANE_WORDS_ANY },
	{ "sqrdmlah", arm_lane_words_shape::SAME, 0x2E008400u, ARM_LANE_WORDS_MIDDLE },
	{ "sqrdmlsh", arm_lane_words_shape::SAME, 0x2E008C00u, ARM_LANE_WORDS_MIDDLE },
	{ "facge", arm_lane_words_shape::REAL, 0x2E20EC00u, ARM_LANE_WORDS_ANY },
	{ "facgt", arm_lane_words_shape::REAL, 0x2EA0EC00u, ARM_LANE_WORDS_ANY },
	{ "fmulx", arm_lane_words_shape::REAL, 0x0E20DC00u, ARM_LANE_WORDS_ANY },
	{ "fmaxnmp", arm_lane_words_shape::REAL, 0x2E20C400u },
	{ "fminnmp", arm_lane_words_shape::REAL, 0x2EA0C400u },
	{ "faddp", arm_lane_words_shape::REAL_ACROSS, 0x7E30D800u },
	{ "fmaxp", arm_lane_words_shape::REAL_ACROSS, 0x7E30F800u },
	{ "fminp", arm_lane_words_shape::REAL_ACROSS, 0x7EB0F800u },
	{ "fmaxnmp", arm_lane_words_shape::REAL_ACROSS, 0x7E30C800u },
	{ "fminnmp", arm_lane_words_shape::REAL_ACROSS, 0x7EB0C800u },
	{ "fmaxv", arm_lane_words_shape::REAL_ACROSS, 0x2E30F800u },
	{ "fminv", arm_lane_words_shape::REAL_ACROSS, 0x2EB0F800u },
	{ "fmaxnmv", arm_lane_words_shape::REAL_ACROSS, 0x2E30C800u },
	{ "fminnmv", arm_lane_words_shape::REAL_ACROSS, 0x2EB0C800u },
	{ "frecpx", arm_lane_words_shape::REAL_ONE, 0x0EA1F800u, ARM_LANE_WORDS_ANY },
	{ "fcmeq", arm_lane_words_shape::REAL_ZERO, 0x0EA0D800u },
	{ "fcmgt", arm_lane_words_shape::REAL_ZERO, 0x0EA0C800u },
	{ "fcmge", arm_lane_words_shape::REAL_ZERO, 0x2EA0C800u },
	{ "fcmle", arm_lane_words_shape::REAL_ZERO, 0x2EA0D800u },
	{ "fcmlt", arm_lane_words_shape::REAL_ZERO, 0x0EA0E800u },
	{ "sqabs", arm_lane_words_shape::ONE, 0x0E207800u, ARM_LANE_WORDS_ANY },
	{ "sqneg", arm_lane_words_shape::ONE, 0x2E207800u, ARM_LANE_WORDS_ANY },
	{ "suqadd", arm_lane_words_shape::ONE, 0x0E203800u, ARM_LANE_WORDS_ANY },
	{ "usqadd", arm_lane_words_shape::ONE, 0x2E203800u, ARM_LANE_WORDS_ANY },
	{ "urecpe", arm_lane_words_shape::ONE_BITS, 0x0EA1C800u },
	{ "ursqrte", arm_lane_words_shape::ONE_BITS, 0x2EA1C800u },
	{ "fcvtxn", arm_lane_words_shape::REAL_NARROW, 0x2E216800u, ARM_LANE_WORDS_ANY },
	{ "sqdmull", arm_lane_words_shape::LONG, 0x0E20D000u, ARM_LANE_WORDS_ANY },
	{ "sqdmlal", arm_lane_words_shape::LONG, 0x0E209000u, ARM_LANE_WORDS_ANY },
	{ "sqdmlsl", arm_lane_words_shape::LONG, 0x0E20B000u, ARM_LANE_WORDS_ANY },
	{ "ssubw", arm_lane_words_shape::LONG, 0x0E203000u },
	{ "usubw", arm_lane_words_shape::LONG, 0x2E203000u },
	{ "sabal", arm_lane_words_shape::LONG, 0x0E205000u },
	{ "uabal", arm_lane_words_shape::LONG, 0x2E205000u },
	{ "sqshl", arm_lane_words_shape::SHIFT_LEFT, 0x0F007400u, ARM_LANE_WORDS_ANY },
	{ "uqshl", arm_lane_words_shape::SHIFT_LEFT, 0x2F007400u, ARM_LANE_WORDS_ANY },
	{ "sqshlu", arm_lane_words_shape::SHIFT_LEFT, 0x2F006400u, ARM_LANE_WORDS_ANY },
	{ "srsra", arm_lane_words_shape::SHIFT_RIGHT, 0x0F003400u },
	{ "ursra", arm_lane_words_shape::SHIFT_RIGHT, 0x2F003400u },
	{ "sqshrn", arm_lane_words_shape::SHIFT_NARROW, 0x0F009400u, ARM_LANE_WORDS_ANY },
	{ "uqshrn", arm_lane_words_shape::SHIFT_NARROW, 0x2F009400u, ARM_LANE_WORDS_ANY },
	{ "sqrshrn", arm_lane_words_shape::SHIFT_NARROW, 0x0F009C00u, ARM_LANE_WORDS_ANY },
	{ "uqrshrn", arm_lane_words_shape::SHIFT_NARROW, 0x2F009C00u, ARM_LANE_WORDS_ANY },
	{ "sqshrun", arm_lane_words_shape::SHIFT_NARROW, 0x2F008400u, ARM_LANE_WORDS_ANY },
	{ "sqrshrun", arm_lane_words_shape::SHIFT_NARROW, 0x2F008C00u, ARM_LANE_WORDS_ANY },
	{ "scvtf", arm_lane_words_shape::SHIFT_RIGHT, 0x0F00E400u, ARM_LANE_WORDS_ANY },
	{ "ucvtf", arm_lane_words_shape::SHIFT_RIGHT, 0x2F00E400u, ARM_LANE_WORDS_ANY },
	{ "fcvtzs", arm_lane_words_shape::SHIFT_RIGHT, 0x0F00FC00u, ARM_LANE_WORDS_ANY },
	{ "fcvtzu", arm_lane_words_shape::SHIFT_RIGHT, 0x2F00FC00u, ARM_LANE_WORDS_ANY },
	{ "sdot", arm_lane_words_shape::DOT, 0x0E809400u },
	{ "udot", arm_lane_words_shape::DOT, 0x2E809400u },
	{ "usdot", arm_lane_words_shape::DOT, 0x0E809C00u },
	{ "mul", arm_lane_words_shape::BY_LANE, 0x0F008000u },
	{ "mla", arm_lane_words_shape::BY_LANE, 0x2F000000u },
	{ "mls", arm_lane_words_shape::BY_LANE, 0x2F004000u },
	{ "sqdmulh", arm_lane_words_shape::BY_LANE, 0x0F00C000u },
	{ "sqrdmulh", arm_lane_words_shape::BY_LANE, 0x0F00D000u },
	{ "sqrdmlah", arm_lane_words_shape::BY_LANE, 0x2F00D000u },
	{ "sqrdmlsh", arm_lane_words_shape::BY_LANE, 0x2F00F000u },
	{ "fmul", arm_lane_words_shape::REAL_BY_LANE, 0x0F009000u },
	{ "fmla", arm_lane_words_shape::REAL_BY_LANE, 0x0F001000u },
	{ "fmls", arm_lane_words_shape::REAL_BY_LANE, 0x0F005000u },
	{ "fmulx", arm_lane_words_shape::REAL_BY_LANE, 0x2F009000u },
	{ "smull", arm_lane_words_shape::LONG_BY_LANE, 0x0F00A000u },
	{ "umull", arm_lane_words_shape::LONG_BY_LANE, 0x2F00A000u },
	{ "smlal", arm_lane_words_shape::LONG_BY_LANE, 0x0F002000u },
	{ "umlal", arm_lane_words_shape::LONG_BY_LANE, 0x2F002000u },
	{ "smlsl", arm_lane_words_shape::LONG_BY_LANE, 0x0F006000u },
	{ "umlsl", arm_lane_words_shape::LONG_BY_LANE, 0x2F006000u },
	{ "sqdmull", arm_lane_words_shape::LONG_BY_LANE, 0x0F00B000u },
	{ "sqdmlal", arm_lane_words_shape::LONG_BY_LANE, 0x0F003000u },
	{ "sqdmlsl", arm_lane_words_shape::LONG_BY_LANE, 0x0F007000u },
	{ "ld2r", arm_lane_words_shape::BLOCK_SPREAD, 0x0D40C000u, 2 },
	{ "ld3r", arm_lane_words_shape::BLOCK_SPREAD, 0x0D40C000u, 3 },
	{ "ld4r", arm_lane_words_shape::BLOCK_SPREAD, 0x0D40C000u, 4 }

};

bool code::arm_lane_words_lanes ( const stock::list < arm_words_operand >& given, int32_t at ) {

	return at < given.count ( ) && given [ at ].kind == arm_words_kind::LANES && given [ at ].lane < 0;

}

bool code::arm_lane_words_alike ( const stock::list < arm_words_operand >& given, int32_t first, int32_t last ) {

	for ( int32_t i = first; i <= last; i++ )
		if ( !arm_lane_words_lanes ( given, i ) || given [ i ].size != given [ first ].size || given [ i ].lane_size != given [ first ].lane_size )
			return false;

	return true;

}

bool code::arm_lane_words_scalar ( const stock::list < arm_words_operand >& given, int32_t at, uint8_t size ) {

	return at < given.count ( ) && given [ at ].kind == arm_words_kind::REGISTER && given [ at ].reg >= ARM_V0 && ( size == 0 || given [ at ].size == size );

}

uint32_t code::arm_lane_words_whole ( const arm_words_operand& given ) {

	return given.size == 16 ? ARM_LANE_WORDS_WHOLE : 0u;

}

uint32_t code::arm_lane_words_size ( const arm_words_operand& given ) {

	return static_cast < uint32_t > ( arm_encode_log ( given.lane_size ) ) << 22;

}

uint32_t code::arm_lane_words_log ( uint8_t size ) {

	return static_cast < uint32_t > ( arm_encode_log ( size ) ) << 22;

}

bool code::arm_lane_words_lone ( const stock::list < arm_words_operand >& given, int32_t count ) {

	if ( given.count ( ) != count )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		if ( !arm_lane_words_scalar ( given, i, 0 ) || given [ i ].size != given [ 0 ].size )
			return false;

	return true;

}

bool code::arm_lane_words_takes ( uint32_t sizes, uint8_t size ) {

	return size < 16 && ( sizes == ARM_LANE_WORDS_ANY || ( sizes == ARM_LANE_WORDS_LONG && size == 8 ) || ( sizes == ARM_LANE_WORDS_MIDDLE && ( size == 2 || size == 4 ) ) );

}

uint32_t code::arm_lane_words_type ( uint8_t size ) {

	return size == 8 ? 0x00400000u : size == 2 ? 0x00C00000u : 0u;

}

uint32_t code::arm_lane_words_spot ( const arm_words_operand& given ) {

	uint32_t lane = given.lane > 0 ? static_cast < uint32_t > ( given.lane ) : 0u;

	return ( ( lane * 2 + 1 ) * given.lane_size & 31u ) << 16;

}

uint32_t code::arm_lane_words_registers ( const stock::list < arm_words_operand >& given ) {

	uint32_t made = arm_words_field ( given [ 0 ], 0 ) | arm_words_field ( given [ 1 ], 5 );

	return given.count ( ) > 2 && given [ 2 ].reg >= 0 ? made | arm_words_field ( given [ 2 ], 16 ) : made;

}

bool code::arm_lane_words_real ( const arm_lane_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	int32_t count = form.shape == arm_lane_words_shape::REAL ? 3 : 2;

	if ( given.count ( ) != count )
		return false;

	if ( arm_lane_words_scalar ( given, 0, 0 ) ) {

		for ( int32_t i = 1; i < count; i++ )
			if ( !arm_lane_words_scalar ( given, i, given [ 0 ].size ) )
				return false;

		if ( form.extra == ARM_LANE_WORDS_ANY )
			out.word = form.word | ARM_LANE_WORDS_LONE | ( given [ 0 ].size == 8 ? ARM_ENCODE_DOUBLE : 0u ) | arm_lane_words_registers ( given );
		else
			out.word = form.extra | arm_lane_words_type ( given [ 0 ].size ) | arm_lane_words_registers ( given );

		return form.extra != 0 && ( form.extra != ARM_LANE_WORDS_ANY || given [ 0 ].size >= 4 );

	}

	if ( form.word == 0 || !arm_lane_words_alike ( given, 0, count - 1 ) || given [ 0 ].lane_size < 4 )
		return false;

	out.word = form.word | arm_lane_words_whole ( given [ 0 ] ) | ( given [ 0 ].lane_size == 8 ? ARM_ENCODE_DOUBLE : 0u ) | arm_lane_words_registers ( given );

	return true;

}

bool code::arm_lane_words_real_move ( const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	if ( given.count ( ) != 2 )
		return false;

	bool into = arm_lane_words_scalar ( given, 0, 0 );
	bool from = arm_lane_words_scalar ( given, 1, 0 );

	if ( into && from && given [ 0 ].size == given [ 1 ].size ) {

		out.word = ARM_FMOVE | arm_lane_words_type ( given [ 0 ].size ) | arm_lane_words_registers ( given );

		return true;

	}

	if ( into && arm_words_general ( given, 1, given [ 0 ].size ) ) {

		out.word = ( given [ 0 ].size == 8 ? ARM_FTAKE_WIDE : ARM_FTAKE_SHORT ) | arm_lane_words_registers ( given );

		return true;

	}

	if ( from && arm_words_general ( given, 0, given [ 1 ].size ) ) {

		out.word = ( given [ 0 ].size == 8 ? ARM_FGIVE_WIDE : ARM_FGIVE_SHORT ) | arm_lane_words_registers ( given );

		return true;

	}

	bool lanes = arm_lane_words_lanes ( given, 0 );
	uint8_t size = lanes ? given [ 0 ].lane_size : given [ 0 ].size;
	double value = given [ 1 ].kind == arm_words_kind::REAL ? given [ 1 ].real : static_cast < double > ( given [ 1 ].number );
	uint32_t field = 0;

	if ( ( !into && !lanes ) || size < 4 || ( given [ 1 ].kind != arm_words_kind::REAL && given [ 1 ].kind != arm_words_kind::NUMBER ) || !arm_encode_is_real ( size == 8 ? __builtin_bit_cast ( uint64_t, value ) : __builtin_bit_cast ( uint32_t, static_cast < float > ( value ) ), size, field ) )
		return false;

	if ( lanes )
		out.word = 0x0F00F400u | ( size == 8 ? 0x20000000u : 0u ) | arm_lane_words_whole ( given [ 0 ] ) | ( field >> 5 ) << 16 | ( field & 31u ) << 5 | arm_words_field ( given [ 0 ], 0 );
	else
		out.word = ARM_FNUMBER | arm_lane_words_type ( size ) | field << 13 | arm_words_field ( given [ 0 ], 0 );

	return true;

}

bool code::arm_lane_words_convert ( const arm_lane_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	if ( given.count ( ) != 2 )
		return false;

	if ( arm_lane_words_lanes ( given, 0 ) )
		return arm_lane_words_real ( form, given, out );

	bool from_whole = ( form.extra & 0x001E0000u ) == 0x00020000u;
	int32_t real = from_whole ? 0 : 1;

	if ( !arm_lane_words_scalar ( given, real, 0 ) )
		return false;

	if ( arm_lane_words_scalar ( given, 1 - real, given [ real ].size ) ) {

		out.word = form.word | 0x50000000u | ( given [ 0 ].size == 8 ? ARM_ENCODE_DOUBLE : 0u ) | arm_lane_words_registers ( given );

		return given [ 0 ].size == 4 || given [ 0 ].size == 8;

	}

	if ( !arm_words_general ( given, 1 - real, 0 ) )
		return false;

	out.word = form.extra | ( given [ 1 - real ].size == 8 ? ARM_ENCODE_WIDE : 0u ) | arm_lane_words_type ( given [ real ].size ) | arm_lane_words_registers ( given );

	return true;

}

bool code::arm_lane_words_shift ( const arm_lane_words_form& form, bool upper, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	bool widens = form.shape == arm_lane_words_shape::SHIFT_WIDEN;
	bool narrows = form.shape == arm_lane_words_shape::SHIFT_NARROW;
	bool left = widens || form.shape == arm_lane_words_shape::SHIFT_LEFT;
	bool bare = widens && given.count ( ) == 2;

	if ( arm_lane_words_scalar ( given, 0, 0 ) && arm_lane_words_scalar ( given, 1, 0 ) && given.count ( ) == 3 && !widens ) {

		int64_t held = given [ 0 ].size * 8;

		if ( given [ 1 ].size != given [ 0 ].size * ( narrows ? 2 : 1 ) || ( form.extra != ARM_LANE_WORDS_ANY && held != 64 ) || !arm_words_number ( given, 2, left ? 0 : 1, left ? held - 1 : held ) )
			return false;

		out.word = form.word | ARM_LANE_WORDS_LONE | static_cast < uint32_t > ( left ? held + given [ 2 ].number : held * 2 - given [ 2 ].number ) << 16 | arm_words_field ( given [ 1 ], 5 ) | arm_words_field ( given [ 0 ], 0 );

		return true;

	}

	if ( !arm_lane_words_lanes ( given, 0 ) || !arm_lane_words_lanes ( given, 1 ) || ( !bare && given.count ( ) != 3 ) )
		return false;

	const arm_words_operand& small = widens ? given [ 1 ] : given [ 0 ];
	int64_t bits = small.lane_size * 8;
	int64_t amount = bare ? 0 : given [ 2 ].number;

	if ( !bare && !arm_words_number ( given, 2, left ? 0 : 1, left ? bits - 1 : bits ) )
		return false;

	if ( widens || narrows ? given [ widens ? 0 : 1 ].lane_size != small.lane_size * 2 || ( small.size == 16 ) != upper : !arm_lane_words_alike ( given, 0, 1 ) )
		return false;

	out.word = form.word | arm_lane_words_whole ( small ) | static_cast < uint32_t > ( left ? bits + amount : bits * 2 - amount ) << 16 | arm_words_field ( given [ 1 ], 5 ) | arm_words_field ( given [ 0 ], 0 );

	return true;

}

bool code::arm_lane_words_spread ( const arm_lane_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	if ( given.count ( ) != 2 )
		return false;

	const arm_words_operand& to = given [ 0 ];
	const arm_words_operand& from = given [ 1 ];
	bool lane_from = from.kind == arm_words_kind::LANES && from.lane >= 0;
	bool lane_to = to.kind == arm_words_kind::LANES && to.lane >= 0;
	uint32_t registers = arm_lane_words_registers ( given );

	if ( form.shape == arm_lane_words_shape::TAKE || ( form.shape == arm_lane_words_shape::MOVE && arm_words_general ( given, 0, 0 ) ) ) {

		uint32_t word = form.word != 0 ? form.word : 0x0E003C00u;

		if ( !arm_words_general ( given, 0, 0 ) || !lane_from || from.lane_size > to.size )
			return false;

		out.word = word | ( to.size == 8 ? ARM_LANE_WORDS_WHOLE : 0u ) | arm_lane_words_spot ( from ) | registers;

		return true;

	}

	if ( form.shape != arm_lane_words_shape::SPREAD && lane_to ) {

		if ( lane_from && from.lane_size == to.lane_size )
			out.word = 0x6E000400u | arm_lane_words_spot ( to ) | static_cast < uint32_t > ( from.lane * from.lane_size ) << 11 | registers;
		else if ( arm_words_general ( given, 1, to.lane_size == 8 ? 8 : 4 ) )
			out.word = 0x4E001C00u | arm_lane_words_spot ( to ) | registers;
		else
			return false;

		return true;

	}

	if ( form.shape == arm_lane_words_shape::MOVE && arm_lane_words_alike ( given, 0, 1 ) ) {

		out.word = 0x0EA01C00u | arm_lane_words_whole ( to ) | registers | arm_words_field ( from, 16 );

		return true;

	}

	if ( form.shape != arm_lane_words_shape::PUT && arm_lane_words_scalar ( given, 0, from.lane_size ) && lane_from ) {

		out.word = 0x5E000400u | arm_lane_words_spot ( from ) | registers;

		return true;

	}

	if ( form.shape != arm_lane_words_shape::SPREAD || !arm_lane_words_lanes ( given, 0 ) )
		return false;

	if ( lane_from && from.lane_size == to.lane_size )
		out.word = 0x0E000400u | arm_lane_words_whole ( to ) | arm_lane_words_spot ( from ) | registers;
	else if ( arm_words_general ( given, 1, to.lane_size == 8 ? 8 : 4 ) )
		out.word = 0x0E000C00u | arm_lane_words_whole ( to ) | arm_lane_words_spot ( to ) | registers;
	else
		return false;

	return true;

}

bool code::arm_lane_words_number ( uint32_t word, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	int32_t count = given.count ( );
	uint32_t amount = count == 3 && given [ 2 ].amount > 0 ? static_cast < uint32_t > ( given [ 2 ].amount ) : 0u;

	if ( count < 2 || count > 3 || given [ 1 ].kind != arm_words_kind::NUMBER || ( count == 3 && ( given [ 2 ].kind != arm_words_kind::SHIFT || given [ 2 ].shift != 0 ) ) )
		return false;

	bool lanes = arm_lane_words_lanes ( given, 0 );
	uint8_t size = lanes ? given [ 0 ].lane_size : given [ 0 ].size;
	uint64_t number = static_cast < uint64_t > ( given [ 1 ].number );
	uint32_t field = static_cast < uint32_t > ( number & 0xFF );

	if ( !lanes && !arm_lane_words_scalar ( given, 0, 8 ) )
		return false;

	if ( size == 8 ) {

		field = 0;

		for ( int32_t i = 0; i < 8; i++ ) {

			uint64_t part = number >> ( i * 8 ) & 0xFF;

			if ( part != 0 && part != 0xFF )
				return false;

			field |= part != 0 ? 1u << i : 0u;

		}

		word = 0x2F00E400u;

		if ( amount != 0 )
			return false;

	} else {

		if ( number > 255 || amount % 8 != 0 || amount >= size * 8u )
			return false;

		word |= size == 1 ? 0xE000u : size == 2 ? 0x8000u | amount / 8 << 13 : amount / 8 << 13;

	}

	out.word = word | arm_lane_words_whole ( given [ 0 ] ) | ( field >> 5 ) << 16 | ( field & 31u ) << 5 | arm_words_field ( given [ 0 ], 0 );

	return size != 1 || ( word & 0x20000000u ) == 0;

}

bool code::arm_lane_words_block ( const arm_lane_words_form& form, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	const uint32_t ones [ 4 ] = { 0x7000u, 0xA000u, 0x6000u, 0x2000u };
	const uint32_t spread [ 3 ] = { 0x8000u, 0x4000u, 0u };

	if ( given.count ( ) != 2 || given [ 0 ].kind != arm_words_kind::LIST || given [ 1 ].kind != arm_words_kind::MEMORY || given [ 1 ].part != arm_words_part::WHOLE )
		return false;

	const arm_words_operand& list = given [ 0 ];
	const arm_words_operand& at = given [ 1 ];
	bool single = form.shape == arm_lane_words_shape::BLOCK_SPREAD;
	bool one_lane = list.lane >= 0;
	int64_t moved = single || one_lane ? list.lane_size * list.count : list.size * list.count;

	if ( at.mode == arm_words_mode::BEFORE || ( at.mode == arm_words_mode::PLAIN && ( at.number != 0 || at.index >= 0 ) ) || ( at.mode == arm_words_mode::AFTER && at.index < 0 && at.number != moved ) || ( ( single || one_lane || form.extra > 1 ) && list.count != static_cast < int32_t > ( form.extra ) ) )
		return false;

	out.word = form.word | arm_words_field ( at, 5 ) | arm_words_field ( list, 0 ) | ( at.mode == arm_words_mode::AFTER ? 0x00800000u | ( at.index >= 0 ? arm_encode_field ( at.index ) : 31u ) << 16 : 0u );

	if ( one_lane || single )
		out.word |= ( ( form.extra - 1 ) & 1u ) << 21 | ( ( form.extra - 1 ) >> 1 ) << 13;

	if ( one_lane && !single ) {

		uint32_t spot = static_cast < uint32_t > ( list.lane * list.lane_size );
		uint32_t opcode = list.lane_size == 1 ? 0u : list.lane_size == 2 ? 0x4000u : 0x8000u;

		out.word |= 0x01000000u | opcode | ( spot >> 3 ) << 30 | ( spot >> 2 & 1u ) << 12 | ( spot & 3u ) << 10 | ( list.lane_size == 8 ? 0x400u : 0u );

		return true;

	}

	out.word |= arm_lane_words_whole ( list ) | static_cast < uint32_t > ( arm_encode_log ( list.lane_size ) ) << 10;

	if ( !single )
		out.word |= form.extra == 1 ? ones [ list.count - 1 ] : spread [ form.extra - 2 ];

	return true;

}

bool code::arm_lane_words_by_lane ( const arm_lane_words_form& form, bool upper, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	bool longer = form.shape == arm_lane_words_shape::LONG_BY_LANE;
	bool real = form.shape == arm_lane_words_shape::REAL_BY_LANE;

	if ( given.count ( ) != 3 || given [ 2 ].kind != arm_words_kind::LANES || given [ 2 ].lane < 0 )
		return false;

	const arm_words_operand& by = given [ 2 ];
	uint8_t size = by.lane_size;
	bool lone = arm_lane_words_scalar ( given, 0, longer ? size * 2 : size ) && arm_lane_words_scalar ( given, 1, size );
	uint32_t reg = arm_encode_field ( by.reg );
	uint32_t lane = static_cast < uint32_t > ( by.lane );

	if ( real ? size != 4 && size != 8 : size != 2 && size != 4 )
		return false;

	if ( !lone && ( !arm_lane_words_lanes ( given, 0 ) || !arm_lane_words_lanes ( given, 1 ) || given [ 1 ].lane_size != size || given [ 0 ].lane_size != ( longer ? size * 2 : size ) || ( longer ? ( given [ 1 ].size == 16 ) != upper : given [ 0 ].size != given [ 1 ].size ) ) )
		return false;

	if ( size == 2 && reg > 15 )
		return false;

	uint32_t place = size == 2 ? ( lane >> 2 ) << 11 | ( lane >> 1 & 1u ) << 21 | ( lane & 1u ) << 20 : size == 4 ? ( lane >> 1 ) << 11 | ( lane & 1u ) << 21 : lane << 11;

	out.word = form.word | arm_lane_words_log ( size ) | place | reg << 16 | ( lone ? ARM_LANE_WORDS_LONE : arm_lane_words_whole ( given [ 1 ] ) ) | arm_words_field ( given [ 0 ], 0 ) | arm_words_field ( given [ 1 ], 5 );

	return true;

}

bool code::arm_lane_words_fill ( const arm_lane_words_form& form, bool upper, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	int32_t count = given.count ( );

	switch ( form.shape ) {

		case arm_lane_words_shape::SAME:

			if ( count == 2 && ( form.word & 0x0020FC00u ) == 0x0020BC00u && arm_lane_words_scalar ( given, 0, 8 ) && arm_lane_words_lanes ( given, 1 ) && given [ 1 ].lane_size == 8 ) {

				out.word = 0x5EF1B800u | arm_lane_words_registers ( given );

				return true;

			}

			if ( arm_lane_words_lone ( given, 3 ) ) {

				out.word = form.word | ARM_LANE_WORDS_LONE | arm_lane_words_log ( given [ 0 ].size ) | arm_lane_words_registers ( given );

				return arm_lane_words_takes ( form.extra, given [ 0 ].size );

			}

			if ( count != 3 || !arm_lane_words_alike ( given, 0, 2 ) )
				return false;

			out.word = form.word | arm_lane_words_whole ( given [ 0 ] ) | arm_lane_words_size ( given [ 0 ] ) | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::SAME_OR_ZERO:
		case arm_lane_words_shape::SAME_ZERO: {

			bool zero = count == 3 && given [ 2 ].kind == arm_words_kind::NUMBER;

			if ( count == 3 && arm_lane_words_scalar ( given, 0, 8 ) && arm_lane_words_scalar ( given, 1, 8 ) && ( zero ? given [ 2 ].number == 0 : form.word != 0 && arm_lane_words_scalar ( given, 2, 8 ) ) ) {

				out.word = ( zero ? form.extra : form.word ) | ARM_LANE_WORDS_LONE | 0x00C00000u | arm_lane_words_registers ( given );

				return true;

			}

			if ( count != 3 || !arm_lane_words_alike ( given, 0, zero ? 1 : 2 ) || ( zero && given [ 2 ].number != 0 ) || ( !zero && form.word == 0 ) )
				return false;

			out.word = ( zero ? form.extra : form.word ) | arm_lane_words_whole ( given [ 0 ] ) | arm_lane_words_size ( given [ 0 ] ) | arm_lane_words_registers ( given );

			return true;

		}

		case arm_lane_words_shape::BITS:

			if ( count != 3 || !arm_lane_words_alike ( given, 0, 2 ) || given [ 0 ].lane_size != 1 )
				return false;

			out.word = form.word | arm_lane_words_whole ( given [ 0 ] ) | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::LONG:

			if ( form.extra == ARM_LANE_WORDS_ANY && arm_lane_words_scalar ( given, 0, 0 ) && count == 3 && given [ 1 ].size >= 2 && arm_lane_words_scalar ( given, 1, given [ 0 ].size / 2 ) && arm_lane_words_scalar ( given, 2, given [ 1 ].size ) ) {

				out.word = form.word | ARM_LANE_WORDS_LONE | arm_lane_words_log ( given [ 1 ].size ) | arm_lane_words_registers ( given );

				return true;

			}

			if ( count != 3 || !arm_lane_words_lanes ( given, 0 ) || !arm_lane_words_lanes ( given, 1 ) || !arm_lane_words_lanes ( given, 2 ) || given [ 0 ].lane_size != given [ 2 ].lane_size * 2 || ( given [ 2 ].size == 16 ) != upper )
				return false;

			out.word = form.word | arm_lane_words_whole ( given [ 2 ] ) | arm_lane_words_size ( given [ 2 ] ) | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::NARROW:
		case arm_lane_words_shape::NARROW_ONE:

			if ( form.extra == ARM_LANE_WORDS_ANY && count == 2 && arm_lane_words_scalar ( given, 0, 0 ) && arm_lane_words_scalar ( given, 1, given [ 0 ].size * 2 ) ) {

				out.word = form.word | ARM_LANE_WORDS_LONE | arm_lane_words_log ( given [ 0 ].size ) | arm_lane_words_registers ( given );

				return true;

			}

			if ( count != ( form.shape == arm_lane_words_shape::NARROW ? 3 : 2 ) || !arm_lane_words_lanes ( given, 0 ) || !arm_lane_words_alike ( given, 1, count - 1 ) || given [ 1 ].lane_size != given [ 0 ].lane_size * 2 || ( given [ 0 ].size == 16 ) != upper )
				return false;

			out.word = form.word | arm_lane_words_whole ( given [ 0 ] ) | arm_lane_words_size ( given [ 0 ] ) | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::ONE:
		case arm_lane_words_shape::ONE_BITS:

			if ( form.shape == arm_lane_words_shape::ONE && arm_lane_words_lone ( given, 2 ) ) {

				out.word = form.word | ARM_LANE_WORDS_LONE | arm_lane_words_log ( given [ 0 ].size ) | arm_lane_words_registers ( given );

				return arm_lane_words_takes ( form.extra, given [ 0 ].size );

			}

			if ( count != 2 || !arm_lane_words_alike ( given, 0, 1 ) )
				return false;

			out.word = form.word | arm_lane_words_whole ( given [ 0 ] ) | ( form.shape == arm_lane_words_shape::ONE ? arm_lane_words_size ( given [ 0 ] ) : 0u ) | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::ONE_WIDER:

			if ( count != 2 || !arm_lane_words_lanes ( given, 0 ) || !arm_lane_words_lanes ( given, 1 ) || given [ 0 ].lane_size != given [ 1 ].lane_size * 2 )
				return false;

			out.word = form.word | arm_lane_words_whole ( given [ 1 ] ) | arm_lane_words_size ( given [ 1 ] ) | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::ACROSS:

			if ( count != 2 || !arm_lane_words_scalar ( given, 0, 0 ) || !arm_lane_words_lanes ( given, 1 ) || given [ 1 ].lane_size > 4 )
				return false;

			out.word = form.word | arm_lane_words_whole ( given [ 1 ] ) | arm_lane_words_size ( given [ 1 ] ) | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::REAL:
		case arm_lane_words_shape::REAL_ONE: return arm_lane_words_real ( form, given, out );
		case arm_lane_words_shape::CONVERT: return arm_lane_words_convert ( form, given, out );

		case arm_lane_words_shape::RESIZE:

			if ( count != 2 || !arm_lane_words_scalar ( given, 0, 0 ) || !arm_lane_words_scalar ( given, 1, 0 ) || given [ 0 ].size == given [ 1 ].size )
				return false;

			out.word = form.word | arm_lane_words_type ( given [ 1 ].size ) | arm_lane_words_type ( given [ 0 ].size ) >> 7 | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::REAL_NARROW:
		case arm_lane_words_shape::REAL_WIDEN: {

			int32_t small = form.shape == arm_lane_words_shape::REAL_NARROW ? 0 : 1;

			if ( form.extra == ARM_LANE_WORDS_ANY && count == 2 && arm_lane_words_scalar ( given, 0, 4 ) && arm_lane_words_scalar ( given, 1, 8 ) ) {

				out.word = form.word | ARM_LANE_WORDS_LONE | ARM_ENCODE_DOUBLE | arm_lane_words_registers ( given );

				return true;

			}

			if ( count != 2 || !arm_lane_words_lanes ( given, 0 ) || !arm_lane_words_lanes ( given, 1 ) || given [ 1 - small ].lane_size != given [ small ].lane_size * 2 || ( given [ small ].size == 16 ) != upper )
				return false;

			out.word = form.word | arm_lane_words_whole ( given [ small ] ) | ( given [ small ].lane_size == 4 ? ARM_ENCODE_DOUBLE : 0u ) | arm_lane_words_registers ( given );

			return true;

		}

		case arm_lane_words_shape::REAL_ACROSS:

			if ( count != 2 || !arm_lane_words_lanes ( given, 1 ) || !arm_lane_words_scalar ( given, 0, given [ 1 ].lane_size ) || given [ 0 ].size < 4 )
				return false;

			out.word = form.word | ( given [ 0 ].size == 8 ? ARM_ENCODE_DOUBLE : 0u ) | arm_lane_words_registers ( given );

			if ( ( form.word & ARM_LANE_WORDS_LONE ) != ARM_LANE_WORDS_LONE ) {

				out.word |= ARM_LANE_WORDS_WHOLE;

				return given [ 1 ].size == 16 && given [ 0 ].size == 4;

			}

			return given [ 1 ].size == given [ 0 ].size * 2;

		case arm_lane_words_shape::REAL_ZERO: {

			bool lone = count == 3 && arm_lane_words_scalar ( given, 0, 0 ) && arm_lane_words_scalar ( given, 1, given [ 0 ].size );
			uint8_t size = lone ? given [ 0 ].size : given [ 0 ].lane_size;

			if ( count != 3 || ( !lone && !arm_lane_words_alike ( given, 0, 1 ) ) || size < 4 || size > 8 || !( ( given [ 2 ].kind == arm_words_kind::REAL && given [ 2 ].real == 0 ) || ( given [ 2 ].kind == arm_words_kind::NUMBER && given [ 2 ].number == 0 ) ) )
				return false;

			out.word = form.word | ( lone ? ARM_LANE_WORDS_LONE : arm_lane_words_whole ( given [ 0 ] ) ) | ( size == 8 ? ARM_ENCODE_DOUBLE : 0u ) | arm_words_field ( given [ 0 ], 0 ) | arm_words_field ( given [ 1 ], 5 );

			return true;

		}

		case arm_lane_words_shape::DOT:

			if ( count != 3 || !arm_lane_words_lanes ( given, 0 ) || given [ 0 ].lane_size != 4 || !arm_lane_words_alike ( given, 1, 2 ) || given [ 1 ].lane_size != 1 || given [ 1 ].size != given [ 0 ].size )
				return false;

			out.word = form.word | arm_lane_words_whole ( given [ 0 ] ) | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::BY_LANE:
		case arm_lane_words_shape::REAL_BY_LANE:
		case arm_lane_words_shape::LONG_BY_LANE: return arm_lane_words_by_lane ( form, upper, given, out );

		case arm_lane_words_shape::REAL_COMPARE: {

			bool zero = count == 2 && ( ( given [ 1 ].kind == arm_words_kind::REAL && given [ 1 ].real == 0 ) || ( given [ 1 ].kind == arm_words_kind::NUMBER && given [ 1 ].number == 0 ) );

			if ( count != 2 || !arm_lane_words_scalar ( given, 0, 0 ) || ( !zero && !arm_lane_words_scalar ( given, 1, given [ 0 ].size ) ) )
				return false;

			out.word = form.word | arm_lane_words_type ( given [ 0 ].size ) | arm_words_field ( given [ 0 ], 5 ) | ( zero ? 8u : arm_words_field ( given [ 1 ], 16 ) );

			return true;

		}

		case arm_lane_words_shape::REAL_CHOOSE: {

			uint32_t condition = 0;

			if ( count != 4 || !arm_words_condition ( given, 3, condition ) || !arm_lane_words_scalar ( given, 0, 0 ) || !arm_lane_words_scalar ( given, 1, given [ 0 ].size ) || !arm_lane_words_scalar ( given, 2, given [ 0 ].size ) )
				return false;

			out.word = form.word | arm_lane_words_type ( given [ 0 ].size ) | condition << 12 | arm_lane_words_registers ( given );

			return true;

		}

		case arm_lane_words_shape::REAL_FOUR:

			if ( count != 4 )
				return false;

			for ( int32_t i = 0; i < 4; i++ )
				if ( !arm_lane_words_scalar ( given, i, given [ 0 ].size ) )
					return false;

			out.word = form.word | arm_lane_words_type ( given [ 0 ].size ) | arm_words_field ( given [ 3 ], 10 ) | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::REAL_MOVE: return arm_lane_words_real_move ( given, out );
		case arm_lane_words_shape::SHIFT_RIGHT:
		case arm_lane_words_shape::SHIFT_LEFT:
		case arm_lane_words_shape::SHIFT_WIDEN:
		case arm_lane_words_shape::SHIFT_NARROW: return arm_lane_words_shift ( form, upper, given, out );

		case arm_lane_words_shape::JOIN:

			if ( count != 4 || !arm_lane_words_alike ( given, 0, 2 ) || !arm_words_number ( given, 3, 0, given [ 0 ].size - 1 ) )
				return false;

			out.word = form.word | arm_lane_words_whole ( given [ 0 ] ) | static_cast < uint32_t > ( given [ 3 ].number ) << 11 | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::LOOK:

			if ( count != 3 || !arm_lane_words_lanes ( given, 0 ) || !arm_lane_words_lanes ( given, 2 ) || given [ 2 ].size != given [ 0 ].size || given [ 2 ].lane_size != 1 || given [ 1 ].kind != arm_words_kind::LIST || given [ 1 ].size != 16 || given [ 0 ].lane_size != 1 )
				return false;

			out.word = form.word | arm_lane_words_whole ( given [ 0 ] ) | static_cast < uint32_t > ( given [ 1 ].count - 1 ) << 13 | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::SPREAD:
		case arm_lane_words_shape::PUT:
		case arm_lane_words_shape::MOVE:
		case arm_lane_words_shape::TAKE: return arm_lane_words_spread ( form, given, out );
		case arm_lane_words_shape::NUMBER: return arm_lane_words_number ( form.word, given, out );

		case arm_lane_words_shape::FIXED_TWO:
		case arm_lane_words_shape::FIXED_THREE:

			if ( count != ( form.shape == arm_lane_words_shape::FIXED_TWO ? 2 : 3 ) )
				return false;

			for ( const arm_words_operand& one : given )
				if ( one.reg < ARM_V0 )
					return false;

			out.word = form.word | arm_lane_words_registers ( given );

			return true;

		case arm_lane_words_shape::BLOCK:
		case arm_lane_words_shape::BLOCK_SPREAD: return arm_lane_words_block ( form, given, out );

	}

	return false;

}

bool code::arm_lane_words_encode ( const stock::text& name, const stock::list < arm_words_operand >& given, arm_words_made& out ) {

	bool upper = name.ends ( "2" );
	stock::text shorter = upper ? name.part ( 0, name.size ( ) - 1 ) : name;

	for ( const arm_lane_words_form& one : arm_lane_words_forms )
		if ( name == one.name && arm_lane_words_fill ( one, false, given, out ) )
			return true;

	for ( const arm_lane_words_form& one : arm_lane_words_forms )
		if ( upper && shorter == one.name && arm_lane_words_fill ( one, true, given, out ) )
			return true;

	return false;

}