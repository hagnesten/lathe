# Conventions

These hold everywhere in the engine. Nothing may choose differently.

## Space

| Item | Choice |
| --- | --- |
| Handedness | Right-handed |
| Axes | +X right, +Y up, -Z forward. A camera looks down -Z. Same as glTF, so glTF needs no conversion. |
| 2D | The same space: +X right, +Y up, in world units. 2D content sits on planes in the 3D scene. |
| Interface space | Origin top-left, +Y down, in pixels. Only the UI system uses it. |
| Units | Meters, seconds, radians, kilograms |
| Rotation | Positive is counter-clockwise looking down the axis toward the origin |
| Front faces | Counter-clockwise |
| Vectors and matrices | Column vectors, `M * v`, column-major storage. A chain reads right to left: `projection * view * world * position`. |
| Quaternions | Stored x, y, z, w |
| Euler angles | Yaw about Y, pitch about X, roll about Z; roll is applied first |

## Clip space and textures

| Item | Choice |
| --- | --- |
| Clip-space Y | Up. Backends whose own clip space points down flip the viewport, never the projection. |
| Depth | 0 to 1, reversed by default: the near plane is 1 and far is 0, which keeps precision far away. An infinite far plane is available. |
| Texture coordinates | (0, 0) is the top-left texel; +V goes down the image |
| Colors | Linear floating point in shaders and math. Names say `srgb` when a value is encoded. |
| Alpha | Premultiplied in the renderer; straight in source images, converted on import |

## Time

| Item | Choice |
| --- | --- |
| Tick | Fixed step, 60 Hz by default. Game rules, physics and anything that decides the outcome run here. |
| Frame | Once per displayed frame. Drawing, sound and interface run here and interpolate between ticks. |
| Same bits | Everything on the tick gives identical results on every machine: own math functions, no fused multiply-add, fixed iteration order, seeded random streams. |

## Text and paths

| Item | Choice |
| --- | --- |
| Text | UTF-8 everywhere above the host layer |
| Paths | Forward slashes above the host layer. Engine paths name a mount: `game:/textures/rock.png`. |
| Sizes | `int32_t` for counts of things, `int64_t` for bytes and file offsets |
