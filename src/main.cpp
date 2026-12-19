#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "image_processor.h"
#include <cerrno>
#include <cstdio>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

const int ROWS_PER_TASK = 100;

int worker_routine(
    int tasks, const unsigned char* image, unsigned char* output,
    int width, int height, int channels
) {
    const int task_size = sizeof(int);
    while (true) {
        int start_y;
        int bytes;
        do {
            bytes = read(tasks, &start_y, task_size);
        } while (bytes == -1 && errno == EINTR);
        if (bytes == 0) {
            return 0;
        }
        if (bytes != task_size) {
            std::perror("read");
            return 1;
        }

        int end_y = start_y + ROWS_PER_TASK;
        if (end_y > height) {
            end_y = height;
        }
        const auto stripe = invert_image_chunk(image, width, start_y, end_y, channels);
        const auto offset = static_cast<std::size_t>(start_y) * width * channels;
        for (std::size_t i = 0; i < stripe.size(); ++i) {
            output[offset + i] = stripe[i];
        }
    }
}

int main() {
    int width, height, channels;
    unsigned char* image = stbi_load("input.jpg", &width, &height, &channels, 0);
    if (!image) {
        std::fputs("Не удалось загрузить input.jpg\n", stderr);
        return 1;
    }

    const auto image_size = static_cast<std::size_t>(width) * height * channels;
    void* shared = mmap(nullptr, image_size, PROT_READ | PROT_WRITE,
                        MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (shared == MAP_FAILED) {
        std::perror("mmap");
        stbi_image_free(image);
        return 1;
    }
    auto* output = static_cast<unsigned char*>(shared);

    int tasks[2];
    if (pipe(tasks) == -1) {
        std::perror("pipe");
        stbi_image_free(image);
        munmap(shared, image_size);
        return 1;
    }

    const int NUM_WORKERS = 4;
    pid_t children[NUM_WORKERS];
    int started = 0;
    for (; started < NUM_WORKERS; ++started) {
        const pid_t pid = fork();
        if (pid == 0) {
            close(tasks[1]);
            _exit(worker_routine(tasks[0], image, output, width, height, channels));
        }
        if (pid == -1) {
            std::perror("fork");
            break;
        }
        children[started] = pid;
    }

    stbi_image_free(image);
    close(tasks[0]);
    bool success = started == NUM_WORKERS;
    if (success) {
        const int task_size = sizeof(int);
        for (int y = 0; y < height; y += ROWS_PER_TASK) {
            int bytes;
            do {
                bytes = write(tasks[1], &y, task_size);
            } while (bytes == -1 && errno == EINTR);
            if (bytes != task_size) {
                std::perror("write");
                success = false;
                break;
            }
        }
    }
    close(tasks[1]);

    for (int i = 0; i < started; ++i) {
        int status;
        pid_t pid;
        do {
            pid = waitpid(children[i], &status, 0);
        } while (pid == -1 && errno == EINTR);
        if (pid == -1 || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            success = false;
        }
    }

    const bool saved = success &&
        stbi_write_jpg("output.jpg", width, height, channels, output, 100);
    munmap(shared, image_size);

    if (!success) {
        std::fputs("Параллельная обработка не завершилась\n", stderr);
        return 1;
    }
    if (!saved) {
        std::fputs("Не удалось сохранить output.jpg\n", stderr);
        return 1;
    }
    std::puts("Готово! Сохранено в output.jpg");
}
