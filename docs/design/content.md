# Assets

`src/content` turns the files a developer makes into what the engine loads. Source files stay in their own formats in the project; everything derived from them is cached and can be rebuilt at any time.

## In a project

| Thing | Where | Notes |
| --- | --- | --- |
| Source file | Anywhere under the project's `content` folder | `rock.png`, `hero.glb`, `theme.wav`, `level.scene` |
| Sidecar | Beside it, `rock.png.asset` | Lines format. Holds the asset's permanent id and its import settings. Checked into version control. Created the first time the file is seen. |
| Cache | `.lathe/cache` in the project, or a shared folder | Derived data, addressed by hash. Never checked in. Safe to delete. |

An asset is referred to by its id (128 bits, random, stored in the sidecar), never by its path, so files can be moved and renamed freely. One source file may produce several assets (a model file holds meshes, materials, clips); each has its own id, derived from the file's id and the sub-object's name.

## The database

`src/content/database` knows every asset: id, kind, source path, settings hash, what it depends on and what depends on it. It is built by scanning sidecars and kept current by the file watcher. It answers: where is this id, what uses this asset, what does this asset use, what is unused, what is missing.

## Importing and cooking

| Step | Does | Output |
| --- | --- | --- |
| Import | Reads a source format into Lathe's own in-memory form: a picture, a mesh with skeleton and clips, a sound, a font, a tile map. One importer per format, in `src/content/importers/<format>`. | Intermediate data |
| Cook | Turns intermediate data into the form a target loads: compressed textures with mips, clustered meshes, encoded sound, compiled shaders. One cooker per kind, in `src/content/cookers/<kind>`. | A cooked blob |

A cooked blob's cache key is the hash of: the source bytes, the import settings, the cooker's version, the target, and the keys of everything it depends on. If the key is in the cache the work is skipped. Cooking the same inputs twice gives the same bytes, so patches stay small and a shared cache can be trusted. Imports and cooks run on the job system; the editor shows progress and stays usable.

## Loading

The engine asks for an asset by id and gets a handle at once; the data arrives when the read and any decompression finish on jobs. Handles are counted; an asset nothing holds is unloaded after a grace time. In development the loader reads cooked blobs from the cache (cooking on demand); in a shipped game it reads them from packs.

Hot reload: when a source file or its settings change, the asset is re-imported and re-cooked, and every handle to it is pointed at the new data at a frame boundary. This works for every kind, in the editor and in a running game, and over the network to a game on another machine.

## Packs

A pack is one file holding many cooked blobs: a table of ids to offsets, blobs compressed in independently decodable blocks with Lathe's codecs, laid out in the order a level streams them. Packs can be mounted over each other, so a patch or extra content is a small pack on top. A binary patch between two versions of a pack is computed block by block. Packs can be signed.

## Kinds

Texture, sprite sheet, mesh, skeleton, animation clip, material, shader, sound, font, scene, pattern, tile set, tile map, interface document, data table, text table, plus kinds a game registers.

## Folders

| Folder | Holds |
| --- | --- |
| `src/content/database` | Ids, sidecars, the dependency graph, scanning and watching |
| `src/content/importers/<format>` | One per source format |
| `src/content/cookers/<kind>` | One per kind |
| `src/content/cache` | Keys, the local cache, a shared cache folder |
| `src/content/loader` | Handles, async loads, hot reload |
| `src/content/packs` | Writing, mounting, patching, signing |
