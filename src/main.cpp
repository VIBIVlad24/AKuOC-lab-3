#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "blocking_queue.hpp"
#include "image_processor.h"
#include <iostream>
#include <vector>
#include <thread>

struct Task {
    int start_y;
    int end_y;
};

struct Result {
    int start_y;
    int end_y;
    std::vector<unsigned char> pixels;
};

void worker_routine(
    BlockingQueue<Task>& task_queue, 
    BlockingQueue<Result>& result_queue,
    const unsigned char* image_data,
    int width,
    int channels
) {
    Task task;
    while (task_queue.pop(task)) {
        std::vector<unsigned char> processed = invert_image_chunk(
            image_data, width, task.start_y, task.end_y, channels
        );
        result_queue.push({task.start_y, task.end_y, std::move(processed)});
    }
}

int main() {
    int width, height, channels;
    unsigned char* image = stbi_load("input.jpg", &width, &height, &channels, 0);
    if (!image) {
        std::cerr << "Не удалось загрузить input.jpg\n";
        return 1;
    }

    std::cout << "Картинка загружена: " << width << "x" << height << " (" << channels << " канала)\n";

    BlockingQueue<Task> task_queue;
    BlockingQueue<Result> result_queue;
    
    const int NUM_THREADS = 4;
    std::vector<std::thread> workers;

    for (int i = 0; i < NUM_THREADS; ++i) {
        workers.emplace_back(worker_routine, std::ref(task_queue), std::ref(result_queue), image, width, channels);
    }

    const int CHUNK_SIZE = 100;
    int total_tasks = 0;

    for (int y = 0; y < height; y += CHUNK_SIZE) {
        int end_y = std::min(y + CHUNK_SIZE, height);
        task_queue.push({y, end_y});
        total_tasks++;
    }

    std::vector<unsigned char> output_image(width * height * channels);

    int received = 0;
    while (received < total_tasks) {
        Result res;
        if (result_queue.pop(res)) {
            int start_idx = res.start_y * width * channels;
            for (size_t i = 0; i < res.pixels.size(); ++i) {
                output_image[start_idx + i] = res.pixels[i];
            }
            received++;
        }
    }

    task_queue.shutdown();
    for (auto& t : workers) {
        t.join();
    }

    const int saved = stbi_write_jpg("output.jpg", width, height, channels, output_image.data(), 100);
    stbi_image_free(image);

    if (!saved) {
        std::cerr << "Не удалось сохранить output.jpg\n";
        return 1;
    }

    std::cout << "Готово! Сохранено в output.jpg\n";
    return 0;
}
