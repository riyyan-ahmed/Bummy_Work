# How to Test Your Code on ALMA

## Step 1: Connect to ALMA

Open your terminal/command prompt and SSH to ALMA:

```bash
ssh your_username@alma.cs.youruni.edu
```

Replace `your_username` with your actual university username and `alma.cs.youruni.edu` with the correct ALMA hostname (check your university documentation or ask your instructor).

## Step 2: Transfer Files to ALMA

From your local machine (Windows), use SCP or WinSCP:

### Using SCP (from PowerShell or Command Prompt):
```bash
scp -r "c:\Users\rayyan.shabbir\Downloads\Assignment2" your_username@alma:/home/your_username/
```

### Using WinSCP (GUI):
1. Download WinSCP from https://winscp.net/
2. Connect to ALMA using your credentials
3. Drag and drop the Assignment2 folder to your home directory

## Step 3: Compile on ALMA

Once connected to ALMA via SSH:

```bash
cd Assignment2

# Compile host_1 (Tasks 1.1 + 1.2)
g++ -std=c++11 host_1.cpp -o host_1 -lOpenCL -I./cl_files/include

# Compile host_2 (Tasks 1.1 + 1.2 + 1.3)
g++ -std=c++11 host_2.cpp -o host_2 -lOpenCL -I./cl_files/include

# Compile host_3 (Tasks 1.1 + 1.2 + 1.3 + 1.4)
g++ -std=c++11 host_3.cpp -o host_3 -lOpenCL -I./cl_files/include

# Compile main sobel filter
g++ -std=c++11 filter_sobel.cpp -o filter_sobel -lOpenCL -I./cl_files/include
```

## Step 4: Run Your Programs

```bash
# Test host_1
./host_1

# Test host_2
./host_2

# Test host_3
./host_3

# Run main filter (if you have frames/ directory with input images)
./filter_sobel
```

## Step 5: Check for Errors

If you get compilation errors:
- Check that OpenCL is available: `ls /usr/lib/x86_64-linux-gnu/libOpenCL*`
- Check OpenCL headers: `ls /usr/include/CL/`
- If missing, contact your system administrator

If you get runtime errors about "No OpenCL platforms found":
- Check available devices: `clinfo`
- Make sure you're running on a node with GPU access

## Step 6: Measure Performance

For MOPED submission, you need to measure speedup for different work-group sizes:

```bash
# Edit filter_sobel.cpp and change PROCESSING_MODE to 3
# Then recompile and run
g++ -std=c++11 filter_sobel.cpp -o filter_sobel -lOpenCL -I./cl_files/include
./filter_sobel
```

This will generate a `report1.dat` file with performance measurements.

## Step 7: Submit to MOPED

1. Go to the MOPED platform
2. Upload your files:
   - host_1.cpp
   - host_2.cpp
   - host_3.cpp
   - kernel_1.cl
   - kernel_2.cl
   - kernel_3.cl
3. Click "Try Out" to test on MOPED's ALMA backend
4. Fill in the speedup measurements in the report form
5. Click "Save" to submit

## Required Files for Submission

✓ host_1.cpp - Baseline implementation (Tasks 1.1 + 1.2)
✓ host_2.cpp - With optimizations (Tasks 1.1 + 1.2 + 1.3)
✓ host_3.cpp - With tiling (Tasks 1.1 + 1.2 + 1.3 + 1.4)
✓ kernel_1.cl - Basic Sobel kernel
✓ kernel_2.cl - Optimized Sobel kernel
✓ kernel_3.cl - Tiled Sobel kernel with local memory
✓ cl_files/ directory with OpenCL headers

## Troubleshooting

### "Failed to open kernel file"
- Make sure kernel_1.cl, kernel_2.cl, kernel_3.cl are in the same directory as the executables
- Check file permissions: `ls -l *.cl`

### "No OpenCL platforms found"
- Run `clinfo` to check available OpenCL platforms
- You may need to request a GPU node: `srun --gres=gpu:1 --pty bash`

### Compilation errors about CL/cl.hpp
- Check include path: `-I./cl_files/include`
- Verify headers exist: `ls cl_files/include/CL/`

### Linking errors about -lOpenCL
- Check OpenCL library: `ldconfig -p | grep OpenCL`
- May need to specify library path: `-L/usr/lib/x86_64-linux-gnu -lOpenCL`
