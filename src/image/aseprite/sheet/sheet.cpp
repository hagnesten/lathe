#include "image/aseprite/sheet/sheet.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

image::blend_mode image::aseprite_blend ( uint16_t mode ) {

	const blend_mode modes [ 19 ] = { blend_mode::NORMAL, blend_mode::MULTIPLY, blend_mode::SCREEN, blend_mode::OVERLAY, blend_mode::DARKEN, blend_mode::LIGHTEN, blend_mode::COLOR_DODGE, blend_mode::COLOR_BURN, blend_mode::HARD_LIGHT, blend_mode::SOFT_LIGHT, blend_mode::DIFFERENCE, blend_mode::EXCLUSION, blend_mode::HUE, blend_mode::SATURATION, blend_mode::COLOR, blend_mode::LUMINOSITY, blend_mode::ADDITION, blend_mode::SUBTRACT, blend_mode::DIVIDE };

	return mode < 19 ? modes [ mode ] : blend_mode::NORMAL;

}

bool image::aseprite_layer_shown ( const aseprite_file& file, int32_t layer ) {

	for ( int32_t hops = 0; layer >= 0 && layer < file.layers.count ( ) && hops < SHEET_LAYER_DEPTH_MOST; hops++ ) {

		const aseprite_layer& one = file.layers [ layer ];

		if ( ( one.flags & ASEPRITE_LAYER_VISIBLE ) == 0 || ( one.flags & ASEPRITE_LAYER_REFERENCE ) != 0 )
			return false;

		layer = one.parent;

	}

	return true;

}

int32_t image::aseprite_layer_named ( const aseprite_file& file, const char* name ) {

	for ( int32_t i = 0; name && i < file.layers.count ( ); i++ )
		if ( file.layers [ i ].name == name )
			return i;

	return -1;

}

bool image::aseprite_cel_picture ( const aseprite_file& file, const aseprite_cel& cel, int32_t layer, picture& out ) {

	if ( cel.width <= 0 || cel.height <= 0 )
		return false;

	const aseprite_layer& owner = file.layers [ layer ];

	if ( cel.kind == aseprite_cel_kind::TILEMAP ) {

		const aseprite_tileset* set = nullptr;

		for ( const aseprite_tileset& one : file.tilesets )
			if ( one.id == owner.tileset )
				set = &one;

		if ( !set || set->width <= 0 || set->height <= 0 || static_cast < int64_t > ( cel.width ) * set->width > ASEPRITE_SIDE_MOST || static_cast < int64_t > ( cel.height ) * set->height > ASEPRITE_SIDE_MOST || !out.create ( cel.width * set->width, cel.height * set->height, layout::RGBA8 ) )
			return false;

		int32_t step = cel.tile_bits / 8;

		for ( int32_t ty = 0; ty < cel.height; ty++ ) {

			for ( int32_t tx = 0; tx < cel.width; tx++ ) {

				const uint8_t* at = cel.data.data ( ) + ( static_cast < int64_t > ( ty ) * cel.width + tx ) * step;
				uint32_t value = step == 4 ? stock::read_le32 ( at ) : step == 2 ? stock::read_le16 ( at ) : at [ 0 ];

				aseprite_tile_draw ( file, *set, value, cel, out, tx * set->width, ty * set->height );

			}

		}

		return true;

	}

	if ( !out.create ( cel.width, cel.height, layout::RGBA8 ) )
		return false;

	int64_t count = static_cast < int64_t > ( cel.width ) * cel.height;
	const uint8_t* from = cel.data.data ( );
	uint8_t* to = out.pixels;
	bool background = ( owner.flags & ASEPRITE_LAYER_BACKGROUND ) != 0;

	for ( int64_t i = 0; i < count; i++ ) {

		if ( file.depth == 32 ) {

			to [ i * 4 ] = from [ i * 4 ];
			to [ i * 4 + 1 ] = from [ i * 4 + 1 ];
			to [ i * 4 + 2 ] = from [ i * 4 + 2 ];
			to [ i * 4 + 3 ] = from [ i * 4 + 3 ];

		} else if ( file.depth == 16 ) {

			to [ i * 4 ] = from [ i * 2 ];
			to [ i * 4 + 1 ] = from [ i * 2 ];
			to [ i * 4 + 2 ] = from [ i * 2 ];
			to [ i * 4 + 3 ] = from [ i * 2 + 1 ];

		} else {

			uint8_t index = from [ i ];

			if ( index == file.transparent && !background )
				continue;

			for ( int32_t c = 0; c < 4; c++ )
				to [ i * 4 + c ] = file.palette [ index ] [ c ];

		}

	}

	return true;

}

