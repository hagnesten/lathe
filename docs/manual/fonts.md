# Fonts

`src/fonts` reads TrueType and OpenType fonts from memory and turns glyphs into outlines. It works on bytes only: no files, no GPU. This page covers the font file reader; rasterizing, the glyph atlas, shaping and layout come next.

## Opening a font

```
fonts::face font;

if ( fonts::face_open ( fonts::view { bytes, size }, 0, font ) ) {

	uint32_t glyph = fonts::face_glyph ( font, 0x41 );
	fonts::glyph_metrics metrics = fonts::face_glyph_metrics ( font, glyph );
	fonts::outline shape;
	fonts::face_outline ( font, glyph, shape );

}
```

`fonts::face_count` gives the number of faces in a collection (`ttcf`); a plain font has one. `face_open` takes the face index.

| Table | Read |
| --- | --- |
| Directory | Version (`0x00010000`, `true`, `OTTO`), table records, collections |
| `head` | Units per em, bounding box, `loca` format |
| `hhea`, `hmtx` | Ascender, descender, line gap, advances and left bearings, the short `hmtx` form |
| `vhea`, `vmtx` | Vertical advances and top bearings when present |
| `maxp` | Glyph count |
| `OS/2` | Weight, x-height, cap height, typographic metrics when `USE_TYPO_METRICS` is set, italic and bold flags |
| `name` | Family, style, full, PostScript and typographic names, decoded to UTF-8 from UTF-16 (with surrogate pairs), the Windows English entry preferred; Mac Roman names are read as ASCII with other bytes replaced by U+FFFD |
| `post` | Italic angle, underline, fixed pitch |
| `cmap` | Formats 4, 6, 12 and 13, the best subtable chosen by platform and encoding, symbol fonts at `0xF000`, and format 14 variation selectors through `face_glyph ( font, code, selector )` |
| `loca`, `glyf` | Simple glyphs with on- and off-curve points, composite glyphs with offsets, scales and 2x2 transforms, nested to a fixed depth |
| `CFF` | Header, INDEXes, Top DICT, private DICT, local and global subroutines, and every Type 2 charstring operator: lines, all curve forms, `flex`, `hflex`, `hflex1`, `flex1`, hints and hint masks (skipped), the width from the first odd argument, subroutine calls to a fixed depth |
| `kern` | Format 0 pairs in the Microsoft and Apple headers, by binary search |

`GSUB`, `GPOS` and `GDEF` are located for the shaper but not read yet.

## Outlines

`fonts::outline` holds steps (`MOVE`, `LINE`, `QUAD`, `CUBIC`) and their points in font units, Y up. TrueType glyphs give quadratic curves with implied on-curve points restored; CFF glyphs give cubic curves. `outline_extent` gives the exact bounds including curve extremes, `outline_area` the signed area, `outline_transform` applies a 2x3 placement, and `outline_flatten` turns curves into line points within a tolerance.

## Rasterizing

`src/fonts/raster/coverage` turns an outline into an 8-bit coverage bitmap. Each line of the flattened outline adds the exact signed area it encloses in every pixel it crosses to a buffer of cells, row by row; a running sum along each row then gives each pixel's covered fraction. Coverage is exact for polygons (a square on whole pixels is 255 inside and 0 outside, an edge through pixel centers gives 128), curves are flattened to within 0.05 pixels, and overlapping contours wound the same way count once while contours wound the other way cut holes.

| Call | Does |
| --- | --- |
| `raster_glyph ( font, glyph, pixels_per_em, shift_x, work, out )` | Rasterizes one glyph at a size, moved right by `shift_x` pixels (0 to 1) for sub-pixel placement |
| `raster_outline ( shape, scale, shift_x, work, out )` | The same for any outline in font units |
| `raster_flat ( shape, width, height, work, out )` | The core: a flattened outline already in bitmap pixels, Y down |

A `coverage` is the bitmap (`width`, `height`, `values` top row first) and where it goes: `left` and `top` are the pixel offset of its top-left corner from the pen on the baseline, Y down, so `top` is negative for glyphs above the baseline. The bitmap is the glyph's pixel box with one empty pixel all round. `raster_work` holds the scratch buffers so repeated calls allocate nothing new.

