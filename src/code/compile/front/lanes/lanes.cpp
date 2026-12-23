#include "code/compile/front/lanes/lanes.h"
#include "code/compile/back/machine/machine.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/types/types.h"

constinit const code::lanes_function code::lanes_functions [ LANES_COUNT ] = {

	{ "_mm_add_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | 0x58 },
	{ "_mm_add_ps", lanes_way::MADE, IR_LANES_BOTH | 0x58 },
	{ "_mm_add_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | 0x58 },
	{ "_mm_add_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x58 },
	{ "_mm_mul_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | 0x59 },
	{ "_mm_mul_ps", lanes_way::MADE, IR_LANES_BOTH | 0x59 },
	{ "_mm_mul_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | 0x59 },
	{ "_mm_mul_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x59 },
	{ "_mm_sub_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | 0x5C },
	{ "_mm_sub_ps", lanes_way::MADE, IR_LANES_BOTH | 0x5C },
	{ "_mm_sub_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | 0x5C },
	{ "_mm_sub_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x5C },
	{ "_mm_min_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | 0x5D },
	{ "_mm_min_ps", lanes_way::MADE, IR_LANES_BOTH | 0x5D },
	{ "_mm_min_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | 0x5D },
	{ "_mm_min_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x5D },
	{ "_mm_div_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | 0x5E },
	{ "_mm_div_ps", lanes_way::MADE, IR_LANES_BOTH | 0x5E },
	{ "_mm_div_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | 0x5E },
	{ "_mm_div_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x5E },
	{ "_mm_max_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | 0x5F },
	{ "_mm_max_ps", lanes_way::MADE, IR_LANES_BOTH | 0x5F },
	{ "_mm_max_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | 0x5F },
	{ "_mm_max_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x5F },
	{ "_mm_sqrt_ss", lanes_way::WITH_ITSELF, IR_LANES_F3 | IR_LANES_BOTH | 0x51 },
	{ "_mm_sqrt_ps", lanes_way::MADE, 0x51 },
	{ "_mm_sqrt_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | 0x51 },
	{ "_mm_sqrt_pd", lanes_way::MADE, IR_LANES_66 | 0x51 },
	{ "_mm_rcp_ss", lanes_way::WITH_ITSELF, IR_LANES_F3 | IR_LANES_BOTH | 0x53 },
	{ "_mm_rcp_ps", lanes_way::MADE, 0x53 },
	{ "_mm_rsqrt_ss", lanes_way::WITH_ITSELF, IR_LANES_F3 | IR_LANES_BOTH | 0x52 },
	{ "_mm_rsqrt_ps", lanes_way::MADE, 0x52 },
	{ "_mm_and_ps", lanes_way::MADE, IR_LANES_BOTH | 0x54 },
	{ "_mm_and_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x54 },
	{ "_mm_andnot_ps", lanes_way::MADE, IR_LANES_BOTH | 0x55 },
	{ "_mm_andnot_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x55 },
	{ "_mm_or_ps", lanes_way::MADE, IR_LANES_BOTH | 0x56 },
	{ "_mm_or_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x56 },
	{ "_mm_xor_ps", lanes_way::MADE, IR_LANES_BOTH | 0x57 },
	{ "_mm_xor_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x57 },
	{ "_mm_cmpeq_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 0 },
	{ "_mm_cmpeq_ps", lanes_way::MADE, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 0 },
	{ "_mm_cmpeq_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 0 },
	{ "_mm_cmpeq_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 0 },
	{ "_mm_cmplt_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 1 },
	{ "_mm_cmplt_ps", lanes_way::MADE, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 1 },
	{ "_mm_cmplt_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 1 },
	{ "_mm_cmplt_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 1 },
	{ "_mm_cmple_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 2 },
	{ "_mm_cmple_ps", lanes_way::MADE, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 2 },
	{ "_mm_cmple_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 2 },
	{ "_mm_cmple_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 2 },
	{ "_mm_cmpunord_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 3 },
	{ "_mm_cmpunord_ps", lanes_way::MADE, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 3 },
	{ "_mm_cmpunord_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 3 },
	{ "_mm_cmpunord_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 3 },
	{ "_mm_cmpneq_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 4 },
	{ "_mm_cmpneq_ps", lanes_way::MADE, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 4 },
	{ "_mm_cmpneq_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 4 },
	{ "_mm_cmpneq_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 4 },
	{ "_mm_cmpnlt_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 5 },
	{ "_mm_cmpnlt_ps", lanes_way::MADE, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 5 },
	{ "_mm_cmpnlt_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 5 },
	{ "_mm_cmpnlt_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 5 },
	{ "_mm_cmpnle_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 6 },
	{ "_mm_cmpnle_ps", lanes_way::MADE, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 6 },
	{ "_mm_cmpnle_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 6 },
	{ "_mm_cmpnle_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 6 },
	{ "_mm_cmpord_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 7 },
	{ "_mm_cmpord_ps", lanes_way::MADE, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 7 },
	{ "_mm_cmpord_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 7 },
	{ "_mm_cmpord_pd", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 7 },
	{ "_mm_cmpgt_ss", lanes_way::SWAPPED_LOW, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 1 },
	{ "_mm_cmpgt_ps", lanes_way::SWAPPED, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 1 },
	{ "_mm_cmpgt_sd", lanes_way::SWAPPED_LOW, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 1 },
	{ "_mm_cmpgt_pd", lanes_way::SWAPPED, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 1 },
	{ "_mm_cmpge_ss", lanes_way::SWAPPED_LOW, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 2 },
	{ "_mm_cmpge_ps", lanes_way::SWAPPED, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 2 },
	{ "_mm_cmpge_sd", lanes_way::SWAPPED_LOW, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 2 },
	{ "_mm_cmpge_pd", lanes_way::SWAPPED, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 2 },
	{ "_mm_cmpngt_ss", lanes_way::SWAPPED_LOW, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 5 },
	{ "_mm_cmpngt_ps", lanes_way::SWAPPED, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 5 },
	{ "_mm_cmpngt_sd", lanes_way::SWAPPED_LOW, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 5 },
	{ "_mm_cmpngt_pd", lanes_way::SWAPPED, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 5 },
	{ "_mm_cmpnge_ss", lanes_way::SWAPPED_LOW, IR_LANES_F3 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 6 },
	{ "_mm_cmpnge_ps", lanes_way::SWAPPED, IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 6 },
	{ "_mm_cmpnge_sd", lanes_way::SWAPPED_LOW, IR_LANES_F2 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 6 },
	{ "_mm_cmpnge_pd", lanes_way::SWAPPED, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC2, 6 },
	{ "_mm_comieq_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FEQ ), 0, ir_type::F32 },
	{ "_mm_comilt_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FLT ), 0, ir_type::F32 },
	{ "_mm_comile_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FLE ), 0, ir_type::F32 },
	{ "_mm_comigt_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FGT ), 0, ir_type::F32 },
	{ "_mm_comige_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FGE ), 0, ir_type::F32 },
	{ "_mm_comineq_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FNE ), 0, ir_type::F32 },
	{ "_mm_comieq_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FEQ ), 0, ir_type::F64 },
	{ "_mm_comilt_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FLT ), 0, ir_type::F64 },
	{ "_mm_comile_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FLE ), 0, ir_type::F64 },
	{ "_mm_comigt_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FGT ), 0, ir_type::F64 },
	{ "_mm_comige_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FGE ), 0, ir_type::F64 },
	{ "_mm_comineq_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FNE ), 0, ir_type::F64 },
	{ "_mm_ucomieq_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FEQ ), 0, ir_type::F32 },
	{ "_mm_ucomilt_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FLT ), 0, ir_type::F32 },
	{ "_mm_ucomile_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FLE ), 0, ir_type::F32 },
	{ "_mm_ucomigt_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FGT ), 0, ir_type::F32 },
	{ "_mm_ucomige_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FGE ), 0, ir_type::F32 },
	{ "_mm_ucomineq_ss", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FNE ), 0, ir_type::F32 },
	{ "_mm_ucomieq_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FEQ ), 0, ir_type::F64 },
	{ "_mm_ucomilt_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FLT ), 0, ir_type::F64 },
	{ "_mm_ucomile_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FLE ), 0, ir_type::F64 },
	{ "_mm_ucomigt_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FGT ), 0, ir_type::F64 },
	{ "_mm_ucomige_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FGE ), 0, ir_type::F64 },
	{ "_mm_ucomineq_sd", lanes_way::COMPARED, static_cast < int32_t > ( ir_op::FNE ), 0, ir_type::F64 },
	{ "_mm_cvt_ss2si", lanes_way::MADE, IR_LANES_F3 | 0x2D },
	{ "_mm_cvtt_ss2si", lanes_way::MADE, IR_LANES_F3 | 0x2C },
	{ "_mm_cvtss_si64", lanes_way::MADE, IR_LANES_F3 | 0x2D },
	{ "_mm_cvttss_si64", lanes_way::MADE, IR_LANES_F3 | 0x2C },
	{ "_mm_cvtsd_si32", lanes_way::MADE, IR_LANES_F2 | 0x2D },
	{ "_mm_cvttsd_si32", lanes_way::MADE, IR_LANES_F2 | 0x2C },
	{ "_mm_cvtsd_si64", lanes_way::MADE, IR_LANES_F2 | 0x2D },
	{ "_mm_cvttsd_si64", lanes_way::MADE, IR_LANES_F2 | 0x2C },
	{ "_mm_cvt_si2ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | 0x2A },
	{ "_mm_cvtsi64_ss", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | 0x2A },
	{ "_mm_cvtsi32_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | 0x2A },
	{ "_mm_cvtsi64_sd", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | 0x2A },
	{ "_mm_cvtsd_ss", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BOTH | 0x5A },
	{ "_mm_cvtss_sd", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BOTH | 0x5A },
	{ "_mm_cvtepi32_pd", lanes_way::MADE, IR_LANES_F3 | 0xE6 },
	{ "_mm_cvtpd_epi32", lanes_way::MADE, IR_LANES_F2 | 0xE6 },
	{ "_mm_cvttpd_epi32", lanes_way::MADE, IR_LANES_66 | 0xE6 },
	{ "_mm_cvtepi32_ps", lanes_way::MADE, 0x5B },
	{ "_mm_cvtps_epi32", lanes_way::MADE, IR_LANES_66 | 0x5B },
	{ "_mm_cvttps_epi32", lanes_way::MADE, IR_LANES_F3 | 0x5B },
	{ "_mm_cvtpd_ps", lanes_way::MADE, IR_LANES_66 | 0x5A },
	{ "_mm_cvtps_pd", lanes_way::MADE, 0x5A },
	{ "_mm_cvtss_f32", lanes_way::KEPT },
	{ "_mm_cvtsd_f64", lanes_way::KEPT },
	{ "_mm_castpd_ps", lanes_way::KEPT },
	{ "_mm_castpd_si128", lanes_way::KEPT },
	{ "_mm_castps_pd", lanes_way::KEPT },
	{ "_mm_castps_si128", lanes_way::KEPT },
	{ "_mm_castsi128_ps", lanes_way::KEPT },
	{ "_mm_castsi128_pd", lanes_way::KEPT },
	{ "_mm_shuffle_ps", lanes_way::MADE, LANES_SHUFFLE_FLOATS, LANES_GIVEN },
	{ "_mm_shuffle_pd", lanes_way::MADE, LANES_SHUFFLE_DOUBLES, LANES_GIVEN },
	{ "_mm_unpackhi_ps", lanes_way::MADE, IR_LANES_BOTH | 0x15 },
	{ "_mm_unpacklo_ps", lanes_way::MADE, IR_LANES_BOTH | 0x14 },
	{ "_mm_unpackhi_pd", lanes_way::MADE, LANES_JOIN_HIGH_DOUBLES },
	{ "_mm_unpacklo_pd", lanes_way::MADE, LANES_JOIN_LOW_DOUBLES },
	{ "_mm_movehl_ps", lanes_way::MADE, IR_LANES_BOTH | 0x12 },
	{ "_mm_movelh_ps", lanes_way::MADE, IR_LANES_BOTH | 0x16 },
	{ "_mm_move_ss", lanes_way::MADE, LANES_MOVE_LOW_FLOAT },
	{ "_mm_move_sd", lanes_way::MADE, LANES_MOVE_LOW_DOUBLE },
	{ "_mm_movemask_ps", lanes_way::MADE, 0x50 },
	{ "_mm_movemask_pd", lanes_way::MADE, IR_LANES_66 | 0x50 },
	{ "_mm_movemask_epi8", lanes_way::MADE, IR_LANES_66 | 0xD7 },
	{ "_mm_setzero_ps", lanes_way::ZERO },
	{ "_mm_setzero_pd", lanes_way::ZERO },
	{ "_mm_setzero_si128", lanes_way::ZERO },
	{ "_mm_set_ss", lanes_way::WIDENED },
	{ "_mm_set_sd", lanes_way::WIDENED },
	{ "_mm_cvtsi32_si128", lanes_way::WIDENED },
	{ "_mm_cvtsi64_si128", lanes_way::WIDENED },
	{ "_mm_set_ps1", lanes_way::SPREAD },
	{ "_mm_set1_pd", lanes_way::SPREAD },
	{ "_mm_set1_epi8", lanes_way::SPREAD },
	{ "_mm_set1_epi16", lanes_way::SPREAD },
	{ "_mm_set1_epi32", lanes_way::SPREAD },
	{ "_mm_set1_epi64x", lanes_way::SPREAD },
	{ "_mm_set_ps", lanes_way::LISTED },
	{ "_mm_set_pd", lanes_way::LISTED },
	{ "_mm_set_epi8", lanes_way::LISTED },
	{ "_mm_set_epi16", lanes_way::LISTED },
	{ "_mm_set_epi32", lanes_way::LISTED },
	{ "_mm_set_epi64x", lanes_way::LISTED },
	{ "_mm_setr_ps", lanes_way::LISTED_BACK },
	{ "_mm_setr_pd", lanes_way::LISTED_BACK },
	{ "_mm_setr_epi8", lanes_way::LISTED_BACK },
	{ "_mm_setr_epi16", lanes_way::LISTED_BACK },
	{ "_mm_setr_epi32", lanes_way::LISTED_BACK },
	{ "_mm_load_ps", lanes_way::LOADED },
	{ "_mm_loadu_ps", lanes_way::LOADED },
	{ "_mm_load_pd", lanes_way::LOADED },
	{ "_mm_loadu_pd", lanes_way::LOADED },
	{ "_mm_load_si128", lanes_way::LOADED },
	{ "_mm_loadu_si128", lanes_way::LOADED },
	{ "_mm_loadr_ps", lanes_way::LOADED, LANES_SHUFFLE_FLOATS, 0x1B },
	{ "_mm_loadr_pd", lanes_way::LOADED, LANES_SHUFFLE_DOUBLES, 1 },
	{ "_mm_load_ss", lanes_way::LOADED_LOW, 0, 0, ir_type::F32 },
	{ "_mm_load_sd", lanes_way::LOADED_LOW, 0, 0, ir_type::F64 },
	{ "_mm_loadl_epi64", lanes_way::LOADED_LOW, 0, 0, ir_type::F64 },
	{ "_mm_load_ps1", lanes_way::LOADED_LOW, LANES_SHUFFLE_FLOATS, 0, ir_type::F32 },
	{ "_mm_load1_pd", lanes_way::LOADED_LOW, LANES_JOIN_LOW_DOUBLES, 0, ir_type::F64 },
	{ "_mm_loadh_pi", lanes_way::LOADED_INTO, LANES_JOIN_LOW_DOUBLES },
	{ "_mm_loadh_pd", lanes_way::LOADED_INTO, LANES_JOIN_LOW_DOUBLES },
	{ "_mm_loadl_pi", lanes_way::LOADED_INTO, LANES_MOVE_LOW_DOUBLE },
	{ "_mm_loadl_pd", lanes_way::LOADED_INTO, LANES_MOVE_LOW_DOUBLE },
	{ "_mm_store_ps", lanes_way::STORED },
	{ "_mm_storeu_ps", lanes_way::STORED },
	{ "_mm_stream_ps", lanes_way::STORED },
	{ "_mm_store_pd", lanes_way::STORED },
	{ "_mm_storeu_pd", lanes_way::STORED },
	{ "_mm_stream_pd", lanes_way::STORED },
	{ "_mm_store_si128", lanes_way::STORED },
	{ "_mm_storeu_si128", lanes_way::STORED },
	{ "_mm_stream_si128", lanes_way::STORED },
	{ "_mm_stream_si32", lanes_way::STORED },
	{ "_mm_store_ps1", lanes_way::STORED, LANES_SHUFFLE_FLOATS },
	{ "_mm_storer_ps", lanes_way::STORED, LANES_SHUFFLE_FLOATS, 0x1B },
	{ "_mm_store1_pd", lanes_way::STORED, LANES_JOIN_LOW_DOUBLES },
	{ "_mm_storer_pd", lanes_way::STORED, LANES_SHUFFLE_DOUBLES, 1 },
	{ "_mm_store_ss", lanes_way::STORED_LOW, 0, 0, ir_type::F32 },
	{ "_mm_store_sd", lanes_way::STORED_LOW, 0, 0, ir_type::F64 },
	{ "_mm_storel_pd", lanes_way::STORED_LOW, 0, 0, ir_type::F64 },
	{ "_mm_storel_pi", lanes_way::STORED_LOW, 0, 0, ir_type::F64 },
	{ "_mm_storel_epi64", lanes_way::STORED_LOW, 0, 0, ir_type::F64 },
	{ "_mm_storeh_pd", lanes_way::STORED_LOW, LANES_JOIN_HIGH_DOUBLES, 0, ir_type::F64 },
	{ "_mm_storeh_pi", lanes_way::STORED_LOW, LANES_JOIN_HIGH_DOUBLES, 0, ir_type::F64 },
	{ "_mm_add_epi8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xFC },
	{ "_mm_add_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xFD },
	{ "_mm_add_epi32", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xFE },
	{ "_mm_add_epi64", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xD4 },
	{ "_mm_adds_epi8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xEC },
	{ "_mm_adds_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xED },
	{ "_mm_adds_epu8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xDC },
	{ "_mm_adds_epu16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xDD },
	{ "_mm_avg_epu8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xE0 },
	{ "_mm_avg_epu16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xE3 },
	{ "_mm_madd_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xF5 },
	{ "_mm_max_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xEE },
	{ "_mm_max_epu8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xDE },
	{ "_mm_min_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xEA },
	{ "_mm_min_epu8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xDA },
	{ "_mm_mulhi_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xE5 },
	{ "_mm_mulhi_epu16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xE4 },
	{ "_mm_mullo_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xD5 },
	{ "_mm_mul_epu32", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xF4 },
	{ "_mm_sad_epu8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xF6 },
	{ "_mm_sub_epi8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xF8 },
	{ "_mm_sub_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xF9 },
	{ "_mm_sub_epi32", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xFA },
	{ "_mm_sub_epi64", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xFB },
	{ "_mm_subs_epi8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xE8 },
	{ "_mm_subs_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xE9 },
	{ "_mm_subs_epu8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xD8 },
	{ "_mm_subs_epu16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xD9 },
	{ "_mm_and_si128", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xDB },
	{ "_mm_andnot_si128", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xDF },
	{ "_mm_or_si128", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xEB },
	{ "_mm_xor_si128", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xEF },
	{ "_mm_cmpeq_epi8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x74 },
	{ "_mm_cmpeq_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x75 },
	{ "_mm_cmpeq_epi32", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x76 },
	{ "_mm_cmpgt_epi8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x64 },
	{ "_mm_cmpgt_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x65 },
	{ "_mm_cmpgt_epi32", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x66 },
	{ "_mm_packs_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x63 },
	{ "_mm_packs_epi32", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x6B },
	{ "_mm_packus_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x67 },
	{ "_mm_unpackhi_epi8", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x68 },
	{ "_mm_unpackhi_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x69 },
	{ "_mm_unpackhi_epi32", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x6A },
	{ "_mm_unpackhi_epi64", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x6D },
	{ "_mm_unpacklo_epi32", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0x62 },
	{ "_mm_sll_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xF1 },
	{ "_mm_sll_epi32", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xF2 },
	{ "_mm_sll_epi64", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xF3 },
	{ "_mm_srl_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xD1 },
	{ "_mm_srl_epi32", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xD2 },
	{ "_mm_srl_epi64", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xD3 },
	{ "_mm_sra_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xE1 },
	{ "_mm_sra_epi32", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | 0xE2 },
	{ "_mm_unpacklo_epi8", lanes_way::MADE, LANES_JOIN_LOW_BYTES },
	{ "_mm_unpacklo_epi16", lanes_way::MADE, LANES_JOIN_LOW_SHORTS },
	{ "_mm_unpacklo_epi64", lanes_way::MADE, LANES_JOIN_LOW_LONGS },
	{ "_mm_cmplt_epi8", lanes_way::SWAPPED, IR_LANES_66 | IR_LANES_BOTH | 0x64 },
	{ "_mm_cmplt_epi16", lanes_way::SWAPPED, IR_LANES_66 | IR_LANES_BOTH | 0x65 },
	{ "_mm_cmplt_epi32", lanes_way::SWAPPED, IR_LANES_66 | IR_LANES_BOTH | 0x66 },
	{ "_mm_slli_epi16", lanes_way::SHIFTED, LANES_SHIFT ( 6 ) | 0x71, 0xF1 },
	{ "_mm_srli_epi16", lanes_way::SHIFTED, LANES_SHIFT ( 2 ) | 0x71, 0xD1 },
	{ "_mm_srai_epi16", lanes_way::SHIFTED, LANES_SHIFT ( 4 ) | 0x71, 0xE1 },
	{ "_mm_slli_epi32", lanes_way::SHIFTED, LANES_SHIFT ( 6 ) | 0x72, 0xF2 },
	{ "_mm_srli_epi32", lanes_way::SHIFTED, LANES_SHIFT ( 2 ) | 0x72, 0xD2 },
	{ "_mm_srai_epi32", lanes_way::SHIFTED, LANES_SHIFT ( 4 ) | 0x72, 0xE2 },
	{ "_mm_slli_epi64", lanes_way::SHIFTED, LANES_SHIFT ( 6 ) | 0x73, 0xF3 },
	{ "_mm_srli_epi64", lanes_way::SHIFTED, LANES_SHIFT ( 2 ) | 0x73, 0xD3 },
	{ "_mm_slli_si128", lanes_way::SHIFTED, LANES_SHIFT ( 7 ) | 0x73 },
	{ "_mm_srli_si128", lanes_way::SHIFTED, LANES_SHIFT ( 3 ) | 0x73 },
	{ "_mm_shuffle_epi32", lanes_way::MADE, LANES_SHUFFLE_INTEGERS, LANES_GIVEN },
	{ "_mm_shufflehi_epi16", lanes_way::MADE, IR_LANES_F3 | IR_LANES_BYTE | 0x70, LANES_GIVEN },
	{ "_mm_shufflelo_epi16", lanes_way::MADE, IR_LANES_F2 | IR_LANES_BYTE | 0x70, LANES_GIVEN },
	{ "_mm_extract_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BYTE | 0xC5, LANES_GIVEN },
	{ "_mm_insert_epi16", lanes_way::MADE, IR_LANES_66 | IR_LANES_BOTH | IR_LANES_BYTE | 0xC4, LANES_GIVEN },
	{ "_mm_cvtsi128_si32", lanes_way::MADE, IR_LANES_66 | IR_LANES_STORED | 0x7E },
	{ "_mm_cvtsi128_si64", lanes_way::MADE, IR_LANES_66 | IR_LANES_STORED | 0x7E },
	{ "_mm_move_epi64", lanes_way::MADE, LANES_WIDEN_DOUBLE },
	{ "_mm_setl_epi64", lanes_way::MADE, LANES_WIDEN_DOUBLE },
	{ "_mm_fmadd_ss", lanes_way::FUSED, 0xA9, LANES_FUSED_SINGLE },
	{ "_mm_fmadd_ps", lanes_way::FUSED, 0xA8, LANES_FUSED_SINGLE },
	{ "_mm_fmadd_sd", lanes_way::FUSED, 0xA9, LANES_FUSED_DOUBLE },
	{ "_mm_fmadd_pd", lanes_way::FUSED, 0xA8, LANES_FUSED_DOUBLE },
	{ "_mm_fmsub_ss", lanes_way::FUSED, 0xAB, LANES_FUSED_SINGLE },
	{ "_mm_fmsub_ps", lanes_way::FUSED, 0xAA, LANES_FUSED_SINGLE },
	{ "_mm_fmsub_sd", lanes_way::FUSED, 0xAB, LANES_FUSED_DOUBLE },
	{ "_mm_fmsub_pd", lanes_way::FUSED, 0xAA, LANES_FUSED_DOUBLE },
	{ "_mm_fnmadd_ss", lanes_way::FUSED, 0xAD, LANES_FUSED_SINGLE },
	{ "_mm_fnmadd_ps", lanes_way::FUSED, 0xAC, LANES_FUSED_SINGLE },
	{ "_mm_fnmadd_sd", lanes_way::FUSED, 0xAD, LANES_FUSED_DOUBLE },
	{ "_mm_fnmadd_pd", lanes_way::FUSED, 0xAC, LANES_FUSED_DOUBLE },
	{ "_mm_fnmsub_ss", lanes_way::FUSED, 0xAF, LANES_FUSED_SINGLE },
	{ "_mm_fnmsub_ps", lanes_way::FUSED, 0xAE, LANES_FUSED_SINGLE },
	{ "_mm_fnmsub_sd", lanes_way::FUSED, 0xAF, LANES_FUSED_DOUBLE },
	{ "_mm_fnmsub_pd", lanes_way::FUSED, 0xAE, LANES_FUSED_DOUBLE },
	{ "_mm_fmaddsub_ps", lanes_way::FUSED, 0xA6, LANES_FUSED_SINGLE },
	{ "_mm_fmaddsub_pd", lanes_way::FUSED, 0xA6, LANES_FUSED_DOUBLE },
	{ "_mm_fmsubadd_ps", lanes_way::FUSED, 0xA7, LANES_FUSED_SINGLE },
	{ "_mm_fmsubadd_pd", lanes_way::FUSED, 0xA7, LANES_FUSED_DOUBLE },
	{ "_mm_sfence", lanes_way::FENCED },
	{ "_mm_lfence", lanes_way::FENCED },
	{ "_mm_prefetch", lanes_way::SKIPPED }

};

const code::lanes_function* code::lanes_named ( const translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];
	const char* name = names_letters ( t.names, one.name );

	if ( one.record >= 0 || one.body_first >= 0 || !stock::starts ( name, "_mm_" ) )
		return nullptr;

	for ( const lanes_function& known : lanes_functions )
		if ( stock::equal ( known.name, name ) )
			return &known;

	return nullptr;

}

int32_t code::lanes_make ( translation& t, ir_type type, int32_t form, int32_t byte, int32_t a, int32_t b ) {

	int32_t made = lower_add ( t, ir_op::LANES, type, a, b );

	if ( made >= 0 )
		lower_function ( t )->values [ made ].number = form | static_cast < int64_t > ( byte & 0xFF ) << IR_LANES_BYTE_AT;

	return made;

}

int32_t code::lanes_again ( translation& t, int32_t form, int32_t byte, int32_t value ) {

	return form == 0 ? value : lanes_make ( t, ir_type::V128, form, byte, value, form & IR_LANES_BOTH ? value : -1 );

}

int32_t code::lanes_widen ( translation& t, ir_type part, int32_t value ) {

	if ( part == ir_type::F32 )
		return lanes_make ( t, ir_type::V128, LANES_MOVE_LOW_FLOAT, 0, lower_constant ( t, ir_type::V128, 0 ), value );

	return lanes_make ( t, ir_type::V128, part == ir_type::F64 ? LANES_WIDEN_DOUBLE : LANES_FROM_INTEGER, 0, value, -1 );

}

int32_t code::lanes_spread ( translation& t, ir_type part, int32_t value ) {

	int32_t made = lanes_widen ( t, part, value );

	switch ( part ) {

		case ir_type::F32: return lanes_again ( t, LANES_SHUFFLE_FLOATS, 0, made );
		case ir_type::F64: return lanes_again ( t, LANES_JOIN_LOW_DOUBLES, 0, made );
		case ir_type::I64: return lanes_again ( t, LANES_JOIN_LOW_LONGS, 0, made );

		case ir_type::I8:

			made = lanes_again ( t, LANES_JOIN_LOW_BYTES, 0, made );
			made = lanes_again ( t, LANES_JOIN_LOW_SHORTS, 0, made );

			break;

		case ir_type::I16:

			made = lanes_again ( t, LANES_JOIN_LOW_SHORTS, 0, made );

			break;

		default:

			break;

	}

	return lanes_again ( t, LANES_SHUFFLE_INTEGERS, 0, made );

}

int32_t code::lanes_list ( translation& t, const stock::list < int32_t >& values, bool back ) {

	int32_t slot = lower_slot ( t, 16, 16 );
	int32_t count = values.count ( );

	for ( int32_t i = 0; i < count; i++ )
		lower_store ( t, lower_offset ( t, slot, i * ( 16 / count ) ), values [ back ? i : count - 1 - i ] );

	return lower_load ( t, ir_type::V128, slot );

}

int32_t code::lanes_shift ( translation& t, const lanes_function& called, int32_t value, int32_t count, int32_t place ) {

	const ir_instruction by = lower_function ( t )->values [ count ];

	if ( by.op == ir_op::CONSTANT )
		return lanes_make ( t, ir_type::V128, called.form, by.number < 0 || by.number > LANES_MOST_SHIFT ? LANES_MOST_SHIFT : static_cast < int32_t > ( by.number ), value, -1 );

	if ( called.byte == 0 ) {

		stock::writer message;

		message.add ( called.name ).add ( " needs a constant" );
		read_problem ( t, place, message );

		return -1;

	}

	int32_t amount = lanes_widen ( t, by.type, count );

	return lanes_make ( t, ir_type::V128, IR_LANES_66 | IR_LANES_BOTH | called.byte, 0, value, amount );

}

int32_t code::lanes_fuse ( translation& t, const lanes_function& called, const stock::list < int32_t >& given ) {

	const int32_t bytes [ 8 ] = { 0xC4, 0xE2, called.byte, called.form, 0xC2, 0x0F, 0x11, 0x00 };
	int32_t slot = lower_slot ( t, 16, 16 );
	stock::list < int32_t > values = given;
	ir_listing listing;

	for ( int32_t one : bytes )
		listing.bytes.push ( static_cast < uint8_t > ( one ) );

	for ( int32_t i = 0; i < given.count ( ); i++ )
		listing.inputs.push ( MACHINE_XMM0 + i );

	listing.inputs.push ( MACHINE_RAX );
	listing.clobbers = 1u << MACHINE_XMM0;
	values.push ( slot );
	ir_list ( *lower_function ( t ), stock::move ( listing ), values );

	return lower_load ( t, ir_type::V128, slot );

}

int32_t code::lanes_value ( translation& t, const lanes_function& called, ir_type result, const stock::list < int32_t >& given, int32_t place ) {

	int32_t a = given.empty ( ) ? -1 : given [ 0 ];
	int32_t b = given.count ( ) > 1 ? given [ 1 ] : -1;
	ir_type part = a >= 0 ? lower_function ( t )->values [ a ].type : ir_type::NONE;
	int32_t byte = called.byte;

	if ( byte == LANES_GIVEN ) {

		const ir_instruction last = lower_function ( t )->values [ given.back ( ) ];

		if ( last.op != ir_op::CONSTANT ) {

			stock::writer message;

			message.add ( "the last argument of " ).add ( called.name ).add ( " must be a constant" );
			read_problem ( t, place, message );

			return -1;

		}

		byte = static_cast < int32_t > ( last.number );

	}

	switch ( called.way ) {

		case lanes_way::MADE: return lanes_make ( t, result, called.form, byte, a, called.form & IR_LANES_BOTH ? b : -1 );
		case lanes_way::SWAPPED: return lanes_make ( t, result, called.form, byte, b, a );
		case lanes_way::WITH_ITSELF: return lanes_again ( t, called.form, byte, a );
		case lanes_way::KEPT: return result == ir_type::V128 ? a : lanes_make ( t, result, 0, 0, a, -1 );
		case lanes_way::ZERO: return lower_constant ( t, ir_type::V128, 0 );
		case lanes_way::WIDENED: return lanes_widen ( t, part, a );
		case lanes_way::SPREAD: return lanes_spread ( t, part, a );
		case lanes_way::LISTED: return lanes_list ( t, given, false );
		case lanes_way::LISTED_BACK: return lanes_list ( t, given, true );
		case lanes_way::LOADED: return lanes_again ( t, called.form, byte, lower_load ( t, ir_type::V128, a ) );
		case lanes_way::LOADED_LOW: return lanes_again ( t, called.form, byte, lanes_widen ( t, called.part, lower_load ( t, called.part, a ) ) );
		case lanes_way::SHIFTED: return lanes_shift ( t, called, a, b, place );
		case lanes_way::FUSED: return lanes_fuse ( t, called, given );

		case lanes_way::SWAPPED_LOW: {

			int32_t low = lanes_make ( t, result, called.form, byte, b, a );

			return lanes_make ( t, result, ( called.form & IR_LANES_F2 ) == IR_LANES_F2 ? LANES_MOVE_LOW_DOUBLE : LANES_MOVE_LOW_FLOAT, 0, a, low );

		}

		case lanes_way::COMPARED: {

			int32_t left = lanes_make ( t, called.part, 0, 0, a, -1 );
			int32_t right = lanes_make ( t, called.part, 0, 0, b, -1 );
			int32_t whether = lower_add ( t, static_cast < ir_op > ( called.form ), ir_type::B, left, right );

			return lower_add ( t, ir_op::EXTEND_U, result, whether );

		}

		case lanes_way::LOADED_INTO: {

			int32_t loaded = lanes_widen ( t, ir_type::F64, lower_load ( t, ir_type::F64, b ) );

			return lanes_make ( t, result, called.form, byte, a, loaded );

		}

		case lanes_way::STORED:

			lower_store ( t, a, lanes_again ( t, called.form, byte, b ) );

			break;

		case lanes_way::STORED_LOW:

			lower_store ( t, a, lanes_make ( t, called.part, 0, 0, lanes_again ( t, called.form, byte, b ), -1 ) );

			break;

		case lanes_way::FENCED:

			lower_add ( t, ir_op::FENCE, ir_type::NONE );

			break;

		case lanes_way::SKIPPED:

			break;

	}

	return -1;

}

code::operand code::lanes_call ( translation& t, const lanes_function& called, int32_t function_type, const stock::list < operand >& arguments, int32_t place ) {

	const type_entry type = types_at ( t.types, function_type );
	bool record = types_is_record ( t.types, type.base );
	stock::list < int32_t > given;
	operand made;

	for ( int32_t i = 0; i < type.count; i++ ) {

		int32_t taken = t.types.lists [ type.first + i ];
		int32_t value = calls_pass ( t, arguments [ i ], taken, place );

		given.push ( types_is_record ( t.types, taken ) ? lower_load ( t, ir_type::V128, value ) : value );

	}

	made.place = place;
	made.type = types_unqualified ( t.types, type.base );
	made.kind = record ? operand_kind::ADDRESS : operand_kind::VALUE;
	made.fresh = record;

	if ( !lower_live ( t ) )
		return made;

	int32_t value = lanes_value ( t, called, record ? ir_type::V128 : lower_type ( t, type.base ), given, place );

	if ( record ) {

		made.value = lower_slot ( t, 16, 16 );
		lower_store ( t, made.value, value );

	} else {

		made.value = value;

	}

	return made;

}