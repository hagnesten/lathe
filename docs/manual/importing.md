# Importing 2D files

Lathe reads the files of the common 2D tools itself, with its own readers: Aseprite sprites and Photoshop documents. They come into a game like any other file ([editor.md](editor.md#importing-files)): dragged onto the editor, picked with Import, or named to `content_import`, and each gets an asset file with a permanent id.

## Aseprite

`.ase` and `.aseprite` files are pictures. Anything that takes a picture, a `sprite_2d`, a `tile_map_2d`, a `sprite_3d` or particles, can name one, and the Content view shows it as a tile like a PNG.

### What is read

| Part | Read |
| --- | --- |
| Color | RGBA, grayscale and indexed sprites; the palette chunk, and the two old palette chunks when there is no new one (the six-bit one stretched to eight bits); the transparent index is clear on every layer but the background |
| Frames | Every frame with its own duration in milliseconds |
| Layers | Names, visibility, opacity, groups at any depth, reference layers (left out), background layers, and all 19 of Aseprite's blend modes: normal, multiply, screen, overlay, darken, lighten, color dodge, color burn, hard light, soft light, difference, exclusion, hue, saturation, color, luminosity, addition, subtract and divide |
| Cels | Raw, zlib-compressed (inflated by Lathe's own inflate) and linked cels; cel opacity; the z-index, which moves a cel up or down among its layer's siblings for that frame; tilemap cels drawn from their tileset with flips |
| Tags | Frames, direction (forward, reverse, ping-pong, ping-pong reverse) and repeat count |
| Slices | Every key with its rectangle, nine-patch center and pivot |
| User data | Text and color on the sprite, layers, cels, tags, slices and tilesets |

A group with an opacity below full or a blend mode other than normal is drawn into a picture of its own first, then blended down as one, as Aseprite does. Blend modes use the W3C compositing formulas with each layer's alpha, so they match Aseprite on opaque pixels exactly and follow the same rules where pixels are see-through.

Files are refused with a reason when something in them is wrong, for example `at byte 4194: a cel in frame 2 names layer 7 but the file has 3 layers`, a chunk that claims more bytes than its frame has, a tag past the last frame, or pixels that do not inflate. Lathe reads canvases up to 16,384 pixels a side and 16,777,216 pixels in all, with up to 4,096 frames and 4,096 layers.

### The sheet

Lathe does not write a PNG beside the file. It reads the Aseprite file whenever the picture is loaded and lays its frames out as a sheet in memory. Pixel art files are small and read in a fraction of a millisecond, so this costs nothing that matters, and it means there is one file to keep: saving in Aseprite reloads the sprite in the editor and in a game playing in it on the next frame, there is no cooked copy to go stale or to check in, and shipping copies the `.aseprite` file as it is.

The sheet is a grid of cells the size of the canvas. Frame n is cell n, counted across the rows from the top left like a `sprite_2d`'s `frame`; after the frames come the timing cells below. The grid is as square as it can be, up to 256 cells and 8,192 pixels a side.

### Clips

A `flipbook` plays a run of cells at one rate. Each tag becomes a clip that a flipbook can play, and so does the whole file, named `all` (`all frames` when a tag is already called `all`):

| The tag | Its clip |
| --- | --- |
| Forward, every frame as long as the others, no repeat count or a count of 1 | Its own cells, at 1,000 over the frame's milliseconds a second |
| Frames of different lengths | Timing cells: each frame copied once for every step of the largest time that divides all their lengths, played at that step, so a 200 ms frame among 100 ms ones shows twice at ten a second and the timing is exact |
| Reverse, ping-pong or ping-pong reverse | Timing cells in that order; ping-pong goes there and back without showing the turning frames twice, so it loops smoothly |
| A repeat count | Those passes laid out one after another, and `loop` off so the flipbook holds the last cell |

A clip that would need more than 1,024 timing cells uses one cell a step at the clip's average rate instead.

### Parts of a picture

A picture path can end in a part after `#`, read whenever the picture is loaded:

| Part | Gives |
| --- | --- |
| `hero.aseprite#layer=Cape` | The sheet of one layer or group, drawn even when it is hidden in the file |
| `hero.aseprite#slice=Sword` | The slice's rectangle cut from the frame of its first key |
| `tiles.png#grid=16,16,1,2` | Any picture's tiles of 16 by 16 with a margin of 1 and 2 pixels between them, packed tightly into a grid, so a sheet with gaps works as a `sprite_2d` or `tile_map_2d` sheet |

Shipping ships the file before the `#`.

### In the editor

Double click an Aseprite file in the Content view to make an animated sprite from it.

| Action | Does |
| --- | --- |
| `entity_create_sheet path=file [clip=tag] [pixels=16] [x=0] [y=0] [parent=@id]` | Makes a 2D entity named after the file with a `sprite_2d` showing its sheet, sized `pixels` of the file to a unit, and a `flipbook` playing the clip, the whole file when none is named. One step |
| `flipbook_clip id=@id [clip=tag]` | Sets the entity's flipbook to another clip of the file its sprite shows, from its start. One step |
| `sheet_clips path=file` | Lists the file's clips, a line each with the first cell, the count, the rate and `loop` or `once`, and its slices with their rectangles |

## Photoshop

`.psd` and `.psb` files are pictures too. On its own a Photoshop file is its merged image, the whole document as Photoshop shows it; with a part it is one layer, so a file of layered art can be one picture or a set of sprites.

### What is read

| Part | Read |
| --- | --- |
| Header | PSD (version 1) and PSB (version 2, the large document format, with its eight-byte lengths), RGB and grayscale at 8 and 16 bits a channel, and indexed color at 8 bits with its palette and transparent index; 16-bit values are narrowed to 8 bits by rounding |
| Image resources | Whether the merged image is real (the version info resource) and the transparent index of an indexed file; the rest are passed over |
| Layer and mask information | Layer records with their rectangles, channels, blend modes, opacity, clipping and visibility; Pascal names and the Unicode names (`luni`) that replace them; groups from their section dividers (`lsct`, `lsdk`); layer ids; and the layer information that 16-bit files keep in an `Lr16` block |
| Channel image data | Raw, run-length (PackBits), zip and zip with prediction, each channel at its layer's size |
| Merged image | Raw or run-length, with the transparency channel when the file has one |

When a file says its merged image is not real, or it was saved without one, Lathe draws the layers together itself: from the bottom up, each visible layer blended in its blend mode at its opacity times its groups' opacities, clipped layers cut to the layer they clip to. Photoshop's 27 layer blend modes are all known; dissolve is drawn as normal. CMYK, Lab, multichannel, duotone, bitmap and 32-bit files are refused with a reason, as are files whose parts run past their ends. Lathe reads canvases up to 67,108,864 pixels.

### Parts

| Path | Gives |
| --- | --- |
| `hero.psd` | The merged image |
| `hero.psd#layer=Cape` | The layer named Cape, the size of its own rectangle, hidden or not |
| `hero.psd#layer=Body` | A group: its visible layers drawn together and cut to where they lie |
| `hero.psd#layer=@12` | The layer whose record is twelfth from the bottom, counting from 0, for names that repeat or hold a `#` |

### Characters from layered art

Double click a Photoshop file in the Content view, or run `entity_create_layers`, to make a character from its layers.

| Action | Does |
| --- | --- |
| `entity_create_layers path=file [pixels=100] [x=0] [y=0] [parent=@id]` | Makes a 2D entity named after the file and, under it, one entity for each visible group and one sprite for each visible layer with pixels, top layer first as Photoshop lists them. Each sprite shows its layer by name (`#layer=`), is as large as the layer's pixels at `pixels` a unit, sits where the layer lies on the canvas measured from the canvas's middle, carries the layer's opacity in its color's alpha, and draws smoothly. Deeper layers sit a thousandth of a unit further back in `position` z, so the file's order holds. One step |

A sprite draws its layer blended normally; the message counts the layers whose blend modes it cannot show. Painting a layer in Photoshop and saving reloads its sprite's picture in the editor; a layer that moved or changed size keeps its sprite's old place and size until the action is run again.