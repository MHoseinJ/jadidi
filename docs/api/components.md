# Components

Components are the building blocks of a `GameObject`. Each component provides a specific functionality, such as rendering sprites, playing audio, handling physics, or controlling animations.

Components are attached to a `GameObject` and managed by it. During each frame, `GameObject::Update(dt)` calls `Update(dt)` on its attached components, allowing them to perform their per-frame logic.

## Component Types

The following component types are available to Lua scripts through `GameObject:addComponent(name)` and `GameObject:getComponent(name)`.

| Name | C++ Type | Description |
|------|----------|-------------|
| `sprite` | `Sprite` | Renders a texture or sprite. |
| `animator` | `Animator` | Controls sprite animations. |
| `text` | `Text` | Displays text. |
| `button` | `Button` | Provides button functionality. |
| `audio` | `Audio` | Handles audio playback. |
| `boxCollider` | `BoxCollider` | Defines a box-shaped collision area. |
| `rigidbody` | `Rigidbody` | Handles physics simulation. |
| `lua:<path>` | `LuaComponent` | Attaches a Lua script as a component. |
| `transform` | `Transform` | Provides the object's position, rotation, and scale. |

### Adding and Retrieving Components

Use `addComponent(name)` to attach a new component to a `GameObject`, or `getComponent(name)` to retrieve an existing one.

```lua
-- Attach a new Sprite component
local sprite = obj:addComponent("sprite")

-- Retrieve an existing Sprite component
local sprite = obj:getComponent("sprite")
```

**Special cases:**

- `transform` is automatically available on every `GameObject`. It cannot be added manually.
- `lua:<path>` attaches a Lua script using its file path. This is equivalent to declaring a `"lua:<path>"` component in a scene file.

## Component Base Class

All component types inherit from the base `Component` class.

The base class exposes a reference to the `GameObject` the component is attached to. Individual component types inherit this property alongside their own functionality.

| Property | Type | Access | Description |
|----------|------|--------|-------------|
| `owner` | `GameObject` | Read-only | The `GameObject` this component is attached to. |

For example:

```lua
local sprite = obj:getComponent("sprite")

-- Access the GameObject that owns this component
local owner = sprite.owner
```

## IDE Support and Type Annotations

Lua's language servers and IDEs cannot automatically determine the concrete component type returned by `addComponent(name)` or `getComponent(name)`.

To enable accurate code completion, type information, and diagnostics, use Lua Language Server annotations (`---@type`) to explicitly specify the expected component type.

```lua
---@type Sprite
local sprite = obj:getComponent("sprite")

---@type Rigidbody
local rigidbody = obj:addComponent("rigidbody")
```

Use the corresponding component type for each component:

```lua
---@type Animator
local animator = obj:getComponent("animator")

---@type BoxCollider
local collider = obj:getComponent("boxCollider")

---@type Text
local text = obj:getComponent("text")
```

These annotations are used by development tools and do not change the runtime behavior of the component.

## Sprite

Draws a texture (or nothing, if `path` is empty, in which case the engine still reserves a `srcRect` — default 16×16).

### Properties

| Property | Type | Access | Description |
|----------|------|--------|-------------|
| `path` | string | read/write | Texture path. Assigning calls `SetPath`, which releases and reacquires the texture |
| `zIndex` | int | read/write | Draw order |
| `hasTexture` | bool | read-only | Whether a texture is currently loaded |
| `color` | `Color` | read/write | Tint |
| `srcRect` | `SDL_Rect` | read/write | Source rectangle within the texture |

### Methods

| Method | Signature | Description |
|--------|-----------|-------------|
| `size` | `sprite:size()` | Returns a `Vector2` with `srcRect.w` and `srcRect.h` |
| `reload` | `sprite:reload()` | Releases and reacquires the texture |

### Behavior

- `OnCreate` loads the texture from `path` (if set) and sets `srcRect` to the texture's full size, or `{0, 0, 16, 16}` if there is no texture.
- Assigning `path` to a different value triggers a release-and-load cycle.
- `srcRect` does not clamp; set it directly to crop a sprite sheet.

## Animator

Plays named animations on a sibling `Sprite`. The `Animator` looks for a `Sprite` on the same `GameObject`.

Animations are loaded from `Animations/<name>.json` the first time they are played, and cached by name. The JSON schema is documented in [Formats — animation](../formats/animation.md).