void image::aseprite_tile_draw ( const aseprite_file& file, const aseprite_tileset& set, uint32_t value, const aseprite_cel& cel, picture& onto, int32_t x, int32_t y ) {

	uint32_t mask = cel.tile_mask != 0 ? cel.tile_mask : 0x1FFFFFFFu;
	int64_t index = value & mask;
	int32_t bytes = aseprite_pixel_bytes ( file.depth );

	if ( index <= 0 || index >= set.count || set.data.empty ( ) )
		return;

	bool flip_x = cel.flip_x != 0 && ( value & cel.flip_x ) != 0;
	bool flip_y = cel.flip_y != 0 && ( value & cel.flip_y ) != 0;
	bool swap = cel.flip_diagonal != 0 && ( value & cel.flip_diagonal ) != 0;
	int32_t wide = set.width;
	int32_t high = set.height;

	for ( int32_t py = 0; py < high; py++ ) {

		for ( int32_t px = 0; px < wide; px++ ) {

			int32_t sx = px;
			int32_t sy = py;

			if ( flip_y )
				sy = high - 1 - sy;

			if ( flip_x )
				sx = wide - 1 - sx;

			if ( swap && wide == high ) {

				int32_t kept = sx;

				sx = sy;
				sy = kept;

			}

			const uint8_t* from = set.data.data ( ) + ( ( index * high + sy ) * wide + sx ) * bytes;
			uint8_t* to = onto.row ( y + py ) + ( x + px ) * 4;

			if ( bytes == 4 ) {

				stock::bytes_copy ( to, from, 4 );

			} else if ( bytes == 2 ) {

				to [ 0 ] = from [ 0 ];
				to [ 1 ] = from [ 0 ];
				to [ 2 ] = from [ 0 ];
				to [ 3 ] = from [ 1 ];

			} else if ( from [ 0 ] != file.transparent ) {

				stock::bytes_copy ( to, file.palette [ from [ 0 ] ], 4 );

			}

		}

	}

}

void image::aseprite_draw_layer ( const aseprite_file& file, int32_t layer, int32_t frame, int32_t depth, picture& onto ) {

	const aseprite_layer& one = file.layers [ layer ];
	float opacity = static_cast < float > ( one.opacity ) / 255.0f;
	blend_mode mode = aseprite_blend ( one.blend );

	if ( depth > SHEET_LAYER_DEPTH_MOST )
		return;

	if ( one.kind == ASEPRITE_KIND_GROUP ) {

		bool plain = ( file.flags & ASEPRITE_GROUP_OPACITY_VALID ) == 0 || ( mode == blend_mode::NORMAL && one.opacity == 255 );

		if ( plain ) {

			aseprite_draw_children ( file, layer, frame, depth + 1, onto );

			return;

		}

		picture inside;

		if ( !inside.create ( onto.width, onto.height, layout::RGBA8 ) )
			return;

		aseprite_draw_children ( file, layer, frame, depth + 1, inside );
		blending_draw ( onto, inside, 0, 0, mode, opacity );

		return;

	}

	const aseprite_cel* cel = aseprite_cel_at ( file, layer, frame );
	picture pixels;

	if ( !cel || !aseprite_cel_picture ( file, *cel, layer, pixels ) )
		return;

	blending_draw ( onto, pixels, cel->x, cel->y, mode, opacity * static_cast < float > ( cel->opacity ) / 255.0f );

}

