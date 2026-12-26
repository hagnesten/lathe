#include "workshop/cels/cels.h"
#include "workshop/browsing/browsing.h"
#include "workshop/contouring/contouring.h"
#include "workshop/dicing/dicing.h"
#include "workshop/filling/filling.h"
#include "workshop/journal/journal.h"
#include "workshop/making/making.h"
#include "workshop/sheets/sheets.h"
#include "image/silhouette/silhouette.h"
#include "os/files/files/files.h"
#include "play/cels/playing/playing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"

void workshop::cels_register ( action_registry& registry ) {

	const uint32_t edits = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT;
	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the cel sheet, as @id", .required = true };
	const argument_row frame = { .name = "frame", .kind = argument_kind::WHOLE, .tip = "The cell of the sheet, from 0", .required = true, .least = 0.0, .most = CEL_CELLS_MOST - 1 };
	const action_row rows [ ] = {
		{
			.name = "cels_create",
			.title = "Make cel sheet",
			.description = "Writes a .cels file for the sheet a 2D sprite shows and has the sprite play it. An Aseprite file's tags become clips with each frame's own time, and its slices with a pivot become points; another sheet gets one clip of all its cells. A flipbook on the entity is taken off. It is one step.",
			.keywords = "sprite sheet animation clip frame flipbook aseprite tag event",
			.needs = edits,
			.run = cels_create,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the 2D sprite, as @id", .required = true },
				{ .name = "path", .tip = "The .cels file to write in the game's folder; beside the picture and named after it when left out" }
			}
		},
		{
			.name = "cels_clip",
			.title = "Change cel clip",
			.description = "Makes a clip of a cel sheet, or changes the parts given of one that is there. Steps that stay on the same frame keep their holds and events. It is one step.",
			.keywords = "sprite animation clip frames rate loop once swing new",
			.needs = edits,
			.run = cels_clip,
			.arguments = {
				id,
				{ .name = "name", .tip = "The clip's name", .required = true },
				{ .name = "frames", .tip = "Its frames in order, such as 0-7 or 4 5 6 5" },
				{ .name = "rate", .kind = argument_kind::NUMBER, .tip = "Steps a second", .least = 0.001, .most = CEL_RATE_MOST },
				{ .name = "way", .kind = argument_kind::CHOICE, .tip = "Over and over, once, or there and back over and over", .choices = "loop once swing" },
				{ .name = "rename", .tip = "A new name for it" }
			}
		},
		{
			.name = "cels_step",
			.title = "Change cel step",
			.description = "Changes one step of a clip: how long it stays, or the event it sends when it starts. It is one step.",
			.keywords = "sprite animation frame hold duration event footstep",
			.needs = edits,
			.run = cels_step,
			.arguments = {
				id,
				{ .name = "clip", .tip = "The clip", .required = true },
				{ .name = "step", .kind = argument_kind::WHOLE, .tip = "Which of its steps, from 0", .required = true, .least = 0.0, .most = CEL_STEPS_MOST - 1 },
				{ .name = "hold", .kind = argument_kind::NUMBER, .tip = "How many times as long as the others it stays", .least = 0.001, .most = CEL_HOLD_MOST },
				{ .name = "event", .tip = "The event's name; an empty one takes it off" }
			}
		},
		{
			.name = "cels_look",
			.title = "Change cel look",
			.description = "Makes a look of a cel sheet, another picture laid out the same way, or changes one that is there. It is one step.",
			.keywords = "sprite skin variant swap costume picture set",
			.needs = edits,
			.run = cels_look,
			.arguments = {
				id,
				{ .name = "name", .tip = "The look's name", .required = true },
				{ .name = "picture", .tip = "Its picture, in the game's folder", .required = true },
				{ .name = "normals", .tip = "Its normal map, if it has one" }
			}
		},
		{
			.name = "cels_point",
			.title = "Place cel point",
			.description = "Puts a named point on one frame of a cel sheet, such as a hand to hold something at, or moves it. It is one step.",
			.keywords = "sprite socket attach attachment point hand muzzle",
			.needs = edits,
			.run = cels_point,
			.arguments = {
				id,
				frame,
				{ .name = "name", .tip = "The point's name", .required = true },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "From 0 at the cell's left to 1 at its right", .required = true, .least = -8.0, .most = 8.0 },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "From 0 at the cell's bottom to 1 at its top", .required = true, .least = -8.0, .most = 8.0 },
				{ .name = "turn", .kind = argument_kind::NUMBER, .tip = "The way it points, in degrees", .fallback = "0", .least = -360.0, .most = 360.0 }
			}
		},
		{
			.name = "cels_pivot",
			.title = "Place cel pivot",
			.description = "Sets the point of one frame of a cel sheet that stands on the entity's place. It is one step.",
			.keywords = "sprite pivot origin anchor frame",
			.needs = edits,
			.run = cels_pivot,
			.arguments = {
				id,
				frame,
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "From 0 at the cell's left to 1 at its right", .required = true, .least = -8.0, .most = 8.0 },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "From 0 at the cell's bottom to 1 at its top", .required = true, .least = -8.0, .most = 8.0 }
			}
		},
		{
			.name = "cels_trace",
			.title = "Trace cel shapes",
			.description = "Gives frames of a cel sheet a shape along the edge of what is at least half opaque in them. An outline_2d on the entity then takes the shape of the frame shown, so what it collides with follows the picture. Frames with nothing in them are passed over. It is one step.",
			.keywords = "sprite collision shape outline polygon physics frame trace",
			.needs = edits,
			.run = cels_trace,
			.arguments = {
				id,
				{ .name = "frames", .tip = "The cells to trace, such as 0-7; every cell when left out" },
				{ .name = "tolerance", .kind = argument_kind::NUMBER, .tip = "How many pixels a shape may stray", .fallback = "1.5", .least = 0.0, .most = 64.0 }
			}
		},
		{
			.name = "cels_remove",
			.title = "Remove cel part",
			.description = "Takes a clip, a look, a cell, or a named point on every frame out of a cel sheet. Clips lose the steps that showed the cell. It is one step.",
			.keywords = "sprite animation clip look point cell delete",
			.needs = edits,
			.run = cels_remove,
			.arguments = {
				id,
				{ .name = "part", .kind = argument_kind::CHOICE, .tip = "What to take out", .required = true, .choices = "clip look point cell" },
				{ .name = "name", .tip = "Its name; a cell without one is told by its number", .required = true }
			}
		},
		{
			.name = "cels_use",
			.title = "Use cel clip",
			.description = "Chooses the clip and the look an entity's cel sheet starts with, or one cell to show in place of a clip, and shows them. It is one step.",
			.keywords = "sprite animation clip look cell start choose play show swap",
			.needs = edits,
			.run = cels_use,
			.arguments = {
				id,
				{ .name = "clip", .tip = "The clip; an empty one is the file's first" },
				{ .name = "look", .tip = "The look; an empty one is what a parent wears, or else the file's first" },
				{ .name = "cell", .tip = "The cell to show in place of a clip, by its name or number; an empty one plays the clip again" }
			}
		},
		{
			.name = "cels_list",
			.title = "List cel sheet",
			.description = "Tells the clips, looks, points and cells of an entity's cel sheet, one to a line split by tabs. A cell comes with its number, its name, and its left, top, width and height in pixels.",
			.keywords = "sprite animation clip look point cell list read",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = cels_list,
			.arguments = { id }
		}
	};

	actions_rows ( registry, rows );

}

