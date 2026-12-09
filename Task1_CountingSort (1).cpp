// ============================================================================
//  CS-250: Data Structures and Algorithms
//  Lab 13 - Task 1: Stable Counting Sort for Records with Negative Keys
//  Class: BSAI 2A
//
//  Sorts struct Student { int id; int marks; } by marks (ascending).
//  Marks can be negative (-50 .. +150) because of the grace system, so every
//  mark is shifted by minVal before it is used as an array index.
// ============================================================================
#include <iostream>
#include <iomanip>
#include <vector>
#include <cstdlib>
#include <ctime>
using namespace std;

struct Student {
    int id;
    int marks;
};

// ----------------------------------------------------------------------------
// Helpers
// ----------------------------------------------------------------------------
void printStudents(const Student* a, int n) {
    cout << "  Index |   ID  | Marks\n";
    cout << "  ------+-------+------\n";
    for (int i = 0; i < n; i++)
        cout << "  " << setw(5) << i << " | " << setw(5) << a[i].id
             << " | " << setw(5) << a[i].marks << "\n";
}

// Verification: true if the records are in ascending order of marks.
bool isSorted(const Student* a, int n) {
    for (int i = 1; i < n; i++)
        if (a[i - 1].marks > a[i].marks) return false;
    return true;
}

// Prints only the keys that occur (count[] can have thousands of entries).
// Keys that never occur simply repeat the previous cumulative value.
void printCountTable(const int* count, const int* shown, int k, int minVal,
                     const char* title) {
    cout << "  " << title << " (key=value, only keys that occur):";
    int printed = 0;
    for (int i = 0; i < k; i++) {
        if (shown[i] == 0) continue;           // skip keys that do not occur
        if (printed % 8 == 0) cout << "\n   ";
        cout << " [" << (i + minVal) << "]=" << count[i];
        printed++;
    }
    cout << "\n";
}

// ----------------------------------------------------------------------------
// Stable counting sort on Student::marks (handles negative marks)
// ----------------------------------------------------------------------------
void countingSort(Student* arr, int n, bool verbose = false) {
    if (n <= 1) return;                        // edge case: empty / single

    // Step 1: find the range of keys
    int minVal = arr[0].marks, maxVal = arr[0].marks;
    for (int i = 1; i < n; i++) {
        if (arr[i].marks < minVal) minVal = arr[i].marks;
        if (arr[i].marks > maxVal) maxVal = arr[i].marks;
    }
    long long kLong = (long long)maxVal - minVal + 1;
    int k = (int)kLong;

    if (verbose)
        cout << "  minVal = " << minVal << ", maxVal = " << maxVal
             << ", k = " << k << "\n";

    // Warn when the key range dwarfs the number of elements
    if (kLong > 10LL * n)
        cout << "  WARNING: k = " << k << " is much larger than n = " << n
             << ". Counting sort allocates k integers (~"
             << (kLong * sizeof(int)) / (1024.0 * 1024.0)
             << " MB) and wastes memory/time here.\n";

    // Step 2: allocate (count starts at zero because of new int[k]())
    int* count = new int[k]();
    Student* output = new Student[n];

    // Step 3: count occurrences (offset by minVal so negatives are valid indices)
    for (int i = 0; i < n; i++)
        count[arr[i].marks - minVal]++;

    int* occurs = nullptr;                     // copy of counts, for printing only
    if (verbose) {
        occurs = new int[k];
        for (int i = 0; i < k; i++) occurs[i] = count[i];
        printCountTable(count, occurs, k, minVal, "count[] BEFORE prefix sums");
    }

    // Step 4: prefix sums -> count[i] = number of elements with key <= i+minVal
    for (int i = 1; i < k; i++)
        count[i] += count[i - 1];

    if (verbose) {
        printCountTable(count, occurs, k, minVal, "count[] AFTER prefix sums");
        delete[] occurs;
    }

    // Step 5: place stably - traverse the input from RIGHT to LEFT
    for (int i = n - 1; i >= 0; i--) {
        int idx = arr[i].marks - minVal;
        output[--count[idx]] = arr[i];
    }

    // Step 6: copy back and free memory
    for (int i = 0; i < n; i++) arr[i] = output[i];
    delete[] count;
    delete[] output;
}

