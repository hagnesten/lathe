# Graphics

`src/graphics` is the renderer. This page covers what exists: the frame graph, sprites, shapes, text and the canvas over them; [the design](../design/graphics.md) has the whole plan.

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

## Sprites

`src/graphics/sprites` draws textured quads in bulk. A `sprite_drawer` holds the built-in sprite shader (`.shade` source compiled when the drawer starts), its pipeline for one target format, a sampler, one bind set per texture page and the instance memory.

```cpp
graphics::sprite_drawer drawer;
graphics::sprite hero;
float camera [ 16 ];

graphics::sprites_begin ( drawer, device, gpu::format::RGBA8_SRGB, true, false );
hero.page = atlas;
hero.source [ 0 ] = 32;
hero.source [ 1 ] = 0;
hero.source [ 2 ] = 16;
hero.source [ 3 ] = 16;
hero.position [ 0 ] = 100;
hero.position [ 1 ] = 80;
hero.size [ 0 ] = 32;
hero.size [ 1 ] = 32;
graphics::sprites_add ( drawer, hero );
graphics::sprites_camera_pixels ( 1920, 1080, true, camera );
graphics::sprites_draw ( drawer, list, camera );
```

| Field | Meaning |
| --- | --- |
| `page` | The texture the sprite comes from |
| `source` | x, y, width and height in texels of the page, from its top-left; width 0 means the whole page |
| `position`, `size` | Where the pivot lands and how big the sprite is, in the camera's units |
| `pivot` | The point of the sprite at `position`, from 0 to 1 across it; (0.5, 0.5) is the center, (0, 0) the corner the source's first texel lands in |
| `angle` | Rotation in radians around the pivot, counterclockwise with Y up |
| `tint` | Multiplies the texel; stored as 8 bits a channel |
| `flip_x`, `flip_y` | Mirror the source |
| `layer`, `order` | Drawing order (see below) |

`sprites_begin ( drawer, device, format, y_down, smooth )`: `y_down` says the camera's Y grows downward (interface space), so a sprite's first texel row is at its top; with Y up it is at the bottom, and sprites stand upright either way. `smooth` picks linear filtering, otherwise nearest. Sprites blend with straight alpha. `sprites_camera_pixels ( width, height, y_down, camera )` makes the matrix for pixel coordinates.

Order: sprites are drawn by `layer`, lowest first. Within a layer, with `sorting` left at `SUBMISSION`, they keep the order they were added in; with `ORDER` they go by `order`, lowest first, and sprites with equal order are grouped by page. The sort is stable and its keys come only from the sprites' own fields, never from addresses, so the same requests always draw the same way. `sprites_clear` empties the requests for the next frame.

Batching: consecutive sprites on one page are one instanced draw. Each sprite is a 32-byte instance (center, size, angle, two corners of the source as 16-bit fractions, tint as bytes), written straight into a mapped buffer for the frame, and expanded into a strip quad from the vertex index in the vertex shader. The buffer grows as needed and is never overwritten while the GPU may still read it. With `drawer.workers` set to a job pool, the instances are filled on all workers.

`lathe --measure sprites` times sorting, filling and recording, and the frame rate with frames in flight, at 1920x1080. On the development machine (RTX 4070, release build): 100,000 sprites at 1008 frames a second on one thread and 2486 with all workers; 1,000,000 at 94 and 192. The budget is 240 and 60.

Atlas packing, 9-slice and tiled sprites and custom sprite materials are not built yet.

Sprites and shapes take their per-frame instance memory from `graphics/instances`: one mapped buffer per drawer, handed out from the start again each frame, grown by doubling when a frame needs more. A replaced buffer is destroyed through the GPU layer, which waits for the frames still using it.

## Shapes

`src/graphics/shapes` draws boxes, rounded boxes, ellipses and lines. Each shape is one instanced quad, one pixel larger than the shape on every side, and the pixel shader works out the signed distance from the pixel to the edge. Coverage is `0.5 - distance / spread`, where the spread is how much the distance changes from one pixel to the next, so an edge is anti-aliased over exactly one pixel at any scale or rotation, and an edge on whole pixels is sharp.

```cpp
graphics::shape_drawer drawer;
const float red [ 4 ] = { 1, 0, 0, 1 };

graphics::shapes_begin ( drawer, device, gpu::format::RGBA8_SRGB );
graphics::shapes_add ( drawer, graphics::shape_rectangle ( 10, 10, 200, 40, red ) );
graphics::shapes_add ( drawer, graphics::shape_line ( 10, 60, 210, 60, 2, graphics::line_cap::ROUND, red ) );
graphics::shapes_draw ( drawer, list, camera, 1.0f, 1.0f );
```

| Field | Meaning |
| --- | --- |
| `kind` | `BOX` or `ELLIPSE` |
| `center`, `size`, `angle` | Placement in the camera's units; rotation in radians around the center |
| `radius` | Corner radius of a box, at most half its smaller side |
| `outline` | 0 fills the shape; more draws a ring that wide inside the edge |
| `color` | Fill color, stored as 8 bits a channel |
| `fill`, `second`, `gradient` | `SOLID`, or `LINEAR` from `gradient` (x, y) to (z, w), or `RADIAL` around (x, y) with radius z, both in the shape's own coordinates from its center, running from `color` to `second` |
| `layer`, `order` | Drawing order, as for sprites; all shapes are one draw |

