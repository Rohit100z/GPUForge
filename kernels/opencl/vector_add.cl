__kernel void vector_add(__global const float* lhs,
                         __global const float* rhs,
                         __global float* result) {
    size_t index = get_global_id(0);
    if (index >= get_global_size(0)) {
        return;
    }
    result[index] = lhs[index] + rhs[index];
}
