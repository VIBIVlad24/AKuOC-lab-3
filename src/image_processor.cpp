#include "image_processor.h"

std::vector<unsigned char> invert_image_chunk(
    const unsigned char* image_data, 
    int width, 
    int start_y, 
    int end_y, 
    int channels
) {
    int start_idx = start_y * width * channels;
    int end_idx = end_y * width * channels;
    int size = end_idx - start_idx;

    std::vector<unsigned char> result(size);

    for (int i = 0; i < size; i += channels) {
        result[i] = 255 - image_data[start_idx + i];
        if (channels >= 2) result[i + 1] = 255 - image_data[start_idx + i + 1];
        if (channels >= 3) result[i + 2] = 255 - image_data[start_idx + i + 2];
        if (channels == 4) result[i + 3] = image_data[start_idx + i + 3];
    }

    return result;
}