## The glyph atlas

`src/fonts/raster/atlas` keeps rasterized glyphs on square pages (1024 pixels by default) for the GPU. `atlas_glyph ( atlas, face_id, font, glyph, pixels_per_em, shift, entry )` returns where a glyph is, rasterizing and packing it the first time: the key is the face id, glyph, size in 1/64 pixel and the sub-pixel shift in quarters (`atlas_shift_of` picks it from a position's fraction), held in a `stock::lookup`. Glyphs are packed on shelves of similar height with a pixel of padding; a full page opens a new one, up to `pages_most`. Each page keeps the rectangle that changed since `atlas_clean`, so only that part is uploaded. Glyphs with no outline, such as a space, take no room.

## Layout

`src/fonts/text/layout` places text. `layout_text ( font, letters, amount, style, out )` reads UTF-8 and gives each character's glyph with its pen position: advances and `kern` pairs scaled to `style.size` pixels per em, the first baseline one ascender down, a new line for `\n` one line height (ascender, descender and line gap, times `line_spacing`) down, and, when `style.wrap` is set, whole words moved to the next line when they would run past it. `out` also gives the widest line, the line count and the height. Shaping with `GSUB` and `GPOS`, bidirectional text, alignment and carets come later.

## Lathe Pixel, the built-in pixel font

`src/fonts/builtin/pixel` holds Lathe's first built-in typeface, made by code: every printable ASCII character drawn on a 5 by 7 grid with two rows below the baseline for descenders, kept as text patterns in `pixel_font_rows`. `pixel_font_open ( bytes, face )` builds it into a TrueType font in memory with the font builder (each horizontal run of a pattern row is one rectangle) and opens it. A design pixel is 125 units and an em is 8 design pixels, so at 8, 16, 24 and every multiple of 8 pixels each design pixel covers whole screen pixels and the text is perfectly sharp. Glyphs advance 6 design pixels; the ascender is 7, the descender 2 and the line gap 1. It is used for the sample games, the game view, debug drawing and `lathe --capture`, and for the editor when the system's fonts are missing.

## System fonts

`src/fonts/system` opens fonts the operating system ships, from its font folder (`os::folder_fonts`, the `Fonts` folder of Windows), with the same reader as any other font: `system_text` opens Segoe UI (`segoeui.ttf`) for the editor's interface and `system_icons` opens Segoe Fluent Icons (`SegoeIcons.ttf`, or the older `segmdl2.ttf`) for its icons, each refused unless it has the letters wanted. Nothing is copied into Lathe or shipped with games. Both are drawn by Lathe's own rasterizer, without hinting, so text keeps its exact shapes at every size and zoom.

## Safety

Every offset and count is checked against the table it is in, and a bad table makes `face_open` or the glyph call fail rather than read outside the bytes. The tests feed truncated fonts at every length and fonts with random bytes changed.

## Building fonts for tests

`src/fonts/writing/builder` writes small valid fonts in memory (glyph outlines, `cmap`, `kern`, names, and the same glyphs as `glyf` or as `CFF`). The tests use it so they need no font files. It is the start of the font writer the built-in typefaces need.

## Tests

`built_font_opens_with_its_metrics`, `built_font_gives_outlines_with_exact_areas`, `composite_glyphs_place_their_parts`, `kern_table_gives_pair_values`, `names_decode_to_utf8`, `cff_font_gives_the_same_outlines_as_glyf`, `cff_charstrings_handle_every_curve_operator`, `cmap_formats_six_thirteen_and_fourteen_map_codes`, `collections_open_each_face`, `truncated_fonts_never_read_outside`, `corrupted_fonts_never_crash`.

Rasterizing, the atlas and layout: `raster_covers_whole_pixels_exactly`, `raster_splits_pixels_by_area`, `raster_fills_by_winding`, `raster_places_a_glyph_bitmap`, `atlas_packs_each_glyph_once`, `layout_places_glyphs_with_kerning_and_lines`, `pixel_font_lands_on_whole_pixels`.