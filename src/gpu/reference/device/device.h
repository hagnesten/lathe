#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/reference/objects/objects.h"

#define REFERENCE_ROWS_AT_ONCE 4
#define REFERENCE_SLANT_MOST 16.0f

namespace gpu {

	void reference_adapter_fill ( adapter& into );

	bool reference_adapters ( stock::list < adapter >& into );

	void* reference_open ( const device_options& options, adapter& chosen, limits& limit, features& feature, stock::text& reason );

	void reference_close ( void* native );

	jobs::pool* reference_rows ( reference_device& device );

	void reference_wait_idle ( void* native );

	bool reference_device_lost ( void* native );

	bool reference_format_usable ( void* native, format which, uint32_t uses );

	void reference_memory_used ( void* native, memory_totals& into );

	uint64_t reference_completed ( void* native );

	bool reference_wait_for ( void* native, uint64_t value, int64_t timeout );

	uint64_t reference_signal ( void* native );

	void* reference_surface_make ( void* native, const surface_desc& desc, surface_images& images, stock::text& reason );

	void reference_surface_drop ( void* native, void* object );

	int32_t reference_surface_acquire ( void* native, void* object, surface_images& images, bool& remade );

	void reference_surfaces_present ( void* native, void* const* objects, const int32_t* indices, int32_t count );

	bool reference_surface_metadata ( void* native, void* object, const hdr_metadata& given );

	bool reference_pipelines_copy ( void* native, stock::list < uint8_t >& out );

	int32_t reference_pipelines_found ( void* native );

}