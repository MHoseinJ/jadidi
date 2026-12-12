#pragma once
#include "vector.h"
#include <functional>

class Vector2Ref {
public:
    using Getter = std::function<Vector2()>;
    using Setter = std::function<void(const Vector2&)>;

    Vector2Ref(Getter getter, Setter setter)
        : getter_(std::move(getter)), setter_(std::move(setter)) {}

    Vector2 get() const { return getter_(); }
    float getX() const { return getter_().x; }
    float getY() const { return getter_().y; }

    void set(const Vector2& v) { setter_(v); }
    void set(float x, float y) { setter_(Vector2{x, y}); }
    void setX(float x) { Vector2 v = getter_(); v.x = x; setter_(v); }
    void setY(float y) { Vector2 v = getter_(); v.y = y; setter_(v); }

    void move(const Vector2& diff) { Vector2 v = getter_(); v.move(diff); setter_(v); }
    void move(float dx, float dy) { move(Vector2{dx, dy}); }

    float length() const { return getter_().length(); }
    float distance(const Vector2& p) const { return getter_().distance(p); }
    float dot(const Vector2& other) const { return getter_().dot(other); }
    Vector2 normalized() const { return getter_().normalized(); }

    Vector2 operator+(const Vector2& o) const { return getter_() + o; }
    Vector2 operator-(const Vector2& o) const { return getter_() - o; }
    Vector2 operator*(float s) const { return getter_() * s; }
    Vector2 operator/(float s) const { return getter_() / s; }

    Vector2Ref& operator+=(const Vector2& o) { setter_(getter_() + o); return *this; }
    Vector2Ref& operator-=(const Vector2& o) { setter_(getter_() - o); return *this; }
    Vector2Ref& operator*=(float s) { setter_(getter_() * s); return *this; }
    Vector2Ref& operator/=(float s) { setter_(getter_() / s); return *this; }

    bool operator==(const Vector2& o) const { return getter_() == o; }
    bool operator!=(const Vector2& o) const { return getter_() != o; }

private:
    Getter getter_;
    Setter setter_;
};