world::entity workshop::cels_sprite ( action_context& at, const action_values& given, uint64_t& id, action_result& out ) {

	id = actions_id ( given.get ( "id" ) );

	world::entity one = journal_entity ( *at.doc, id );

	if ( one.valid ( ) && world::world_has ( *at.doc->in, one, at.doc->in->types.sprite_2d ) )
		return one;

	out.message = stock::text ( one.valid ( ) ? "the entity has no sprite_2d" : "there is no entity with that id in the document" );

	return world::entity ( );

}

bool workshop::cels_open ( action_context& at, const action_values& given, cels_edit& out, action_result& said ) {

	lathe::cels_2d held;
	stock::list < uint8_t > bytes;
	stock::text why;

	out.id = actions_id ( given.get ( "id" ) );
	out.one = journal_entity ( *at.doc, out.id );

	if ( !out.one.valid ( ) || !world::cells_read ( *at.doc->in, out.one, at.doc->in->types.cels_2d, held ) ) {

		said.message = stock::text ( "the entity has no cels_2d; cels_create makes one" );

		return false;

	}

	const char* path = world::cells_text ( *at.doc->in, held.sheet );

	out.file = stock::path_normalize ( stock::path_join ( browsing_root ( *at.game ), stock::text ( path ) ) );

	if ( !path [ 0 ] || os::file_load ( out.file, bytes ) != os::file_error::NONE ) {

		said.message = stock::writer ( ).add ( "there is no cel sheet at " ).add ( path [ 0 ] ? path : "an empty path" ).take ( );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	if ( play::cel_parse ( out.before.get ( ), out.before.size ( ), out.made, why ) )
		return true;

	said.message = stock::writer ( ).add ( path ).add ( " cannot be read: " ).add ( why ).take ( );

	return false;

}

bool workshop::cels_store ( action_context& at, cels_edit& edit, const char* title, action_result& out ) {

	play::cel_sheet checked;
	stock::text after = cels_text ( edit.made );

	if ( !play::cel_parse ( after.get ( ), after.size ( ), checked, out.message ) )
		return false;

	if ( !( after == edit.before ) && !journal_file ( *at.doc, edit.file.get ( ), edit.before, after, cels_write, title ) ) {

		out.message = at.doc->problem;

		return false;

	}

	return true;

}

void workshop::cels_show ( action_context& at, const cels_edit& edit, const char* title ) {

	const int32_t types [ 3 ] = { at.doc->in->types.sprite_2d, at.doc->in->types.stretch_2d, at.doc->in->types.outline_2d };
	stock::text before [ 3 ];

	for ( int32_t i = 0; i < 3; i++ )
		if ( world::world_has ( *at.doc->in, edit.one, types [ i ] ) )
			before [ i ] = journal_capture ( *at.doc->in, edit.one, types [ i ] );

	play::cel_show ( *at.doc->in, edit.one );

	for ( int32_t i = 0; i < 3; i++ )
		if ( !before [ i ].empty ( ) && !( before [ i ] == journal_capture ( *at.doc->in, edit.one, types [ i ] ) ) )
			journal_record ( *at.doc, edit.id, types [ i ], before [ i ], title );

}

void workshop::cels_settle ( document& doc, cels_seen& seen ) {

	if ( seen.in == doc.in && seen.at == doc.at && seen.steps == doc.steps.count ( ) && seen.forgotten == play::cel_now.forgotten )
		return;

	seen = { doc.in, doc.at, doc.steps.count ( ), play::cel_now.forgotten };
	play::cel_show_all ( *doc.in );

}

bool workshop::cels_write ( const stock::text& path, const stock::text& text, stock::text& why ) {

	if ( os::file_replace ( path, text.get ( ), text.size ( ) ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

		return false;

	}

	play::cel_forget ( path );

	return true;

}

stock::text workshop::cels_text ( const play::cel_sheet& from ) {

	stock::lines_writer out;

	play::cel_write ( from, out );

	return out.out.take ( );

}

bool workshop::cels_number ( const action_values& given, const char* name, float& into ) {

	const char* value = given.get ( name );
	double read = 0.0;

	if ( !value || !value [ 0 ] )
		return false;

	if ( !stock::scan_real ( value, stock::length ( value ), read ).fine )
		return false;

	into = static_cast < float > ( read );

	return true;

}

void workshop::cels_from_aseprite ( const image::aseprite_file& file, const image::aseprite_sheet& sheet, play::cel_sheet& out ) {

	out.columns = sheet.columns;
	out.rows = sheet.rows;

	for ( const image::aseprite_clip& clip : sheet.clips ) {

		stock::list < image::aseprite_step > steps;
		play::cel_clip made;
		int32_t shortest = 0;

		image::aseprite_steps ( file, clip.from, clip.to, clip.direction, clip.repeat, steps );
		steps.cut ( CEL_STEPS_MOST );

		if ( steps.empty ( ) || out.clips.count ( ) >= CEL_CLIPS_MOST )
			continue;

		made.name = stock::text ( clip.name.get ( ), stock::min ( clip.name.size ( ), CEL_NAME_MOST ) );
		made.key = lathe::event_key ( made.name.get ( ) );

		if ( made.name.empty ( ) || play::cel_clip_of ( out, made.key, "" ) )
			continue;

		for ( const image::aseprite_step& step : steps )
			shortest = shortest == 0 ? step.duration : stock::min ( shortest, step.duration );

		shortest = stock::max ( shortest, 1 );
		made.rate = 1000.0f / static_cast < float > ( shortest );
		made.way = clip.repeat == 0 ? play::cel_way::LOOP : play::cel_way::ONCE;

		for ( const image::aseprite_step& step : steps ) {

			play::cel_step cel;

			cel.frame = step.frame;
			cel.hold = static_cast < float > ( stock::max ( step.duration, 1 ) ) / static_cast < float > ( shortest );
			made.steps.push ( cel );

		}

		out.clips.push ( made );

	}

	cels_slices ( file, out );

}

void workshop::cels_slices ( const image::aseprite_file& file, play::cel_sheet& out ) {

	for ( const image::aseprite_slice& slice : file.slices ) {

		if ( ( slice.flags & ASEPRITE_SLICE_PIVOT ) == 0 || slice.name.empty ( ) || slice.name.size ( ) > CEL_NAME_MOST )
			continue;

		for ( int32_t f = 0; f < file.frames.count ( ); f++ ) {

			const image::aseprite_slice_key* held = nullptr;

			for ( const image::aseprite_slice_key& key : slice.keys )
				if ( key.frame <= f )
					held = &key;

			if ( !held )
				continue;

			play::cel_frame& frame = play::cel_frame_at ( out, f );
			stock::vector2 at = { static_cast < float > ( held->x + held->pivot [ 0 ] ) / static_cast < float > ( file.width ), 1.0f - static_cast < float > ( held->y + held->pivot [ 1 ] ) / static_cast < float > ( file.height ) };
			bool known = frame.points.count ( ) >= CEL_POINTS_MOST || at.x < -8.0f || at.x > 8.0f || at.y < -8.0f || at.y > 8.0f;

			for ( const play::cel_point& other : frame.points )
				known = known || other.name == slice.name;

			if ( slice.name == "pivot" ) {

				frame.pivoted = true;
				frame.pivot = at;

			} else if ( !known ) {

				play::cel_point made;

				made.name = slice.name;
				made.at = at;
				frame.points.push ( made );

			}

		}

	}

}

bool workshop::cels_frames ( const char* letters, int32_t most, const stock::list < play::cel_step >& before, stock::list < play::cel_step >& out ) {

	int32_t size = stock::length ( letters );
	int32_t at = 0;

	out.clear ( );

	while ( at < size ) {

		int64_t first = 0;
		int64_t last = 0;

		if ( letters [ at ] == ' ' || letters [ at ] == ',' ) {

			at++;

			continue;

		}

		stock::scanned got = stock::scan_number ( letters + at, size - at, first );

		at += got.used;
		last = first;

		if ( got.fine && at < size && letters [ at ] == '-' ) {

			at++;
			got = stock::scan_number ( letters + at, size - at, last );
			at += got.used;

		}

		if ( !got.fine || first < 0 || last < 0 || first >= most || last >= most )
			return false;

		for ( int64_t frame = first; ; frame += first <= last ? 1 : -1 ) {

			play::cel_step made;

			if ( out.count ( ) >= CEL_STEPS_MOST )
				return false;

			made.frame = static_cast < int32_t > ( frame );
			out.push ( made );

			if ( frame == last )
				break;

		}

	}

	cels_carry ( before, out );

	return !out.empty ( );

}

void workshop::cels_carry ( const stock::list < play::cel_step >& before, stock::list < play::cel_step >& into ) {

	int32_t most = stock::min ( before.count ( ), into.count ( ) );
	int32_t start = 0;
	int32_t end = 0;

	for ( ; start < most && before [ start ].frame == into [ start ].frame; start++ )
		into [ start ] = before [ start ];

	for ( ; end < most - start && before [ before.count ( ) - 1 - end ].frame == into [ into.count ( ) - 1 - end ].frame; end++ )
		into [ into.count ( ) - 1 - end ] = before [ before.count ( ) - 1 - end ];

}

stock::text workshop::cels_frames_text ( const play::cel_clip& clip ) {

	stock::writer out;

	for ( int32_t i = 0; i < clip.steps.count ( ); i++ ) {

		int32_t last = i;

		while ( last + 1 < clip.steps.count ( ) && clip.steps [ last + 1 ].frame == clip.steps [ last ].frame + 1 )
			last++;

		out.add ( i > 0 ? " " : "" ).number ( clip.steps [ i ].frame );

		if ( last > i )
			out.letter ( '-' ).number ( clip.steps [ last ].frame );

		i = last;

	}

	return out.take ( );

}

play::cel_clip* workshop::cels_clip_find ( cels_edit& edit, const char* name, action_result& out ) {

	for ( play::cel_clip& clip : edit.made.clips )
		if ( clip.name == name )
			return &clip;

	out.message = stock::writer ( ).add ( "the cel sheet has no clip named " ).add ( name ).take ( );

	return nullptr;

}

bool workshop::cels_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = cels_sprite ( at, given, id, out );
	const world::world& in = *at.doc->in;
	const char* asked = given.get ( "path" );
	lathe::sprite_2d sprite;
	play::cel_sheet made;
	image::aseprite_file file;
	image::aseprite_sheet sheet;
	stock::text why;
	stock::text relative;
	stock::text full;

	if ( !one.valid ( ) || !world::cells_read ( in, one, in.types.sprite_2d, sprite ) )
		return false;

	stock::text picture = stock::text ( world::cells_text ( in, sprite.picture ) );

	if ( picture.empty ( ) ) {

		out.message = stock::text ( "the sprite shows no picture yet" );

		return false;

	}

	stock::text layered = picture;
	stock::text ending = stock::path_extension ( picture );
	stock::text path = asked && asked [ 0 ] ? stock::text ( asked ) : stock::path_join ( stock::path_parent ( picture ), stock::writer ( ).add ( stock::path_stem ( picture ) ).add ( ".cels" ).take ( ) );

	if ( ( stock::equal_folded ( ending.get ( ), "ase" ) || stock::equal_folded ( ending.get ( ), "aseprite" ) || stock::equal_folded ( ending.get ( ), "gif" ) || stock::equal_folded ( ending.get ( ), "webp" ) || stock::equal_folded ( ending.get ( ), "ktx2" ) || stock::equal_folded ( ending.get ( ), "basis" ) ) && sheets_load ( browsing_root ( *at.game ), layered, file, sheet, why ) )
		cels_from_aseprite ( file, sheet, made );

	if ( made.clips.empty ( ) ) {

		play::cel_clip whole;

		made.columns = static_cast < int32_t > ( stock::clamp < uint32_t > ( sprite.columns, 1u, CEL_SIDE_MOST ) );
		made.rows = static_cast < int32_t > ( stock::clamp < uint32_t > ( sprite.rows, 1u, CEL_SIDE_MOST ) );
		whole.name = stock::text ( "all" );

		for ( int32_t i = 0; i < stock::min ( made.columns * made.rows, CEL_STEPS_MOST ); i++ ) {

			play::cel_step step;

			step.frame = i;
			whole.steps.push ( step );

		}

		made.clips.push ( whole );

	}

	if ( !making_file ( at, path.get ( ), ".cels", cels_text ( made ).get ( ), relative, full, out ) )
		return false;

	play::cel_forget ( full );

	entity_filler filled ( *at.doc, id );

	filled.text ( "cels_2d.sheet", relative ).number ( "sprite_2d.frame", made.clips [ 0 ].steps [ 0 ].frame ).number ( "sprite_2d.columns", made.columns ).number ( "sprite_2d.rows", made.rows );

	if ( !filled.fine || ( world::world_has ( in, one, in.types.flipbook ) && !journal_remove ( *at.doc, id, "flipbook" ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = relative;
	out.message = stock::writer ( ).add ( "wrote " ).add ( relative ).add ( " with " ).number ( made.clips.count ( ) ).add ( made.clips.count ( ) == 1 ? " clip" : " clips" ).take ( );

	return true;

}

bool workshop::cels_clip ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	const char* name = given.get ( "name" );
	const char* frames = given.get ( "frames" );
	const char* way = given.get ( "way" );
	const char* rename = given.get ( "rename" );

	if ( !cels_open ( at, given, edit, out ) )
		return false;

	play::cel_clip* clip = cels_clip_find ( edit, name, out );
	bool fresh = !clip;

	if ( fresh ) {

		play::cel_clip made;

		if ( !frames || !frames [ 0 ] ) {

			out.message = stock::writer ( ).add ( "a new clip needs frames, such as 0-7; the cel sheet has no clip named " ).add ( name ).take ( );

			return false;

		}

		made.name = stock::text ( name );
		edit.made.clips.push ( made );
		clip = &edit.made.clips.back ( );

	}

	if ( frames && frames [ 0 ] ) {

		stock::list < play::cel_step > steps;

		if ( !cels_frames ( frames, play::cel_frame_count ( edit.made ), clip->steps, steps ) ) {

			out.message = stock::writer ( ).add ( "frames are cells of the sheet, 0 to " ).number ( play::cel_frame_count ( edit.made ) - 1 ).add ( ", such as 0-7 or 4 5 6 5, 1024 at most" ).take ( );

			return false;

		}

		clip->steps = steps;

	}

	cels_number ( given, "rate", clip->rate );

	for ( int32_t i = 0; way && i < 3; i++ )
		if ( stock::equal ( way, play::cel_way_word ( static_cast < play::cel_way > ( i ) ) ) )
			clip->way = static_cast < play::cel_way > ( i );

	if ( rename && rename [ 0 ] )
		clip->name = stock::text ( rename );

	stock::text shown = clip->name;

	if ( !cels_store ( at, edit, fresh ? "Add cel clip" : "Change cel clip", out ) )
		return false;

	out.message = stock::writer ( ).add ( fresh ? "made clip " : "changed clip " ).add ( shown ).take ( );

	return true;

}

bool workshop::cels_step ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	const char* event = given.get ( "event" );
	float index = 0.0f;

	if ( !cels_open ( at, given, edit, out ) )
		return false;

	play::cel_clip* clip = cels_clip_find ( edit, given.get ( "clip" ), out );

	if ( !clip )
		return false;

	cels_number ( given, "step", index );

	if ( static_cast < int32_t > ( index ) >= clip->steps.count ( ) ) {

		out.message = stock::writer ( ).add ( "the clip has " ).number ( clip->steps.count ( ) ).add ( clip->steps.count ( ) == 1 ? " step" : " steps, counted from 0" ).take ( );

		return false;

	}

	play::cel_step& step = clip->steps [ static_cast < int32_t > ( index ) ];

	cels_number ( given, "hold", step.hold );

	if ( given.has ( "event" ) )
		step.event = stock::text ( event );

	return cels_store ( at, edit, "Change cel step", out );

}

bool workshop::cels_look ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	const char* normals = given.get ( "normals" );
	play::cel_look made;
	bool known = false;

	if ( !cels_open ( at, given, edit, out ) )
		return false;

	made.name = stock::text ( given.get ( "name" ) );
	made.picture = stock::text ( given.get ( "picture" ) );
	made.normals = stock::text ( normals ? normals : "" );

	for ( play::cel_look& look : edit.made.looks ) {

		if ( !( look.name == made.name ) )
			continue;

		look = made;
		known = true;

	}

	if ( !known )
		edit.made.looks.push ( made );

	if ( !cels_store ( at, edit, known ? "Change cel look" : "Add cel look", out ) )
		return false;

	cels_show ( at, edit, "Change cel look" );

	return true;

}

bool workshop::cels_point ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	play::cel_point made;
	float frame = 0.0f;
	bool known = false;

	if ( !cels_open ( at, given, edit, out ) )
		return false;

	cels_number ( given, "frame", frame );

	if ( static_cast < int32_t > ( frame ) >= play::cel_frame_count ( edit.made ) ) {

		out.message = stock::writer ( ).add ( "the sheet's last cell is " ).number ( play::cel_frame_count ( edit.made ) - 1 ).take ( );

		return false;

	}

	play::cel_frame& on = play::cel_frame_at ( edit.made, static_cast < int32_t > ( frame ) );

	made.name = stock::text ( given.get ( "name" ) );
	cels_number ( given, "x", made.at.x );
	cels_number ( given, "y", made.at.y );
	cels_number ( given, "turn", made.turn );

	for ( play::cel_point& point : on.points ) {

		if ( !( point.name == made.name ) )
			continue;

		point = made;
		known = true;

	}

	if ( !known )
		on.points.push ( made );

	if ( !cels_store ( at, edit, "Place cel point", out ) )
		return false;

	out.message = stock::writer ( ).add ( "placed " ).add ( made.name ).add ( " on cell " ).number ( static_cast < int32_t > ( frame ) ).take ( );

	return true;

}

