# Films

A film is a file of moving pictures, with sound or without. A `film` component plays one, and anything that shows a picture shows it: a sprite, an upright card, a material, an interface picture.

![A cinema scene in the Game view: a lighthouse film on the screen, with the Screen entity's film in the inspector](../media/film.png)

## Playing one

Drop a film from the Content view on the scene. A double click only shows it in the File Viewer. `entity_create_film path=art/intro.film [space=2d|3d] [x= y= z=] [parent=@...]` does the same. The entity gets a `film` that plays the file and a sprite, or a card in 3D, whose picture is the same file.

| Field | What it does |
| --- | --- |
| `file` | A `.film`, `.webm`, `.mkv`, `.mp4`, `.m4v`, `.mov`, `.ivf` or `.y4m` file, a GIF, an animated WebP, KTX2 or Aseprite file, the first of a numbered row of pictures, or the [web address](#from-the-web) of a film |
| `screen` | The picture name that shows it. Empty is the name of the file. Two screens with names of their own can play the same file at different times |
| `bus` | The mixer bus its sound plays through; empty is the master |
| `time` | Seconds from its start. Set it to go to another place; the editor shows the frame there without playing |
| `length` | Seconds it runs, filled in on the first tick |
| `speed` | 0.05 to 8. The sound keeps its pitch |
| `volume` | 0 to 4 |
| `playing`, `loop` | Whether time goes on, and whether it starts over at the end |
| `ended` | On once it has reached its end, off when it plays again |

Every sprite, card or interface picture that names the file, or the screen, shows the frame of the moment. So does a [material](materials.md) whose `picture` or `glow_picture` names one, on any solid or model it is put on; a glow makes a screen that lights up. When several games run in one window, as with two players in the editor, each shows its own film at its own moment. One film on ten screens is read once.

![One lighthouse film in the Game view on a big screen, on every side of a cube and in a menu, all at the same moment](../media/film-surfaces.png)

On an entity that also has a `sound_3d`, the film is heard from where the entity is, with that component's distances, cone and volume; its `clip` stays empty. Without one it is heard the same everywhere.

```cpp
void game::cinema_skip ( lathe::query < lathe::film& > films, const lathe::input& input ) {

	for ( auto [ film ] : films )
		if ( input.pressed ( SKIP ) )
			film.time = film.length;

}
```

The time is part of the game: it moves with the ticks, is saved in snapshots, goes back when the game is rewound, and is the same on a server, which reads only the length. Pictures and sound follow it. Pictures are read ahead on a thread of their own and the frame never waits for them; when the disk is late, the last picture stays. The sound is moved when it is more than 0.12 seconds away from the picture.

## Files from other programs

WebM, MKV, MP4, M4V, MOV and IVF files play when their pictures are H.264, H.265, VP8, VP9 or AV1 (no H.264 or H.265 in IVF): 8 bits for VP8, 8, 10 or 12 bits and every way of storing color for VP9 and AV1, 8 to 14 bits in gray, 4:2:0, 4:2:2 and 4:4:4 for H.264, 8 to 12 bits in the same four for H.265, and what is clear when a second picture for it comes with each frame. Pictures of more than 8 bits are shown with 8. H.264 plays in its base, extended base, main and high profiles, whole or interlaced, with pictures kept in another order than they are shown; interlaced pictures are shown as they are, both halves woven together. H.265 plays in its main profiles and the ones with more bits or more color; of a film with several layers the first is shown. Their sound is heard when it is [Opus](play.md#opus), Vorbis or plain samples. A file with other pictures, older MPEG-4 for example, is refused by the name of what it holds; one with other sound plays silent: the File Viewer says **No sound** beside its time, with the reason when you point at it, and `film_facts` gives it too.

In these files most frames are kept as what changed since the one before, so going to another place takes the work of every frame since the last whole one. Convert to a `.film` for scenes that jump around, start at once or run backward, and keep the smaller file for ones that play from their start.

![An H.264 film of a windmill from an MP4 file in the Game view, on the wall, on a cube and in a menu, with the file in the Content view below](../media/film-mp4.png)

## From the web

`file` can be an `http://` or `https://` address of a WebM, MKV, MP4, MOV, IVF or `.film` file, or of a [playlist](#playlists). The film is found on a thread of its own: until it is, `length` is 0 and the film's time waits, while the game goes on. Then it plays as it arrives. What is ahead is fetched up to 8 MB before it is needed, going to another place asks the server for that part, and two screens with the same address share what has come. When the network is late the last picture stays and the sound falls silent, but the time goes on. A film that is not there is told under Imports in the Output view, like any film that cannot be read.

An MP4 file should have its table of contents at the start, and a WebM file its length, which most programs write; without a length the whole file has to come before it plays. So does a file whose length the server does not say, and that may have at most 64 MB.

### Playlists

A playlist cuts a film into parts of a few seconds and can offer each part in several sizes. Lathe plays both common kinds, HLS (`.m3u8`) and DASH (`.mpd`): name the address of the list as the film's `file`.

![A carousel film from a DASH playlist on the screen in the Game view, with its address in the inspector](../media/film-playlist.png)

- **Quality follows the network.** The film starts with a size that a network of 3 Mbit a second can bring. From then on Lathe measures how fast the parts come and changes at the border between two parts: up when the next size needs less than 60% of the speed, down when its own needs more than 80%. The picture keeps the size of the largest, so nothing on the screen moves. `lathe film` and `film_convert` always take the best one, and stop with a reason when a part does not come.
- **Going to another place** fetches only the part it is in. Two parts are fetched ahead.
- **A part that does not come** leaves the last picture standing and is asked for again every two seconds; the film goes on with the next one.
- **What a list may say:** HLS with parts in MP4 form, as files or as places in one file, and with breaks where the times start again. DASH with numbered, timed or listed parts, with an index in MP4 or WebM, and with several periods one after another. Sound may be a list of its own.

The parts hold what [other files](#files-from-other-programs) do: H.264, H.265, VP8, VP9 or AV1 pictures and Opus, Vorbis or plain sound. When a list offers other kinds beside these, those are passed over. Live streams, locked parts and parts in MPEG-TS form are refused with the reason. A film whose frames are not evenly spaced is shown at an even rate, taken from its first part.

## Before the first scene

A shipped game can show films before it starts: a maker's name, a logo, a warning. Add them under **Intro films** in Settings > Project, with Browse or by typing the path. They play one after another in the middle of a black window, with their sound, and the game's first tick waits for the last one. Any key, button or click goes on to the next; untick the box beside a film to have it play to its end. **Play** under the list plays the scene with them, as `play_start intro=true` does.

![The Project page of the settings at Intro films, with one film, Browse buttons and Play](../media/film-intro.png)

| Command | Does |
| --- | --- |
| `intro_list` | Lists them in order |
| `intro_set path=art/logo.film [hold=true] [at=1]` | Adds one, or changes the one in the place `at`; `hold` plays it to its end |
| `intro_drop at=1` | Takes one out; the file stays |

The project file and the shipped `.game` file keep each as a line, `intro "art/logo.film"` or `intro "art/logo.film" hold`, up to 16. They ship in the game's pack whether or not a scene uses them, and a film that cannot be read stops the ship. A server has none, and neither does a game that is started to join, host or watch a match.

## Making one

`.film` is Lathe's own format. Each frame is packed by itself, so going to any place takes one frame's work, and it keeps what is clear in the picture. **Game > Content > Convert to a film** or `film_convert path=shots/wave_0001.png` makes one in the background; the status bar says how far it is, and `film_stop` stops it. What stood under the name before stays until the new one is whole.

![Three birds from one film with a clear background over a meadow, and the numbered pictures it was made from](../media/film-clear.png)

The bird is 24 numbered PNG files made into one film, clear around the bird; each of the three sprites plays it from another time.

| Argument | What it does |
| --- | --- |
| `path` | Any film from the table above, the first of a numbered row such as `wave_0001.png`, or a web address, which needs `to` as well |
| `to` | The `.film` to write; the same name beside it when left out |
| `sound` | A sound file to put in it in place of its own |
| `quality` | 1 to 100, 80 when left out |
| `width`, `height` | Another size; one of them alone keeps the shape |
| `rate` | Frames a second. Files keep their own; pictures play at 24 |
| `sharp` | Keeps color at full size, for text and flat art; without it color is kept at half the width and height |
| `tiled` | Also keeps smaller sizes, and plays by reading only what is seen; see below |
| `silent` | Leaves the sound out |

`lathe film <from> [to.film] [--sound file] [--quality 80] [--size WxH] [--rate n] [--sharp] [--tiled] [--silent]` does it from a terminal. `film_facts path=...` tells the size, frames, rate, length and sound of any film, and why it is silent when its sound cannot be read.

`.y4m` files are read with 8, 10 or 12 bits, in 4:2:0, 4:2:2, 4:4:4, 4:4:4 with alpha and gray. Most video programs write them. A frame that is the same as the one before is stored once.

## Very large films

A film made with `tiled=true` keeps, beside its full size, one of half that, a quarter and so on down to 256 pixels. While it plays, Lathe looks at how large the film is on the screen and which part of it is inside the view, and reads and unpacks only the tiles of that part, at the size that is needed. A film of 7680 by 4320 pixels on a wall that is 800 pixels wide on the screen costs what one of 960 by 540 does, and standing right in front of it costs the tiles in front of you. It takes about a third more room on the disk.

![The File Viewer on a tiled film of 7680 by 4320 pixels](../media/film-tiled.png)

Sprites and upright cards are looked at exactly; on other shapes the whole film is read, at the size of the view. Tiles just outside the view are read too, so slow moves stay sharp. After a fast one the new part is soft for a few frames until its tiles are there. At most 8192 pixels of a side are shown at once; larger films, up to 16384 a side, show their next smaller size from near by.

## The file

A `.film` file starts with a head of 64 bytes, then the frames, the sound as a WAV file, and an index with the place and size of each frame. Frames are made of tiles of 256 by 256 pixels that are unpacked at the same time on several threads. Each tile goes through an integer transform of 8 by 8 pixels, whose numbers are rounded by the quality and then packed with rANS. The arithmetic is whole numbers only, so every machine shows the same pixels.

A tiled film gives each frame a table with the size of every tile, the smallest size of the picture first, and its index also tells how long that table is.

Films of every kind ship as they are, and [checks](importing.md#checks) read four frames of each.