%%writefile matrix_array_mul.cu
#include <bits/stdc++.h>
#include <cuda.h>
#include <cuda_runtime.h>

using namespace std;

__global__ void matrixArrayMultiply(
    int *A, int *B, int *C,
    int k, int m, int n, int p)
{
    int mat = blockIdx.z; // matrix index k
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;

    if (mat < k && row < m && col < p) {
        int sum = 0;
        for (int l = 0; l < n; l++) {
            sum += A[mat*m*n + row*n + l] *
                   B[mat*n*p + l*p + col];
        }
        C[mat*m*p + row*p + col] = sum;
    }
}

// CUDA kernel: C[k][i][j] = sum A[k][i][l] * B[k][l][j]

int main(int argc, char *argv[]) {

    if (argc != 6) {
        cout << "Usage: ./matrix_array_mul <threads> <k> <m> <n> <p>\n";
        return 0;
    }

    int threads = atoi(argv[1]); // only for info, not used in block
    int k = atoi(argv[2]);
    int m = atoi(argv[3]);
    int n = atoi(argv[4]);
    int p = atoi(argv[5]);

    int sizeA = k * m * n;
    int sizeB = k * n * p;
    int sizeC = k * m * p;

    vector<int> h_A(sizeA), h_B(sizeB), h_C(sizeC);

    // Initialize matrices
    srand(1);
    for (int i = 0; i < sizeA; i++) h_A[i] = rand() % 5;
    for (int i = 0; i < sizeB; i++) h_B[i] = rand() % 5;

    int *d_A, *d_B, *d_C;
    cudaMalloc(&d_A, sizeA * sizeof(int));
    cudaMalloc(&d_B, sizeB * sizeof(int));
    cudaMalloc(&d_C, sizeC * sizeof(int));

    cudaMemcpy(d_A, h_A.data(), sizeA * sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(d_B, h_B.data(), sizeB * sizeof(int), cudaMemcpyHostToDevice);

    // ✅ SAFE CUDA configuration
    dim3 block(16, 16);   // fixed, safe (256 threads per block)
    dim3 grid(
        (p + block.x - 1) / block.x,
        (m + block.y - 1) / block.y,
        k
    );

    cudaEvent_t start, stop;
    cudaEventCreate(&start);
    cudaEventCreate(&stop);

    cudaEventRecord(start);
    matrixArrayMultiply<<<grid, block>>>(d_A, d_B, d_C, k, m, n, p);

    // ✅ kernel error check
    cudaError_t err = cudaGetLastError();
    if (err != cudaSuccess) {
        cout << "CUDA Kernel Error: " << cudaGetErrorString(err) << endl;
        return 0;
    }

    cudaEventRecord(stop);
    cudaEventSynchronize(stop);

    float time;
    cudaEventElapsedTime(&time, start, stop);

    cudaMemcpy(h_C.data(), d_C, sizeC * sizeof(int), cudaMemcpyDeviceToHost);

    cout << "\nExecution Time: " << time << " ms\n";

    // Print only first matrix (exam-friendly)
    cout << "\nMatrix A[0]:\n";
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++)
            cout << h_A[i*n + j] << " ";
        cout << endl;
    }

    cout << "\nMatrix B[0]:\n";
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < p; j++)
            cout << h_B[i*p + j] << " ";
        cout << endl;
    }

    cout << "\nMatrix C[0]:\n";
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < p; j++)
            cout << h_C[i*p + j] << " ";
        cout << endl;
    }

    cudaFree(d_A);
    cudaFree(d_B);
    cudaFree(d_C);

    return 0;
}


/*Command for running : 

 !nvcc -arch=sm_75 matrix_array_mul.cu -o matrix_mul

 !./matrix_mul 256 10 64 64 64

*/