#include "content/guests/acting/acting.h"
#include "content/guests/directing/directing.h"
#include "content/guests/miming/miming.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

content::guest_troupe::~guest_troupe ( ) {

	for ( guest_player* one : players )
		stock::destroy ( one );

}

void content::acting_plan ( guest_company& company, const stock::text& prefix, guest_tally& tally, stock::list < guest_play >& out ) {

	guest_troupe troupe = { company, tally, prefix };

	for ( const guest_act& one : company.acts )
		acting_player ( troupe, one.model );

	for ( int32_t i = 0; i < company.census.files.count ( ); i++ )
		if ( acting_wanted ( company, i ) )
			directing_gather ( troupe, i );

	acting_name ( troupe );

	for ( int32_t i = 0; i < company.census.files.count ( ); i++ )
		if ( acting_wanted ( company, i ) )
			directing_machine ( troupe, i, out.emplace ( ) );

	for ( const guest_act& one : company.acts ) {

		stock::list < int32_t > clips;

		directing_clips ( troupe, one.machine, clips );

		for ( int32_t clip : clips )
			acting_lend ( troupe, one.model, clip );

	}

	acting_write ( troupe, out );

}

bool content::acting_wanted ( const guest_company& company, int32_t file ) {

	if ( company.census.files [ file ].kind != guest_kind::MACHINE )
		return false;

	for ( const guest_act& one : company.acts )
		if ( one.machine == file )
			return true;

	return !company.puppets.has ( file );

}

stock::text content::acting_place ( const guest_company& company, int32_t file ) {

	const stock::text& path = company.census.files [ file ].relative;
	stock::text made = acting_beside ( path, "machine" );

	if ( !path.ends ( ".overrideController" ) )
		return made;

	for ( const guest_file& one : company.census.files )
		if ( one.relative == acting_beside ( path, "controller" ) )
			return acting_beside ( stock::writer ( ).add ( path.get ( ), path.size ( ) - stock::path_extension ( path ).size ( ) - 1 ).add ( " override." ).take ( ), "machine" );

	return made;

}

stock::text content::acting_beside ( const stock::text& path, const char* ending ) {

	return stock::writer ( ).add ( path.get ( ), path.size ( ) - stock::path_extension ( path ).size ( ) ).add ( ending ).take ( );

}

const content::guest_player& content::acting_player ( guest_troupe& troupe, int32_t file ) {

	const int32_t* found = troupe.player_at.find ( file );

	if ( found )
		return *troupe.players [ *found ];

	guest_player& made = *stock::create < guest_player > ( stock::memory_tag::ASSETS );
	const stock::text& path = troupe.company.census.files [ file ].path;
	models::model held;
	stock::text why;

	troupe.player_at.set ( file, troupe.players.count ( ) );
	troupe.players.push ( &made );
	made.file = file;
	made.fine = models::model_load ( path, held, why ) && !held.nodes.empty ( ) && animation::skeletons_make ( held, made.bones, why );

	if ( !made.fine )
		return made;

	made.unit = held.unit;

	for ( const models::model_clip& one : held.clips ) {

		guest_reel& reel = made.reels.emplace ( );

		reel.name = one.name;
		reel.length = one.length;
		reel.start = one.start;
		reel.rate = one.rate;

	}

	animation::anatomy_make ( made.bones, made.body );
	acting_marks ( path, made );
	troupe.held = file;
	troupe.reels = stock::move ( held.clips );

	return made;

}

