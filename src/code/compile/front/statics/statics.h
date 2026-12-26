#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

#define STATICS_UNSTARTED 0
#define STATICS_STARTING -1
#define STATICS_DONE ( -2147483647 - 1 )
#define STATICS_START_SECTION ".CRT$XCU"
#define STATICS_GUARD_TAKE "__cxa_guard_acquire"
#define STATICS_GUARD_DONE "__cxa_guard_release"
#define STATICS_GUARD_DROP "__cxa_guard_abort"
#define STATICS_GUARD_SIZE 8
#define STATICS_TLS_INDEX "_tls_index"
#define STATICS_TLS_USED "_tls_used"
#define STATICS_TLS_OWN_INDEX "__lathe_tls_index"
#define STATICS_TLS_OWN_USED "__lathe_tls_used"
#define STATICS_TLS_START "__lathe_tls_start"
#define STATICS_TLS_END "__lathe_tls_end"
#define STATICS_TLS_CALLBACKS "__lathe_tls_callbacks"
#define STATICS_TLS_DIRECTORY_SIZE 40

namespace code {

	void statics_local ( translation& t, const specifiers& given );

	int32_t statics_type ( translation& t, const specifiers& given, const declarator& named );

	int32_t statics_declare ( translation& t, const declarator& named, int32_t type );

	bool statics_constexpr ( translation& t, const specifiers& given, const declarator& named );

	void statics_skip_initializer ( translation& t );

	int32_t statics_held ( translation& t, int32_t symbol, int32_t type );

	void statics_refer ( translation& t, int32_t symbol, int32_t type, int32_t place );

	void statics_one ( translation& t, const specifiers& given, declarator& named );

	int32_t statics_data ( translation& t, const stock::writer& name, int64_t size, int32_t align, int32_t owner );

	bool statics_constant ( translation& t, int32_t symbol, int32_t type, int32_t place );

	void statics_special_name ( const translation& t, int32_t symbol, const char* prefix, stock::writer& out );

	void statics_guard_name ( const translation& t, int32_t symbol, stock::writer& out );

	int32_t statics_guard ( translation& t, int32_t variable_index, int32_t symbol, int32_t owner );

	void statics_let_guard ( translation& t, int32_t guard );

	void statics_guarded_called ( translation& t, int32_t variable_index, int32_t symbol, int32_t type, bool has_initializer, int32_t place );

	void statics_guarded ( translation& t, int32_t variable_index, int32_t symbol, int32_t type, bool has_initializer, int32_t place );

	void statics_build ( translation& t, int32_t variable_index, int32_t symbol, int32_t type, bool has_initializer, int32_t place );

	bool statics_global ( translation& t, int32_t variable_index, int32_t type, bool has_initializer, int32_t place );

	void statics_start ( translation& t, int32_t variable_index );

	void statics_emit_starter ( translation& t, int32_t function_index );

	void statics_at_exit ( translation& t, int32_t variable_index, int32_t place );

	int32_t statics_destroyer ( translation& t, int32_t variable_index, int32_t place );

	void statics_emit_destroyer ( translation& t, int32_t function_index );

	int32_t statics_nothing ( translation& t );

	void statics_make_thread ( translation& t, int32_t symbol );

	int32_t statics_replaceable ( translation& t, const char* name, int32_t own );

	int32_t statics_thread_support ( translation& t );

	int32_t statics_support_symbol ( translation& t, const char* name, ir_symbol_kind kind, const char* section, int64_t size, int32_t align );

}