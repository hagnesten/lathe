# The renderer

`src/graphics` draws everything: 2D and 3D share one scene, one set of lights and one path through the frame. This page covers the frame graph and the 2D pieces of stage 1; the 3D pieces are added to it in stages 5 and 6.

## Layers

| Layer | Folder | Does |
| --- | --- | --- |
| GPU | `src/gpu` | Devices, resources, commands. See [gpu.md](gpu.md). |
| Frame graph | `src/graphics/graph` | Orders the passes of a frame, owns short-lived textures, issues state changes |
| Drawers | `src/graphics/sprites`, `shapes`, `glyphs` | Turn draw requests into instance buffers and draws |
| Canvas | `src/graphics/canvas` | An immediate drawing interface over the drawers, used by the interface system, debug drawing and simple games |
| Scene renderer | `src/graphics/scene` | Reads the world in the `draw` phase and feeds the drawers. Arrives with the world in stage 2. |

## Frame graph

A frame is a list of passes. Each pass declares, before it runs:

- the textures and buffers it reads, and how (sampled, storage read, vertex data);
- the ones it writes, and how (color target with load and store choice, depth target, storage write, copy target);
- the ones it creates, with a description (format, size relative to the output or absolute).

From the declarations the graph:

1. drops passes whose outputs nothing uses;
2. orders the rest (declaration order is kept among passes that do not depend on each other, so a frame is the same every time);
3. gives created resources real memory from a pool, reusing memory between resources whose lifetimes do not overlap;
4. issues every state change at the right place;
5. runs each pass's function with a command list. Passes that do not depend on each other may record on different jobs; their lists are submitted in graph order.

Resources that live across frames (history buffers, atlases) are imported with their current state and exported with their final one. The graph can dump itself as text and as a picture for the frame debugger.

Tests: graphs built from fake passes that record what they saw (culling, order, reuse, state changes), then real graphs drawn on the reference and Vulkan backends and compared.

## Sprites

A sprite draw is: texture, source rectangle, a 2D or 3D transform, pivot, tint, flip, layer, sort key, material (the standard sprite shader or the developer's).

| Step | How |
| --- | --- |
| Collect | Requests go into per-thread lists during the `draw` phase |
| Sort | By layer, then by the scene's sort rule (depth for flats in a 3D scene, an axis for top-down games, submission order for interface), then by material and texture to make batches. The sort is stable and its key is built from scene data only, never from addresses. |
| Batch | Consecutive sprites with one material and one texture page become one instanced draw. Instance data is 32 bytes and is written straight into the frame's upload memory. |
| Draw | One quad from the vertex index, expanded in the vertex shader |

Atlases are built at cook time; in development loose textures are packed into pages on load. 9-slice and tiled sprites expand to several instances. Budget: 1,000,000 sprites at 60 fps and 100,000 at 240 fps at 1080p.

## Shapes

Filled and outlined rectangles, rounded rectangles, circles, ellipses, lines with caps and joins, polygons and paths with curves. Simple shapes are drawn as one instanced quad each and resolved in the pixel shader by signed distance, so edges are sharp at any scale and anti-aliased over exactly one pixel. Paths are flattened and tessellated on the processor into triangles with a one-pixel feather. Fills are a color, a linear or radial gradient, or a texture.

## Glyphs

Text layout comes from `src/fonts` as positioned glyphs. The glyph drawer keeps the GPU copy of the font atlas up to date from the rectangles the atlas reports as changed, and draws glyphs as instanced quads in the sprite path. Small text uses coverage bitmaps with sub-pixel positioning; text that is scaled or placed in 3D uses the distance-field pages. Glyph positions are snapped to whole pixels vertically and may move by sub-pixels horizontally, and animated text lands on exact pixels.

## Canvas

```
graphics::canvas paint = graphics::canvas_begin ( frame, target, size );
paint.rectangle ( box, color );
paint.rounded ( box, 4, color );
paint.line ( from, to, 1, color );
paint.sprite ( texture, source, box, tint );
paint.text ( layout, position, color );
paint.clip_push ( box );  paint.clip_pop ( );
paint.transform_push ( matrix );  paint.transform_pop ( );
graphics::canvas_end ( paint );
```

Coordinates are interface space (origin top-left, Y down, pixels) unless a transform is pushed. Everything drawn through one canvas keeps its order. Clipping is a scissor for boxes and a stencil for other shapes.

## Color and output

The scene is drawn in linear light to a floating-point target and resolved to the window's format at the end: sRGB for normal monitors, HDR10 when the window asked for it and the monitor offers it. Interface is drawn after the resolve, in the output's space. The scene may be drawn at another resolution than the interface (mixed resolution).

## Pictures for tests and docs

Every drawer has golden tests on the reference backend (exact pictures) and comparison tests on Vulkan (within a tolerance). `lathe --capture` draws a frame on either backend without a visible window and writes a PNG.

## The stage 1 sample

A small complete game written directly against these interfaces, before the world exists: shapes, text, sound, keyboard and gamepad, a fixed tick and replays. It proves the frame loop and the budgets above. It is Ember, in `samples/ember` ([manual](../manual/samples.md)), and is rewritten as modules in stage 2.
