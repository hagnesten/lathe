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

## Safety

Every offset and count is checked against the table it is in, and a bad table makes `face_open` or the glyph call fail rather than read outside the bytes. The tests feed truncated fonts at every length and fonts with random bytes changed.

## Building fonts for tests

`src/fonts/writing/builder` writes small valid fonts in memory (glyph outlines, `cmap`, `kern`, names, and the same glyphs as `glyf` or as `CFF`). The tests use it so they need no font files. It is the start of the font writer the built-in typefaces need.

## Tests

`built_font_opens_with_its_metrics`, `built_font_gives_outlines_with_exact_areas`, `composite_glyphs_place_their_parts`, `kern_table_gives_pair_values`, `names_decode_to_utf8`, `cff_font_gives_the_same_outlines_as_glyf`, `cff_charstrings_handle_every_curve_operator`, `cmap_formats_six_thirteen_and_fourteen_map_codes`, `collections_open_each_face`, `truncated_fonts_never_read_outside`, `corrupted_fonts_never_crash`.