void content::acting_marks ( const stock::text& path, guest_player& out ) {

	sheet held;

	if ( !casting_marks ( path, held ) )
		return;

	for ( int32_t top = held.nodes [ held.pages [ 0 ].root ].first; top >= 0; top = held.nodes [ top ].next ) {

		int32_t moves = sheets_child ( held, top, "animations" );
		int32_t clips = sheets_child ( held, moves, "clipAnimations" );
		int32_t named = sheets_child ( held, top, "internalIDToNameTable" );
		int32_t older = sheets_child ( held, top, "fileIDToRecycleName" );

		for ( int32_t at = named < 0 ? SHEETS_NONE : held.nodes [ named ].first; at >= 0; at = held.nodes [ at ].next ) {

			int64_t id = sheets_whole ( held, sheets_under ( held, at, "first", "74" ), 0 );

			if ( id != 0 )
				out.names.set ( id, sheets_text ( held, sheets_child ( held, at, "second" ) ) );

		}

		for ( int32_t at = older < 0 ? SHEETS_NONE : held.nodes [ older ].first; at >= 0; at = held.nodes [ at ].next ) {

			stock::text key = sheets_key ( held, at );
			int64_t id = 0;

			if ( stock::scan_number ( key.get ( ), key.size ( ), id ).fine && id / 100000 == ACTING_CLIP_KIND )
				out.names.set ( id, sheets_text ( held, at ) );

		}

		for ( int32_t at = clips < 0 ? SHEETS_NONE : held.nodes [ clips ].first; at >= 0 && out.takes.count ( ) < ACTING_TAKES_MOST; at = held.nodes [ at ].next )
			acting_take ( held, at, out.takes.emplace ( ) );

		if ( sheets_whole ( held, sheets_child ( held, top, "animationType" ), 0 ) == ACTING_HUMAN )
			acting_human ( held, sheets_under ( held, top, "humanDescription", "human" ), out );

	}

}

void content::acting_take ( const sheet& from, int32_t node, guest_take& out ) {

	int32_t events = sheets_child ( from, node, "events" );

	out.name = sheets_text ( from, sheets_child ( from, node, "name" ) );
	out.of = sheets_text ( from, sheets_child ( from, node, "takeName" ) );
	out.id = sheets_whole ( from, sheets_child ( from, node, "internalID" ), 0 );
	out.first = static_cast < float > ( sheets_real ( from, sheets_child ( from, node, "firstFrame" ), 0.0 ) );
	out.last = static_cast < float > ( sheets_real ( from, sheets_child ( from, node, "lastFrame" ), 0.0 ) );
	out.loop = sheets_whole ( from, sheets_child ( from, node, "loopTime" ), 0 ) != 0;

	for ( int32_t at = events < 0 ? SHEETS_NONE : from.nodes [ events ].first; at >= 0 && out.cues.count ( ) < ACTING_CUES_MOST; at = from.nodes [ at ].next ) {

		guest_cue& cue = out.cues.emplace ( );

		cue.time = static_cast < float > ( sheets_real ( from, sheets_child ( from, at, "time" ), 0.0 ) );
		cue.name = sheets_text ( from, sheets_child ( from, at, "functionName" ) );

	}

}

void content::acting_human ( const sheet& from, int32_t list, guest_player& out ) {

	out.human = true;

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

		int32_t part = acting_part ( sheets_text ( from, sheets_child ( from, at, "humanName" ) ) );
		int32_t joint = animation::skeletons_find ( out.bones, sheets_text ( from, sheets_child ( from, at, "boneName" ) ).get ( ) );

		if ( part >= 0 && joint >= 0 )
			out.body.parts [ part ] = joint;

	}

	animation::anatomy_finish ( out.bones, out.body );

}

int32_t content::acting_part ( const stock::text& name ) {

	const char* trunk [ 3 ] = { "Hips", "Neck", "Head" };
	const char* limbs [ 8 ] = { "Shoulder", "UpperArm", "LowerArm", "Hand", "UpperLeg", "LowerLeg", "Foot", "Toes" };
	const char* fingers [ 5 ] = { "Thumb", "Index", "Middle", "Ring", "Little" };
	const char* joints [ 3 ] = { "Proximal", "Intermediate", "Distal" };

	for ( int32_t i = 0; i < 3; i++ )
		if ( name == trunk [ i ] )
			return i;

	for ( int32_t side = 0; side < 2; side++ ) {

		const char* word = side == 0 ? "Left" : "Right";

		for ( int32_t i = 0; i < 8; i++ )
			if ( name == stock::writer ( ).add ( word ).add ( limbs [ i ] ).take ( ) )
				return animation::anatomy_part ( side, i );

		for ( int32_t i = 0; i < 15; i++ )
			if ( name == stock::writer ( ).add ( word ).letter ( ' ' ).add ( fingers [ i / 3 ] ).letter ( ' ' ).add ( joints [ i % 3 ] ).take ( ) )
				return animation::anatomy_part ( side, ANATOMY_FINGERS + i );

	}

	return -1;

}

