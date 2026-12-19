#include "image/apng/apng.h"
#include "stock/codecs/crc/crc.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool image::apng_begin ( apng_writer& writer, int32_t width, int32_t height, uint16_t delay_numerator, uint16_t delay_denominator ) {

	writer.width = 0;
	writer.height = 0;
	writer.frames = 0;
	writer.sequence = 0;
	writer.last_control = -1;
	writer.body.clear ( );
	writer.last.clear ( );

	if ( width <= 0 || height <= 0 || !size_allowed ( width, height ) || delay_denominator == 0 )
		return false;

	writer.width = width;
	writer.height = height;
	writer.delay_numerator = delay_numerator;
	writer.delay_denominator = delay_denominator;

	return true;

}

bool image::apng_near ( const uint8_t* a, const uint8_t* b, int32_t tolerance ) {

	if ( tolerance <= 0 )
		return stock::bytes_equal ( a, b, 4 );

	int32_t apart = stock::abs ( static_cast < int32_t > ( a [ 0 ] ) - b [ 0 ] ) + stock::abs ( static_cast < int32_t > ( a [ 1 ] ) - b [ 1 ] ) + stock::abs ( static_cast < int32_t > ( a [ 2 ] ) - b [ 2 ] );

	return a [ 3 ] == b [ 3 ] && apart <= tolerance;

}

bool image::apng_changed ( const uint8_t* before, const uint8_t* after, int32_t width, int32_t height, int32_t tolerance, int32_t box [ 4 ] ) {

	int64_t row = static_cast < int64_t > ( width ) * 4;
	int32_t top = -1;
	int32_t bottom = -1;
	int32_t left = width;
	int32_t right = -1;

	for ( int32_t y = 0; y < height; y++ ) {

		const uint8_t* a = before + static_cast < int64_t > ( y ) * row;
		const uint8_t* b = after + static_cast < int64_t > ( y ) * row;
		int32_t first = -1;
		int32_t last = -1;

		if ( tolerance <= 0 && stock::bytes_equal ( a, b, row ) )
			continue;

		for ( int32_t x = 0; x < width && first < 0; x++ )
			if ( !apng_near ( a + x * 4, b + x * 4, tolerance ) )
				first = x;

		if ( first < 0 )
			continue;

		for ( int32_t x = width - 1; x >= first && last < 0; x-- )
			if ( !apng_near ( a + x * 4, b + x * 4, tolerance ) )
				last = x;

		if ( top < 0 )
			top = y;

		bottom = y;
		left = stock::min ( left, first );
		right = stock::max ( right, last );

	}

	if ( top < 0 )
		return false;

	box [ 0 ] = left;
	box [ 1 ] = top;
	box [ 2 ] = right - left + 1;
	box [ 3 ] = bottom - top + 1;

	return true;

}

void image::apng_control_write ( stock::list < uint8_t >& out, const apng_control& control ) {

	stock::list < uint8_t > data;

	png_store32 ( data, control.sequence );
	png_store32 ( data, static_cast < uint32_t > ( control.width ) );
	png_store32 ( data, static_cast < uint32_t > ( control.height ) );
	png_store32 ( data, static_cast < uint32_t > ( control.x ) );
	png_store32 ( data, static_cast < uint32_t > ( control.y ) );
	data.push ( static_cast < uint8_t > ( control.delay_numerator >> 8 ) );
	data.push ( static_cast < uint8_t > ( control.delay_numerator ) );
	data.push ( static_cast < uint8_t > ( control.delay_denominator >> 8 ) );
	data.push ( static_cast < uint8_t > ( control.delay_denominator ) );
	data.push ( control.dispose );
	data.push ( control.blend );
	png_chunk ( out, "fcTL", data.data ( ), data.count ( ) );

}

bool image::apng_control_read ( const uint8_t* body, uint32_t length, apng_control& control ) {

	if ( length != APNG_CONTROL_BYTES )
		return false;

	uint32_t width = png_load32 ( body + 4 );
	uint32_t height = png_load32 ( body + 8 );
	uint32_t x = png_load32 ( body + 12 );
	uint32_t y = png_load32 ( body + 16 );

	if ( width == 0 || height == 0 || width > PICTURE_MOST_SIDE || height > PICTURE_MOST_SIDE || x > PICTURE_MOST_SIDE || y > PICTURE_MOST_SIDE || body [ 24 ] > APNG_DISPOSE_PREVIOUS || body [ 25 ] > APNG_BLEND_OVER )
		return false;

	control.sequence = png_load32 ( body );
	control.width = static_cast < int32_t > ( width );
	control.height = static_cast < int32_t > ( height );
	control.x = static_cast < int32_t > ( x );
	control.y = static_cast < int32_t > ( y );
	control.delay_numerator = static_cast < uint16_t > ( body [ 20 ] << 8 | body [ 21 ] );
	control.delay_denominator = static_cast < uint16_t > ( body [ 22 ] << 8 | body [ 23 ] );
	control.dispose = body [ 24 ];
	control.blend = body [ 25 ];

	return true;

}

