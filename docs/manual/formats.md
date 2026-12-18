# Data formats

`src/stock/formats` reads and writes text data formats from memory. Nothing here touches a file; read the bytes with the OS layer first. JSON, CSV, INI and XML are here; the line format for scenes follows.

## JSON

### Reading

```
stock::json_document document;

if ( stock::json_read ( letters, size, document ) ) {

	int32_t volume = stock::json_member ( document, 0, "volume" );
	double level = stock::json_number_of ( document, volume, 1.0 );

}
```

`json_read` reads one value (usually an object) into a `json_document`: every value is a `json_node` in one list, the root at index 0, with children linked by index (`first`, `next`, `last`, `count`), and every string unescaped into one shared buffer of letters, each ended by a zero byte so it can be used as C text. Nothing else is allocated per value.

| Call | Gives |
| --- | --- |
| `json_member ( document, object, name )` | The member with that name, or `JSON_NO_NODE`; when a name is repeated, the last one |
| `json_item ( document, list, index )` | The item at an index |
| `json_kind_of`, `json_at` | The kind (`NOTHING` for null, `TRUTH`, `NUMBER`, `TEXT`, `LIST`, `OBJECT`) and the node itself |
| `json_text_of`, `json_key_of` | A string value and a member's name (`text_size` and `key_size` give their byte lengths, since a string may hold `\u0000`) |
| `json_number_of`, `json_integer_of`, `json_truth_of` | Values with a fallback for the wrong kind or a missing node |

A number is read once into a correctly rounded `double` with stock's own scanner. When it has no fraction or exponent and fits, it is also kept exactly as an `int64_t` (`whole`, `integer`), so ids past 2^53 survive.

### What it accepts

By default exactly RFC 8259, with a UTF-8 byte order mark skipped:

- Numbers as the grammar gives them: no leading zeros, no `+`, no bare `.` or exponent, no `NaN` or `Infinity`; a number too large for a double is refused.
- Strings must be valid UTF-8 with no raw control characters; escapes are the eight single letters and `\uXXXX`, with surrogate pairs joined into one code point and a surrogate on its own refused.
- Nothing may follow the value but white space.
- Values nest at most 256 deep (`json_options.depth_most`), so a hostile document cannot run the reader out of stack.

`json_options.comments` allows `//` and `/* */` comments and `json_options.trailing_commas` a comma before a closing bracket, for hand-written settings files.

A refused document leaves `problem` (the reason), `line` and `column` (counted in code points from 1) and no half-read nodes.

### Writing

```
stock::json_writer to;

to.pretty = true;
stock::json_begin_object ( to );
stock::json_key ( to, "name" );
stock::json_write_text ( to, "Ember" );
stock::json_key ( to, "sizes" );
stock::json_begin_list ( to );
stock::json_write_integer ( to, 8 );
stock::json_write_number ( to, 0.25 );
stock::json_end ( to );
stock::json_end ( to );
```

writes into `to.out`, a `stock::writer`. Commas, and in pretty mode new lines and two-space indents (`indent`), are placed by the writer; empty lists and objects stay on one line. Numbers use the shortest digits that read back to the same double, so a written and re-read number keeps its bits; NaN and infinities, which JSON cannot hold, are written as `null`. Strings escape quotes, backslashes and control characters and keep other UTF-8 as it is. `json_write_node` writes any read node back out, so reading and writing compact output gives the same text.

### Tests

`json_reads_every_kind_of_value`, `json_accepts_what_the_standard_allows`, `json_refuses_what_the_standard_refuses`, `json_options_allow_comments_and_trailing_commas`, `json_writes_and_reads_back` (including 2,000 random doubles with the same bits), `json_reports_where_it_failed`, `json_survives_damaged_input` (20,000 randomly damaged and cut documents).

## CSV

`csv_read ( letters, size, table, options )` reads comma-separated values as RFC 4180 gives them: fields in double quotes may hold separators, quotes written twice and line ends; rows end at CRLF, LF or a lone CR; a byte order mark is skipped and a last line end makes no empty row. `csv_options.separator` picks another separator (a tab, a semicolon). By default a quote inside a field that does not start with one is refused; `strict_quotes = false` keeps it as a letter.

Fields are kept like JSON strings: one buffer of letters, each field ended by a zero byte, and a list of where each row starts.

