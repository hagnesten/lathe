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
| `create < type > ( tag )`, `destroy ( object )` | One object built in a new block, and torn down and given back. There is no global `new` or `delete`. |

Blocks up to 32 KB come from 40 size classes, each wasting at most a quarter of the block. Larger blocks are taken from and returned to the system directly. Every call is safe from any thread.

Each thread keeps its own short list of free blocks per size class, so most allocations and releases touch no lock and no memory shared with other threads. A thread fills its list from the shared lists in batches when it runs dry and gives half back when it holds more than its limit (64 KB worth of blocks per class, between 4 and 64 blocks). A block freed on another thread than the one that made it simply joins the freeing thread's list. When a thread ends, its lists go back to the shared ones.

Every block carries a tag (`memory_tag::LIST`, `TEXT`, `TESTS` and so on) so use can be read per system. Counts are kept per thread too and moved to the shared totals once a thread's change for a tag passes 64 KB; `memory_used`, `memory_blocks` and `memory_bytes` add up the shared totals and every thread's part, so they are exact whenever the other threads are not allocating at that moment. The peak (`most_bytes`) is updated when parts are moved, so it can lag by up to 64 KB per thread.

`lathe --measure memory` times allocate and release of 1 to 512 bytes with 256 blocks alive per thread. On the 16-thread development machine (Release): 73 million a second on one thread, 254 million on 16.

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

## Sorting

`stock/containers/sorting` sorts lists. Both sorts are stable: items that compare equal keep their order, so a sort gives the same result every time.

| Function | Does |
| --- | --- |
| `sort_stable ( items, before )` | Sorts by a rule `before ( a, b )` that says whether `a` goes first: insertion sort on runs of 16, then merging. For any type and rule. |
| `sort_by_keys ( keys, values )` | Sorts 64-bit keys, carrying an `int32_t` value along with each: a radix sort in four 16-bit digits that skips digits where every key agrees, and does nothing when the keys are already in order. For large lists, such as a million sprites a frame. |
| `keys_in_order ( keys )` | Whether the keys already go up |

## Tables and groups

`stock::table < key, value >` (`stock/containers/table`) maps keys to values. Entries sit in `keys` and `values` lists side by side, in the order they were added, so walking a table is walking two lists and gives the same order every run; removing an entry moves the last one into its place. Finding goes through a separate slot list with linear probing, kept at most half full, and removing shifts the probe chain back instead of leaving markers, so a table that churns stays fast.

| Member | Does |
| --- | --- |
| `set ( key, value )` | Adds or replaces |
| `find ( key )` | A pointer to the value, or null |
| `has ( key )`, `index_of ( key )` | Whether it is there, and where in `keys` and `values` |
| `at_or_add ( key )` | The value, added as its default if missing |
| `remove ( key )`, `clear ( )`, `count ( )`, `empty ( )` | |

