%%writefile search_phonebook_single_list.cu
#include <bits/stdc++.h>
#include <cuda.h>
#include <cuda_runtime.h>

using namespace std;

#define MAX_LINE_LEN 100   // Max length for "Name","Number" including quotes and comma

// Device function: check if substring exists in a line
__device__ bool contains_substring(const char* line, const char* substr, int substr_len) {
    for (int i = 0; line[i] != '\0'; ++i) {
        int j = 0;
        while (line[i + j] != '\0' && j < substr_len && line[i + j] == substr[j]) {
            ++j;
        }
        if (j == substr_len) {
            return true;
        }
    }
    return false;
}

// Kernel: each thread checks one full contact line
__global__ void searchPhonebook(
    char* d_lines,           // flat array of all contact lines
    int num_contacts,
    char* d_search,
    int search_len,
    int* d_results           // 1 = match, 0 = no match
) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;

    if (idx < num_contacts) {
        char* current_line = d_lines + idx * MAX_LINE_LEN;
        d_results[idx] = contains_substring(current_line, d_search, search_len) ? 1 : 0;
    }
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Usage: " << argv[0] << " <search_string> <threads_per_block>\n";
        return 1;
    }

    string search_string = argv[1];
    int threads_per_block = atoi(argv[2]);

    string file_name = "/content/drive/MyDrive/Parallel DataSet/phonebook1.txt";

    // We'll store full lines here
    vector<string> all_lines;

    ifstream file(file_name);
    if (!file.is_open()) {
        cerr << "Error opening file: " << file_name << endl;
        return 1;
    }

    string line;
    while (getline(file, line)) {
        if (line.empty()) continue;
        // Optional: skip invalid lines
        if (line.find("\",\"") == string::npos) continue;
        all_lines.push_back(line);
    }
    file.close();

    int num_contacts = all_lines.size();
    if (num_contacts == 0) {
        cerr << "No contacts found.\n";
        return 1;
    }

    // Host: prepare flat char array of full lines
    char* h_lines = (char*)malloc(num_contacts * MAX_LINE_LEN);
    int* h_results = (int*)malloc(num_contacts * sizeof(int));

    for (int i = 0; i < num_contacts; ++i) {
        strncpy(h_lines + i * MAX_LINE_LEN,
                all_lines[i].c_str(),
                MAX_LINE_LEN - 1);
        h_lines[i * MAX_LINE_LEN + MAX_LINE_LEN - 1] = '\0';  // ensure null-termination
    }

    // Device memory
    char *d_lines, *d_search;
    int* d_results;

    int search_len = search_string.length();

    cudaMalloc(&d_lines,   num_contacts * MAX_LINE_LEN);
    cudaMalloc(&d_results, num_contacts * sizeof(int));
    cudaMalloc(&d_search,  search_len + 1);

    cudaMemcpy(d_lines, h_lines,
               num_contacts * MAX_LINE_LEN,
               cudaMemcpyHostToDevice);

    cudaMemcpy(d_search, search_string.c_str(),
               search_len + 1,
               cudaMemcpyHostToDevice);

    // Launch kernel
    int blocks = (num_contacts + threads_per_block - 1) / threads_per_block;
    searchPhonebook<<<blocks, threads_per_block>>>(
        d_lines, num_contacts, d_search, search_len, d_results
    );

    cudaError_t err = cudaGetLastError();
    if (err != cudaSuccess) {
        cerr << "CUDA kernel error: " << cudaGetErrorString(err) << endl;
        return 1;
    }

    cudaDeviceSynchronize();

    // Get results back
    cudaMemcpy(h_results, d_results,
               num_contacts * sizeof(int),
               cudaMemcpyDeviceToHost);

    // Collect and print matching lines
    cout << "\nSearch Results (Ascending Order):\n";
    vector<string> matched;
    for (int i = 0; i < num_contacts; ++i) {
        if (h_results[i] == 1) {
            matched.push_back(all_lines[i]);
        }
    }

    // Sort the original lines (optional)
    sort(matched.begin(), matched.end());

    if (matched.empty()) {
        cout << "No matches found.\n";
    } else {
        for (const auto& entry : matched) {
            cout << entry << endl;
        }
    }

    // Cleanup
    free(h_lines);
    free(h_results);
    cudaFree(d_lines);
    cudaFree(d_results);
    cudaFree(d_search);

    return 0;
}

// !nvcc -arch=sm_75 -O2 search_phonebook_single_list.cu -o search_phonebook
// !./search_phonebook TANBIR 512
