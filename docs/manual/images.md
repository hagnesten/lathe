# Images

Pictures in memory and the image file formats. Everything works on bytes in memory; nothing here opens a file. The layer is `src/image`, namespace `image`.

## Pictures

`image/picture/picture.h` holds `image::picture`: a width, a height, a pixel layout and two flags.

| Field | Meaning |
| --- | --- |
| `pixels` | Rows top to bottom, pixels left to right, no padding between rows |
| `width`, `height` | At most `PICTURE_MOST_SIDE` (32768) a side and `PICTURE_MOST_PIXELS` (2^28) pixels in all |
| `form` | The `layout` |
| `srgb` | True when color channels hold sRGB-encoded values; false for linear light. Alpha is always linear. |
| `premultiplied` | True when color channels are already multiplied by alpha |

Layouts are 1 to 4 channels (gray, gray and alpha, RGB, RGBA) of 8-bit, 16-bit or 32-bit float samples: `GRAY8` to `RGBA8`, `GRAY16` to `RGBA16`, `GRAY32F` to `RGBA32F`. Samples are in machine byte order. `layout_channels`, `layout_sample_bytes`, `layout_pixel_bytes`, `layout_has_alpha` and `layout_make` describe and build layouts.

```cpp
image::picture made;

if ( !made.create ( 256, 128, image::layout::RGBA8 ) )
	return false;

uint8_t* top = made.row ( 0 );
```

`create` clears the pixels and refuses sizes outside the limits. A picture copies, moves and compares (`same` checks size, layout, flags and every byte). `read` and `write` move one pixel as four floats, gray spread to red, green and blue, and a missing alpha read as 1.

Source images keep straight alpha and their own encoding. The renderer wants premultiplied alpha; convert on import.

## Converting

`image/convert/convert.h`:

| Function | Does |
| --- | --- |
| `convert ( from, layout, into )` | Any layout to any other. 8 to 16 bits multiplies by 257, 16 to 8 rounds to nearest, floats clamp to 0..1 for integer layouts. Color to gray is the Rec. 709 luminance taken in linear light and encoded again. A missing alpha becomes opaque. |
| `convert_in_place ( picture, layout )` | The same, replacing the picture |
| `to_linear`, `to_srgb` | Re-encode the color channels; alpha is left alone. Floats follow the curve past 1. |
| `premultiply`, `unpremultiply` | Scale color by alpha in linear light, whatever the encoding. Unpremultiplying a clear pixel gives black. Pictures without alpha are left alone. |

## The sRGB curve

`image/transfer/transfer.h` has the exact piecewise sRGB curve both ways (`srgb_to_linear`, `linear_to_srgb`, in double precision). An 8-bit table (`transfer_now`) is computed by the compiler; encoding to 8 bits searches the midpoints between table entries, so every byte survives decode and encode exactly. `transfer_wide` builds the same tables for 16 bits on demand.

`image/curves/curves.h` holds the compile-time power, exponential, logarithm and sine the curve and the filters need, until stock has its own elementary functions.

## Arranging

`image/arrange/arrange.h`: `flip_rows`, `flip_columns`, `rotate` by quarter turns (positive is counter-clockwise as seen on screen), `crop` (refused when the rectangle is not inside), `paste` (clipped to the target, layouts must match) and `pad` with an edge rule: `CLEAR`, `CLAMP`, `WRAP` or `MIRROR`.

## Resizing and mips

`image/resize/resize.h`: `resize ( from, width, height, filter, into )` with `BOX`, `BILINEAR`, `BICUBIC` (Catmull-Rom) or `LANCZOS` (three lobes). Work happens in linear light with premultiplied alpha in float, so clear pixels do not bleed their color and sRGB pictures average light, not encoded values. The filters widen with the scale when shrinking. Edges clamp. The result keeps the layout and flags of the source.