`shape_rectangle ( x, y, width, height, color )`, `shape_circle ( x, y, radius, color )` and `shape_line ( x0, y0, x1, y1, width, cap, color )` fill in the common cases. A line is a turned box: `BUTT` ends at the points, `SQUARE` reaches half the width past them, `ROUND` does too and rounds the box by half the width. `shapes_draw` takes the camera and the size of one pixel in camera units along x and y, which is how far each quad grows for the soft edge. Shapes blend with straight alpha.

Ellipses use the usual first-order distance (the distance to the unit circle divided by its gradient), which is exact for circles and close to the edge for ellipses, where it matters. Filled and stroked paths and texture fills come later.

## Text

`src/graphics/glyphs` draws laid-out text from `src/fonts`. A `glyph_drawer` owns a glyph atlas, one `R8_UNORM` texture per atlas page, and a sprite drawer in coverage mode, whose pixel shader uses the page's coverage as the alpha of the text color.

```cpp
graphics::glyph_drawer text;
fonts::text_layout layout;
fonts::text_style style;

graphics::glyphs_begin ( text, device, gpu::format::RGBA8_SRGB );
style.size = 16.0f;
fonts::layout_text ( font, "Score 120", 9, style, layout );
graphics::glyphs_add ( text, font, 1, style.size, layout, 20.0f, 20.0f, white, 0 );
graphics::glyphs_upload ( text, list );
gpu::pass_begin ( list, pass );
graphics::glyphs_draw ( text, list, camera );
```

`glyphs_add ( drawer, font, face_id, size, layout, x, y, color, layer )` places the layout with its top-left at (x, y) in interface space (Y down). Each glyph's baseline is rounded to a whole pixel and its pen position to a quarter pixel; the quarter picks one of four sub-pixel renderings in the atlas, so text keeps its spacing without blurring its stems. Glyphs are rasterized the first time they are used; `glyphs_upload` copies each page's changed rectangle to its texture and must be recorded outside a render pass, before `glyphs_draw`. `face_id` tells faces apart in the atlas. `glyphs_clear` empties the requests for the next frame; the atlas stays.

Distance-field pages for scaled and 3D text, shaping and the built-in font come later.

## Canvas

`src/graphics/canvas` is the immediate drawing surface for interface, debug drawing and simple games. It owns a shape drawer, a sprite drawer and a glyph drawer for one target format, and draws everything given to it in the order it was given.

```cpp
graphics::canvas paint;

graphics::canvas_start ( paint, device, gpu::format::RGBA8_SRGB );

graphics::canvas_begin ( paint, 1920, 1080 );
graphics::canvas_rounded ( paint, 20, 20, 300, 120, 4, panel );
graphics::canvas_text ( paint, font, 1, 16, title, 32, 28, white );
graphics::canvas_clip_push ( paint, 20, 60, 300, 80 );
graphics::canvas_sprite ( paint, icons, source, 32, 70, 24, 24, nullptr );
graphics::canvas_clip_pop ( paint );
graphics::canvas_upload ( paint, list );
gpu::pass_begin ( list, pass );
graphics::canvas_draw ( paint, list );
```

| Call | Draws |
| --- | --- |
| `canvas_rectangle`, `canvas_rounded`, `canvas_frame` | A filled box, a rounded box, an outlined (rounded) box |
| `canvas_circle`, `canvas_line` | A filled circle, a straight line with flat ends |
| `canvas_shape` | Any `shape` |
| `canvas_sprite ( paint, page, source, x, y, width, height, tint )` | A texture region at a box; `source` and `tint` may be null for the whole page and white |
| `canvas_picture ( paint, path, x, y, width, height )` | A picture file (PNG, TGA or BMP) fitted inside a box and centered, keeping its shape. The canvas reads each file once into its picture cache (`src/graphics/pictures`), shrunk to at most 128 pixels a side with a box filter, makes its texture at once and copies the pixels in the next `canvas_upload`. It keeps up to 256 pictures and returns false for a file it cannot read, so the caller can draw something else |
| `canvas_scene ( paint, view, x, y, width, height )` | A 3D scene (`scene_view`: a view-projection matrix, the eye, a clear color, a sun and its solids as `mesh_item`s) drawn into a box. The canvas takes a color and depth target twice the box's size in pixels each way (under the current scale, so zoom stays sharp) from up to eight it keeps, so the scene is supersampled: four samples a pixel, filtered down when the target is drawn, which smooths the solids' edges, frees those unused for 120 frames, queues the scene and draws the target as a sprite; `canvas_upload` then draws every queued scene into its target with the mesh drawer before the frame's own pass. A view's `over_items` and `over_lines`, lit by `over_light`, are drawn after the scene in a second pass that keeps the color and clears the depth, so editor handles show over everything yet hide their own far parts. The mesh drawer (`src/graphics/meshes`) is made on first use: one pipeline with depth (reversed, cleared to 0) and an instance per solid, the solids' points and indices uploaded once |
| `canvas_text ( paint, font, face_id, size, layout, x, y, color )` | Laid-out text with its top-left at (x, y) |
| `canvas_clip_push`, `canvas_clip_pop` | Clip to a box, inside the current clip |
| `canvas_transform_push ( paint, affine )`, `canvas_transform_pop` | Apply a 2x3 transform (a, b, c, d, e, f: x' = a x + c y + e, y' = b x + d y + f) on top of the current one. Text under a scale is laid out and rasterized again at the scaled size, so it stays sharp; the editor's zoom is one scale over everything |

