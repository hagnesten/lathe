#include "workshop/directing/directing.h"
#include "workshop/docking/docking.h"
#include "workshop/naming/naming.h"
#include "workshop/resting/resting.h"
#include "workshop/rigging/rigging.h"
#include "animation/posing/posing.h"
#include "animation/reaching/reaching.h"
#include "play/camerawork/shots/shots.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"

void workshop::directing_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row scene = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The cutscene, as @id; the selected one, or the one the Cutscene view shows, when left out" };
	const action_row rows [ ] = {
		{
			.name = "cutscene_make",
			.title = "Create cutscene",
			.description = "Makes an entity that plays cameras, sounds, subtitles, motions and more on one timeline, and shows it in the Cutscene view. It is selected and is one step.",
			.menu = "Entity/World/New cutscene",
			.keywords = "sequencer timeline cinematic movie film shot director",
			.needs = editing,
			.run = directing_make,
			.arguments = {
				{ .name = "name", .tip = "Its name", .fallback = "Cutscene" },
				{ .name = "length", .kind = argument_kind::NUMBER, .tip = "How long it lasts, in seconds", .fallback = "10" }
			}
		},
		{
			.name = "cutscene_edit",
			.title = "Edit cutscene",
			.description = "Shows a cutscene in the Cutscene view, its playhead at the start.",
			.keywords = "sequencer timeline cinematic open",
			.needs = editing | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = directing_edit,
			.arguments = { scene }
		},
		{
			.name = "cutscene_time",
			.title = "Go to a time in the cutscene",
			.description = "Moves the playhead of the Cutscene view. The scene shows the clips at that time, and nothing of it is saved.",
			.keywords = "sequencer timeline scrub seek playhead",
			.needs = editing | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = directing_time,
			.arguments = { { .name = "time", .kind = argument_kind::NUMBER, .tip = "Seconds from the start", .required = true } }
		},
		{
			.name = "cutscene_play",
			.title = "Play cutscene in the editor",
			.description = "Plays or pauses the cutscene in the Cutscene view, without the game: cameras, clips and motions move and subtitles show. Sounds and sent words need the game.",
			.keywords = "sequencer timeline preview pause",
			.needs = editing | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = directing_play,
			.arguments = { { .name = "playing", .kind = argument_kind::TRUTH, .tip = "Whether it plays; the other way round when left out" } }
		},
		{
			.name = "cutscene_part_add",
			.title = "Add part to cutscene",
			.description = "Adds a part to a cutscene as an entity under it. Without a target it acts on the selected entity. It is selected and is one step.",
			.keywords = "sequencer timeline track shot camera cut sound subtitle event",
			.needs = editing,
			.run = directing_add,
			.arguments = {
				scene,
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What it does", .fallback = "camera", .choices = "camera sound words motion clip show hide send scene" },
				{ .name = "target", .kind = argument_kind::ENTITY, .tip = "The entity it acts on, as @id; none for nothing" },
				{ .name = "with", .kind = argument_kind::ENTITY, .tip = "The clip to play, as @id, for the clip kind" },
				{ .name = "file", .tip = "The sound to play, for the sound kind" },
				{ .name = "words", .tip = "The subtitle, the motion's name or the word to send" },
				{ .name = "speaker", .tip = "Who says the subtitle" },
				{ .name = "start", .kind = argument_kind::NUMBER, .tip = "When it begins, in seconds; at the playhead when left out" },
				{ .name = "length", .kind = argument_kind::NUMBER, .tip = "How long it lasts, in seconds", .fallback = "2" },
				{ .name = "lane", .kind = argument_kind::NUMBER, .tip = "The line it stands on; the first with room when left out" },
				{ .name = "ease", .kind = argument_kind::NUMBER, .tip = "Seconds a camera or motion takes to fade in", .fallback = "0" }
			}
		},
		{
			.name = "cutscene_part_place",
			.title = "Move part of cutscene",
			.description = "Changes when a part begins, how long it lasts and the line it stands on. What is left out stays. It is one step.",
			.keywords = "sequencer timeline trim resize shift",
			.needs = editing,
			.run = directing_place,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The part, as @id", .required = true },
				{ .name = "start", .kind = argument_kind::NUMBER, .tip = "When it begins, in seconds" },
				{ .name = "length", .kind = argument_kind::NUMBER, .tip = "How long it lasts, in seconds" },
				{ .name = "lane", .kind = argument_kind::NUMBER, .tip = "The line it stands on" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::directing_read ( const action_context& at, uint64_t id, world::entity& one, lathe::cutscene& out ) {

	if ( !id || !at.doc || !at.doc->in )
		return false;

	one = journal_entity ( *at.doc, id );

	return one.valid ( ) && world::cells_read ( *at.doc->in, one, at.doc->in->types.cutscene, out );

}

void workshop::directing_open ( action_context& at, uint64_t id ) {

	if ( !at.directing )
		return;

	at.directing->scene = id;
	at.directing->near = sheet_zoom ( );
	at.directing->playing = false;
	at.directing->scroll = 0.0f;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::CUTSCENE ) );

	directing_to ( at, 0.0f );

}

void workshop::directing_to ( action_context& at, float time ) {

	at.directing->time = time;
	at.directing->posing = true;

	if ( at.animation )
		at.animation->playing = false;

	keyframes_pose ( at );

}

void workshop::directing_pose ( action_context& at ) {

	if ( !at.directing || !at.animation || !at.doc || !at.doc->in || at.playing )
		return;

	world::world& in = *at.doc->in;
	world::entity scene;
	lathe::cutscene what;
	stock::list < directed_part > parts;
	stock::list < directed_clip > clips;

	resting_settle ( at );
	at.animation->kept.clear ( );
	at.animation->settled = false;

	if ( !directing_read ( at, at.directing->scene, scene, what ) ) {

		at.directing->posing = false;
		at.directing->playing = false;

		return;

	}

	directing_gather ( in, scene, at.directing->time, true, 0, parts );

	for ( const directed_part& one : parts ) {

		directed_clip made;
		animation::animator_state state;
		stock::text why;
		world::entity clip = world::cells_link ( in, one.part.with );

		made.animator = world::cells_link ( in, one.part.target );

		if ( one.part.kind != lathe::CUT_CLIP || !made.animator.valid ( ) || !world::world_has ( in, made.animator, in.types.animator_2d ) )
			continue;

		if ( !clip.valid ( ) && animation::posing_read ( in, made.animator, state ) )
			clip = state.clip;

		if ( !clip.valid ( ) || !animation::clips_read ( in, clip, made.data, why ) )
			continue;

		made.time = animation::clips_wrap ( one.part.from + one.passed * one.part.speed, made.data.length, made.data.loop );
		resting_keep ( at, made.animator, made.data );
		clips.push ( made );

	}

	if ( clips.empty ( ) )
		return;

	for ( const directed_clip& one : clips )
		animation::posing_apply ( in, one.animator, one.data, one.time, nullptr, 0.0f, 0.0f );

	animation::reaching_solve_all ( in );
	resting_posed ( at );
	at.animation->posed = true;

}

void workshop::directing_gather ( const world::world& in, world::entity scene, float time, bool within, int32_t deep, stock::list < directed_part >& out ) {

	const world::entity* below = nullptr;
	int32_t count = world::hierarchy_children ( in, scene, below );
	stock::list < directed_part > mine;

	if ( deep >= DIRECTING_DEEP )
		return;

	for ( int32_t i = 0; i < count; i++ ) {

		directed_part made;

		if ( !world::cells_read ( in, below [ i ], in.types.cut_part, made.part ) || made.part.start > time )
			continue;

		float length = stock::max ( made.part.length, 0.0f );

		made.one = below [ i ];
		made.passed = stock::min ( time - made.part.start, length );
		made.within = within && time - made.part.start < length;
		mine.push ( made );

	}

	stock::sort_stable ( mine, [ ] ( const directed_part& a, const directed_part& b ) { return a.part.start < b.part.start; } );

	for ( const directed_part& one : mine ) {

		world::entity target = world::cells_link ( in, one.part.target );
		lathe::cutscene inner;

		out.push ( one );

		if ( one.part.kind == lathe::CUT_SCENE && target.valid ( ) && target != scene && world::cells_read ( in, target, in.types.cutscene, inner ) )
			directing_gather ( in, target, stock::clamp ( one.part.from + one.passed * one.part.speed, 0.0f, stock::max ( inner.length, 0.0f ) ), one.within, deep + 1, out );

	}

}

int32_t workshop::directing_camera ( const world::world& in, const stock::list < directed_part >& parts ) {

	int32_t best = -1;

	for ( int32_t i = 0; i < parts.count ( ); i++ ) {

		const directed_part& one = parts [ i ];

		if ( one.part.kind != lathe::CUT_CAMERA || !one.within || !world::world_has ( in, world::cells_link ( in, one.part.target ), in.types.camera_3d ) )
			continue;

		if ( best < 0 || one.part.lane >= parts [ best ].part.lane )
			best = i;

	}

	return best;

}

bool workshop::directing_eye ( world::world& in, world::entity scene, float time, play::drawing_eye& out ) {

	stock::list < directed_part > parts;
	play::drawing_eye before;

	directing_gather ( in, scene, time, true, 0, parts );

	int32_t live = directing_camera ( in, parts );

	if ( live < 0 )
		return play::drawing_find_eye ( in, out );

	const directed_part& one = parts [ live ];
	world::entity camera = world::cells_link ( in, one.part.target );

	play::drawing_eye_read ( in, { camera, world::scene_key ( in, camera ) }, out );

	if ( one.passed >= one.part.ease || one.part.ease <= 0.0f )
		return true;

	stock::list < directed_part > last;

	directing_gather ( in, scene, stock::max ( time - one.passed - DIRECTING_BEFORE, 0.0f ), true, 0, last );

	int32_t gone = directing_camera ( in, last );
	world::entity other = gone >= 0 ? world::cells_link ( in, last [ gone ].part.target ) : world::entity ( );

	if ( other == camera )
		return true;

	if ( other.valid ( ) )
		play::drawing_eye_read ( in, { other, world::scene_key ( in, other ) }, before );
	else if ( !play::drawing_find_eye ( in, before ) )
		return true;

	const play::drawing_eye held = out;

	play::drawing_eye_mix ( held, before, 1.0f - play::shots_ease ( one.passed / one.part.ease ), out );
	out.turn = stock::normalize ( out.turn );

	return true;

}

float workshop::directing_span ( const world::world& in, world::entity scene, const lathe::cutscene& what ) {

	const world::entity* below = nullptr;
	int32_t count = world::hierarchy_children ( in, scene, below );
	float span = stock::max ( what.length, 0.1f );

	for ( int32_t i = 0; i < count; i++ ) {

		lathe::cut_part part;

		if ( world::cells_read ( in, below [ i ], in.types.cut_part, part ) )
			span = stock::max ( span, part.start + part.length );

	}

	return span;

}

float workshop::directing_snap ( float time, float rate ) {

	return rate > 0.0f ? stock::round ( time * rate ) / rate : time;

}

int32_t workshop::directing_lane ( const world::world& in, world::entity scene, float start, float length ) {

	const world::entity* below = nullptr;
	int32_t count = world::hierarchy_children ( in, scene, below );
	bool taken [ DIRECTING_LANES ] = { };

	for ( int32_t i = 0; i < count; i++ ) {

		lathe::cut_part part;

		if ( world::cells_read ( in, below [ i ], in.types.cut_part, part ) && part.lane >= 0 && part.lane < DIRECTING_LANES && part.start < start + length && part.start + part.length > start )
			taken [ part.lane ] = true;

	}

	for ( int32_t i = 0; i < DIRECTING_LANES; i++ )
		if ( !taken [ i ] )
			return i;

	return DIRECTING_LANES - 1;

}

const char* workshop::directing_word ( uint32_t kind ) {

	const char* words [ DIRECTING_KINDS ] = { "camera", "sound", "words", "motion", "clip", "show", "hide", "send", "scene" };

	return words [ kind < DIRECTING_KINDS ? kind : 0 ];

}

const char* workshop::directing_label ( uint32_t kind ) {

	const char* words [ DIRECTING_KINDS ] = { "Camera", "Sound", "Subtitle", "Motion", "Clip", "Show", "Hide", "Send", "Cutscene" };

	return words [ kind < DIRECTING_KINDS ? kind : 0 ];

}

bool workshop::directing_scene_of ( action_context& at, const action_values& given, uint64_t& id, world::entity& one, lathe::cutscene& what, action_result& out ) {

	id = actions_id ( given.get ( "id" ) );

	if ( !id && !at.selection.empty ( ) && directing_read ( at, at.selection.back ( ), one, what ) )
		id = at.selection.back ( );

	if ( !id && at.directing )
		id = at.directing->scene;

	if ( directing_read ( at, id, one, what ) )
		return true;

	out.message = stock::text ( "select a cutscene, or make one with cutscene_make" );

	return false;

}

bool workshop::directing_make ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	uint64_t id = journal_create ( doc );
	float length = stock::max ( static_cast < float > ( rigging_number ( given, "length", DIRECTING_LENGTH ) ), 0.0f );
	bool fine = id != 0 && journal_set ( doc, id, "name.value", actions_quoted ( given.get ( "name" ) ).get ( ) ) && journal_set ( doc, id, "cutscene.length", stock::writer ( ).real ( length ).get ( ) );

	if ( !fine ) {

		out.message = doc.problem;

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( id );
	directing_open ( at, id );
	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( "cutscene_part_add puts cameras, sounds and more in it" );

	return true;

}

bool workshop::directing_edit ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one;
	lathe::cutscene what;

	if ( !directing_scene_of ( at, given, id, one, what, out ) )
		return false;

	directing_open ( at, id );
	out.message = stock::writer ( ).add ( "editing " ).add ( naming_title ( *at.doc->in, one ) ).take ( );

	return true;

}

