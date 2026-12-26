# Trees

A `.tree` file is the recipe of a tree: how high it grows, how its branches leave the trunk, what its leaves and bark look like. Lathe grows the tree from it when it is needed, so a file of about 700 bytes gives a grown oak, every other oak in the forest and the seedling beside it. A tree is a model like any other: `model_3d` shows it, lamps light it, it casts shadows, and a double click or a drop places it.

![The Tree view with an oak and the rows of its recipe](../media/tree-view.png)

## Making one

Pick **New tree** in the Tree view and a kind to start from: oak, pine, birch, willow, palm, poplar, bush or dead. The file goes into the game's `trees` folder and the view shows what it grows.

- Drag the tree to turn it, and turn the wheel to come closer. The post beside it is 1.8 m high.
- Each row is one part of the recipe. Its slider is finer near the small end, its number can be dragged or typed, and pointing at its name says what it does. The tree follows while you drag, the file is written when you let go, and each change is one step to undo.
- **Variant** walks through the other trees of the same recipe, and the button beside it shows five of them side by side.
- **Detail** shows the same tree as it is drawn farther away.
- **Grow** plays its growth from a seedling.
- **Place** adds the variant on show, **Place 20** a grove in which every tree is another one, and **Use on selected** gives the tree to the selected entity.

![Five variants of one birch side by side](../media/tree-variants.png)

## Growth by rule

A tree has three levels: trunks, branches and twigs, and leaves on the last of them. The rules decide the rest.

1. The trunk grows with the age. A branch begins when the trunk has grown past the place it stands at, stays at that height, and is as long as the time since then allows. Twigs do the same on their branch.
2. An old tree sheds its lowest branches, as many as `clear` says.
3. `crown` sets how long the branches are from the lowest to the highest, such as a cone for a pine or a ball for an oak.
4. `rise` turns a branch toward the light or lets it hang, `bend` curves it, and `gnarl` lets it wander.
5. Whatever may differ is drawn from `seed` and the variant's number. A branch keeps its own draws, so changing the number of branches does not reshape the ones that stay.

The same recipe gives the same tree on every machine.

## Variants, ages and changes in a scene

The path in `model_3d.path` may ask for something else than the file as it is written, after a question mark:

| Path | What it shows |
| --- | --- |
| `trees/oak.tree` | The recipe as it is written |
| `trees/oak.tree?variant=7` | The seventh other tree of it, up to 1000000 |
| `trees/oak.tree?variant=7&age=0.4` | The same tree when it was younger |
| `trees/oak.tree?leaf_fall=0.8&leaf_color=0.5,0.3,0.1` | The tree in autumn |
| `trees/oak.tree?level=2` | The tree with fewer triangles |

Any number, word or color of the recipe can be changed this way, colors with commas between their numbers. A picture can only be named in the file. A script can set the path while the game runs, so a tree can grow, lose its leaves or change with the season; each path that is shown is a mesh of its own, so give trees that look alike the same path.

## Levels of detail

There are four levels. A lower one has fewer sides and rings on its wood, no twigs at the last, and fewer but larger leaf cards, so the crown keeps its outline and its color. Trees far from the camera [lose triangles by themselves](play.md#detail-of-far-models), like every other model. To draw a tree coarser at every distance, name the level in its path, as in `trees/oak.tree?level=2`.

![An oak at its four levels of detail](../media/tree-levels.png)

## Leaves and bark

Leaf cards are painted from the recipe: a sprig of `leaf_sprig` leaves of one of six shapes, each colored somewhere between `leaf_color` and `leaf_mix`. `leaf_length` is how long a leaf is for the length of its card; below 0.3 the leaves stand on side shoots, so one card is a whole twig: the oak's are 55 cm long with 22 leaves of up to 13 cm. `leaf_bend` folds the full tree's cards along the middle and lets their tips hang, so no card is a line from the side; it takes 8 triangles a card instead of 2, and the lower levels stay flat. A card that still turns its edge to the eye fades out in a fine grain, at every level; its shadow stays. Bark is painted in one of five patterns with its bumps, and repeats without a seam. To use pictures instead, name them in `leaf_picture`, `bark_picture` and `bark_bumps`; they must lie in the tree's folder or below it, and keep their own colors. A leaf picture shows a sprig that grows upward, on a clear background.

Light passes through the leaves, so a crown against the sun glows instead of turning black. The smaller sizes of a picture with cut-out parts keep the share that is cut out, so leaves do not thin away with distance. This holds for every cut-out part whose look comes from the model file; one that takes its look from a `.material` file still thins away.

## For code that moves them

The mesh carries four weights for each corner, in `models::model::sways`: how far the trunk bends there, how far the branch does, how far the leaf flutters, and a phase of its own for each branch. All are 0 at the foot of the trunk.

## The actions

| Action | What it does |
| --- | --- |
| `tree_new path=trees/tall.tree kind=pine` | Writes a new recipe and shows it |
| `tree_open path=trees/tall.tree` | Shows a recipe in the Tree view |
| `tree_set path=trees/tall.tree field=height value=22` | Changes one part of it; an empty value takes a picture away |
| `tree_place path=trees/tall.tree count=20 variant=1 x=10` | Places trees, each the next variant, under one entity |
| `tree_use id=@12 path=trees/tall.tree variant=3 age=0.5` | Gives an entity the tree as its model |

A tree may have up to 40,000 branches and 200,000 leaf cards; a recipe that asks for more says which number to lower. A shipped game takes the recipes its scenes name, with their pictures, and grows the trees when they are needed.