### Properties

| Property | Type | Access | Description |
|----------|------|--------|-------------|
| `playing` | bool | read/write | Assigning `true` calls `Resume`, `false` calls `Pause` |
| `speed` | number | read/write | Playback speed. Negative values are clamped to `0` |

### Methods

| Method | Signature | Description |
|--------|-----------|-------------|
| `Play` | `animator:Play(name [, restart])` | Plays the named animation. If `name` equals the current animation and `restart` is false, this is a no-op. With no `restart`, an already-playing animation is not restarted |
| `Pause` | `animator:Pause()` | Stops advancing frames |
| `Resume` | `animator:Resume()` | Resumes advancing frames |
| `Stop` | `animator:Stop()` | Stops and clears the current animation |

### Behavior

- `Animator` requires a `Sprite` sibling. Without one, `Update` returns early.
- The first `Update` call after creation initializes the animator: if the deserialized `play` field is non-empty, that animation starts.
- The animation's `loop` field controls what happens at the last frame. When `loop` is `false`, the last frame stops playback.
- The `srcRect` of the sibling `Sprite` is updated on each frame to select the current frame of the sprite sheet.

## Audio

Plays a named sound loaded through `AudioSystem.load`. `Audio` itself does not load files; it asks `AudioSystem` to play an already-loaded name.

### Properties

| Property | Type | Access | Description |
|----------|------|--------|-------------|
| `name` | string | read/write | Sound name (as loaded through `AudioSystem.load`) |
| `spatial` | bool | read/write | Enables spatial attenuation each frame |
| `maxDistance` | number | read/write | Maximum audible distance when `spatial` is enabled. Default `5000` |
| `channel` | int | read/write | Channel index. Deserialized from JSON. It is not updated by `Play` in the current code |
| `loops` | int | read/write | Loop count. Default `1` |
| `volume` | int | read/write | Volume (0–128). Reads via `GetVolume`, writes via `SetVolume` |

### Methods

| Method | Signature | Description |
|--------|-----------|-------------|
| `Play` | `audio:Play(name [, loop])` | Sets `name` and `loops`, then asks `AudioSystem` to play it |
| `Stop` | `audio:Stop()` | Stops the specific sound effect and clears `name` |

### Behavior

- When `spatial` is true, `Update` computes distance between the object's world position and the camera's world position, and scales volume accordingly. Outside `maxDistance`, volume is `0`.
- `Audio` only stops the sound effect by name; it does not use music APIs. Use `AudioSystem` for music streaming, and `Audio` for sound effects.
- There is a known issue in the current implementation where `channel` is only assigned on failure. Treat `channel` as a value deserialized from JSON; do not assume it reflects the actual playback channel after `Play`.

## Text

Renders a string using a font loaded by `FontManager`.

### Properties

| Property | Type | Access | Description |
|----------|------|--------|-------------|
| `text` | string | read/write | Text content. Assigning triggers a reload |
| `fontName` | string | read/write | Font name. Assigning triggers a reload |
| `fontSize` | int | read/write | Font size in pixels. Assigning triggers a reload |
| `color` | `Color` | read/write | Text color. Assigning triggers a reload |

### Methods

| Method | Signature | Description |
|--------|-----------|-------------|
| `size` | `text:size()` | Returns a `Vector2` with `srcRect.w` and `srcRect.h` |
| `reload` | `text:reload()` | Renders the text again |

### Behavior

- `OnCreate` renders the text into a texture if `text`, `fontName`, and `fontSize` are all set.
- Changing `text`, `fontName`, `fontSize`, or `color` triggers `Reload`. Reload calls `OnDestroy` then `OnCreate`, which destroys and re-creates the text texture.

## Button

A clickable area that invokes Lua functions registered with `addFunction`.

### Properties

| Property | Type | Access | Description |
|----------|------|--------|-------------|
| `zOrder` | int | read/write | Button ordering |

### Methods

| Method | Signature | Description |
|--------|-----------|-------------|
| `addFunction` | `button:addFunction(fn, mouse)` | Registers `fn` for the given mouse button constant (for example, `Mouse.LEFT`) |

### Behavior

- The button invokes the registered functions internally. There is no Lua method to call them; the engine calls them on a mouse event.
- Lua functions can also be attached through the scene file with a `functions` array. See [Formats — scene](../formats/scene.md).

