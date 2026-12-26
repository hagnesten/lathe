#include "play/cels/reading/reading.h"
#include "sdk/lathe/lathe.h"
#include "stock/strings/writer/writer.h"

bool play::cel_parse ( const char* letters, int32_t size, cel_sheet& out, stock::text& why ) {

	stock::lines_document read;
	int64_t version = 0;

	out = cel_sheet ( );

	if ( size <= 0 || !stock::lines_read ( letters, size, read ) ) {

		why = size > 0 ? read.problem : stock::text ( "it is empty" );

		return false;

	}

	if ( !stock::lines_word_is ( read, 0, 0, "lathe" ) || !stock::lines_word_is ( read, 0, 1, "cels" ) || !stock::lines_whole ( read, 0, 2, 1, 1, version ) ) {

		why = stock::text ( "it does not start with lathe cels 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		const char* wrong = cel_line ( read, line, out );

		if ( !wrong )
			continue;

		why = stock::writer ( ).add ( "line " ).number ( read.lines [ line ].number ).add ( ": " ).add ( wrong ).take ( );

		return false;

	}

	for ( cel_clip& clip : out.clips ) {

		if ( clip.steps.empty ( ) ) {

			why = stock::writer ( ).add ( "clip " ).add ( clip.name ).add ( " has no steps" ).take ( );

			return false;

		}

		cel_plan ( clip );

	}

	return true;

}

const char* play::cel_line ( const stock::lines_document& read, int32_t line, cel_sheet& out ) {

	if ( stock::lines_word_is ( read, line, 0, "sheet" ) || stock::lines_word_is ( read, line, 0, "size" ) || stock::lines_word_is ( read, line, 0, "pixels" ) )
		return cel_sheet_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "cell" ) )
		return cel_cell_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "look" ) )
		return cel_look_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "frame" ) )
		return cel_frame_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "clip" ) )
		return cel_clip_line ( read, line, out );

	if ( stock::lines_word_is ( read, line, 0, "step" ) || stock::lines_word_is ( read, line, 0, "steps" ) )
		return cel_step_line ( read, line, out );

	return "a line starts with sheet, size, pixels, cell, look, frame, clip, step or steps";

}

const char* play::cel_sheet_line ( const stock::lines_document& read, int32_t line, cel_sheet& out ) {

	int32_t count = stock::lines_tokens ( read, line );
	int64_t across = 0;
	int64_t down = 0;

	if ( stock::lines_word_is ( read, line, 0, "pixels" ) )
		return count == 2 && stock::lines_real ( read, line, 1, 0.001, CEL_PIXELS_MOST, out.pixels ) ? nullptr : "pixels is how many of the picture's pixels make one unit";

	bool sheet = stock::lines_word_is ( read, line, 0, "sheet" );
	int64_t most = sheet ? CEL_SIDE_MOST : CEL_PIXELS_MOST;

	if ( count != 3 || !stock::lines_whole ( read, line, 1, 1, most, across ) || !stock::lines_whole ( read, line, 2, 1, most, down ) )
		return sheet ? "a sheet is its cells across and down, from 1 to 256 each" : "size is the picture's width and height in pixels";

	( sheet ? out.columns : out.width ) = static_cast < int32_t > ( across );
	( sheet ? out.rows : out.height ) = static_cast < int32_t > ( down );

	return nullptr;

}

const char* play::cel_cell_line ( const stock::lines_document& read, int32_t line, cel_sheet& out ) {

	int64_t sides [ 4 ] = { };

	if ( out.width == 0 )
		return "the size of the picture comes before its cells";

	if ( out.cells.count ( ) >= CEL_CELLS_MOST )
		return "there are at most 4096 cells";

	if ( stock::lines_tokens ( read, line ) != 5 )
		return "a cell is its left, top, width and height in pixels";

	for ( int32_t i = 0; i < 4; i++ )
		if ( !stock::lines_whole ( read, line, 1 + i, i < 2 ? 0 : 1, CEL_PIXELS_MOST, sides [ i ] ) )
			return "a cell is its left, top, width and height in pixels";

	if ( sides [ 0 ] + sides [ 2 ] > out.width || sides [ 1 ] + sides [ 3 ] > out.height )
		return "a cell lies inside the picture";

	out.cells.push ( { static_cast < int32_t > ( sides [ 0 ] ), static_cast < int32_t > ( sides [ 1 ] ), static_cast < int32_t > ( sides [ 2 ] ), static_cast < int32_t > ( sides [ 3 ] ) } );

	return nullptr;

}

