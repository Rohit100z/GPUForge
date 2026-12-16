__kernel void matmul_tiled(__global const float* lhs,
                           __global const float* rhs,
                           __global float* result,
                           uint rows,
                           uint inner,
                           uint cols,
                           __local float* lhs_tile,
                           __local float* rhs_tile) {
    const uint local_col = get_local_id(0);
    const uint local_row = get_local_id(1);
    const uint col = get_global_id(0);
    const uint row = get_global_id(1);
    const uint tile_count = inner / TILE_SIZE + (inner % TILE_SIZE != 0);
    float sum = 0.0f;

    for (uint tile = 0; tile < tile_count; ++tile) {
        const uint lhs_inner = tile * TILE_SIZE + local_col;
        const uint rhs_inner = tile * TILE_SIZE + local_row;

        lhs_tile[local_row * TILE_SIZE + local_col] =
            row < rows && lhs_inner < inner
                ? lhs[row * inner + lhs_inner]
                : 0.0f;
        rhs_tile[local_row * TILE_SIZE + local_col] =
            rhs_inner < inner && col < cols
                ? rhs[rhs_inner * cols + col]
                : 0.0f;

        barrier(CLK_LOCAL_MEM_FENCE);
        for (uint k = 0; k < TILE_SIZE; ++k) {
            sum += lhs_tile[local_row * TILE_SIZE + k] *
                   rhs_tile[k * TILE_SIZE + local_col];
        }
        barrier(CLK_LOCAL_MEM_FENCE);
    }

    if (row < rows && col < cols) {
        result[row * cols + col] = sum;
    }
}
