# The frame graph

A frame graph is a list of drawing passes that say which textures they read and write before anything is drawn (`src/graphics/graph`). From that list it drops the passes nothing uses, makes the textures that live only inside the frame, lets textures whose lives do not meet share memory, and picks what each pass loads and stores. A game puts its own passes into one with a [`pass_3d`](play.md#your-own-passes). Engine code fills one as below; the 3D views' own passes are recorded directly and do not go through it.

## A frame

A graph is filled, compiled, recorded and ended each frame. The pool outlives them and holds the textures between frames.

```cpp
#include "graphics/graph/graph.h"

struct glow_work {

	gpu::pipeline pipeline;
	graphics::graph_texture scene;

};

void glow_draw ( graphics::graph_context& context, void* data ) {

	const glow_work& work = *static_cast < const glow_work* > ( data );
	gpu::texture scene = graphics::graph_real ( context, work.scene );

	gpu::bind_set_use ( context.list, 2, glow_set ( scene ) );
	gpu::pipeline_set ( context.list, work.pipeline );
	gpu::draw ( context.list, 3 );

}

graphics::graph frame;
graphics::graph_texture_desc half;

half.pixels = gpu::format::RGBA16_FLOAT;
half.scale = 0.5f;
half.name = "glow";

graphics::graph_begin ( frame, on, pool, 1920, 1080 );

graphics::graph_texture screen = graphics::graph_import ( frame, target, "screen" );
graphics::graph_texture glow = graphics::graph_create ( frame, half );
int32_t bright = graphics::graph_add ( frame, "bright", bright_draw, &bright_work );
int32_t mix = graphics::graph_add ( frame, "mix", glow_draw, &mix_work );

graphics::graph_clears ( frame, bright, glow, graphics::graph_use::COLOR, gpu::clear_value ( ) );
graphics::graph_reads ( frame, mix, glow, graphics::graph_use::SAMPLED );
graphics::graph_writes ( frame, mix, screen, graphics::graph_use::COLOR );

bool drawn = graphics::graph_compile ( frame ) && graphics::graph_record ( frame, list );

graphics::graph_end ( frame );
```

Here `glow_set` stands for whatever makes the bind set, and `bright_draw` is written like `glow_draw`. Passes run in the order they are added. A pass with a color or depth target is already drawing when its work is called, with the viewport left to the work; one without targets is called between passes, to copy or compute. The `data` pointer must stay good until the graph is recorded.

## Textures

| Call | Makes |
| --- | --- |
| `graph_import` | A texture made elsewhere, such as the screen. What it holds is kept, and passes that write it are kept |
| `graph_create` | A texture for this frame, sized by `width` and `height`, or by `scale` of the graph's size when they are 0 |
| `graph_export` | Keeps a created texture, and the passes that write it, to the end of the frame, and lets later drawing sample it |
| `graph_real` | Inside a pass's work, the texture behind a graph texture |

A created texture takes one from the pool with the same format, size, mips and uses, or makes it. It goes back when the last pass that uses it is done, so a later texture of the same kind takes the same memory. `graph_pool_trim ( pool, on, frames )` frees textures not used for that many frames, and `graph_pool_drop` frees them all.

## Reads and writes

| Use | With | What the pass does |
| --- | --- | --- |
| `SAMPLED`, `STORAGE_READ`, `DEPTH_READ`, `COPY_SOURCE` | `graph_reads` | Reads the texture; `DEPTH_READ` tests against it without writing |
| `COLOR`, `DEPTH` | `graph_writes`, `graph_clears` | Draws over what is there, or clears it first |
| `STORAGE_WRITE`, `COPY_TARGET` | `graph_writes` | Writes it from a compute shader or a copy |

A pass uses at most 16 textures, 8 of them color targets. The first pass that draws into a created texture without clearing it finds nothing to load, so nothing is loaded; a target no later pass uses is not stored.

A pass is kept when something it writes is imported, exported or read by a kept pass. `graph_keep` keeps one whatever it writes, such as a pass that fills a buffer the graph does not know about.

## Memory written each frame

The processor writes the next frame while the graphics card may still draw the one before, so nothing the card reads may be written in place. Engine code has two ways to hand the card something new:

- `gpu::upload`, `upload_to_buffer` and `upload_to_texture` write into memory that belongs to the frame, and the card copies it in its own order. Materials, kept meshes, glyphs, pictures and skies go this way.
- `instances_take` (`src/graphics/instances`) gives a piece of memory the card reads directly, for one frame. Meshes, sprites, shapes, lines, posed models, cloth and lamps go this way. The two frames that can be under way have a buffer each, a quarter larger than the scene needs. After a large scene is gone, its memory is given back within 240 frames.

Before 1.0 both frames wrote the same buffer. A frame the card had not finished could then take places, colors or lights from the next one: a thing flickered or stood wrong for a frame, or an automatic exposure started from the wrong brightness and took a second to settle.

`gpu::buffer_in_flight` tells whether the frame before may still read a buffer. A Debug build stops at `buffer_mapped` with that condition when code asks to write such memory.

## When a graph is wrong

`graph_compile` and `graph_record` return false, and `problem` says why with the pass and the texture, for the first mistake only:

| Problem | Cause |
| --- | --- |
| `a pass reads a texture before any pass writes it` | The passes are added in the wrong order, or one is missing |
| `this use only reads`, `this use writes` | `graph_writes` with a reading use, or `graph_reads` with a writing one |
| `only color and depth targets clear` | `graph_clears` with another use |
| `an imported texture is not a live texture` | The texture was destroyed or never made |
| `the graph is recorded before it compiles` | A pass or a use was added after `graph_compile` |

`graph_write_text` writes the compiled graph as text: each pass with what it reads, writes, loads and stores, `(culled)` after the ones left out, and each texture with its size, format and place in the pool. In [the profiler](profiler.md) every pass shows under its name, on the processor and on the graphics card.