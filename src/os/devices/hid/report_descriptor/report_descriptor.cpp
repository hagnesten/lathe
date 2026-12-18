#include "os/devices/hid/report_descriptor/report_descriptor.h"

const char* os::hid_problem_name ( hid_problem which ) {

	const char* names [ 13 ] = { "none", "cut short", "collections nested too deep", "collections do not balance", "too many pushes", "pop with nothing pushed", "too many fields", "too many usages", "report too long", "too many reports", "bad report id", "usage range runs backward", "bad field size" };
	int32_t at = static_cast < int32_t > ( which );

	return at >= 0 && at < 13 ? names [ at ] : "unknown";

}

bool os::hid_fail ( hid_parser& parser, hid_problem problem, int32_t at ) {

	parser.layout->problem = problem;
	parser.layout->problem_at = at;
	parser.layout->fields.clear ( );
	parser.layout->spans.clear ( );
	parser.layout->reports.clear ( );
	parser.layout->application = 0;

	return false;

}

uint32_t os::hid_full_usage ( const hid_parser& parser, hid_local_usage usage ) {

	if ( usage.size == 4 )
		return usage.value;

	return ( ( parser.now.page & 0xFFFFu ) << 16 ) | ( usage.value & 0xFFFFu );

}

os::hid_report* os::hid_find_report ( hid_layout& layout, hid_kind kind, uint8_t id ) {

	for ( hid_report& each : layout.reports )
		if ( each.kind == kind && each.id == id )
			return &each;

	return nullptr;

}

const os::hid_report* os::hid_find_report ( const hid_layout& layout, hid_kind kind, uint8_t id ) {

	for ( const hid_report& each : layout.reports )
		if ( each.kind == kind && each.id == id )
			return &each;

	return nullptr;

}

bool os::hid_add_main ( hid_parser& parser, hid_kind kind, uint32_t flags, int32_t at ) {

	hid_layout& layout = *parser.layout;
	const hid_globals& now = parser.now;
	int64_t bits = static_cast < int64_t > ( now.report_size ) * now.report_count;

	if ( now.report_size < 0 || now.report_count < 0 || bits > HID_MOST_REPORT_BITS )
		return hid_fail ( parser, hid_problem::REPORT_TOO_LONG, at );

	hid_report* report = hid_find_report ( layout, kind, now.report_id );

	if ( !report ) {

		if ( layout.reports.count ( ) >= HID_MOST_REPORTS )
			return hid_fail ( parser, hid_problem::TOO_MANY_REPORTS, at );

		hid_report made;

		made.kind = kind;
		made.id = now.report_id;
		report = &layout.reports.push ( made );

	}

	if ( report->bits + bits > HID_MOST_REPORT_BITS )
		return hid_fail ( parser, hid_problem::REPORT_TOO_LONG, at );

	if ( bits == 0 ) {

		parser.locals = hid_locals ( );

		return true;

	}

	if ( layout.fields.count ( ) >= HID_MOST_FIELDS )
		return hid_fail ( parser, hid_problem::TOO_MANY_FIELDS, at );

	if ( layout.spans.count ( ) + parser.locals.spans.count ( ) > HID_MOST_SPANS )
		return hid_fail ( parser, hid_problem::TOO_MANY_USAGES, at );

	hid_field field;

	field.kind = kind;
	field.report_id = now.report_id;
	field.flags = flags;
	field.bit_offset = report->bits;
	field.bit_size = now.report_size;
	field.count = now.report_count;
	field.logical_least = now.logical_least;
	field.logical_most = now.logical_most;
	field.physical_least = now.physical_least;
	field.physical_most = now.physical_most;
	field.unit = now.unit;
	field.unit_exponent = now.unit_exponent;

	if ( field.logical_most < field.logical_least && now.logical_most_bare <= 0x7FFFFFFFu )
		field.logical_most = static_cast < int32_t > ( now.logical_most_bare );

	if ( field.physical_most < field.physical_least && now.physical_most_bare <= 0x7FFFFFFFu )
		field.physical_most = static_cast < int32_t > ( now.physical_most_bare );

	if ( field.physical_least == 0 && field.physical_most == 0 ) {

		field.physical_least = field.logical_least;
		field.physical_most = field.logical_most;

	}

	field.first_span = layout.spans.count ( );
	field.span_count = parser.locals.spans.count ( );
	layout.spans.add ( parser.locals.spans.data ( ), parser.locals.spans.count ( ) );

	for ( int32_t level = 0; level < parser.depth; level++ ) {

		if ( parser.collection_kinds [ level ] == HID_COLLECTION_APPLICATION && field.application == 0 )
			field.application = parser.collections [ level ];

		field.collection = parser.collections [ level ];

	}

	layout.fields.push ( field );
	report->bits += static_cast < int32_t > ( bits );
	parser.locals = hid_locals ( );

	return true;

}

