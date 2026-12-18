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
