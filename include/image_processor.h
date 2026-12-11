#pragma once
#include <vector>
#include <cstdint>

std::vector<unsigned char> invert_image_chunk(
    const unsigned char* image_data, 
    int width, 
    int start_y, 
    int end_y, 
    int channels
);