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
-- PositionProxy: returned by Transform.position
-------------------------------------------------

---@class PositionProxy
---The x component of the position
---@field x number
---The y component of the position
---@field y number
PositionProxy = {}

---@param x number
---@param y number
function PositionProxy:set(x, y) end

---@param v Vector2
function PositionProxy:set(v) end

---@param dx number
---@param dy number
function PositionProxy:move(dx, dy) end

---@param diff Vector2
function PositionProxy:move(diff) end

---@param other Vector2
---@return Vector2
function PositionProxy:__add(other) end

---@param other Vector2
---@return Vector2
function PositionProxy:__sub(other) end

---@param scalar number
---@return Vector2
function PositionProxy:__mul(scalar) end

---@param scalar number
---@return Vector2
function PositionProxy:__div(scalar) end

----------------------------------------------
-- ScaleProxy: returned by Transform.scale
----------------------------------------------

---@class ScaleProxy
---The x component of the scale
---@field x number
---The y component of the scale
---@field y number
ScaleProxy = {}

---@param x number
---@param y number
function ScaleProxy:set(x, y) end

---@param v Vector2
function ScaleProxy:set(v) end

---@param dx number
---@param dy number
function ScaleProxy:move(dx, dy) end

---@param diff Vector2
function ScaleProxy:move(diff) end

---@param other Vector2
---@return Vector2
function ScaleProxy:__add(other) end

---@param other Vector2
---@return Vector2
function ScaleProxy:__sub(other) end

---@param scalar number
---@return Vector2
function ScaleProxy:__mul(scalar) end

---@param scalar number
---@return Vector2
function ScaleProxy:__div(scalar) end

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