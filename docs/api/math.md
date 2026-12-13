# Math Types

Jadidi exposes a small set of math types to Lua. They are implemented as sol2 user types, so they support method calls and operator overloads.

## Vector2

A 2D vector of floats.

### Construction

    Vector2()                 -- (0, 0)
    Vector2(x, y)             -- (x, y)

### Fields

| Field | Type | Description |
|-------|------|-------------|
| `x` | number | X component |
| `y` | number | Y component |

Both fields are writable.

### Methods

| Method | Signature | Description |
|--------|-----------|-------------|
| `set` | `v:set(x, y)` | Sets both components |
| `setVec` | `v:setVec(other)` | Copies components from another `Vector2` |
| `move` | `v:move(dx, dy)` | Moves by a delta. Exact signature is `Vector2::move`; pass a `Vector2` or numeric components depending on the overload. |
| `distance` | `v:distance(other)` | Distance to another `Vector2` |
| `length` | `v:length()` | Length of the vector |
| `normalized` | `v:normalized()` | Returns a unit-length copy |
| `dot` | `v:dot(other)` | Dot product with another `Vector2` |

> If a method's exact overload set is important to you, check `utils/math/vector.h`. The list above reflects the bindings in `BindMath.cpp`.

### Operators

| Operator | Result |
|----------|--------|
| `a + b` | `Vector2` |
| `a - b` | `Vector2` |
| `a * number` | `Vector2` |
| `a / number` | `Vector2` |

The operators are bound to `Vector2`'s corresponding member operators. Vector + vector and vector - vector are supported; multiplication and division are by scalar.

## Vector2Ref

`Vector2Ref` is a live reference to a `Vector2` property. It is returned by
`Transform.position`, `Transform.scale`, `Rigidbody.velocity`, and
`BoxCollider.size`.

Reads return a **snapshot** — a plain `Vector2` value. Writes are routed
back through the owner, so the owner's side effects (`markDirty`,
`setVelocity`, `rebuildBody`, …) always run. You never get a raw mutable
reference to the engine's internal `Vector2`, so it is impossible to
silently bypass a setter.

### Fields

| Field | Type | Description |
|-------|------|-------------|
| `x` | number | X component (writable; the write goes through the owner) |
| `y` | number | Y component (writable; the write goes through the owner) |

### Methods

| Method | Signature | Description |
|--------|-----------|-------------|
| `get` | `r:get()` | Returns the current value as a plain `Vector2` |
| `set` | `r:set(x, y)` or `r:set(v)` | Replaces both components (calls the owner's setter) |
| `move` | `r:move(dx, dy)` or `r:move(diff)` | Moves by a delta (calls the owner's setter) |
| `length` | `r:length()` | Length of the current value |
| `distance` | `r:distance(other)` | Distance to another `Vector2` |
| `dot` | `r:dot(other)` | Dot product with another `Vector2` |
| `normalized` | `r:normalized()` | Returns a unit-length **copy** (`Vector2`); does not mutate the property |

### Operators

| Operator | Result | Mutates the property? |
|----------|--------|----------------------|
| `r + v` | `Vector2` | No |
| `r - v` | `Vector2` | No |
| `r * number` | `Vector2` | No |
| `r / number` | `Vector2` | No |

The arithmetic operators are **non-mutating**: they read a snapshot, apply the
operation to it, and return a plain `Vector2`. This means `r + v` is a value,
not a reference — mutating the result does not touch the property.

### How compound assignment actually works in Lua

Lua has no `+=` operator. Writing

```lua
rb.velocity += Vector2.new(5, 0)
```

which means: read the proxy, do `+` (returns a plain `Vector2`), then
**assign** that `Vector2` back to `rb.velocity`. The assignment triggers the
`sol::property` setter on `Rigidbody`, which calls `setVelocity` — so the
physics backend *is* updated. The side effect fires because of the assignment,
not because of the `+`.

This is why `Vector2Ref` does not register any Lua metamethod for `+=`, `-=`,
etc.: Lua would never call them. The C++ `Vector2Ref` does have `+=` and
friends for C++ callers, but they are not part of the Lua API.

### Why not just return `Vector2&`?

Because Lua could then call `r:set(50, 0)` on the raw reference, which mutates
the field without invoking the owner's setter — the physics engine, the dirty
flag, or the collider rebuild would never see the change. `Vector2Ref` closes
that hole by construction: there is no way to obtain a mutable reference to the
underlying `Vector2` from Lua.

### Lifetime

A `Vector2Ref` holds a `GameObjectHandle`, not a raw pointer. If the owning
object is destroyed while Lua still holds the reference:

- `get()` returns a neutral value (`(0,0)` for position/velocity/size,
  `(1,1)` for scale).
- Every write becomes a no-op.
- No crash, no log spam.

If you remove the *component* but keep the `GameObject`, the same rule applies:
reads return the neutral value, writes do nothing.

## Color

An RGBA color. It is bound from `SDL_Color`, so it uses the SDL channel layout.

### Construction

`Color` can be constructed using any of the following forms:

```lua
Color.new()                -- RGBA (0, 0, 0, 0)
Color.new(r, g, b)         -- RGB, alpha defaults to 255
Color.new(r, g, b, a)      -- RGBA
```

- `Color.new()` creates a fully transparent black color.
- `Color.new(r, g, b)` creates a color using the specified RGB values, with alpha set to 255 (fully opaque).
- `Color.new(r, g, b, a)` creates a color using the specified RGBA values.
> The binding only exposes the default constructor. `Color()` leaves the channels undefined; assign them before use.

### Fields

| Field | Type | Description |
|-------|------|-------------|
| `r` | number | Red (0–255) |
| `g` | number | Green (0–255) |
| `b` | number | Blue (0–255) |
| `a` | number | Alpha (0–255) |

All fields are writable.

## SDL_Rect

A rectangle with integer fields.

### Fields

| Field | Type | Description |
|-------|------|-------------|
| `x` | number | Left position |
| `y` | number | Top position |
| `w` | number | Width |
| `h` | number | Height |

There is no constructor exposed; `SDL_Rect` values are produced by engine APIs (for example, `Sprite.srcRect`) and can be modified in place.