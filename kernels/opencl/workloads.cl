__kernel void vector_multiply(__global const float* a, __global const float* b, __global float* out) {
    size_t i = get_global_id(0);
    out[i] = a[i] * b[i];
}

__kernel void reduce_values(__global const float* a, __global const float* b,
                            __global float* out, ulong count, uint dot_pass,
                            __local float* scratch) {
    size_t i = get_global_id(0), lane = get_local_id(0);
    scratch[lane] = i >= count ? 0.0f : (dot_pass ? a[i] * b[i] : a[i]);
    for (size_t stride = get_local_size(0) / 2; stride; stride /= 2) {
        barrier(CLK_LOCAL_MEM_FENCE);
        if (lane < stride) scratch[lane] += scratch[lane + stride];
    }
    if (lane == 0) out[get_group_id(0)] = scratch[0];
}

__kernel void transpose(__global const float* a, __global float* out) {
    size_t x = get_global_id(0), y = get_global_id(1);
    out[x * get_global_size(1) + y] = a[y * get_global_size(0) + x];
}

__kernel void grayscale(__global const float* rgb, __global float* out) {
    size_t i = get_global_id(0);
    out[i] = dot(vload3(i, rgb), (float3)(0.299f, 0.587f, 0.114f));
}

__kernel void filter_image(__global const float* a, __global float* out, uint sobel) {
    size_t x = get_global_id(0), y = get_global_id(1);
    size_t w = get_global_size(0), h = get_global_size(1);
    size_t l = x ? x - 1 : x, r = x + 1 < w ? x + 1 : x;
    size_t t = (y ? y - 1 : y) * w, m = y * w, b = (y + 1 < h ? y + 1 : y) * w;
    if (sobel) {
        float gx = a[t+r] - a[t+l] + 2*(a[m+r] - a[m+l]) + a[b+r] - a[b+l];
        float gy = a[b+l] - a[t+l] + 2*(a[b+x] - a[t+x]) + a[b+r] - a[t+r];
        out[m+x] = sqrt(gx*gx + gy*gy);
    } else {
        out[m+x] = (a[t+l]+a[t+x]+a[t+r]+a[m+l]+a[m+x]+a[m+r]+a[b+l]+a[b+x]+a[b+r])/9.0f;
    }
}