int32_t content::acting_clip ( guest_troupe& troupe, const guest_link& link ) {

	const int32_t* found = troupe.clip_at.find ( link );

	if ( found )
		return *found;

	const int32_t* file = troupe.company.census.known.find ( link.id );
	guest_clip made;

	made.link = link;
	made.file = file ? *file : CENSUS_NONE;

	if ( !file )
		turning_left ( troupe.tally, stock::text ( "clips that are not in the project" ) );
	else if ( troupe.company.census.files [ *file ].asset == asset_kind::MODEL )
		made.fine = acting_clip_model ( troupe, made );
	else
		made.fine = acting_clip_sheet ( troupe, made );

	troupe.clip_at.set ( link, troupe.clips.count ( ) );
	troupe.clips.push ( stock::move ( made ) );

	return troupe.clips.count ( ) - 1;

}

bool content::acting_clip_model ( guest_troupe& troupe, guest_clip& out ) {

	const guest_player& from = acting_player ( troupe, out.file );
	const guest_take* take = acting_take_find ( from, out.link.file );
	const stock::text* named = from.names.find ( out.link.file );
	const guest_reel* reel = acting_reel_find ( from, take ? take->of : named ? *named : stock::text ( ) );

	if ( !reel || !( reel->length > 0.0f ) ) {

		turning_left ( troupe.tally, stock::text ( from.fine ? "clips their model does not have as Lathe reads it" : "clips of models Lathe cannot read" ) );
		return false;

	}

	float rate = reel->rate > 0.0f ? reel->rate : ACTING_FRAMES;

	out.of = reel->name;
	out.plain = take && !take->name.empty ( ) ? take->name : reel->name;
	out.length = reel->length;

	if ( !take )
		return true;

	out.loop = take->loop;

	if ( take->last >= take->first && take->last > 0.0f ) {

		out.start = stock::clamp ( take->first / rate - reel->start, 0.0f, reel->length );
		out.length = stock::clamp ( ( take->last - take->first ) / rate, 1.0f / rate, stock::max ( reel->length - out.start, 1.0f / rate ) );

	}

	if ( stock::abs ( out.start ) < 0.5f / rate && stock::abs ( out.length - reel->length ) < 0.5f / rate ) {

		out.start = 0.0f;
		out.length = reel->length;

	} else {

		out.cut = true;

	}

	for ( const guest_cue& one : take->cues ) {

		guest_cue& cue = out.cues.emplace ( );

		cue.name = one.name;
		cue.time = stock::clamp ( one.time, 0.0f, 1.0f ) * out.length;

	}

	return true;

}

bool content::acting_clip_sheet ( guest_troupe& troupe, guest_clip& out ) {

	const guest_file& from = troupe.company.census.files [ out.file ];
	sheet* read = nullptr;
	stock::text why;

	if ( ( from.kind != guest_kind::CLIP && from.kind != guest_kind::MACHINE ) || !casting_sheet ( troupe.company, from, read, why ) ) {

		turning_left ( troupe.tally, stock::text ( "clips that cannot be read" ) );
		return false;

	}

	for ( const sheet_page& page : read->pages ) {

		if ( page.type != ACTING_CLIP_KIND || page.id != out.link.file )
			continue;

		out.drawn = true;
		miming_clip ( *read, read->nodes [ page.root ].first, troupe.tally, out );

		if ( out.plain.empty ( ) )
			out.plain = stock::path_stem ( from.path );

		return true;

	}

	turning_left ( troupe.tally, stock::text ( "clips that are not in the project" ) );

	return false;

}

