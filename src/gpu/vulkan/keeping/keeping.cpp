#include "gpu/vulkan/keeping/keeping.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"
#include "stock/memory/bytes/bytes.h"

bool gpu::vulkan_kept_fits ( const stock::list < uint8_t >& bytes, const vulkan_physical_device_properties& card ) {

	vulkan_pipeline_cache_header head;

	if ( bytes.count ( ) < static_cast < int32_t > ( sizeof ( head ) ) )
		return false;

	stock::bytes_copy ( &head, bytes.data ( ), sizeof ( head ) );

	return head.size >= sizeof ( head ) && head.version == VULKAN_PIPELINE_CACHE_HEADER_ONE && head.vendor == card.vendor && head.device == card.device && stock::bytes_equal ( head.id, card.pipeline_cache_id, sizeof ( head.id ) );

}

void gpu::vulkan_kept_open ( vulkan_state& state, const stock::list < uint8_t >* given ) {

	vulkan_calls& calls = state.calls;
	vulkan_pipeline_cache_create_info info;

	if ( given && vulkan_kept_fits ( *given, state.properties ) ) {

		info.data_bytes = static_cast < size_t > ( given->count ( ) );
		info.data = given->data ( );

	}

	if ( calls.create_pipeline_cache ( calls.device, &info, nullptr, &state.kept ) == VULKAN_SUCCESS )
		return;

	info = vulkan_pipeline_cache_create_info ( );

	if ( calls.create_pipeline_cache ( calls.device, &info, nullptr, &state.kept ) != VULKAN_SUCCESS )
		state.kept = nullptr;

}

bool gpu::vulkan_kept_copy ( void* native, stock::list < uint8_t >& out ) {

	vulkan_state& state = *static_cast < vulkan_device_state* > ( native )->opened;
	size_t size = 0;

	out.clear ( );

	if ( !state.kept || state.calls.pipeline_cache_data ( state.calls.device, state.kept, &size, nullptr ) != VULKAN_SUCCESS || size == 0 || size > GPU_KEPT_MOST )
		return false;

	out.resize ( static_cast < int32_t > ( size ) );

	if ( state.calls.pipeline_cache_data ( state.calls.device, state.kept, &size, out.data ( ) ) != VULKAN_SUCCESS )
		return false;

	out.resize ( static_cast < int32_t > ( size ) );

	return true;

}
int32_t gpu::vulkan_kept_found ( void* native ) {

	return static_cast < vulkan_device_state* > ( native )->opened->found.load ( );

}