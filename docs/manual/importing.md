# Importing 2D files

![The editor after laying out a Tiled level of a meadow with beehives, a beekeeper from a Photoshop file and a flying bee from an Aseprite file, the bee's sprite sheet and flipbook in the inspector](../media/importing.png)

Lathe reads the files of the common 2D tools itself, with its own readers: Aseprite sprites, Photoshop documents, Tiled maps and LDtk projects. They come into a game like any other file ([editor.md](editor.md#importing-files)): dragged onto the editor, picked with Import, or named to `content_import`, and each gets an asset file with a permanent id.

The scene in the picture above was laid out with three actions: `entity_create_map path=art/apiary.tmx pixels=64`, `entity_create_layers path=art/keeper.psd pixels=130` and `entity_create_sheet path=art/bee.aseprite clip=fly pixels=32`. `entity_front` then brought the keeper and the bee in front of the hills.

## Import settings

![The heart picture picked in the Content view, and its import settings in the inspector: its own largest side of 64, a fill for clear pixels from its folder, and a preset to apply](../media/import-settings.png)

A picture, sound, model or font picked in the Content view shows its import settings in the inspector. They change what the game loads. The file itself is never written to.

| Kind | Setting | Values | Does |
| --- | --- | --- | --- |
| Picture | `largest` | `full`, `32` to `4096` | Brings the longest side down to this many pixels, averaging in linear light. Smaller pictures stay as they are |
| Picture | `edges` | `no`, `yes` | Gives fully clear pixels the color of the nearest visible one, so no dark rim shows when the picture is drawn scaled |
| Picture | `heights` | `no`, `1` to `64` | Makes a normal map of a gray picture of heights, for the `normals` of a sprite or the `bumps` of a material. The number is how many pixels white stands above black. 16-bit and floating-point heights keep their fine steps, and clear pixels are no cliff |
| Picture | `green` | `no`, `yes` | Turns the green channel over, for normal maps made for the other direction |
| Picture | `color` | `file`, `srgb`, `linear` | What the numbers in the file mean where they are shown as colors: sRGB, as in nearly every picture, or light itself, as some renderers write. `file` goes by what the file says. Bumps, finishes and other pictures of numbers are read as they are either way |
| Picture | `mips` | `even`, `sharp`, `none` | How the smaller copies are made that materials and models show from farther away: averages, averages with their contrast raised again, for bricks, cloth and lettering that would blur, or no copies, for pixel art and pictures of codes |
| Picture | `filter` | `smooth`, `pixels` | What a solid or a material shows up close, where one pixel of the picture covers many of the screen: colors that run into each other, or pixels with hard edges, for pixel art. A material goes by its color picture |
| Picture | `group` | `world`, `character`, `weapon`, `effect` | What the picture is for in a 3D scene, so that a [quality level](play.md#quality-levels) can make the pictures of one kind smaller |
| Sound | `channels` | `all`, `one` | Mixes the channels into one |
| Sound | `rate` | `full`, `8000` to `48000` | Lowers the sample rate |
| Sound | `level` | `no`, `yes` | Raises or lowers the sound so its loudest sample is 1 dB below the top |
| Sound | `loop` | `file`, `none`, `whole` | Keeps the loop the file has, leaves it out, or loops all of it |
| Sound | `keep` | `exact`, `packed`, `vorbis`, `opus` | How the sound is kept: every 16-bit sample, ADPCM at 4 bits a sample, Vorbis or Opus |
| Sound | `quality` | `middle`, `low`, `high`, `highest` | How close to the original Vorbis or Opus stays. In stereo, about 160, 100, 200 and 240 kbit a second as Vorbis, and 96, 64, 128 and 192 as Opus |
| Model | `scale` | `1`, `0.001` to `1000` | Times the size in the file, for files made in millimeters, inches or feet |
| Model | `up` | `file`, `x`, `z` | The axis that points up in the file. It is turned to Y |
| Model | `origin` | `file`, `center`, `base` | Puts the model's zero where the file has it, in its middle, or in the middle of its base |
| Model | `normals` | `file`, `flat`, `30` to `180` | Makes new normals: flat faces, or smooth across edges bent by at most this many degrees |
| Model | `over` | `no`, `yes` | Turns the faces over, for a model that shows its inside |
| Model | `clips` | `yes`, `no` | Keeps the animations in the file or leaves them out |
| Model | `join` | `no`, `yes` | Makes one mesh of those with the same material that no animation moves apart, so they are drawn together. Code can then no longer move them one by one |
| Model | `round` | `no`, `1`, `2`, `3` | Splits every face of the file in four and eases its corners, one to three times, for a coarse shape made to be smoothed. It works on the four-sided and larger faces the file has, and takes joints, blend shapes and picture coordinates along. An open edge stays an edge, the corners of a flat sheet stay in place, and points at the same place count as one |
| Model | `triangles` | `all`, `75` to `2` | Keeps this percentage of the triangles. Those whose loss shows least go first, judged by shape, normals, picture coordinates and joints. Open edges, the lines between meshes and what a blend shape moves are held, so a model made mostly of those keeps more |
| Model | `flakes` | `no`, `yes` | Splits a very dense model into [small groups of triangles](play.md#very-dense-models), each drawn as finely as it shows. For models without bones |
| Model | `far` | `no`, `small`, `large` | Far away, draws [one flat picture](play.md#pictures-of-far-models) in place of the triangles, for trees, props and houses seen in great numbers |
| Model | `keep_faces` | `no`, `yes` | Keeps which triangles make up each face of the file, so an FBX or USD file written from the model has its four-sided and larger faces again |
| Font | `letters` | `all`, `game`, `english`, `western`, `latin`, `european`, `typed` | Which characters the game loads. `game` is English and [what the game's languages use](#fonts-for-the-games-languages); `english` is the letters, digits and signs of English with its dashes and quotes; `western` adds the accents, signs and currencies of western Europe, `latin` every other Latin letter, Vietnamese included, and `european` Greek and Cyrillic; `typed` is only the ones below |
| Font | `also` | Any text | Characters to keep besides those, typed one after another |
| Font | `style` | Any text | Which [style](#styles-of-variable-fonts-and-collections) of a variable font or a collection the game loads, by name or as values such as `wght=650` |

![A vault of blocks painted with pictures of 16 by 16 pixels, every pixel with hard edges, beside the import settings of the chest's picture](../media/pixel-pictures.png)

`exact` suits short sounds. `packed` takes a quarter of the space and very little work to play, with a faint hiss that follows loud sounds. `vorbis` and `opus` are the smallest and suit music and speech. They come out about as large as each other for the same sound. By measurement `opus` keeps speech, drums and claps closer and `vorbis` long plucked and ringing notes. `opus` is always played at 48,000 samples a second, and spends more on busy sounds than on simple ones: plain speech can take half the numbers above and dense music half as much again. Music streams from the file in all four, and a loop stays on its exact samples. A file with no setting is used as it is, so an Ogg Vorbis, Opus, MP3 or FLAC file needs none of this; packing an Ogg Vorbis, Opus or MP3 file again loses a little more.

Aseprite, GIF, Photoshop, and moving WebP and KTX2 files are used as they are.

![One coarse mug as its file has it, then with Round the shape at 1, 2 and 3](../media/rounded-mugs.png)

A font cut down to its characters keeps their shapes, widths and kerning, the space, the box for a character it lacks, and every ligature and other form its layout tables can make of them. Hinting and signatures, which Lathe does not use, are left out. A font for thousands of Chinese or Japanese characters that a title uses ten of becomes a few kilobytes. A letter that is not kept shows as the box.

### Styles of variable fonts and collections

A variable font holds many weights, widths or slants in one file, and a collection (`.ttc`, `.otc`) holds several fonts. `style` picks one: the name of a style in the file, such as `Bold` or `Semi Bold Italic`, the name of a font in the collection, or values of the font's axes, such as `wght=650 wdth=80`. A name and values can be combined, and a value past an axis's end stops at it. The letters, their widths, the line height and the kerning all follow, and what a game loads is an ordinary font of that one style. Without `style` a variable font shows its standard style, which for some families is a thin one, and a collection its first font.

Two weights of one file in one game are two copies of the file, each with its own `style`. A style the font does not have is named under Damaged files in the [file checks](#checks), with the ones it does have, and the font's standard style is used.

TrueType outlines and PostScript ones (CFF2) both vary. A Type 1 font is not read, and Lathe says so. The places of loose accents and changes of letter forms at heavy weights are those of the standard style.

Fonts with letters in color draw in color, emoji fonts included:

| Kind | Read |
| --- | --- |
| `COLR` version 0 | Letters made of flat layers (Twemoji, Bungee Color, Segoe UI Emoji) |
| `COLR` version 1 | Linear, radial and sweep gradients, transforms and letters inside letters (newer Noto Color Emoji) |
| `CBDT`, `sbix` | Letters that are PNG pictures (Noto Color Emoji, Apple Color Emoji); the next larger size in the font is scaled down |

A color that a font leaves to the text takes the text's color; the text's alpha fades every letter. The first palette of a font is used. Mixing modes that change colors, such as multiply, draw one layer over the other. Drawings kept as SVG inside a font are not read; such fonts show their plain outlines. A shipped game's `letters` cut color fonts like others, with the layers and pictures of the letters that stay. A symbol followed by the emoji sign (U+FE0F) takes its color form from the computer's emoji font when the game's own font has none (`src/fonts/file/tints`, `src/ink/letters`).

Web fonts (`.woff`, `.woff2`) are used like the fonts they were packed from, `style` and `letters` included: Lathe unpacks them as they load (`src/fonts/web`, `src/stock/codecs/brotli`), and a shipped game holds the unpacked font.

### Fonts for the game's languages

With `letters` on `game`, a font holds English, every character of the game's [string tables](interface.md#languages) with its capital and small form, and the digits, month names and signs each language writes numbers and dates with (`src/content/cooking/spelling`). A new language or a changed text brings its letters in by itself, in the running game too, and a shipped game holds only these. Two fonts of 14.8 MB for a game in English, Arabic, German, Japanese and Polish come to 1.4 MB.

Text from elsewhere is not in the tables: names that players type, or words the code writes itself in another alphabet. Add those characters with `also`, or pick a larger set. A game without string tables keeps the whole font.

![The Output view on Checks: the Japanese texts of a harbor game use 44 characters that no font of its style sheet has](../media/font-characters.png)

A model's settings reach everything in it: its skeleton, skins, animations and morph targets move with its points, and its joints keep a scale of 1. A body file or ragdoll file made before a change to the scale, the up axis or the origin has to be made again.

A setting comes from the file, else from the nearest folder above it that sets it, else it is the first value in the table. The second page in the inspector sets the folder's defaults, which reach files added later too. Bright names are set right here; the arrow beside one goes back to what the folder says. A folder's defaults are in a file named `import.defaults`:

```
lathe defaults 1
picture largest "1024"
sound channels "one"
```

A preset keeps every setting of a file or folder under a name, and is saved with the project.

A sound's `.asset` file also keeps where it is cut, its fades and its loop, set in the Wave view ([sound.md](sound.md#the-wave-view)).

A change shows at once in the scene, the Content view and a running game. A sound already playing ends as it was, and one placed in the scene starts again with the new settings. A shipped game's pack holds the finished files.

| Action | Does |
| --- | --- |
| `import_settings files=paths [kind=picture\|sound\|model\|font]` | Lists the settings, one per line as name, value and the file or folder that gives it |
| `import_activity` | Lists what imports did since the project opened, with times and sizes |
| `import_set files=paths name=... [value=...] [kind=...]` | Sets one. Without a value the folder's counts again. For a folder it sets the default, and `kind` says for what |
| `import_preset_save files=path name=... [kind=...]` | Keeps the settings of one file or folder as a preset |
| `import_preset_apply files=paths name=... [kind=...]` | Gives files, or folders as their defaults, a preset's settings |
| `import_preset_delete kind=... name=...` | Deletes a preset |

Files are named from the game's folder and split by `|`.

### Rules by name

![The Inspector on the page of a folder: its settings, and below them six rules, each a file name with what to do](../media/import-rules.png)

The page of a folder ends with its rules. A rule is a file name, with `*` for any letters and `?` for one, and what to do with files called that:

| Rule | Does |
| --- | --- |
| `SM_*` rename `*` | Gives the file another name when it is imported. Each `*` of the new name is what a star of the old one found, and the ending stays: `SM_Rock.fbx` becomes `Rock.fbx` |
| `*.psd` folder `source` | Puts the file in a folder below the one it was going to, made when it is not there |
| `*_n.*` label `normals` | Gives it a [label](editor.md#searching-labels-and-saved-searches) |
| `*.tmp` skip | Leaves it out |
| `*_n.*` green `yes` | Gives it an import setting. This one counts for every file in the folder at once, whether it was imported before or after the rule |

Rules count for the folders inside too. When two rename or file the same file, or give it the same setting, the one in the nearest folder counts, and in one folder the last. A setting picked for the file itself comes before all rules.

A picture that a model in the same import names, or any other file one of them names, keeps its name and place, so nothing imported loses its parts. Files already in the game are never renamed.

Rules are kept in `import.rules` in the folder. The actions are `import_rules`, `import_rule` and `import_rule_drop`, and `edit_undo` takes a change back. A rule file that cannot be read stops imports into its folder with the line that is wrong.

### The cache

A picture or sound with settings is made once and kept in `.lathe/cache` in the game's folder, under a name taken from the hash of what the file holds and its settings. Moving or copying a file, or going back to earlier settings, makes nothing again. A damaged file in the cache is made again. The folder has its own `.gitignore`, can be deleted at any time, and is cut back to 4 GB when a project opens, oldest files first. Models are not kept there: their settings are applied each time one loads.

A team can share what imports make. Set **Shared cache** in the project's settings (`cache "//server/lathe"` in the project file) to a folder every PC reaches: what one PC makes goes there too, and the others take it from there instead of making it. When the folder cannot be reached the editor goes on without it and looks again after half a minute. Lathe never deletes anything in it.

A cache server does the same without a shared folder, and keeps to a size:

```
lathe cache --folder D:\imports --public --room 200 --word harbor
```

It runs until it is closed (Ctrl+C) and drops the files nobody asked for the longest when they pass `--room` gigabytes (100 without it). Without `--public` only its own PC reaches it. Set the project's **Shared cache** to `lathe://10.0.0.5` or `lathe://build-pc`, the server's address or name, with `:` and the port when `--port` gave it another than 47815. Each PC keeps the word itself: set it once under **Cache word** or with `cache_word word=harbor` (it goes into `.lathe/cache-word`, which stays out of version control), or give it in the `LATHE_CACHE_WORD` variable, as a build machine does. The word itself is never sent; what is shared is not hidden from others on the same network. A server that is away or says no costs one short wait, and is asked again after half a minute. `cache_status` says whether it answers and what it holds. Its folder is laid out like a shared cache folder, so either can take the other's place.

![The project's settings at Shared files, with a cache server's address, the field for its word and the vault's folder](../media/shared-cache.png)

The same file with the same settings always makes the same bytes, and the same files the same pack.

The Output view's **Imports** lists what each file with settings took: made, from the cache or from the shared cache, with the time and the sizes, or that it failed, with the reason. A CAD file (STEP, IGES or IFC) is listed there too when it holds open sheets, faces that could not be built or cuts that could not be made, with how many of each: a sheet has no volume of its own, so a volume worked out from the model can differ from the one in the CAD program. `import_activity` gives the same list.

![The Output view on Imports: eight pictures, three of them made, four from the cache and one failed because its file ends too early, each with its time and its sizes](../media/imports.png)

## Importing changed files again

When the picture, model or sound you imported has changed where it came from, right-click the game's file in the Content view and choose Import again, or run `content_again [files=paths] [clash=stop]`. The new one takes the old one's place: its id, its import settings and every use in scenes stay, and nothing named `hero 2.png` appears. Game > Content > Import again looks at every file that was imported and takes those whose source changed.

| Case | What happens |
| --- | --- |
| The file was moved or renamed in the game | It is found by its id and updated where it is now |
| A model or a map names other files | Its material file, pictures and tilesets are brought up to date with it, and new ones it names now come in |
| The file was changed in the game too | It is left alone and named. `clash=keep` keeps it and does not ask again until the source changes once more. `clash=take` takes the new one and puts yours in `.lathe/replaced` |
| The file came with a Unity project, a `.unitypackage`, a `.parcel` or a MaterialX file | That is imported again as a whole, joined as [Importing a project again](#importing-a-project-again) says |
| The source is gone, or is not known on this PC | A message says so and nothing is changed |

Where each file came from is kept in `.lathe/brought/origins` on your PC, never in the `.asset` file, so no path of yours reaches the game or your team. Files imported before Lathe remembered are not known; put the new file over the old one in the game's folder instead, which works just as well. New files that appear in a folder you imported are not picked up by this; import them once.

## Large files outside version control

Git slows down when it holds every version of every large file. A vault keeps such files in a folder of its own, a shared one or a disk of yours, under a name made from what they hold. Set it on the Project page of the settings (**Vault**), or with `project_set field=vault value=//server/kite-vault`. Lathe never deletes anything in it.

**Keep there** in a file's inspector puts it in the vault. The file's `.asset` file remembers the version by its SHA-256 sum, and a line in `.gitignore` leaves the file itself out. Commit both. A file that Git already holds has to be taken out of it once with `git rm --cached`.

Everyone else gets the `.asset` file with the next pull, and the editor brings the file in the background when the project opens or the `.asset` file changes. A file you changed yourself is never taken away by that: the inspector says **Changed on this PC**, and **Put** keeps the new version. When both of you changed it, it says so, and Get or Put decides. A file of yours that Get replaces stays in `.lathe/replaced`. To take a kept file out of the game, delete its `.asset` file as well; the vault brings it back otherwise.

![A picture picked in the Content view, whose inspector says it is kept in the vault](../media/vault.png)

A vault can also be read from the web: a build server or a guest needs only `https://files.example.com/kite-vault`, any web server that gives out the same folder. Each file is checked against its sum when it arrives. Pictures, models, sounds, fonts and the other files that have an `.asset` file can be kept in a vault.

| Command | What it does |
| --- | --- |
| `vault_put [files=art/city.glb]` | Puts files or folders in the vault; with none named, every kept file that changed |
| `vault_get [files=art/city.glb]` | Brings what is missing or outdated; a named file also when you changed it |
| `vault_status` | Lists each kept file as here, missing, outdated, changed or clash |
| `vault_stop` | Stops either |

## Editing a file in another program

**Edit** in the inspector of a model, picture or sound opens it in the program picked for its kind on the Editor page of the settings, or in the one the system uses for it. What is saved there comes back into the scene by itself, also while the game plays.

With [Kiln](https://github.com/hagnesten/kiln) or Blender picked for models, Edit opens the model there. Save a `.kiln` or `.blend` file that lies in the game's folder, or export over the file a model came from, and every scene that has it changes. A shipped game started with `--follow` takes the same file in ([ship.md](ship.md#changing-files-while-a-shipped-game-runs)). 3ds Max and Maya work the same way through glTF, FBX or USD: Lathe does not read `.max` or `.ma` files.

| Command | What it does |
| --- | --- |
| `program_set kind=models path=C:/tools/Kiln.exe` | Picks the program for models, pictures or sounds; without a path, the system's own |
| `content_edit file=art/lamp.glb` | Opens the file in it |

## Blender and Kiln files

A `.blend` or `.kiln` file in the game's folder is a model like any other, with the same import settings. Lathe has Blender or Kiln turn it into glTF in the background, without a window, and keeps the result in the project's cache.

![A kettle and three jars from a .blend file and a ring from a .kiln file in the Game view, with the .blend file's import settings in the inspector](../media/blend-model.png)

- **Which program:** the one picked as Edit models in on the Editor page if it is the right one, else one on the system's `PATH`. On Windows, Blender is also found in its usual folder. On Linux only `PATH` is looked at, so a program kept anywhere else has to be picked or added to it.
- **How often:** once for each version of a file. The program runs again only when the file changes, so textures and linked files outside a `.blend` are taken in again when the `.blend` itself is saved.
- **Who needs it:** only a computer that meets a new version of the file. With a [shared cache](#the-cache) one computer does it for the whole team, and shipped games hold the finished model.

From Blender come the meshes of the open scene with their modifiers applied, materials, armatures, shape keys, animations, lights and cameras. Curves come as meshes. Other modifiers are left off a mesh that has shape keys, and objects hidden from renders stay out. Scripts inside the file are not run.

Kiln writes a model in the units its project uses. If those are not meters, set the scale in the import settings.

If the program is missing or refuses the file, the model shows why. It has ten minutes for one file.

## Kinds of files of your own

A file in a form of the game's own is brought in by a function in the game's code, and is then a picture, model, sound or data file like the ones below ([scripting.md](scripting.md#importers)).

![Two houses in the Game view from .hut files, a kind the game's own code reads, one with its import settings in the inspector](../media/own-kind.png)

The houses are text files of a few lines, `.hut`, that a function in the game's module turns into models.

## Checks

Pick **Checks** in the Output view and press the check mark beside it to look through every file of the game. It runs beside your work and lists each file with what is wrong and the check that found it; a double click shows the file in the Content view. A second look opens only what changed.

| Check | Finds | At first |
| --- | --- | --- |
| Missing files (`missing`) | A scene, map, model or code that names a file that is not there | Say so |
| Damaged files (`unreadable`) | A picture, model, sound, captions file, film, font, map, table or light profile that does not open, and why | Say so |
| Capital letters (`letters`) | A file named with other capital letters than its own; Windows finds it, Linux does not | Say so |
| Copies (`copies`) | Two files of one kind that hold the same bytes | Off |
| Use of parts (`parts`) | A file outside a [part of the game](ship.md#parts) that uses one inside it, which a player may not have | Say so |
| Game's checks (`own`) | Whatever the [checks in the game's code](scripting.md#checks-of-your-own) say is wrong | Say so |
| Characters (`characters`) | A language whose texts use characters that no font of the style sheet has, and which ones | Say so |

Under File checks in the project's settings each is off, says so, or stops a ship. Shipping then looks at the files the game leads to first, and refuses with the list when one is wrong. The project file keeps what you changed as `check missing stop`. `content_check` gives the same list to scripts.

![The Output view on Checks: a missing picture, and two mistakes in a table that a check in the game's code found](../media/file-checks.png)

## Common pictures

PNG, JPEG, TGA, BMP, GIF, WebP, Photoshop, OpenEXR, Radiance HDR, DDS, KTX and Basis files work wherever a picture does, each read by Lathe's own code. EXR and HDR files hold linear light and are shown in the same colors as the others.

![Ten vases in the Game view, each from a file of another kind: PNG, JPEG, TGA, BMP and WebP above, EXR, HDR, GIF, PSD and DDS below, with the files in the Content view](../media/common-pictures.png)

## JPEG

`.jpg` and `.jpeg` files are read in baseline and progressive form, packed by Huffman or arithmetic codes, in gray, YCbCr, RGB and four inks (CMYK and YCCK), with any chroma sampling and with restart markers. Chroma stored at a lower resolution is blended between its samples. A picture turned by the camera's orientation tag loads the way up it was taken.

Files of 12 bits, and lossless ones (the kind of 1992, which scanners, cameras and medical programs write) of 2 to 16 bits, are read too; what holds more than 8 bits becomes a 16-bit picture. JPEG-LS and the hierarchical kind are refused. So is a file that ends early, so a file still being saved does not replace the picture on screen.

## GIF

A `.gif` is read whole: every frame with its own time, its place on the canvas, its palette or the shared one, interlaced rows, the clear color, and what happens to a frame when its time is up (left, cleared or put back). It becomes a sheet with one clip named `all`, the way an Aseprite file does ([the sheet](#the-sheet)), so double clicking it in the Content view makes an animated sprite, and `entity_create_sheet`, `sheet_clips` and `flipbook_clip` take it. A frame said to last less than 20 ms lasts 100 ms, as in web browsers.

## WebP

`.webp` files are read lossy and lossless, with alpha stored either way. `entity_create_sheet` makes an animated one a sheet with one clip named `all`, as it does a GIF, with its frames laid over each other or replacing what is under them, as the file says. Color profiles and camera tags in the file are not used.

## SVG

An `.svg` drawing works wherever a picture does. A sprite, a skin or a ribbon that shows one is drawn again as it gets larger on screen, up to 4096 pixels on its longer side, so its edges stay sharp when the camera comes close; until the new size is ready the last one is stretched. It is blended smoothly even when the sprite is set to crisp pixels. A shipped game keeps the file itself. Elsewhere, such as on a solid or in a sky, it is drawn once at the size the file gives.

![A meadow at dusk drawn only from SVG files, the near balloon as sharp as the far one](../media/svg.png)

| Part | Read |
| --- | --- |
| Shapes | `path` with every command, `rect`, `circle`, `ellipse`, `line`, `polyline`, `polygon`, `g`, `use`, `symbol`, nested `svg` |
| Paint | colors by name, `#`, `rgb` and `hsl`; linear and radial gradients with their transforms, spreads and inherited stops; patterns; opacity of fills, lines, shapes and groups; both fill rules |
| Lines | width, joins, caps, miter limit and dashes |
| Clips and masks | `clipPath` with any of the shapes; `mask` by brightness or by alpha |
| Pictures | `image` with a PNG, JPEG or any other picture kept inside the file, and `image-rendering: pixelated` |
| Arrows | `marker` at the start, the corners and the end of a line, turned along it |
| Filters | Blur, drop shadow, offset, flood, color matrix, component transfer, blend, composite, merge and morphology, in screen colors or linear light |
| Mixing | `mix-blend-mode` with all 16 modes |
| Styles | attributes, `style`, and `<style>` rules for a kind, a class or an id |

Text is left out, because its font would differ from computer to computer; turn text into paths before saving. Left out too are pictures that lie beside the file, other filter steps such as turbulence and lighting, and styles for nested names. The rest of the drawing is drawn. Large blurs take time: a drawing of 4000 by 3200 pixels with a soft shadow over all of it takes several seconds in the background, during which its smaller size shows (`src/ink`).

## HDR and OpenEXR

Radiance `.hdr` and OpenEXR `.exr` files hold light rather than screen colors, and a sky keeps their full range. Where a picture is drawn as screen colors, on a sprite or as a thumbnail, light is turned to sRGB and anything above 1 is cut to white.

| Part of an EXR | Read |
| --- | --- |
| Storage | Scan lines and tiles, one part or several; the first part that is not deep |
| Numbers | 16-bit half, 32-bit float and 32-bit whole numbers |
| Packing | None, RLE, ZIPS, ZIP, PIZ, PXR24, B44 and B44A, DWAA and DWAB |
| Channels | R, G, B and A, or Y and A. Y with RY and BY, color kept apart from luminance and often at half the size, becomes red, green and blue by the file's own primaries. With none of these at the top level, the first layer that has them. Otherwise the first channel, as gray |
| Windows | The picture is the display window: a wider render is cut to it, and a smaller one is clear around its edges |

Deep parts and the packings of 2025 and later, HTJ2K and ZSTD, are not read; save such a file with DWAA or ZIP. Of a tiled file with smaller levels, the full size is read.

## TIFF, IFF, PCX and PICT

![One picture of five pots from four files in the Game view, a TIFF, an IFF, a PCX and a PICT, each with a glaze of its own, and the PICT file's settings in the Inspector](../media/older-pictures.png)

These are read anywhere a picture is.

| | Read |
| --- | --- |
| TIFF (`.tif`, `.tiff`) | 1 to 32 bits a sample, and 16, 24, 32 and 64-bit floats; gray, RGB, palette, CMYK, YCbCr and, at 8 and 16 bits, Lab, with alpha; strips or tiles, channels together or apart; LZW, Deflate, PackBits, JPEG and fax packing (modified Huffman, Group 3 and Group 4); either byte order, and BigTIFF. The first page is used |
| IFF (`.iff`, `.ilbm`, `.lbm`) | Amiga and Deluxe Paint pictures of 1 to 8, 24 and 32 planes, half-bright and hold-and-modify, with a mask or a clear color |
| PCX (`.pcx`) | 1 to 8 bits with a palette, and 24 and 32-bit color |
| PICT (`.pict`, `.pct`, `.pic`) | The pictures inside the drawing, in 1 to 8, 16 and 32 bits or packed by QuickTime, its words, and its lines, boxes, ovals, arcs, polygons and regions with their patterns, colors and clip. A drawing without a picture opens at one pixel a point |

QuickTime packed pictures into PICT files in many ways. Read are JPEG, PNG, plain pixels (`raw `), Animation (`rle `, but not in one bit), Photoshop's planes (`8BPS`), Video (`rpza`), Graphics (`smc `) and Cinepak (`cvid`); a picture packed in another way, or with a matte or mask, is left out. The words such a file holds for programs without QuickTime are not drawn over the picture.

A PICT file names its fonts and does not hold them, so words are drawn with a plain line font of Lathe's own, which looks the same on every PC. Their place, size, color, style and stretch are those of the file, and Monaco and Courier keep all letters equally wide, but lines come out somewhat longer or shorter than in the Mac's fonts. The Mac's Western letters are drawn; Japanese, Chinese and other scripts are left as boxes.

![A page of words from a PICT file in the Game view, in many sizes and styles, with accents and signs](../media/pict-words.png)

Four-ink pictures, JPEG and TIFF, take their colors from the ICC profile in the file, for paper that looks white on screen. Without a profile the inks are mixed plainly, so the colors are close but not exact. Profiles of RGB pictures are not used: their numbers are taken as sRGB.

## DDS, KTX and Basis

`.dds` and `.ktx2` files hold textures already packed for a graphics card. They can be named anywhere a picture is.

| Part | Read |
| --- | --- |
| Blocks | BC1 to BC7; in KTX2 also ETC2 with EAC, ASTC in every flat block size, for screen colors and for light, and Basis Universal's ETC1S and UASTC |
| Plain pixels | 1 to 4 channels of 8, 16 or 32 bits, 16-bit half floats, 10:10:10:2, 11:11:10 floats and shared-exponent colors; in DDS also any 16, 24 or 32 bits a pixel laid out by masks |
| Packing | Zstandard and zlib, in KTX2 |
| Direction | A KTX2 file that says its first row is the bottom one is turned over |

Only the full-size level is read; of an array, a cube or a volume, the first picture. BC5 and the two-channel EAC blocks hold normal maps, so their blue is worked out from red and green; so do Basis files marked as two channels. Textures packed as PVRTC, ATC or FXT1 are not read.

Three older kinds work the same way:

| File | Read |
| --- | --- |
| `.ktx`, version 1 | Plain pixels, 16-bit colors such as 5:6:5, gray with or without alpha, half and full floats, and BC, ETC1, ETC2, EAC and ASTC blocks, in either byte order |
| `.basis`, Basis Universal's own | ETC1S and UASTC, with alpha; a video in one is a moving picture like a moving KTX2 file |
| `.dds` with a palette | 16 and 256 colors, and 256 colors with a separate alpha |

These three were tried only on files our own checks write (`src/image/ktx_older`, `src/image/basis_files`); none written by another program was available.

A KTX2 file that holds an animation, an array whose file says how long its frames last (`KTXanimData`), is a moving picture in any of these forms, Basis Universal's video among them, where a frame stores only what changed. It becomes a sheet with one clip named `all`, as a GIF does: double click it in the Content view, or run `entity_create_sheet`. A `film` can play it too. The frames are unpacked when the picture loads, 4 bytes a pixel, so it saves room on disk but not in memory; up to 4096 frames and 512 MB of pixels are read. How often the file says to repeat is not used: a clip loops until its flipbook is told not to.

![A paper boat from a moving KTX2 file on a scene, with its flipbook in the inspector and the file in the Content view](../media/moving-basis.png)

## Aseprite

`.ase` and `.aseprite` files are pictures. Anything that takes a picture, a `sprite_2d`, a `tile_map_2d`, a `sprite_3d` or particles, can name one, and the Content view shows it as a tile like a PNG.

### What is read

| Part | Read |
| --- | --- |
| Color | RGBA, grayscale and indexed sprites; the palette chunk, and the two old palette chunks when there is no new one (the six-bit one stretched to eight bits); the transparent index is clear on every layer but the background |
| Frames | Every frame with its own duration in milliseconds |
| Layers | Names, visibility, opacity, groups at any depth, reference layers (left out), background layers, and all 19 of Aseprite's blend modes: normal, multiply, screen, overlay, darken, lighten, color dodge, color burn, hard light, soft light, difference, exclusion, hue, saturation, color, luminosity, addition, subtract and divide |
| Cels | Raw, zlib-compressed (inflated by Lathe's own inflate) and linked cels; cel opacity; the z-index, which moves a cel up or down among its layer's siblings for that frame; tilemap cels drawn from their tileset with flips |
| Tags | Frames, direction (forward, reverse, ping-pong, ping-pong reverse) and repeat count |
| Slices | Every key with its rectangle, nine-patch center and pivot |
| User data | Text and color on the sprite, layers, cels, tags, slices and tilesets |

A group with an opacity below full or a blend mode other than normal is drawn into a picture of its own first, then blended down as one, as Aseprite does. Blend modes use the W3C compositing formulas with each layer's alpha, so they match Aseprite on opaque pixels exactly and follow the same rules where pixels are see-through.

Files are refused with a reason when something in them is wrong, for example `at byte 4194: a cel in frame 2 names layer 7 but the file has 3 layers`, a chunk that claims more bytes than its frame has, a tag past the last frame, or pixels that do not inflate. Lathe reads canvases up to 16,384 pixels a side and 16,777,216 pixels in all, with up to 4,096 frames and 4,096 layers.

### The sheet

Lathe does not write a PNG beside the file. It reads the Aseprite file whenever the picture is loaded and lays its frames out as a sheet in memory. Pixel art files are small and read in a fraction of a millisecond, so this costs nothing that matters, and it means there is one file to keep: saving in Aseprite reloads the sprite in the editor and in a game playing in it on the next frame, there is no cooked copy to go stale or to check in, and shipping copies the `.aseprite` file as it is.

The sheet is a grid of cells the size of the canvas. Frame n is cell n, counted across the rows from the top left like a `sprite_2d`'s `frame`; after the frames come the timing cells below. The grid is as square as it can be, up to 256 cells and 8,192 pixels a side.

### Clips

`cels_create` on a sprite that shows the file writes a [cel sheet](play.md#cels), which keeps each frame's own time and can play every tag. The simpler `flipbook` plays a run of cells at one rate. Each tag becomes a clip that a flipbook can play, and so does the whole file, named `all` (`all frames` when a tag is already called `all`):

| The tag | Its clip |
| --- | --- |
| Forward, every frame as long as the others, no repeat count or a count of 1 | Its own cells, at 1,000 over the frame's milliseconds a second |
| Frames of different lengths | Timing cells: each frame copied once for every step of the largest time that divides all their lengths, played at that step, so a 200 ms frame among 100 ms ones shows twice at ten a second and the timing is exact |
| Reverse, ping-pong or ping-pong reverse | Timing cells in that order; ping-pong goes there and back without showing the turning frames twice, so it loops smoothly |
| A repeat count | Those passes laid out one after another, and `loop` off so the flipbook holds the last cell |

A clip that would need more than 1,024 timing cells uses one cell a step at the clip's average rate instead.

### Parts of a picture

A picture path can end in a part after `#`, read whenever the picture is loaded:

| Part | Gives |
| --- | --- |
| `hero.aseprite#layer=Cape` | The sheet of one layer or group, drawn even when it is hidden in the file |
| `hero.aseprite#slice=Sword` | The slice's rectangle cut from the frame of its first key |
| `hero.png#frames=hero.json` | The frames a [sprite sheet file](#sprite-sheets) cuts from the picture, laid out as a sheet; `#frames=hero.json,stand` gives the one named `stand` alone |
| `props.png#frames=props.cels,crate` | One cell of a [cel sheet](play.md#cutting-a-sheet-into-cells), by its name, or by its number when it has none |
| `tiles.png#grid=16,16,1,2` | Any picture's tiles of 16 by 16 with a margin of 1 and 2 pixels between them, packed tightly into a grid, so a sheet with gaps works as a `sprite_2d` or `tile_map_2d` sheet |
| `sheet.png#rect=50,10,32,32` | The rectangle 32 by 32 pixels large whose top left lies 50 from the left and 10 from the top |
| `ground.aseprite#tiles=16,16` | The layers of an Aseprite or Photoshop file as one [tile sheet](#tile-sheets-from-layered-art) of 16 by 16 tiles |
| `ground.aseprite#tiles=Walls` | The Aseprite tileset named `Walls` as a tile sheet, 16 tiles across |

Shipping ships the file before the `#`, and the sprite sheet file with it.

### Tile sheets from layered art

Tiles are often drawn with one kind to a layer: grass on one, water on the next. `#tiles=16,16` cuts such an Aseprite or Photoshop file into tiles of 16 by 16 pixels and lays the layers under each other as one sheet, the lowest layer first. Hidden layers are cut too, and an Aseprite file gives its first frame. Because the lowest layer comes first, a new layer on top adds its tiles at the end, and maps that are already painted keep theirs.

With `#tiles=` and the name of an Aseprite tileset, the sheet holds that tileset in its own order, without its empty first tile, so tile 1 in Aseprite is tile 1 of the map.

In the inspector of a `tile_map_2d`, type the tile's width and height in the Tile pixels row and press Cut. That sets the picture, `columns` and `rows` in one step; `tiles_sheet id=@... width=16 height=16` does the same. `path=` picks another file, or a tileset as in `path=ground.aseprite#tiles=Walls`. For a flat picture such as a PNG it cuts the sheet as it lies, with `margin=` and `spacing=` for one with gaps. When the art is saved again with more layers or tiles, the open maps take the new number of columns and rows, as one step that Undo takes back. A sheet has up to 256 columns and 256 rows and is up to 16,384 pixels on a side.

### In the editor

Double click an Aseprite, GIF, moving WebP, moving KTX2 or sprite sheet file in the Content view to make an animated sprite from it.

| Action | Does |
| --- | --- |
| `entity_create_sheet path=file [clip=tag] [pixels=16] [x=0] [y=0] [parent=@id]` | Makes a 2D entity named after the file with a `sprite_2d` showing its sheet, sized `pixels` of the file to a unit, and a `flipbook` playing the clip, the whole file when none is named. One step |
| `flipbook_clip id=@id [clip=tag]` | Sets the entity's flipbook to another clip of the file its sprite shows, from its start. One step |
| `sheet_clips path=file` | Lists the file's clips, a line each with the first cell, the count, the rate and `loop` or `once`, and its slices with their rectangles |

## Models

What Lathe reads of each kind of model is in [play.md](play.md#models-from-files). Of materials:

| File | Color, metal, roughness, glow and bumps from |
| --- | --- |
| glTF | its own material, the older specular and glossiness kind, and unlit ones |
| FBX | Lambert and Phong; 3ds Max Physical and PBR; Maya Stingray PBS and Standard Surface; Arnold; what Blender writes |
| OBJ | `.mtl` with `Pr`, `Pm`, `map_Pr`, `map_Pm` and `map_d` |
| USD | `UsdPreviewSurface` and the plain inputs of MaterialX surfaces |
| COLLADA, 3DS | the color, clearness, shine and glow; no metal |

Trimmed surfaces of FBX files, such as a panel with round holes from Maya or Rhino, are cut along their edges and turned into triangles. What an FBX file asks for and Lathe leaves out is told in the import notes of the model.

Separate pictures of roughness, metal and opacity are [joined](play.md#pictures-that-are-joined) as Lathe draws them. When a material looks wrong, give the part one of [your own](materials.md).

## Ground from heights

A `.land` file is a model made from a picture of heights:

```
lathe land 1
heights "hills.png"
size 1000 120 1000
tiles 8 8
detail 0.1
```

| Line | Meaning |
| --- | --- |
| `heights` | The picture or height file, named from the folder of the `.land` file |
| `size` | How wide the ground is, how high white stands above black, and how deep it is, in meters |
| `tiles` | How many tiles it is cut into, across and down, 1 to 64 each. A tile is at most 1,024 squares wide |
| `detail` | How far the drawn ground may lie from a height of the picture, in meters. Flat ground takes few triangles and steep ground many; 0 keeps every height |

`hills.land` is the whole ground and `hills.land?tile=2,0` its third tile in the first row. Give each tile an entity of its own at the same place: a tile far from the camera then loses triangles while a near one keeps them. The edges between tiles hang down a little, so no gap shows where two of them differ. The shape is placed as a [`heights_3d`](physics.md#ground-from-a-picture-of-heights) places it, with the same picture and size, and holes are where the picture is clear. A [material](materials.md#layers) goes over the whole ground once, whatever the tiles, so its `tiling` counts repeats over the ground and its `layers` picture lies over all of it.

**Entity > Physics > Ground from heights** with `shown=true` writes the file and makes the tiles, the collider and the heights in one step. With `width` and `height` at 0 it takes what the file says.

Besides pictures these files hold heights:

| File | What is read |
| --- | --- |
| `.r16`, `.raw` | 16-bit heights without a head. The byte order is found from the heights themselves. A square is found from the size of the file; write any other size into the name, as in `coast_2049x1025.r16`. A `.raw` can also hold 8-bit or 32-bit heights |
| `.r8` | 8-bit heights, the same way |
| `.r32` | 32-bit numbers. Where any lies outside 0 to 1 they are taken as meters, and the lowest becomes black |
| `.hgt` | Heights of the Earth in meters, one degree a file, with the width taken from the latitude in its name, as in `N46E008.hgt`. Missing heights are holes |
| `.asc` | A text grid with `ncols`, `nrows`, `cellsize` and `NODATA_value`. A cell size in meters gives the width; one in degrees does not |

The first row of each lies toward -z, as in a picture. Ground a program wrote with its first row nearest comes out mirrored: turn that option around where it is written.

`heights_write picture=hills.png path=out/hills.r16` writes heights for another program as `.png` with 16 bits, `.r16`, `.raw` or `.r32`. These readers were tried with files made for the purpose, not with files of other programs.

## Sound files

[play.md](play.md#sound-files) lists every kind of sound file and what is read of it. A `.wav` is found by what it holds, so these work without a conversion: recordings cut off while they were written, whose header has no size; RF64 and BW64 files from field recorders and film programs; 12 and 20-bit samples; and MP3 in a WAV file.

[Opus](play.md#opus) sounds, the kind most voice recorders and web players save now, are read as they are from `.opus` files. A long one streams from the file as music. Set `keep` to `opus` to make one from any other sound.

## Tables

[Data tables](scripting.md#data-tables) and the sheets that [languages are traded in](editor.md#languages) are read as spreadsheet programs save them in any country, and a change in the Table view keeps the way the file was written:

| In the file | Read |
| --- | --- |
| What stands between the values of a `.csv` | Commas, semicolons, tabs or bars, whichever the first line has most of outside quotes. Excel's own first line `sep=;` settles it |
| Decimal commas | `3,5` is 3.5 in a field that takes a number with decimals, in a file that does not have commas between its values |
| Letters | UTF-8 with or without its mark, UTF-16 in either byte order, which Excel calls Unicode Text, and the letters of western Windows that its plain CSV has. The last two are written back as UTF-8 with its mark, which Excel knows |

## Sprite sheets

A packed picture with a file beside it that tells where each frame lies becomes an animated sprite the same way: double click that file, or run `entity_create_sheet path=art/hero.json`. The file may be anywhere in the folder of its picture or below it. These kinds are read:

| File | Written by |
| --- | --- |
| `.json` | Aseprite, TexturePacker and Free Texture Packer, as a hash or a list, for Phaser and PixiJS too |
| `.plist` | TexturePacker, Zwoptex and others for Cocos2d, formats 0 to 3, as an XML property list or in Apple's binary form |
| `.xml` | Adobe Animate and TexturePacker for Starling and Sparrow (`SubTexture`), and TexturePacker's generic XML (`sprite`), the latter without frames packed on their side |
| `.atlas` | libGDX's packer and Spine, in the older and the newer way of writing, frames turned by 90, 180 or 270 degrees too |
| `.tpsheet` | TexturePacker, both the one for Unity and the one for Godot |
| `.paper2dsprites` | TexturePacker for Unreal |

| Part | Read |
| --- | --- |
| Frames | By name or in a list, each with its place, its time, and its place in the untrimmed frame, so trimmed edges are put back and the sprite does not shake |
| Frames packed on their side | Stood up again |
| Tags | Aseprite's, with direction and repeats |
| Numbered names | Without tags, frames named `walk_1.png`, `walk_2.png` and so on make a clip named `walk`, played by number |
| Several pictures | A sheet too large for one picture, either as one `.json` a picture that names the others or as one `.json` or `.atlas` that lists them all. Open any of the files and the whole sheet comes in |

A clip may have frames on more than one picture. All the pictures ship with the game, and a change to any of them shows at once. A linked file that is missing is named in the message.

Frames of different sizes share a cell. Without pivots the cell is as large as the largest and each frame sits in its middle. When the file gives its frames pivots, the frames are laid over each other by them, so feet stay on the ground while the arms reach out, and `entity_create_sheet` sets the sprite's `pivot` to that point. Unity's `.tpsheet` tells only trimmed frames, so its pivots are what puts them back in place. Borders, meshes and slices in these files are not used.

## Photoshop

`.psd` and `.psb` files are pictures too. On its own a Photoshop file is its merged image, the whole document as Photoshop shows it; with a part it is one layer, so a file of layered art can be one picture or a set of sprites.

### What is read

| Part | Read |
| --- | --- |
| Header | PSD (version 1) and PSB (version 2, the large document format, with its eight-byte lengths), RGB and grayscale at 8, 16 and 32 bits a channel, CMYK, Lab and duotone (as its gray picture) at 8 and 16, indexed color at 8 bits with its palette and transparent index, and bitmap; 16-bit values are narrowed to 8 bits by rounding, and the merged image of a 32-bit file keeps its full range of light, as an EXR file does |
| Image resources | Whether the merged image is real (the version info resource), the transparent index of an indexed file, the ICC profile that turns CMYK into colors, and which extra channels are spot inks; the rest are passed over |
| Layer and mask information | Layer records with their rectangles, channels, blend modes, opacity, fill, clipping and visibility; the masks of layers and groups with their density, unless they are switched off; Pascal names and the Unicode names (`luni`) that replace them; groups from their section dividers (`lsct`, `lsdk`); layer ids; and the layer information that 16 and 32-bit files keep in an `Lr16` or `Lr32` block |
| Channel image data | Raw, run-length (PackBits), zip and zip with prediction, each channel at its layer's size |
| Merged image | Raw or run-length, with the transparency channel when the file has one. Photoshop mixes the half-clear pixels of this image with white, which is taken out again so no light rim shows. A file without transparency but with an alpha channel of its own, such as `Alpha 1`, takes that as its alpha |

When a file says its merged image is not real, or it was saved without one, Lathe draws the layers together itself, from the bottom up: each visible layer cut by its mask and blended in its blend mode at its opacity and fill; clipped layers blended onto the layer they clip to first; and each group drawn as a picture of its own, or straight onto what lies below when it is set to pass through. Photoshop's 27 layer blend modes are all known; dissolve is drawn as normal. Adjustment layers and layer effects are not worked out, and the blur of a feathered mask is left off. Multichannel files are refused with a reason, as are files whose parts run past their ends. Lathe reads canvases up to 67,108,864 pixels.

### Parts

| Path | Gives |
| --- | --- |
| `hero.psd` | The merged image |
| `hero.psd#layer=Cape` | The layer named Cape, the size of its own rectangle, hidden or not, cut by its mask, the masks of its groups and the layer it clips to |
| `hero.psd#layer=Body` | A group: its visible layers drawn together and cut to where they lie |
| `hero.psd#layer=@12` | The layer whose record is twelfth from the bottom, counting from 0, for names that repeat or hold a `#` |
| `ground.psd#tiles=32,32` | Every layer cut into tiles of 32 by 32, as one [tile sheet](#tile-sheets-from-layered-art) |

### Characters from layered art

Double click a Photoshop file in the Content view, or run `entity_create_layers`, to make a character from its layers.

| Action | Does |
| --- | --- |
| `entity_create_layers path=file [pixels=100] [x=0] [y=0] [parent=@id]` | Makes a 2D entity named after the file and, under it, one entity for each visible group and one sprite for each visible layer with pixels, top layer first as Photoshop lists them. Each sprite shows its layer by name (`#layer=`), is as large as the layer's pixels at `pixels` a unit, sits where the layer lies on the canvas measured from the canvas's middle, carries the layer's opacity and fill, times those of its groups, in its color's alpha, and draws smoothly. Deeper layers sit a thousandth of a unit further back in `position` z, so the file's order holds. One step |

A sprite draws its layer blended normally; the message counts the layers whose blend modes it cannot show. `rig_create` then gives the character a bone chain with each layer bound to its bone, ready to animate ([animation.md](animation.md#characters-from-layered-art)). Painting a layer in Photoshop and saving reloads its sprite's picture in the editor; a layer that moved or changed size keeps its sprite's old place and size until the action is run again.

## Tile maps from Tiled and LDtk

Tiled maps (`.tmx` in XML, `.tmj` in JSON), Tiled tilesets (`.tsx`, `.tsj`) and object templates (`.tx`, `.tj`) and LDtk projects (`.ldtk`, with their level files, `.ldtkl`) are maps to the content database. A map is not loaded while a game plays: `entity_create_map` reads it once and lays it out in the scene as entities that the game draws and collides with like any others, so the map's layers become ordinary `tile_map_2d`s, sprites and entities that can be painted, moved and saved, and every change is undone in one step.

| Action | Does |
| --- | --- |
| `entity_create_map path=file [pixels=tile] [x=0] [y=0] [parent=@id]` | Makes a 2D entity named after the map, with the map's top left at its place, and under it an entity for each layer as below, `pixels` of the map to a unit (one tile a unit when left out). One step |

Double click a `.tmx`, `.tmj` or `.ldtk` file in the Content view to run it.

### Maps and layered art that changed

When the map or the Photoshop file has changed, copy the new one over the old one in the game's folder, pick the entity it made or any under it and use Entity > 2D tools > Import again, or run `entity_import_again [id=@entity] [clash=keep]`. What changed in the file comes in and what you changed in the scene stays:

| What | How it is joined |
| --- | --- |
| Tiles | Cell by cell: a tile you painted stays, the map's new tiles come in around it, also where a square map grew or shrank |
| Places, names, colors, components | Value by value: an object the map moved moves and keeps the name and color you gave it. The top entity stays where you put it |
| Added and removed objects and layers | They come and go, unless you changed the one that went; what you deleted stays deleted, and what you added stays |
| One value or tile changed on both sides | Yours stays and the message counts it; `clash=take` takes the file's |

It is one step to undo. An object is recognized by its name with its values, then its properties, then its place, then its name and order, so one that was renamed and moved at once counts as a new one. What the entities were made from is remembered in `.lathe/brought/scenes` on your PC when they are made; entities made before Lathe remembered, or on another PC, are refused with a message.

### Tiled

| Part | Read |
| --- | --- |
| Map | Orthogonal, isometric, staggered and hexagonal maps, finite and infinite |
| Tilesets | Embedded and external (`.tsx`, `.tsj`), with their pictures, tile size, columns, count, margin and spacing; first gids as the map gives them; collections, where each tile has a picture of its own |
| Tiles | Their class (or the older type), properties, collision shapes and animations, for tiles cut from one picture |
| Tile layers | CSV, base64, base64 compressed with zlib, gzip or Zstandard, and the old one-element-per-tile XML; the chunks of infinite maps, laid together from the leftmost and topmost chunk; the horizontal, vertical and diagonal flip flags of each tile |
| Object layers | Rectangles, ellipses, points, polygons, polylines, text and tile objects, with name, class (or the older type), place, size, rotation and visibility. A tile object takes its tile's class when it has none, and those of the tile's properties it does not set |
| Templates | Objects made from a template get what they do not say themselves from its `.tx` or `.tj` file. A tileset only a template uses is added to the map's |
| Image layers | The picture, placed at the layer's offset |
| Groups | Groups at any depth, their offsets carried by their entity |
| Parallax | The parallax factors of layers and groups and the map's parallax origin |
| Properties | Every property of the map, layers and objects, class properties flattened to `name.member` |

### LDtk

| Part | Read |
| --- | --- |
| Project | Tileset definitions with their pictures, grids, spacing and padding; every level, in one file or saved in level files of their own beside the project; levels of a multi-world project |
| Levels | Name, place in the world, fields, background color and background picture with its crop and scale |
| Tiles layers | Tiles with their flips and opacity, at their own size when it is not the layer's grid; a tile stacked on another, off the grid or fainter than the rest goes to a second layer named `Deco 2`, up to 24 |
| Parallax | The parallax factors of a layer, about the middle of its level |
| Auto layers | Their tiles, laid the same way |
| Int grids | The values, cell by cell, and the auto layer tiles drawn from them |
| Entity layers | Each entity placed from its pivot, with its size, its tile, its `iid` and its fields as properties |

### What the scene gets

| In the map | In the scene |
| --- | --- |
| A tile layer | A `tile_map_2d` for each tileset the layer draws from (named `Ground (props)` when there is more than one), its `cell` the map's tile size in units and its cells laid from the bottom row up, so the map looks as it did. An isometric layer has the `diamond` grid. So does a staggered one: Lathe's diamonds run slantwise, so its map is a larger diamond around the staggered rows with empty corners. That makes it about as many cells a side as the layer has columns plus half its rows, up to 4,096. Such a map looks right but is painted on slanting rows afterward. A layer of a hexagonal map has `hex_rows` or `hex_columns`, with an empty row or column more where Tiled moves the other half of them over ([play.md](play.md#diamond-and-hexagon-grids)). Tiles of another size than the map's cells keep it through `art`. Each tile keeps its flips; one turned by a sixth on a hexagonal map is laid unturned. A tileset whose picture has a margin or spacing is shown through a `#grid=` part ([above](#parts-of-a-picture)). A hidden layer is kept with its color's alpha at 0 |
| A tileset's collision shapes and animations | A [tile rules](play.md#tile-rules) file beside the tileset, `ground.tiles` for `ground.tsx` or `level-ground.tiles` for a tileset inside `level.tmx`, which the tile maps use. A layer that shows a tile with a shape is `solid`, and tiles without a shape do not collide. A tile has one shape of up to 8 corners inside its cell, so several shapes on one tile, hollow ones and those with more corners become one simple outline around them, which the message says; points, lines and text do not collide. A rules file that is there already and says something else is kept as it is and named in the message: delete it to have it made again |
| An LDtk int grid | A `tile_map_2d` with no picture whose cells hold the values, for collisions (switch `solid` on) or for game code to read |
| Tiles with a picture each | An entity for the layer, and under it a `sprite_2d` for each tile, as large as its picture and standing on its cell's bottom left as in Tiled, turned and flipped as flagged. A tile that is a part of its picture shows it through a `#rect=` part ([above](#parts-of-a-picture)). Up to 4,096 in a map |
| The shapes of a tile with a picture | A `collider_2d` on its sprite: a box for an upright rectangle, and an `outline_2d` for polygons, turned rectangles and ellipses, up to 32 corners each. Every further shape is an entity `Shape 2` under the sprite |
| The animation of a tile with a picture | One [clip](animation.md#clips) for the tile under the map's entity, which changes the sprite's picture with each step's own time, and an `animator_2d` on every sprite that plays it, tile objects too |
| The parallax of a layer or group | A [`parallax_2d`](play.md#backdrops) on its entity |
| An image layer | A `sprite_2d` of its picture, its top left at the layer's place |
| A group, an object layer or an LDtk level | An entity at its offset or world place holding what is in it |
| An object or an LDtk entity | An entity at the middle of its shape, turned as the map turns it, with an `object_2d`; a tile object, or an LDtk entity with a tile, also gets a `sprite_2d` of its tile, mirrored as flagged. On an isometric map objects slant with the cells: a rectangle becomes a polygon of its four corners |

Layers are drawn in the map's order: each sits a hundredth of a unit nearer than the one below it in `position` z.

`object_2d` keeps what Lathe has no component for:

| Field | Holds |
| --- | --- |
| `kind` | The object's class or type in Tiled, the entity's identifier in LDtk |
| `properties` | Every property or field, one `name=value` line each, and a text object's words as `text=` |
| `points` | A polygon's or polyline's points in units from the entity's place, y up, as pairs of 32-bit floats |
| `size` | The object's width and height in units |
| `shape` | `rectangle`, `ellipse`, `point`, `polygon`, `polyline`, `tile` or `text` |

A property whose name is a component field, such as `tile_map_2d.solid` on a tile layer, `rigid_body_2d.kind` on an object or `enemy.health` for a component of the game's own, sets that field on the entity it lands on, and an object whose class names a component gets that component. Colors written as `#AARRGGBB` fill a color field. The message counts the properties that named a field but could not set it.

Tiles whose tileset picture lies outside the game's folder, and tilesets more than 256 tiles across or down are left out and named in the message. LDtk also shrinks a layer by its parallax when `Parallax scaling` is on; Lathe keeps its full size, which the message says. A tile's opacity makes a layer of its own, so a map with many opacities in one layer runs out of the 24, and the tiles past them are counted in the message.

### Files beside a map

Importing a map file on its own brings the files it names with it when they lie in its folder or below: external tilesets, object templates, tileset pictures, image layer pictures and LDtk level files, each with its asset file. When a map names a file that is not where it says, Lathe looks for a file of that name beside the map, so files dragged in together are found. Shipping copies the tileset pictures the tile maps show; a map file that a component of the game names, for game code that reads maps itself, ships with the files beside it.

## MaterialX

A MaterialX document, `.mtlx`, becomes materials: drop it on the editor or import it as any other file. A folder with the document's name gets a `.material` for each material in it, a [graph](materials.md#material-graphs) beside those that need one, and the pictures they use in `pictures`. The document itself stays where it was. When a whole folder is imported, the materials use the pictures that came with it.

Surfaces of these kinds are read: `standard_surface`, `open_pbr_surface`, `gltf_pbr`, `UsdPreviewSurface` and `surface_unlit`. Numbers and colors, and pictures used just as they are, become the material's own fields. Everything else becomes nodes: tiled, turned and shifted pictures, math, blending, hue and saturation, ramps, checks, choices, and nodes the document or the files it includes make out of others. What can be worked out ahead is, so a chain of constants leaves no nodes behind.

![A brick wall from a MaterialX document in the Material view, on a ball](../media/materialx.png)

| In MaterialX | In Lathe |
| --- | --- |
| Color spaces | Turned into linear Rec. 709: sRGB, gamma 1.8 and 2.2, ACEScg, Rec. 2020 and Display P3 |
| `transmission` | `glass`, tinted by the color of what passes through. It cannot differ from place to place |
| `subsurface` | `soft`, or `through` on a surface marked thin-walled |
| `sheen` and `fuzz` | `cloth` |
| `emission_luminance` in nits | `glow`, with 1,000 nits as 1 |
| `opacity` | `see_through` when it is one number, `cutout` when a picture says it; `gltf_pbr` and `UsdPreviewSurface` say themselves which |
| Noise | Lathe's own noise in the same size and strength, so its spots lie elsewhere |

The nodes give the numbers MaterialX's own library gives, except where that library departs from the written standard. There Lathe follows the standard:

| Node | In Lathe, as the standard says | In MaterialX's library |
| --- | --- | --- |
| `ramptb`, `splittb`, `ramp4` | the top values lie at V = 1, the upper edge of a picture | they lie at V = 0 |
| `trianglewave` | runs from 0 to 1 | runs from 0 to 0.5 |
| `UsdTransform2d` | multiplies by `scale`, turns counterclockwise and adds `translation`, as OpenUSD defines it | works as `place2d`, which divides by `scale` and subtracts |

`notes.txt` in the new folder lists what could not be kept, material by material: nodes a graph has no match for, pictures that are missing, a second set of picture places, and points in the space of the object, which are read in the scene's. Layered surfaces keep the lowest one, of pictures cut into tiles (`<UDIM>`) only the first is used, and a surface put together from single light-scattering parts is left out. Shapes, looks and assignments are not read. A document can only bring pictures along, never other files.

Importing it again joins what changed in the document with what you changed, as it does for a Unity project ([below](#importing-a-project-again)).

## Unity projects

A Unity project comes over whole: drop its folder on the editor, or run `content_import files="C:/work/Harbor"`. Lathe knows it by its `Assets` folder and `ProjectSettings/ProjectVersion.txt`, and only reads it. Everything lands in a folder with the project's name, laid out as `Assets` was.

A `.unitypackage`, as Unity exports one, comes over the same way, into a folder with the package's name. It is unpacked in the system's folder for temporary files, which is emptied again when the import ends. One that holds more than 1 GB, or a file whose name would lead outside its folder, is refused with the reason. Packages are tested only with ones our own tests write; none that Unity exported was available to check against.

| In Unity | In Lathe |
| --- | --- |
| Scenes, `.unity` | `.scene` files with the same names, parents and order |
| Prefabs, `.prefab` | A scene each. A copy placed in a scene is written out in full, with the changes made to it, also inside other prefabs |
| Models, pictures, sounds and fonts of the kinds Lathe reads | Copied as they are |
| Materials, `.mat` | `.material` files with the color, picture, bumps, metal, roughness, shade, glow, tiling, cut-out and see-through settings of Unity's Standard, URP Lit and unlit shaders |
| Cube, sphere, capsule, cylinder, plane and quad | `mesh_3d`, wearing their material through `material_3d` |
| A model, or a single mesh of one | `model_3d`, on an entity under the object that turns it from Unity's axes to Lathe's. A mesh of a model with several is named behind the path, `ship.fbx?mesh=Hull`. One material for all goes into `material_3d`, different ones into `materials_3d`, [below](#materials-of-models) |
| Meshes kept in `.asset` files, scenes and prefabs, as tools for modeling inside Unity leave them | A `.glb` model beside the file, `Rock_meshes.glb`, with its meshes, surfaces, vertex colors and shapes to blend, also from a compressed mesh. Its bones are left out, so a character kept this way stands still |
| Animated characters | `skeleton_3d` and `animator_3d` on the model. A character that was taken apart into skinned meshes is shown as its whole model again |
| Animator controllers, `.controller` | `.machine` files with the same parameters, layers, states, blend trees and transitions |
| Override controllers, `.overrideController` | `.machine` files that name the machine they start from and the clips they swap |
| Clips cut out of a model, and clips drawn in Unity, `.anim` | Clips in the `.motions` file beside the character's model |
| Animators and clips on anything that is not a model: sprites, doors, lamps | `animator_2d` with a `clip_2d` for each clip under the object, [below](#animators) |
| Lights, sound sources, listeners, sprites in a 3D scene | `light_3d`, `sound_3d`, `listener_3d`, `sprite_3d` |
| 2D lights and shadow casters of the Universal Render Pipeline | `light_2d` and `shadow_2d`, [below](#2d-lights) |
| Sprites, sorting layers and orders, sorting groups in a 2D scene | `sprite_2d`, `stretch_2d` for sliced and tiled ones, `order_2d` |
| Tile maps on square, isometric and hexagonal grids | `tile_map_2d`, with turned and tinted tiles, moving tiles and their collisions, [below](#tile-maps-of-unity) |
| 2D bodies, 2D colliders and one-way platforms | `rigid_body_2d`, `collider_2d`, `outline_2d`, `one_way_2d` |
| Objects that are switched off | The same, turned off with everything under them |
| Cameras | `camera_3d`. One without perspective keeps the height it shows |
| Particle systems | `particles_3d`, on an entity under the object |
| Rigid bodies and colliders | `rigid_body_3d`, `collider_3d`. A mesh collider takes the shape of its model, and further colliders of one body become parts of it |
| Joints, in 3D and 2D | `joint_3d` with `joint_axes_3d`, `joint_2d`, with their motors, limits, springs and the force that breaks them. Further joints of one object stand on entities of their own under it |
| Character controllers and navigation agents | `walker` and `nav_agent_3d` |
| Trails and lines | `trail_3d` and `line_3d`, in the first color of a line and its width at the start |
| Levels of detail, `LODGroup` | The nearest level alone; Lathe makes its own simpler models |
| Fog and sky of the scene | `fog_3d` and `sky_3d` on entities of their own, with the panorama of the sky's material |

![A small harbor scene written in Unity's file format, brought into Lathe and playing, with the keeper waving through the arms layer of the animator](../media/unity-project.png)

### Materials of models

A Unity renderer lists its materials by number. Lathe names them: a [`materials_3d`](materials.md#several-materials-on-one-model) beside the model gives up to eight of the model's own materials, by name, a `.material` file each. The list comes from the materials given to the model in its import settings, then those changed on a model placed in a scene, then those of each renderer. A model set up to look for materials in the project finds the ones with its materials' names, first in its own folder.

Two things differ. A material that two meshes of one model share cannot look different on each while the model is one entity; the last one named wins. A material past the eighth, or for a surface the model gives no name, keeps the model's own look, and `porting.txt` counts it. The order of the materials within one mesh is the order in which Lathe's reader meets them in the file, tried only with models our own tests write.

### 2D scenes

A scene or prefab that holds more 2D parts than 3D ones and no camera with perspective becomes a 2D scene, with `camera_2d`, `rotation_2d` and `scale_2d`.

- A sprite cut from a sheet names its place there, such as `art/sheet.png#rect=64,0,32,32`. Its size follows from its pixels per unit, its pivot and its point filter come from the sheet's `.meta` file, and one that is sliced or tiled keeps its edges.
- Objects mirrored by a negative scale or by half a turn around Y are mirrored with everything under them.
- Sorting layers come first and orders second, as in Unity: a sprite one sorting layer up gets a `layer` higher by 65,536.
- An outline holds 32 points; one with more loses those that change it least. Holes in an outline are filled, a capsule that lies on its side becomes a box, and an edge collider holds on one side only: above, or inside when it is closed. `porting.txt` counts them.

### 2D lights

![Lights of a scene in Unity's format in Lathe: a lamp with a full core and two boxes that cast shadows, a cone, a bent pool of light, a five-sided one, a window's picture and a mirrored triangle](../media/unity-lights.png)

A `Light 2D` becomes a `light_2d` with its color, strength and shadows. A global light stays one, a spot light with less than a full circle becomes a cone.

- A light with an inner radius, a freeform light and a light with sides get a picture of their shape, drawn when the project is imported and kept beside the scene, such as `Harbor-light1.png`. Its edge falls off along Lathe's smooth curve; Unity's falloff strength is not read.
- A light in the shape of a sprite takes that sprite as its `picture`. One that is not square is stretched to a square.
- In Unity only a `Shadow Caster 2D` casts shadows, in Lathe every collider does. So where a scene has a light with shadows, colliders without a caster get a `shadow_2d` that casts none, and a sprite with one casts its own outline instead of the shape drawn in Unity.
- A light shines on every layer, also where Unity keeps it to some sorting layers.

### Tile maps of Unity

A Unity tile map takes each of its tiles from any picture, a Lathe map all of them from one sheet. So a tile map comes in as its entity with one `tile_map_2d` under it for each sheet and tint it uses, up to 32.

- Tiles whose sprites lie evenly in their sheet become cells of it, also with a margin and gaps between them. A tile that does not, or that is turned by an odd angle or made larger, becomes a `sprite_2d` in its place, up to 4,096 in a map.
- Where tiles of different sheets overlap, Lathe draws one map after the other instead of cell by cell.
- With a tilemap collider the map is `solid`. Tiles without a collider stay open, and one with a custom physics shape of 3 to 8 corners that bends one way keeps it; other tiles collide as their whole cell. When one map cannot hold both, the collisions stand in a map of their own, `Walls`, without a picture.
- Shapes and moving tiles are written to a [tile rules](play.md#tile-rules) file beside the scene, such as `Harbor-tiles1.tiles`.
- Only the upper of two tiles in one cell comes over, and rule tiles and brushes come as the tiles they laid.

### Terrain of Unity

A terrain comes in as a [`.land` file](#ground-from-heights) with its heights as a 16-bit picture beside it. Its entity holds `Ground`, with the heights for physics where the terrain had its collider, and one entity for each tile of 128 squares.

- Holes stay exactly the squares they were; for this the picture is written twice as fine. A terrain with more than 2,049 heights a side comes in without its holes.
- Of the painted layers the four that cover most come over, each with its picture, bumps, tint, tile size and shine, as a material with [layers](materials.md#layers) and a picture of where they lie. `porting.txt` counts the others.
- Painted trees become entities under `Trees`, each with all its prefab holds, up to 2,000 a terrain.
- Neighboring terrains stay terrains of their own, and a terrain keeps standing straight as it does in Unity. Mask pictures of layers and grass are left out.

These were tried with terrain files made for the purpose, not with one Unity saved.

### Joints

Unity puts a wheel joint on the car, Lathe draws its axis from the body that carries the wheel. The import turns the two around, so the joint stays on the car and names the wheel as its `body`. Left out and counted in `porting.txt` are the springs of hinges, the drives of configurable joints, and joints to a body that is not in the scene. A 2D distance joint that only pulls holds its length as well.

A `walker` stands on its entity's place. A character controller whose capsule does not start there is counted, so that what is under it can be moved up.

### Animators

A controller becomes a state machine that opens in the State Machine view.

- States inside a nested state machine come up beside the others, with the name of their machine in front. A way into a nested machine leads to the state it starts with, and a way out leads on from there, with the conditions of every step together.
- A state without a clip plays nothing, so the layers below it show.
- Unity's exit times and blend times that count in rounds of the clip become shares and seconds. Of a time past the first round of a looping clip, the part after the last whole round counts.
- Masks become the joints they start from. A human mask is turned into the joints of the first character that plays the controller.
- Events keep their name and their time, and `porting.txt` lists the scripts that listened for them.

An animator on something that is not a model, a sprite character or a door, becomes an `animator_2d`, in 2D and 3D. Every clip of its controller stands under the object as a [`clip_2d`](animation.md#clips), and the one of the first state plays; the same goes for Unity's older `Animation` component.

- Moves, turns, sizes, sprite pictures with their size and pivot, sprite colors and flips, a light's brightness, color, range and cone, a camera's angle and height, a sound's volume and events come over, with the shape of their curves. Switching an object on and off shows or hides its sprite.
- An `animator_2d` has no states. Where a controller changes between clips, game code does it by setting `next` ([Animators](animation.md#animators)).
- Mirroring by a scale below zero inside a clip, pictures of sprites in a 3D scene and values of scripts are left out and counted.

Clips keep the name they have in Unity. Where two models use the same name, the model's name goes in front. A clip of another model reaches a character in one of two ways: between two models set up as humans it is lent through both bodies, which writes a `.body` file for each, and between other models it is copied joint by joint, by name.

Lathe's limits are 16 parameters and 8 layers for each controller, and 64 states and 256 transitions for each layer. What goes past them is left out and counted in `porting.txt`. So are clips made of Unity's muscles, curves for faces and other values, scripts on states, blend trees that give each clip its own weight or hold another tree, which play their first clip, and moving an object by the steps in its clip.

![The arms layer of an animator controller as a state machine: a state that plays nothing and one that waves](../media/unity-machine.png)

Unity keeps metal and smoothness in one picture and shade in another. Lathe reads all three from one finish picture, so the import mixes them into `<material>_finish.png` beside the material. Materials that would get the same picture share it. A material with a shader of the project's own keeps the values Lathe knows by name, and `porting.txt` names it.

Unity's z points into the screen and Lathe's points out of it, so z changes its sign on the way. What stood on the left still stands on the left.

The project may keep its files as text or in Unity's binary form, whatever Edit, Project Settings, Editor, Asset Serialization says; both give the same scenes. Binary files are read from Unity 5.5 on, by the list of fields each one carries. Files out of a built game carry no such list and are refused. The binary form is tested with files our own tests write, which a second, independent reader understands the same way.

`porting.txt` in the new folder lists what a person has to do: every script with the names of its values and the objects it sits on, and how many things of each kind were left out of the scenes and the materials. Left out are Unity's interface, grass and small things painted on terrain, what the section on animators names, bursts of particles, triggers beside the solid colliders of a moving body, and the height, detail and specular pictures of materials.

The Unity import is tested only with projects our own tests write; none that Unity saved was available to check against.

### Importing a project again

When the Unity project has changed, import it again the same way. Lathe remembers in `.lathe/brought` what it brought last time, and joins the two:

| Since the last import | What happens |
| --- | --- |
| Changed in Unity alone | The new file comes in |
| Changed in Lathe alone | Yours stays |
| A scene, prefab or material changed on both sides | They are joined value by value: an object moved in Unity moves, and the color, name or component you gave it stays. What was added on either side is there, and what one side took away is gone unless the other changed it. The file as it was goes into `.lathe/replaced` |
| One value changed on both sides | Yours stays, and the message counts it |
| Another file changed on both sides, such as a picture | The import stops before it writes anything and names the file. `clash=keep` keeps yours, and `clash=take` takes the new one and puts yours in `.lathe/replaced`. With `take`, the new value also wins where a value was changed on both sides |

An entity you deleted stays deleted; a file you deleted comes back. Each choice is remembered, so the same difference is not asked about twice. `.lathe` stays on your PC: on another one, or for a project imported before Lathe remembered, the first import again asks about every file that differs. A `.parcel` and a MaterialX file work the same way, and a parcel's import settings are joined with yours one by one.