void image::aseprite_draw_children ( const aseprite_file& file, int32_t group, int32_t frame, int32_t depth, picture& onto ) {

	stock::list < aseprite_order > order;

	for ( int32_t i = 0; i < file.layers.count ( ); i++ ) {

		if ( file.layers [ i ].parent != group )
			continue;

		aseprite_order made;
		const aseprite_cel* cel = file.layers [ i ].kind == ASEPRITE_KIND_GROUP ? nullptr : aseprite_cel_at ( file, i, frame );

		made.layer = i;
		made.z = cel ? cel->z : 0;
		made.key = order.count ( ) + made.z;
		order.push ( made );

	}

	stock::sort_stable ( order, [ ] ( const aseprite_order& a, const aseprite_order& b ) {

		return a.key < b.key || ( a.key == b.key && a.z < b.z );

	} );

	for ( const aseprite_order& one : order ) {

		const aseprite_layer& layer = file.layers [ one.layer ];

		if ( ( layer.flags & ASEPRITE_LAYER_VISIBLE ) == 0 || ( layer.flags & ASEPRITE_LAYER_REFERENCE ) != 0 )
			continue;

		aseprite_draw_layer ( file, one.layer, frame, depth, onto );

	}

}

bool image::aseprite_compose ( const aseprite_file& file, int32_t frame, int32_t only, picture& out ) {

	if ( frame < 0 || frame >= file.frames.count ( ) || !out.create ( file.width, file.height, layout::RGBA8 ) )
		return false;

	if ( only >= 0 && only < file.layers.count ( ) )
		aseprite_draw_layer ( file, only, frame, 0, out );
	else
		aseprite_draw_children ( file, -1, frame, 0, out );

	return true;

}

int32_t image::aseprite_gcd ( int32_t a, int32_t b ) {

	while ( b != 0 ) {

		int32_t rest = a % b;

		a = b;
		b = rest;

	}

	return a;

}

void image::aseprite_steps ( const aseprite_file& file, int32_t from, int32_t to, uint8_t direction, int32_t repeat, stock::list < aseprite_step >& out ) {

	int32_t passes = repeat > 0 ? repeat : 1;
	bool backward = direction == ASEPRITE_REVERSE || direction == ASEPRITE_PING_PONG_REVERSE;
	bool bouncing = direction == ASEPRITE_PING_PONG || direction == ASEPRITE_PING_PONG_REVERSE;

	out.clear ( );

	for ( int32_t pass = 0; pass < passes && out.count ( ) < SHEET_STEPS_MOST; pass++ ) {

		bool down = bouncing && ( pass % 2 ) == 1 ? !backward : backward;
		int32_t length = to - from + 1;

		for ( int32_t i = 0; i < length && out.count ( ) < SHEET_STEPS_MOST; i++ ) {

			if ( bouncing && pass > 0 && i == 0 && length > 1 )
				continue;

			aseprite_step made;

			made.frame = down ? to - i : from + i;
			made.duration = stock::max ( 1, file.frames [ made.frame ].duration );
			out.push ( made );

		}

		if ( bouncing && repeat == 0 && length > 1 ) {

			for ( int32_t i = 1; i < length - 1 && out.count ( ) < SHEET_STEPS_MOST; i++ ) {

				aseprite_step made;

				made.frame = backward ? from + i : to - i;
				made.duration = stock::max ( 1, file.frames [ made.frame ].duration );
				out.push ( made );

			}

		}

	}

}

bool image::aseprite_steady ( const stock::list < aseprite_step >& steps, int64_t& total ) {

	int64_t start = 0;
	int64_t count = steps.count ( );

	total = 0;

	for ( const aseprite_step& one : steps )
		total += one.duration;

	for ( int32_t i = 0; i < steps.count ( ); i++ ) {

		int64_t off = start * count - total * i;

		if ( off > count || off < -count )
			return false;

		start += steps [ i ].duration;

	}

	return true;

}

