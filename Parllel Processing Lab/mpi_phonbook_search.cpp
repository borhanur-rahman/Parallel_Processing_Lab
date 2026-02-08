#include <bits/stdc++.h>
#include <mpi.h>
using namespace std;

// মাস্টার থেকে স্ট্রিং পাঠানো
void send_string(const string& text, int dest) {
    int len = text.size() + 1;
    MPI_Send(&len, 1, MPI_INT, dest, 0, MPI_COMM_WORLD);
    MPI_Send(text.c_str(), len, MPI_CHAR, dest, 0, MPI_COMM_WORLD);
}

// মাস্টারে স্ট্রিং গ্রহণ করা
string receive_string(int source) {
    int len;
    MPI_Recv(&len, 1, MPI_INT, source, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    string text(len - 1, '\0');
    MPI_Recv(&text[0], len, MPI_CHAR, source, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    return text;
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // সঠিক আর্গুমেন্ট না থাকলে বন্ধ
    if (argc < 3) {
        if (rank == 0) {
            cout << "Usage: mpirun -np <procs> " << argv[0] << " file1.txt file2.txt ... \"search_term\"\n";
        }
        MPI_Finalize();
        return 1;
    }

    string search_term = argv[argc - 1];
    double start_time = MPI_Wtime();

    if (rank == 0) {
        // মাস্টার প্রসেস (rank 0)

        // সব ফাইলের নাম সংগ্রহ
        vector<string> files;
        for (int i = 1; i < argc - 1; i++) {
            files.push_back(argv[i]);
        }

        // সব ফাইল থেকে লাইন পড়া
        vector<string> all_lines;
        for (const string& file : files) {
            ifstream in(file);
            if (!in) {
                cout << "Cannot open file: " << file << endl;
                continue;
            }
            string line;
            while (getline(in, line)) {
                if (!line.empty()) all_lines.push_back(line);
            }
        }

        int total_lines = all_lines.size();
        int chunk_size = (total_lines + size - 1) / size;

        string master_result;

        // মাস্টার নিজের অংশ সার্চ করে
        int my_start = 0;
        int my_end = min(chunk_size, total_lines);
        for (int i = my_start; i < my_end; i++) {
            if (all_lines[i].find(search_term) != string::npos) {
                master_result += all_lines[i] + "\n";
            }
        }

        // বাকি প্রসেসগুলোকে ডেটা পাঠানো
        for (int i = 1; i < size; i++) {
            int start = i * chunk_size;
            int end = min(start + chunk_size, total_lines);
            
            string chunk;
            for (int j = start; j < end; j++) {
                chunk += all_lines[j] + "\n";
            }
            
            if (!chunk.empty()) {
                send_string(chunk, i);
            }
        }

        // সব ওয়ার্কারের ফলাফল সংগ্রহ
        for (int i = 1; i < size; i++) {
            string worker_result = receive_string(i);
            master_result += worker_result;
        }

        // ফলাফল সেভ করা
        ofstream out("output.txt");
        out << master_result;
        out.close();

        double end_time = MPI_Wtime();
        cout << "Search completed. Results saved in output.txt\n";
        printf("Total time: %.4f seconds\n", end_time - start_time);
    } 
    else {
        // ওয়ার্কার প্রসেসগুলো (rank 1, 2, 3, ...)
        
        string chunk = receive_string(0);
        
        vector<string> local_lines;
        stringstream ss(chunk);
        string line;
        while (getline(ss, line)) {
            if (!line.empty()) local_lines.push_back(line);
        }

        string local_result;
        for (const string& ln : local_lines) {
            if (ln.find(search_term) != string::npos) {
                local_result += ln + "\n";
            }
        }

        send_string(local_result, 0);

        double end_time = MPI_Wtime();
        printf("Process %d finished in %.4f seconds\n", rank, end_time - start_time);
    }

    MPI_Finalize();
    return 0;
}


/*
mpicxx -o search phonebook_search.cpp
mpirun -np 4 ./search phonebook1.txt phonebook2.txt "HOSSAIN"

*/