const char* play::cel_look_line ( const stock::lines_document& read, int32_t line, cel_sheet& out ) {

	int32_t count = stock::lines_tokens ( read, line );
	cel_look made;

	if ( out.looks.count ( ) >= CEL_LOOKS_MOST )
		return "there are at most 256 looks";

	if ( ( count != 3 && !( count == 5 && stock::lines_word_is ( read, line, 3, "normals" ) && stock::lines_words ( read, line, 4, made.normals ) ) ) || !cel_name ( read, line, 1, made.name ) || !stock::lines_words ( read, line, 2, made.picture ) )
		return "a look is a name and a picture, and maybe normals and a second picture";

	for ( const cel_look& other : out.looks )
		if ( other.name == made.name )
			return "two looks have the same name";

	out.looks.push ( made );

	return nullptr;

}

const char* play::cel_frame_line ( const stock::lines_document& read, int32_t line, cel_sheet& out ) {

	int32_t count = stock::lines_tokens ( read, line );
	int64_t frame = 0;

	if ( !stock::lines_whole ( read, line, 1, 0, cel_frame_count ( out ) - 1, frame ) )
		return "a frame is the number of a cell of the sheet, from 0";

	cel_frame& into = cel_frame_at ( out, static_cast < int32_t > ( frame ) );

	if ( stock::lines_word_is ( read, line, 2, "shape" ) )
		return cel_shape_line ( read, line, into );

	if ( stock::lines_word_is ( read, line, 2, "name" ) )
		return cel_name_line ( read, line, static_cast < int32_t > ( frame ), out );

	if ( stock::lines_word_is ( read, line, 2, "border" ) )
		return cel_border_line ( read, line, static_cast < int32_t > ( frame ), out );

	if ( stock::lines_word_is ( read, line, 2, "pivot" ) ) {

		if ( count != 5 || !stock::lines_real ( read, line, 3, -8.0, 8.0, into.pivot.x ) || !stock::lines_real ( read, line, 4, -8.0, 8.0, into.pivot.y ) )
			return "a pivot is an x and a y, where 0 0 is the bottom left of the cell and 1 1 the top right";

		into.pivoted = true;

		return nullptr;

	}

	cel_point made;

	if ( !stock::lines_word_is ( read, line, 2, "point" ) || ( count != 6 && count != 7 ) || !cel_name ( read, line, 3, made.name ) || !stock::lines_real ( read, line, 4, -8.0, 8.0, made.at.x ) || !stock::lines_real ( read, line, 5, -8.0, 8.0, made.at.y ) || ( count == 7 && !stock::lines_real ( read, line, 6, -360.0, 360.0, made.turn ) ) )
		return "a frame has a name, a pivot, a border, a shape, or a point with a name, an x, a y and maybe degrees";

	if ( into.points.count ( ) >= CEL_POINTS_MOST )
		return "a frame has at most 32 points";

	for ( const cel_point& other : into.points )
		if ( other.name == made.name )
			return "two points of the frame have the same name";

	into.points.push ( made );

	return nullptr;

}

const char* play::cel_name_line ( const stock::lines_document& read, int32_t line, int32_t frame, cel_sheet& out ) {

	stock::text name;

	if ( stock::lines_tokens ( read, line ) != 4 || !cel_name ( read, line, 3, name ) )
		return "a frame's name is up to 63 letters";

	uint32_t key = lathe::event_key ( name.get ( ) );

	for ( int32_t i = 0; i < out.frames.count ( ); i++ )
		if ( i != frame && out.frames [ i ].key == key )
			return "two frames have the same name";

	out.frames [ frame ].name = name;
	out.frames [ frame ].key = key;

	return nullptr;

}