bool os::hid_parse ( const uint8_t* bytes, int32_t size, hid_layout& layout ) {

	hid_parser parser;

	parser.layout = &layout;
	layout.fields.clear ( );
	layout.spans.clear ( );
	layout.reports.clear ( );
	layout.application = 0;
	layout.numbered = false;
	layout.problem = hid_problem::NONE;
	layout.problem_at = -1;

	if ( size < 0 || ( !bytes && size > 0 ) )
		return hid_fail ( parser, hid_problem::CUT_SHORT, 0 );

	int32_t at = 0;

	while ( at < size ) {

		int32_t start = at;
		uint8_t prefix = bytes [ at ];

		if ( prefix == 0xFE ) {

			if ( size - at < 3 || size - at - 3 < bytes [ at + 1 ] )
				return hid_fail ( parser, hid_problem::CUT_SHORT, start );

			at += 3 + bytes [ at + 1 ];

			continue;

		}

		int32_t length = prefix & 3;

		if ( length == 3 )
			length = 4;

		if ( size - at - 1 < length )
			return hid_fail ( parser, hid_problem::CUT_SHORT, start );

		uint32_t data = 0;

		for ( int32_t i = 0; i < length; i++ )
			data |= static_cast < uint32_t > ( bytes [ at + 1 + i ] ) << ( 8 * i );

		int32_t signed_data = static_cast < int32_t > ( data );

		if ( length == 1 )
			signed_data = static_cast < int8_t > ( data );
		else if ( length == 2 )
			signed_data = static_cast < int16_t > ( data );

		int32_t type = ( prefix >> 2 ) & 3;
		int32_t tag = prefix >> 4;

		at += 1 + length;

		if ( type == 0 ) {

			if ( tag == 8 || tag == 9 || tag == 11 ) {

				hid_kind kind = tag == 8 ? hid_kind::INPUT : tag == 9 ? hid_kind::OUTPUT : hid_kind::FEATURE;

				if ( !hid_add_main ( parser, kind, data, start ) )
					return false;

			} else if ( tag == 10 ) {

				if ( parser.depth >= HID_MOST_DEPTH )
					return hid_fail ( parser, hid_problem::TOO_DEEP, start );

				parser.collections [ parser.depth ] = parser.locals.spans.empty ( ) ? 0 : parser.locals.spans [ 0 ].least;
				parser.collection_kinds [ parser.depth ] = static_cast < uint8_t > ( data );

				if ( data == HID_COLLECTION_APPLICATION && layout.application == 0 )
					layout.application = parser.collections [ parser.depth ];

				parser.depth++;
				parser.locals = hid_locals ( );

			} else if ( tag == 12 ) {

				if ( parser.depth == 0 )
					return hid_fail ( parser, hid_problem::UNBALANCED, start );

				parser.depth--;
				parser.locals = hid_locals ( );

			} else {

				parser.locals = hid_locals ( );

			}

		} else if ( type == 1 ) {

			if ( tag == 0 ) {

				parser.now.page = data & 0xFFFFu;

			} else if ( tag == 1 ) {

				parser.now.logical_least = signed_data;

			} else if ( tag == 2 ) {

				parser.now.logical_most = signed_data;
				parser.now.logical_most_bare = data;

			} else if ( tag == 3 ) {

				parser.now.physical_least = signed_data;

			} else if ( tag == 4 ) {

				parser.now.physical_most = signed_data;
				parser.now.physical_most_bare = data;

			} else if ( tag == 5 ) {

				parser.now.unit_exponent = ( data & 0x8u ) != 0 ? static_cast < int32_t > ( data & 0xFu ) - 16 : static_cast < int32_t > ( data & 0xFu );

			} else if ( tag == 6 ) {

				parser.now.unit = data;

			} else if ( tag == 7 ) {

				if ( data > HID_MOST_REPORT_BITS )
					return hid_fail ( parser, hid_problem::REPORT_TOO_LONG, start );

				parser.now.report_size = static_cast < int32_t > ( data );

			} else if ( tag == 8 ) {

				if ( data == 0 || data > 255 )
					return hid_fail ( parser, hid_problem::BAD_REPORT_ID, start );

				parser.now.report_id = static_cast < uint8_t > ( data );
				layout.numbered = true;

			} else if ( tag == 9 ) {

				if ( data > HID_MOST_REPORT_BITS )
					return hid_fail ( parser, hid_problem::REPORT_TOO_LONG, start );

				parser.now.report_count = static_cast < int32_t > ( data );

			} else if ( tag == 10 ) {

				if ( parser.pushes >= HID_MOST_PUSHES )
					return hid_fail ( parser, hid_problem::TOO_MANY_PUSHES, start );

				parser.saved [ parser.pushes++ ] = parser.now;

			} else if ( tag == 11 ) {

				if ( parser.pushes == 0 )
					return hid_fail ( parser, hid_problem::POP_EMPTY, start );

				parser.now = parser.saved [ --parser.pushes ];

			}

		} else if ( type == 2 ) {

			hid_locals& locals = parser.locals;
			hid_local_usage usage;

			usage.value = data;
			usage.size = length;

			if ( tag == 0 ) {

				if ( locals.spans.count ( ) >= HID_MOST_SPANS_PER_ITEM )
					return hid_fail ( parser, hid_problem::TOO_MANY_USAGES, start );

				hid_span span;

				span.least = span.most = hid_full_usage ( parser, usage );
				locals.spans.push ( span );

			} else if ( tag == 1 || tag == 2 ) {

				if ( tag == 1 ) {

					locals.least = usage;
					locals.has_least = true;

				} else {

					locals.most = usage;
					locals.has_most = true;

				}

				if ( locals.has_least && locals.has_most ) {

					hid_span span;

					span.least = hid_full_usage ( parser, locals.least );
					span.most = hid_full_usage ( parser, locals.most );

					if ( span.least > span.most )
						return hid_fail ( parser, hid_problem::BAD_RANGE, start );

					if ( locals.spans.count ( ) >= HID_MOST_SPANS_PER_ITEM )
						return hid_fail ( parser, hid_problem::TOO_MANY_USAGES, start );

					locals.spans.push ( span );
					locals.has_least = false;
					locals.has_most = false;

				}

			}

		}

	}

	if ( parser.depth != 0 )
		return hid_fail ( parser, hid_problem::UNBALANCED, size );

	if ( layout.numbered )
		for ( const hid_report& each : layout.reports )
			if ( each.id == 0 )
				return hid_fail ( parser, hid_problem::BAD_REPORT_ID, size );

	return true;

}

