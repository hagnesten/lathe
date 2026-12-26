# Cutscenes

A cutscene (`src/play/staging`) puts cameras, sounds, subtitles, motions and more on one timeline. It is an entity with a `cutscene`, and each thing that happens in it is a part: an entity directly under it with a `cut_part`. Parts are saved, copied and undone like any other entity, and a cutscene can be a [pattern](editor.md#patterns).

## Parts

| `kind` | What it does from `start` for `length` seconds |
| --- | --- |
| `camera` | Makes the camera in `target` the live one. `ease` seconds move the view there from the camera before it; 0 cuts. Of two at once the one on the higher `lane` is live |
| `sound` | Plays `file` with `value` as its volume and `speed` as its pitch. With a `sound_3d` on `target` it is heard from there and stops with the part; without one it is heard everywhere and plays to its end |
| `words` | Shows `words` as a subtitle, said by `speaker`. A key of the game's string tables is shown in the player's language, and the player's own subtitle settings count |
| `motion` | Plays the motion `words` on the 3D model in `target`, from `from`, at `speed`. An `animation_3d` follows the timeline exactly; an `animator_3d` is started, with `ease` seconds to fade in |
| `clip` | Plays the `clip_2d` in `with` on the `animator_2d` of `target`. A clip can [key any number](animation.md#keying-any-number) of any component, so this moves cameras, doors, lights and values of the game |
| `show`, `hide` | Shows or hides `target` and everything under it, then puts back how it was |
| `send` | Sends the word in `words` with `value`, once, to [deeds](deeds.md) and to code that reads `lathe::deed_sent` |
| `scene` | Plays the cutscene in `target` inside this one, from `from` at `speed` |

At the end of a part, and when the cutscene stops early, the camera's rank, the sound and what was hidden go back to what they were. What a clip moved stays where the clip left it. The events keyed in a clip are not sent from a cutscene; use a `send` part.

A camera part works through the `shot` of the camera, so when the cutscene is over the game's own camera is live again, with its own ease.

## Parts of your own

A part can carry components of the game beside its `cut_part`. Its `active` is true while the part acts, so a system that reads both does its own thing for as long, such as shaking the screen or changing the mix. A `send` part with no words does nothing else.

## The Cutscene view

**Entity > World > New cutscene** makes one and shows it in the Cutscene view (**Window > Animation > Cutscene**). The list on the left picks which cutscene of the scene is shown.

- **Add part** adds a part at the playhead, on the first line with room, acting on the selected entity. What it does, plays and says is set in the inspector.
- Drag a part along the line or to another line, and drag its ends to change when it begins and how long it lasts. It snaps to frames, the playhead and the ends of other parts; hold Shift to move it freely. Each drag is one step.
- A line under a part shows its `ease`. What stands after the cutscene's end is shaded and does not play.
- Drag in the ruler to move the playhead. The wheel zooms over the ruler and scrolls over the lines, and the middle button pans.
- Delete removes the selected part, and undo, copy and paste work as for any entity.

The picture beside the lines shows what the live camera sees at the playhead, with the ease between cameras, the clips, the motions of models with an `animation_3d`, what is hidden and the subtitle. **Play** plays it there without the game. Clips move in the scene view too, and nothing of that is saved. Sounds, sent words, characters with an `animator_3d` and 2D cameras need the game.

| Action | What it does |
| --- | --- |
| `cutscene_make` | Makes a cutscene |
| `cutscene_part_add` | Adds a part: `kind`, `target`, `file` or `words`, `start`, `length`, `lane`, `ease` |
| `cutscene_part_place` | Changes a part's start, length and line |
| `cutscene_edit`, `cutscene_time`, `cutscene_play` | Show a cutscene in the view, move its playhead and play it there |

Every other value of a cutscene or part is set with `field_set`, such as `cut_part.speaker`.

## Playing one

With `playing` on in the scene it starts with the scene. A game starts and skips one like this:

```
for ( auto [ scene ] : scenes ) {

	if ( starts )
		scene.play ( );

	if ( keys.pressed ( "skip" ) )
		scene.skip ( );

}
```

`playing` is false again when it is over. `skip` goes to the end: the words on the way are still sent and clips reach their last values, while sounds and subtitles on the way are left out. Setting `playing` to false stops it where it is. It runs on the fixed tick before anything is animated, so it rewinds and replays with the rest of the game.

## Hiding an entity

`lathe::unseen` takes what an entity draws out of every view for as long as the entity has it. Game code can add and remove it too. It acts on that entity alone; the `hide` part adds it to everything below as well. Lights keep shining and colliders stay solid.