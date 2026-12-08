#pragma once
#include <cstdint>

void Initialize_buffer(uint32_t *framebuffer, int width, int height);
void draw_square(int x, int y, uint32_t color, int size);