const char* play::cel_border_line ( const stock::lines_document& read, int32_t line, int32_t frame, cel_sheet& out ) {

	cel_cell cell = cel_cell_at ( out, frame );
	stock::vector4 border;
	float* sides [ 4 ] = { &border.x, &border.y, &border.z, &border.w };

	if ( out.width == 0 )
		return "the size of the picture comes before a border";

	if ( stock::lines_tokens ( read, line ) != 7 )
		return "a border is the pixels kept at the left, bottom, right and top";

	for ( int32_t i = 0; i < 4; i++ )
		if ( !stock::lines_real ( read, line, 3 + i, 0.0, CEL_PIXELS_MOST, *sides [ i ] ) )
			return "a border is the pixels kept at the left, bottom, right and top";

	if ( border.x + border.z > static_cast < float > ( cell.width ) || border.y + border.w > static_cast < float > ( cell.height ) )
		return "a border fits inside its cell";

	out.frames [ frame ].border = border;
	out.frames [ frame ].bordered = true;

	return nullptr;

}

play::cel_cell play::cel_cell_at ( const cel_sheet& from, int32_t frame ) {

	if ( frame >= 0 && frame < from.cells.count ( ) )
		return from.cells [ frame ];

	cel_cell made;

	made.width = stock::max ( from.width / from.columns, 1 );
	made.height = stock::max ( from.height / from.rows, 1 );
	made.x = frame % from.columns * made.width;
	made.y = frame / from.columns * made.height;

	return made;

}

const char* play::cel_shape_line ( const stock::lines_document& read, int32_t line, cel_frame& into ) {

	int32_t count = stock::lines_tokens ( read, line ) - 3;

	if ( count < 6 || count % 2 != 0 || count > CEL_CORNERS_MOST * 2 )
		return "a shape is 3 to 32 corners, each an x and a y";

	into.shape.clear ( );

	for ( int32_t i = 0; i < count; i += 2 ) {

		stock::vector2 corner;

		if ( !stock::lines_real ( read, line, 3 + i, -8.0, 8.0, corner.x ) || !stock::lines_real ( read, line, 4 + i, -8.0, 8.0, corner.y ) )
			return "a shape is 3 to 32 corners, each an x and a y";

		into.shape.push ( corner );

	}

	return nullptr;

}

const char* play::cel_clip_line ( const stock::lines_document& read, int32_t line, cel_sheet& out ) {

	cel_clip made;

	if ( out.clips.count ( ) >= CEL_CLIPS_MOST )
		return "there are at most 512 clips";

	if ( stock::lines_tokens ( read, line ) != 5 || !cel_name ( read, line, 1, made.name ) || !stock::lines_word_is ( read, line, 2, "rate" ) || !stock::lines_real ( read, line, 3, 0.001, CEL_RATE_MOST, made.rate ) )
		return "a clip is a name, a rate and loop, once or swing, as clip \"walk\" rate 12 loop";

	bool known = false;

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( !stock::lines_word_is ( read, line, 4, cel_way_word ( static_cast < cel_way > ( i ) ) ) )
			continue;

		made.way = static_cast < cel_way > ( i );
		known = true;

	}

	if ( !known )
		return "a clip plays in a loop, once or in a swing";

	made.key = lathe::event_key ( made.name.get ( ) );

	for ( const cel_clip& other : out.clips )
		if ( other.key == made.key )
			return "two clips have the same name";

	out.clips.push ( made );

	return nullptr;

}

