#include <iostream>
#include <vector>
#include <algorithm>
#include <mpi.h>
#include <omp.h>
#include <cstdlib>
#include <ctime>

// Слияние двух подмассивов (классический Merge)
void merge(std::vector<int>& arr, int left, int mid, int right) {
    int n1 = mid - left + 1;
    int n2 = right - mid;
    std::vector<int> L(n1), R(n2);
    for (int i = 0; i < n1; i++) L[i] = arr[left + i];
    for (int j = 0; j < n2; j++) R[j] = arr[mid + 1 + j];

    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        if (L[i] <= R[j]) arr[k++] = L[i++];
        else arr[k++] = R[j++];
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];
}

// Параллельная сортировка слиянием (OpenMP Tasks)
void mergeSortOMP(std::vector<int>& arr, int left, int right) {
    if (left < right) {
        // Если массив маленький, сортируем последовательно (оптимизация)
        if (right - left < 1000) {
            std::sort(arr.begin() + left, arr.begin() + right + 1);
        } else {
            int mid = left + (right - left) / 2;
            #pragma omp task shared(arr)
            mergeSortOMP(arr, left, mid);

            #pragma omp task shared(arr)
            mergeSortOMP(arr, mid + 1, right);

            #pragma omp taskwait
            merge(arr, left, mid, right);
        }
    }
}

// Слияние двух векторов (для этапа MPI)
std::vector<int> mergeVectors(const std::vector<int>& v1, const std::vector<int>& v2) {
    std::vector<int> result(v1.size() + v2.size());
    size_t i = 0, j = 0, k = 0;
    while (i < v1.size() && j < v2.size()) {
        if (v1[i] < v2[j]) result[k++] = v1[i++];
        else result[k++] = v2[j++];
    }
    while (i < v1.size()) result[k++] = v1[i++];
    while (j < v2.size()) result[k++] = v2[j++];
    return result;
}

int main(int argc, char** argv) {
    int rank, size;
    // Поддержка многопоточности в MPI (на всякий случай, хотя здесь используем процессы раздельно)
    int provided;
    MPI_Init_thread(&argc, &argv, MPI_THREAD_FUNNELED, &provided);
    
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int n = 1000000; // Размер массива по умолчанию
    if (rank == 0 && argc > 1) n = atoi(argv[1]);

    // Рассылаем размер n всем процессам
    MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);

    // Дополняем n, чтобы делилось нацело на size (упрощение логики)
    int remainder = n % size;
    int padding = (remainder == 0) ? 0 : size - remainder;
    n += padding;

    std::vector<int> data;
    if (rank == 0) {
        data.resize(n);
        srand(42); // Фиксированный сид для воспроизводимости
        for (int i = 0; i < n; ++i) data[i] = rand() % 100000;
        // Заполним "хвост" (padding) максимальными значениями, чтобы они ушли в конец
        if (padding > 0) {
            for(int i = n - padding; i < n; i++) data[i] = 2147483647;
        }
        std::cout << "Sorting " << n << " elements on " << size << " processes." << std::endl;
    }

    int local_n = n / size;
    std::vector<int> local_data(local_n);

    // Этап 1: Рассылка данных (Scatter)
    MPI_Scatter(data.data(), local_n, MPI_INT, 
                local_data.data(), local_n, MPI_INT, 
                0, MPI_COMM_WORLD);

    double start = MPI_Wtime();

    // Этап 2: Локальная сортировка (OpenMP)
    #pragma omp parallel
    {
        #pragma omp single
        mergeSortOMP(local_data, 0, local_n - 1);
    }

    // Этап 3: Параллельное слияние (Tree Reduction)
    int step = 1;
    while (step < size) {
        if (rank % (2 * step) == 0) {
            int partner = rank + step;
            if (partner < size) {
                int recv_sz;
                MPI_Status status;
                MPI_Probe(partner, 0, MPI_COMM_WORLD, &status);
                MPI_Get_count(&status, MPI_INT, &recv_sz);
                
                std::vector<int> recv_buf(recv_sz);
                MPI_Recv(recv_buf.data(), recv_sz, MPI_INT, partner, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                
                local_data = mergeVectors(local_data, recv_buf);
            }
        } else {
            int partner = rank - step;
            MPI_Send(local_data.data(), local_data.size(), MPI_INT, partner, 0, MPI_COMM_WORLD);
            break; // Процесс завершил свою работу по слиянию
        }
        step *= 2;
    }

    double end = MPI_Wtime();

    if (rank == 0) {
        // Удаляем padding (лишние элементы), если был
        if (padding > 0) {
            local_data.resize(local_data.size() - padding);
        }
        
        std::cout << "Time: " << end - start << " sec." << std::endl;
        
        // Проверка
        bool correct = true;
        for (size_t i = 0; i < local_data.size() - 1; ++i) {
            if (local_data[i] > local_data[i+1]) {
                correct = false; break;
            }
        }
        std::cout << "Sorted correctly: " << (correct ? "YES" : "NO") << std::endl;
    }

    MPI_Finalize();
    return 0;
}
