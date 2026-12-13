---@meta
-- Jadidi Engine API Declarations
-- This file is for IDE autocomplete & type checking only (joke!)

------------------------------
----         MATH         ----
------------------------------

---@class Vector2
---@field x number
---@field y number
Vector2 = {}

---@return Vector2
function Vector2.new() end

---@param x number
---@param y number
---@return Vector2
function Vector2.new(x, y) end

---@param x number
---@param y number
function Vector2:set(x, y) end

---@param pos Vector2
function Vector2:setVec(pos) end

---@param diff Vector2
function Vector2:move(diff) end

---@param other Vector2
---@return number
function Vector2:distance(other) end

---@return number
function Vector2:length() end

---@return Vector2
function Vector2:normalized() end

---@param other Vector2
---@return number
function Vector2:dot(other) end

---@param vecToAdd Vector2
---@return Vector2
function Vector2:__add(vecToAdd) end

---@param vecToSub Vector2
---@return Vector2
function Vector2:__sub(vecToSub) end

---@param scalar number
---@return Vector2
function Vector2:__mul(scalar) end

---@param scalar number
---@return Vector2
function Vector2:__div(scalar) end

-------------------------------------------------
-- Vector2Ref: returned by Transform.position,
-- Transform.scale, Rigidbody.velocity, BoxCollider.size
-------------------------------------------------

---@class Vector2Ref
---A live view of a Vector2 property. Reading returns a snapshot;
---every write is routed back to the owner so its side effects run.
---The x component of the property
---@field x number
---The y component of the property
---@field y number
Vector2Ref = {}

---Returns the current value as a plain Vector2 snapshot.
---@return Vector2
function Vector2Ref:get() end

---@param x number
---@param y number
function Vector2Ref:set(x, y) end

---@param v Vector2
function Vector2Ref:set(v) end

---@param dx number
---@param dy number
function Vector2Ref:move(dx, dy) end

---@param diff Vector2
function Vector2Ref:move(diff) end

---@return number
function Vector2Ref:length() end

---@param other Vector2
---@return number
function Vector2Ref:distance(other) end

---@param other Vector2
---@return number
function Vector2Ref:dot(other) end

---@return Vector2
function Vector2Ref:normalized() end

---@param other Vector2
---@return Vector2
function Vector2Ref:__add(other) end

---@param other Vector2
---@return Vector2
function Vector2Ref:__sub(other) end

---@param scalar number
---@return Vector2
function Vector2Ref:__mul(scalar) end

---@param scalar number
---@return Vector2
function Vector2Ref:__div(scalar) end

---@class Color
---@field r integer
---@field g integer
---@field b integer
---@field a integer
Color = {}

---@return Color
function Color.new() end

---@param r integer
---@param g integer
---@param b integer
---@return Color
function Color.new(r, g, b) end

---@param r integer
---@param g integer
---@param b integer
---@param a integer
---@return Color
function Color.new(r, g, b, a) end