int32_t os::hid_report_bytes ( const hid_layout& layout, hid_kind kind, uint8_t id ) {

	const hid_report* report = hid_find_report ( layout, kind, id );

	if ( !report )
		return -1;

	return ( report->bits + 7 ) / 8 + ( layout.numbered ? 1 : 0 );

}

int32_t os::hid_usage_count ( const hid_layout& layout, const hid_field& field ) {

	int64_t total = 0;

	for ( int32_t i = 0; i < field.span_count; i++ ) {

		const hid_span& span = layout.spans [ field.first_span + i ];

		total += static_cast < int64_t > ( span.most ) - span.least + 1;

	}

	return total > 0x7FFFFFFF ? 0x7FFFFFFF : static_cast < int32_t > ( total );

}

uint32_t os::hid_usage_at ( const hid_layout& layout, const hid_field& field, int32_t slot ) {

	if ( field.span_count <= 0 || field.first_span < 0 || field.first_span + field.span_count > layout.spans.count ( ) )
		return 0;

	int64_t left = slot < 0 ? 0 : slot;

	for ( int32_t i = 0; i < field.span_count; i++ ) {

		const hid_span& span = layout.spans [ field.first_span + i ];
		int64_t width = static_cast < int64_t > ( span.most ) - span.least + 1;

		if ( left < width )
			return static_cast < uint32_t > ( span.least + left );

		left -= width;

	}

	return layout.spans [ field.first_span + field.span_count - 1 ].most;

}

