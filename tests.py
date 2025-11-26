import subprocess
import sys

# Параметры тестов: (количество процессов, размер массива)
test_cases = [
    (1, 1000),          # Последовательный (по сути)
    (2, 10000),         # Малый объем
    (4, 100000),        # Средний
    (4, 1000000),       # Большой
    (3, 50000),         # Нечетное количество процессов (проверка логики дерева)
    (2, 101),           # Некратный размер массива (проверка padding)
]

def run_test():
    print("=== Compiling... ===")
    subprocess.run(["make"], check=True)
    print("=== Compilation Success ===\n")

    passed = 0
    total = len(test_cases)

    for np, size in test_cases:
        print(f"Running test: NP={np}, SIZE={size} ... ", end="", flush=True)
        
        cmd = ["mpirun", "-np", str(np), "./mpi_sort", str(size)]
        
        try:
            # Запускаем процесс и захватываем вывод
            result = subprocess.run(cmd, capture_output=True, text=True, timeout=10)
            
            output = result.stdout
            
            # Ищем ключевую фразу успеха из нашего C++ кода
            if "Sorted correctly: YES" in output:
                print("\033[92m[PASS]\033[0m") # Зеленый цвет
                passed += 1
            else:
                print("\033[91m[FAIL]\033[0m") # Красный цвет
                print(f"Output:\n{output}")
                if result.stderr:
                    print(f"Error:\n{result.stderr}")

        except subprocess.TimeoutExpired:
            print("\033[91m[TIMEOUT]\033[0m")
        except Exception as e:
            print(f"\033[91m[ERROR]\033[0m {e}")

    print(f"\nResult: {passed}/{total} tests passed.")
    
    if passed == total:
        sys.exit(0)
    else:
        sys.exit(1)

if __name__ == "__main__":
    run_test()
