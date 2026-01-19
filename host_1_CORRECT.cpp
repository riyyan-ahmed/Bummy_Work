#define __CL_ENABLE_EXCEPTIONS
#include "cl_files/include/CL/cl.hpp"
#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <cstdio>
#include <cstdint>

const int START_FRAME = 1;
const int END_FRAME = 200;
const std::string INPUT_DIR = "/tmp/A2/frames/";
const std::string OUTPUT_DIR = "output/";
const std::string FILE_PREFIX = "frame_";

struct Pixel {
    uint8_t r, g, b;
};

bool read_ppm(const std::string& filename, std::vector<Pixel>& image, int& width, int& height) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) return false;
    std::string line;
    std::getline(file, line);
    if (line != "P6") return false;
    while (file.peek() == '#') std::getline(file, line);
    file >> width >> height;
    int max_val;
    file >> max_val;
    file.ignore(256, '\n');
    if (max_val != 255) return false;
    image.resize(width * height);
    file.read(reinterpret_cast<char*>(image.data()), image.size() * 3);
    return true;
}

void write_ppm(const std::string& filename, const std::vector<Pixel>& image, int width, int height) {
    std::ofstream file(filename, std::ios::binary);
    if (!file) return;
    file << "P6\n" << width << " " << height << "\n255\n";
    file.write(reinterpret_cast<const char*>(image.data()), image.size() * 3);
}

void cpu_sobel(const std::vector<Pixel>& input, std::vector<Pixel>& output, int w, int h) {
    int Gx[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
    int Gy[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};

    for (int y = 1; y < h - 1; y++) {
        for (int x = 1; x < w - 1; x++) {
            float vXr = 0, vYr = 0, vXg = 0, vYg = 0, vXb = 0, vYb = 0;
            for (int ky = -1; ky <= 1; ky++) {
                for (int kx = -1; kx <= 1; kx++) {
                    int idx = (y + ky) * w + (x + kx);
                    const Pixel& p = input[idx];
                    vXr += p.r * Gx[ky+1][kx+1]; vYr += p.r * Gy[ky+1][kx+1];
                    vXg += p.g * Gx[ky+1][kx+1]; vYg += p.g * Gy[ky+1][kx+1];
                    vXb += p.b * Gx[ky+1][kx+1]; vYb += p.b * Gy[ky+1][kx+1];
                }
            }
            int mR = std::min(255, (int)std::sqrt(vXr*vXr + vYr*vYr));
            int mG = std::min(255, (int)std::sqrt(vXg*vXg + vYg*vYg));
            int mB = std::min(255, (int)std::sqrt(vXb*vXb + vYb*vYb));
            output[y * w + x] = {(uint8_t)mR, (uint8_t)mG, (uint8_t)mB};
        }
    }
}

std::string readKernelFile(const std::string &fileName) {
    std::ifstream file(fileName);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open kernel file: " + fileName);
    }
    std::ostringstream oss;
    oss << file.rdbuf();
    return oss.str();
}

