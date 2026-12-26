# Trials

A trial plays a scene of the game by itself, presses its input and looks whether what should happen does. Run them after a change to see what it broke. A trial needs no code and no window.

## The file

Trials are `.trial` files in the game's `trials` folder. Play, Trials, Create trial (`trial_create path=trials/door.trial`) writes one for the open scene. The file is JSON:

```
{
	"scene": "scenes/hall.scene",
	"seconds": 6,
	"steps": [
		{ "at": 0.5, "act": "hold", "until": 2, "word": "move", "x": 0, "y": 1 },
		{ "at": 0.5, "until": 3, "act": "expect", "who": "Door", "field": "position.value.y", "test": "at_least", "value": 3 },
		{ "at": 0, "until": 6, "act": "expect", "who": "Player", "test": "exists", "always": true }
	]
}
```

`seconds` is how long the game plays, up to 600. The game steps through them as fast as the PC can, so most trials take far less.

| `act` | What it does |
| --- | --- |
| `hold` | holds the input action `word` from `at` until `until`, or for one tick without it. `x` and `y` say how far for an axis or a stick, and `player` whose input it is |
| `send` | sends `word` with the number `x` to [deeds](deeds.md) and to code that reads `lathe::deed_sent` |
| `expect` | looks at the entity named `who` |

`expect` has a `test`: `exists` and `gone` ask whether the entity is there, and `above`, `below`, `at_least`, `at_most`, `equal` and `not_equal` hold the number in `field` against `value`. A field with several numbers needs the part, as in `position.value.y`. `equal` takes a tiny difference for equal, and also compares texts. `value` can be the name of an option, or `true` or `false`.

Without `until`, an `expect` has to be true at `at`. With it, once at any time until then is enough, and with `always` it has to be true all that time.

A trial fails at the first `expect` that is not true, when the game stops, and when the game's code tells of a fault with `log.fault`. `"faults": true` lets those pass.

Every run starts the scene anew, as the player gets it, with the game's code, tables, tags and input. Nothing is saved, and the open scene stays as it is. The scene that is open counts as it is now, saved or not. The same trial gives the same result each time, as long as the game does not read the clock of the PC.

## In the editor

The Trials view lists the trials of the game and the steps of the selected one, with their fields at the side. The play button runs the selected trial and the one next to it runs all. A check marks a trial that held. One that failed is red, with the reason in the bar and the step it failed at in red. While trials run the editor waits.

The actions are `trial_create`, `trial_set`, `trial_step_add`, `trial_step_set`, `trial_step_remove`, `trial_read` and `trial_run`. Every change is a step to undo.

## On the command line

```
lathe try --project my_game/my_game.lathe --out build/trials.xml
```

This builds the game's code, plays every trial and prints which failed and why. It ends with 0 when all held and 1 when one failed, so a build server can stop there. `--out` also writes the results as JUnit XML, which most build servers show. A path after `try`, such as `lathe try trials/door.trial`, runs that trial alone.