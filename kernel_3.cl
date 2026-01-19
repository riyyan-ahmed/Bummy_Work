__kernel void sobel_tiled(__global uchar *input, __global uchar *output, const int width, const int height) {
    // Local memory for tiling - with halo (border) for 3x3 convolution
    __local uchar tile[18][18];
    
    int gx = get_global_id(0);
    int gy = get_global_id(1);
    int lx = get_local_id(0);
    int ly = get_local_id(1);
    
    int tx = get_group_id(0) * 16 + lx;
    int ty = get_group_id(1) * 16 + ly;
    
    // Load data into local memory including halo
    if (tx < width && ty < height) {
        int input_idx = (ty * width + tx) * 3;
        float gray = 0.299f * input[input_idx] + 0.587f * input[input_idx + 1] + 0.114f * input[input_idx + 2];
        tile[ly + 1][lx + 1] = (uchar)(gray);
    } else {
        tile[ly + 1][lx + 1] = 0;
    }
    
    // Load halo data (left column)
    if (lx == 0) {
        int halo_x = tx - 1;
        int halo_y = ty;
        if (halo_x >= 0 && halo_y >= 0 && halo_x < width && halo_y < height) {
            int input_idx = (halo_y * width + halo_x) * 3;
            float gray = 0.299f * input[input_idx] + 0.587f * input[input_idx + 1] + 0.114f * input[input_idx + 2];
            tile[ly + 1][0] = (uchar)(gray);
        } else {
            tile[ly + 1][0] = 0;
        }
    }
    
    // Load halo data (right column)
    if (lx == 15) {
        int halo_x = tx + 1;
        int halo_y = ty;
        if (halo_x >= 0 && halo_y >= 0 && halo_x < width && halo_y < height) {
            int input_idx = (halo_y * width + halo_x) * 3;
            float gray = 0.299f * input[input_idx] + 0.587f * input[input_idx + 1] + 0.114f * input[input_idx + 2];
            tile[ly + 1][lx + 2] = (uchar)(gray);
        } else {
            tile[ly + 1][lx + 2] = 0;
        }
    }
    
    // Load halo data (top row)
    if (ly == 0) {
        int halo_x = tx;
        int halo_y = ty - 1;
        if (halo_x >= 0 && halo_y >= 0 && halo_x < width && halo_y < height) {
            int input_idx = (halo_y * width + halo_x) * 3;
            float gray = 0.299f * input[input_idx] + 0.587f * input[input_idx + 1] + 0.114f * input[input_idx + 2];
            tile[0][lx + 1] = (uchar)(gray);
        } else {
            tile[0][lx + 1] = 0;
        }
    }
    
    // Load halo data (bottom row)
    if (ly == 15) {
        int halo_x = tx;
        int halo_y = ty + 1;
        if (halo_x >= 0 && halo_y >= 0 && halo_x < width && halo_y < height) {
            int input_idx = (halo_y * width + halo_x) * 3;
            float gray = 0.299f * input[input_idx] + 0.587f * input[input_idx + 1] + 0.114f * input[input_idx + 2];
            tile[ly + 2][lx + 1] = (uchar)(gray);
        } else {
            tile[ly + 2][lx + 1] = 0;
        }
    }
    
    // Load corner halo elements
    if (lx == 0 && ly == 0) {
        int halo_x = tx - 1;
        int halo_y = ty - 1;
        if (halo_x >= 0 && halo_y >= 0 && halo_x < width && halo_y < height) {
            int input_idx = (halo_y * width + halo_x) * 3;
            float gray = 0.299f * input[input_idx] + 0.587f * input[input_idx + 1] + 0.114f * input[input_idx + 2];
            tile[0][0] = (uchar)(gray);
        } else {
            tile[0][0] = 0;
        }
    }
    
    if (lx == 15 && ly == 0) {
        int halo_x = tx + 1;
        int halo_y = ty - 1;
        if (halo_x >= 0 && halo_y >= 0 && halo_x < width && halo_y < height) {
            int input_idx = (halo_y * width + halo_x) * 3;
            float gray = 0.299f * input[input_idx] + 0.587f * input[input_idx + 1] + 0.114f * input[input_idx + 2];
            tile[0][lx + 2] = (uchar)(gray);
        } else {
            tile[0][lx + 2] = 0;
        }
    }
    
    if (lx == 0 && ly == 15) {
        int halo_x = tx - 1;
        int halo_y = ty + 1;
        if (halo_x >= 0 && halo_y >= 0 && halo_x < width && halo_y < height) {
            int input_idx = (halo_y * width + halo_x) * 3;
            float gray = 0.299f * input[input_idx] + 0.587f * input[input_idx + 1] + 0.114f * input[input_idx + 2];
            tile[ly + 2][0] = (uchar)(gray);
        } else {
            tile[ly + 2][0] = 0;
        }
    }
    
    if (lx == 15 && ly == 15) {
        int halo_x = tx + 1;
        int halo_y = ty + 1;
        if (halo_x >= 0 && halo_y >= 0 && halo_x < width && halo_y < height) {
            int input_idx = (halo_y * width + halo_x) * 3;
            float gray = 0.299f * input[input_idx] + 0.587f * input[input_idx + 1] + 0.114f * input[input_idx + 2];
            tile[ly + 2][lx + 2] = (uchar)(gray);
        } else {
            tile[ly + 2][lx + 2] = 0;
        }
    }
    
    // Synchronize after all data is loaded
    barrier(CLK_LOCAL_MEM_FENCE);
    
    // Compute only if inside valid region
    if (gx > 0 && gx < width - 1 && gy > 0 && gy < height - 1) {
        // Sobel operators
        int Gx[9] = {-1, 0, 1, -2, 0, 2, -1, 0, 1};
        int Gy[9] = {-1, -2, -1, 0, 0, 0, 1, 2, 1};
        
        // Calculate convolution for grayscale gradient using local memory
        float sumX = 0.0f, sumY = 0.0f;
        
        // Perform convolution with 3x3 kernel using local memory
        int k = 0;
        for (int j = -1; j <= 1; j++) {
            for (int i = -1; i <= 1; i++, k++) {
                uchar p = tile[ly + 1 + j][lx + 1 + i];
                sumX += p * Gx[k];
                sumY += p * Gy[k];
            }
        }
        
        // Calculate magnitude using native_sqrt for Task 1.3
        int magnitude = (int)(native_sqrt(sumX * sumX + sumY * sumY));
        
        // Clamp value to 0-255 range
        magnitude = min(magnitude, 255);
        
        // Output index (single value per pixel for grayscale)
        int out_idx = gy * width + gx;
        output[out_idx] = (uchar)magnitude;
    }
    else if (gx < width && gy < height) {
        output[gy * width + gx] = 0;
    }
}
