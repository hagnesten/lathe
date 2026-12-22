# Materials

![A brick wall, a wire fence, balls of brick, worn paint, gold and lit panels, and a pane of glass, with the wall's material in the Inspector](../media/materials.png)

A material says what a surface is made of: its color, how rough and how metallic it is, its bumps, its glow and whether light passes through it. It is a small text file in the game's folder, so any number of meshes and models can share one, and changing the file changes them all, also while the game plays.

Add a `material_3d` to an entity with a `mesh_3d` or a `model_3d` and set its `file`. The color of the entity's `mesh_3d` multiplies the material's; its `metal` and `rough` are not used then, and neither are the model's own materials.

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
| `bump_scale` | 1 | how deep the bumps look, -16 to 16; below 0 turns them inside out |
| `glow` | 0 0 0 1 | the color of the light the surface gives off on its own |
| `glow_strength` | 1 | multiplies the glow, 0 to 10,000; above 1 it can bloom |
| `glow_picture` | none | where it glows, and in what color |
| `shade` | none | a picture whose red says how open each place is to light from all around |
| `shade_strength` | 1 | how much the shade picture darkens |
| `tiling` | 1 1 | how many times the pictures repeat across and down |
| `offset` | 0 0 | slides the pictures; 1 is a whole picture |
| `cutout` | 0 | parts less opaque than this are cut away, from the surface and from its shadow |
| `blend` | `solid` | `solid`, `see_through` by its opacity, or `add`, which adds its light to what is behind |
| `sides` | `front` | which sides of a `see_through` or `add` surface show, `front` or `both`; a solid surface shows both |

Paths start at the game's folder. See-through and added surfaces are drawn after the solid ones, farthest first, and cast no shadow.

## Materials made from others

`from "materials/brick.material"` starts from another material: every field the file does not set comes from that one, and so on up. A wall that differs from the brick only in its tiling is three lines long, and follows when the brick changes. A material cannot be made from itself, directly or through others.

## The Material view

![The Material view with a brick material on a ball and a row for each of its fields](../media/material-view.png)

Double click a `.material` file in the Content view, or pick **New material** in the Game menu. The preview shows the material on a ball, cube, cylinder or ring; drag it to turn the shape. Below it every field has a row: drag or type a number, click a color to pick one, type a picture's path or browse for it. The arrow at the end of a row takes the field out of the file again, so the other material's value or the default shows. The scene follows while you drag, the file is written when you let go, and each change is one step to undo.

**Use on selected** puts the material on the selected entity, and **New from this** makes a material that starts from the open one.

| Action | What it does |
| --- | --- |
| `material_open path=materials/brick.material` | Shows a material in the view |
| `material_new path=materials/wall.material from=materials/brick.material` | Makes one, and its folder when there is none; `from` may be left out |
| `material_set path=materials/wall.material field=tiling value="4 2"` | Sets one field |
| `material_clear path=materials/wall.material field=tiling` | Takes a field out |
| `material_from path=materials/wall.material from=materials/brick.material` | Changes what it is made from; without `from` it stands alone |
| `material_use id=@12 path=materials/wall.material` | Puts it on an entity |

A shipped game takes the materials its scene names, the ones they are made from and all their pictures.
