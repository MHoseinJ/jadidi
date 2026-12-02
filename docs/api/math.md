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

## PositionProxy

The type returned by `Transform.position`. It behaves like a mutable
`Vector2` for local position, but it is a distinct user type: it has
`x` and `y` fields, `set`, `move`, and the arithmetic operators — but
**not** the read-only `Vector2` helpers (`length`, `normalized`,
`distance`, `dot`).

### Fields
| Field | Type | Description |
|-------|------|-------------|
| `x` | number | X component (writable) |
| `y` | number | Y component (writable) |

### Methods
| Method | Signature | Description |
|--------|-----------|-------------|
| `set` | `p:set(x, y)` or `p:set(v)` | Sets both components |
| `move` | `p:move(dx, dy)` or `p:move(diff)` | Moves by a delta |

### Operators
`p + v`, `p - v`, `p * number`, `p / number` return a `Vector2`.

## ScaleProxy

The type returned by `Transform.scale`. Same shape as `PositionProxy`:
`x`, `y`, `set`, `move`, and the same operators. Use it to read or
write an object's local scale.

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