| Call | Gives |
| --- | --- |
| `csv_rows`, `csv_fields ( table, row )` | How many rows, and fields in a row |
| `csv_field ( table, row, column )`, `csv_field_size` | A field as C text and its length, null past the end |
| `csv_column ( table, name )` | The column whose first-row field is `name` |

`table.ragged` is set when rows have different numbers of fields, and `columns_most` is the widest row. A refused table leaves `problem` and `line`. `csv_write_field ( out, value, size, separator, first )` quotes a field only when it holds the separator, a quote or a line end, and `csv_end_row` ends a row with CRLF.

## INI

`ini_read ( letters, size, document )` reads settings files: `[section]` lines, `key = value` lines, and comment lines starting with `;` or `#`. Keys before the first section belong to the section with no name. Keys and values are trimmed; a `;` or `#` after a space ends an unquoted value, so `path = a#b` keeps its mark. A value in double quotes keeps its spaces and comment marks and reads `\"`, `\\`, `\n`, `\r` and `\t`. A section that appears twice is one section, and a key that appears twice gives its last value.

| Call | Gives |
| --- | --- |
| `ini_find ( document, section, key )` | The value as C text, or null |
| `ini_number`, `ini_truth` | A value read as a number, or as `true`, `yes`, `on`, `1`, `false`, `no`, `off` or `0`; false when it is missing or does not read |
| `ini_write_section`, `ini_write_entry` | Write them back; a value is quoted only when it needs to be |

A line that is none of these, an empty key, a section never closed, text after a section name and a quoted value never closed are refused with the line number.

### Tests

`csv_reads_fields_quotes_and_line_ends`, `csv_refuses_broken_quotes`, `csv_writes_and_reads_back`, `ini_reads_sections_keys_and_comments`, `ini_refuses_broken_lines`, `ini_writes_and_reads_back`, `tables_text_survive_damaged_input`.

## XML

`xml_read ( letters, size, document, options )` reads XML 1.0 and refuses anything that is not well formed. Like JSON, the document is one list of `xml_node`s (elements and texts, children linked by index, the root element at index 0), one list of `xml_attribute`s and one buffer of letters with every name, value and text unescaped and ended by a zero byte.

| Call | Gives |
| --- | --- |
| `xml_name_of`, `xml_text_of` | An element's name, a text node's letters |
| `xml_attribute_of ( document, node, name )` | An attribute's value, or null |
| `xml_child ( document, node, name )` | The first child element with that name, or of any name when `name` is null |
| `xml_next_named ( document, node )` | The next sibling element with the same name |
| `xml_inner_text ( document, node, out )` | All text inside an element, in order |

Each element also keeps its `line`, for messages from importers.

What it reads: the XML declaration (only as the very first thing), comments, processing instructions (skipped), a DOCTYPE without declarations (skipped), elements, attributes in either quote, text, CDATA sections, the five predefined entities and decimal and hex character references. Text in one element between child elements becomes one text node, with comments taken out and CDATA joined in; text that is only white space is dropped unless `keep_blank_text` is set. Line ends become line feeds, and in attribute values tabs and line ends become spaces, as the standard says.

What it refuses, with `problem`, `line` and `column`: invalid UTF-8 and characters XML does not allow, names that break the name rules, mismatched or missing end tags, a second root or text outside the root, an attribute given twice or without quotes, `<` in an attribute value, any entity other than the five, character references to characters XML does not allow, `--` inside a comment, `]]>` in text, and elements nested deeper than `depth_most` (256). A DOCTYPE with its own declarations is refused, so no entity can expand into more text.

`xml_writer` writes documents: `xml_declaration`, `xml_begin ( to, name )`, `xml_write_attribute`, `xml_write_text` and `xml_end` (which closes an element with no content as `<name/>`). With `pretty` set, child elements go on their own lines indented by `indent` spaces, except inside an element that holds text, which stays on one line so its text is unchanged. Attribute values escape quotes, `<`, `>`, `&`, tabs and line ends; text escapes `<`, `>`, `&` and carriage returns.

### Tests

`xml_reads_elements_attributes_and_text`, `xml_refuses_what_is_not_well_formed`, `xml_writes_and_reads_back`, `xml_reports_where_it_failed`, `xml_survives_damaged_input`.