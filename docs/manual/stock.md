# Stock

`src/stock` is Lathe's own standard library. Nothing in the engine includes a standard or system header; everything is built on these pieces.

## Types

`stock/essentials/integers/integers.h` gives the fixed-size integers (`int8_t` to `uint64_t`), `size_t`, `intptr_t` and `uintptr_t`, and their limits as macros (`LATHE_INT32_MOST` and so on).

## Utility

`stock/essentials/basics/basics.h`: `move`, `forward`, `swap`, `min`, `max`, `clamp`, and `construct` and `destruct` for building an object in memory the caller owns.

## Bytes

`stock/memory/bytes/bytes.h`: `bytes_copy`, `bytes_move` (ranges may overlap), `bytes_fill`, `bytes_zero`, `bytes_compare` and `bytes_equal`. The same file holds the `memcpy`, `memmove`, `memset` and `memcmp` the compiler expects to find.

## Checks

`LATHE_CHECK ( condition )` stops the program with the condition, file and line when the condition is false. Checks are compiled in debug builds and compiled out in release builds, so a check must never have a side effect.

## Memory

`stock/memory/allocator/allocator.h`.

| Function | Does |
| --- | --- |
| `allocate ( size, tag )` | A block of at least `size` bytes, aligned to 16. Contents are not cleared. |
| `allocate_zeroed ( size, tag )` | The same, cleared to zero. |
| `reallocate ( block, size )` | Grows or shrinks a block, moving it only when it has to. The block keeps its tag. |
| `release ( block )` | Gives a block back. A null pointer is fine. |
| `block_room ( block )` | How many bytes the block can really hold. |
| `memory_used ( tag )` | Bytes and blocks in use for a tag, and the most bytes it ever held. |
| `memory_blocks ( )`, `memory_bytes ( )` | Totals over every tag. |

Blocks up to 32 KB come from 40 size classes, each wasting at most a quarter of the block. A freed block goes back to its class and is the next one handed out. Larger blocks are taken from and returned to the system directly. Every call is safe from any thread.

Every block carries a tag (`memory_tag::LIST`, `TEXT`, `TESTS` and so on) so use can be read per system.

## Lists

`stock::list < type >` is a growable array.

| Member | Does |
| --- | --- |
| `push`, `emplace`, `add ( values, amount )` | Add at the end. |
| `insert ( at, value )` | Add in the middle, keeping order. |
| `pop`, `remove ( at )`, `remove_fast ( at )` | Remove the last item, an item keeping order, or an item by moving the last one into its place. |
| `clear`, `cut ( count )`, `resize ( count )`, `fill ( count, value )` | Change the count. `resize` needs a type that can be built with no arguments. |
| `reserve ( count )` | Make room without changing the count. |
| `find ( value )`, `has ( value )` | Linear search. |
| `count`, `empty`, `data`, `back`, `[ ]`, `begin`, `end` | Reading. Indexing is checked in debug builds. |

Types that can be copied byte for byte are moved with one copy when the list grows; other types are moved one by one.

## Text

`stock::text` owns a UTF-8 string. `get ( )` always gives a zero-terminated string, also when the text is empty. `size ( )` counts bytes. It has `==`, `!=`, `<` (by bytes, then length), `starts`, `ends`, `find`, `find_last` and `part ( from, amount )`, which clamps to the text.

Free helpers for plain strings: `length`, `equal`, `starts`, `lower`, `upper`.

## UTF

`stock/strings/utf/utf.h`.

| Function | Does |
| --- | --- |
| `utf8_read ( letters, left, code )` | Reads one code point and returns how many bytes it used. Bad input gives U+FFFD and uses one byte: overlong forms, surrogates, values past U+10FFFF and cut-off sequences are all rejected. |
| `utf8_write ( code, out )` | Writes one code point (up to 4 bytes) and returns the count. |
| `utf8_count`, `utf8_valid` | Count code points; check a whole string. |
| `widen`, `narrow` | Convert to and from the 16-bit text Windows uses. A lone surrogate becomes U+FFFD. |

## Writer

`stock::writer` builds text. Calls chain: `out.add ( "frame " ).number ( 12 ).add ( " took " ).fixed ( 0.004, 3 )`.

| Member | Writes |
| --- | --- |
| `add`, `letter`, `repeat`, `code` | Text, one byte, one byte many times, one code point as UTF-8. |
| `number`, `natural` | Signed and unsigned whole numbers. |
| `padded ( value, width, fill )` | A whole number padded on the left. |
| `hex ( value, digits )` | Lowercase hex; `digits` 0 means as many as needed. |
| `fixed ( value, decimals )` | A real number with a fixed count of decimals, rounding half to even. |

`get ( )` is always zero-terminated; `take ( )` gives a `text` copy.
