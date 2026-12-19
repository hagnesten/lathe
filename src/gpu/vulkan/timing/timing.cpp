#include "gpu/vulkan/timing/timing.h"
#include "stock/memory/bytes/bytes.h"

bool gpu::vulkan_timestamps_ready ( void* native, stock::text& why ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;

	if ( state.timestamps )
		return true;

	if ( state.opened->timestamp_bits == 0 ) {

		why = stock::text ( "the graphics card's queue writes no timestamps" );

		return false;

	}

	if ( !state.opened->host_query_reset || !calls.reset_query_pool || !calls.create_query_pool || !calls.command_write_timestamp || !calls.query_results ) {

		why = stock::text ( "the Vulkan device cannot reset timestamp queries from the processor (hostQueryReset is off)" );

		return false;

	}

	vulkan_query_pool_create_info info;

	info.query_type = VULKAN_QUERY_TIMESTAMP;
	info.count = static_cast < uint32_t > ( VULKAN_SLOTS * VULKAN_STAMPS_PER_SLOT );

	if ( calls.create_query_pool ( calls.device, &info, nullptr, &state.timestamps ) != VULKAN_SUCCESS ) {

		state.timestamps = nullptr;
		why = stock::text ( "the Vulkan timestamp query pool could not be made" );

		return false;

	}

	calls.reset_query_pool ( calls.device, state.timestamps, 0, info.count );

	return true;

}

bool gpu::vulkan_timestamp_write ( void* native, void* list, int32_t slot, int32_t index ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );

	if ( !state.timestamps || slot < 0 || slot >= VULKAN_SLOTS || index < 0 || index >= VULKAN_STAMPS_PER_SLOT )
		return false;

	state.opened->calls.command_write_timestamp ( static_cast < vulkan_command_buffer > ( list ), VULKAN_STAGE_ALL_COMMANDS, state.timestamps, static_cast < uint32_t > ( slot * VULKAN_STAMPS_PER_SLOT + index ) );

	return true;

}

bool gpu::vulkan_timestamps_read ( void* native, int32_t slot, int32_t count, uint64_t* into ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;

	if ( !state.timestamps || slot < 0 || slot >= VULKAN_SLOTS || count <= 0 || count > VULKAN_STAMPS_PER_SLOT || !into )
		return false;

	stock::bytes_zero ( into, static_cast < int64_t > ( count ) * 8 );

	int32_t result = calls.query_results ( calls.device, state.timestamps, static_cast < uint32_t > ( slot * VULKAN_STAMPS_PER_SLOT ), static_cast < uint32_t > ( count ), static_cast < size_t > ( count ) * 8, into, 8, VULKAN_QUERY_RESULT_64 );

	if ( result != VULKAN_SUCCESS && result != VULKAN_NOT_READY )
		return false;

	uint32_t bits = state.opened->timestamp_bits;
	uint64_t mask = bits >= 64 ? ~0ull : ( 1ull << bits ) - 1ull;

	for ( int32_t i = 0; i < count; i++ )
		into [ i ] &= mask;

	return true;

}

void gpu::vulkan_timestamps_reset ( vulkan_device_state& state, int32_t slot ) {

	if ( state.timestamps && slot >= 0 && slot < VULKAN_SLOTS )
		state.opened->calls.reset_query_pool ( state.opened->calls.device, state.timestamps, static_cast < uint32_t > ( slot * VULKAN_STAMPS_PER_SLOT ), static_cast < uint32_t > ( VULKAN_STAMPS_PER_SLOT ) );

}

void gpu::vulkan_timestamps_close ( vulkan_device_state& state ) {

	if ( state.timestamps )
		state.opened->calls.destroy_query_pool ( state.opened->calls.device, state.timestamps, nullptr );

	state.timestamps = nullptr;

}