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