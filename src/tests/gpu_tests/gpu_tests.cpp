#include "tests/gpu_tests/gpu_tests.h"
#include "stock/strings/writer/writer.h"
#include "os/process/console/console.h"
#include "os/process/machine_lock/machine_lock.h"

void tests::gpu_skipped ( const char* test, const char* why ) {

	stock::writer line;

	line.add ( "  " ).add ( test ).add ( " skipped: " ).add ( why ).letter ( '\n' );
	os::console_write ( line.get ( ), line.size ( ) );

}

bool tests::gpu_any_usable ( const stock::list < gpu::adapter >& adapters ) {

	for ( const gpu::adapter& each : adapters )
		if ( each.usable )
			return true;

	return false;

}

bool tests::gpu_lock ( const char* test, gpu_session& session ) {

	session.lock = os::machine_lock ( "lathe_gpu", GPU_TESTS_LOCK_WAIT );

	if ( !session.lock ) {

		gpu_skipped ( test, "the machine-wide GPU lock was not free" );

		return false;

	}

	stock::text reason;

	if ( !gpu::adapters_list ( gpu::backend_kind::VULKAN, true, session.adapters, reason ) || !gpu_any_usable ( session.adapters ) ) {

		gpu_skipped ( test, reason.empty ( ) ? "no Vulkan device can be used" : reason.get ( ) );
		os::machine_unlock ( session.lock );
		session.lock = nullptr;

		return false;

	}

	return true;

}

bool tests::gpu_begin ( const char* test, check& report, gpu_session& session ) {

	if ( !gpu_lock ( test, session ) )
		return false;

	gpu::device_options options;
	stock::text reason;

	options.overlays_off = true;
	session.device = gpu::device_open ( options, reason );

	if ( !gpu::device_valid ( session.device ) ) {

		stock::writer line;

		line.add ( "the device did not open: " ).add ( reason );
		report.expect ( false, line.get ( ) );
		gpu_end ( session );

		return false;

	}

	return true;

}

void tests::gpu_end ( gpu_session& session ) {

	gpu::device_close ( session.device );
	session.device = gpu::device ( );
	os::machine_unlock ( session.lock );
	session.lock = nullptr;

}

void tests::gpu_adapters_list_with_names_and_reasons ( check& report ) {

	gpu_session session;

	if ( !gpu_lock ( "gpu_adapters_list_with_names_and_reasons", session ) )
		return;

	bool described = true;
	bool reasoned = true;

	for ( int32_t i = 0; i < session.adapters.count ( ); i++ ) {

		const gpu::adapter& each = session.adapters [ i ];

		described = described && each.index == i && !each.name.empty ( ) && each.api_major >= 1;
		reasoned = reasoned && ( each.usable ? each.unusable.empty ( ) && ( each.api_major > 1 || each.api_minor >= 3 ) : !each.unusable.empty ( ) );

	}

	report.expect ( described, "every adapter has its index, a name and a Vulkan version" );
	report.expect ( reasoned, "usable adapters have 1.3 and no reason, unusable ones say why" );
	gpu_end ( session );

}

void tests::gpu_device_opens_the_discrete_adapter_first ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_device_opens_the_discrete_adapter_first", report, session ) )
		return;

	bool discrete = false;

	for ( const gpu::adapter& each : session.adapters )
		discrete = discrete || ( each.usable && each.kind == gpu::adapter_kind::DISCRETE );

	const gpu::adapter& chosen = gpu::device_adapter ( session.device );

	report.expect ( chosen.usable, "the chosen adapter is usable" );
	report.expect ( !discrete || chosen.kind == gpu::adapter_kind::DISCRETE, "a discrete adapter is chosen when there is one" );
	report.expect ( chosen.index >= 0 && chosen.index < session.adapters.count ( ) && session.adapters [ chosen.index ].name == chosen.name, "the chosen adapter is the one listed at its index" );
	gpu_end ( session );

}

void tests::gpu_device_reports_limits_and_features ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_device_reports_limits_and_features", report, session ) )
		return;

	const gpu::limits& most = gpu::device_limits ( session.device );
	const gpu::features& has = gpu::device_features ( session.device );

	report.expect ( most.texture_2d_most >= 4096 && most.texture_3d_most >= 256 && most.texture_cube_most >= 4096 && most.texture_layers_most >= 256, "texture sizes meet the Vulkan minimums" );
	report.same ( most.draw_data_most, GPU_DRAW_DATA_MOST, "128 bytes of draw data" );
	report.same ( most.bind_sets_most, GPU_BIND_SETS_MOST, "four bind sets" );
	report.expect ( most.color_targets_most >= 4 && most.color_targets_most <= GPU_COLOR_TARGETS_MOST, "four to eight color targets" );
	report.expect ( most.uniform_range_most >= 16384 && most.storage_range_most >= 134217728, "uniform and storage ranges meet the minimums" );
	report.expect ( most.vertex_attributes_most >= 16 && most.vertex_buffers_most >= 16 && most.vertex_stride_most >= 2048, "vertex input meets the minimums" );
	report.expect ( most.compute_group_threads_most >= 128 && most.compute_group_size_most [ 0 ] >= 128 && most.compute_groups_most [ 0 ] >= 65535 && most.compute_shared_bytes_most >= 16384, "compute meets the minimums" );
	report.expect ( most.uniform_offset_alignment >= 1 && most.uniform_offset_alignment <= 256 && most.storage_offset_alignment >= 1 && most.storage_offset_alignment <= 256, "offset alignments are at most 256" );
	report.expect ( ( most.color_sample_counts & 1 ) != 0 && ( most.color_sample_counts & 4 ) != 0, "one and four samples are offered" );
	report.expect ( most.timestamp_nanoseconds > 0 || !has.timestamps, "timestamps have a period" );
	report.expect ( !has.mesh_shaders && !has.ray_tracing, "mesh shaders and ray tracing are not offered yet" );
	report.expect ( gpu::device_adapter ( session.device ).memory_bytes > 0, "the adapter has memory" );
	gpu_end ( session );

}

