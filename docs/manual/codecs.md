# Codecs

Checksums, hashes, text encodings of bytes and compression. Everything here works on bytes in memory and is written from the published specification; nothing touches a file.

## Byte order

`stock/essentials/endian/endian.h` reads and writes 16, 32 and 64 bit numbers at any address in either byte order: `read_le16`, `read_le32`, `read_le64`, `read_be16`, `read_be32`, `read_be64` and the matching `write_` functions. `flip_16`, `flip_32` and `flip_64` reverse the bytes of a value.

## Checksums

| Function | Sum | Use |
| --- | --- | --- |
| `crc32 ( data, size, before = 0 )` | CRC-32, polynomial `0xEDB88320` reflected | zlib, gzip, PNG, ZIP |
| `crc32c ( data, size, before = 0 )` | CRC-32C (Castagnoli), polynomial `0x82F63B78` reflected | Lathe's own containers |
| `adler32 ( data, size, before = 1 )` | Adler-32 | The zlib trailer |

All three continue a sum: pass the result of the first piece as `before` for the next. Summing a buffer in any number of pieces gives the same value as summing it whole.

The CRC tables are computed by the compiler from the polynomial (`crc_rows_make`) and read eight bytes per step.

## Hashing

`stock/codecs/hashing` has the fast 64-bit hash used by tables and for quick content checks. It is not for security.

| Function | Does |
| --- | --- |
| `hash_bytes ( bytes, size, seed = 0 )` | Takes 16 bytes a step, folding each pair of 8-byte words into the state with a 64 by 64 to 128-bit multiply whose two halves are xored; the tail and the length are folded in last |
| `hash_of ( value )` | Whole numbers through a 64-bit finalizer (two multiply and shift rounds); `text` and `const char*` through `hash_bytes` |
| `hash_fold ( a, b )` | The multiply-and-fold step on its own |

Bytes are read one at a time into little-endian words, so a hash is the same on every machine and build. Flipping any one input bit changes about half of the 64 output bits (the test measures 32 on average over every bit of a 64-byte input), every length of the same bytes hashes differently, and the hash of `Lathe` is checked against a stored value.

## SHA

`stock/codecs/sha/sha.h` has SHA-1, SHA-256 and SHA-512 from FIPS 180-4. SHA-256 is the content hash of assets and packs. SHA-1 and SHA-512 are there for network and signing code; do not use SHA-1 where collisions matter.

```cpp
uint8_t digest [ SHA256_SIZE ];

stock::sha256_of ( data, size, digest );

stock::sha256 hash;

hash.add ( first, first_size );
hash.add ( second, second_size );
hash.finish ( digest );
```

`sha1`, `sha256` and `sha512` take data in any piece sizes. `finish` writes `SHA1_SIZE` (20), `SHA256_SIZE` (32) or `SHA512_SIZE` (64) bytes and ends the object's use.

The round constants are not typed in. The compiler derives them as the standard defines them, from the fractional parts of the square and cube roots of the first primes (`sha_numbers_make`), and a test compares them with the published values.

## Base64

`stock/codecs/base64/base64.h`, RFC 4648.

| Form | Alphabet | Padding |
| --- | --- | --- |
| `base64_form::STANDARD` | `+` and `/` | `=` to a multiple of four |
| `base64_form::STANDARD_BARE` | `+` and `/` | None |
| `base64_form::URL` | `-` and `_` | `=` to a multiple of four |
| `base64_form::URL_BARE` | `-` and `_` | None |

`base64_write ( data, size, form )` gives a `text`. `base64_read ( letters, amount, out, form )` fills a byte list and returns false, leaving the list empty, for anything that is not exactly the chosen form: a letter outside the alphabet, white space, wrong or missing padding, padding where the form has none, a length no encoder produces, or stray bits after the last byte.

## Hex

`hex_write ( data, size, capitals = false )` gives two digits per byte. `hex_read ( letters, amount, out )` takes either case and returns false for an odd count or any other character.

## DEFLATE

`stock/codecs/inflate/inflate.h` decodes and `stock/codecs/deflate/deflate.h` encodes DEFLATE (RFC 1951), bare or inside zlib (RFC 1950) or gzip (RFC 1952) framing. PNG uses the zlib form.

