// Boxes of light in the world, drawn over the game's picture as its own camera sees them
#pragma once
#include <vector>
#include "modloader.h"
struct LightBox { double at[3], axes[9], half[3]; unsigned rgba; };      // rgba 0xRRGGBBAA
struct LightCam { double eye[3], dir[3]; float fov; };                   // fov: up and down, degrees
struct LightRope { double a[3], b[3], slack; };
void RopeDraw(const MLImGui& g, const LightCam& c, const std::vector<LightRope>& ropes);      // tag lines, sagging by what hangs loose
void LightDraw(const MLImGui& g, const LightCam& c, const std::vector<LightBox>& plan, const std::vector<LightBox>& piece);