void tests::gpu_device_open_refuses_bad_choices ( check& report ) {

	gpu_session session;

	if ( !gpu_lock ( "gpu_device_open_refuses_bad_choices", session ) )
		return;

	gpu::device_options options;
	stock::text reason;

	options.overlays_off = true;
	options.adapter = session.adapters.count ( ) + 3;

	gpu::device none = gpu::device_open ( options, reason );

	report.expect ( !gpu::device_valid ( none ) && none.value == 0, "a missing adapter index gives no device" );
	report.expect ( reason.find ( "was asked for" ) >= 0, "and says the index was asked for" );
	options.adapter = GPU_ADAPTER_ANY;
	options.adapter_named = "no adapter is called this";
	none = gpu::device_open ( options, reason );
	report.expect ( !gpu::device_valid ( none ) && reason.find ( "in its name" ) >= 0, "a name nobody has gives no device and says so" );
	options.adapter_named = nullptr;
	options.backend = gpu::backend_kind::REFERENCE;
	options.adapter = 4;
	none = gpu::device_open ( options, reason );
	report.expect ( !gpu::device_valid ( none ) && reason.find ( "one adapter" ) >= 0, "the reference backend has only adapter 0" );
	options.adapter = GPU_ADAPTER_ANY;
	options.backend = gpu::backend_kind::VULKAN;

	for ( int32_t i = 0; i < session.adapters.count ( ); i++ ) {

		if ( session.adapters [ i ].usable )
			continue;

		options.adapter = i;
		none = gpu::device_open ( options, reason );
		report.expect ( !gpu::device_valid ( none ) && reason.find ( session.adapters [ i ].unusable.get ( ) ) >= 0, "an unusable adapter is refused with its reason" );

	}

	options.adapter = GPU_ADAPTER_ANY;
	session.device = gpu::device_open ( options, reason );
	report.expect ( gpu::device_valid ( session.device ), "the default device opens" );
	none = gpu::device_open ( options, reason );
	report.expect ( !gpu::device_valid ( none ) && reason.find ( "already open" ) >= 0, "a second device is refused while one is open" );
	report.expect ( gpu::device_valid ( session.device ), "and the first stays open" );
	gpu_end ( session );

}

void tests::gpu_device_opens_by_index_and_by_name ( check& report ) {

	gpu_session session;

	if ( !gpu_lock ( "gpu_device_opens_by_index_and_by_name", session ) )
		return;

	gpu::device_options options;
	stock::text reason;
	int32_t last = -1;

	options.overlays_off = true;

	for ( int32_t i = 0; i < session.adapters.count ( ); i++ )
		if ( session.adapters [ i ].usable )
			last = i;

	options.adapter = last;
	session.device = gpu::device_open ( options, reason );
	report.expect ( gpu::device_valid ( session.device ) && gpu::device_adapter ( session.device ).index == last, "the adapter asked for by index is opened" );
	gpu::device_close ( session.device );

	stock::text part = session.adapters [ last ].name.part ( 0, 6 );

	options.adapter = GPU_ADAPTER_ANY;
	options.adapter_named = part.get ( );
	session.device = gpu::device_open ( options, reason );
	report.expect ( gpu::device_valid ( session.device ) && gpu::device_adapter ( session.device ).name.find ( part.get ( ) ) >= 0, "the adapter asked for by part of its name is opened" );
	gpu_end ( session );

}

void tests::gpu_device_handles_go_stale_after_close ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_device_handles_go_stale_after_close", report, session ) )
		return;

	gpu::device first = session.device;
	gpu::device_options options;
	stock::text reason;

	gpu::device_close ( first );
	report.expect ( !gpu::device_valid ( first ), "a closed device is no longer valid" );
	gpu::device_close ( first );
	options.overlays_off = true;
	session.device = gpu::device_open ( options, reason );
	report.expect ( gpu::device_valid ( session.device ), "a device opens again after closing" );
	report.expect ( session.device.value != first.value && !gpu::device_valid ( first ), "the old handle stays stale" );
	report.expect ( !gpu::device_valid ( gpu::device ( ) ), "the empty handle is never valid" );
	gpu_end ( session );

}

void tests::gpu_tests ( suite& into ) {

	into.add ( "gpu_adapters_list_with_names_and_reasons", gpu_adapters_list_with_names_and_reasons );
	into.add ( "gpu_device_opens_the_discrete_adapter_first", gpu_device_opens_the_discrete_adapter_first );
	into.add ( "gpu_device_reports_limits_and_features", gpu_device_reports_limits_and_features );
	into.add ( "gpu_device_open_refuses_bad_choices", gpu_device_open_refuses_bad_choices );
	into.add ( "gpu_device_opens_by_index_and_by_name", gpu_device_opens_by_index_and_by_name );
	into.add ( "gpu_device_handles_go_stale_after_close", gpu_device_handles_go_stale_after_close );

}