bool workshop::directing_time ( action_context& at, const action_values& given, action_result& out ) {

	world::entity one;
	lathe::cutscene what;

	if ( !at.directing || !directing_read ( at, at.directing->scene, one, what ) ) {

		out.message = stock::text ( "the Cutscene view shows no cutscene" );

		return false;

	}

	float time = directing_snap ( stock::clamp ( static_cast < float > ( rigging_number ( given, "time", 0.0 ) ), 0.0f, directing_span ( *at.doc->in, one, what ) ), what.rate );

	directing_to ( at, time );
	out.message = stock::writer ( ).add ( "at " ).fixed ( time, 2 ).add ( " s" ).take ( );

	return true;

}

bool workshop::directing_play ( action_context& at, const action_values& given, action_result& out ) {

	const char* wanted = given.get ( "playing" );
	world::entity one;
	lathe::cutscene what;

	if ( !at.directing || !directing_read ( at, at.directing->scene, one, what ) ) {

		out.message = stock::text ( "the Cutscene view shows no cutscene" );

		return false;

	}

	bool plays = wanted && wanted [ 0 ] ? stock::equal ( wanted, "true" ) : !at.directing->playing;

	directing_to ( at, plays && at.directing->time >= what.length ? 0.0f : at.directing->time );
	at.directing->playing = plays;
	at.directing->clock = 0.0;
	out.message = stock::text ( plays ? "playing the cutscene" : "paused the cutscene" );

	return true;

}

