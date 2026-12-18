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