const char* play::cel_step_line ( const stock::lines_document& read, int32_t line, cel_sheet& out ) {

	int32_t count = stock::lines_tokens ( read, line );
	int64_t most = cel_frame_count ( out ) - 1;
	int64_t first = 0;
	int64_t last = 0;

	if ( out.clips.empty ( ) )
		return "a step belongs to the clip above it";

	cel_clip& clip = out.clips.back ( );

	if ( stock::lines_word_is ( read, line, 0, "steps" ) ) {

		if ( count != 3 || !stock::lines_whole ( read, line, 1, 0, most, first ) || !stock::lines_whole ( read, line, 2, first, most, last ) )
			return "steps are the first and the last of a run of frames of the sheet";

		if ( clip.steps.count ( ) + last - first + 1 > CEL_STEPS_MOST )
			return "a clip has at most 1024 steps";

		for ( int64_t frame = first; frame <= last; frame++ ) {

			cel_step made;

			made.frame = static_cast < int32_t > ( frame );
			clip.steps.push ( made );

		}

		return nullptr;

	}

	cel_step made;
	int32_t at = 2;

	if ( !stock::lines_whole ( read, line, 1, 0, most, first ) )
		return "a step is a frame of the sheet, and maybe hold and an event, as step 8 hold 2 event \"step\"";

	made.frame = static_cast < int32_t > ( first );

	if ( stock::lines_word_is ( read, line, at, "hold" ) ) {

		if ( !stock::lines_real ( read, line, at + 1, 0.001, CEL_HOLD_MOST, made.hold ) )
			return "a hold is how many times as long as the others the step stays";

		at += 2;

	}

	if ( stock::lines_word_is ( read, line, at, "event" ) ) {

		if ( !cel_name ( read, line, at + 1, made.event ) )
			return "an event has a name of up to 63 letters";

		at += 2;

	}

	if ( at != count )
		return "a step is a frame of the sheet, and maybe hold and an event, as step 8 hold 2 event \"step\"";

	if ( clip.steps.count ( ) >= CEL_STEPS_MOST )
		return "a clip has at most 1024 steps";

	clip.steps.push ( made );

	return nullptr;

}

bool play::cel_name ( const stock::lines_document& read, int32_t line, int32_t at, stock::text& out ) {

	return stock::lines_words ( read, line, at, out ) && !out.empty ( ) && out.size ( ) <= CEL_NAME_MOST;

}

const char* play::cel_way_word ( cel_way way ) {

	return way == cel_way::ONCE ? "once" : way == cel_way::SWING ? "swing" : "loop";

}

int32_t play::cel_frame_count ( const cel_sheet& from ) {

	return from.cells.empty ( ) ? from.columns * from.rows : from.cells.count ( );

}

play::cel_frame& play::cel_frame_at ( cel_sheet& into, int32_t frame ) {

	while ( into.frames.count ( ) <= frame )
		into.frames.emplace ( );

	return into.frames [ frame ];

}

void play::cel_plan ( cel_clip& clip ) {

	int32_t count = clip.steps.count ( );

	clip.path.clear ( );
	clip.starts.clear ( );
	clip.length = 0.0f;

	for ( int32_t i = 0; i < count; i++ )
		clip.path.push ( i );

	for ( int32_t i = count - 2; clip.way == cel_way::SWING && i > 0; i-- )
		clip.path.push ( i );

	for ( int32_t step : clip.path ) {

		clip.starts.push ( clip.length );
		clip.length += clip.steps [ step ].hold / clip.rate;

	}

}

void play::cel_write ( const cel_sheet& from, stock::lines_writer& out ) {

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "cels" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );

	if ( from.width > 0 ) {

		stock::lines_word ( out, "size" );
		stock::lines_integer ( out, from.width );
		stock::lines_integer ( out, from.height );
		stock::lines_end ( out );

	}

	if ( from.cells.empty ( ) ) {

		stock::lines_word ( out, "sheet" );
		stock::lines_integer ( out, from.columns );
		stock::lines_integer ( out, from.rows );
		stock::lines_end ( out );

	}

	if ( from.pixels > 0.0f ) {

		stock::lines_word ( out, "pixels" );
		stock::lines_number ( out, from.pixels );
		stock::lines_end ( out );

	}

	for ( const cel_cell& cell : from.cells ) {

		stock::lines_word ( out, "cell" );
		stock::lines_integer ( out, cell.x );
		stock::lines_integer ( out, cell.y );
		stock::lines_integer ( out, cell.width );
		stock::lines_integer ( out, cell.height );
		stock::lines_end ( out );

	}

	for ( const cel_look& look : from.looks ) {

		stock::lines_word ( out, "look" );
		stock::lines_text ( out, look.name.get ( ) );
		stock::lines_text ( out, look.picture.get ( ) );

		if ( !look.normals.empty ( ) ) {

			stock::lines_word ( out, "normals" );
			stock::lines_text ( out, look.normals.get ( ) );

		}

		stock::lines_end ( out );

	}

	for ( int32_t i = 0; i < from.frames.count ( ) && i < cel_frame_count ( from ); i++ )
		cel_write_frame ( from.frames [ i ], i, out );

	for ( const cel_clip& clip : from.clips )
		cel_write_clip ( clip, out );

}