```cpp
stock::list < uint8_t > packed;
stock::list < uint8_t > back;

stock::deflate_zlib ( data, size, packed, stock::deflate_level::THOROUGH );

if ( stock::inflate_zlib ( packed.data ( ), packed.count ( ), back ) != stock::inflate_error::NONE )
	return false;
```

| Function | Reads or writes |
| --- | --- |
| `inflate ( from, size, out, most )` | A bare DEFLATE stream that must end exactly at `size` |
| `inflate_zlib ( from, size, out, most )` | Two header bytes, the stream, the Adler-32 of the output |
| `inflate_gzip ( from, size, out, most )` | One or more gzip members, their outputs joined |
| `inflate_stream ( from, size, out, most, window, used )` | Appends one bare stream to `out` and reports the bytes it used; for container formats |
| `deflate ( from, size, out, level )` | A bare DEFLATE stream |
| `deflate_zlib ( from, size, out, level )` | zlib framing, window 32 KB, no dictionary |
| `deflate_gzip ( from, size, out, level )` | One gzip member with no name and time zero |

### Decoding

The decoder is strict. Every input either decodes completely or returns an `inflate_error` with `out` emptied; it never reads outside `from`, never writes outside `out`, and always ends, because every step consumes input or fails.

| Error | Cause |
| --- | --- |
| `TRUNCATED` | The input ends inside a block, a header or a trailer |
| `BLOCK_KIND` | Block type 3 |
| `STORED_LENGTH` | A stored block's length does not match its complement |
| `CODE_LENGTHS` | More than 286 length or 30 distance codes, an over-subscribed or incomplete code, a repeat with nothing before it, a repeat past the end, or no end-of-block code |
| `SYMBOL` | Length symbols 286 and 287, distance symbols 30 and 31, or a bit pattern with no code |
| `DISTANCE` | A copy from before the start of the output or beyond the window |
| `TOO_LARGE` | The output would pass `most` (1 GB by default) |
| `TRAILING` | Bytes after the end of a bare or zlib stream |
| `HEADER` | A zlib header that fails its check or names another method or a window above 32 KB; a gzip member without the magic number, with another method or with reserved flags set |
| `DICTIONARY` | A zlib stream that needs a preset dictionary |
| `CHECKSUM` | Adler-32, the gzip CRC-32 or the gzip header CRC does not match |
| `LENGTH` | The gzip size field does not match |

Incomplete codes are refused except for the two cases RFC 1951 needs: a distance code with no codes at all (a block of only literals) and a code of a single one-bit length. Huffman symbols are read through a 1024-entry table for codes up to 10 bits and a canonical walk for longer ones. `inflate_error_name` gives a short name for messages.

### Encoding

| Level | Parsing | Blocks |
| --- | --- | --- |
| `STORE` | None | Stored blocks of up to 65535 bytes |
| `FAST` | Greedy, 4-byte hash, 8 chain steps, stop at 32 bytes | Stored, fixed or dynamic, whichever is smallest |
| `THOROUGH` | Lazy: a match is kept only if the next position has no longer one; 3-byte hash, 512 chain steps, stop at 258 | Stored, fixed or dynamic, whichever is smallest |

Blocks hold up to 24576 symbols. For each block the encoder counts the exact cost in bits of all three block kinds and writes the smallest, so incompressible data costs five bytes per stored block. Dynamic codes are built by `huffman_lengths`, which makes a Huffman code and then limits it to 15 bits (7 for the code length code) and fills the code space exactly, so every code it writes is complete. Code length runs use repeat codes 16, 17 and 18. Output is deterministic: the same input and level always give the same bytes.

The zlib level bits are 0 for `STORE`, 1 for `FAST` and 3 for `THOROUGH`. Inputs above 1 GB are refused; the functions then return false with `out` empty.

`stock/codecs/huffman` holds the code builder (`huffman_lengths`), canonical code assignment (`huffman_codes`, RFC 1951 section 3.2.2), the code space check (`huffman_shape_of`) and bit reversal. `stock/codecs/match` holds the hash chain match finder the encoders share.
