// Trivial kernel to prove the toolchain: y[i] = a*x[i] + y[i] on the GPU, checked on the host.
#include <cstdio>
#include <cuda_runtime.h>
__global__ void saxpy(int n, float a, const float *x, float *y) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) y[i] = a * x[i] + y[i];
}
int main() {
    const int n = 1 << 20;
    float *x, *y;
    if (cudaMallocManaged(&x, n * sizeof(float)) != cudaSuccess || cudaMallocManaged(&y, n * sizeof(float)) != cudaSuccess) { printf("alloc failed\n"); return 1; }
    for (int i = 0; i < n; i++) { x[i] = (float)i; y[i] = 1.0f; }
    saxpy<<<(n + 255) / 256, 256>>>(n, 2.0f, x, y);
    cudaError_t e = cudaDeviceSynchronize();
    if (e != cudaSuccess) { printf("kernel failed: %s\n", cudaGetErrorString(e)); return 1; }
    long bad = 0; for (int i = 0; i < n; i++) bad += y[i] != 2.0f * (float)i + 1.0f;
    cudaDeviceProp p; cudaGetDeviceProperties(&p, 0);
    printf("device: %s, sm_%d%d, %.1f GiB; saxpy over %d elements: %ld wrong\n", p.name, p.major, p.minor, p.totalGlobalMem / 1073741824.0, n, bad);
    return bad != 0;
}