bool image::apng_clear_kept ( const uint8_t* before, const uint8_t* after, int64_t stride, int32_t width, int32_t height, int32_t tolerance, stock::list < uint8_t >& part ) {

	const uint8_t clear [ 4 ] = { 0, 0, 0, 0 };

	part.clear ( );
	part.reserve ( static_cast < int32_t > ( static_cast < int64_t > ( width ) * height * 4 ) );

	for ( int32_t y = 0; y < height; y++ ) {

		const uint8_t* a = before + static_cast < int64_t > ( y ) * stride;
		const uint8_t* b = after + static_cast < int64_t > ( y ) * stride;

		for ( int32_t x = 0; x < width; x++ ) {

			if ( apng_near ( a + x * 4, b + x * 4, tolerance ) ) {

				part.add ( clear, 4 );

			} else {

				if ( b [ x * 4 + 3 ] != 255 )
					return false;

				part.add ( b + x * 4, 4 );

			}

		}

	}

	return true;

}

bool image::apng_add ( apng_writer& writer, const uint8_t* rgba ) {

	if ( writer.width <= 0 || writer.height <= 0 || !rgba || writer.frames >= APNG_FRAMES_MOST )
		return false;

	int64_t bytes = static_cast < int64_t > ( writer.width ) * writer.height * 4;
	int32_t box [ 4 ] = { 0, 0, writer.width, writer.height };

	if ( writer.frames > 0 && !apng_changed ( writer.last.data ( ), rgba, writer.width, writer.height, writer.tolerance, box ) ) {

		uint8_t* delay = writer.body.data ( ) + writer.last_control + 8 + 20;
		uint32_t longer = ( static_cast < uint32_t > ( delay [ 0 ] ) << 8 | delay [ 1 ] ) + writer.delay_numerator;

		if ( longer <= APNG_DELAY_MOST ) {

			delay [ 0 ] = static_cast < uint8_t > ( longer >> 8 );
			delay [ 1 ] = static_cast < uint8_t > ( longer );

			uint32_t sum = stock::crc32 ( writer.body.data ( ) + writer.last_control + 4, 4 + APNG_CONTROL_BYTES );
			uint8_t* check = writer.body.data ( ) + writer.last_control + 8 + APNG_CONTROL_BYTES;

			check [ 0 ] = static_cast < uint8_t > ( sum >> 24 );
			check [ 1 ] = static_cast < uint8_t > ( sum >> 16 );
			check [ 2 ] = static_cast < uint8_t > ( sum >> 8 );
			check [ 3 ] = static_cast < uint8_t > ( sum );

			return true;

		}

		box [ 0 ] = 0;
		box [ 1 ] = 0;
		box [ 2 ] = 1;
		box [ 3 ] = 1;

	}

	stock::list < uint8_t > raw;
	stock::list < uint8_t > packed;
	stock::list < uint8_t > part;
	int64_t stride = static_cast < int64_t > ( writer.width ) * 4;
	const uint8_t* corner = rgba + static_cast < int64_t > ( box [ 1 ] ) * stride + static_cast < int64_t > ( box [ 0 ] ) * 4;
	bool over = writer.frames > 0 && apng_clear_kept ( writer.last.data ( ) + ( corner - rgba ), corner, stride, box [ 2 ], box [ 3 ], writer.tolerance, part );

	if ( over )
		png_filter ( part.data ( ), static_cast < int64_t > ( box [ 2 ] ) * 4, box [ 2 ], box [ 3 ], 4, false, raw );
	else
		png_filter ( corner, stride, box [ 2 ], box [ 3 ], 4, false, raw );

	if ( !png_pack ( raw, packed ) )
		return false;

	apng_control control;

	control.blend = over ? APNG_BLEND_OVER : APNG_BLEND_SOURCE;
	control.sequence = writer.sequence++;
	control.x = box [ 0 ];
	control.y = box [ 1 ];
	control.width = box [ 2 ];
	control.height = box [ 3 ];
	control.delay_numerator = writer.delay_numerator;
	control.delay_denominator = writer.delay_denominator;
	writer.last_control = writer.body.count ( );
	apng_control_write ( writer.body, control );

	if ( writer.frames == 0 ) {

		png_chunk ( writer.body, "IDAT", packed.data ( ), packed.count ( ) );
		writer.last.fill ( static_cast < int32_t > ( bytes ), 0 );
		stock::bytes_copy ( writer.last.data ( ), rgba, bytes );

	} else {

		stock::list < uint8_t > data;

		png_store32 ( data, writer.sequence++ );
		data.add ( packed.data ( ), packed.count ( ) );
		png_chunk ( writer.body, "fdAT", data.data ( ), data.count ( ) );

		for ( int32_t y = 0; y < box [ 3 ]; y++ ) {

			uint8_t* shown = writer.last.data ( ) + ( corner - rgba ) + static_cast < int64_t > ( y ) * stride;
			const uint8_t* fresh = corner + static_cast < int64_t > ( y ) * stride;

			if ( !over ) {

				stock::bytes_copy ( shown, fresh, static_cast < int64_t > ( box [ 2 ] ) * 4 );

				continue;

			}

			for ( int32_t x = 0; x < box [ 2 ]; x++ )
				if ( part [ ( y * box [ 2 ] + x ) * 4 + 3 ] != 0 )
					stock::bytes_copy ( shown + x * 4, fresh + x * 4, 4 );

		}

	}

	writer.frames++;

	return true;

}

