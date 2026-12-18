# GPU

`src/gpu` is the one interface the engine draws through. The design is [docs/design/gpu.md](../design/gpu.md). Vulkan 1.3 is the first backend; its API is declared by hand in `src/gpu/vulkan_api` and the library is loaded at run time, so nothing about Vulkan is needed to build Lathe.

## Opening a device

`gpu/device/device.h`.

```cpp
gpu::device_options options;
stock::text reason;

gpu::device device = gpu::device_open ( options, reason );

if ( !gpu::device_valid ( device ) )
	report ( reason );

const gpu::limits& most = gpu::device_limits ( device );
const gpu::features& has = gpu::device_features ( device );

gpu::device_close ( device );
```

| Field of `device_options` | Meaning |
| --- | --- |
| `backend` | `backend_kind::VULKAN`. `REFERENCE` is refused until the processor reference exists. |
| `adapter` | An index from `adapters_list`, or `GPU_ADAPTER_ANY` to let the layer pick. |
| `adapter_named` | Picks the first adapter whose name contains this text (case matters). Used when `adapter` is `GPU_ADAPTER_ANY`. |
| `overlays_off` | Sets `VK_LOADER_LAYERS_DISABLE=~implicit~` in the process before the loader is used, so overlay and capture layers installed on the machine stay out. The self-tests always set it. |
| `application` | The application name handed to the driver. |

Without a choice, the layer takes a usable discrete adapter first, then integrated, virtual, other and processor ones; among adapters of one kind it takes the one with the most device memory.

An adapter is usable when it offers Vulkan 1.3, a queue that draws and computes, dynamic rendering, synchronization2, descriptor indexing, scalar block layout and timeline semaphores. `adapters_list ( backend, overlays_off, into, reason )` lists every adapter with its index, name, kind, vendor and device ids, Vulkan version, driver version, device memory and shared memory, and for an unusable one the reason (`supports Vulkan 1.2 only; 1.3 is needed`, `lacks dynamic rendering, timeline semaphores`).

Opening fails with a reason and an empty handle when:

| Case | Reason starts with |
| --- | --- |
| No Vulkan driver | `vulkan-1.dll was not found` |
| Loader older than 1.3 | `the Vulkan loader is version` |
| No driver takes 1.3 | `no Vulkan driver accepts version 1.3` |
| No adapter at all | `no Vulkan device was found` |
| No usable adapter | `no Vulkan device can be used:` followed by each adapter's reason |
| The asked-for adapter does not exist or cannot be used | `adapter N was asked for`, `no adapter has "..." in its name`, or the adapter's name and reason |
| A device is already open | `a device is already open` |
| The driver refuses the device | `the Vulkan device on ... could not be created` with the Vulkan result name |

One device is open per process. A `device` is a 32-bit handle; it carries a generation, so a handle kept after `device_close` is no longer valid, even when another device has opened since. Closing a stale handle does nothing.

The library stays loaded after the first open; closing a device destroys its Vulkan device and instance only.

### What is turned on

The Vulkan device gets one queue from the first family that draws and computes. Every feature the adapter offers is turned on except robust buffer and image access, sparse resources, protected memory and the capture-replay and multi-device forms of buffer addresses. Instance extensions `VK_KHR_surface`, `VK_KHR_win32_surface`, `VK_EXT_debug_utils` and `VK_EXT_swapchain_colorspace`, and device extensions `VK_KHR_swapchain` and `VK_EXT_hdr_metadata`, are turned on when offered.

### Limits

| Field | Meaning |
| --- | --- |
| `texture_2d_most`, `texture_3d_most`, `texture_cube_most`, `texture_layers_most` | Largest texture sizes and layer count |
| `uniform_range_most`, `storage_range_most` | Largest uniform and storage buffer range a bind set can see |
| `draw_data_most` | Bytes of inline draw data, at most `GPU_DRAW_DATA_MOST` (128) |
| `bind_sets_most` | Bind sets per pipeline, at most `GPU_BIND_SETS_MOST` (4) |
| `color_targets_most` | Color targets per pass, at most `GPU_COLOR_TARGETS_MOST` (8) |
| `vertex_attributes_most`, `vertex_buffers_most`, `vertex_stride_most` | Vertex input limits |
| `compute_groups_most`, `compute_group_size_most`, `compute_group_threads_most`, `compute_shared_bytes_most` | Dispatch and group limits |
| `viewport_most` | Largest viewport |
| `anisotropy_most` | Largest sampler anisotropy |
| `color_sample_counts`, `depth_sample_counts` | Sample counts offered, as bits (1, 2, 4, 8, ...) |
| `uniform_offset_alignment`, `storage_offset_alignment` | Alignment of buffer ranges in bind sets |
| `copy_offset_alignment`, `copy_row_alignment` | Best alignment for buffer and texture copies |
| `timestamp_nanoseconds` | Nanoseconds per timestamp tick |

### Features

`features` says which optional parts the adapter has: block compression (`compression_bc`, `compression_astc`, `compression_etc2`), `anisotropy`, `cube_arrays`, `independent_blend`, `dual_source_blend`, `multi_draw_indirect`, `indirect_first_instance`, `indirect_count`, `wireframe`, `depth_clamp`, `sample_shading`, shader number types (`shader_int64`, `shader_int16`, `shader_int8`, `shader_float64`, `shader_float16`), `storage_without_format`, `bindless` (runtime arrays, partly bound sets, update after bind and non-uniform indexing together), `buffer_addresses`, `timestamps`, `surfaces` (swap chains on this system), `hdr` (HDR color spaces and metadata) and `names` (object names and labels shown in capture tools). `mesh_shaders` and `ray_tracing` are false until a backend offers them.

## Vulkan declarations

`gpu/vulkan_api/vulkan_api.h` holds the structures, constants and function types Lathe uses, written from the Vulkan specification. Constants are `VULKAN_` macros; structures are `gpu::vulkan_*` with every member given its default and `sType` filled in, so a structure is ready to use once its own fields are set. Sizes of the larger structures are checked with `static_assert`.

`gpu/vulkan/calls` loads `vulkan-1.dll`, fetches instance functions through `vkGetInstanceProcAddr` and device functions through `vkGetDeviceProcAddr`, and keeps them in a `vulkan_calls` table per device. `vulkan_result_name` turns a result into its specification name for messages.

## Tests

Every test that opens a device first takes the machine-wide lock `lathe_gpu`, turns overlay layers off, and reports itself skipped (not failed) when no Vulkan adapter can be used.

| Test | Shows |
| --- | --- |
| `gpu_adapters_list_with_names_and_reasons` | Every adapter has its index, a name and a version; unusable ones say why |
| `gpu_device_opens_the_discrete_adapter_first` | The default pick is a discrete adapter when one is usable |
| `gpu_device_reports_limits_and_features` | Limits meet the Vulkan minimums; draw data is 128 bytes, four bind sets |
| `gpu_device_open_refuses_bad_choices` | Missing indexes, unknown names, unusable adapters, the reference backend and a second device are refused with reasons |
| `gpu_device_opens_by_index_and_by_name` | An adapter can be chosen by index and by part of its name |
| `gpu_device_handles_go_stale_after_close` | Handles go stale after closing and stay stale after a new open |