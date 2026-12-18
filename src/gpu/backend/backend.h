#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"

namespace gpu {

	struct device_options;

	struct adapter;

	struct limits;

	struct features;

	struct backend_calls {

		void* ( *open ) ( const device_options& options, adapter& chosen, limits& limit, features& feature, stock::text& reason ) = nullptr;
		void ( *close ) ( void* native ) = nullptr;
		void ( *wait_idle ) ( void* native ) = nullptr;
		bool ( *format_usable ) ( void* native, format which, uint32_t uses ) = nullptr;
		void ( *memory_used ) ( void* native, memory_totals& into ) = nullptr;
		void* ( *buffer_make ) ( void* native, const buffer_desc& desc, const char* name, uint8_t*& mapped ) = nullptr;
		void ( *buffer_drop ) ( void* native, void* object ) = nullptr;
		void ( *buffer_invalidate ) ( void* native, void* object, int64_t offset, int64_t size ) = nullptr;
		void* ( *texture_make ) ( void* native, const texture_desc& desc, const char* name ) = nullptr;
		void ( *texture_drop ) ( void* native, void* object ) = nullptr;
		void* ( *view_make ) ( void* native, void* texture_object, const texture_desc& texture, const view_desc& desc ) = nullptr;
		void ( *view_drop ) ( void* native, void* object ) = nullptr;
		void* ( *sampler_make ) ( void* native, const sampler_desc& desc, const char* name ) = nullptr;
		void ( *sampler_drop ) ( void* native, void* object ) = nullptr;
		uint64_t ( *completed ) ( void* native ) = nullptr;
		bool ( *wait_for ) ( void* native, uint64_t value, int64_t timeout ) = nullptr;
		void ( *slot_reset ) ( void* native, int32_t slot ) = nullptr;
		void* ( *commands_begin ) ( void* native, int32_t slot ) = nullptr;
		uint64_t ( *commands_submit ) ( void* native, void* list ) = nullptr;
		uint64_t ( *signal ) ( void* native ) = nullptr;
		void ( *copy_buffer ) ( void* native, void* list, void* from, int64_t from_offset, void* to, int64_t to_offset, int64_t size ) = nullptr;
		void ( *fill_buffer ) ( void* native, void* list, void* target, int64_t offset, int64_t size, uint32_t value ) = nullptr;
		void ( *copy_buffer_texture ) ( void* native, void* list, void* buffer_object, void* texture_object, const texture_desc& texture, const texture_copy& region, bool into_texture ) = nullptr;
		void ( *clear_texture ) ( void* native, void* list, void* texture_object, const texture_desc& texture, const clear_value& value ) = nullptr;

	};

}