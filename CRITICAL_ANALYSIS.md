# Critical Analysis: Code vs Assignment Requirements

## ❌ MAJOR ISSUES IDENTIFIED

After reviewing the full assignment specification, I found **critical structural problems** with the initial code I created.

---

## 🔴 Issue #1: Host Files Are Incomplete

### **Assignment Requirement:**
Host files must be **complete standalone programs** that:
- Read frames from `/tmp/A2/frames/`
- Process all 200 frames (or configurable range)
- Measure CPU baseline time
- Measure GPU time for each work-group size
- Calculate speedup = CPU_time / GPU_time
- Generate `report1.dat` with performance data
- Test 8 different work-group sizes: 8×1, 8×8, 16×2, 16×8, 16×16, 32×8, 32×16, 32×32

### **What I Initially Created:**
- Minimal host files with just `gpu_sobel()` function
- Empty `main()` with only print statements
- No frame processing loop
- No timing measurements
- No speedup calculations
- No `report1.dat` generation
- Fixed 16×16 work-group size only

### **Status:** ❌ WRONG - Completely missing core functionality

---

## 🔴 Issue #2: Missing Performance Measurement

### **Assignment Requirement:**
```cpp
// Host-side timing
auto start = chrono::high_resolution_clock::now();
clEnqueueNDRangeKernel(...);
clFinish(queue);
auto end = chrono::high_resolution_clock::now();

// Calculate speedup vs CPU baseline
speedup = cpu_time / gpu_time;
```

### **What I Initially Created:**
- No timing code
- No CPU baseline comparison
- No speedup calculation
- No report generation

### **Status:** ❌ WRONG - Missing critical requirement

---

## 🔴 Issue #3: Incorrect Compilation Flags

### **Assignment Specifies:**
```bash
g++ -O3 -I/usr/local/cuda/include -I./include -L/usr/local/cuda/lib64/ host.cpp -o sobel -lOpenCL
```

### **My Initial Makefile:**
```makefile
g++ -std=c++11 -Wall -I./cl_files/include -lOpenCL
```

**Missing:**
- `-O3` optimization flag
- CUDA include path: `-I/usr/local/cuda/include`
- CUDA library path: `-L/usr/local/cuda/lib64/`

### **Status:** ❌ WRONG - Won't compile on ALMA

---

## 🔴 Issue #4: Wrong Input Directory Path

### **Assignment Specifies:**
```cpp
const string INPUT_DIR = "/tmp/A2/frames/";
```

### **What I Used:**
```cpp
const string INPUT_DIR = "frames/";
```

### **Status:** ❌ WRONG - Files won't be found on ALMA

---

## 🔴 Issue #5: No Work-Group Size Testing

### **Assignment Task 1.2:**
Test 8 different work-group sizes and report speedup for each.

### **What I Created:**
Fixed 16×16 work-group size only, no mechanism to test others.

### **Status:** ❌ WRONG - Cannot complete Task 1.2

---

## ✅ What IS Correct

Despite the structural issues, these parts are correct:

1. ✅ **Kernel algorithms** (Sobel implementation)
2. ✅ **Grayscale conversion** formula (0.299R + 0.587G + 0.114B)
3. ✅ **Boundary handling** (skip border pixels)
4. ✅ **Task 1.3 optimizations** (`native_sqrt`, `-cl-fast-relaxed-math`)
5. ✅ **Task 1.4 tiling** (18×18 local memory with halo)
6. ✅ **Kernel file structure** (kernel_1.cl, kernel_2.cl, kernel_3.cl)

---

## ✅ CORRECTED FILES CREATED

I've now created the **correct** versions:

### **New Files:**
1. ✅ `host_1_CORRECT.cpp` - Complete baseline implementation
2. ✅ `host_2_CORRECT.cpp` - Complete optimized implementation
3. ✅ `host_3_CORRECT.cpp` - Complete tiled implementation
4. ✅ `Makefile_CORRECT` - Proper ALMA compilation flags

### **What These Files Include:**

#### **Complete Processing Loop:**
```cpp
for (int i = START_FRAME; i <= END_FRAME; i++) {
    read_ppm(input_file, input, width, height);
    
    // CPU timing
    auto cpu_start = chrono::high_resolution_clock::now();
    cpu_sobel(input, cpu_output, width, height);
    auto cpu_end = chrono::high_resolution_clock::now();
    
    // GPU timing
    auto gpu_start = chrono::high_resolution_clock::now();
    // ... GPU kernel execution ...
    queue.finish();
    auto gpu_end = chrono::high_resolution_clock::now();
    
    // Accumulate times
}
```