bool workshop::directing_add ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	const world::world& in = *doc.in;
	uint64_t scene = 0;
	world::entity one;
	lathe::cutscene what;
	stock::text kind ( given.get ( "kind" ) );
	stock::text wanted ( given.get ( "target" ) );
	uint64_t target = actions_id ( wanted.get ( ) );
	uint64_t with = actions_id ( given.get ( "with" ) );

	if ( !directing_scene_of ( at, given, scene, one, what, out ) )
		return false;

	if ( wanted.empty ( ) && !at.selection.empty ( ) && at.selection.back ( ) != scene ) {

		world::entity picked = journal_entity ( doc, at.selection.back ( ) );

		if ( picked.valid ( ) && !world::world_has ( in, picked, in.types.cut_part ) && !world::world_has ( in, picked, in.types.clip_2d ) )
			target = at.selection.back ( );

	}

	if ( target == scene ) {

		out.message = stock::text ( "a cutscene cannot play itself" );

		return false;

	}

	bool here = at.directing && at.directing->scene == scene;
	float start = stock::max ( static_cast < float > ( rigging_number ( given, "start", here ? at.directing->time : 0.0 ) ), 0.0f );
	float length = stock::max ( static_cast < float > ( rigging_number ( given, "length", DIRECTING_PART ) ), 0.0f );
	const char* asked = given.get ( "lane" );
	int32_t lane = asked && asked [ 0 ] ? stock::clamp ( static_cast < int32_t > ( rigging_number ( given, "lane", 0.0 ) ), 0, DIRECTING_LANES - 1 ) : directing_lane ( in, one, start, length );
	uint64_t id = journal_create ( doc );
	const char* texts [ 3 ] = { "file", "words", "speaker" };
	stock::text name ( kind );

	for ( uint32_t i = 0; i < DIRECTING_KINDS; i++ )
		if ( kind == directing_word ( i ) )
			name = stock::text ( directing_label ( i ) );

	bool fine = id != 0 && journal_move ( doc, id, scene, -1 ) && journal_set ( doc, id, "name.value", actions_quoted ( name.get ( ) ).get ( ) );

	fine = fine && journal_set ( doc, id, "cut_part.kind", kind.get ( ) );
	fine = fine && journal_set ( doc, id, "cut_part.start", stock::writer ( ).real ( start ).get ( ) );
	fine = fine && journal_set ( doc, id, "cut_part.length", stock::writer ( ).real ( length ).get ( ) );
	fine = fine && journal_set ( doc, id, "cut_part.lane", stock::writer ( ).number ( lane ).get ( ) );
	fine = fine && journal_set ( doc, id, "cut_part.ease", stock::writer ( ).real ( stock::max ( rigging_number ( given, "ease", 0.0 ), 0.0 ) ).get ( ) );

	if ( fine && target )
		fine = journal_set ( doc, id, "cut_part.target", stock::writer ( ).letter ( '@' ).natural ( target ).get ( ) );

	if ( fine && with )
		fine = journal_set ( doc, id, "cut_part.with", stock::writer ( ).letter ( '@' ).natural ( with ).get ( ) );

	for ( const char* each : texts ) {

		const char* value = given.get ( each );

		if ( fine && value && value [ 0 ] )
			fine = journal_set ( doc, id, stock::writer ( ).add ( "cut_part." ).add ( each ).get ( ), actions_quoted ( value ).get ( ) );

	}

	if ( !fine ) {

		out.message = doc.problem;

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( id );
	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	if ( at.directing && at.directing->posing )
		keyframes_pose ( at );

	out.message = stock::writer ( ).add ( "added at " ).fixed ( start, 2 ).add ( " s" ).take ( );

	return true;

}

