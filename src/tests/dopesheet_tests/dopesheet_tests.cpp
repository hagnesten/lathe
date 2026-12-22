#include "tests/dopesheet_tests/dopesheet_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
#include "animation/clips/clips.h"
#include "animation/posing/posing.h"
#include "workshop/views/animation/animation.h"
#include "workshop/views/picking/picking.h"
#include "workshop/views/scene/scene.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/naming/naming.h"
#include "fonts/builtin/pixel/pixel.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::dopesheet_start ( dopesheet_bench& made ) {

	journal_bench_start ( made.bench );
	workshop::actions_builtin ( made.registry );
	made.at.doc = &made.bench.doc;
	made.hero = workshop::journal_create ( made.bench.doc );
	workshop::journal_set ( made.bench.doc, made.hero, "name.value", "\"Hero\"" );
	made.arm = workshop::actions_id ( dopesheet_run ( made, stock::writer ( ).add ( "bone_create name=Arm length=1 parent=@" ).natural ( made.hero ).get ( ) ).get ( ) );
	made.hand = workshop::actions_id ( dopesheet_run ( made, stock::writer ( ).add ( "bone_create name=Hand x=1 length=0.5 parent=@" ).natural ( made.arm ).get ( ) ).get ( ) );
	made.clip = workshop::actions_id ( dopesheet_run ( made, stock::writer ( ).add ( "animation_clip_create id=@" ).natural ( made.hero ).add ( " name=Wave" ).get ( ) ).get ( ) );

}

stock::text tests::dopesheet_run ( dopesheet_bench& made, const char* line ) {

	workshop::action_result done = workshop::actions_command ( made.registry, made.at, line );

	return done.fine ? ( done.value.empty ( ) ? stock::text ( "fine" ) : done.value ) : stock::text ( stock::writer ( ).add ( "refused: " ).add ( done.message ).get ( ) );

}

float tests::dopesheet_angle ( const journal_bench& bench, uint64_t id ) {

	float angle = 0.0f;

	animation::channels_get ( bench.game, world::scenes_find ( bench.game, id ), CHANNELS_ANGLE, angle );

	return angle;

}

const gui::node* tests::dopesheet_view ( const workshop::shell& made ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.draw == workshop::views_animation_draw )
			return &one;

	return nullptr;

}

