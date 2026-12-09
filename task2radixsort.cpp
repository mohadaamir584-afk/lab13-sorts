// ============================================================================
//  CS-250: Data Structures and Algorithms
//  Lab 13 - Task 2: LSD Radix Sort with Negatives, Multiple Bases and Dates
//  Class: BSAI 2A
//
//  Part A: base-10 LSD radix sort (non-negatives, then negatives)
//  Part B: base-256 LSD radix sort (4 passes, sign-bit flip for negatives)
//  Part C: comparison with quick sort (n = 100,000)
//  Part D: multi-key LSD sort of dates (DD/MM/YYYY)
// ============================================================================
#include <iostream>
#include <iomanip>
#include <vector>
#include <climits>
#include <cstdlib>
#include <ctime>
#include <random>
using namespace std;

typedef unsigned int u32;
typedef unsigned long long u64;

// ----------------------------------------------------------------------------
// Helpers
// ----------------------------------------------------------------------------
void printArray(const int* a, int n) {
    cout << "[ ";
    for (int i = 0; i < n; i++) cout << a[i] << " ";
    cout << "]";
}

void printArrayU(const u32* a, int n) {
    cout << "[ ";
    for (int i = 0; i < n; i++) cout << a[i] << " ";
    cout << "]";
}

bool isSorted(const int* a, int n) {
    for (int i = 1; i < n; i++)
        if (a[i - 1] > a[i]) return false;
    return true;
}

void report(const char* name, bool ok) {
    cout << "  [" << (ok ? "PASS" : "FAIL") << "] " << name << "\n";
}

// ----------------------------------------------------------------------------
// Step 1: stable counting sort on ONE digit: (arr[i] / exp) % base
// (works on non-negative values; same logic as Task 1 with minVal = 0)
// ----------------------------------------------------------------------------
void countingByDigit(u32* arr, int n, u64 exp, u32 base) {
    u32* output = new u32[n];
    int* count = new int[base]();

    for (int i = 0; i < n; i++)                        // count digits
        count[(arr[i] / exp) % base]++;

    for (u32 i = 1; i < base; i++)                     // prefix sums
        count[i] += count[i - 1];

    for (int i = n - 1; i >= 0; i--) {                 // right-to-left = stable
        u32 d = (arr[i] / exp) % base;
        output[--count[d]] = arr[i];
    }

    for (int i = 0; i < n; i++) arr[i] = output[i];
    delete[] count;
    delete[] output;
}

// ----------------------------------------------------------------------------
// Step 2: base-10 radix sort for non-negative values.
// Returns the number of passes performed.
// ----------------------------------------------------------------------------
int radixSortNonNegative(u32* arr, int n, bool verbose, const char* label) {
    if (n <= 1) return 0;
    u32 maxVal = arr[0];
    for (int i = 1; i < n; i++)
        if (arr[i] > maxVal) maxVal = arr[i];

    int passes = 0;
    for (u64 exp = 1; maxVal / exp > 0; exp *= 10) {   // exp = 1, 10, 100, ...
        countingByDigit(arr, n, exp, 10);
        passes++;
        if (verbose) {
            cout << "    " << label << " pass " << passes << " (exp = " << exp << "): ";
            printArrayU(arr, n);
            cout << "\n";
        }
    }
    return passes;
}

// ----------------------------------------------------------------------------
// Step 3: base-10 radix sort that also handles negatives.
//   1. split into negatives / non-negatives
//   2. sort absolute values of the negatives, REVERSE them, restore the sign,
//      and place them before the non-negatives
// Returns the number of digit passes each element goes through (the larger of
// the two groups, since the groups are sorted independently).
// ----------------------------------------------------------------------------
int radixSortBase10(int* a, int n, bool verbose = false) {
    if (n <= 1) return 0;
    vector<u32> neg, pos;
    for (int i = 0; i < n; i++) {
        if (a[i] < 0) neg.push_back((u32)(-(long long)a[i]));   // absolute value
        else          pos.push_back((u32)a[i]);
    }

    int pNeg = 0, pPos = 0;
    if (verbose) cout << "  Non-negative part: " << pos.size() << " element(s), "
                      << "negative part (as absolute values): " << neg.size() << " element(s)\n";

    if (!neg.empty()) pNeg = radixSortNonNegative(neg.data(), (int)neg.size(), verbose, "|neg|");
    if (!pos.empty()) pPos = radixSortNonNegative(pos.data(), (int)pos.size(), verbose, "pos  ");

    int idx = 0;
    // negatives: sorted ascending by |x|, so walk BACKWARDS to get ascending x
    for (int i = (int)neg.size() - 1; i >= 0; i--)
        a[idx++] = (int)(-(long long)neg[i]);
    for (size_t i = 0; i < pos.size(); i++)
        a[idx++] = (int)pos[i];

    return pNeg > pPos ? pNeg : pPos;
}