bool os::hid_read_bits ( const uint8_t* report, int32_t size, int32_t bit_offset, int32_t bit_size, uint32_t& out ) {

	out = 0;

	if ( !report || bit_offset < 0 || bit_size < 1 || bit_size > 32 || static_cast < int64_t > ( bit_offset ) + bit_size > static_cast < int64_t > ( size ) * 8 )
		return false;

	for ( int32_t i = 0; i < bit_size; i++ ) {

		int32_t bit = bit_offset + i;

		out |= static_cast < uint32_t > ( ( report [ bit >> 3 ] >> ( bit & 7 ) ) & 1 ) << i;

	}

	return true;

}

bool os::hid_write_bits ( uint8_t* report, int32_t size, int32_t bit_offset, int32_t bit_size, uint32_t value ) {

	if ( !report || bit_offset < 0 || bit_size < 1 || bit_size > 32 || static_cast < int64_t > ( bit_offset ) + bit_size > static_cast < int64_t > ( size ) * 8 )
		return false;

	for ( int32_t i = 0; i < bit_size; i++ ) {

		int32_t bit = bit_offset + i;
		uint8_t mask = static_cast < uint8_t > ( 1u << ( bit & 7 ) );

		if ( ( value >> i ) & 1u )
			report [ bit >> 3 ] = static_cast < uint8_t > ( report [ bit >> 3 ] | mask );
		else
			report [ bit >> 3 ] = static_cast < uint8_t > ( report [ bit >> 3 ] & ~mask );

	}

	return true;

}

int32_t os::hid_field_bit ( const hid_layout& layout, const hid_field& field, int32_t slot ) {

	return ( layout.numbered ? 8 : 0 ) + field.bit_offset + slot * field.bit_size;

}

bool os::hid_read_value ( const hid_layout& layout, const hid_field& field, const uint8_t* report, int32_t size, int32_t slot, int32_t& value ) {

	value = 0;

	if ( slot < 0 || slot >= field.count || field.bit_size < 1 || field.bit_size > 32 )
		return false;

	if ( layout.numbered && ( size < 1 || report [ 0 ] != field.report_id ) )
		return false;

	uint32_t bits = 0;

	if ( !hid_read_bits ( report, size, hid_field_bit ( layout, field, slot ), field.bit_size, bits ) )
		return false;

	if ( field.logical_least < 0 && field.bit_size < 32 && ( bits & ( 1u << ( field.bit_size - 1 ) ) ) != 0 )
		bits |= ~0u << field.bit_size;

	value = static_cast < int32_t > ( bits );

	return true;

}

bool os::hid_write_value ( const hid_layout& layout, const hid_field& field, uint8_t* report, int32_t size, int32_t slot, int32_t value ) {

	if ( slot < 0 || slot >= field.count || field.bit_size < 1 || field.bit_size > 32 )
		return false;

	if ( layout.numbered ) {

		if ( size < 1 )
			return false;

		report [ 0 ] = field.report_id;

	}

	return hid_write_bits ( report, size, hid_field_bit ( layout, field, slot ), field.bit_size, static_cast < uint32_t > ( value ) );

}