const content::guest_take* content::acting_take_find ( const guest_player& in, int64_t id ) {

	const stock::text* named = in.names.find ( id );
	int64_t place = ( id - ACTING_CLIP_ID ) / 2;

	for ( const guest_take& one : in.takes )
		if ( one.id != 0 && one.id == id )
			return &one;

	for ( const guest_take& one : in.takes )
		if ( named && one.name == *named )
			return &one;

	if ( place >= 0 && place < in.takes.count ( ) )
		return &in.takes [ static_cast < int32_t > ( place ) ];

	return in.takes.count ( ) == 1 ? &in.takes [ 0 ] : nullptr;

}

const content::guest_reel* content::acting_reel_find ( const guest_player& in, const stock::text& name ) {

	for ( const guest_reel& one : in.reels )
		if ( one.name == name )
			return &one;

	for ( const guest_reel& one : in.reels )
		if ( one.name.ends ( stock::writer ( ).letter ( '|' ).add ( name ).take ( ).get ( ) ) )
			return &one;

	return in.reels.count ( ) == 1 ? &in.reels [ 0 ] : nullptr;

}

void content::acting_name ( guest_troupe& troupe ) {

	stock::table < stock::text, int32_t > taken;

	for ( int32_t i = 0; i < troupe.clips.count ( ); i++ ) {

		guest_clip& one = troupe.clips [ i ];

		if ( !one.fine )
			continue;

		stock::text apart = stock::writer ( ).add ( stock::path_stem ( troupe.company.census.files [ one.file ].path ) ).letter ( ' ' ).add ( one.plain ).take ( );

		one.name = one.plain;

		for ( int32_t k = 1; k < ACTING_NAMES_MOST && !acting_name_free ( troupe, one, one.name, taken ); k++ )
			one.name = k == 1 ? apart : stock::writer ( ).add ( apart ).letter ( ' ' ).number ( k ).take ( );

		one.cut = !one.drawn && ( one.cut || !( one.name == one.of ) );
		taken.set ( one.name, i );

	}

}

bool content::acting_name_free ( const guest_troupe& troupe, const guest_clip& clip, const stock::text& name, const stock::table < stock::text, int32_t >& taken ) {

	if ( taken.has ( name ) )
		return false;

	for ( const guest_player* one : troupe.players )
		for ( const guest_reel& reel : one->reels )
			if ( reel.name == name && ( one->file != clip.file || !( name == clip.of ) ) )
				return false;

	return true;

}

void content::acting_lend ( guest_troupe& troupe, int32_t model, int32_t clip ) {

	const guest_clip& one = troupe.clips [ clip ];
	const guest_player& to = acting_player ( troupe, model );

	if ( !one.fine || !to.fine )
		return;

	if ( one.drawn ) {

		acting_lend_drawn ( troupe, to, one );
		return;

	}

	const guest_player& from = acting_player ( troupe, one.file );
	stock::text missing;

	if ( one.file == model ) {

		acting_cut ( troupe, one );
		return;

	}

	if ( to.human && from.human && animation::anatomy_whole ( to.body, missing ) && animation::anatomy_whole ( from.body, missing ) ) {

		acting_cut ( troupe, one );
		acting_borrow ( troupe, model, one.file );
		return;

	}

	acting_lend_copied ( troupe, to, from, one );

}

void content::acting_cut ( guest_troupe& troupe, const guest_clip& clip ) {

	animation::motion_set& into = troupe.motions.at_or_add ( clip.file );

	if ( !clip.cut || animation::motions_clip_find ( into, clip.name.get ( ) ) >= 0 )
		return;

	animation::motion_clip& made = into.clips.emplace ( );

	made.name = clip.name;
	made.of = clip.of;
	made.start = clip.start;
	made.length = clip.length;

}

void content::acting_borrow ( guest_troupe& troupe, int32_t to, int32_t from ) {

	stock::text path = stock::writer ( ).add ( troupe.prefix ).add ( troupe.company.census.files [ from ].relative ).take ( );

	troupe.borrows.at_or_add ( from );

	stock::list < stock::text >& list = troupe.borrows.at_or_add ( to );

	if ( list.find ( path ) < 0 )
		list.push ( path );

}