bool workshop::cels_pivot ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	float frame = 0.0f;

	if ( !cels_open ( at, given, edit, out ) )
		return false;

	cels_number ( given, "frame", frame );

	if ( static_cast < int32_t > ( frame ) >= play::cel_frame_count ( edit.made ) ) {

		out.message = stock::writer ( ).add ( "the sheet's last cell is " ).number ( play::cel_frame_count ( edit.made ) - 1 ).take ( );

		return false;

	}

	play::cel_frame& on = play::cel_frame_at ( edit.made, static_cast < int32_t > ( frame ) );

	on.pivoted = true;
	cels_number ( given, "x", on.pivot.x );
	cels_number ( given, "y", on.pivot.y );

	if ( !cels_store ( at, edit, "Place cel pivot", out ) )
		return false;

	out.message = stock::writer ( ).add ( "placed the pivot on cell " ).number ( static_cast < int32_t > ( frame ) ).take ( );

	return true;

}

bool workshop::cels_trace ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	lathe::sprite_2d shown;
	image::picture plain;
	stock::list < play::cel_step > wanted;
	const char* frames = given.get ( "frames" );
	float tolerance = 1.5f;
	int32_t traced = 0;

	if ( !cels_open ( at, given, edit, out ) )
		return false;

	int32_t count = play::cel_frame_count ( edit.made );

	cels_number ( given, "tolerance", tolerance );

	if ( frames && frames [ 0 ] && !cels_frames ( frames, count, wanted, wanted ) ) {

		out.message = stock::writer ( ).add ( "frames are cells of the sheet, 0 to " ).number ( count - 1 ).add ( ", such as 0-7" ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < count && ( !frames || !frames [ 0 ] ); i++ ) {

		play::cel_step made;

		made.frame = i;
		wanted.push ( made );

	}

	if ( !world::cells_read ( *at.doc->in, edit.one, at.doc->in->types.sprite_2d, shown ) || !contouring_load ( browsing_root ( *at.game ), world::cells_text ( *at.doc->in, shown.picture ), plain ) ) {

		out.message = stock::text ( "the sprite's picture cannot be read" );

		return false;

	}

	for ( const play::cel_step& one : wanted )
		traced += cels_trace_frame ( edit.made, one.frame, plain, tolerance ) ? 1 : 0;

	if ( traced == 0 ) {

		out.message = stock::text ( "nothing in those frames is at least half opaque" );

		return false;

	}

	if ( !cels_store ( at, edit, "Trace cel shapes", out ) )
		return false;

	out.message = stock::writer ( ).add ( "traced " ).number ( traced ).add ( traced == 1 ? " frame" : " frames" ).take ( );

	return true;

}