## BoxCollider

Defines an axis-aligned box for physics and overlap tests.

### Properties

| Property | Type | Access | Description |
|----------|------|--------|-------------|
| `size` | `Vector2` | read/write | Collider size. Assigning rebuilds the physics body |
| `isTrigger` | bool | read/write | Whether the collider is a trigger |

### Methods

| Method | Signature | Description |
|--------|-----------|-------------|
| `rebuildBody` | `collider:rebuildBody()` | Recreates the physics body from the current size and trigger flag |
| `overlap` | `collider:overlap(other)` | Overlap test against another `BoxCollider` |
| `overlap` | `collider:overlap(point)` | Point-in-box test against a `Vector2` |

### Behavior

- If the `GameObject` has a `Rigidbody`, the collider does not own a separate physics body; the rigidbody uses the collider's size and trigger flag.
- If there is no `Rigidbody`, the collider creates its own static physics body on creation.
- Changing `size` in Lua rebuilds the body.

### Overlap test

`IsColliding` uses axis-aligned rectangles centered on the object's world position:

- Box vs box: overlapping if `|dx| < (wA + wB) / 2` and `|dy| < (hA + hB) / 2`.
- Point vs box: inside if `|dx| <= w / 2` and `|dy| <= h / 2`.

## Rigidbody

Gives a `GameObject` a physical body. A `Rigidbody` requires a `BoxCollider` on the same object to have a shape; without one, the body is created with zero size and `hasCollider = false`.

### Properties

| Property | Type | Access | Description |
|----------|------|--------|-------------|
| `bodyType` | int | read/write | `0` static, `1` dynamic, `2` kinematic |
| `density` | number | read/write | Body density. Assigning calls `setDensity` |
| `friction` | number | read/write | Body friction. Assigning calls `setFriction` |
| `velocity` | `Vector2Ref` | read/write | Body velocity. Any write calls `setVelocity` and updates the physics backend |

### Methods

| Method | Signature | Description |
|--------|-----------|-------------|
| `applyImpulse` | `rb:applyImpulse(impulse)` | Applies an impulse (`Vector2`) |
| `setVelocity` | `rb:setVelocity(v)` | Sets velocity |
| `setDensity` | `rb:setDensity(d)` | Sets density |
| `setFriction` | `rb:setFriction(f)` | Sets friction |
| `setBodyType` | `rb:setBodyType(type)` | Sets body type |


### Behavior

- `OnCreate` checks that a `BoxCollider` exists and, if so, removes the collider's standalone physics body. The `Rigidbody` then creates the body.
- `Update` reads position and velocity from the physics engine and writes position to the `Transform`. Scripts that assign `owner.transform.position` will fight the physics engine; use `velocity` or `applyImpulse` instead.
- **Dynamic bodies cannot be attached to child objects.** If `bodyType` is `Dynamic` (`2`) and the owner has a parent, the engine logs to `std::cerr`, does not create the physics body, and returns from `OnCreate`. The component is still attached, but `Update` will call into the physics engine with an invalid body handle. **The engine aborts on the next frame** with a Box2D assertion (`b2Body_IsValid`, usually `SIGILL`). `Static` and `Kinematic` bodies are not restricted.
- The check runs only in `OnCreate`. Calling `setBodyType(Dynamic)` on a child later does not re-trigger it; it forwards to the physics engine. Because the child's body was never created, this will also lead to invalid-body use. Do not use dynamic bodies on children, whether via JSON or via script.

- `velocity` is a `Vector2Ref`. All of the following update the physics body:
  `rb.velocity = Vector2.new(vx, vy)`, `rb.velocity:set(vx, vy)`,
  `rb.velocity.x = vx`, `rb.velocity += delta`. Reading `rb.velocity:get()`
  returns a plain `Vector2` snapshot that is **not** connected to the body —
  mutating it does nothing.

## LuaComponent

A `LuaComponent` is created from `"lua:<path>"`. It is not obtained by `getComponent("lua:...")` — `getComponent` takes a component name and the `LuaComponent`'s `typeName()` is `"lua:<path>"`. To find it, iterate the components or query by the exact path.

See [Lifecycle](../api/lifecycle.md) for the script hooks and error handling.

## See also

- [Objects, Transform, and Camera](objects.md)
- [Engine Overview](engine.md)
- [Formats](../formats/README.md)