void tests::dopesheet_clip_actions_write_keys_and_undo ( check& report ) {

	dopesheet_bench made;

	journal_bench_start ( made.bench );
	workshop::actions_builtin ( made.registry );
	made.at.doc = &made.bench.doc;
	made.hero = workshop::journal_create ( made.bench.doc );
	workshop::journal_set ( made.bench.doc, made.hero, "name.value", "\"Hero\"" );
	made.arm = workshop::actions_id ( dopesheet_run ( made, stock::writer ( ).add ( "bone_create name=Arm length=1 parent=@" ).natural ( made.hero ).get ( ) ).get ( ) );
	made.hand = workshop::actions_id ( dopesheet_run ( made, stock::writer ( ).add ( "bone_create name=Hand x=1 length=0.5 parent=@" ).natural ( made.arm ).get ( ) ).get ( ) );

	stock::text bare = journal_text ( made.bench );
	int32_t steps = made.bench.doc.at;
	world::world& game = made.bench.game;

	made.clip = workshop::actions_id ( dopesheet_run ( made, stock::writer ( ).add ( "animation_clip_create id=@" ).natural ( made.hero ).add ( " name=Wave length=2 rate=24" ).get ( ) ).get ( ) );

	world::entity clip = world::scenes_find ( game, made.clip );
	animation::animator_state state;
	animation::clip_data data;
	stock::text why;

	report.expect ( clip.valid ( ) && made.bench.doc.at == steps + 1 && workshop::naming_title ( game, clip ) == "Wave" && world::scene_key ( game, world::hierarchy_parent ( game, clip ) ) == made.hero, "animation_clip_create makes a clip named Wave under the entity, in one step" );
	report.expect ( animation::posing_read ( game, world::scenes_find ( game, made.hero ), state ) && state.clip == clip, "and gives it an animator_2d that plays it" );
	report.expect ( animation::clips_read ( game, clip, data, why ) && data.length == 2.0f && data.rate == 24.0f && data.loop, "at the length and rate asked for, looping" );

	dopesheet_run ( made, stock::writer ( ).add ( "field_set id=@" ).natural ( made.arm ).add ( " field=rotation_2d.angle values=0.5" ).get ( ) );

	stock::text keyed = dopesheet_run ( made, stock::writer ( ).add ( "animation_key id=@" ).natural ( made.arm ).add ( " clip=@" ).natural ( made.clip ).add ( " time=0.5" ).get ( ) );

	animation::clips_read ( game, clip, data, why );

	int32_t angle = animation::clips_track_find ( data, 0, CHANNELS_ANGLE );

	report.expect ( keyed == "fine" && data.names.count ( ) == 1 && data.names [ 0 ] == "Arm" && data.tracks.count ( ) == 5 && angle >= 0 && data.tracks [ angle ].keys [ 0 ].time == 0.5f && data.tracks [ angle ].keys [ 0 ].value == 0.5f, keyed.get ( ) );

	stock::text set = dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( made.clip ).add ( " target=@" ).natural ( made.hand ).add ( " channel=angle time=1.01 value=2 curve=bezier" ).get ( ) );

	animation::clips_read ( game, clip, data, why );

	int32_t hand = animation::clips_track_find ( data, 1, CHANNELS_ANGLE );

	report.expect ( set == "fine" && data.names.count ( ) == 2 && data.names [ 1 ] == "Arm/Hand" && hand >= 0 && data.tracks [ hand ].keys [ 0 ].time == 1.0f && data.tracks [ hand ].keys [ 0 ].curve == CLIPS_BEZIER, "a key set by value lands on the nearest frame, the target found by its path from the animated entity" );

	report.expect ( dopesheet_run ( made, stock::writer ( ).add ( "animation_curve id=@" ).natural ( made.clip ).add ( " times=0.5 target=@" ).natural ( made.arm ).add ( " channel=angle curve=bezier handles=\"0.1 0.2 0.9 0.8\"" ).get ( ) ) == "fine", "a key's curve and handles are set" );
	animation::clips_read ( game, clip, data, why );
	report.expect ( data.tracks [ angle ].keys [ 0 ].curve == CLIPS_BEZIER && data.tracks [ angle ].keys [ 0 ].handles [ 2 ] == 0.9f && data.tracks [ animation::clips_track_find ( data, 0, CHANNELS_X ) ].keys [ 0 ].curve == CLIPS_LINEAR, "only on the channel named" );

	report.expect ( dopesheet_run ( made, stock::writer ( ).add ( "animation_keys_move id=@" ).natural ( made.clip ).add ( " times=0.5 by=0.25 target=@" ).natural ( made.arm ).get ( ) ) == "fine", "keys move" );
	animation::clips_read ( game, clip, data, why );
	report.expect ( data.tracks [ angle ].keys [ 0 ].time == 0.75f && data.tracks [ animation::clips_track_find ( data, 0, CHANNELS_SCALE_Y ) ].keys [ 0 ].time == 0.75f && data.tracks [ angle ].keys [ 0 ].curve == CLIPS_BEZIER, "every channel of the entity, keeping their curves" );

	report.expect ( dopesheet_run ( made, stock::writer ( ).add ( "animation_event id=@" ).natural ( made.clip ).add ( " time=0.25 name=step" ).get ( ) ) == "fine", "an event is added" );
	animation::clips_read ( game, clip, data, why );

	int32_t events = animation::clips_track_find ( data, CLIPS_SELF, CHANNELS_EVENT );

	report.expect ( events >= 0 && data.tracks [ events ].keys [ 0 ].time == 0.25f && stock::equal ( animation::posing_picture ( data, data.tracks [ events ].keys [ 0 ].value ), "step" ), "on the clip's own track, by name" );

	report.expect ( dopesheet_run ( made, stock::writer ( ).add ( "animation_key_delete id=@" ).natural ( made.clip ).add ( " times=0.75 target=@" ).natural ( made.arm ).get ( ) ) == "fine", "keys are deleted" );
	animation::clips_read ( game, clip, data, why );
	report.expect ( animation::clips_track_find ( data, 0, CHANNELS_ANGLE ) < 0 && animation::clips_track_find ( data, 1, CHANNELS_ANGLE ) >= 0, "and a track left with no keys goes" );

	while ( made.bench.doc.at > steps )
		dopesheet_run ( made, "edit_undo" );

	report.expect ( journal_text ( made.bench ) == bare, "every step undoes, back to before the clip" );

}