bool workshop::cels_trace_frame ( play::cel_sheet& into, int32_t frame, const image::picture& from, float tolerance ) {

	image::silhouette_window window;
	stock::list < stock::vector2 > edge;
	stock::list < stock::vector2 > fitted;

	if ( into.cells.empty ( ) ) {

		window.width = from.width / into.columns;
		window.height = from.height / into.rows;
		window.x = frame % into.columns * window.width;
		window.y = frame / into.columns * window.height;

	} else {

		const play::cel_cell& cell = into.cells [ frame ];

		window = { cell.x, cell.y, cell.width, cell.height };

	}

	if ( window.width < 1 || window.height < 1 || window.x + window.width > from.width || window.y + window.height > from.height )
		return false;

	if ( !image::silhouette_trace ( from, window, edge ) || !contouring_fit ( edge, tolerance, static_cast < float > ( stock::max ( window.width, window.height ) ), fitted ) )
		return false;

	play::cel_frame& on = play::cel_frame_at ( into, frame );

	on.shape.clear ( );

	for ( stock::vector2 point : fitted )
		on.shape.push ( { point.x / static_cast < float > ( window.width ), 1.0f - point.y / static_cast < float > ( window.height ) } );

	return true;

}

bool workshop::cels_remove ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	const char* part = given.get ( "part" );
	const char* name = given.get ( "name" );
	int32_t gone = 0;

	if ( !cels_open ( at, given, edit, out ) )
		return false;

	if ( stock::equal ( part, "cell" ) ) {

		if ( !dicing_remove ( at, edit, name, out ) || !cels_store ( at, edit, "Remove cel cell", out ) )
			return false;

		cels_show ( at, edit, "Remove cel cell" );

		return true;

	}

	for ( int32_t i = edit.made.clips.count ( ) - 1; stock::equal ( part, "clip" ) && i >= 0; i-- ) {

		if ( !( edit.made.clips [ i ].name == name ) )
			continue;

		edit.made.clips.remove ( i );
		gone++;

	}

	for ( int32_t i = edit.made.looks.count ( ) - 1; stock::equal ( part, "look" ) && i >= 0; i-- ) {

		if ( !( edit.made.looks [ i ].name == name ) )
			continue;

		edit.made.looks.remove ( i );
		gone++;

	}

	for ( play::cel_frame& frame : edit.made.frames ) {

		for ( int32_t i = frame.points.count ( ) - 1; stock::equal ( part, "point" ) && i >= 0; i-- ) {

			if ( !( frame.points [ i ].name == name ) )
				continue;

			frame.points.remove ( i );
			gone++;

		}

	}

	if ( gone == 0 ) {

		out.message = stock::writer ( ).add ( "the cel sheet has no " ).add ( part ).add ( " named " ).add ( name ).take ( );

		return false;

	}

	return cels_store ( at, edit, "Remove cel part", out );

}

