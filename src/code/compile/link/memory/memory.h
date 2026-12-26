#pragma once

#include "code/compile/middle/ir/ir.h"
#include "code/compile/back/generate/generate.h"
#include "stock/strings/writer/writer.h"

#define MEMORY_COOKIE_DEFAULT 0x00002B992DDFA232ll
#define MEMORY_THUNK_SIZE 16
#define MEMORY_ARM_LOAD 0x58000050u
#define MEMORY_ARM_JUMP 0xD61F0200u

namespace code {

	struct memory_external {

		const char* name = "";
		void* address = nullptr;

	};

	struct memory_image {

		uint8_t* base = nullptr;
		int64_t size = 0;
		int64_t code_size = 0;
		stock::list < int64_t > addresses;

	};

	bool memory_load ( const ir_module& module, const generated_unit& code, const memory_external* externals, int32_t external_count, memory_image& out, stock::writer& why );

	void memory_unload ( memory_image& image );

	void* memory_address ( const memory_image& image, const ir_module& module, const char* name );

}