bool workshop::directing_place ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( doc, id );
	lathe::cut_part part;

	if ( !one.valid ( ) || !world::cells_read ( *doc.in, one, doc.in->types.cut_part, part ) ) {

		out.message = stock::text ( "that is not a part of a cutscene" );

		return false;

	}

	float start = stock::max ( static_cast < float > ( rigging_number ( given, "start", part.start ) ), 0.0f );
	float length = stock::max ( static_cast < float > ( rigging_number ( given, "length", part.length ) ), 0.0f );
	int32_t lane = stock::clamp ( static_cast < int32_t > ( rigging_number ( given, "lane", part.lane ) ), 0, DIRECTING_LANES - 1 );
	bool fine = start == part.start || journal_set ( doc, id, "cut_part.start", stock::writer ( ).real ( start ).get ( ) );

	fine = fine && ( length == part.length || journal_set ( doc, id, "cut_part.length", stock::writer ( ).real ( length ).get ( ) ) );
	fine = fine && ( lane == part.lane || journal_set ( doc, id, "cut_part.lane", stock::writer ( ).number ( lane ).get ( ) ) );

	if ( !fine ) {

		out.message = doc.problem;

		return false;

	}

	if ( at.directing && at.directing->posing )
		keyframes_pose ( at );

	out.message = stock::writer ( ).fixed ( start, 2 ).add ( " s to " ).fixed ( start + length, 2 ).add ( " s" ).take ( );

	return true;

}