Keys need `==` and a `hash_of` overload: whole numbers, `text` and `const char*` have one (see [codecs](codecs.md#hashing)). `stock::group < type >` is the same without values: `add` (false when already there), `has`, `remove`, `members` in order.

## Rings

`stock::ring < type >` (`stock/containers/ring`) is a queue open at both ends that grows by doubling: `push` and `push_front` add, `take` and `take_back` remove and return, `front`, `back` and `[ ]` read from the front. It moves but does not copy.

## Pools

`stock::pool < type >` (`stock/containers/pool`) keeps items in slots and hands out a `pool_handle` (slot and generation) for each. `get ( handle )` gives the item or null; `remove` frees the slot and moves its generation on, so old handles find nothing even after the slot is reused. `handle_at ( slot )` walks the live items.

## Arenas

`stock::arena` (`stock/memory/arena`) hands out memory by moving a pointer along blocks of 64 KB (`block_bytes`), starting a new block when one is full and giving a piece larger than a block its own. `arena_take ( arena, size, align )` gives aligned bytes, `arena_make < type > ( arena, ... )` builds a trivially destructible object and `arena_array < type > ( arena, count )` an array of plain data. `arena_save` returns a mark and `arena_rewind` gives back everything taken after it; `arena_reset` keeps one empty block and `arena_release` (also run by the destructor) gives everything back. Nothing is freed piece by piece and no destructor runs, so arenas are for scratch work: a frame, a load, a parse.

## Lookup

`stock::lookup` (`stock/containers/lookup`) maps 64-bit keys to non-negative `int32_t` values, usually indexes into a list that holds the real items. It is an open-addressing table that doubles when half full. `lookup_set` adds or replaces, `lookup_find` gives the value or -1, `lookup_clear` empties it. Keys are mixed with a 64-bit finalizer, so keys that differ only in a few bits still spread.

## Random numbers

`stock::random_state` (`stock/numbers/random`) is a PCG32 stream: 64 bits of state, an odd increment that picks one of 2^63 streams, and 32-bit results through a xorshift and a turn chosen by the state. `random_seeded ( seed, stream )` starts one; the same seed and stream always give the same numbers, on every build, so simulations that draw from it can be replayed.

| Function | Gives |
| --- | --- |
| `random_next` | The next 32 bits |
| `random_below ( bound )` | A whole number in `[0, bound)` with no bias (Lemire's multiply, redrawing the few values that would favor some results) |
| `random_range ( least, most )` | A whole number in `[least, most]`, both ends included |
| `random_unit` | A float in `[0, 1)` from the top 24 bits |
| `random_between ( least, most )` | A float in `[least, most)` |
| `random_chance ( odds )` | True with the given odds |

Tests: `random_follows_the_pcg_reference` (the published first numbers for seed 42 on stream 54), `random_draws_are_fair_and_in_range`.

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
| `real ( value )` | The shortest text that reads back to the same `double` or `float` (see Writing numbers). |

`get ( )` is always zero-terminated; `take ( )` gives a `text` copy.

## Bits

`stock/essentials/bits/bits.h`: `leading_zeros`, `trailing_zeros` (64 for zero), `bit_width`, `bit_count`, `rotate_left`, `rotate_right`, `rotate_left_32`, and `multiply_wide` and `multiply_high` for the full 128-bit product of two 64-bit numbers.

## Reading numbers

`stock/numbers/parsing/parsing.h`. Every function takes a pointer and a byte count, never reads past the count, and returns a `scanned`:

| Field | Means |
| --- | --- |
| `used` | Bytes that belong to the number. Zero when the text does not start with one. |
| `fine` | A number was read and it fits. |
| `range` | Whole numbers: the value did not fit and was clamped to the nearest limit (never wrapped); `fine` is false. Reals: the value overflowed to infinity or underflowed to zero; `fine` stays true. |

When nothing is read the output value is left alone.

| Function | Reads |
| --- | --- |
| `scan_number ( letters, size, int64_t& )`, `( ..., int32_t& )` | Decimal with an optional leading `-`. |
| `scan_natural ( letters, size, uint64_t& )`, `( ..., uint32_t& )` | Decimal, no sign. |
| `scan_hex ( letters, size, value )` | Hex digits in either case for all four widths; the signed forms take a leading `-`. A `0x` prefix is the caller's to skip. |
| `scan_real ( letters, size, double& )`, `( ..., float& )` | A real number, correctly rounded. |

Whole numbers take no `+`. Leading zeros never count against the width.

Real numbers follow this form: an optional `-`, digits, an optional `.` followed by at least one digit, then an optional exponent (`e` or `E`, an optional sign, at least one digit). `.5` reads; `5.` reads as `5` and leaves the dot. An exponent with no digits is not consumed. `inf`, `-inf` and `nan` are accepted; nothing else spelled out is. Any number of digits may be given.

Every input reads to the nearest `double` or `float`, ties to even, including subnormals, values that round up to infinity and inputs hundreds of digits long. Three paths share the work:

1. Up to 19 significant digits with a power of ten that the type holds exactly (Clinger's case) multiply or divide once in hardware.
2. Otherwise the first 19 digits are multiplied by a 128-bit truncated power of ten from a table built at compile time (`stock/numbers/tens`), giving a 192-bit product with a known error bound. When the bound shows which side of the halfway point the value lies on, that answer is final.
3. When it does not, the whole digit string (up to 800 significant digits, then one sticky digit) is compared exactly with the halfway point using `stock::big` (`stock/numbers/big`), a fixed-size big integer with multiply, shift and compare.

The rounding test compares every result with an exact big-number check of its neighbors.

## Writing numbers

`stock/numbers/printing/printing.h`. `print_real ( value, into )` writes the shortest decimal text that reads back to exactly the same `double` or `float` and returns its length; `into` needs `PRINT_REAL_ROOM` (32) bytes and is zero-terminated. `writer::real ( double )` and `writer::real ( float )` do the same into a writer. `shortest ( value )` gives the digits and power of ten without the text: the value is `digits * 10^exponent`, with no trailing zeros in `digits`.

When more than one decimal with the fewest digits reads back to the value, the one nearest the value is written; an exact tie goes to the even last digit.

The text form is fixed, because scene files store numbers this way:

| Value | Written as |
| --- | --- |
| Decimal exponent from -6 to 20 | Plain digits: `0.1`, `123.456`, `0.000025`, `100000000000000000000.0` |
| A whole number in that range | Always with `.0`, so it reads as a real: `1.0`, `-2.0`, `16777216.0` |
| Any other exponent | One digit, then the rest after a point if there are any, then `e` and the exponent with no `+` and no leading zeros: `1e21`, `1.5e300`, `5e-324`, `-1.25e-7` |
| Zero | `0.0` and `-0.0` |
| Infinity | `inf` and `-inf` |
| Not a number | `nan`, whatever its sign and payload |

Every form reads back through `scan_real`. The longest text is 25 bytes.

The method: for the value `m * 2^e` the edges of the interval that rounds to it are scaled by a power of ten chosen from `e` so that the interval spans at least 75 units, using the 128-bit table and a 192-bit product. When the table entry is exact (powers 0 to 55) the products are exact. Otherwise a fraction within a few units of a whole number is settled exactly with `stock::big`. Digits are then dropped from all three bounds while a shorter number still fits between them; the last dropped digit rounds the middle.

The tests round-trip a million pseudo-random bit patterns per type and check one in sixteen of them for being both shortest and nearest with exact arithmetic, plus every power of two, every power of ten and the hard cases (the smallest subnormal, the largest finite value, 2^53 and its neighbors, the edges of the subnormals).
