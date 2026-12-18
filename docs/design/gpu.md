# The GPU layer

`src/gpu` is the one interface the engine draws through. Behind it sit backends: Vulkan first, the processor reference second, then Direct3D 12, Metal and WebGPU. Nothing above `src/gpu` names a backend type.

## Shape

- Plain functions and small structs. Objects are 32-bit handles (an index and a generation), never pointers, so a stale handle is caught instead of crashing.
- A backend is a table of function pointers chosen when the device is opened. The front functions check their arguments in debug builds, then call through the table.
- The layer owns frame pacing, upload memory, deferred destruction and GPU memory. Callers never wait on a fence or free something the GPU is still using.
- It must fit every target the engine will ship to, including WebGPU and phones. So the core is bind sets and passes; bindless tables, mesh shaders and ray tracing are capabilities a backend may report, and the renderer picks its path from them.

## Objects

| Object | Made from | Notes |
| --- | --- | --- |
| `device` | A backend choice and options | Reports `limits` and `features`. One per process. |
| `surface` | A device and a window | The window's swap chain: format, present mode (wait for sync, immediate, adaptive), HDR on or off. Resizes itself with the window. |
| `buffer` | Size, uses, memory kind | Uses: vertex, index, uniform, storage, indirect, copy source, copy target. Memory: on the GPU, upload (written by the processor), readback. |
| `texture` | Kind, format, size, mips, layers, samples, uses | Kinds: 2D, 2D array, 3D, cube, cube array. Uses: sampled, storage, color target, depth target, copy source, copy target. |
| `view` | A texture and a range | A mip and layer range, optionally a different compatible format |
| `sampler` | Filter, mip filter, address modes, anisotropy, compare, LOD range | |
| `shader` | Compiled code and reflection from `src/shade` | |
| `bind_layout` | Reflection of one set | Made from shader reflection, shared by pipelines that agree |
| `bind_set` | A layout and resources | Buffers with ranges, views, samplers |
| `pipeline` | Shaders, vertex layout, raster, depth, blend, target formats, sample count | Graphics and compute. Created in the background; a pipeline that is not ready reports so. |

## Frames and commands

```
gpu::frame_begin ( device );
gpu::commands list = gpu::commands_begin ( device );
gpu::pass_begin ( list, pass );          color targets with load and store choices and clear values, a depth target
gpu::pipeline_set ( list, pipeline );
gpu::bind_set_use ( list, 2, material_set );
gpu::draw_data ( list, &draw, sizeof ( draw ) );      inline draw constants, up to 128 bytes
gpu::vertices_set ( list, 0, buffer, offset );
gpu::indices_set ( list, buffer, offset, index_kind );
gpu::viewport_set ( list, ... );  gpu::scissor_set ( list, ... );
gpu::draw ( list, vertex_count, instance_count, first_vertex, first_instance );
gpu::draw_indexed ( list, ... );  gpu::draw_indirect ( list, buffer, offset, count, stride );
gpu::pass_end ( list );
gpu::dispatch ( list, x, y, z );         inside a compute scope with a compute pipeline set
gpu::copy_buffer ( list, ... );  gpu::copy_texture ( list, ... );  gpu::copy_to_texture ( list, ... );  gpu::copy_to_buffer ( list, ... );
gpu::use_change ( list, resource, from, to );         optional: the layer tracks every image's layout and places barriers itself; the frame graph may batch them ahead
gpu::label_begin ( list, "shadows" );  gpu::label_end ( list );
gpu::commands_submit ( device, list );
gpu::frame_end ( device );               presents every surface drawn to this frame
```

Several command lists may be recorded at once on different threads and are submitted in the order given.

| Service | How |
| --- | --- |
| Frames in flight | Two by default. `frame_begin` waits only if the GPU is two frames behind. |
| Uploads | `gpu::upload ( device, size )` gives a slice of this frame's upload buffer; no per-upload buffer objects |
| Destruction | `destroy` on any handle is deferred until no frame in flight can use it |
| Memory | Device memory is taken in large blocks and split by the layer's own allocator; per-kind totals are reported |
| Readback | Copy into a readback buffer, then `gpu::read ( device, buffer, ticket )` returns the bytes once the frame has finished; never blocks unless asked |
| Timing | Timestamp scopes per label, read back a few frames later, for the profiler |
| Names | Every object and label carries a name that shows up in capture tools |
| Checks | In debug builds the layer tracks each resource's state and every pass's targets and reports misuse itself with the object names, since the Vulkan validation layers may not be installed |

## Formats

One `gpu::format` enum: 8, 16 and 32-bit integer and float formats in one to four channels, sRGB forms, packed forms (`rgb10a2`, `rg11b10f`), depth formats (`d32f`, `d24s8`, `d32f_s8`), and block-compressed forms (BC1 to BC7, ASTC). `features` says which a device supports for which uses.

## Conventions the layer enforces

From [conventions.md](conventions.md): clip-space Y up, depth 0 to 1, counter-clockwise front faces, top-left texture origin. The Vulkan backend flips its viewport so shaders and projections are the same on every backend.

## Backends

| Backend | Folder | State |
| --- | --- | --- |
| Vulkan 1.3 | `src/gpu/vulkan`, with the API declared by hand in `src/gpu/vulkan_api` and the library loaded at run time | First |
| Processor reference | `src/gpu/reference` | Second. A software rasterizer that runs shaders through `src/shade/reference`. Slow and exact: the same pictures on every machine. Used by tests, by golden pictures for the docs and wherever no GPU exists. |
| Direct3D 12, Metal, WebGPU | | With the other targets |

### Vulkan notes

- The loader is `vulkan-1.dll`, opened at run time; functions are fetched through `vkGetInstanceProcAddr` and `vkGetDeviceProcAddr`. If it is missing the device fails to open with a clear reason and the caller can fall back to the reference.
- Needs 1.3: dynamic rendering, synchronization2, descriptor indexing, scalar block layout, timeline semaphores. Phones will get a 1.1 path with the other targets.
- Self-tests open the device with overlay layers turned off (`VK_LOADER_LAYERS_DISABLE=~implicit~` set in the process before loading), so capture and overlay tools installed on the machine cannot change results.
- Self-tests that open a device take a machine-wide lock first (`os::machine_lock ( "lathe_gpu" )`), so several test runs on one PC use the GPU one at a time.
- Picks the discrete GPU by default; the choice can be overridden.

## Tests

- Every backend passes the same suite: buffers and textures round-trip through upload and readback, each format clears and reads back, a triangle, blending modes, depth, scissor, instancing, indirect draws, compute writing a buffer and an image, mips, cube faces, several targets at once.
- Each case is drawn on the reference and on Vulkan and the pictures are compared with a small tolerance.
- The triangle on the reference is also a golden picture stored as bytes in the test, so the reference itself cannot drift.