// ----------------------------------------------------------------------------
// Step 4: base-256 radix sort. Exactly 4 passes: bytes 0..3 via shift & mask.
// Negatives are handled in one go by flipping the sign bit (x ^ 0x80000000):
// that maps INT_MIN..INT_MAX onto 0..UINT_MAX in the same order.
// ----------------------------------------------------------------------------
void countingByByte(u32* arr, int n, int shift) {
    u32* output = new u32[n];
    int count[256] = {0};

    for (int i = 0; i < n; i++)
        count[(arr[i] >> shift) & 255]++;
    for (int i = 1; i < 256; i++)
        count[i] += count[i - 1];
    for (int i = n - 1; i >= 0; i--) {
        u32 d = (arr[i] >> shift) & 255;
        output[--count[d]] = arr[i];
    }
    for (int i = 0; i < n; i++) arr[i] = output[i];
    delete[] output;
}

int radixSortBase256(int* a, int n, bool verbose = false) {
    if (n <= 1) return 0;
    u32* u = new u32[n];
    for (int i = 0; i < n; i++) u[i] = (u32)a[i] ^ 0x80000000u;   // flip sign bit

    int passes = 0;
    for (int shift = 0; shift <= 24; shift += 8) {
        countingByByte(u, n, shift);
        passes++;
        if (verbose) {
            cout << "    byte pass " << passes << " (shift = " << shift
                 << ", flipped keys): ";
            printArrayU(u, n);
            cout << "\n";
        }
    }

    for (int i = 0; i < n; i++) a[i] = (int)(u[i] ^ 0x80000000u); // flip back
    delete[] u;
    return passes;
}

// ----------------------------------------------------------------------------
// Quick sort (for the comparison in Step 5).
// NOTE: replace with your own Lab 12 quickSort if you want the table to use
// exactly your code; the call in main() is quickSort(arr, 0, n - 1).
// ----------------------------------------------------------------------------
int partitionQS(int* a, int lo, int hi) {
    int mid = lo + (hi - lo) / 2;                      // median-of-three pivot
    if (a[mid] < a[lo]) swap(a[mid], a[lo]);
    if (a[hi]  < a[lo]) swap(a[hi],  a[lo]);
    if (a[hi]  < a[mid]) swap(a[hi], a[mid]);
    swap(a[mid], a[hi]);
    int pivot = a[hi];
    int i = lo - 1;
    for (int j = lo; j < hi; j++)
        if (a[j] <= pivot) swap(a[++i], a[j]);
    swap(a[i + 1], a[hi]);
    return i + 1;
}

void quickSort(int* a, int lo, int hi) {
    if (lo < hi) {
        int p = partitionQS(a, lo, hi);
        quickSort(a, lo, p - 1);
        quickSort(a, p + 1, hi);
    }
}

// ----------------------------------------------------------------------------
// Step 6: multi-key date sorting (LSD order: day -> month -> year)
// ----------------------------------------------------------------------------
struct Date {
    int d, m, y;
};

void printDates(const Date* a, int n) {
    for (int i = 0; i < n; i++) {
        cout << "  " << right << setfill('0') << setw(2) << a[i].d << "/" << setw(2) << a[i].m
             << "/" << setw(4) << a[i].y << setfill(' ');
        if ((i + 1) % 5 == 0) cout << "\n";
    }
    if (n % 5 != 0) cout << "\n";
}

// stable counting sort of dates by one field (which: 0 = day, 1 = month, 2 = year)
int fieldOf(const Date& x, int which) {
    return which == 0 ? x.d : (which == 1 ? x.m : x.y);
}

