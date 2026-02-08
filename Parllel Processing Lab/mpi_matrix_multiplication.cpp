#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include <time.h>

// Function to print a matrix (flat 1D array in row-major order)
void display(int rows, int cols, int* matrix) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            printf("%4d ", matrix[i * cols + j]);
        }
        printf("\n");
    }
    printf("\n");
}

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int K = 4, M = 4, N = 4, P = 4;  // Small values for quick testing and clear output

    // Broadcast dimensions
    MPI_Bcast(&K, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&M, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&P, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if (K % size != 0) {
        if (rank == 0) {
            printf("Error: Number of matrices (K=%d) must be divisible by number of processes (%d)\n", K, size);
        }
        MPI_Finalize();
        return 1;
    }

    int local_k = K / size;

    // Allocate flat arrays
    int *A = NULL, *B = NULL, *R = NULL;
    int *localA = NULL, *localB = NULL, *localR = NULL;

    if (rank == 0) {
        A = (int*)malloc(K * M * N * sizeof(int));
        B = (int*)malloc(K * N * P * sizeof(int));
        R = (int*)malloc(K * M * P * sizeof(int));

        srand(time(NULL));

        // Initialize A and B with small numbers for easy verification
        for (int k = 0; k < K; k++) {
            for (int i = 0; i < M; i++) {
                for (int j = 0; j < N; j++) {
                    A[k * M * N + i * N + j] = (i + j + k) % 10;  // Simple pattern
                }
            }
            for (int i = 0; i < N; i++) {
                for (int j = 0; j < P; j++) {
                    B[k * N * P + i * P + j] = (i + j + k + 1) % 10;
                }
            }
        }
    }

    localA = (int*)malloc(local_k * M * N * sizeof(int));
    localB = (int*)malloc(local_k * N * P * sizeof(int));
    localR = (int*)malloc(local_k * M * P * sizeof(int));

    MPI_Scatter(A, local_k * M * N, MPI_INT, localA, local_k * M * N, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Scatter(B, local_k * N * P, MPI_INT, localB, local_k * N * P, MPI_INT, 0, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);
    double startTime = MPI_Wtime();

    // Local matrix multiplication
    for (int lk = 0; lk < local_k; lk++) {
        for (int i = 0; i < M; i++) {
            for (int j = 0; j < P; j++) {
                int sum = 0;
                for (int l = 0; l < N; l++) {
                    sum += localA[lk * M * N + i * N + l] * 
                           localB[lk * N * P + l * P + j];
                }
                localR[lk * M * P + i * P + j] = sum % 100;
            }
        }
    }

    double endTime = MPI_Wtime();

    MPI_Gather(localR, local_k * M * P, MPI_INT,
               R, local_k * M * P, MPI_INT, 0, MPI_COMM_WORLD);

    // Print timing
    printf("Process %d: Time taken = %.6f seconds\n", rank, endTime - startTime);

    // Root prints all result matrices
    if (rank == 0) {
        printf("\n=== All Result Matrices R[k] ===\n\n");
        for (int k = 0; k < K; k++) {
            printf("Result Matrix R[%d] (M x P = %d x %d)\n", k, M, P);
            display(M, P, &R[k * M * P]);
        }
    }

    // Clean up memory
    free(localA);
    free(localB);
    free(localR);
    if (rank == 0) {
        free(A);
        free(B);
        free(R);
    }

    MPI_Finalize();
    return 0;
}

/*
# Install MPI (if not already installed)
sudo apt update
sudo apt install openmpi-bin openmpi-common libopenmpi-dev

# Compile
mpicc -o matrix_mul mpi_matrix_multiplication.cpp

# Run with 4 processes
mpirun -np 4 ./matrix_mul

# Run with 8 processes
mpirun -np 8 ./matrix_mul
*/