bool image::apng_finish ( const apng_writer& writer, int32_t plays, stock::list < uint8_t >& into ) {

	into.clear ( );

	if ( writer.frames <= 0 || plays < 0 )
		return false;

	const uint8_t signature [ PNG_SIGNATURE_BYTES ] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	const uint8_t intent = 0;
	stock::list < uint8_t > head;
	stock::list < uint8_t > animation;

	png_store32 ( head, static_cast < uint32_t > ( writer.width ) );
	png_store32 ( head, static_cast < uint32_t > ( writer.height ) );
	head.push ( 8 );
	head.push ( 6 );
	head.push ( 0 );
	head.push ( 0 );
	head.push ( 0 );
	png_store32 ( animation, static_cast < uint32_t > ( writer.frames ) );
	png_store32 ( animation, static_cast < uint32_t > ( plays ) );
	into.add ( signature, PNG_SIGNATURE_BYTES );
	png_chunk ( into, "IHDR", head.data ( ), head.count ( ) );
	png_chunk ( into, "sRGB", &intent, 1 );
	png_chunk ( into, "acTL", animation.data ( ), animation.count ( ) );
	into.add ( writer.body.data ( ), writer.body.count ( ) );
	png_chunk ( into, "IEND", nullptr, 0 );

	return true;

}

void image::apng_compose ( picture& canvas, const picture& part, const apng_control& control ) {

	for ( int32_t y = 0; y < control.height; y++ ) {

		for ( int32_t x = 0; x < control.width; x++ ) {

			float source [ 4 ];

			part.read ( x, y, source );

			if ( control.blend == APNG_BLEND_OVER && source [ 3 ] < 1.0f ) {

				float under [ 4 ];

				canvas.read ( control.x + x, control.y + y, under );

				float alpha = source [ 3 ] + under [ 3 ] * ( 1.0f - source [ 3 ] );

				for ( int32_t c = 0; c < 3; c++ )
					source [ c ] = alpha > 0.0f ? ( source [ c ] * source [ 3 ] + under [ c ] * under [ 3 ] * ( 1.0f - source [ 3 ] ) ) / alpha : 0.0f;

				source [ 3 ] = alpha;

			}

			canvas.write ( control.x + x, control.y + y, source );

		}

	}

}

image::status image::apng_settle ( apng_reading& reading, const apng_control& control, const stock::list < uint8_t >& packed, stock::list < apng_frame >& frames ) {

	if ( packed.empty ( ) )
		return status::TRUNCATED;

	if ( reading.canvas.empty ( ) && !reading.canvas.create ( reading.header.width, reading.header.height, layout::RGBA8 ) )
		return status::NO_MEMORY;

	if ( reading.has_previous ) {

		const apng_control& before = reading.previous;

		for ( int32_t y = before.y; y < before.y + before.height; y++ ) {

			uint8_t* row = reading.canvas.row ( y ) + static_cast < int64_t > ( before.x ) * 4;

			if ( before.dispose == APNG_DISPOSE_BACKGROUND )
				stock::bytes_zero ( row, static_cast < int64_t > ( before.width ) * 4 );
			else if ( before.dispose == APNG_DISPOSE_PREVIOUS && !reading.saved.empty ( ) )
				stock::bytes_copy ( row, reading.saved.row ( y ) + static_cast < int64_t > ( before.x ) * 4, static_cast < int64_t > ( before.width ) * 4 );

		}

	}

	picture part;
	status unpacked = png_unpack ( reading.header, packed, control.width, control.height, part );

	if ( unpacked != status::OK )
		return unpacked;

	apng_control used = control;

	if ( frames.empty ( ) && used.dispose == APNG_DISPOSE_PREVIOUS )
		used.dispose = APNG_DISPOSE_BACKGROUND;

	if ( used.dispose == APNG_DISPOSE_PREVIOUS )
		reading.saved = reading.canvas;

	apng_compose ( reading.canvas, part, used );

	apng_frame made;

	made.image = reading.canvas;
	made.delay_numerator = used.delay_numerator;
	made.delay_denominator = used.delay_denominator == 0 ? 100 : used.delay_denominator;
	frames.push ( stock::move ( made ) );
	reading.previous = used;
	reading.has_previous = true;

	return status::OK;

}

