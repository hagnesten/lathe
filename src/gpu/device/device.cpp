#include "gpu/device/device.h"
#include "gpu/vulkan/opening/opening.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/check/check.h"

constinit gpu::device_registry gpu::devices_now;

bool gpu::adapters_list ( backend_kind backend, bool overlays_off, stock::list < adapter >& into, stock::text& reason ) {

	into.clear ( );

	if ( backend == backend_kind::VULKAN )
		return vulkan_adapters ( overlays_off, into, reason );

	reason = stock::text ( "the reference backend is not built yet" );

	return false;

}

gpu::device gpu::device_open ( const device_options& options, stock::text& reason ) {

	device made;

	if ( devices_now.open ) {

		reason = stock::text ( "a device is already open; Lathe uses one per process" );

		return made;

	}

	if ( options.backend != backend_kind::VULKAN ) {

		reason = stock::text ( "the reference backend is not built yet" );

		return made;

	}

	device_record* record = stock::construct < device_record > ( stock::allocate ( sizeof ( device_record ), stock::memory_tag::GPU ) );

	record->backend = options.backend;
	record->native = vulkan_open ( options, record->chosen, record->limit, record->feature, reason );

	if ( !record->native ) {

		stock::destruct ( record );
		stock::release ( record );

		return made;

	}

	devices_now.generation = devices_now.generation + 1 == 0 ? 1 : devices_now.generation + 1;
	devices_now.open = record;
	made.value = devices_now.generation;
	reason = stock::text ( );

	return made;

}

void gpu::device_close ( device which ) {

	device_record* record = device_find ( which );

	if ( !record )
		return;

	vulkan_close ( static_cast < vulkan_state* > ( record->native ) );
	devices_now.open = nullptr;
	stock::destruct ( record );
	stock::release ( record );

}

bool gpu::device_valid ( device which ) {

	return device_find ( which ) != nullptr;

}

gpu::device_record* gpu::device_find ( device which ) {

	return devices_now.open && which.value != 0 && which.value == devices_now.generation ? devices_now.open : nullptr;

}

const gpu::adapter& gpu::device_adapter ( device which ) {

	device_record* record = device_find ( which );

	LATHE_CHECK ( record );

	return record->chosen;

}

const gpu::limits& gpu::device_limits ( device which ) {

	device_record* record = device_find ( which );

	LATHE_CHECK ( record );

	return record->limit;

}

const gpu::features& gpu::device_features ( device which ) {

	device_record* record = device_find ( which );

	LATHE_CHECK ( record );

	return record->feature;

}

const char* gpu::backend_name ( backend_kind backend ) {

	const char* names [ static_cast < int32_t > ( backend_kind::COUNT ) ] = { "vulkan", "reference" };

	return names [ static_cast < int32_t > ( backend ) ];

}

const char* gpu::adapter_kind_name ( adapter_kind kind ) {

	const char* names [ static_cast < int32_t > ( adapter_kind::COUNT ) ] = { "other", "integrated", "discrete", "virtual", "processor" };

	return names [ static_cast < int32_t > ( kind ) ];

}