void tests::dopesheet_clips_refuse_what_they_cannot_key ( check& report ) {

	dopesheet_bench made;

	dopesheet_start ( made );

	uint64_t outside = workshop::journal_create ( made.bench.doc );
	uint64_t twin = workshop::journal_create ( made.bench.doc );
	stock::text said = dopesheet_run ( made, stock::writer ( ).add ( "animation_key id=@" ).natural ( outside ).add ( " clip=@" ).natural ( made.clip ).get ( ) );

	report.expect ( said.starts ( "refused: a key cannot find" ) && said.find ( "it is not under the animated entity" ) >= 0, said.get ( ) );

	workshop::journal_set ( made.bench.doc, twin, "name.value", "\"Arm\"" );
	workshop::journal_move ( made.bench.doc, twin, made.hero, 9 );
	said = dopesheet_run ( made, stock::writer ( ).add ( "animation_key id=@" ).natural ( twin ).add ( " clip=@" ).natural ( made.clip ).get ( ) );
	report.expect ( said.find ( "two entities side by side are named Arm" ) >= 0, said.get ( ) );

	uint64_t lonely = workshop::journal_create ( made.bench.doc );

	workshop::journal_set ( made.bench.doc, lonely, "clip_2d.length", "1" );
	said = dopesheet_run ( made, stock::writer ( ).add ( "animation_event id=@" ).natural ( lonely ).add ( " time=0 name=x" ).get ( ) );
	report.expect ( said == "refused: the clip is not under an entity with an animator_2d", said.get ( ) );

	said = dopesheet_run ( made, stock::writer ( ).add ( "animation_curve id=@" ).natural ( made.clip ).add ( " times=0 curve=bezier handles=\"2 0 1 1\"" ).get ( ) );
	report.expect ( said.starts ( "refused: handles are four numbers" ), said.get ( ) );

	dopesheet_run ( made, stock::writer ( ).add ( "animation_key id=@" ).natural ( made.arm ).add ( " clip=@" ).natural ( made.clip ).add ( " time=0 channels=turn" ).get ( ) );
	dopesheet_run ( made, stock::writer ( ).add ( "animation_key id=@" ).natural ( made.arm ).add ( " clip=@" ).natural ( made.clip ).add ( " time=0.5 channels=turn" ).get ( ) );
	said = dopesheet_run ( made, stock::writer ( ).add ( "animation_keys_move id=@" ).natural ( made.clip ).add ( " times=0.5 by=-0.5" ).get ( ) );
	report.expect ( said.starts ( "refused: a key is already at 0.00 s on angle" ), said.get ( ) );
	said = dopesheet_run ( made, stock::writer ( ).add ( "animation_keys_move id=@" ).natural ( made.clip ).add ( " times=0 by=-1" ).get ( ) );
	report.expect ( said == "refused: keys cannot move past the start or the end of the clip", said.get ( ) );
	said = dopesheet_run ( made, stock::writer ( ).add ( "animation_key_delete id=@" ).natural ( made.clip ).add ( " times=0.9" ).get ( ) );
	report.expect ( said == "refused: there is no key there", said.get ( ) );

	said = dopesheet_run ( made, stock::writer ( ).add ( "field_set id=@" ).natural ( made.clip ).add ( " field=clip_2d.tracks values=\"\\\"0100000000\\\"\"" ).get ( ) );
	report.expect ( said == "fine", said.get ( ) );
	said = dopesheet_run ( made, stock::writer ( ).add ( "animation_key id=@" ).natural ( made.arm ).add ( " clip=@" ).natural ( made.clip ).get ( ) );
	report.expect ( said == "refused: the clip cannot be read: track 0 is cut off at byte 4", said.get ( ) );

}

