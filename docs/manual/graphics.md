# Graphics

`src/graphics` is the renderer. This page covers what exists: the frame graph. Sprites, shapes, glyphs and the canvas come next; [the design](../design/graphics.md) has the whole plan.

## Frame graph

A frame is a list of passes. Each pass says, before anything runs, which textures it reads and writes and how. From that the graph drops passes nobody needs, keeps the rest in the order they were added, gives short-lived textures memory from a pool, decides how each target is loaded and stored, and then records every pass into one command list.

```cpp
graphics::graph_pool pool;
graphics::graph frame;
graphics::graph_texture_desc half;

half.scale = 0.5f;
half.name = "bloom";
graphics::graph_begin ( frame, device, pool, width, height );

graphics::graph_texture screen = graphics::graph_import ( frame, swap_image, "screen" );
graphics::graph_texture bloom = graphics::graph_create ( frame, half );
int32_t glow = graphics::graph_add ( frame, "glow", glow_work, &glow_data );
int32_t show = graphics::graph_add ( frame, "show", show_work, &show_data );

graphics::graph_clears ( frame, glow, bloom, graphics::graph_use::COLOR, black );
graphics::graph_reads ( frame, show, bloom, graphics::graph_use::SAMPLED );
graphics::graph_writes ( frame, show, screen, graphics::graph_use::COLOR );

if ( graphics::graph_compile ( frame ) )
	graphics::graph_record ( frame, list );

graphics::graph_end ( frame );
```

| Call | Does |
| --- | --- |
| `graph_begin ( frame, device, pool, width, height )` | Starts a frame. The size is the output size that relative textures scale from. |
| `graph_import ( frame, texture, name )` | Brings in a texture that lives outside the graph: the screen, a history buffer, an atlas. What a pass writes into it counts as an output. |
| `graph_create ( frame, desc )` | Declares a short-lived texture: format, size (`width` and `height`, or `scale` of the output), mips. It gets memory only if a kept pass uses it. |
| `graph_add ( frame, name, work, data )` | Adds a pass. `work ( context, data )` runs while recording, with `context.list` to record into and `graph_real ( context, texture )` to find the real texture. |
| `graph_reads`, `graph_writes`, `graph_clears` | Declare one use: `SAMPLED`, `STORAGE_READ`, `DEPTH_READ`, `COPY_SOURCE` read; `COLOR`, `DEPTH`, `STORAGE_WRITE`, `COPY_TARGET` write. `graph_clears` is a color or depth write that clears first. |
| `graph_keep ( frame, pass )` | Keeps a pass that has effects the graph cannot see, such as a copy into a readback buffer |
| `graph_export ( frame, texture )` | Keeps a short-lived texture alive until `graph_end`, so the caller can read it |
| `graph_compile ( frame )` | Checks, culls, places and allocates. On failure `frame.problem` says what is wrong, naming the pass and the texture. |
| `graph_record ( frame, list )` | Records every kept pass. Passes with color or depth targets are wrapped in `pass_begin` and `pass_end` with the chosen load and store. |
| `graph_end ( frame )` | Gives the frame's textures back to the pool |
| `graph_write_text ( frame, out )` | Prints the passes (and which were culled), each use with its load and store choice, and each texture with its size, format and pool slot |

The rules:

- A pass that reads a texture no earlier pass wrote is an error. Passes only depend on earlier ones, so the order they were added in is always valid, and it is kept: a frame records the same way every time.
- Working backwards from the outputs (imported and exported textures and passes marked keep), a pass is kept when it writes something a kept pass or an output needs. A color or depth write that clears or discards fully replaces the texture, so the passes before it that only wrote that texture are dropped.
- A short-lived texture is created from the pool when its first kept pass runs and goes back to the pool after its last one, so a later texture with the same description takes the same memory in the same frame. The pool keeps textures between frames; `graph_pool_trim ( pool, device, frames )` destroys those unused for longer, `graph_pool_drop` destroys all.
- A first write that asks to load a new texture loads nothing (its contents are undefined anyway). A color or depth target is stored when a later kept pass uses it or it is imported or exported, and discarded otherwise.
- Barriers and image layouts are the GPU layer's job; the graph only orders passes and picks load and store.

Recording passes that do not depend on each other on several jobs, buffers in the graph and the frame-debugger picture are not built yet.

## Tests

All run on the reference backend, so they need no GPU.

| Test | Shows |
| --- | --- |
| `graph_culls_passes_nothing_uses` | A pass whose texture nobody reads is dropped and never gets memory; the others run in order; a kept pass runs although it writes nothing |
| `graph_reuses_memory_between_lifetimes` | Three textures with two overlapping lifetimes take two allocations; the next frame reuses them; trimming drops idle ones |
| `graph_picks_load_and_store_choices` | Load and store choices for new, reused, unread and imported targets, and the text dump |
| `graph_refuses_bad_orders` | Reads before writes, missing textures, wrong uses and recording before compiling are refused with messages |
| `graph_draws_through_a_transient_texture` | A triangle drawn into a short-lived texture and copied out covers the right half of the picture |