bool image::aseprite_clip_plan ( const aseprite_file& file, aseprite_clip& clip, stock::list < aseprite_cell >& cells ) {

	stock::list < aseprite_step > steps;
	bool even = true;
	int32_t shared = 0;

	aseprite_steps ( file, clip.from, clip.to, clip.direction, clip.repeat, steps );
	clip.loop = clip.repeat == 0;

	if ( steps.empty ( ) )
		return false;

	for ( const aseprite_step& one : steps ) {

		even = even && one.duration == steps [ 0 ].duration;
		shared = aseprite_gcd ( one.duration, shared );

	}

	int64_t total = 0;
	bool steady = !even && aseprite_steady ( steps, total );

	if ( clip.direction == ASEPRITE_FORWARD && clip.repeat <= 1 && ( even || steady ) ) {

		clip.first = clip.from;
		clip.count = clip.to - clip.from + 1;
		clip.rate = steady ? static_cast < float > ( clip.count ) * 1000.0f / static_cast < float > ( total ) : 1000.0f / static_cast < float > ( steps [ 0 ].duration );
		clip.exact = true;

		return true;

	}

	int32_t expanded = 0;

	for ( const aseprite_step& one : steps )
		expanded += one.duration / shared;

	clip.first = cells.count ( );
	clip.exact = !steady && expanded <= SHEET_CLIP_CELLS_MOST;

	if ( clip.exact ) {

		for ( const aseprite_step& one : steps ) {

			for ( int32_t copy = 0; copy < one.duration / shared; copy++ ) {

				aseprite_cell made;

				made.frame = one.frame;
				made.duration = shared;
				cells.push ( made );

			}

		}

		clip.count = expanded;
		clip.rate = 1000.0f / static_cast < float > ( shared );

		return true;

	}

	int32_t kept = stock::min ( steps.count ( ), SHEET_CLIP_CELLS_MOST );
	int32_t kept_time = 0;

	for ( int32_t i = 0; i < kept; i++ ) {

		aseprite_cell made;

		made.frame = steps [ i ].frame;
		made.duration = steps [ i ].duration;
		kept_time += steps [ i ].duration;
		cells.push ( made );

	}

	clip.count = kept;
	clip.exact = steady && kept == steps.count ( );
	clip.rate = static_cast < float > ( kept ) * 1000.0f / static_cast < float > ( stock::max ( 1, kept_time ) );

	return true;

}