void content::acting_lend_drawn ( guest_troupe& troupe, const guest_player& to, const guest_clip& clip ) {

	animation::motion_set& into = troupe.motions.at_or_add ( to.file );

	if ( animation::motions_clip_find ( into, clip.name.get ( ) ) >= 0 )
		return;

	animation::motion_clip& made = into.clips.emplace ( );

	made.name = clip.name;
	made.length = clip.length;

	for ( const animation::motion_track& track : clip.tracks ) {

		if ( animation::skeletons_find ( to.bones, track.joint.get ( ) ) < 0 || animation::motions_track_find ( made, track.joint.get ( ), track.channel ) >= 0 )
			continue;

		acting_fit ( to, 1.0f, made.tracks.push ( track ) );

	}

}

void content::acting_lend_copied ( guest_troupe& troupe, const guest_player& to, const guest_player& from, const guest_clip& clip ) {

	if ( animation::motions_clip_find ( troupe.motions.at_or_add ( to.file ), clip.name.get ( ) ) >= 0 )
		return;

	if ( troupe.held != from.file ) {

		models::model held;
		stock::text why;

		troupe.reels.clear ( );
		troupe.held = from.file;

		if ( models::model_load ( troupe.company.census.files [ from.file ].path, held, why ) )
			troupe.reels = stock::move ( held.clips );

	}

	for ( const models::model_clip& reel : troupe.reels ) {

		if ( !( reel.name == clip.of ) )
			continue;

		models::model_clip part;
		animation::motion_clip made;

		animation::motions_cut ( reel, clip.start, clip.length, part );
		made.name = clip.name;
		made.length = clip.length;

		for ( const models::model_channel& one : part.channels ) {

			animation::motion_track track;

			if ( one.path >= MOTIONS_CHANNELS || one.node < 0 || one.node >= from.bones.joints.count ( ) || made.tracks.count ( ) >= MOTIONS_TRACKS_MOST )
				continue;

			animation::motions_track_copy ( part, one.node, one.path, from.bones, MOTIONS_SAME, track );

			if ( track.keys.empty ( ) || animation::skeletons_find ( to.bones, track.joint.get ( ) ) < 0 || animation::motions_track_find ( made, track.joint.get ( ), track.channel ) >= 0 )
				continue;

			acting_fit ( to, from.bones.joints [ one.node ].parent < 0 ? 1.0f : from.unit, made.tracks.push ( stock::move ( track ) ) );

		}

		troupe.motions.at_or_add ( to.file ).clips.push ( stock::move ( made ) );

		return;

	}

}

void content::acting_fit ( const guest_player& to, float unit, animation::motion_track& track ) {

	bool top = to.bones.joints [ animation::skeletons_find ( to.bones, track.joint.get ( ) ) ].parent < 0;
	float size = top ? 1.0f : unit / to.unit;

	if ( track.channel != MODEL_MOVE || size == 1.0f )
		return;

	for ( animation::motion_key& key : track.keys )
		for ( int32_t p = 0; p < 3; p++ )
			key.value [ p ] *= size;

}

void content::acting_write ( guest_troupe& troupe, stock::list < guest_play >& out ) {

	for ( int32_t i = 0; i < troupe.motions.count ( ); i++ ) {

		const animation::motion_set& set = troupe.motions.values [ i ];

		if ( set.clips.empty ( ) )
			continue;

		guest_play& made = out.emplace ( );

		made.file = troupe.motions.keys [ i ];
		made.to = acting_beside ( troupe.company.census.files [ made.file ].relative, "motions" );

		if ( animation::motions_check ( set, made.why ) )
			animation::motions_write ( set, made.letters );

	}

	for ( int32_t i = 0; i < troupe.borrows.count ( ); i++ ) {

		guest_play& made = out.emplace ( );
		const guest_player& player = acting_player ( troupe, troupe.borrows.keys [ i ] );
		animation::anatomy body = player.body;

		made.file = player.file;
		made.to = acting_beside ( troupe.company.census.files [ made.file ].relative, "body" );
		body.borrowed = troupe.borrows.values [ i ];
		animation::anatomy_write ( body, player.bones, made.letters );

	}

}