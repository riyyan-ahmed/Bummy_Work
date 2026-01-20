__kernel void sobel_optimized(__global uchar *input, __global uchar *output, const int width, const int height) {
    int x = get_global_id(0);
    int y = get_global_id(1);
    
    // Check boundaries (avoid border pixels)
    if (x < 1 || x >= width - 1 || y < 1 || y >= height - 1) {
        if (x < width && y < height) {
            int out_idx = y * width + x;
            output[out_idx] = 0;
        }
        return;
    }
    
    // Sobel operators
    int Gx[9] = {-1, 0, 1, -2, 0, 2, -1, 0, 1};
    int Gy[9] = {-1, -2, -1, 0, 0, 0, 1, 2, 1};
    
    // Calculate convolution for grayscale gradient
    float sumX = 0.0f, sumY = 0.0f;
    
    // Perform convolution with 3x3 kernel
    for (int ky = -1; ky <= 1; ky++) {
        for (int kx = -1; kx <= 1; kx++) {
            int pixel_x = x + kx;
            int pixel_y = y + ky;
            int pixel_idx = (pixel_y * width + pixel_x) * 3;
            
            // Convert RGB to grayscale
            float gray = 0.299f * input[pixel_idx] + 0.587f * input[pixel_idx + 1] + 0.114f * input[pixel_idx + 2];
            
            int kernel_idx = (ky + 1) * 3 + (kx + 1);
            
            sumX += gray * Gx[kernel_idx];
            sumY += gray * Gy[kernel_idx];
        }
    }
    
    // Calculate magnitude using native_sqrt for Task 1.3 optimization
    int magnitude = (int)(native_sqrt(sumX * sumX + sumY * sumY));
    
    // Clamp value to 0-255 range
    magnitude = magnitude > 255 ? 255 : magnitude;
    
    // Output index (single value per pixel for grayscale)
    int out_idx = y * width + x;
    output[out_idx] = (uchar)magnitude;
}