bool workshop::cels_use ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	const char* clip = given.get ( "clip" );
	const char* look = given.get ( "look" );
	const char* cell = given.get ( "cell" );

	if ( !cels_open ( at, given, edit, out ) || ( clip && clip [ 0 ] && !cels_clip_find ( edit, clip, out ) ) )
		return false;

	if ( look && look [ 0 ] && !play::cel_look_of ( edit.made, 0, look ) ) {

		out.message = stock::writer ( ).add ( "the cel sheet has no look named " ).add ( look ).take ( );

		return false;

	}

	entity_filler filled ( *at.doc, edit.id );
	int32_t place = cell && cell [ 0 ] ? dicing_find ( edit.made, cell, out ) : CEL_NONE;

	if ( cell && cell [ 0 ] ) {

		if ( place < 0 )
			return false;

		if ( edit.made.frames.count ( ) <= place || edit.made.frames [ place ].name.empty ( ) ) {

			play::cel_frame_at ( edit.made, place ).name = dicing_name ( edit.made, place );

			if ( !cels_store ( at, edit, "Use cel cell", out ) )
				return false;

		}

		filled.text ( "cels_2d.shows", edit.made.frames [ place ].name ).number ( "cels_2d.cell", 0 );

	} else if ( given.has ( "cell" ) || given.has ( "clip" ) ) {

		filled.text ( "cels_2d.shows", stock::text ( ) ).number ( "cels_2d.cell", 0 );

	}

	if ( given.has ( "clip" ) )
		filled.text ( "cels_2d.first", stock::text ( clip ) ).number ( "cels_2d.clip", 0 ).set ( "cels_2d.time", "0" );

	if ( given.has ( "look" ) )
		filled.text ( "cels_2d.wears", stock::text ( look ) ).number ( "cels_2d.look", 0 );

	if ( filled.fine )
		cels_show ( at, edit, "Use cel clip" );
	else
		out.message = at.doc->problem;

	return filled.fine;

}

