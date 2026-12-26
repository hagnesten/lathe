#include "code/compile/back/x64/x64_packed/x64_packed.h"

constinit const code::x64_packed_form code::x64_packed_forms [ X64_PACKED_FORM_COUNT ] = {

	{ "unpcklps", "wv", X64_PACKED_DOUBLE, 0x14 },
	{ "unpckhps", "wv", X64_PACKED_DOUBLE, 0x15 },
	{ "andps", "wv", X64_PACKED_DOUBLE, 0x54 },
	{ "andnps", "wv", X64_PACKED_DOUBLE, 0x55 },
	{ "orps", "wv", X64_PACKED_DOUBLE, 0x56 },
	{ "xorps", "wv", X64_PACKED_DOUBLE, 0x57 },
	{ "unpcklpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x14 },
	{ "unpckhpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x15 },
	{ "andpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x54 },
	{ "andnpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x55 },
	{ "orpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x56 },
	{ "xorpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x57 },
	{ "addps", "wv", X64_PACKED_DOUBLE, 0x58 },
	{ "mulps", "wv", X64_PACKED_DOUBLE, 0x59 },
	{ "subps", "wv", X64_PACKED_DOUBLE, 0x5C },
	{ "minps", "wv", X64_PACKED_DOUBLE, 0x5D },
	{ "divps", "wv", X64_PACKED_DOUBLE, 0x5E },
	{ "maxps", "wv", X64_PACKED_DOUBLE, 0x5F },
	{ "cmpps", "iwv", X64_PACKED_DOUBLE, 0xC2 },
	{ "addpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x58 },
	{ "mulpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x59 },
	{ "subpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x5C },
	{ "minpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x5D },
	{ "divpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x5E },
	{ "maxpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x5F },
	{ "cmppd", "iwv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xC2 },
	{ "addss", "wv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x58 },
	{ "mulss", "wv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x59 },
	{ "subss", "wv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x5C },
	{ "minss", "wv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x5D },
	{ "divss", "wv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x5E },
	{ "maxss", "wv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x5F },
	{ "cmpss", "iwv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0xC2 },
	{ "addsd", "wv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x58 },
	{ "mulsd", "wv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x59 },
	{ "subsd", "wv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x5C },
	{ "minsd", "wv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x5D },
	{ "divsd", "wv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x5E },
	{ "maxsd", "wv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x5F },
	{ "cmpsd", "iwv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0xC2 },
	{ "sqrtss", "wv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x51 },
	{ "rsqrtss", "wv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x52 },
	{ "rcpss", "wv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x53 },
	{ "cvtss2sd", "wv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x5A },
	{ "sqrtsd", "wv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x51 },
	{ "cvtsd2ss", "wv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x5A },
	{ "shufps", "iwv", X64_PACKED_DOUBLE, 0xC6 },
	{ "shufpd", "iwv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xC6 },
	{ "sqrtps", "wv", 0, 0x51 },
	{ "rsqrtps", "wv", 0, 0x52 },
	{ "rcpps", "wv", 0, 0x53 },
	{ "ucomiss", "wv", 0, 0x2E },
	{ "comiss", "wv", 0, 0x2F },
	{ "cvtdq2ps", "wv", 0, 0x5B },
	{ "cvtps2pd", "wv", 0, 0x5A },
	{ "sqrtpd", "wv", X64_PACKED_66, 0x51 },
	{ "ucomisd", "wv", X64_PACKED_66, 0x2E },
	{ "comisd", "wv", X64_PACKED_66, 0x2F },
	{ "cvtps2dq", "wv", X64_PACKED_66, 0x5B },
	{ "cvtpd2ps", "wy", X64_PACKED_66, 0x5A },
	{ "cvttpd2dq", "wy", X64_PACKED_66, 0xE6 },
	{ "cvttps2dq", "wv", X64_PACKED_F3, 0x5B },
	{ "cvtdq2pd", "wv", X64_PACKED_F3, 0xE6 },
	{ "movsldup", "wv", X64_PACKED_F3, 0x12 },
	{ "movshdup", "wv", X64_PACKED_F3, 0x16 },
	{ "cvtpd2dq", "wy", X64_PACKED_F2, 0xE6 },
	{ "movddup", "wv", X64_PACKED_F2, 0x12 },
	{ "lddqu", "mv", X64_PACKED_F2, 0xF0 },
	{ "vcvtpd2psx", "wy", X64_PACKED_66 | X64_PACKED_VEX, 0x5A },
	{ "vcvttpd2dqx", "wy", X64_PACKED_66 | X64_PACKED_VEX, 0xE6 },
	{ "vcvtpd2dqx", "wy", X64_PACKED_F2 | X64_PACKED_VEX, 0xE6 },
	{ "vcvtpd2psy", "wy", X64_PACKED_66 | X64_PACKED_VEX | X64_PACKED_LONG, 0x5A },
	{ "vcvttpd2dqy", "wy", X64_PACKED_66 | X64_PACKED_VEX | X64_PACKED_LONG, 0xE6 },
	{ "vcvtpd2dqy", "wy", X64_PACKED_F2 | X64_PACKED_VEX | X64_PACKED_LONG, 0xE6 },
	{ "movups", "wv", 0, 0x10 },
	{ "movups", "vw", 0, 0x11 },
	{ "movaps", "wv", 0, 0x28 },
	{ "movaps", "vw", 0, 0x29 },
	{ "movupd", "wv", X64_PACKED_66, 0x10 },
	{ "movupd", "vw", X64_PACKED_66, 0x11 },
	{ "movapd", "wv", X64_PACKED_66, 0x28 },
	{ "movapd", "vw", X64_PACKED_66, 0x29 },
	{ "movdqa", "wv", X64_PACKED_66, 0x6F },
	{ "movdqa", "vw", X64_PACKED_66, 0x7F },
	{ "movdqu", "wv", X64_PACKED_F3, 0x6F },
	{ "movdqu", "vw", X64_PACKED_F3, 0x7F },
	{ "movss", "mv", X64_PACKED_F3, 0x10 },
	{ "movss", "vm", X64_PACKED_F3, 0x11 },
	{ "movss", "uv", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x10 },
	{ "movsd", "mv", X64_PACKED_F2, 0x10 },
	{ "movsd", "vm", X64_PACKED_F2, 0x11 },
	{ "movsd", "uv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x10 },
	{ "movq", "wv", X64_PACKED_F3, 0x7E },
	{ "movq", "vw", X64_PACKED_66, 0xD6 },
	{ "movq", "ev", X64_PACKED_66, 0x6E },
	{ "movd", "ev", X64_PACKED_66, 0x6E },
	{ "movq", "ve", X64_PACKED_66, 0x7E },
	{ "movd", "ve", X64_PACKED_66, 0x7E },
	{ "movhlps", "uv", X64_PACKED_DOUBLE, 0x12 },
	{ "movlhps", "uv", X64_PACKED_DOUBLE, 0x16 },
	{ "movlps", "mv", X64_PACKED_DOUBLE, 0x12 },
	{ "movhps", "mv", X64_PACKED_DOUBLE, 0x16 },
	{ "movlps", "vm", 0, 0x13 },
	{ "movhps", "vm", 0, 0x17 },
	{ "movntps", "vm", 0, 0x2B },
	{ "movmskps", "ug", X64_PACKED_FIXED, 0x50 },
	{ "movlpd", "mv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x12 },
	{ "movhpd", "mv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x16 },
	{ "movlpd", "vm", X64_PACKED_66, 0x13 },
	{ "movhpd", "vm", X64_PACKED_66, 0x17 },
	{ "movntpd", "vm", X64_PACKED_66, 0x2B },
	{ "movmskpd", "ug", X64_PACKED_66 | X64_PACKED_FIXED, 0x50 },
	{ "movnti", "gm", X64_PACKED_SIZED, 0xC3 },
	{ "movntdq", "vm", X64_PACKED_66, 0xE7 },
	{ "movntdqa", "mv", X64_PACKED_66 | X64_PACKED_38, 0x2A },
	{ "maskmovdqu", "uv", X64_PACKED_66, 0xF7 },
	{ "pmovmskb", "ug", X64_PACKED_66 | X64_PACKED_FIXED, 0xD7 },
	{ "cvtsi2ss", "ev", X64_PACKED_F3 | X64_PACKED_DOUBLE, 0x2A },
	{ "cvtsi2sd", "ev", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x2A },
	{ "cvtss2si", "wg", X64_PACKED_F3, 0x2D },
	{ "cvttss2si", "wg", X64_PACKED_F3, 0x2C },
	{ "cvtsd2si", "wg", X64_PACKED_F2, 0x2D },
	{ "cvttsd2si", "wg", X64_PACKED_F2, 0x2C },
	{ "punpcklbw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x60 },
	{ "punpcklwd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x61 },
	{ "punpckldq", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x62 },
	{ "packsswb", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x63 },
	{ "pcmpgtb", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x64 },
	{ "pcmpgtw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x65 },
	{ "pcmpgtd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x66 },
	{ "packuswb", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x67 },
	{ "punpckhbw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x68 },
	{ "punpckhwd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x69 },
	{ "punpckhdq", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x6A },
	{ "packssdw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x6B },
	{ "punpcklqdq", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x6C },
	{ "punpckhqdq", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x6D },
	{ "pcmpeqb", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x74 },
	{ "pcmpeqw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x75 },
	{ "pcmpeqd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x76 },
	{ "paddq", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xD4 },
	{ "pmullw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xD5 },
	{ "psubusb", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xD8 },
	{ "psubusw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xD9 },
	{ "pminub", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xDA },
	{ "pand", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xDB },
	{ "paddusb", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xDC },
	{ "paddusw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xDD },
	{ "pmaxub", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xDE },
	{ "pandn", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xDF },
	{ "pavgb", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xE0 },
	{ "pavgw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xE3 },
	{ "pmulhuw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xE4 },
	{ "pmulhw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xE5 },
	{ "psubsb", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xE8 },
	{ "psubsw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xE9 },
	{ "pminsw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xEA },
	{ "por", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xEB },
	{ "paddsb", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xEC },
	{ "paddsw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xED },
	{ "pmaxsw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xEE },
	{ "pxor", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xEF },
	{ "pmuludq", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xF4 },
	{ "pmaddwd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xF5 },
	{ "psadbw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xF6 },
	{ "psubb", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xF8 },
	{ "psubw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xF9 },
	{ "psubd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xFA },
	{ "psubq", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xFB },
	{ "paddb", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xFC },
	{ "paddw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xFD },
	{ "paddd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xFE },
	{ "psrlw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xD1 },
	{ "psrld", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xD2 },
	{ "psrlq", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xD3 },
	{ "psraw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xE1 },
	{ "psrad", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xE2 },
	{ "psllw", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xF1 },
	{ "pslld", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xF2 },
	{ "psllq", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xF3 },
	{ "psrlw", "iu", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x71, 2 },
	{ "psraw", "iu", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x71, 4 },
	{ "psllw", "iu", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x71, 6 },
	{ "psrld", "iu", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x72, 2 },
	{ "psrad", "iu", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x72, 4 },
	{ "pslld", "iu", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x72, 6 },
	{ "psrlq", "iu", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x73, 2 },
	{ "psrldq", "iu", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x73, 3 },
	{ "psllq", "iu", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x73, 6 },
	{ "pslldq", "iu", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x73, 7 },
	{ "pshufd", "iwv", X64_PACKED_66, 0x70 },
	{ "pshufhw", "iwv", X64_PACKED_F3, 0x70 },
	{ "pshuflw", "iwv", X64_PACKED_F2, 0x70 },
	{ "pinsrw", "iev", X64_PACKED_66 | X64_PACKED_DOUBLE | X64_PACKED_FIXED, 0xC4 },
	{ "pextrw", "iug", X64_PACKED_66 | X64_PACKED_FIXED, 0xC5 },
	{ "pshufb", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x00 },
	{ "phaddw", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x01 },
	{ "phaddd", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x02 },
	{ "phaddsw", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x03 },
	{ "pmaddubsw", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x04 },
	{ "phsubw", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x05 },
	{ "phsubd", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x06 },
	{ "phsubsw", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x07 },
	{ "psignb", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x08 },
	{ "psignw", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x09 },
	{ "psignd", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x0A },
	{ "pmulhrsw", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x0B },
	{ "pmuldq", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x28 },
	{ "pcmpeqq", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x29 },
	{ "packusdw", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x2B },
	{ "pcmpgtq", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x37 },
	{ "pminsb", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x38 },
	{ "pminsd", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x39 },
	{ "pminuw", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x3A },
	{ "pminud", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x3B },
	{ "pmaxsb", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x3C },
	{ "pmaxsd", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x3D },
	{ "pmaxuw", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x3E },
	{ "pmaxud", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x3F },
	{ "pmulld", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0x40 },
	{ "aesenc", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0xDC },
	{ "aesenclast", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0xDD },
	{ "aesdec", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0xDE },
	{ "aesdeclast", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_DOUBLE, 0xDF },
	{ "pabsb", "wv", X64_PACKED_66 | X64_PACKED_38, 0x1C },
	{ "pabsw", "wv", X64_PACKED_66 | X64_PACKED_38, 0x1D },
	{ "pabsd", "wv", X64_PACKED_66 | X64_PACKED_38, 0x1E },
	{ "ptest", "wv", X64_PACKED_66 | X64_PACKED_38, 0x17 },
	{ "pmovsxbw", "wv", X64_PACKED_66 | X64_PACKED_38, 0x20 },
	{ "pmovsxbd", "wv", X64_PACKED_66 | X64_PACKED_38, 0x21 },
	{ "pmovsxbq", "wv", X64_PACKED_66 | X64_PACKED_38, 0x22 },
	{ "pmovsxwd", "wv", X64_PACKED_66 | X64_PACKED_38, 0x23 },
	{ "pmovsxwq", "wv", X64_PACKED_66 | X64_PACKED_38, 0x24 },
	{ "pmovsxdq", "wv", X64_PACKED_66 | X64_PACKED_38, 0x25 },
	{ "pmovzxbw", "wv", X64_PACKED_66 | X64_PACKED_38, 0x30 },
	{ "pmovzxbd", "wv", X64_PACKED_66 | X64_PACKED_38, 0x31 },
	{ "pmovzxbq", "wv", X64_PACKED_66 | X64_PACKED_38, 0x32 },
	{ "pmovzxwd", "wv", X64_PACKED_66 | X64_PACKED_38, 0x33 },
	{ "pmovzxwq", "wv", X64_PACKED_66 | X64_PACKED_38, 0x34 },
	{ "pmovzxdq", "wv", X64_PACKED_66 | X64_PACKED_38, 0x35 },
	{ "phminposuw", "wv", X64_PACKED_66 | X64_PACKED_38, 0x41 },
	{ "aesimc", "wv", X64_PACKED_66 | X64_PACKED_38, 0xDB },
	{ "pblendvb", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_OLD, 0x10 },
	{ "blendvps", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_OLD, 0x14 },
	{ "blendvpd", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_OLD, 0x15 },
	{ "sha256rnds2", "wv", X64_PACKED_38 | X64_PACKED_OLD, 0xCB },
	{ "pblendvb", "0wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_OLD, 0x10 },
	{ "blendvps", "0wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_OLD, 0x14 },
	{ "blendvpd", "0wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_OLD, 0x15 },
	{ "sha256rnds2", "0wv", X64_PACKED_38 | X64_PACKED_OLD, 0xCB },
	{ "sha1nexte", "wv", X64_PACKED_38 | X64_PACKED_OLD, 0xC8 },
	{ "sha1msg1", "wv", X64_PACKED_38 | X64_PACKED_OLD, 0xC9 },
	{ "sha1msg2", "wv", X64_PACKED_38 | X64_PACKED_OLD, 0xCA },
	{ "sha256msg1", "wv", X64_PACKED_38 | X64_PACKED_OLD, 0xCC },
	{ "sha256msg2", "wv", X64_PACKED_38 | X64_PACKED_OLD, 0xCD },
	{ "sha1rnds4", "iwv", X64_PACKED_3A | X64_PACKED_OLD, 0xCC },
	{ "roundps", "iwv", X64_PACKED_66 | X64_PACKED_3A, 0x08 },
	{ "roundpd", "iwv", X64_PACKED_66 | X64_PACKED_3A, 0x09 },
	{ "pcmpestrm", "iwv", X64_PACKED_66 | X64_PACKED_3A, 0x60 },
	{ "pcmpestri", "iwv", X64_PACKED_66 | X64_PACKED_3A, 0x61 },
	{ "pcmpistrm", "iwv", X64_PACKED_66 | X64_PACKED_3A, 0x62 },
	{ "pcmpistri", "iwv", X64_PACKED_66 | X64_PACKED_3A, 0x63 },
	{ "aeskeygenassist", "iwv", X64_PACKED_66 | X64_PACKED_3A, 0xDF },
	{ "roundss", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE, 0x0A },
	{ "roundsd", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE, 0x0B },
	{ "blendps", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE, 0x0C },
	{ "blendpd", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE, 0x0D },
	{ "pblendw", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE, 0x0E },
	{ "palignr", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE, 0x0F },
	{ "dpps", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE, 0x40 },
	{ "dppd", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE, 0x41 },
	{ "mpsadbw", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE, 0x42 },
	{ "pclmulqdq", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE, 0x44 },
	{ "insertps", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE, 0x21 },
	{ "pinsrb", "iev", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE | X64_PACKED_FIXED, 0x20 },
	{ "pinsrd", "iev", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE | X64_PACKED_FIXED, 0x22 },
	{ "pinsrq", "iev", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_DOUBLE | X64_PACKED_WIDE, 0x22 },
	{ "pextrb", "ive", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_FIXED, 0x14 },
	{ "pextrw", "ive", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_FIXED, 0x15 },
	{ "pextrd", "ive", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_FIXED, 0x16 },
	{ "extractps", "ive", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_FIXED, 0x17 },
	{ "pextrq", "ive", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_WIDE, 0x16 },
	{ "haddps", "wv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x7C },
	{ "hsubps", "wv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0x7D },
	{ "addsubps", "wv", X64_PACKED_F2 | X64_PACKED_DOUBLE, 0xD0 },
	{ "haddpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x7C },
	{ "hsubpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0x7D },
	{ "addsubpd", "wv", X64_PACKED_66 | X64_PACKED_DOUBLE, 0xD0 },
	{ "vbroadcastss", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x18 },
	{ "vbroadcastsd", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x19 },
	{ "vpbroadcastd", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x58 },
	{ "vpbroadcastq", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x59 },
	{ "vpbroadcastb", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x78 },
	{ "vpbroadcastw", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x79 },
	{ "vtestps", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x0E },
	{ "vtestpd", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x0F },
	{ "vcvtph2ps", "wv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x13 },
	{ "vbroadcastf128", "mv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x1A },
	{ "vbroadcasti128", "mv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x5A },
	{ "vperm2f128", "iwnv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x06 },
	{ "vperm2i128", "iwnv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x46 },
	{ "vinsertf128", "iwnv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x18 },
	{ "vinserti128", "iwnv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x38 },
	{ "vpblendd", "iwnv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x02 },
	{ "vextractf128", "ivw", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x19 },
	{ "vextracti128", "ivw", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x39 },
	{ "vcvtps2ph", "ivw", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x1D },
	{ "vpermilps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x0C },
	{ "vpermilpd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x0D },
	{ "vpermps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x16 },
	{ "vpermd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x36 },
	{ "vpsrlvd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x45 },
	{ "vpsravd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x46 },
	{ "vpsllvd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x47 },
	{ "vpsrlvq", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x45 },
	{ "vpsllvq", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x47 },
	{ "vpermilps", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x04 },
	{ "vpermilpd", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x05 },
	{ "vpermq", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX | X64_PACKED_WIDE, 0x00 },
	{ "vpermpd", "iwv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX | X64_PACKED_WIDE, 0x01 },
	{ "vblendvps", "lwnv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x4A },
	{ "vblendvpd", "lwnv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x4B },
	{ "vpblendvb", "lwnv", X64_PACKED_66 | X64_PACKED_3A | X64_PACKED_VEX, 0x4C },
	{ "vmaskmovps", "mnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x2C },
	{ "vmaskmovpd", "mnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x2D },
	{ "vpmaskmovd", "mnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x8C },
	{ "vpmaskmovq", "mnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x8C },
	{ "vmaskmovps", "vnm", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x2E },
	{ "vmaskmovpd", "vnm", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x2F },
	{ "vpmaskmovd", "vnm", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x8E },
	{ "vpmaskmovq", "vnm", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x8E },
	{ "vpgatherdd", "nmv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x90 },
	{ "vpgatherqd", "nmv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x91 },
	{ "vgatherdps", "nmv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x92 },
	{ "vgatherqps", "nmv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x93 },
	{ "vpgatherdq", "nmv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x90 },
	{ "vpgatherqq", "nmv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x91 },
	{ "vgatherdpd", "nmv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x92 },
	{ "vgatherqpd", "nmv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x93 },
	{ "vfmadd132ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x98 },
	{ "vfmadd132pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x98 },
	{ "vfmadd132ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x99 },
	{ "vfmadd132sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x99 },
	{ "vfmsub132ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x9A },
	{ "vfmsub132pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x9A },
	{ "vfmsub132ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x9B },
	{ "vfmsub132sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x9B },
	{ "vfnmadd132ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x9C },
	{ "vfnmadd132pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x9C },
	{ "vfnmadd132ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x9D },
	{ "vfnmadd132sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x9D },
	{ "vfnmsub132ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x9E },
	{ "vfnmsub132pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x9E },
	{ "vfnmsub132ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x9F },
	{ "vfnmsub132sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x9F },
	{ "vfmaddsub132ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x96 },
	{ "vfmaddsub132pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x96 },
	{ "vfmsubadd132ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0x97 },
	{ "vfmsubadd132pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0x97 },
	{ "vfmadd213ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xA8 },
	{ "vfmadd213pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xA8 },
	{ "vfmadd213ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xA9 },
	{ "vfmadd213sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xA9 },
	{ "vfmsub213ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xAA },
	{ "vfmsub213pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xAA },
	{ "vfmsub213ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xAB },
	{ "vfmsub213sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xAB },
	{ "vfnmadd213ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xAC },
	{ "vfnmadd213pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xAC },
	{ "vfnmadd213ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xAD },
	{ "vfnmadd213sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xAD },
	{ "vfnmsub213ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xAE },
	{ "vfnmsub213pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xAE },
	{ "vfnmsub213ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xAF },
	{ "vfnmsub213sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xAF },
	{ "vfmaddsub213ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xA6 },
	{ "vfmaddsub213pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xA6 },
	{ "vfmsubadd213ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xA7 },
	{ "vfmsubadd213pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xA7 },
	{ "vfmadd231ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xB8 },
	{ "vfmadd231pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xB8 },
	{ "vfmadd231ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xB9 },
	{ "vfmadd231sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xB9 },
	{ "vfmsub231ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xBA },
	{ "vfmsub231pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xBA },
	{ "vfmsub231ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xBB },
	{ "vfmsub231sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xBB },
	{ "vfnmadd231ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xBC },
	{ "vfnmadd231pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xBC },
	{ "vfnmadd231ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xBD },
	{ "vfnmadd231sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xBD },
	{ "vfnmsub231ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xBE },
	{ "vfnmsub231pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xBE },
	{ "vfnmsub231ss", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xBF },
	{ "vfnmsub231sd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xBF },
	{ "vfmaddsub231ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xB6 },
	{ "vfmaddsub231pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xB6 },
	{ "vfmsubadd231ps", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xB7 },
	{ "vfmsubadd231pd", "wnv", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX | X64_PACKED_WIDE, 0xB7 },
	{ "andn", "ebg", X64_PACKED_38 | X64_PACKED_VEX, 0xF2 },
	{ "blsr", "eb", X64_PACKED_38 | X64_PACKED_VEX, 0xF3, 1 },
	{ "blsmsk", "eb", X64_PACKED_38 | X64_PACKED_VEX, 0xF3, 2 },
	{ "blsi", "eb", X64_PACKED_38 | X64_PACKED_VEX, 0xF3, 3 },
	{ "bextr", "beg", X64_PACKED_38 | X64_PACKED_VEX, 0xF7 },
	{ "bzhi", "beg", X64_PACKED_38 | X64_PACKED_VEX, 0xF5 },
	{ "shlx", "beg", X64_PACKED_66 | X64_PACKED_38 | X64_PACKED_VEX, 0xF7 },
	{ "sarx", "beg", X64_PACKED_F3 | X64_PACKED_38 | X64_PACKED_VEX, 0xF7 },
	{ "shrx", "beg", X64_PACKED_F2 | X64_PACKED_38 | X64_PACKED_VEX, 0xF7 },
	{ "pdep", "ebg", X64_PACKED_F2 | X64_PACKED_38 | X64_PACKED_VEX, 0xF5 },
	{ "mulx", "ebg", X64_PACKED_F2 | X64_PACKED_38 | X64_PACKED_VEX, 0xF6 },
	{ "pext", "ebg", X64_PACKED_F3 | X64_PACKED_38 | X64_PACKED_VEX, 0xF5 },
	{ "rorx", "ieg", X64_PACKED_F2 | X64_PACKED_3A | X64_PACKED_VEX, 0xF0 },
	{ "popcnt", "eg", X64_PACKED_F3 | X64_PACKED_SIZED, 0xB8 },
	{ "tzcnt", "eg", X64_PACKED_F3 | X64_PACKED_SIZED, 0xBC },
	{ "lzcnt", "eg", X64_PACKED_F3 | X64_PACKED_SIZED, 0xBD },
	{ "crc32b", "eg", X64_PACKED_F2 | X64_PACKED_38 | X64_PACKED_WIDE, 0xF0 },
	{ "crc32b", "eg", X64_PACKED_F2 | X64_PACKED_38 | X64_PACKED_FIXED, 0xF0 },
	{ "crc32w", "eg", X64_PACKED_F2 | X64_PACKED_38 | X64_PACKED_FIXED | X64_PACKED_NARROW, 0xF1 },
	{ "crc32", "eg", X64_PACKED_F2 | X64_PACKED_38 | X64_PACKED_SIZED, 0xF1 },
	{ "movbe", "mg", X64_PACKED_38 | X64_PACKED_SIZED, 0xF0 },
	{ "movbe", "gm", X64_PACKED_38 | X64_PACKED_SIZED, 0xF1 },
	{ "adcx", "eg", X64_PACKED_66 | X64_PACKED_38, 0xF6 },
	{ "adox", "eg", X64_PACKED_F3 | X64_PACKED_38, 0xF6 },
	{ "bt", "ge", X64_PACKED_SIZED, 0xA3 },
	{ "bts", "ge", X64_PACKED_SIZED, 0xAB },
	{ "btr", "ge", X64_PACKED_SIZED, 0xB3 },
	{ "btc", "ge", X64_PACKED_SIZED, 0xBB },
	{ "bt", "ie", X64_PACKED_SIZED, 0xBA, 4 },
	{ "bts", "ie", X64_PACKED_SIZED, 0xBA, 5 },
	{ "btr", "ie", X64_PACKED_SIZED, 0xBA, 6 },
	{ "btc", "ie", X64_PACKED_SIZED, 0xBA, 7 },
	{ "shld", "ige", X64_PACKED_SIZED, 0xA4 },
	{ "shrd", "ige", X64_PACKED_SIZED, 0xAC },
	{ "shld", "cge", X64_PACKED_SIZED, 0xA5 },
	{ "shrd", "cge", X64_PACKED_SIZED, 0xAD },
	{ "cmpxchg8b", "m", X64_PACKED_FIXED, 0xC7, 1 },
	{ "prefetchnta", "m", X64_PACKED_FIXED, 0x18 },
	{ "prefetcht0", "m", X64_PACKED_FIXED, 0x18, 1 },
	{ "prefetcht1", "m", X64_PACKED_FIXED, 0x18, 2 },
	{ "prefetcht2", "m", X64_PACKED_FIXED, 0x18, 3 },
	{ "prefetch", "m", X64_PACKED_FIXED, 0x0D },
	{ "prefetchw", "m", X64_PACKED_FIXED, 0x0D, 1 },
	{ "clflush", "m", X64_PACKED_FIXED, 0xAE, 7 },
	{ "ldmxcsr", "m", X64_PACKED_FIXED, 0xAE, 2 },
	{ "stmxcsr", "m", X64_PACKED_FIXED, 0xAE, 3 },
	{ "fxsave", "m", X64_PACKED_FIXED, 0xAE },
	{ "fxrstor", "m", X64_PACKED_FIXED, 0xAE, 1 },
	{ "xsave", "m", X64_PACKED_FIXED, 0xAE, 4 },
	{ "xrstor", "m", X64_PACKED_FIXED, 0xAE, 5 },
	{ "xsaveopt", "m", X64_PACKED_FIXED, 0xAE, 6 },
	{ "sgdt", "m", X64_PACKED_FIXED, 0x01 },
	{ "sidt", "m", X64_PACKED_FIXED, 0x01, 1 },
	{ "lgdt", "m", X64_PACKED_FIXED, 0x01, 2 },
	{ "lidt", "m", X64_PACKED_FIXED, 0x01, 3 },
	{ "invlpg", "m", X64_PACKED_FIXED, 0x01, 7 },
	{ "cmpxchg16b", "m", X64_PACKED_WIDE, 0xC7, 1 },
	{ "fxsave64", "m", X64_PACKED_WIDE, 0xAE },
	{ "fxrstor64", "m", X64_PACKED_WIDE, 0xAE, 1 },
	{ "xsave64", "m", X64_PACKED_WIDE, 0xAE, 4 },
	{ "xrstor64", "m", X64_PACKED_WIDE, 0xAE, 5 },
	{ "clflushopt", "m", X64_PACKED_66 | X64_PACKED_FIXED, 0xAE, 7 },
	{ "clwb", "m", X64_PACKED_66 | X64_PACKED_FIXED, 0xAE, 6 },
	{ "rdrand", "r", X64_PACKED_SIZED, 0xC7, 6 },
	{ "rdseed", "r", X64_PACKED_SIZED, 0xC7, 7 },
	{ "rdfsbase", "r", X64_PACKED_F3, 0xAE },
	{ "rdgsbase", "r", X64_PACKED_F3, 0xAE, 1 },
	{ "wrfsbase", "r", X64_PACKED_F3, 0xAE, 2 },
	{ "wrgsbase", "r", X64_PACKED_F3, 0xAE, 3 },
	{ "flds", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xD9 },
	{ "fsts", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xD9, 2 },
	{ "fstps", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xD9, 3 },
	{ "fldenv", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xD9, 4 },
	{ "fldcw", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xD9, 5 },
	{ "fnstenv", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xD9, 6 },
	{ "fnstcw", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xD9, 7 },
	{ "fildl", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDB },
	{ "fisttpl", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDB, 1 },
	{ "fistl", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDB, 2 },
	{ "fistpl", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDB, 3 },
	{ "fldt", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDB, 5 },
	{ "fstpt", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDB, 7 },
	{ "fldl", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDD },
	{ "fisttpll", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDD, 1 },
	{ "fstl", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDD, 2 },
	{ "fstpl", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDD, 3 },
	{ "frstor", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDD, 4 },
	{ "fnsave", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDD, 6 },
	{ "fnstsw", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDD, 7 },
	{ "filds", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDF },
	{ "fistps", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDF, 3 },
	{ "fildll", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDF, 5 },
	{ "fistpll", "m", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xDF, 7 },
	{ "int", "i", X64_PACKED_SHORT | X64_PACKED_FIXED, 0xCD }

};

constinit const char* const code::x64_packed_orders [ X64_PACKED_ORDER_COUNT ] = {

	"eq", "lt", "le", "unord", "neq", "nlt", "nle", "ord",
	"eq_uq", "nge", "ngt", "false", "neq_oq", "ge", "gt", "true",
	"eq_os", "lt_oq", "le_oq", "unord_s", "neq_us", "nlt_uq", "nle_uq", "ord_s",
	"eq_us", "nge_uq", "ngt_uq", "false_os", "neq_os", "ge_oq", "gt_oq", "true_us"

};

bool code::x64_packed_matches ( const x64_packed_form& form, const stock::text& word, x64_packed_word& out ) {

	int32_t length = stock::length ( form.name );
	bool lanes = false;

	for ( const char* at = form.pattern; *at != 0; at++ )
		lanes = lanes || *at == 'w' || *at == 'v' || *at == 'u';

	bool either = ( form.flags & ( X64_PACKED_VEX | X64_PACKED_OLD ) ) == 0 && ( lanes || stock::text ( form.name ).ends ( "mxcsr" ) );

	out.vex = ( form.flags & X64_PACKED_VEX ) != 0 || ( either && word [ 0 ] == 'v' );
	out.name = out.vex && either ? word.part ( 1, word.size ( ) - 1 ) : word;
	out.order = -1;
	out.size = 0;

	if ( out.name == form.name )
		return true;

	if ( stock::starts ( form.name, "cmp" ) && length == 5 && out.name.starts ( "cmp" ) ) {

		int32_t middle = out.name.size ( ) - length;

		for ( int32_t i = 0; i < ( out.vex ? X64_PACKED_ORDER_COUNT : X64_PACKED_OLD_ORDERS ) && middle > 0; i++ )
			if ( out.name.part ( 3, middle ) == x64_packed_orders [ i ] && out.name.ends ( form.name + 3 ) )
				out.order = i;

		return out.order >= 0;

	}

	bool general = ( form.flags & X64_PACKED_FIXED ) == 0;
	bool sized = false;

	for ( const char* at = form.pattern; *at != 0; at++ )
		sized = sized || ( general && ( *at == 'e' || *at == 'g' || *at == 'r' ) );

	if ( !sized || out.name.size ( ) != length + 1 || !out.name.starts ( form.name ) )
		return false;

	char last = out.name [ length ];

	out.size = last == 'q' ? 8 : last == 'l' ? 4 : last == 'w' && ( form.flags & X64_PACKED_SIZED ) != 0 ? 2 : 0;

	return out.size != 0;

}

bool code::x64_packed_known ( const stock::text& word ) {

	x64_packed_word made;

	for ( const x64_packed_form& one : x64_packed_forms )
		if ( x64_packed_matches ( one, word, made ) )
			return true;

	return false;

}

bool code::x64_packed_take ( const x64_packed_form& form, char letter, const machine_operand& given, x64_packed_parts& out ) {

	bool memory = given.kind == machine_kind::MEMORY;
	bool reg = given.kind == machine_kind::REGISTER;
	bool lanes = reg && machine_is_float_register ( given.reg );
	bool general = reg && !lanes;
	int32_t number = reg ? x64_encode_number ( given.reg ) : -1;

	if ( letter == 'i' ) {

		out.number = given.value;
		out.numbered = true;

		return given.kind == machine_kind::IMMEDIATE;

	}

	if ( letter == 'c' )
		return general && given.reg == MACHINE_RCX && given.size == 1;

	if ( letter == '0' )
		return lanes && number == 0;

	bool takes_general = letter == 'e' || letter == 'g' || letter == 'b' || letter == 'r';
	bool takes_memory = letter == 'w' || letter == 'e' || letter == 'm';

	if ( memory ? !takes_memory : letter == 'm' || ( takes_general ? !general : !lanes ) )
		return false;

	if ( general && ( ( form.flags & X64_PACKED_FIXED ) == 0 || letter == 'g' ) ) {

		bool narrow = letter == 'e' && given.size < 4 && ( form.flags & X64_PACKED_SIZED ) == 0;

		if ( out.size != 0 && out.size != given.size && !narrow )
			return false;

		if ( !narrow )
			out.size = given.size;

	}

	if ( letter == 'y' && given.size == 32 )
		return false;

	out.long_lanes = out.long_lanes || given.size == 32;

	switch ( letter ) {

		case 'v':
		case 'y':
		case 'g': out.reg = number; break;
		case 'n':
		case 'b': out.other = number; break;
		case 'l': out.low = number << 4; out.numbered = true; break;
		default: out.rm = &given; break;

	}

	return true;

}

bool code::x64_packed_arrange ( const x64_packed_form& form, const x64_packed_word& word, const stock::list < machine_operand >& given, x64_packed_parts& out ) {

	int32_t length = stock::length ( form.pattern );
	bool turned = word.vex && ( form.flags & X64_PACKED_DOUBLE ) != 0;
	bool last = turned && form.pattern [ length - 1 ] == 'u';
	int32_t at = word.order >= 0 ? 1 : 0;
	int32_t used = 0;

	out.size = word.size;
	out.number = word.order < 0 ? 0 : word.order;
	out.numbered = word.order >= 0;

	for ( ; at <= length; at++ ) {

		if ( turned && at == ( last ? length : length - 1 ) && ( used >= given.count ( ) || !x64_packed_take ( form, 'n', given [ used++ ], out ) ) )
			return false;

		if ( at < length && ( used >= given.count ( ) || !x64_packed_take ( form, form.pattern [ at ], given [ used++ ], out ) ) )
			return false;

	}

	if ( out.size == 0 )
		out.size = 4;

	return used == given.count ( ) && ( ( form.flags & X64_PACKED_SIZED ) == 0 || out.size > 1 );

}

bool code::x64_packed_write ( const x64_packed_form& form, const x64_packed_word& word, const x64_packed_parts& parts, encode_output& out ) {

	const uint8_t prefixes [ 4 ] = { 0, 0x66, 0xF3, 0xF2 };
	int32_t map = form.flags & X64_PACKED_MAP;
	bool wide = ( form.flags & X64_PACKED_WIDE ) != 0 || ( parts.size == 8 && ( form.flags & X64_PACKED_FIXED ) == 0 );
	int32_t reg = parts.reg >= 0 ? parts.reg : form.field;
	int32_t trailing = parts.numbered ? 1 : 0;

	if ( word.vex ) {

		int32_t rm = parts.rm->kind == machine_kind::REGISTER ? x64_encode_number ( parts.rm->reg ) : parts.rm->reg < 0 ? 0 : parts.rm->reg;
		int32_t index = parts.rm->index < 0 ? 0 : x64_encode_number ( parts.rm->index );
		int32_t rest = ( ~parts.other & 15 ) << 3 | ( parts.long_lanes || ( form.flags & X64_PACKED_LONG ) != 0 ? 4 : 0 ) | ( form.flags & 3 );
		int32_t high = reg < 8 ? 0x80 : 0;

		if ( rm < 8 && index < 8 && !wide && map == 0 ) {

			encode_byte ( out, 0xC5 );
			encode_byte ( out, static_cast < uint8_t > ( high | rest ) );

		} else {

			encode_byte ( out, 0xC4 );
			encode_byte ( out, static_cast < uint8_t > ( high | ( index < 8 ? 0x40 : 0 ) | ( rm < 8 ? 0x20 : 0 ) | ( map == X64_PACKED_38 ? 2 : map == X64_PACKED_3A ? 3 : 1 ) ) );
			encode_byte ( out, static_cast < uint8_t > ( ( wide ? 0x80 : 0 ) | rest ) );

		}

		encode_byte ( out, form.opcode );

		if ( !x64_encode_rm ( out, reg, *parts.rm, trailing ) )
			return false;

	} else {

		uint8_t opcode [ 3 ] = { 0x0F, static_cast < uint8_t > ( map == X64_PACKED_38 ? 0x38 : 0x3A ), form.opcode };
		int32_t count = map == X64_PACKED_SHORT ? 1 : map == 0 ? 2 : 3;

		if ( count < 3 )
			opcode [ count - 1 ] = form.opcode;

		if ( ( form.flags & X64_PACKED_NARROW ) != 0 || ( ( form.flags & X64_PACKED_SIZED ) != 0 && parts.size == 2 ) )
			encode_byte ( out, 0x66 );

		if ( !parts.rm )
			encode_byte ( out, form.opcode );
		else if ( !x64_encode_form ( out, prefixes [ form.flags & 3 ], wide, opcode, count, reg, *parts.rm, parts.rm->size == 1, trailing ) )
			return false;

	}

	if ( parts.numbered )
		encode_value ( out, parts.number | parts.low, 1 );

	return true;

}

bool code::x64_packed_encode ( const stock::text& word, const stock::list < machine_operand >& given, encode_output& out ) {

	for ( const x64_packed_form& one : x64_packed_forms ) {

		x64_packed_word named;
		x64_packed_parts parts;

		if ( !x64_packed_matches ( one, word, named ) || !x64_packed_arrange ( one, named, given, parts ) )
			continue;

		bool lies = ( one.flags & X64_PACKED_WIDE ) != 0 && ( one.flags & X64_PACKED_VEX ) == 0 && parts.size != 8 && stock::equal ( one.pattern, "eg" );

		if ( !lies )
			return x64_packed_write ( one, named, parts, out );

	}

	return false;

}