![The capture showcase: shapes, gradients and sprites drawn through the canvas](../media/canvas.png)

Coordinates are interface space: origin top-left, Y down, pixels. `canvas_begin` starts a frame at a size and empties everything; `canvas_upload` sends new glyphs to their pages and new pictures to their textures, and is recorded outside the pass; `canvas_draw` draws inside it. Each call becomes a request in its drawer, and the canvas keeps a list of items: runs of one kind of request under one clip. Drawing walks the items in order, setting the scissor and drawing that span of the drawer's instances, so a sprite drawn between two shapes stays between them while consecutive shapes still go out as one draw. Transforms move, scale and turn shapes and sprites (uniform scale), and move text, which stays on whole pixels. Clips are boxes made into scissor rectangles (a turned clip uses its bounding box); clips of other shapes come with the stencil.

## Drawing without a window

`graphics::offscreen_draw ( on, width, height, clear, fill, given, pixels, why )` (`src/graphics/offscreen`) draws one canvas frame into an `RGBA8` texture and reads it back as top-down pixels. `fill ( paint, list, given )` adds what to draw, and may record uploads on `list` before the pass begins. It works on Vulkan and on the reference backend, and is what `lathe --capture`, the sample games' shots and the drawing tests use.

## Capturing a frame

```bash
lathe --capture shot.png
```

draws a frame without a window and writes it as a PNG: by default 1920x1080 on Vulkan, with `--size 1280x720` another size and `--reference` on the processor reference. The panel titles use the built-in Lathe Pixel font, or with `--font file` a font from a file. The frame is a showcase of the canvas (the picture above): circles, rounded and outlined boxes, lines with each cap, linear and radial gradients, turned boxes, tinted, turned and clipped sprites. The showcase is laid out at 1920x1080 and scaled through the canvas transform to other sizes. It takes about 15 ms on the development machine's GPU; the reference draws a 480x270 frame in about 0.6 s.

## Tests

All run on the reference backend, so they need no GPU, except the ones that compare with Vulkan.

| Test | Shows |
| --- | --- |
| `graph_culls_passes_nothing_uses` | A pass whose texture nobody reads is dropped and never gets memory; the others run in order; a kept pass runs although it writes nothing |
| `graph_reuses_memory_between_lifetimes` | Three textures with two overlapping lifetimes take two allocations; the next frame reuses them; trimming drops idle ones |
| `graph_picks_load_and_store_choices` | Load and store choices for new, reused, unread and imported targets, and the text dump |
| `graph_refuses_bad_orders` | Reads before writes, missing textures, wrong uses and recording before compiling are refused with messages |
| `graph_draws_through_a_transient_texture` | A triangle drawn into a short-lived texture and copied out covers the right half of the picture |
| `sprites_sort_by_layer_and_batch_by_page` | Layers first, then submission order or order keys; batches break only where the page changes |
| `sprite_instances_pack_into_32_bytes` | Instance size, pivots, source rows for Y up and Y down, flips and tints |
| `sprites_draw_exactly_on_the_reference` | Texel blocks, a mirrored sprite, a quarter turn, layers over submission order, tinting, blending and five draws for six sprites on two pages |
| `sprites_match_vulkan` | The same sprite scene on Vulkan and the reference within one step |
| `shape_helpers_place_lines_and_circles` | Line caps, circles and instance packing |
| `shapes_resolve_edges_on_the_reference` | Sharp edges on whole pixels, half coverage on a pixel center, circles, rounded corners, outlines, round caps, a gradient and a turned box |
| `shapes_match_vulkan` | The same shape scene on Vulkan and the reference within two steps |
| `glyphs_draw_text_on_the_reference` | Glyph bars on exact pixels, kerning, half-covered edges from a half-pixel pen, a descender below the baseline |
| `glyphs_match_vulkan` | The same text on Vulkan and the reference within one step |
| `canvas_keeps_order_clips_and_transforms` | Shapes, a sprite and text keep their order; a clip cuts a box; a transform moves and halves another; six items for seven draws |
| `canvas_matches_vulkan` | The same canvas on Vulkan and the reference within one step |
| `capture_reads_sizes` | `--size` values, and the ones refused |
| `capture_draws_the_showcase_on_the_reference` | The showcase's background, panels and first circle, and a PNG round trip of the frame |
| `capture_matches_vulkan` | The whole showcase on Vulkan and the reference within three steps |