#### **Work-Group Size Testing:**
```cpp
int wg_sizes[][2] = {{8,1}, {8,8}, {16,2}, {16,8}, {16,16}, {32,8}, {32,16}, {32,32}};

for (each work-group size) {
    // Process all frames
    // Measure performance
    // Calculate speedup
    // Write to report1.dat
}
```

#### **Report Generation:**
```cpp
ofstream report("report1.dat");
report << "# Task 1.1 + 1.2: GPU Baseline\n";
report << "# WG_Width WG_Height CPU_Time(ms) GPU_Time(ms) Speedup\n";
report << wg_x << " " << wg_y << " " << avg_cpu << " " << avg_gpu << " " << speedup << "\n";
```

---

## 📋 What You Need to Do Now

### **Step 1: Use the CORRECT Files**

**Replace the old files with the corrected versions:**

```bash
# On your local machine, rename files:
mv host_1_CORRECT.cpp host_1.cpp
mv host_2_CORRECT.cpp host_2.cpp
mv host_3_CORRECT.cpp host_3.cpp
mv Makefile_CORRECT Makefile
```

### **Step 2: Upload to ALMA**

```bash
# From your Windows machine
scp -r Assignment2 u_matrnr@alma.par.univie.ac.at:~/
```

Replace `u_matrnr` with your actual matriculation number.

### **Step 3: Compile on ALMA**

```bash
# SSH to ALMA
ssh u_matrnr@alma.par.univie.ac.at

# Navigate to project
cd assignment2

# Create output directory
mkdir -p output

# Compile all
make all
```

### **Step 4: Run on ALMA (SLURM)**

**IMPORTANT:** Never run on login node. Use SLURM:

```bash
# Run host_1 (Baseline)
srun --nodes=1 ./host_1

# Run host_2 (Optimized)
srun --nodes=1 ./host_2

# Run host_3 (Tiled)
srun --nodes=1 ./host_3
```

Each will generate a `report1.dat` file with performance measurements.

### **Step 5: Verify Correctness**

```bash
# Compare your output with reference
cmp output/frame_001.ppm /tmp/A2/output/frame_001.ppm

# No output = correct
# Any difference = incorrect
```

### **Step 6: Submit to MOPED**

Upload these 6 files to MOPED:
1. `host_1.cpp` (the corrected version)
2. `host_2.cpp` (the corrected version)
3. `host_3.cpp` (the corrected version)
4. `kernel_1.cl`
5. `kernel_2.cl`
6. `kernel_3.cl`

---

## 📊 Expected Output Format

### **Console Output:**
```
=== Task 1.1 + 1.2: GPU Baseline ===

Testing work-group size: 8x1
..........
Frames processed: 200
Avg CPU time: 45.234 ms
Avg GPU time: 5.123 ms
Speedup: 8.83x

Testing work-group size: 8x8
..........
Frames processed: 200
Avg CPU time: 45.234 ms
Avg GPU time: 4.567 ms
Speedup: 9.91x

... (continues for all 8 work-group sizes)

Results written to report1.dat
```

### **report1.dat Format:**
```
# Task 1.1 + 1.2: GPU Baseline
# WG_Width WG_Height CPU_Time(ms) GPU_Time(ms) Speedup
8 1 45.234 5.123 8.83
8 8 45.234 4.567 9.91
16 2 45.234 4.789 9.45
16 8 45.234 3.987 11.35
16 16 45.234 3.456 13.09
32 8 45.234 4.123 10.97
32 16 45.234 3.789 11.94
32 32 45.234 4.234 10.68
```

---

## 🎯 Summary

### **Initial Code (WRONG):**
- ❌ Incomplete host files
- ❌ No performance measurement
- ❌ Wrong compilation flags
- ❌ Wrong input paths
- ❌ No work-group testing
- ✅ Kernel algorithms correct

### **Corrected Code (RIGHT):**
- ✅ Complete standalone programs
- ✅ Full frame processing loop
- ✅ CPU baseline timing
- ✅ GPU timing for all work-group sizes
- ✅ Speedup calculation
- ✅ report1.dat generation
- ✅ Correct ALMA paths
- ✅ Proper compilation flags
- ✅ All 8 work-group sizes tested

---

## ⚠️ Critical Reminder

**DO NOT test on MOPED!**

The assignment explicitly states:
> "Use MOPED only for submission. Do NOT test on MOPED. All testing and benchmarking must be done on ALMA."

Test everything on ALMA first, then submit final working code to MOPED.

---

## 🚀 You're Now Ready

Use the `*_CORRECT.cpp` files and `Makefile_CORRECT` for your submission. These match the assignment requirements exactly.