void tests::dopesheet_view_scrubs_and_poses_the_scene ( check& report ) {

	dopesheet_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	dopesheet_start ( made );
	fonts::pixel_font_open ( bytes, font );
	dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( made.clip ).add ( " target=@" ).natural ( made.arm ).add ( " channel=angle time=0 value=0" ).get ( ) );
	dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( made.clip ).add ( " target=@" ).natural ( made.arm ).add ( " channel=angle time=1 value=1" ).get ( ) );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	workshop::shell_act ( shell, stock::writer ( ).add ( "animation_edit id=@" ).natural ( made.clip ).get ( ) );
	shell_frame_at ( shell, nullptr, false );
	shell_frame_at ( shell, nullptr, false );

	const gui::node* found = dopesheet_view ( shell );

	if ( !report.expect ( found != nullptr && shell.animation.clip == made.clip, "animation_edit shows the clip in the Animation view" ) )
		return;

	report.expect ( shell_node ( shell, gui::node_kind::SELECTABLE, "New clip" ) && shell_node ( shell, gui::node_kind::TEXT, "0.00 s  0 / 30" ), "its bar offers a new clip and shows the playhead's time and frame" );

	gui::node view = *found;
	world::entity clip;
	world::entity animator;
	animation::clip_data data;

	workshop::views_animation_load ( shell, clip, animator, data );

	workshop::sheet_box box = workshop::views_animation_box ( shell, view.x, view.y, view.width, view.height, data );
	float x = workshop::views_animation_x ( box, 0.5f );

	shell_pointer_held ( shell, x, view.y + 8.0f, false, false );
	shell_pointer_held ( shell, x, view.y + 8.0f, true, false );
	shell_pointer_held ( shell, x, view.y + 8.0f, false, false );
	report.expect ( shell.animation.time == 0.5f && shell.log.back ( ).starts ( "animation_time time=0.5" ), "a click on the ruler moves the playhead there, through animation_time" );
	report.expect ( stock::abs ( dopesheet_angle ( made.bench, made.arm ) - 0.5f ) < 1.0e-5f, "and the scene is posed as the clip has it there" );

	int32_t steps = made.bench.doc.at;

	workshop::shell_act ( shell, "animation_time time=0.95" );
	report.expect ( shell.animation.time == 0.96666664f && made.bench.doc.at == steps, "the playhead snaps to frames and is not a step" );

}

void tests::dopesheet_view_moves_curves_and_deletes_keys ( check& report ) {

	dopesheet_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	dopesheet_start ( made );
	fonts::pixel_font_open ( bytes, font );
	dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( made.clip ).add ( " target=@" ).natural ( made.arm ).add ( " channel=angle time=0 value=0" ).get ( ) );
	dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( made.clip ).add ( " target=@" ).natural ( made.arm ).add ( " channel=angle time=0.5 value=1" ).get ( ) );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	workshop::shell_act ( shell, stock::writer ( ).add ( "animation_edit id=@" ).natural ( made.clip ).get ( ) );
	shell_frame_at ( shell, nullptr, false );
	shell_frame_at ( shell, nullptr, false );

	const gui::node* found = dopesheet_view ( shell );

	if ( !report.expect ( found != nullptr, "the Animation view is there" ) )
		return;

	gui::node view = *found;
	world::entity clip;
	world::entity animator;
	animation::clip_data data;

	workshop::views_animation_load ( shell, clip, animator, data );

	workshop::sheet_box box = workshop::views_animation_box ( shell, view.x, view.y, view.width, view.height, data );
	float row = box.rows_top + ANIMATION_ROW * 1.5f;
	float from = workshop::views_animation_x ( box, 0.5f );
	float to = workshop::views_animation_x ( box, 0.7f );
	int32_t steps = made.bench.doc.at;

	shell_pointer_held ( shell, from, row, false, false );
	shell_pointer_held ( shell, from, row, true, false );
	report.expect ( shell.animation.picked.count ( ) == 1 && shell.animation.picked [ 0 ].time == 0.5f, "a click on a key picks it" );
	shell_pointer_held ( shell, to, row, true, false );
	shell_pointer_held ( shell, to, row, false, false );
	workshop::views_animation_load ( shell, clip, animator, data );
	report.expect ( made.bench.doc.at == steps + 1 && data.tracks [ 0 ].keys [ 1 ].time == 0.7f && shell.log.back ( ).starts ( "animation_keys_move" ), "dragging it moves it, snapped to frames, as one step through animation_keys_move" );

	shell_click ( shell, gui::node_kind::BUTTON, "Bezier" );
	shell_frame_at ( shell, nullptr, false );
	workshop::views_animation_load ( shell, clip, animator, data );
	report.expect ( made.bench.doc.at == steps + 2 && data.tracks [ 0 ].keys [ 1 ].curve == CLIPS_BEZIER, "the Bezier button gives the picked keys bezier curves, as one step" );

	workshop::shell_act ( shell, stock::writer ( ).add ( "animation_curves shown=true target=@" ).natural ( made.arm ).add ( " channel=angle" ).get ( ) );
	report.expect ( shell.animation.curves && shell.animation.curve_track == 0, "animation_curves shows the curve view for the arm's angle" );
	shell_frame_at ( shell, nullptr, false );
	shell_frame_at ( shell, nullptr, false );
	found = dopesheet_view ( shell );
	view = *found;
	box = workshop::views_animation_box ( shell, view.x, view.y, view.width, view.height, data );

	float low = 0.0f;
	float high = 1.0f;

	workshop::views_animation_range ( data.tracks [ 0 ], low, high );

	float key_x = workshop::views_animation_x ( box, 0.0f );
	float key_y = workshop::views_animation_value_y ( box, low, high, 0.0f );
	float up_y = workshop::views_animation_value_y ( box, low, high, 0.25f );

	shell_pointer_held ( shell, key_x, key_y, false, false );
	shell_pointer_held ( shell, key_x, key_y, true, false );
	shell_pointer_held ( shell, key_x, up_y, true, false );
	shell_pointer_held ( shell, key_x, up_y, false, false );
	workshop::views_animation_load ( shell, clip, animator, data );
	report.expect ( made.bench.doc.at == steps + 3 && stock::abs ( data.tracks [ 0 ].keys [ 0 ].value - 0.25f ) < 0.01f && shell.log.back ( ).starts ( "animation_key_set" ), "dragging a key up in the curve view raises its value, as one step" );

	shell.animation.picked.clear ( );
	shell_pointer_held ( shell, to, row, false, false );
	shell_pointer_held ( shell, to, row, true, false );
	shell_pointer_held ( shell, to, row, false, false );
	shell_click ( shell, gui::node_kind::SELECTABLE, "Delete keys" );
	shell_frame_at ( shell, nullptr, false );
	workshop::views_animation_load ( shell, clip, animator, data );
	report.expect ( made.bench.doc.at == steps + 4 && data.tracks [ 0 ].keys.count ( ) == 1, "Delete keys deletes the picked keys as one step" );

}