int main() {
    std::cout << "=== Task 1.1 + 1.2: GPU Baseline ===" << std::endl;
    
    try {
        // Initialize OpenCL
        std::vector<cl::Platform> platforms;
        cl::Platform::get(&platforms);
        if (platforms.empty()) {
            std::cerr << "No OpenCL platforms found." << std::endl;
            return 1;
        }

        cl::Platform platform = platforms[0];
        std::vector<cl::Device> devices;
        platform.getDevices(CL_DEVICE_TYPE_GPU, &devices);
        if (devices.empty()) {
            std::cerr << "No GPU devices found." << std::endl;
            return 1;
        }

        cl::Device device = devices[0];
        cl::Context context(device);
        cl::CommandQueue queue(context, device, CL_QUEUE_PROFILING_ENABLE);

        // Load and build kernel
        std::string kernelSource = readKernelFile("kernel_1.cl");
        cl::Program::Sources sources(1, std::make_pair(kernelSource.c_str(), kernelSource.length()));
        cl::Program program(context, sources);
        program.build({device}, "-cl-std=CL1.2");
        cl::Kernel kernel(program, "sobel_basic");

        // Test different work-group sizes
        int wg_sizes[][2] = {{8, 1}, {8, 8}, {16, 2}, {16, 8}, {16, 16}, {32, 8}, {32, 16}, {32, 32}};
        int num_wg_sizes = sizeof(wg_sizes) / sizeof(wg_sizes[0]);

        std::ofstream report("report1.dat");
        report << "# Task 1.1 + 1.2: GPU Baseline\n";
        report << "# WG_Width WG_Height CPU_Time(ms) GPU_Time(ms) Speedup\n";

        for (int wg_idx = 0; wg_idx < num_wg_sizes; wg_idx++) {
            int wg_x = wg_sizes[wg_idx][0];
            int wg_y = wg_sizes[wg_idx][1];

            std::cout << "\nTesting work-group size: " << wg_x << "x" << wg_y << std::endl;

            double total_cpu_time = 0.0;
            double total_gpu_time = 0.0;
            int frame_count = 0;

            for (int i = START_FRAME; i <= END_FRAME; i++) {
                char in_name[256];
                sprintf(in_name, "%s%s%03d.ppm", INPUT_DIR.c_str(), FILE_PREFIX.c_str(), i);

                std::vector<Pixel> input;
                int width, height;
                if (!read_ppm(in_name, input, width, height)) {
                    continue;
                }

                std::vector<Pixel> cpu_output(width * height);
                std::vector<Pixel> gpu_output(width * height);

                // CPU timing
                auto cpu_start = std::chrono::high_resolution_clock::now();
                cpu_sobel(input, cpu_output, width, height);
                auto cpu_end = std::chrono::high_resolution_clock::now();
                total_cpu_time += std::chrono::duration<double, std::milli>(cpu_end - cpu_start).count();

                // Prepare GPU data
                std::vector<unsigned char> input_data(width * height * 3);
                std::vector<unsigned char> output_data(width * height);
                for (int j = 0; j < width * height; ++j) {
                    input_data[j * 3] = input[j].r;
                    input_data[j * 3 + 1] = input[j].g;
                    input_data[j * 3 + 2] = input[j].b;
                }

                cl::Buffer bufferInput(context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
                                       sizeof(unsigned char) * width * height * 3, input_data.data());
                cl::Buffer bufferOutput(context, CL_MEM_WRITE_ONLY,
                                        sizeof(unsigned char) * width * height);

                kernel.setArg(0, bufferInput);
                kernel.setArg(1, bufferOutput);
                kernel.setArg(2, width);
                kernel.setArg(3, height);

                cl::NDRange globalSize(width, height);
                cl::NDRange localSize(wg_x, wg_y);

                // GPU timing
                cl::Event event;
                auto gpu_start = std::chrono::high_resolution_clock::now();
                queue.enqueueNDRangeKernel(kernel, cl::NullRange, globalSize, localSize, nullptr, &event);
                queue.finish();
                auto gpu_end = std::chrono::high_resolution_clock::now();
                total_gpu_time += std::chrono::duration<double, std::milli>(gpu_end - gpu_start).count();

                queue.enqueueReadBuffer(bufferOutput, CL_TRUE, 0,
                                        sizeof(unsigned char) * width * height, output_data.data());

                frame_count++;
                if (frame_count % 10 == 0) std::cout << "." << std::flush;
            }

            if (frame_count > 0) {
                double avg_cpu = total_cpu_time / frame_count;
                double avg_gpu = total_gpu_time / frame_count;
                double speedup = avg_cpu / avg_gpu;

                std::cout << "\nFrames processed: " << frame_count << std::endl;
                std::cout << "Avg CPU time: " << std::fixed << std::setprecision(3) << avg_cpu << " ms" << std::endl;
                std::cout << "Avg GPU time: " << std::fixed << std::setprecision(3) << avg_gpu << " ms" << std::endl;
                std::cout << "Speedup: " << std::fixed << std::setprecision(2) << speedup << "x" << std::endl;

                report << wg_x << " " << wg_y << " " << avg_cpu << " " << avg_gpu << " " << speedup << "\n";
            }
        }

        report.close();
        std::cout << "\nResults written to report1.dat" << std::endl;

    } catch (const cl::Error &err) {
        std::cerr << "OpenCL error: " << err.what() << "(" << err.err() << ")" << std::endl;
        return 1;
    }

    return 0;
}
