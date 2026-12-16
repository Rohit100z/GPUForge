__kernel void matmul_naive(__global const float* lhs,
                           __global const float* rhs,
                           __global float* result,
                           uint rows,
                           uint inner,
                           uint cols) {
    uint row = get_global_id(1);
    uint col = get_global_id(0);
    if (row >= rows || col >= cols) {
        return;
    }

    float sum = 0.0f;
    for (uint k = 0; k < inner; ++k) {
        sum += lhs[row * inner + k] * rhs[k * cols + col];
    }
    result[row * cols + col] = sum;
}