void countingByField(Date* arr, int n, int which) {
    int minVal = fieldOf(arr[0], which), maxVal = minVal;
    for (int i = 1; i < n; i++) {
        int v = fieldOf(arr[i], which);
        if (v < minVal) minVal = v;
        if (v > maxVal) maxVal = v;
    }
    int k = maxVal - minVal + 1;
    int* count = new int[k]();
    Date* output = new Date[n];

    for (int i = 0; i < n; i++) count[fieldOf(arr[i], which) - minVal]++;
    for (int i = 1; i < k; i++) count[i] += count[i - 1];
    for (int i = n - 1; i >= 0; i--)                   // right-to-left = stable
        output[--count[fieldOf(arr[i], which) - minVal]] = arr[i];

    for (int i = 0; i < n; i++) arr[i] = output[i];
    delete[] count;
    delete[] output;
}

void sortDates(Date* arr, int n, bool verbose) {
    if (n <= 1) return;
    const char* names[3] = {"day", "month", "year"};
    for (int which = 0; which < 3; which++) {          // least significant key first
        countingByField(arr, n, which);
        if (verbose) {
            cout << "\n  After sorting by " << names[which] << ":\n";
            printDates(arr, n);
        }
    }
}

bool isSortedDates(const Date* a, int n) {
    for (int i = 1; i < n; i++) {
        const Date &p = a[i - 1], &q = a[i];
        if (p.y > q.y) return false;
        if (p.y == q.y && p.m > q.m) return false;
        if (p.y == q.y && p.m == q.m && p.d > q.d) return false;
    }
    return true;
}

// ----------------------------------------------------------------------------
// Timing helper: average ms per run over 'reps' runs (copy included for all)
// ----------------------------------------------------------------------------
template <typename F>
double timeIt(const vector<int>& original, int reps, F sorter) {
    vector<int> work(original.size());
    clock_t start = clock();
    for (int r = 0; r < reps; r++) {
        for (size_t i = 0; i < original.size(); i++) work[i] = original[i];
        sorter(work.data(), (int)work.size());
    }
    clock_t end = clock();
    return 1000.0 * (end - start) / CLOCKS_PER_SEC / reps;
}