void tests::dopesheet_records_scene_drags_as_keys ( check& report ) {

	dopesheet_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	dopesheet_start ( made );
	fonts::pixel_font_open ( bytes, font );
	dopesheet_run ( made, stock::writer ( ).add ( "field_set id=@" ).natural ( made.arm ).add ( " field=bone_2d.length values=2" ).get ( ) );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	workshop::shell_act ( shell, stock::writer ( ).add ( "animation_edit id=@" ).natural ( made.clip ).get ( ) );
	workshop::shell_act ( shell, "animation_time time=0.5" );
	workshop::shell_act ( shell, "animation_record" );
	workshop::shell_show ( shell, workshop::dock_view::SCENE );
	shell_frame_at ( shell, nullptr, false );
	shell_frame_at ( shell, nullptr, false );

	const gui::node* found = nullptr;

	for ( const gui::node& one : shell.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.draw != workshop::views_animation_draw )
			found = &one;

	if ( !report.expect ( found != nullptr && shell.animation.recording, "recording, with the scene view shown" ) )
		return;

	gui::node view = *found;
	float mid_x = 0.0f;
	float mid_y = 0.0f;
	float up_x = 0.0f;
	float up_y = 0.0f;

	shell.selected = made.arm;
	workshop::views_scene_to_screen ( shell.scene.camera, view.x, view.y, view.width, view.height, 1.5, 0.0, mid_x, mid_y );
	workshop::views_scene_to_screen ( shell.scene.camera, view.x, view.y, view.width, view.height, 0.0, 2.0, up_x, up_y );

	int32_t steps = made.bench.doc.at;

	shell_pointer_held ( shell, mid_x, mid_y, false, false );
	shell_pointer_held ( shell, mid_x, mid_y, true, false );
	shell_pointer_held ( shell, up_x, up_y, true, false );
	shell_pointer_held ( shell, up_x, up_y, false, false );

	world::entity clip;
	world::entity animator;
	animation::clip_data data;

	workshop::views_animation_load ( shell, clip, animator, data );

	int32_t angle = animation::clips_track_find ( data, 0, CHANNELS_ANGLE );

	report.expect ( made.bench.doc.at == steps + 1 && made.bench.doc.steps.back ( ).title == "Turn entity" && angle >= 0 && data.tracks [ angle ].keys [ 0 ].time == 0.5f && stock::abs ( data.tracks [ angle ].keys [ 0 ].value - 1.5708f ) < 0.001f, "turning a bone in the scene view while recording writes its angle at the playhead, in the same step" );

	workshop::shell_act ( shell, "edit_undo" );
	workshop::views_animation_load ( shell, clip, animator, data );
	report.expect ( data.tracks.empty ( ) && stock::abs ( dopesheet_angle ( made.bench, made.arm ) ) < 1.0e-6f, "undo takes the turn and the key back together" );

}