image::status image::apng_read ( const uint8_t* data, int64_t size, stock::list < apng_frame >& frames, int32_t& plays ) {

	frames.clear ( );
	plays = 0;

	if ( !png_is ( data, size ) )
		return status::NOT_THIS_FORMAT;

	apng_reading reading;
	apng_control control;
	stock::list < uint8_t > packed;
	stock::list < uint8_t > still;
	bool controlled = false;
	bool animated = false;
	bool seen_data = false;
	bool ended = false;
	uint32_t declared = 0;
	uint32_t next = 0;
	int64_t at = PNG_SIGNATURE_BYTES;

	while ( at + 12 <= size ) {

		uint32_t length = png_load32 ( data + at );
		const uint8_t* name = data + at + 4;
		const uint8_t* body = data + at + 8;

		if ( length > PNG_CHUNK_MOST || static_cast < int64_t > ( length ) > size - at - 12 )
			return status::TRUNCATED;

		if ( stock::crc32 ( name, static_cast < int64_t > ( length ) + 4 ) != png_load32 ( body + length ) )
			return status::BAD_CHECKSUM;

		status taken = png_take ( reading.header, name, body, length );

		if ( taken != status::OK )
			return taken;

		if ( stock::bytes_equal ( name, "acTL", 4 ) ) {

			if ( length != 8 || seen_data || animated )
				return status::BAD_DATA;

			uint32_t times = png_load32 ( body + 4 );

			declared = png_load32 ( body );
			plays = times > 0x7FFFFFFF ? 0x7FFFFFFF : static_cast < int32_t > ( times );
			animated = true;

			if ( declared == 0 || declared > APNG_FRAMES_MOST )
				return status::BAD_DATA;

		} else if ( stock::bytes_equal ( name, "fcTL", 4 ) ) {

			if ( reading.header.channels == 0 )
				return status::BAD_HEADER;

			if ( !animated )
				return status::BAD_DATA;

			if ( controlled ) {

				status settled = apng_settle ( reading, control, packed, frames );

				if ( settled != status::OK )
					return settled;

			}

			if ( !apng_control_read ( body, length, control ) || control.sequence != next++ || control.x + control.width > reading.header.width || control.y + control.height > reading.header.height )
				return status::BAD_DATA;

			if ( !seen_data && ( control.x != 0 || control.y != 0 || control.width != reading.header.width || control.height != reading.header.height ) )
				return status::BAD_DATA;

			if ( frames.count ( ) >= static_cast < int32_t > ( declared ) )
				return status::BAD_DATA;

			controlled = true;
			packed.clear ( );

		} else if ( stock::bytes_equal ( name, "IDAT", 4 ) ) {

			if ( controlled && frames.empty ( ) )
				packed.add ( body, static_cast < int32_t > ( length ) );
			else
				still.add ( body, static_cast < int32_t > ( length ) );

			seen_data = true;

		} else if ( stock::bytes_equal ( name, "fdAT", 4 ) ) {

			if ( !controlled || !seen_data || length < 4 || png_load32 ( body ) != next++ )
				return status::BAD_DATA;

			packed.add ( body + 4, static_cast < int32_t > ( length - 4 ) );

		} else if ( stock::bytes_equal ( name, "IEND", 4 ) ) {

			ended = true;

			break;

		}

		at += 12 + static_cast < int64_t > ( length );

	}

	if ( reading.header.channels == 0 )
		return status::BAD_HEADER;

	if ( !ended || !seen_data || ( reading.header.color == 3 && reading.header.palette_count == 0 ) )
		return status::TRUNCATED;

	if ( !animated ) {

		apng_control whole;

		whole.width = reading.header.width;
		whole.height = reading.header.height;

		return apng_settle ( reading, whole, still, frames );

	}

	if ( controlled ) {

		status settled = apng_settle ( reading, control, packed, frames );

		if ( settled != status::OK )
			return settled;

	}

	return frames.count ( ) == static_cast < int32_t > ( declared ) ? status::OK : status::BAD_DATA;

}