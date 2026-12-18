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
| `backend` | `backend_kind::VULKAN`, or `REFERENCE` for the processor reference, which needs no GPU (see [The reference backend](#the-reference-backend)). |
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

## Handles and backends

Every object is a 32-bit handle: a 20-bit index and a 12-bit generation (`gpu/handles`). A destroyed or never-made handle finds nothing, so using it is refused instead of crashing, and a slot reused later has a new generation so old copies of the handle stay dead.

The front functions in `gpu/resources` and `gpu/frames` check their arguments and then call the backend through one table of function pointers (`gpu/backend`). The Vulkan backend fills it in `gpu/vulkan/table` and the reference backend in `gpu/reference/table`.

## Formats

`gpu::format` lists the formats the layer knows: 8, 16 and 32-bit unsigned and signed normalized, integer and float formats in one to four channels, sRGB forms, `BGRA8`, `RGB10A2`, `RG11B10_FLOAT`, `RGB9E5_FLOAT`, four depth formats, BC1 to BC7 and ASTC 4x4, 6x6 and 8x8. `format_about` gives each one's block size in bytes and pixels, channels, bits, number kind and packing. `format_encode` turns a `clear_value` into the exact bytes the format stores (rounding to nearest, sRGB by the standard curve, half floats, the packed and shared-exponent forms), and `format_encode_depth` does the same for depth. `format_decode` is the inverse: stored bytes to a `clear_value`, with normalized and sRGB values turned back into linear floats and depth into `depth`. `format_usable ( device, format, uses )` says whether the device can use a format for the given uses.

## Resources

| Object | Made from | Notes |
| --- | --- | --- |
| `buffer` | `buffer_desc`: size, uses (`GPU_BUFFER_VERTEX`, `INDEX`, `UNIFORM`, `STORAGE`, `INDIRECT`, copies), memory | `memory_kind::GPU` lives on the GPU; `UPLOAD` and `READBACK` are mapped for the processor (`buffer_mapped`) |
| `texture` | `texture_desc`: kind (`FLAT`, `FLAT_ARRAY`, `VOLUME`, `CUBE`, `CUBE_ARRAY`), format, size, mips, layers, samples, uses | Checked by `texture_desc_valid`, which says what is wrong. A texture that can be read or drawn into gets a view of all of it (`texture_view`). |
| `view` | `view_desc`: a texture, kind, format of the same size, mip and layer ranges, depth or stencil part | |
| `sampler` | `sampler_desc`: filters, mip filter, address modes (repeat, mirror, clamp, three borders), anisotropy, comparison, LOD range and bias | |

`destroy` never frees at once: the object is buried with the current frame number and freed at the start of the first frame after the GPU has finished that frame. A destroyed handle is refused straight away.

GPU memory is taken from the system in 64 MB blocks per memory type and kind and split by the layer itself (first fit with merging of neighbors); buffers and images never share a block, and anything of 32 MB or more gets an allocation of its own. Empty blocks beyond the fourth go back to the system. `memory_used ( device )` gives bytes in use and reserved per kind and the number of blocks.

## Frames and copies

```cpp
gpu::frame_begin ( device );
gpu::commands list = gpu::commands_begin ( device );
gpu::upload_to_texture ( list, picture, 0, 0, pixels, 0 );
gpu::copy_to_buffer ( list, picture, readback, region );
uint64_t ticket = gpu::commands_submit ( device, list );
gpu::frame_end ( device );
gpu::read ( device, readback, ticket, 0, into, size, true );
```

| Call | Does |
| --- | --- |
| `frame_begin`, `frame_end` | Two frames may be in flight. `frame_begin` waits only when the GPU is two frames behind, then reuses that frame's command lists and upload memory and frees what was buried. `frame_end` submits any list still open. |
| `commands_begin`, `commands_submit` | A command list belongs to the frame it was begun in. Submitting returns a ticket: a value of the device's timeline semaphore. |
| `finished ( ticket )`, `wait_for ( ticket )`, `wait_idle` | Whether the GPU has reached a ticket, and waiting for it |
| `upload ( device, size, alignment )` | A slice of this frame's upload memory to write into; no buffer per upload. Upload memory grows in 16 MB chunks. |
| `upload_to_buffer`, `upload_to_texture` | Copy bytes into upload memory and record the copy in one call |
| `copy_buffer`, `fill_buffer`, `copy_to_texture`, `copy_to_buffer`, `clear_texture` | Recorded copies and clears. Regions are checked against sizes, mips, layers, block alignment and parts. |
| `read ( device, buffer, ticket, offset, into, size, wait )` | Takes bytes out of a readback buffer once the GPU has reached the ticket; never blocks unless asked |

## Shaders and pipelines

| Object | Made from | Notes |
| --- | --- | --- |
| `shader` | `shader_desc`: stage (`VERTEX`, `PIXEL`, `COMPUTE`), SPIR-V words, entry name | Words that do not start with the SPIR-V magic number are refused |
| `bind_layout` | Up to 16 entries: slot, kind (`UNIFORM_BUFFER`, `STORAGE_BUFFER`, `SAMPLED_TEXTURE`, `STORAGE_TEXTURE`, `SAMPLER`), stages, count | |
| `bind_set` | A layout and one `bind_item` per entry: a buffer range, a view or a sampler | Each item is checked against its entry's kind and the resource's uses. Sets come from descriptor pools of 256 sets that the layer adds as needed. |
| `pipeline` | `pipeline_desc`: vertex and pixel shaders (or a compute shader), up to four bind layouts, draw data size (up to 128 bytes, in whole words), vertex streams and attributes, shape, culling, wireframe, up to eight color formats with blending each, a depth format with test, write and comparison, samples | `blend_alpha`, `blend_premultiplied` and `blend_add` give the common blend settings. Viewport, scissor, blend constants and stencil reference are set while drawing. |

## Passes and draws

```cpp
gpu::pass_desc pass;

pass.colors [ 0 ].target = gpu::texture_view ( device, picture );
pass.colors [ 0 ].clear.real [ 3 ] = 1.0f;
pass.color_count = 1;
pass.width = 1280;
pass.height = 720;
gpu::pass_begin ( list, pass );
gpu::pipeline_set ( list, sprites );
gpu::bind_set_use ( list, 0, frame_set );
gpu::draw_data ( list, &constants, sizeof ( constants ) );
gpu::draw ( list, 6, count );
gpu::pass_end ( list );
```

A pass has up to eight color targets and a depth target, each with a load choice (`LOAD`, `CLEAR`, `DISCARD`), a store choice and a clear value, and optionally a view to resolve a multisampled target into. Passes use dynamic rendering, so there are no render pass objects. `pass_begin` sets the viewport and scissor to the whole pass.

The layer keeps clip-space Y pointing up on every backend: the Vulkan backend flips its viewport, so a vertex at Y = -1 lands on the bottom row of the picture (proven by `gpu_triangle_lands_with_clip_space_y_up`).

| Call | Does |
| --- | --- |
| `pipeline_set`, `bind_set_use`, `draw_data` | Bind sets must match the pipeline's layouts; draw data must fit its size |
| `vertices_set`, `indices_set` | Buffers with vertex or index use; 16 or 32-bit indices |
| `viewport_set`, `scissor_set` | In pixels from the top-left, like interface space |
| `draw`, `draw_indexed`, `draw_indirect` | Only inside a pass with a pipeline set; indirect draws are checked against the buffer's size |
| `dispatch` | Only outside a pass with a compute pipeline set |
| `label_begin`, `label_end` | Named ranges that show up in capture tools |

## Surfaces

A `surface` shows pictures in a window. `surface_make` takes the window's native handle (`os::window_native_handle`) and a present mode: `SYNC` (wait for the display), `MAILBOX` (newest picture wins, no tearing), `IMMEDIATE` (may tear) or `ADAPTIVE`; a mode the display cannot do falls back to the nearest one, and `surface_mode` says which was given. It prefers an 8-bit sRGB format, or HDR10 when asked for and offered.

Each frame, `surface_acquire` gives the texture to draw into, or no texture while the window is minimized. When the window's size has changed the swap chain is remade first, so the textures always match the window. Everything acquired in a frame is presented by `frame_end`. Rendering waits on the image's acquire through the device's timeline, so nothing writes an image the display is still showing.

## The triangle

`lathe --triangle` opens a window and draws a turning triangle with per-corner colors, showing the frame time and present mode in the title; Escape closes it. Its two shaders are built word by word with the SPIR-V builder in `src/shade/spirv/words` until the shader compiler emits SPIR-V; `lathe --triangle-shaders <folder>` writes them out, and both pass `spirv-val --target-env vulkan1.3`. `lathe --triangle --frames 2000` runs that many frames in a window kept behind the others without taking focus and prints the timing: on the development machine (RTX 4070, Release, mailbox) 0.132 ms a frame on average and 0.303 ms at the slowest.

The layer keeps the current layout and last use of every image and puts the barriers in itself, so a copy after a clear or a read after a copy is always ordered. Buffers are ordered with memory barriers around each transfer, and every list ends with a barrier that makes its writes visible to the processor. Lists must be submitted in the order they were recorded; recording on several threads comes later.

## The reference backend

`backend_kind::REFERENCE` draws on the processor. It fills the same backend table as Vulkan, so everything above works unchanged: one adapter, "Lathe processor reference", of kind `PROCESSOR`, with desktop-like limits and no surfaces. Command lists are recorded and run when they are submitted, so a ticket is finished as soon as `commands_submit` returns. It is slow and exact: tests and golden pictures use it on machines without a GPU.

| Piece | How |
| --- | --- |
| Memory | Buffers and textures are plain bytes in each format's own layout; copies, fills and clears move bytes, and `format_decode` and `format_encode` read and write texels |
| Shaders | `shader_make` reads the SPIR-V with `shade::processor_load`; vertex, pixel and compute stages run on `src/shade/processor` with bindings made from the bound sets and the draw data |
| Vertices | Attributes are read from the vertex streams in every `vertex_format`, per vertex or per instance; indexed draws read 16 or 32-bit indices; indirect draws read their arguments from the buffer |
| Triangles | Clipped against the near and far planes, mapped through the viewport with clip-space Y up like the Vulkan backend, snapped to 1/256 of a pixel, and filled by edge functions with the top-left rule. Counterclockwise triangles face front; culling, strips and wireframe follow the pipeline |
| Pixels | Shaded as 2x2 blocks with helper lanes, so derivatives and automatic mip levels work; attributes interpolate with perspective correction, `Flat` inputs come from the first vertex |
| Output | Depth test and write with the pipeline's comparison, then blending per target with every factor and operation, write masks, and clamping for normalized formats; sRGB targets blend in linear light |
| Lines and points | One pixel wide, shaded one pixel at a time |

Multisampling, compressed formats, stencil tests and seamless filtering across cube faces are not done yet, and everything runs on one thread.

`reference_matches_vulkan_on_scenes` draws three scenes on Vulkan and on the reference: depth testing, culling, a strip and a scissored draw match exactly; sprites with a uniform, a texture and alpha blending within one step; a perspective quad with linear filtering within two steps (the GPU blends with fewer bits).

## Tests

Every test that opens a device first takes the machine-wide lock `lathe_gpu`, turns overlay layers off, and reports itself skipped (not failed) when no Vulkan adapter can be used.

| Test | Shows |
| --- | --- |
| `gpu_adapters_list_with_names_and_reasons` | Every adapter has its index, a name and a version; unusable ones say why |
| `gpu_device_opens_the_discrete_adapter_first` | The default pick is a discrete adapter when one is usable |
| `gpu_device_reports_limits_and_features` | Limits meet the Vulkan minimums; draw data is 128 bytes, four bind sets |
| `gpu_device_open_refuses_bad_choices` | Missing indexes, unknown names, unusable adapters, reference adapters other than 0 and a second device are refused with reasons |
| `gpu_device_opens_by_index_and_by_name` | An adapter can be chosen by index and by part of its name |
| `gpu_device_handles_go_stale_after_close` | Handles go stale after closing and stay stale after a new open |
| `half_floats_convert_exactly` | Half and small float conversion: known values, ties to even, every half round trips |
| `gpu_handles_catch_stale_values` | Removed and reused slots never match old handles |
| `gpu_formats_know_their_sizes_and_encode_known_values` | Block sizes, sRGB pairs, and encoded bytes for unorm, BGRA, sRGB, half, shared-exponent and 10:10:10:2 formats |
| `gpu_buffers_round_trip_through_upload_and_readback` | 3 MB through upload, a GPU copy, a fill and readback, byte for byte |
| `gpu_textures_round_trip_every_mip_and_layer` | Every mip of a three-layer array and of all six cube faces holds what was uploaded |
| `gpu_every_color_format_clears_and_reads_back` | Every usable color format clears to exactly the bytes `format_encode` gives (8-bit normalized formats within one step) |
| `gpu_depth_formats_clear_and_read_back` | Depth and stencil parts of each usable depth format |
| `gpu_destroyed_objects_wait_for_the_gpu` | Destroyed handles are refused at once; their memory comes back after their frame |
| `gpu_bad_resources_and_copies_are_refused` | Bad sizes, mips, cubes, compressed targets, overlapping and out-of-range copies, unaligned fills, submitted lists |
| `gpu_triangle_lands_with_clip_space_y_up` | A triangle with a corner at (-1, -1) covers the bottom-left half of the picture and nothing above the diagonal |
| `gpu_vertex_colors_blend_across_the_triangle` | Corner colors blend by barycentric weight to within two steps everywhere |
| `gpu_drawing_refuses_misuse` | Bad SPIR-V, pipelines without the right shaders, draws outside a pass or before a pipeline, passes larger than their targets or inside another pass, oversized draw data, dispatches with a graphics pipeline |
| `gpu_surface_presents_frames_to_a_hidden_window` | 36 frames acquired, drawn and presented to a hidden window, which is resized halfway; the swap chain follows the new size |
| `reference_device_opens_without_hardware` | The reference backend opens with no GPU, one processor adapter, its limits and formats |
| `reference_copies_round_trip_exactly` | Uploads, copies out, fills and buffer copies on the reference, byte for byte |
| `reference_draws_the_triangle_test` | The hand-made triangle shaders draw on the reference with barycentric colors within one step |
| `reference_matches_vulkan_on_scenes` | Three scenes match Vulkan pixel for pixel (see above) |