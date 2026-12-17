#pragma once

#include "raylib.h"
#include "raylib-cpp.hpp"
#include "algorithm"
#include <sstream>

#define SCREEN_W 1280
#define SCREEN_H 720
#define DRAW_DEBUG false
#define DEBUG_ACCESS true
#define FIXED_UPDATE_FREQUENCY 60.f
#define GRAVITY_FORCE 980.f

struct CollisionManifold;

enum class Anchor
{
    TopLeft,
    TopCenter,
    TopRight,
    CenterLeft,
    Center,
    CenterRight,
    BottomLeft,
    BottomCenter,
    BottomRight
};

enum class ViewMode
{
    ScreenSpace,
    WorldSpace
};

struct CollisionInfo
{
    virtual ~CollisionInfo() = default;
};

struct PolyColInfo : public CollisionInfo
{
    std::vector<raylib::Vector2> points;
    PolyColInfo(std::vector<raylib::Vector2> _points) : points(_points) {}
};

struct CircleColInfo : public CollisionInfo
{
    raylib::Vector2 pos;
    float radius;
    CircleColInfo(raylib::Vector2 _pos, float _radius) : pos(_pos), radius(_radius) {}
};

raylib::Vector2 GetAnchorOffset(Anchor anchor);

raylib::Vector2 ToVec2(raylib::Vector3 vec3);
raylib::Vector3 ToVec3(raylib::Vector2 vec2);

// Collisions Functions
CollisionManifold ColCircleCircle(CircleColInfo *c1, CircleColInfo *c2);
CollisionManifold ColPolyPoly(PolyColInfo *p1, PolyColInfo *p2);
CollisionManifold ColPolyCircle(PolyColInfo *p, CircleColInfo *c);

template <typename T>
void Print(TraceLogLevel logLevel, const T &value)
{
    std::ostringstream stream;
    stream << value;

    std::string str = stream.str();

    TraceLog(logLevel, str.c_str());
}

extern bool shouldExit;