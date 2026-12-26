#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/writer/writer.h"
#include "code/reflect/model/model.h"

namespace code {

	void emit_module ( const model& of, stock::writer& out, bool guarded = false );

	void emit_guard ( stock::writer& out );

	bool emit_waits ( const model& of, int32_t record, const stock::list < uint8_t >& placed );

	void emit_order ( const model& of, stock::list < int32_t >& out );

	void emit_runtime ( stock::writer& out );

	void emit_type ( const model& of, int32_t index, stock::writer& out );

	void emit_system ( const model& of, int32_t index, stock::writer& out );

	void emit_block ( const model& of, int32_t index, stock::writer& out );

	void emit_importer ( const model& of, int32_t index, stock::writer& out );

	void emit_check ( const model& of, int32_t index, stock::writer& out );

	void emit_errand_call ( const model& of, int32_t index, stock::writer& out );

	void emit_errand ( const model& of, int32_t index, stock::writer& out );

	void emit_trial ( const model_trial& one, stock::writer& out );

	void emit_words ( const char* before, const stock::text& words, stock::writer& out );

	stock::text emit_called ( const stock::text& name );

	void emit_glue ( const model& of, int32_t index, stock::writer& out, bool guarded = false );

	stock::text emit_bare ( const stock::text& type_text );

	const char* emit_kind_name ( model_kind kind );

	const char* emit_role_name ( model_role role );

	const char* emit_phase_name ( model_phase when );

}