bool workshop::cels_list ( action_context& at, const action_values& given, action_result& out ) {

	cels_edit edit;
	stock::writer lines;

	if ( !cels_open ( at, given, edit, out ) )
		return false;

	for ( const play::cel_clip& clip : edit.made.clips )
		lines.add ( "clip\t" ).add ( clip.name ).letter ( '\t' ).add ( cels_frames_text ( clip ) ).letter ( '\t' ).real ( clip.rate ).letter ( '\t' ).add ( play::cel_way_word ( clip.way ) ).letter ( '\n' );

	for ( const play::cel_look& look : edit.made.looks )
		lines.add ( "look\t" ).add ( look.name ).letter ( '\t' ).add ( look.picture ).letter ( '\t' ).add ( look.normals ).letter ( '\n' );

	for ( int32_t i = 0; i < edit.made.frames.count ( ); i++ )
		for ( const play::cel_point& point : edit.made.frames [ i ].points )
			lines.add ( "point\t" ).add ( point.name ).letter ( '\t' ).number ( i ).letter ( '\t' ).real ( point.at.x ).letter ( '\t' ).real ( point.at.y ).letter ( '\t' ).real ( point.turn ).letter ( '\n' );

	for ( int32_t i = 0; i < play::cel_frame_count ( edit.made ); i++ ) {

		play::cel_cell cell = play::cel_cell_at ( edit.made, i );

		lines.add ( "cell\t" ).number ( i ).letter ( '\t' ).add ( i < edit.made.frames.count ( ) ? edit.made.frames [ i ].name.get ( ) : "" );

		if ( edit.made.width > 0 )
			lines.letter ( '\t' ).number ( cell.x ).letter ( '\t' ).number ( cell.y ).letter ( '\t' ).number ( cell.width ).letter ( '\t' ).number ( cell.height );

		lines.letter ( '\n' );

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( edit.made.clips.count ( ) ).add ( edit.made.clips.count ( ) == 1 ? " clip and " : " clips and " ).number ( edit.made.looks.count ( ) ).add ( edit.made.looks.count ( ) == 1 ? " look" : " looks" ).take ( );

	return true;

}