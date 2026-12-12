#include "lua/LuaBindings.h"
#include "utils/math/vector.h"
#include <SDL2/SDL.h>
#include "component/Transform.h"
#include "utils/math/vector2ref.h"

void LuaBindings::bindMath(sol::state& lua) {
    lua.new_usertype<SDL_Rect>("SDL_Rect",
        "x", &SDL_Rect::x,
        "y", &SDL_Rect::y,
        "w", &SDL_Rect::w,
        "h", &SDL_Rect::h
    );

    lua.new_usertype<Vector2>("Vector2",
        sol::constructors<Vector2(), Vector2(float, float)>(),
        "x", &Vector2::x,
        "y", &Vector2::y,

        "set", static_cast<void (Vector2::*)(float, float)>(&Vector2::set),
        "setVec", static_cast<void (Vector2::*)(const Vector2&)>(&Vector2::set),

        "move", &Vector2::move,
        "distance", &Vector2::distance,

        "length", static_cast<float (Vector2::*)() const>(&Vector2::length),
        "normalized", static_cast<Vector2 (Vector2::*)() const>(&Vector2::normalized),
        "dot", static_cast<float (Vector2::*)(const Vector2&) const>(&Vector2::dot),

        sol::meta_function::addition, static_cast<Vector2 (Vector2::*)(const Vector2&) const>(&Vector2::operator+),
        sol::meta_function::subtraction, static_cast<Vector2 (Vector2::*)(const Vector2&) const>(&Vector2::operator-),
        sol::meta_function::multiplication, static_cast<Vector2 (Vector2::*)(float) const>(&Vector2::operator*),
        sol::meta_function::division, static_cast<Vector2 (Vector2::*)(float) const>(&Vector2::operator/)
    );

    lua.new_usertype<Vector2Ref>("Vector2Ref",
        sol::no_constructor,
    
        "get",  &Vector2Ref::get,
        "set",  sol::overload(
            static_cast<void (Vector2Ref::*)(float, float)>(&Vector2Ref::set),
            static_cast<void (Vector2Ref::*)(const Vector2&)>(&Vector2Ref::set)
        ),
    
        "x", sol::property(&Vector2Ref::getX, &Vector2Ref::setX),
        "y", sol::property(&Vector2Ref::getY, &Vector2Ref::setY),
    
        "move", sol::overload(
            static_cast<void (Vector2Ref::*)(float, float)>(&Vector2Ref::move),
            static_cast<void (Vector2Ref::*)(const Vector2&)>(&Vector2Ref::move)
        ),
    
        "length",     &Vector2Ref::length,
        "distance",   &Vector2Ref::distance,
        "normalized", &Vector2Ref::normalized,
        "dot",        &Vector2Ref::dot,
    
        sol::meta_function::addition,       static_cast<Vector2 (Vector2Ref::*)(const Vector2&) const>(&Vector2Ref::operator+),
        sol::meta_function::subtraction,    static_cast<Vector2 (Vector2Ref::*)(const Vector2&) const>(&Vector2Ref::operator-),
        sol::meta_function::multiplication, static_cast<Vector2 (Vector2Ref::*)(float) const>(&Vector2Ref::operator*),
        sol::meta_function::division,       static_cast<Vector2 (Vector2Ref::*)(float) const>(&Vector2Ref::operator/),
    
        sol::meta_function::equal_to,
        static_cast<bool (Vector2Ref::*)(const Vector2&) const>(&Vector2Ref::operator==),
    
        sol::meta_function::to_string,
        [](const Vector2Ref& r) {
            Vector2 v = r.get();
            return std::string("Vector2Ref(") + std::to_string(v.x) + ", " + std::to_string(v.y) + ")";
        }
    );

    lua.new_usertype<SDL_Color>("Color",
        sol::factories(
            []() {
                return SDL_Color{0, 0, 0, 255};
            },
            [](Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
                return SDL_Color{r, g, b, a};
            },
            [](Uint8 r, Uint8 g, Uint8 b) {
                return SDL_Color{r, g, b, 255};
            }
            ),
        "r", &SDL_Color::r,
        "g", &SDL_Color::g,
        "b", &SDL_Color::b,
        "a", &SDL_Color::a
    );
}