void tests::dopesheet_plays_the_clip_without_playing_the_game ( check& report ) {

	dopesheet_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	dopesheet_start ( made );
	fonts::pixel_font_open ( bytes, font );
	dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( made.clip ).add ( " target=@" ).natural ( made.arm ).add ( " channel=angle time=0 value=0" ).get ( ) );
	dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( made.clip ).add ( " target=@" ).natural ( made.arm ).add ( " channel=angle time=1 value=1" ).get ( ) );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	workshop::shell_act ( shell, stock::writer ( ).add ( "animation_edit id=@" ).natural ( made.clip ).get ( ) );
	workshop::shell_act ( shell, "animation_play" );

	int32_t steps = made.bench.doc.at;

	for ( int32_t frame = 0; frame < 30; frame++ )
		shell_frame_at ( shell, nullptr, false );

	report.expect ( shell.animation.playing && stock::abs ( shell.animation.time - 0.5f ) < 0.02f && stock::abs ( dopesheet_angle ( made.bench, made.arm ) - shell.animation.time ) < 1.0e-5f && !shell.play.playing && made.bench.doc.at == steps, "half a second of frames plays the clip half way in the scene, without playing the game or making steps" );

	workshop::shell_act ( shell, "animation_play" );

	float held = shell.animation.time;

	shell_frame_at ( shell, nullptr, false );
	report.expect ( !shell.animation.playing && shell.animation.time == held, "and animation_play pauses it" );

}

void tests::dopesheet_boxes_copies_and_pastes_keys ( check& report ) {

	dopesheet_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	dopesheet_start ( made );
	fonts::pixel_font_open ( bytes, font );

	for ( int32_t i = 0; i < 2; i++ ) {

		uint64_t target = i == 0 ? made.arm : made.hand;

		dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( made.clip ).add ( " target=@" ).natural ( target ).add ( " channel=angle time=0.1 value=0.5" ).get ( ) );
		dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( made.clip ).add ( " target=@" ).natural ( target ).add ( " channel=angle time=0.3 value=1" ).get ( ) );

	}

	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	workshop::shell_act ( shell, stock::writer ( ).add ( "animation_edit id=@" ).natural ( made.clip ).get ( ) );
	shell_frame_at ( shell, nullptr, false );
	shell_frame_at ( shell, nullptr, false );

	const gui::node* found = dopesheet_view ( shell );

	if ( !report.expect ( found != nullptr, "the Animation view is there" ) )
		return;

	gui::node view = *found;
	world::entity clip;
	world::entity animator;
	animation::clip_data data;

	workshop::views_animation_load ( shell, clip, animator, data );

	workshop::sheet_box box = workshop::views_animation_box ( shell, view.x, view.y, view.width, view.height, data );
	float left = workshop::views_animation_x ( box, 0.05f );
	float right = workshop::views_animation_x ( box, 0.4f );
	float top = box.rows_top + 4.0f;
	float bottom = box.rows_top + ANIMATION_ROW * 4.0f - 4.0f;
	float third = box.rows_top + ANIMATION_ROW * 3.5f;
	int32_t steps = made.bench.doc.at;

	report.expect ( !workshop::views_picking_shortcut ( shell, "Ctrl+A" ), "before the view is clicked the shortcuts are the scene's" );
	shell_pointer_held ( shell, left, top, false, false );
	shell_pointer_held ( shell, left, top, true, false );
	shell_pointer_held ( shell, right, bottom, true, false );
	shell_pointer_held ( shell, right, bottom, false, false );

	int32_t boxed = shell.animation.picked.count ( );

	report.expect ( boxed >= 4 && made.bench.doc.at == steps, "a box over the rows picks the keys in it" );

	float from = workshop::views_animation_x ( box, 0.3f );
	float to = workshop::views_animation_x ( box, 0.4f );

	shell_pointer_held ( shell, from, third, false, false );
	shell_pointer_held ( shell, from, third, true, false );
	shell_pointer_held ( shell, to, third, true, false );
	shell_pointer_held ( shell, to, third, false, false );
	workshop::views_animation_load ( shell, clip, animator, data );
	report.expect ( made.bench.doc.at == steps + 1 && data.tracks.count ( ) == 2 && data.tracks [ 0 ].keys [ 0 ].time == 0.2f && data.tracks [ 0 ].keys [ 1 ].time == 0.4f && data.tracks [ 1 ].keys [ 0 ].time == 0.2f && data.tracks [ 1 ].keys [ 1 ].time == 0.4f, "dragging one moves them all, on every row, in one step" );
	report.expect ( shell.animation.picked.count ( ) == boxed && workshop::shell_shortcut ( shell, "Ctrl+C" ) && made.bench.doc.at == steps + 1, "they stay picked, and Ctrl+C keeps them" );
	workshop::shell_act ( shell, "animation_time time=0.7" );
	report.expect ( workshop::shell_shortcut ( shell, "Ctrl+V" ) && made.bench.doc.at == steps + 2, "Ctrl+V puts them at the playhead in one step" );
	workshop::views_animation_load ( shell, clip, animator, data );
	report.expect ( data.tracks [ 0 ].keys.count ( ) == 4 && data.tracks [ 1 ].keys.count ( ) == 4 && data.tracks [ 1 ].keys [ 2 ].time == 0.7f && data.tracks [ 1 ].keys [ 3 ].time == 0.9f && data.tracks [ 1 ].keys [ 3 ].value == 1.0f, "as far apart as they were, with their values" );
	report.expect ( workshop::shell_shortcut ( shell, "Ctrl+A" ) && shell.animation.picked.count ( ) == 8 && workshop::shell_shortcut ( shell, "Delete" ) && made.bench.doc.at == steps + 3, "Ctrl+A picks every key and Delete takes them out in one step" );
	workshop::views_animation_load ( shell, clip, animator, data );
	report.expect ( data.tracks.empty ( ) && world::scenes_find ( made.bench.game, made.arm ).valid ( ), "and nothing else" );

}

