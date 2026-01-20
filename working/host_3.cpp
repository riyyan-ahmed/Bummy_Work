// Disable CL/GL interop to avoid needing OpenGL headers
#define CL_HPP_USE_CL_GL 0
#define __CL_ENABLE_EXCEPTIONS
#include <CL/cl.hpp>
#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>
#include <chrono>
#include <iomanip>
#include <cstdio>
#include <cstdint>

const int START_FRAME = 1;
const int END_FRAME = 200;
const std::string INPUT_DIR = "/tmp/A2/frames/";
const std::string OUTPUT_DIR = "output/";
const std::string FILE_PREFIX = "frame_";

struct Pixel { uint8_t r, g, b; };

bool read_ppm(const std::string& filename, std::vector<Pixel>& image, int& width, int& height) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) return false;
    std::string line; std::getline(file, line); if (line != "P6") return false;
    while (file.peek() == '#') std::getline(file, line);
    file >> width >> height; int max_val; file >> max_val; file.ignore(256, '\n');
    if (max_val != 255) return false; image.resize(width * height);
    file.read(reinterpret_cast<char*>(image.data()), image.size() * 3); return true;
}

void cpu_sobel(const std::vector<Pixel>& input, std::vector<Pixel>& output, int w, int h) {
    int Gx[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
    int Gy[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};
    for (int y = 1; y < h - 1; y++) {
        for (int x = 1; x < w - 1; x++) {
            float vXr = 0, vYr = 0, vXg = 0, vYg = 0, vXb = 0, vYb = 0;
            for (int ky = -1; ky <= 1; ky++) for (int kx = -1; kx <= 1; kx++) {
                int idx = (y + ky) * w + (x + kx); const Pixel& p = input[idx];
                vXr += p.r * Gx[ky+1][kx+1]; vYr += p.r * Gy[ky+1][kx+1];
                vXg += p.g * Gx[ky+1][kx+1]; vYg += p.g * Gy[ky+1][kx+1];
                vXb += p.b * Gx[ky+1][kx+1]; vYb += p.b * Gy[ky+1][kx+1];
            }
            int mR = std::min(255, (int)std::sqrt(vXr*vXr + vYr*vYr));
            int mG = std::min(255, (int)std::sqrt(vXg*vXg + vYg*vYg));
            int mB = std::min(255, (int)std::sqrt(vXb*vXb + vYb*vYb));
            output[y * w + x] = {(uint8_t)mR, (uint8_t)mG, (uint8_t)mB};
        }
    }
}

std::string readKernelFile(const std::string &fileName) {
    std::ifstream file(fileName); if (!file.is_open()) throw std::runtime_error("Failed to open kernel file: " + fileName);
    std::ostringstream oss; oss << file.rdbuf(); return oss.str();
}

int main() {
    std::cout << "=== Task 1.1 + 1.2 + 1.3 + 1.4: Tiled ===" << std::endl;
    try {
        std::vector<cl::Platform> platforms; cl::Platform::get(&platforms);
        if (platforms.empty()) { std::cerr << "No OpenCL platforms found." << std::endl; return 1; }
        cl::Platform platform = platforms[0]; std::vector<cl::Device> devices; platform.getDevices(CL_DEVICE_TYPE_GPU, &devices);
        if (devices.empty()) { std::cerr << "No GPU devices found." << std::endl; return 1; }
        cl::Device device = devices[0]; cl::Context context(device);
        cl::CommandQueue queue(context, device, CL_QUEUE_PROFILING_ENABLE);

        std::string kernelSource = readKernelFile("kernel_3.cl");
        cl::Program::Sources sources(1, std::make_pair(kernelSource.c_str(), kernelSource.length()));
        cl::Program program(context, sources);
        program.build({device}, "-cl-std=CL1.2 -cl-fast-relaxed-math -cl-mad-enable");
        cl::Kernel kernel(program, "sobel_tiled");

        int wg_sizes[][2] = {{8,1},{8,8},{16,2},{16,8},{16,16},{32,8},{32,16},{32,32}}; int num = sizeof(wg_sizes)/sizeof(wg_sizes[0]);
        std::ofstream report("report1.dat"); report << "# Task 1.1 + 1.2 + 1.3 + 1.4: Tiled\n# WG_Width WG_Height CPU_Time(ms) GPU_Time(ms) Speedup\n";

        for (int wi=0; wi<num; ++wi) {
            int wg_x = wg_sizes[wi][0], wg_y = wg_sizes[wi][1];
            std::cout << "\nTesting work-group size: " << wg_x << "x" << wg_y << std::endl;
            double total_cpu=0.0, total_gpu=0.0; int frames=0;
            for (int i=START_FRAME; i<=END_FRAME; ++i) {
                char in_name[256]; sprintf(in_name, "%s%s%03d.ppm", INPUT_DIR.c_str(), FILE_PREFIX.c_str(), i);
                std::vector<Pixel> input; int w,h; if (!read_ppm(in_name, input, w, h)) continue;
                std::vector<Pixel> cpu_out(w*h);
                auto c0=std::chrono::high_resolution_clock::now(); cpu_sobel(input, cpu_out, w, h); auto c1=std::chrono::high_resolution_clock::now();
                total_cpu += std::chrono::duration<double,std::milli>(c1-c0).count();

                std::vector<unsigned char> in_bytes(w*h*3), out_bytes(w*h);
                for (int p=0;p<w*h;++p){ in_bytes[p*3]=input[p].r; in_bytes[p*3+1]=input[p].g; in_bytes[p*3+2]=input[p].b; }
                cl::Buffer bufIn(context, CL_MEM_READ_ONLY|CL_MEM_COPY_HOST_PTR, sizeof(unsigned char)*w*h*3, in_bytes.data());
                cl::Buffer bufOut(context, CL_MEM_WRITE_ONLY, sizeof(unsigned char)*w*h);
                kernel.setArg(0, bufIn); kernel.setArg(1, bufOut); kernel.setArg(2, w); kernel.setArg(3, h);
                cl::NDRange global(w, h), local(wg_x, wg_y);
                auto g0=std::chrono::high_resolution_clock::now(); queue.enqueueNDRangeKernel(kernel, cl::NullRange, global, local); queue.finish(); auto g1=std::chrono::high_resolution_clock::now();
                total_gpu += std::chrono::duration<double,std::milli>(g1-g0).count();
                queue.enqueueReadBuffer(bufOut, CL_TRUE, 0, sizeof(unsigned char)*w*h, out_bytes.data());
                frames++;
            }
            if (frames>0){ double avg_cpu=total_cpu/frames, avg_gpu=total_gpu/frames, speedup=avg_cpu/avg_gpu; std::cout<<"Frames processed: "<<frames<<"\nAvg CPU time: "<<std::fixed<<std::setprecision(3)<<avg_cpu<<" ms\nAvg GPU time: "<<avg_gpu<<" ms\nSpeedup: "<<std::setprecision(2)<<speedup<<"x\n"; report<<wg_x<<" "<<wg_y<<" "<<avg_cpu<<" "<<avg_gpu<<" "<<speedup<<"\n"; }
        }
        report.close(); std::cout << "\nResults written to report1.dat" << std::endl;
    } catch(const cl::Error& e){ std::cerr << "OpenCL error: "<<e.what()<<"("<<e.err()<<")"<<std::endl; return 1; }
    return 0;
}
