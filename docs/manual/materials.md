# Materials

![A brick wall, a wire fence, balls of brick, worn paint, gold and lit panels, and a pane of glass, with the wall's material in the Inspector](../media/materials.png)

A material says what a surface is made of: its color, how rough and how metallic it is, its bumps, its glow and whether light passes through it. It is a small text file in the game's folder, so any number of meshes and models can share one, and changing the file changes them all, also while the game plays.

Add a `material_3d` to an entity with a `mesh_3d` or a `model_3d` and set its `file`. The color of the entity's `mesh_3d` multiplies the material's; its `metal` and `rough` are not used then, and neither are the model's own materials.

## Several materials on one model

A `materials_3d` beside a `model_3d` gives single surfaces of the model their own `.material` files, also on a character that moves. `name_1` is the name a material has in the model's file and `file_1` what its surfaces wear instead, and so on up to 8. What is not named wears the `material_3d`, or without one the model's own material; a name with an empty file keeps the model's own beside a `material_3d`. `values_3d` changes only the material of `material_3d`. Each named material is a draw call of its own.

## The file

```
lathe material 1
color 0.8 0.75 0.7 1.0
picture "pictures/brick.png"
rough 0.9
bumps "pictures/brick_bumps.png"
tiling 4.0 2.0
```

The first line is always the same. Each line after it sets one field, and a field that is left out keeps its default:

| Field | Default | Meaning |
| --- | --- | --- |
| `color` | 1 1 1 1 | red, green, blue and opacity, multiplied with the picture |
| `picture` | none | the surface's color |
| `metal` | 0 | 0 for paint, wood or stone, 1 for bare metal |
| `rough` | 0.5 | 0 for a mirror finish, 1 for chalk |
| `finish` | none | a picture whose green multiplies `rough` and whose blue multiplies `metal` |
| `bumps` | none | a normal map, with green pointing up |
| `bump_scale` | 1 | how deep the bumps look, -16 to 16; below 0 turns them inside out. Far away, where a pixel holds many bumps, the surface turns rougher by as much as they scattered its shine |
| `glow` | 0 0 0 1 | the color of the light the surface gives off on its own |
| `glow_strength` | 1 | multiplies the glow, 0 to 10,000; above 1 it can bloom |
| `glow_picture` | none | where it glows, and in what color |
| `shade` | none | a picture whose red says how open each place is to light from all around |
| `shade_strength` | 1 | how much the shade picture darkens |
| `tiling` | 1 1 | how many times the pictures repeat across and down |
| `offset` | 0 0 | slides the pictures; 1 is a whole picture |
| `edges` | `repeat` | `clamp` holds the pictures' last pixels past their edges, so a cut-out blade of grass has no line across its top |
| `packing` | `fine` | how its pictures are [packed](#packed-pictures): `fine`, `small` or `plain` |
| `flat_picture` | `own` | which picture a 2D entity with one of its own shows: `own`, or the `material`'s; see [below](#materials-in-2d) |
| `cutout` | 0 | parts less opaque than this are cut away, from the surface and from its shadow |
| `blend` | `solid` | `solid` whatever the opacity of its picture, `see_through` by its opacity, or `add`, which adds its light to what is behind |
| `sides` | `front` | which sides of a `see_through` or `add` surface show, `front` or `both`; a solid surface shows both |
| `coat` | 0 | a clear layer on top, as on car paint or lacquered wood |
| `coat_rough` | 0 | how dull that layer is |
| `cloth` | 0 0 0 1 | the color of the soft shine at the edges of fabric, felt or dust |
| `cloth_rough` | 0.5 | low keeps that shine at the edges, high spreads it |
| `through` | 0 0 0 1 | how much light passes through a thin sheet, for each color |
| `soft` | 0 0 0 1 | how far light spreads under the surface, for each color |
| `soft_depth` | 0.01 | how many meters of the body light passes before about a third is left |
| `soft_spread` | 0 | how many meters light spreads sideways under the surface; 0 not at all |
| `stretch` | 0 | draws highlights out along the surface, below 0 across it, -1 to 1 |
| `stretch_turn` | 0 | turns that direction, and the way strands of hair run; 1 is a full turn |
| `hair` | 0 | how much it answers light as [strands of hair](#hair) rather than as a surface |
| `hair_lift` | 3 | how many degrees the scales of a strand stand off it, 0 to 10 |
| `iris` | 0 | the radius of an [eye's](#eyes) iris in the middle of the picture; 0.5 is the whole picture |
| `iris_deep` | 0.5 | how deep the iris lies behind the front of the eye, in its own radii, 0 to 2 |
| `glass` | 0 | how much light passes, bent, through glass, water or ice; `color` and `picture` tint it |
| `bend` | 1.5 | how strongly it bends light: 1.33 for water, 1.5 for glass, 2.4 for diamond, 1 not at all |
| `thick` | 0.1 | how many meters light travels inside; more moves what is behind further |
| `layer1`, `layer2`, `layer3` | none | other materials laid over this one, each over the one before |
| `layers` | none | a picture whose red, green and blue say where each layer lies |
| `layer_edge` | 0 | 0 follows the picture's soft edges, toward 1 cuts them sharp at half |
| `shading` | none | a `.shade` file that says how the surface [answers light](#its-own-answer-to-light) |
| `moving` | none | a `.shade` file that [moves the points](#moved-by-code) of a model |
| `moving_reach` | 1 | how many meters that code may carry a point away from the model, 0 to 100 |

Paths start at the game's folder. See-through and added surfaces are drawn after the solid ones, farthest first, and cast no shadow.

## Packed pictures

Graphics cards read pictures packed in blocks of 4 by 4 pixels, which take less of their memory and are drawn faster. Lathe packs the pictures of materials and models itself:

| `packing` | Bytes a pixel | For |
| --- | --- | --- |
| `fine` | 1 (BC7); on cards without it 1 (ASTC, 4 by 4), or ETC2 with 0.5, or 1 when see-through | nearly every picture; hard to tell from the original |
| `small` | 0.5 (BC1 or ETC2), or 1 (BC3 or ETC2) when any of it is see-through; 1 (ASTC) on cards with neither | surfaces seen from afar; gradients may show steps |
| `plain` | 4 | pictures that must stay exact, such as pixel art |

A new or changed picture is shown as it is at once and packed in the background, on all but two of the processor's cores at low priority; it changes places when it is ready. Packed pictures are kept in the game's `.lathe/packed` folder, named by what is in them, so each is packed once and Git leaves them out. When two materials ask for the same picture packed differently, the finer one is used by both. Pictures of sprites, particles, sprites in depth and liquids' and skies' own pictures stay plain, and so does everything on a graphics card that reads neither family. Shipping packs for cards that read BC blocks; on other cards the shipped game shows the originals.

How long the packer searches is the project's `pictures` setting: `quick`, `good` (the default), `best`, or `plain` to pack nothing (`project_set field=pictures value=best`, or Pictures on the Project page of the Settings view). More care never makes a picture worse and never makes it larger. The setting is used the next time the project opens. Shipping packs what is not packed yet and puts the packed pictures into the game's [pack](ship.md#packs) beside the originals.

## Special surfaces

![Car paint, velvet, brushed steel, skin, jade and a row of leaves under one sun](../media/surfaces.png)

A few fields change how light meets the surface. Each works with the sun, every kind of lamp, their shadows and the sky:

| For | Set |
| --- | --- |
| car paint, varnish, wet stone | `coat 1`, and `metal`, `rough` and `bumps` for what lies under it; the coat stays smooth over the bumps |
| velvet, felt, a dusty shelf | `cloth 0.6 0.5 0.7 1`, `rough 1` |
| leaves, paper, a curtain, a lampshade | `through 0.5 0.7 0.2 1` on a thin shape |
| skin, wax, milk, marble | `soft 0.8 0.3 0.2 1`; red reaches farther than blue in skin |
| ears, candles, jade | `soft` and `through` together, with `soft_depth` near the thickness light should pass |
| brushed metal | `stretch 0.8`, turned with `stretch_turn` |
| hair, fur, a horse's tail | `hair 1`, `rough 0.35` |
| [eyes](#eyes) | `coat 1`, `iris 0.25` over a picture with the iris in its middle |

With `soft`, a sun or lamp that casts shadows also reaches into the body: what is left at a point falls with the thickness between it and the light, as the shadow map saw it.

`soft_spread` softens the edges of light and shadow on the body and the light in its small bumps, while its picture stays sharp: about 0.003 for skin, 0.01 for marble or wax. The strongest color of `soft` spreads whole and the others by their share of it, so the edge of a shadow on skin turns red. Half of the light stays within a third of that way and the rest goes a little past it, as in real skin, so pores and wrinkles stay clear while large shadows get a wide, soft edge. Light spreads between the parts of soft things that the camera sees and that are near each other in the scene, never to what lies behind. A view with such a material draws its solid things once more; see-through materials and ones with their own `shading` do not spread light, and code may set `soft_spread` only when the file's own is above 0.

## Hair

![Four heads of dark, chestnut, copper and blond hair with a lamp behind them: a band of shine runs across the strands and light comes through at the crown](../media/hair-light.png)

With `hair 1` a surface answers light as many thin, clear, dyed strands do:

- a clear shine from the outside of the strands, in a band across them,
- a second, wider shine in the hair's own color, from light that turned back inside them; `hair_lift` moves the first toward the tips and the second toward the roots,
- light that comes through from behind, colored by the hair,
- light passed on from strand to strand, more in light hair than in dark.

`color` and `picture` say what color light has after passing through one strand, `rough` how wide the shines are, and `soft_depth` how many meters of hair light passes before about a third is left. Leave `metal` at 0.

Strands run down the picture, from root to tip, as they do on hair cards; `stretch_turn 0.25` makes them run along it. A material's [code](#painted-by-code) can set `made.strand`, the direction from root to tip in the world, for each place. Cut-out hair cards also want `cutout` and `sides both`. Simulated hair takes such a material in the `material` of its [`hair_3d`](physics.md#hair).

## Eyes

![Two rows of five eyes that look left to right: the upper irises look painted on, the lower ones lie behind the clear front, with smaller pupils that turn toward the camera](../media/eyes.png)

The iris of an eye lies behind clear fluid. With `iris` set to its radius in the picture, the view of it is bent as the front of the eye bends it: seen from the side the iris turns toward you and looks deep, instead of looking painted on. `iris_deep` says how deep it lies, and light from one side brightens the far side of the iris, as in a real eye. `coat 1` with `coat_rough 0.02` or so adds the wet front, which stays smooth over the iris and shows the lamps and the sky.

The iris belongs in the middle of the picture and must be round on the model, so the picture may not be stretched there. `tiling` and `offset` can bring it to the middle: `tiling 2 1` with `offset -0.5 0` does on the built-in ball, with the iris on its +x side. In still pictures the iris stays flat.

[Code](#painted-by-code) sees the bent place in `at.uv`, so an iris drawn by code is bent too, and a value of its own for the size of the pupil lets a script widen it in the dark.

## Glass

![Balls of clear, green and amber glass, a block of ice and a frosted pane in front of a brick wall](../media/glass.png)

`glass 1` with `rough 0` makes a window, a bottle, ice or still water, and a higher `rough` frosts it. The color tints the light that passes, and `metal` stops it. Glass is drawn after the solid surfaces, farthest first, and casts no shadow.

Behind the glass shows the picture drawn so far, so it cannot show what lies outside the view or is hidden by something nearer. Pieces of glass seen through each other show, up to four deep; past that, the farthest ones do not show in each other. Pieces side by side do not count toward the four.

## Wind

![A meadow of grass cards and trees of leaf cards with a gust passing over it](../media/wind.png)

Put a `wind_3d` on an entity, or make one with Entity, 3D object, Sky and weather, Wind, and turn it to where the wind should blow. Every material with one of these two then moves, on solids and models, in the picture and in its shadow:

| Part | Meaning |
| --- | --- |
| `sway` | how many meters the top of the mesh leans in a wind of strength 1; the foot stays where it is and the part between bends |
| `flutter` | how many meters leaves shake out of their surface in the same wind |

```
picture "pictures/grass.png"
cutout 0.4
edges clamp
through 0.55 0.75 0.2 1
sway 0.35
```

| Field of `wind_3d` | Default | Meaning |
| --- | --- | --- |
| `strength` | 1 | multiplies both, 0 for still air, up to 10; a script can raise it for a storm |
| `gusts` | 0.5 | how much the wind rises and falls as gusts travel over the scene, 0 to 1 |
| `pace` | 0.3 | how many gusts pass in a second |
| `reach` | 0 | how many meters from its entity it blows, easing off toward the edge; 0 blows over the whole scene |
| `outward` | 0 | with a reach, how much of it blows away from the entity on every side instead of where it faces: 1 for the air under a helicopter, 0 for a fan |
| `speed` | 4 | how many meters a second air of strength 1 moves [cloth](physics.md#cloth), [hair](physics.md#hair) and [particles](play.md#particles) with a `wind` of their own; 0 leaves them alone |

Of several winds without a `reach`, the one with the smallest stable id is used. Winds with one add to it, each around its own entity, so a fan, a vent or a landing helicopter moves only what is near it. The four nearest to each camera count. Gusts and their pace come from the wind over the whole scene, or without one from the first of the others.

The same wind blows every cloth and head of hair in the scene, at 4 meters a second unless you change `speed`. To sway grass and leave cloth hanging still, set `speed` to 0.

![A drone hovering over a round landing pad in a field of tall grass, its air pressing the grass away on every side, carrying off orange smoke and holding out a red flag](../media/wind-near.png)

The time is the game's own, so the wind stands still while the game does; the Material view always shows a light wind.

For grass and leaves use a `mesh_3d` of shape 7, a card, with a cut-out picture. Thousands of them are drawn in a few calls. A mesh bends only where it has points: a card or a cube slants, a blade with a few rows of points curves. A shadow ring is drawn again for the wind only when the material can move further than one of its texels, so distant shadows cost nothing extra.

![Feather flags and reeds leaning in the wind beside a still pool that mirrors them leaning the same way](../media/wind-rays.png)

Where a graphics card traces rays, [mirrors](play.md#traced-reflections), thrown light and [traced shadows](play.md#shadows) meet swaying things where the wind has them. In each view the nearest 1,024 of them bend for rays, up to two million triangles in a frame. Farther ones stand still in mirrors and cast through the shadow pictures.

## Liquids

![A flask of wine, a glass of beer, a tank of water and a jar of honey, the ones just pushed leaning in their glass](../media/liquids.png)

Add a `liquid_3d` to a closed mesh or model and it shows only the part below its level, with a flat surface on top. The surface leans when the entity is pushed, tipped or stopped, swings and comes to rest. It is a drawing effect: nothing pours out.

| Field | Default | Meaning |
| --- | --- | --- |
| `fill` | 0.5 | how much of the shape's height the liquid reaches, 0 to 1; a script can drain or fill it |
| `sway` | 1 | how far it leans when it is moved; 0 keeps it level |
| `pace` | 2 | how many times a second it swings; a wide tank is slower than a glass |
| `damping` | 0.15 | how fast it calms down; honey is near 1 |
| `top` | 1 1 1 0.25 | the color of its surface seen from above; the opacity says how much of it shows |

For a bottle, put the liquid and a slightly larger shape with a `glass` material under one entity, and move that entity. The liquid's own material may be solid like milk, `see_through`, or `glass` like wine. Code of the material reads `at.below`, the meters below the surface, for foam or sediment:

```
surface paint ( surface made, surface_place at ) {
	float foam = 1.0 - smoothstep ( 0.1, 0.12, at.below );
	made.color.rgb = lerp ( made.color.rgb, float3 ( 0.95 ), foam );
	made.glass *= 1.0 - foam;
	return made;
}
```

Parts of a model that bend with a skeleton are drawn whole. A thing standing in the liquid is hidden by the far wall of the shape, not by the surface.

## Layers

![Brick with moss and snow laid over it, and steel with rust and snow, all placed by one picture](../media/layered.png)

A material can wear up to three others, such as moss, rust or snow over stone:

```
from "materials/stone.material"
layer1 "materials/moss.material"
layer2 "materials/snow.material"
layers "pictures/where.png"
layer_edge 0.6
```

The red of `layers` says where the first layer lies, green the second and blue the third; without a picture they lie everywhere. That picture is stretched once over the whole shape, whatever the `tiling`, while each layer keeps its own pictures, tiling and shine. The code, the `blend` and the layers of a layer are not used. Code of the material itself runs after its layers, on top of them.

## Finishes

![Ten steel tubes in the same three paints, each worn, placed and stickered its own way](../media/finishes.png)

A `finish_3d` paints one item its own way: a paint over the material it has, worn by use, placed by a seed, with up to four stickers. The paint is an ordinary material file, so any material can be one. Everything is painted once into two pictures on the graphics card and kept, and items that look the same share them.

| Field of `finish_3d` | Default | Meaning |
| --- | --- | --- |
| `paint` | none | the material painted over the one in `material_3d` |
| `wear` | 0 | how much of the paint is gone, 0 to 1 |
| `seed` | 0 | any number; another one places the paint and its specks another way |
| `detail` | 1024 | how many texels the pictures are across, 64 to 4096, rounded down to a power of two |
| `sticker_rough` | 0.35 | 0 for glossy stickers, 1 for paper ones |
| `sticker_1` to `sticker_4` | none | pictures stuck over the paint, each over the one before |
| `place_1` to `place_4` | 0.5 0.5 0.25 0 | the sticker's middle across and down the item's picture, its size, and its turn in degrees |
| `scrape` | 0 0 0 0 | how much of each sticker is scraped off, 0 to 1 |

These parts of a material say how it is painted on items, and do nothing elsewhere:

| Part | Default | Meaning |
| --- | --- | --- |
| `cover` | none | where on the item paint may go, in the picture's red; keep a grip or a lens bare with it |
| `worn` | none | where paint wears off first, white first; without it the paint wears in specks |
| `worn_edge` | 0.1 | how soft the edge of the worn places is |
| `vary_size` | 0 | how much larger or smaller a seed may make the pattern; 0.2 is a fifth |
| `vary_turn` | 0 | how many degrees a seed may turn it to either side |
| `vary_place` | 0 | how far a seed may slide it; 1 is anywhere |

`cover`, `worn` and the stickers follow the item's own picture coordinates, and so does the paint, repeated by its `tiling`. The paint gives color, metal and roughness; bumps, glow and the rest stay the item's. Up to 256 MB of finishes are kept, and the ones unseen for longest make room. A finish of 1024 texels takes 11 MB, so use 256 for things that stay small on screen. Every new value paints a new finish, so change `wear` in steps, not each frame.

## Painted by code

![A wall and bricks grown over with moss, snow on a ball, lava and a glowing rim, each painted by a few lines of code](../media/painted.png)

`code "shaders/moss.shade"` gives a material to a function of your own. It runs at every pixel the material covers, after the fields and pictures above are read and before the light falls on it, so it decides what the surface is and the engine still lights and shadows it:

```
[material] uniform moss {
	float3 moss_color;
	float height;
}

[material] texture2d speckle_data;

surface paint ( surface made, surface_place at ) {
	float specks = sample ( speckle_data, mesh_picture_filter, at.uv * 4.0 ).r;
	float grown = smoothstep ( 0.3, 0.7, at.normal.y * specks * moss.height );
	made.color.rgb = lerp ( made.color.rgb, moss.moss_color, grown );
	made.rough = lerp ( made.rough, 1.0, grown );
	return made;
}
```

| `surface` | Meaning |
| --- | --- |
| `color` | color and opacity |
| `metal`, `rough` | as the fields |
| `bump` | the direction the surface faces, as in a normal map: toward the picture's right, toward its top, and straight out of it |
| `glow` | light the surface gives off |
| `shade` | how open it is to light from all around, 0 to 1 |
| `coat`, `coat_rough`, `cloth`, `cloth_rough`, `through`, `soft`, `soft_depth`, `soft_spread`, `stretch`, `stretch_turn` | as the fields |

| `surface_place` | Meaning |
| --- | --- |
| `world` | where the pixel is in the scene, in meters |
| `normal` | which way the surface faces, before bumps |
| `toward_eye` | the direction to the camera |
| `uv` | the place in the picture, after `tiling` and `offset` |
| `time` | the seconds the game has run |
| `own` | the four numbers of the entity ([below](#numbers-of-one-entity)) |
| `tint` | the color kept in the model's points ([below](#colors-in-the-points-of-a-model)), 1 1 1 1 where there is none |
| `below` | meters below the surface of a liquid ([above](#liquids)), 0 elsewhere |
| `quality` | the scene's [quality level](play.md#quality-levels): 0 low, 1 medium, 2 high |

A material sets what the code reads by name: `set height 1.5`, `set moss_color 0.2 0.4 0.1` or `set speckle_data "pictures/specks.png"`. What it leaves out is 0, or a white picture. One uniform of `float` to `float4` values and eight pictures fit in a material. A `float3` or `float4` whose name ends in `color` is a color and gets a swatch in the editor; a picture whose name ends in `_data` holds plain numbers instead of colors. `import "shaders/noise.shade";` brings in another file, by its path in the game's folder, and materials made from one another inherit the code and its values.

`[own] float grown;` outside the functions is a variable that every function of the file can read and write. Each pixel has its own, which starts at 0, so work done in one function can be used in another without passing it along. It can be a number, a vector, a matrix, a struct or an array of them.

Saving the file changes the scene a moment later: the code is read and compiled on another thread, and until it is ready the scene keeps the code it had, or shows the material's own fields and pictures when it had none. The Material and Material Graph views wait for code the same way: they stay usable and keep the values and the count of steps they showed until the new ones are ready. When the code has a mistake, the Material view shows its file, line and reason, and the scene keeps the last code that worked.

With a `cutout` above 0, parts the code makes less opaque than that are cut away from the surface and from its shadow, under the sun and under lamps:

![A tea room with carved wooden screens and a pierced lantern: the sun throws the pattern of the screens across the floor, and the lantern throws round spots of light on the walls](../media/code-shadows.png)

- In a shadow, `toward_eye` points to the light, and the layers of a layered material are left out before the code runs.
- Code that reads the time has its shadow drawn again every frame, for every light that reaches it. Other shadows are kept until something moves.

## Its own answer to light

![A toy harbor in flat tones: every house, boat and rock has a lit side, a middle tone and a blue shadow with hard edges](../media/drawn.png)

`shading "shaders/drawn.shade"` replaces how a surface gives light back, for a look drawn in two tones, velvet, or anything the fields above cannot give. The file has one function, which runs for the sun and for every lamp that reaches the pixel, and what it returns is added up:

```
[material] uniform tones {
	float3 shadow_color;
	float edge;
}

float3 respond ( surface made, surface_place at, light_ray ray ) {
	float lit = max ( dot ( ray.normal, ray.toward_light ), 0.0 ) * ray.open;
	return made.color.rgb * ray.color * lerp ( tones.shadow_color, float3 ( 1.0 ), smoothstep ( tones.edge, tones.edge + 0.02, lit ) );
}
```

| `light_ray` | Meaning |
| --- | --- |
| `normal` | which way the surface faces, bumps included |
| `toward_light`, `toward_eye` | the directions to the light, for a lit area to its middle, and to the camera |
| `color` | the light that would arrive with nothing in the way, facing it straight |
| `open` | how much of it arrives: 0 in shadow and on the side turned away, 1 in the open |

`made` is the surface after its pictures, layers and code, and `at` its place, as for [code](#painted-by-code). The function also runs on the side turned away and in shadow, so a drawn shadow can keep a color; it runs for each light, so that color adds up too. It has values and pictures of its own like other code, set with `set`. Light from the sky, mirrors, glow and fog stay the engine's; a high `rough` keeps the sky's reflection out of a drawn look. A material can have both `code` or a graph and `shading`, and materials made from it inherit both.

## Moved by code

![Jellyfish pulsing over a sea floor, two rays gliding with bent wings and weed leaning in the current, each moved by a few lines of code](../media/deep.png)

`moving "code/drift.shade"` names a function that says where each point of a model goes, for things that swim, breathe, ripple or grow without a skeleton:

```
[material] uniform drift { float strong; }

float3 move ( moving_point from ) {
	float turn = from.time * 0.8 + from.middle.x * 0.6;
	return from.at + float3 ( sin ( turn - from.at.y ), 0.0, 0.0 ) * from.at.y * drift.strong;
}
```

| `moving_point` | Meaning |
| --- | --- |
| `at` | where the point is in the model, in the model's own meters |
| `normal` | which way the surface faces there |
| `uv` | the point's place in the picture, before `tiling` and `offset` |
| `middle` | where the entity is in the scene, so that neighbors can move apart in time |
| `time` | the seconds the game has run |
| `own` | the four numbers of the entity ([below](#numbers-of-one-entity)) |

What it returns is the point's new place in the model; the entity's position, turn and scale come after. It has values and pictures of its own like other code, set with `set`. A picture is read with `sample_level ( name, mesh_picture_filter, from.uv, 0.0 )`, so a height picture can push a surface out.

The points are moved once a frame, before anything is drawn, so the picture, shadows, mirrors and [traced rays](play.md#traced-reflections) all show the same shape. The way the surface faces is worked out again from the function itself, so light follows the new shape. A model with a skeleton or blend shapes is moved first and bent by its bones after.

- It works on a `model_3d`. A `mesh_3d` has points only at its corners and stays as it is; `sway` and `flutter` move those.
- A model bends only where it has points, and one moved by code keeps all of them however far away it is.
- Set `moving_reach` to the farthest the code carries a point. Shadows use it to find things that reach into a light from outside.
- Up to a million points and 64 files of code are moved in a frame. What does not fit is drawn still, and the Console says so.
- Physics, clicks in the editor and [stills](play.md#stills) use the model as it is in its file.

Saving the code changes the scene, and after a mistake the last code that worked goes on, as for [code](#painted-by-code).

## Live pictures

A `live_picture` on any entity keeps a picture that a compute shader of the game makes anew from what it was a step before: ripples on a pond, spreading fire, snow filling with tracks, a pattern that grows. Any picture field or code picture of a material shows it as `live:` and its name, such as `picture "live:pond"`. A light [shines through it](play.md#light-through-pictures-and-profiles) the same way.

![A pond whose ripples are a live picture: rings widen from where drops fell, cross each other and break up the sun's reflection](../media/live.png)

| Field | Default | Meaning |
| --- | --- | --- |
| `name` | empty | what materials and lights call it |
| `file` | empty | the `.shade` file with its `live` function, or a `.wires` graph |
| `own` | 0 0 0 0 | four numbers the code reads |
| `width`, `height` | 256 | its size in pixels, 8 to 4096; a new size starts it over |
| `rate` | 60 | steps a second; 0 makes it once and keeps it |

The function runs on the graphics card for every pixel at each step and returns what the pixel holds next:

```
float4 live ( float4 before, live_place at ) {
	float around = before_at ( at.cell + int2 ( 1, 0 ) ).r + before_at ( at.cell - int2 ( 1, 0 ) ).r + before_at ( at.cell + int2 ( 0, 1 ) ).r + before_at ( at.cell - int2 ( 0, 1 ) ).r;
	float height = ( around * 0.5 - before.g ) * 0.99;
	float drop = length ( float2 ( at.cell ) - at.own.xy ) < at.own.z ? 1.0 : 0.0;
	return float4 ( height + drop, before.r, 0.0, 1.0 );
}
```

| `live_place` | Meaning |
| --- | --- |
| `cell`, `size` | which pixel this is, and how many there are |
| `uv` | the same place from 0 to 1 |
| `time`, `step` | seconds since the first step, and seconds from one step to the next |
| `count` | how many steps came before; at 0 everything before is 0 |
| `own` | the component's four numbers |

`before_at ( cell )` reads what any pixel was, and goes on at the other side past an edge. The four channels hold numbers of any size and sign, and those shown as a color are light, so 0.25 is a quarter of white. The steps follow the game's clock: a slow frame makes up to 8 of them, and what is further behind is skipped. Up to 16 live pictures work at once, each only while a view shows its scene. They live on the graphics card alone, so the game's own code cannot read them and a saved game does not hold them. A mistake in the code is told in the Console, and the last code that worked goes on.

A live picture can also be drawn as a [graph](#material-graphs) instead of written. `graph_new path=graphs/mist.wires for=live` makes one with a `live` node, which says what the picture holds next, and shows it in the Material Graph view. The nodes for numbers, shapes, vectors and patterns all work in it, `own` gives the component's four numbers, and the Live picture group has what the picture held a step ago and where the pixel is. Values are fixed in the graph: a name does not make them settable, and the nodes that read picture files work in materials only.

## Live buffers

A `live_buffer` on any entity keeps rows of numbers that a compute shader of the game makes anew at each step, up to a million of them: the places of a swarm, the springs of a carpet of grass, the heights of a field. The code of materials reads them, both the code that [paints](#painted-by-code) and the code that [moves points](#moved-by-code).

![Four thousand folded paper birds stream over a lake at dusk in one long ribbon: a live buffer steers each by its neighbors, and one model takes its places from the rows](../media/live-buffer.png)

| Field | Default | Meaning |
| --- | --- | --- |
| `name` | empty | what materials call it |
| `file` | empty | the `.shade` file with its `live_row` and its `live` function |
| `own` | 0 0 0 0 | four numbers the code reads |
| `rows` | 1024 | how many rows it has, 1 to 1048576; a new count starts it over |
| `rate` | 60 | steps a second; 0 makes it once and keeps it |
| `given` | empty | four numbers a row that the game hands over, up to 65536 rows |

The file says what a row holds, up to 256 bytes, and how the next one follows from the last. This one lets stalks lean away from what walks among them and spring back:

```
struct live_row {
	float2 lean;
	float2 speed;
}

live_row live ( live_row before, row_place at ) {
	float2 mine = float2 ( float ( at.row % 64u ), float ( at.row / 64u ) ) * 0.25;
	float2 push = float2 ( 0.0, 0.0 );
	for ( uint i = 0u; i < given_count ( ); i++ ) {
		float2 away = mine - given_at ( i ).xz;
		push += away * exp ( -4.0 * dot ( away, away ) );
	}
	before.speed += ( push * 90.0 - before.lean * 40.0 - before.speed * 3.0 ) * at.step;
	before.lean += before.speed * at.step;
	return before;
}
```

| `row_place` | Meaning |
| --- | --- |
| `row`, `rows` | which row this is, and how many there are |
| `time`, `step` | seconds since the first step, and seconds from one step to the next |
| `count` | how many steps came before; at 0 everything before is 0 |
| `own` | the component's four numbers |

`row_at ( i )` reads what any row was a step ago, and `given_at ( i )` what the game handed over, such as where the players stand. A system fills `given` like any other list of a component, and the next step reads it.

A material's code names the buffer with the same `live_row`, best kept in a file that both import, and the material says which one it is:

```
import "code/stalks_row.shade";

[material] buffer < live_row > stalks;

float3 move ( moving_point from ) {
	uint mine = uint ( from.own.x );
	float2 lean = stalks [ mine ].lean * from.at.y * from.at.y;
	return from.at + float3 ( lean.x, 0.0, lean.y );
}
```

```
moving "code/stalks_bend.shade"
set stalks "live:meadow"
```

A row past the end reads the last one. A name that no buffer has, or a `live_row` of another size, reads zeros, and the Console names the second. A buffer counts as one of the eight pictures a material's code can have, and 2D materials have none. Everything else is as for live pictures: a slow frame makes up to 8 steps, up to 16 buffers work at once and only while a view shows their scene, and the rows stay on the graphics card, so the game's own code cannot read them back.

![A live picture as a graph: the place of a pixel and the time go into noise, and the noise is the picture's color](../media/live-graph.png)

## Material graphs

![The Material Graph view with a mossy stone: noise and cells mixed into its color, roughness and bumps](../media/material-graph.png)

A graph paints a material with nodes in place of written code. It is a `.wires` file, named where a `.shade` file would be: `code "graphs/moss.wires"`. Everything said above about code holds for it: it runs at every pixel after the material's own fields and pictures, its named values are set with `set`, saving it changes the scene, and a mistake keeps the last graph that worked.

```
lathe wires 1
@1 surface 600.0 0.0
@1 color from @2
@1 rough 0.8
@2 mix 300.0 40.0
@2 a 0.3 0.3 0.32
@2 b from @3
@2 share from @4
@3 color 0.0 80.0
@3 name "moss"
@3 value 0.2 0.4 0.1 1.0
@4 noise 0.0 200.0
@4 size 0.5
@4 detail 4.0
```

A line with a kind and two numbers puts a node at that place in the view. The lines after it say what each input has: up to four numbers, or `from` another node and, when that node gives more than one thing, the name of the output. An input left out has its usual value; an input of the `surface` node left out keeps what the material says. Only the nodes that lead to the surface are run.

Numbers fit themselves to where they go. One number fills every part of a color or place, a longer value gives its first parts, and a shorter one gets zeros, with 1 for opacity.

| Group | Nodes |
| --- | --- |
| Surface | `surface`: what the material is in the end; anything left alone keeps the material's own value<br>`start`: what the material's own fields and pictures say |
| Values | `number`: one number; with a name, each material can set its own<br>`numbers`: one to four numbers; with a name, each material can set its own<br>`color`: a color; with a name, each material can set its own |
| Pictures | `picture`: the colors of a picture<br>`data`: the numbers of a picture that is not color, such as a mask or a height<br>`bumps`: a normal map, as the direction the surface faces<br>`deepen`: moves the picture's place as if a height picture, white high and black low, were carved this many meters into the surface |
| Places | `place`: where the pixel is and which way it faces<br>`time`: the seconds the game has run<br>`own`: the four numbers of the entity<br>`move`: repeats and shifts a picture's place<br>`turn`: turns a picture's place about its middle, in degrees |
| Math | `add`: a and b together<br>`take`: a without b<br>`times`: a times b<br>`over`: a by b, and 0 where b is 0<br>`power`: a to the power of b, with a held at 0 or more<br>`least`: the smaller of two<br>`most`: the larger of two<br>`whole`: the whole number at or below<br>`left`: what is above the whole number, from 0 to just under 1<br>`size`: the size of a number, never below 0<br>`root`: the square root, and 0 below 0<br>`sine`: a wave from -1 to 1 that repeats every 1<br>`cosine`: the same wave a quarter ahead |
| Shaping | `mix`: from a to b by a share from 0 to 1<br>`invert`: 1 without a<br>`hold`: never below least or above most<br>`range`: stretches the numbers from low to high onto 0 to 1, and holds the rest there<br>`ease`: as range, with a soft start and end<br>`above`: 1 where a is at or above the edge and 0 elsewhere<br>`quality`: another way of doing it for each quality level, of which only one is worked out; one left alone takes the next better<br>`gray`: how bright a color is to the eye<br>`vivid`: 0 makes a color gray, 1 keeps it and more makes it stronger |
| Vectors | `split`: the numbers of a color or a place one by one<br>`join`: up to four numbers as one<br>`dot`: how far two directions agree, from -1 to 1<br>`cross`: the direction square to both<br>`unit`: the same direction at a length of 1<br>`length`: how long it is<br>`apart`: how far apart two places are<br>`rim`: 0 where the surface faces the eye and 1 at its edge |
| Patterns | `noise`: soft random patches in space, from 0 to 1, about this many meters across<br>`cells`: cells like stones or scales: how far it is to the nearest middle, how far to the edge, and a random number for each<br>`checks`: squares of 0 and 1<br>`bricks`: 1 on a brick and 0 in the gap, with a random number for each brick<br>`band`: soft stripes from 0 to 1 along a number |
| Parts | `part`: another graph used as one node, with its own inputs and outputs<br>`input`: what this graph is given when another uses it<br>`output`: what this graph gives back when another uses it<br>`formula`: a sum you type, such as `a * sin ( b )`; each name in it is an input<br>`function`: a function in a `.shade` file, with what it takes as inputs |
| Filter | `filter`: what the picture becomes; a graph with this node is a [filter](play.md#your-own-filters) and not a material<br>`seen`: the color of what the camera shows, here or at another place<br>`screen`: where the pixel is, and how many pixels the picture has<br>`ahead`: how many meters in front of the camera the solid surface is<br>`marked`: the number of the nearest thing with a `mark_3d`, and how far it is<br>`carried`: the picture the `filter_3d` names |
| Live picture | `live`: what the picture holds next; a graph with this node is a [live picture](#live-pictures) and not a material<br>`before`: what the picture held a step ago, here or some pixels away<br>`spot`: where in the picture the pixel is, how many pixels it has, and 1 at the first step only |

`number`, `numbers`, `color`, `picture`, `data`, `bumps` and `deepen` may have a `name` of lowercase letters, digits and underscores. Each material that uses the graph can then set its own: a color named `moss` is set with `set moss_color 0.1 0.3 0.1 1`, and a data picture named `wear` with `set wear_data "pictures/wear.png"`. A material that sets nothing gets what the graph holds.

`deepen` makes bricks and cobbles look carved in as the camera passes: join its `uv` to the pictures that should follow. It looks along 24 steps into the height picture, so steep views of deep carvings show steps, and the outline of the mesh stays as it is.

![A cobbled road in two halves of one material: on the left the stones look painted on, on the right deepen carves them in, so they rise and hide what lies behind them](../media/carved.png)

`quality` follows the scene's [quality level](play.md#quality-levels). Join a rich pattern to `high` and a plain color to `low`: what only the other levels need is skipped at every pixel, and the change comes at once when the level does. In a live picture it always takes `high`.

Materials of other programs come in as graphs too, from [MaterialX documents](importing.md#materialx).

A graph with `input` and `output` nodes can be used in others as one `part` node. The part has an input for each `input` and an output for each `output`, by their names, and changing the file changes every graph that uses it. Parts may be up to eight deep.

![A graph that paints two rusted colors in stripes, using one part for both](../media/graph-parts.png)

![The part itself: a color and an amount go in, the rusted color and its roughness come out](../media/graph-part.png)

A `formula` node saves a row of small nodes. Its formula is one expression of the [shader language](#painted-by-code), and every name in it becomes an input as wide as what is joined to it: `lerp ( dry, wet, saturate ( water * 2.0 ) )` has the inputs `dry`, `wet` and `water`, and gives a color when `dry` and `wet` are colors. It holds up to 16 names.

For more than one line, point a `function` node at a `.shade` file and name the function; without a name it is the first in the file. Each thing the function takes is an input, what it returns is the output `result`, and each `out` is one more output. All of them are `float` to `float4`. Saving the file changes the graph's inputs and the scene at once.

```
@5 function 0 260
@5 file "shaders/tools.shade"
@5 function "weathered"
@5 amount 0.4
```

![A graph for weathered copper: noise goes through a quality node into a function from a file, and a formula mixes two colors by what it returns](../media/graph-nodes.png)

### The Material Graph view

Window > Art > Material Graph shows a graph beside a list of every node. Click a name in the list to add it. Drag from the dot of an output to an input to connect them; drag a wire off its input to move it, or let it go over nothing to take it out. Drag a node by its head, drag the ground to move the view and turn the wheel to zoom. The picked node's values are at the top of the list. A red border marks the node a mistake is in. The number of steps at the top is how many instructions the whole surface takes, light and shadows included, with loops counted once.

| Action | Does |
| --- | --- |
| `graph_new path=graphs/moss.wires` | Makes a graph and shows it; with `for=filter`, one that filters the whole picture, and with `for=live`, one that makes a live picture |
| `graph_open path=graphs/moss.wires` | Shows one |
| `graph_add path=graphs/moss.wires kind=noise x=0 y=200` | Adds a node; the result is its number |
| `graph_link path=graphs/moss.wires from=4 output=noise to=2 input=share` | Connects two nodes |
| `graph_set path=graphs/moss.wires node=2 part=a value="0.3 0.3 0.32"` | Sets an input, or a node's `value`, `name`, `picture`, `file`, `function` or `formula`; an empty value takes it, or its wire, out |
| `graph_move path=graphs/moss.wires node=2 x=300 y=40` | Moves a node |
| `graph_remove path=graphs/moss.wires node=4` | Takes a node and its wires out |

## Numbers of one entity

`own` of a `material_3d` holds four numbers that belong to that entity alone, and code reads them as `at.own`. A hundred crates can share one material and still each show their own damage:

```
surface paint ( surface made, surface_place at ) {
	made.color.rgb = lerp ( made.color.rgb, float3 ( 0.02 ), at.own.x );
	return made;
}
```

A script or an animation may change them at any time. Meshes with different numbers are still drawn together.

![A yard of crates sharing one material, each with its own paint and wear from its four numbers](../media/own-numbers.png)

## Colors in the points of a model

A glTF, FBX, COLLADA, OBJ, PLY, STL or USD model may carry a color in each of its points, painted in the program that made it. Lathe multiplies it into the material's color, mixed smoothly from point to point, as glTF defines it. The fourth number multiplies the opacity, so it can cut holes in a material with `cutout`. This works with the model's own material and with one from the game's folder, and exporting the model as glTF or FBX writes the colors out again. A USD mesh that has a material of its own shows only that.

Code reads the same color as `at.tint`, and the Point color node of a graph gives it too. Models often use these colors to say where something is and not what color it has, such as how far moss has grown. The code then sets the color itself:

```
surface paint ( surface made, surface_place at ) {
	made.color.rgb = lerp ( float3 ( 0.3, 0.3, 0.32 ), float3 ( 0.1, 0.25, 0.05 ), at.tint.r );
	return made;
}
```

![Three rocks in the Game view: one painted in its points, one whose points hold how far moss has grown, and the same rock with a material whose code turns those amounts into stone and moss](../media/point-colors.png)

## Values of one entity

A `values_3d` beside the `material_3d` of a mesh or model changes up to four numbers or colors of the material for that entity alone, by name: a field such as `rough`, `color` or `glow_strength`, or a value its code or graph names. A script can open one door's lock light and leave the others red:

```
[[lathe::system ( tick )]] void doors_show ( lathe::query < const door, lathe::values_3d > doors ) {
	for ( auto [ state, values ] : doors )
		values.value_1 = state.open ? lathe::vector4 { 0.1f, 1.0f, 0.2f, 1.0f } : lathe::vector4 { 1.0f, 0.1f, 0.1f, 1.0f };
}
```

Here `name_1` is `glow`, typed in the inspector. A number uses the value's `x`. Fields are held in their range. `coat`, `cloth`, `through`, `soft`, `soft_spread`, `stretch` and `glass` can only be changed where the material has them above 0, and choices, pictures and layers cannot be; a name that does not fit is told of in the Console. Things with the same values are drawn together. An entity with a `finish_3d` keeps its finish and leaves the values out.

## Materials in 2D

Add a `material_2d` to a shape, a sprite, a tile map, grains or a `ribbon_2d` and set its `file`, and the same `.material` files work in 2D: the material's `color` multiplies the entity's, its `glow` is added, and its code or graph paints every pixel. A few lines make water ripple, a hit flash white or a ghost dissolve:

```
[material] uniform ripple { float strong; }

surface paint ( surface made, surface_place at ) {
	float2 moved = at.uv + float2 ( sin ( at.world.y * 8.0 + at.time * 3.0 ) * ripple.strong, 0.0 );
	made.color = surface_picture ( moved );
	return made;
}
```

`surface_picture` reads the entity's own picture at another place, and in 3D the material's. In 2D `at.world` is the place in the scene, with the entity's depth as its third number, and `at.own` holds the four numbers of `material_2d.own`. A sprite on a sheet has its frame in the picture's own coordinates, so a place moved far enough shows the frame beside it.

There is no light from all around in 2D, so `metal`, `rough`, bumps, coats and layers change nothing by themselves; 2D lights fall on the result as on any sprite. `cutout` cuts holes, `blend add` adds light, and anything else blends by its opacity. A plain shape shows the material's `picture`, with `tiling` and `offset`. A sprite, tile map or ribbon keeps its own picture unless the material says `flat_picture material`: then a sprite shows the material's in full where its frame would be, a tile map shows it in each cell and a ribbon runs it along the outline. Each run of neighbors with one material and the same `own` is one draw call, and drawing it asks for a call apart from the plain sprites around it.

**Use on selected** in the Material view and `material_use` give a 2D entity a `material_2d`.

## Values shared by the whole scene

A material can follow numbers the scene holds. Add a `shared_value` to any entity, give it a one-word `name` and a `value`, and write that name after the numbers of a field or of a `set` line:

```
rough 0.8 shared wetness
color 0.7 0.1 0.1 1.0 shared team_color
set height 1.5 shared moss_height
```

When the value changes, in the editor or from a script, every material that names it changes in the next picture, so one number can wet a whole street. A field with one number takes the value's `x`, a color its red, green, blue and opacity, both held in the field's range. The numbers in the file are used where the scene has no such value. In the Material view, the link button at the end of a row opens a line for the name.

![A garage where paint, felt, scales, glass, floor, wall stripes and a light tube all follow one shared color, open in the inspector](../media/shared-values.png)

## Materials made from others

`from "materials/brick.material"` starts from another material: every field the file does not set comes from that one, and so on up. A wall that differs from the brick only in its tiling is three lines long, and follows when the brick changes. A material cannot be made from itself, directly or through others.

## Made from pictures of a surface

Scanned and painted surfaces come as several pictures with one name: `wall_color.png`, `wall_normal.png`, `wall_rough.png`. Pick any of them in the Content view and press the material mark in the strip below, or run `material_gather path=art/wall_color.png`, and Lathe makes `wall.material` beside them. Given a folder it makes one for each surface in it. A material that is there already stays as it is.

![A stone material made from three pictures that share a name, open in the Material view](../media/material-gather.png)

| The name ends in | Used as |
| --- | --- |
| `color`, `basecolor`, `albedo`, `diffuse`, `diff`, `col` | The color |
| `normal`, `normalgl`, `nor_gl`, `nrm` | Bumps |
| `normaldx`, `nor_dx` | Bumps whose green points down, turned over by a [graph](#material-graphs) |
| `roughness`, `rough` | Roughness |
| `gloss`, `smoothness` | Roughness the other way around |
| `metallic`, `metalness`, `metal` | Metal |
| `ao`, `occlusion` | Shade |
| `orm`, `arm` | Shade, roughness and metal in one [packed picture](#packed-pictures) |
| `emissive`, `emission` | Glow |
| `opacity`, `alpha`, `mask` | Holes, cut at half |
| `height`, `displacement` | Not used |

Capital letters do not matter, spaces and dashes count as underscores, and a size at the end, such as `_4k`, is kept in the material's name.

## The Material view

![The Material view with a brick material on a ball and a row for each of its fields](../media/material-view.png)

Double click a `.material` file in the Content view, or pick **New material** in the Game menu. The preview shows the material on a ball, cube, cylinder or ring; drag it to turn the shape. Below it every field has a row: drag or type a number, click a color to pick one, type a picture's path or browse for it. The arrow at the end of a row takes the field out of the file again, so the other material's value or the default shows. The scene follows while you drag, the file is written when you let go, and each change is one step to undo.

**Use on selected** puts the material on the selected entity, and **New from this** makes a material that starts from the open one.

**Starter**, at the end of the rows, makes a new material with a finished look to change: car paint, brushed metal, cloth, skin, glass, water, a screen, mossy stone, bricks, marble, lava, or a look drawn in two tones. Those that need a graph or code of their own get it beside them under the same name, and their colors and numbers are in the material's rows. A screen shows the material's `picture`. The patterns of water, stone, marble and lava stay where they are in the scene, so they are for things that stand still.

![Twelve balls on two shelves, one for each starter: paint, metal, cloth, skin, glass and water above, a screen, stone, bricks, marble, lava and the drawn look below](../media/starters.png)

| Action | What it does |
| --- | --- |
| `material_open path=materials/brick.material` | Shows a material in the view |
| `material_new path=materials/wall.material from=materials/brick.material` | Makes one, and its folder when there is none; `from` may be left out |
| `material_new path=materials/sail.material starter=cloth` | Makes one from a starter: `paint`, `metal`, `cloth`, `skin`, `glass`, `water`, `screen`, `stone`, `bricks`, `marble`, `lava` or `drawn` |
| `material_gather path=art/wall_color.png to=materials/wall.material` | Makes one from pictures that share a name, or from each such group in a folder; `to` may be left out |
| `material_set path=materials/wall.material field=tiling value="4 2"` | Sets one field |
| `material_clear path=materials/wall.material field=tiling` | Takes a field out |
| `material_code path=materials/wall.material value=shaders/moss.shade` | Names the code that paints it; without `value` it has none |
| `material_knob path=materials/wall.material name=height value=1.5` | Sets a value or picture the code reads; without `value` it is taken out |
| `material_from path=materials/wall.material from=materials/brick.material` | Changes what it is made from; without `from` it stands alone |
| `material_use id=@12 path=materials/wall.material` | Puts it on an entity |

A shipped game takes the materials its scene names, the ones they are made from, all their pictures, layers and code.