void tests::dopesheet_zooms_where_the_pointer_is ( check& report ) {

	dopesheet_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	dopesheet_start ( made );
	fonts::pixel_font_open ( bytes, font );
	dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( made.clip ).add ( " target=@" ).natural ( made.arm ).add ( " channel=angle time=0.5 value=1" ).get ( ) );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	workshop::shell_act ( shell, stock::writer ( ).add ( "animation_edit id=@" ).natural ( made.clip ).get ( ) );
	shell_frame_at ( shell, nullptr, false );
	shell_frame_at ( shell, nullptr, false );

	const gui::node* found = dopesheet_view ( shell );

	if ( !report.expect ( found != nullptr, "the Animation view is there" ) )
		return;

	gui::node view = *found;
	world::entity clip;
	world::entity animator;
	animation::clip_data data;

	workshop::views_animation_load ( shell, clip, animator, data );

	workshop::sheet_box box = workshop::views_animation_box ( shell, view.x, view.y, view.width, view.height, data );
	float x = workshop::views_animation_x ( box, 0.5f );

	for ( int32_t i = 0; i < 6; i++ )
		shell_pointer ( shell, x, view.y + 8.0f, false, false, 1.0f );

	workshop::sheet_box near = workshop::views_animation_box ( shell, view.x, view.y, view.width, view.height, data );

	report.expect ( near.scale > box.scale * 3.5f && stock::abs ( workshop::views_animation_x ( near, 0.5f ) - x ) < 0.1f, "the wheel over the ruler zooms in, and the time under the pointer stays there" );
	report.expect ( !workshop::views_animation_inside ( near, workshop::views_animation_x ( near, 0.0f ) ), "times that no longer fit are left out" );
	shell_pointer_held ( shell, x, near.rows_top + ANIMATION_ROW * 1.5f, false, false );
	shell_pointer_held ( shell, x, near.rows_top + ANIMATION_ROW * 1.5f, true, false );
	shell_pointer_held ( shell, x, near.rows_top + ANIMATION_ROW * 1.5f, false, false );
	report.expect ( shell.animation.picked.count ( ) == 1, "a key is still picked where it is drawn" );

	for ( int32_t i = 0; i < 8; i++ )
		shell_pointer ( shell, x, view.y + 8.0f, false, false, -1.0f );

	near = workshop::views_animation_box ( shell, view.x, view.y, view.width, view.height, data );
	report.expect ( near.scale == box.scale && near.offset == 0.0f, "zoomed out again the whole clip fits" );
	workshop::shell_act ( shell, "animation_zoom from=0.4 to=0.6" );
	workshop::shell_act ( shell, "animation_zoom from=0.6 to=0.4" );
	shell_frame_at ( shell, nullptr, false );
	near = workshop::views_animation_box ( shell, view.x, view.y, view.width, view.height, data );
	report.expect ( stock::abs ( workshop::views_animation_x ( near, 0.4f ) - box.time_left ) < 0.1f && stock::abs ( workshop::views_animation_x ( near, 0.6f ) - box.time_right ) < 0.1f, "a stretch asked for by its times fills the view, and one that ends before it starts is refused" );

}