`mip_chain ( from, filter, levels )` makes every level down to one pixel, each side halving and rounding down, each level made from the one above. `mip_count` gives the number of levels.

## File formats

Every format has a reader and, where noted, a writer:

```cpp
image::picture made;
image::status found = image::bmp_read ( data, size, made );

stock::list < uint8_t > file;

image::tga_write ( made, file, true );
```

Readers take bytes in memory and return a `status`: `OK`, `NOT_THIS_FORMAT`, `TRUNCATED`, `BAD_HEADER`, `BAD_DATA`, `BAD_CHECKSUM`, `UNSUPPORTED`, `TOO_LARGE` or `NO_MEMORY`. On any failure the picture is left empty. Every size and offset is checked before it is used, the picture size limits are checked before anything is allocated, and every loop consumes input, so a damaged file is an error, never a crash or a hang. The tests cut every valid test file at every length and scramble it thousands of times.

Readers return straight-alpha sRGB pictures in the smallest 8-bit layout that holds the file: gray when the file is gray, alpha only when the file carries it.

Writers take any picture. A linear picture is encoded to sRGB, a premultiplied one is made straight, and the result is written in RGB or RGBA by whether the picture's layout has alpha. Writers replace the contents of the list.

| Format | Read | Written | Not supported |
| --- | --- | --- | --- |
| BMP (`image/bmp`) | 1, 2, 4, 8, 16, 24 and 32-bit pixels; RLE4 and RLE8 with deltas; bit fields and alpha bit fields; core, info, version 2 to 5 and OS/2 headers; bottom-up and top-down rows | 24-bit with an info header; 32-bit with a version 4 header, bit fields and the sRGB space | Embedded JPEG and PNG, 64-bit pixels, OS/2 Huffman and RLE24, color profiles (ignored) |
| PNG (`image/png`) | Gray, gray with alpha, RGB, RGBA and palette color at every allowed depth (1, 2, 4, 8 and 16 bits); palette transparency and gray or RGB color keys; Adam7 interlacing; all five row filters; `gAMA` of 1.0 read as linear | The picture's own 8 or 16-bit layout, each row with the filter that leaves the smallest bytes, an `sRGB` chunk (or `gAMA` 1.0 for linear pictures) | Ancillary chunks other than `tRNS` and `gAMA` (skipped); float pictures |
| TGA (`image/tga`) | True color at 15, 16, 24 and 32 bits; color maps with 8 or 16-bit indices and 15 to 32-bit entries; 8-bit gray and gray with alpha; run-length packets of every kind, also across rows; all four origins; the 2.0 extension area's alpha kind | 24 or 32-bit true color, bottom-left origin, optionally run-length packets that stop at each row; a 2.0 footer, and an extension area marking alpha as useful | Huffman and delta kinds 32 and 33, interleaved rows, postage stamps, the developer area |

BMP details: 32-bit files without bit fields keep their fourth byte as alpha only when some pixel has a non-zero value there, since most writers leave it zero. Pixels a run-length delta or early end of line skips are clear, and the picture then has alpha. Pixels a run puts past the end of a row are dropped; rows past the last one are an error. A palette shorter than the depth allows is fine; indices past it are black. When the header gives no palette size, it is taken from the room before the pixels, up to the depth's full count.

PNG details: unlike the other readers, a 16-bit file reads into a 16-bit layout, so no precision is lost; low-depth gray is spread to 8 bits (a 1-bit 1 is 255) and palette files read as RGB, or RGBA when the palette has transparency. Every chunk's CRC is checked and a file must end with `IEND`, so a file cut off anywhere is refused. The writer keeps the picture's layout and sRGB flag instead of converting.

TGA details: without an extension area, a 32-bit or alpha-carrying file whose alpha is zero everywhere is read as opaque. With one, the alpha kind decides: 0 to 2 drop alpha, 3 keeps it, 4 keeps it and sets `premultiplied`. Color-map indices outside the map are an error, and so is a run that would pass the last pixel.