// ----------------------------------------------------------------------------
// Insertion sort (own implementation, used for the benchmark)
// ----------------------------------------------------------------------------
void insertionSort(Student* arr, int n) {
    for (int i = 1; i < n; i++) {
        Student key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j].marks > key.marks) {   // '>' keeps it stable
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

// ----------------------------------------------------------------------------
// Stability check: for every distinct mark, the IDs must appear in the same
// order in the output as they did in the input.
// ----------------------------------------------------------------------------
bool checkStability(const Student* before, const Student* after, int n) {
    for (int i = 0; i < n; i++) {
        int m = before[i].marks;
        vector<int> idsIn, idsOut;
        for (int j = 0; j < n; j++) {
            if (before[j].marks == m) idsIn.push_back(before[j].id);
            if (after[j].marks == m)  idsOut.push_back(after[j].id);
        }
        if (idsIn != idsOut) return false;
    }
    return true;
}

// ----------------------------------------------------------------------------
// Edge-case runner
// ----------------------------------------------------------------------------
void runEdgeCase(const char* name, Student* a, int n) {
    cout << "\n[" << name << "] n = " << n << "\n";
    countingSort(a, n);
    cout << "  Result: ";
    if (n == 0) cout << "(empty)";
    for (int i = 0; i < n && i < 10; i++) cout << a[i].marks << " ";
    if (n > 10) cout << "...";
    cout << "\n  Sorted check: " << (isSorted(a, n) ? "PASS" : "FAIL") << "\n";
}

// ----------------------------------------------------------------------------
// Benchmark: counting sort vs insertion sort
// reps = how many times each sort is repeated and averaged. This is needed
// because counting sort finishes faster than the clock() resolution.
// ----------------------------------------------------------------------------
double timeSort(void (*sorter)(Student*, int), const Student* original, int n,
                int reps) {
    Student* work = new Student[n];
    clock_t start = clock();
    for (int r = 0; r < reps; r++) {
        for (int i = 0; i < n; i++) work[i] = original[i];
        sorter(work, n);
    }
    clock_t end = clock();
    delete[] work;
    return 1000.0 * (end - start) / CLOCKS_PER_SEC / reps;   // ms per run
}

void countingWrapper(Student* a, int n) { countingSort(a, n, false); }

void benchmark() {
    cout << "\n================ BENCHMARK (marks in -50..150) ================\n";
    cout << setw(10) << "n" << setw(22) << "Counting sort (ms)"
         << setw(22) << "Insertion sort (ms)" << setw(14) << "Same output\n";

    int sizes[3] = {1000, 10000, 100000};
    for (int s = 0; s < 3; s++) {
        int n = sizes[s];
        Student* data = new Student[n];
        for (int i = 0; i < n; i++) {
            data[i].id = i;
            data[i].marks = rand() % 201 - 50;
        }
        int repsCounting  = 100;
        int repsInsertion = (n <= 1000) ? 100 : (n <= 10000 ? 10 : 1);

        double tCount = timeSort(countingWrapper, data, n, repsCounting);
        double tIns   = timeSort(insertionSort, data, n, repsInsertion);

        // both sorts are stable, so the two outputs must be identical
        Student* a = new Student[n];
        Student* b = new Student[n];
        for (int i = 0; i < n; i++) a[i] = b[i] = data[i];
        countingSort(a, n);
        insertionSort(b, n);
        bool same = true;
        for (int i = 0; i < n; i++)
            if (a[i].id != b[i].id || a[i].marks != b[i].marks) same = false;

        cout << fixed << setprecision(4) << setw(10) << n << setw(22) << tCount
             << setw(22) << tIns << setw(14) << (same && isSorted(a, n) ? "PASS" : "FAIL")
             << "\n";
        delete[] data; delete[] a; delete[] b;
    }
}

// ----------------------------------------------------------------------------
int main() {
    srand(2025);

    // ---------------- Main test: 24 records, negative marks, duplicates -----
    Student students[] = {
        {1001,  75}, {1002, -20}, {1003, 130}, {1004,  75}, {1005,  42},
        {1006, -50}, {1007,  75}, {1008, 150}, {1009,   0}, {1010,  98},
        {1011, -20}, {1012,  75}, {1013,  63}, {1014, 110}, {1015,  -5},
        {1016,  75}, {1017,  42}, {1018,  88}, {1019,   0}, {1020, 120},
        {1021, -35}, {1022,  55}, {1023, 130}, {1024,  17}
    };
    int n = sizeof(students) / sizeof(students[0]);
    Student original[24];
    for (int i = 0; i < n; i++) original[i] = students[i];

    cout << "=============== TASK 1: STABLE COUNTING SORT ===============\n";
    cout << "\nINPUT RECORDS (n = " << n << "):\n";
    printStudents(students, n);

    cout << "\nCOUNTING SORT STEPS:\n";
    countingSort(students, n, true);

    cout << "\nSORTED OUTPUT (ascending marks):\n";
    printStudents(students, n);
    cout << "\nSorted check: " << (isSorted(students, n) ? "PASS" : "FAIL") << "\n";

    // ---------------- Stability test ----------------------------------------
    cout << "\n--------------------- STABILITY TEST ---------------------\n";
    cout << "Students with marks = 75, in INPUT order : ";
    for (int i = 0; i < n; i++)
        if (original[i].marks == 75) cout << original[i].id << " ";
    cout << "\nStudents with marks = 75, in OUTPUT order: ";
    for (int i = 0; i < n; i++)
        if (students[i].marks == 75) cout << students[i].id << " ";
    cout << "\nStability check (all duplicate marks): "
         << (checkStability(original, students, n) ? "PASS" : "FAIL") << "\n";

    // ---------------- Edge cases --------------------------------------------
    cout << "\n------------------------ EDGE CASES -----------------------\n";

    runEdgeCase("Empty array", nullptr, 0);

    Student one[] = {{1, 33}};
    runEdgeCase("Single element", one, 1);

    Student same[10];
    for (int i = 0; i < 10; i++) same[i] = {i + 1, 40};
    runEdgeCase("All elements equal", same, 10);

    Student big[] = {{1, 1000000}, {2, -1000000}, {3, 0}, {4, 500000}, {5, -999999},
                     {6, 7}, {7, -7}, {8, 1000000}, {9, -1000000}, {10, 123456}};
    runEdgeCase("Very large range (-1,000,000 .. 1,000,000)", big, 10);

    // ---------------- Benchmark ---------------------------------------------
    benchmark();

    cout << "\nDone.\n";
    return 0;
}