// ----------------------------------------------------------------------------
int main() {
    cout << "============ TASK 2: LSD RADIX SORT ============\n";

    // ---------------- Test 1: base-10, non-negative, pass by pass -----------
    cout << "\n--- Test 1: base-10 radix sort, non-negative values ---\n";
    u32 t1[] = {170, 45, 75, 90, 802, 24, 2, 66};
    int n1 = sizeof(t1) / sizeof(t1[0]);
    cout << "  Input: "; printArrayU(t1, n1); cout << "\n";
    int p1 = radixSortNonNegative(t1, n1, true, "base-10");
    cout << "  Passes: " << p1 << "\n";
    bool ok1 = true;
    for (int i = 1; i < n1; i++) if (t1[i - 1] > t1[i]) ok1 = false;
    report("Test 1 sorted", ok1);

    // ---------------- Test 2: negatives, base 10 ----------------------------
    cout << "\n--- Test 2: base-10 radix sort with negative numbers ---\n";
    int t2[] = {170, -45, 75, -90, 802, 24, -2, 66, 0};
    int n2 = sizeof(t2) / sizeof(t2[0]);
    cout << "  Input: "; printArray(t2, n2); cout << "\n";
    int p2 = radixSortBase10(t2, n2, true);
    cout << "  Result: "; printArray(t2, n2); cout << "\n";
    cout << "  Passes per element: " << p2 << "\n";
    report("Test 2 sorted (negatives)", isSorted(t2, n2));

    // ---------------- Test 3: base 256 -------------------------------------
    cout << "\n--- Test 3: base-256 radix sort (same input as Test 2) ---\n";
    int t3[] = {170, -45, 75, -90, 802, 24, -2, 66, 0};
    cout << "  Input: "; printArray(t3, n2); cout << "\n";
    int p3 = radixSortBase256(t3, n2, true);
    cout << "  Result: "; printArray(t3, n2); cout << "\n";
    cout << "  Passes: " << p3 << " (always 4 for 32-bit integers)\n";
    report("Test 3 sorted (base 256)", isSorted(t3, n2));
    bool same = true;
    for (int i = 0; i < n2; i++) if (t2[i] != t3[i]) same = false;
    report("Base 10 and base 256 give identical output", same);

    // ---------------- Test 4: edge cases ------------------------------------
    cout << "\n--- Test 4: edge cases (both radix versions) ---\n";
    {
        int e0[1] = {0};
        radixSortBase10(e0, 0);  radixSortBase256(e0, 0);
        report("Empty array (n = 0), no crash", true);

        int e1a[] = {-7}, e1b[] = {-7};
        radixSortBase10(e1a, 1); radixSortBase256(e1b, 1);
        report("Single element", e1a[0] == -7 && e1b[0] == -7);

        int e2a[] = {5, 5, 5, 5, 5, 5}, e2b[] = {5, 5, 5, 5, 5, 5};
        radixSortBase10(e2a, 6); radixSortBase256(e2b, 6);
        report("All elements equal", isSorted(e2a, 6) && isSorted(e2b, 6));

        int e3a[] = {9, 8, 7, 6, 5, 4, 3, 2, 1, 0, -1, -2};
        int e3b[] = {9, 8, 7, 6, 5, 4, 3, 2, 1, 0, -1, -2};
        radixSortBase10(e3a, 12); radixSortBase256(e3b, 12);
        report("Reverse-sorted input", isSorted(e3a, 12) && isSorted(e3b, 12));

        int e4a[] = {INT_MAX, INT_MIN, 0, -1, 1, INT_MIN, INT_MAX, 123456789, -123456789};
        int e4b[] = {INT_MAX, INT_MIN, 0, -1, 1, INT_MIN, INT_MAX, 123456789, -123456789};
        radixSortBase10(e4a, 9); radixSortBase256(e4b, 9);
        report("Extreme values (INT_MIN / INT_MAX)", isSorted(e4a, 9) && isSorted(e4b, 9));
    }

    // ---------------- Test 5: comparison, n = 100,000 -----------------------
    cout << "\n--- Test 5: base 10 vs base 256 vs quick sort (n = 100,000) ---\n";
    const int N = 100000;
    mt19937 rng(2025);
    uniform_int_distribution<int> dist(INT_MIN, INT_MAX);
    vector<int> data(N);
    for (int i = 0; i < N; i++) data[i] = dist(rng);

    int passes10 = 0, passes256 = 0;
    {
        vector<int> tmp = data;
        passes10 = radixSortBase10(tmp.data(), N);
        report("Base 10 result sorted", isSorted(tmp.data(), N));
        tmp = data;
        passes256 = radixSortBase256(tmp.data(), N);
        report("Base 256 result sorted", isSorted(tmp.data(), N));
        tmp = data;
        quickSort(tmp.data(), 0, N - 1);
        report("Quick sort result sorted", isSorted(tmp.data(), N));
    }

    int reps = 20;
    double t10  = timeIt(data, reps, [](int* a, int n) { radixSortBase10(a, n); });
    double t256 = timeIt(data, reps, [](int* a, int n) { radixSortBase256(a, n); });
    double tqs  = timeIt(data, reps, [](int* a, int n) { quickSort(a, 0, n - 1); });

    cout << "\n  " << left << setw(22) << "Algorithm" << setw(10) << "Passes"
         << "Time (ms, avg of " << reps << ")\n";
    cout << "  " << string(52, '-') << "\n";
    cout << fixed << setprecision(3);
    cout << "  " << left << setw(22) << "Radix sort (base 10)"  << setw(10) << passes10 << t10  << "\n";
    cout << "  " << left << setw(22) << "Radix sort (base 256)" << setw(10) << passes256 << t256 << "\n";
    cout << "  " << left << setw(22) << "Quick sort"            << setw(10) << "n/a" << tqs  << "\n";

    // ---------------- Test 6: dates -----------------------------------------
    cout << "\n--- Test 6: multi-key LSD sort of dates (DD/MM/YYYY) ---\n";
    Date dates[] = {
        {15, 8, 2023}, {3, 1, 2021}, {25, 12, 2022}, {3, 1, 2021}, {9, 6, 2024},
        {31, 3, 2020}, {14, 2, 2023}, {1, 1, 2025},  {15, 8, 2022}, {28, 2, 2024},
        {7, 11, 2021}, {19, 5, 2020}, {15, 8, 2023}, {30, 9, 2025}, {12, 12, 2019},
        {4, 7, 2022}
    };
    int nd = sizeof(dates) / sizeof(dates[0]);
    cout << "  Input dates (" << nd << "):\n";
    printDates(dates, nd);
    sortDates(dates, nd, true);
    cout << "\n  Final sorted dates:\n";
    printDates(dates, nd);
    report("Dates sorted (year, then month, then day)", isSortedDates(dates, nd));

    // ---------------- Summary ------------------------------------------------
    cout << "\nAll tests finished.\n";
    return 0;
}