void play::cel_write_frame ( const cel_frame& from, int32_t frame, stock::lines_writer& out ) {

	if ( !from.name.empty ( ) ) {

		stock::lines_word ( out, "frame" );
		stock::lines_integer ( out, frame );
		stock::lines_word ( out, "name" );
		stock::lines_text ( out, from.name.get ( ) );
		stock::lines_end ( out );

	}

	if ( from.pivoted ) {

		stock::lines_word ( out, "frame" );
		stock::lines_integer ( out, frame );
		stock::lines_word ( out, "pivot" );
		stock::lines_number ( out, from.pivot.x );
		stock::lines_number ( out, from.pivot.y );
		stock::lines_end ( out );

	}

	if ( from.bordered ) {

		stock::lines_word ( out, "frame" );
		stock::lines_integer ( out, frame );
		stock::lines_word ( out, "border" );
		stock::lines_number ( out, from.border.x );
		stock::lines_number ( out, from.border.y );
		stock::lines_number ( out, from.border.z );
		stock::lines_number ( out, from.border.w );
		stock::lines_end ( out );

	}

	for ( const cel_point& point : from.points ) {

		stock::lines_word ( out, "frame" );
		stock::lines_integer ( out, frame );
		stock::lines_word ( out, "point" );
		stock::lines_text ( out, point.name.get ( ) );
		stock::lines_number ( out, point.at.x );
		stock::lines_number ( out, point.at.y );

		if ( point.turn != 0.0f )
			stock::lines_number ( out, point.turn );

		stock::lines_end ( out );

	}

	if ( from.shape.empty ( ) )
		return;

	stock::lines_word ( out, "frame" );
	stock::lines_integer ( out, frame );
	stock::lines_word ( out, "shape" );

	for ( stock::vector2 corner : from.shape ) {

		stock::lines_number ( out, corner.x );
		stock::lines_number ( out, corner.y );

	}

	stock::lines_end ( out );

}

void play::cel_write_clip ( const cel_clip& from, stock::lines_writer& out ) {

	stock::lines_word ( out, "clip" );
	stock::lines_text ( out, from.name.get ( ) );
	stock::lines_word ( out, "rate" );
	stock::lines_number ( out, from.rate );
	stock::lines_word ( out, cel_way_word ( from.way ) );
	stock::lines_end ( out );

	for ( int32_t i = 0; i < from.steps.count ( ); i++ ) {

		const cel_step& step = from.steps [ i ];
		int32_t last = i;

		while ( cel_step_plain ( step ) && last + 1 < from.steps.count ( ) && cel_step_plain ( from.steps [ last + 1 ] ) && from.steps [ last + 1 ].frame == from.steps [ last ].frame + 1 )
			last++;

		stock::lines_word ( out, last > i ? "steps" : "step" );
		stock::lines_integer ( out, step.frame );

		if ( last > i ) {

			stock::lines_integer ( out, from.steps [ last ].frame );
			i = last;

		}

		if ( step.hold != 1.0f ) {

			stock::lines_word ( out, "hold" );
			stock::lines_number ( out, step.hold );

		}

		if ( !step.event.empty ( ) ) {

			stock::lines_word ( out, "event" );
			stock::lines_text ( out, step.event.get ( ) );

		}

		stock::lines_end ( out );

	}

}

bool play::cel_step_plain ( const cel_step& step ) {

	return step.hold == 1.0f && step.event.empty ( );

}