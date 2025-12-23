import subprocess
import re
import os

# Размер массива
N = 10000000  
# Количество процессов для теста
counts = [1, 2, 3, 4] 

print(f"=== BENCHMARKING (Array size: {N}) ===")
print("Mode: Pure MPI scaling (OMP_NUM_THREADS=1)")
print(f"{'NP':<5} | {'Time (sec)':<12} | {'Speedup':<10}")
print("-" * 35)

# !!! ВАЖНО: Заставляем OpenMP работать в 1 поток внутри каждого процесса,
# чтобы процессы MPI не мешали друг другу на одном компьютере.
env = os.environ.copy()
env["OMP_NUM_THREADS"] = "1"

base_time = None

for np in counts:
    cmd = ["mpirun", "-np", str(np), "./mpi_sort", str(N)]
    try:
        # Передаем env с настройкой потоков
        result = subprocess.run(cmd, capture_output=True, text=True, env=env)
        output = result.stdout
        
        match = re.search(r"Time:\s+([0-9\.]+)", output)
        if match:
            time_taken = float(match.group(1))
            
            if base_time is None:
                base_time = time_taken
                speedup = 1.0
            else:
                speedup = base_time / time_taken
            
            print(f"{np:<5} | {time_taken:<12.4f} | {speedup:<10.2f}x")
        else:
            print(f"{np:<5} | {'Error':<12} | {'-':<10}")
            if result.stderr: print(result.stderr)

    except Exception as e:
        print(f"Error running on {np} processes: {e}")

print("-" * 35)
