#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"

#define GPU_TESTS_LOCK_WAIT 600000000000ll

namespace tests {

	struct gpu_session {

		void* lock = nullptr;
		gpu::device device;
		stock::list < gpu::adapter > adapters;

	};

	void gpu_skipped ( const char* test, const char* why );

	bool gpu_lock ( const char* test, gpu_session& session );

	bool gpu_begin ( const char* test, check& report, gpu_session& session );

	void gpu_end ( gpu_session& session );

	bool gpu_any_usable ( const stock::list < gpu::adapter >& adapters );

	void gpu_adapters_list_with_names_and_reasons ( check& report );

	void gpu_device_opens_the_discrete_adapter_first ( check& report );

	void gpu_device_reports_limits_and_features ( check& report );

	void gpu_device_open_refuses_bad_choices ( check& report );

	void gpu_device_opens_by_index_and_by_name ( check& report );

	void gpu_device_handles_go_stale_after_close ( check& report );

	void gpu_tests ( suite& into );

}