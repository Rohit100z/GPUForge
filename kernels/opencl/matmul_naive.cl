__kernel void matmul_naive(__global const float* lhs,
                           __global const float* rhs,
                           __global float* result,
                           uint lhs_cols,
                           uint result_cols) {
    uint row = get_global_id(0);
    uint col = get_global_id(1);
    uint result_rows = get_global_size(0);
    if (row >= result_rows || col >= result_cols) {
        return;
    }

    float sum = 0.0f;
    for (uint inner = 0; inner < lhs_cols; ++inner) {
        sum += lhs[row * lhs_cols + inner] * rhs[inner * result_cols + col];
    }
    result[row * result_cols + col] = sum;
}