bool image::aseprite_sheet_make ( const aseprite_file& file, int32_t only, aseprite_sheet& out, stock::text& why ) {

	out = aseprite_sheet ( );
	out.cell_width = file.width;
	out.cell_height = file.height;

	if ( file.frames.empty ( ) || file.width <= 0 || file.height <= 0 ) {

		why = stock::text ( "the file has no frames to lay out" );

		return false;

	}

	for ( int32_t f = 0; f < file.frames.count ( ); f++ ) {

		aseprite_cell made;

		made.frame = f;
		made.duration = stock::max ( 1, file.frames [ f ].duration );
		out.cells.push ( made );

	}

	bool named_all = false;

	for ( const aseprite_tag& tag : file.tags )
		named_all = named_all || tag.name == "all";

	aseprite_clip whole;

	whole.name = stock::text ( named_all ? "all frames" : "all" );
	whole.from = 0;
	whole.to = file.frames.count ( ) - 1;

	if ( aseprite_clip_plan ( file, whole, out.cells ) )
		out.clips.push ( whole );

	for ( const aseprite_tag& tag : file.tags ) {

		aseprite_clip made;

		made.name = tag.name;
		made.from = tag.from;
		made.to = tag.to;
		made.direction = tag.direction;
		made.repeat = tag.repeat;

		if ( aseprite_clip_plan ( file, made, out.cells ) )
			out.clips.push ( made );

	}

	int32_t total = out.cells.count ( );
	int32_t widest = stock::min ( SHEET_GRID_MOST, SHEET_SIDE_MOST / file.width );
	int32_t tallest = stock::min ( SHEET_GRID_MOST, SHEET_SIDE_MOST / file.height );
	int32_t columns = 1;

	while ( columns * columns < total )
		columns++;

	columns = stock::max ( 1, stock::min ( columns, widest ) );

	int32_t rows = ( total + columns - 1 ) / columns;

	if ( widest < 1 || rows > tallest ) {

		why = stock::writer ( ).add ( "the sheet needs " ).number ( total ).add ( " cells of " ).number ( file.width ).letter ( 'x' ).number ( file.height ).add ( ", more than fit in " ).number ( SHEET_SIDE_MOST ).add ( " pixels and " ).number ( SHEET_GRID_MOST ).add ( " cells each way" ).take ( );

		return false;

	}

	out.columns = columns;
	out.rows = rows;

	for ( int32_t i = 0; i < total; i++ ) {

		out.cells [ i ].x = ( i % columns ) * file.width;
		out.cells [ i ].y = ( i / columns ) * file.height;

	}

	if ( !out.pixels.create ( columns * file.width, rows * file.height, layout::RGBA8 ) ) {

		why = stock::text ( "there is no memory for the sheet" );

		return false;

	}

	for ( int32_t f = 0; f < file.frames.count ( ); f++ ) {

		picture frame;

		if ( !aseprite_compose ( file, f, only, frame ) ) {

			why = stock::text ( "there is no memory to draw a frame" );

			return false;

		}

		for ( const aseprite_cell& cell : out.cells ) {

			if ( cell.frame != f )
				continue;

			for ( int32_t row = 0; row < file.height; row++ )
				stock::bytes_copy ( out.pixels.row ( cell.y + row ) + cell.x * 4, frame.row ( row ), static_cast < int64_t > ( file.width ) * 4 );

		}

	}

	return true;

}

int32_t image::aseprite_clip_named ( const aseprite_sheet& sheet, const char* name ) {

	for ( int32_t i = 0; name && i < sheet.clips.count ( ); i++ )
		if ( sheet.clips [ i ].name == name )
			return i;

	return -1;

}

int32_t image::aseprite_slice_named ( const aseprite_file& file, const char* name ) {

	for ( int32_t i = 0; name && i < file.slices.count ( ); i++ )
		if ( file.slices [ i ].name == name )
			return i;

	return -1;

}

bool image::aseprite_slice_picture ( const aseprite_file& file, const char* name, int32_t only, picture& out, stock::text& why ) {

	int32_t found = aseprite_slice_named ( file, name );

	if ( found < 0 || file.slices [ found ].keys.empty ( ) ) {

		why = stock::writer ( ).add ( "the file has no slice named " ).add ( name ? name : "" ).take ( );

		return false;

	}

	const aseprite_slice_key& key = file.slices [ found ].keys [ 0 ];
	picture frame;
	int32_t left = stock::max ( 0, key.x );
	int32_t top = stock::max ( 0, key.y );
	int64_t right = stock::min < int64_t > ( file.width, static_cast < int64_t > ( key.x ) + key.width );
	int64_t bottom = stock::min < int64_t > ( file.height, static_cast < int64_t > ( key.y ) + key.height );

	if ( right <= left || bottom <= top ) {

		why = stock::writer ( ).add ( "slice " ).add ( name ).add ( " lies outside the canvas" ).take ( );

		return false;

	}

	if ( !aseprite_compose ( file, stock::clamp ( key.frame, 0, file.frames.count ( ) - 1 ), only, frame ) || !out.create ( static_cast < int32_t > ( right - left ), static_cast < int32_t > ( bottom - top ), layout::RGBA8 ) ) {

		why = stock::text ( "there is no memory to cut the slice" );

		return false;

	}

	for ( int32_t row = 0; row < out.height; row++ )
		stock::bytes_copy ( out.row ( row ), frame.row ( top + row ) + left * 4, static_cast < int64_t > ( out.width ) * 4 );

	return true;

}