void tests::dopesheet_keys_copy_into_another_clip ( check& report ) {

	dopesheet_bench made;

	dopesheet_start ( made );

	uint64_t other = workshop::actions_id ( dopesheet_run ( made, stock::writer ( ).add ( "animation_clip_create id=@" ).natural ( made.hero ).add ( " name=Other length=2" ).get ( ) ).get ( ) );

	dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( other ).add ( " target=@" ).natural ( made.arm ).add ( " channel=angle time=0 value=0" ).get ( ) );
	dopesheet_run ( made, stock::writer ( ).add ( "animation_key_set id=@" ).natural ( made.clip ).add ( " target=@" ).natural ( made.hand ).add ( " channel=angle time=0.2 value=2 curve=bezier" ).get ( ) );
	dopesheet_run ( made, stock::writer ( ).add ( "animation_event id=@" ).natural ( made.clip ).add ( " time=0.4 name=wave" ).get ( ) );

	int32_t steps = made.bench.doc.at;
	stock::text line = stock::writer ( ).add ( "animation_keys_copy id=@" ).natural ( made.clip ).add ( " times=\"0.2 0.4\" to=1 into=@" ).natural ( other ).take ( );
	stock::text said = dopesheet_run ( made, line.get ( ) );
	animation::clip_data data;
	stock::text why;

	report.expect ( !said.starts ( "refused" ) && made.bench.doc.at == steps + 1, said.get ( ) );
	animation::clips_read ( made.bench.game, world::scenes_find ( made.bench.game, other ), data, why );

	int32_t hand = data.names.count ( ) > 1 ? animation::clips_track_find ( data, 1, CHANNELS_ANGLE ) : -1;
	int32_t event = animation::clips_track_find ( data, CLIPS_SELF, CHANNELS_EVENT );

	if ( report.expect ( data.tracks.count ( ) == 3 && hand >= 0 && event >= 0, "the other clip has the hand's track and the event beside its own" ) ) {

		report.expect ( data.tracks [ hand ].keys [ 0 ].time == 1.0f && data.tracks [ hand ].keys [ 0 ].value == 2.0f && data.tracks [ hand ].keys [ 0 ].curve == CLIPS_BEZIER, "the key keeps its value and curve" );
		report.expect ( stock::abs ( data.tracks [ event ].keys [ 0 ].time - 1.2f ) < 1.0e-5f && data.names [ static_cast < int32_t > ( data.tracks [ event ].keys [ 0 ].value ) ] == "wave", "and the event its name" );

	}

	report.expect ( dopesheet_run ( made, stock::writer ( ).add ( "animation_keys_copy id=@" ).natural ( made.clip ).add ( " times=\"0.2 0.4\" to=0.9" ).get ( ) ).starts ( "refused" ) && dopesheet_run ( made, stock::writer ( ).add ( "animation_keys_copy id=@" ).natural ( made.clip ).add ( " times=0.2 to=0 into=@" ).natural ( made.arm ).get ( ) ).starts ( "refused" ) && dopesheet_run ( made, stock::writer ( ).add ( "animation_keys_copy id=@" ).natural ( made.clip ).add ( " times=0.6 to=0" ).get ( ) ).starts ( "refused" ) && made.bench.doc.at == steps + 1, "past the end, into something that is no clip and without a key they are refused" );

}

void tests::dopesheet_tests ( suite& into ) {

	into.add ( "dopesheet_boxes_copies_and_pastes_keys", dopesheet_boxes_copies_and_pastes_keys );
	into.add ( "dopesheet_zooms_where_the_pointer_is", dopesheet_zooms_where_the_pointer_is );
	into.add ( "dopesheet_keys_copy_into_another_clip", dopesheet_keys_copy_into_another_clip );
	into.add ( "dopesheet_clip_actions_write_keys_and_undo", dopesheet_clip_actions_write_keys_and_undo );
	into.add ( "dopesheet_clips_refuse_what_they_cannot_key", dopesheet_clips_refuse_what_they_cannot_key );
	into.add ( "dopesheet_view_scrubs_and_poses_the_scene", dopesheet_view_scrubs_and_poses_the_scene );
	into.add ( "dopesheet_view_moves_curves_and_deletes_keys", dopesheet_view_moves_curves_and_deletes_keys );
	into.add ( "dopesheet_records_scene_drags_as_keys", dopesheet_records_scene_drags_as_keys );
	into.add ( "dopesheet_plays_the_clip_without_playing_the_game", dopesheet_plays_the_clip_without_playing_the_game );

}