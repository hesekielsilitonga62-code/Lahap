#pragma once

#include <utility>
#include <vector>

namespace ds {

// Quick sort (in-place, not stable). `less(a, b)` returns true when `a`
// must come before `b`. Uses median-of-three pivot selection and recurses on
// the smaller partition so the recursion depth stays O(log n).
template <typename T, typename Less>
int quickSortPartition(std::vector<T>& a, int lo, int hi, Less& less)
{
    const int mid = lo + (hi - lo) / 2;
    if (less(a[mid], a[lo])) std::swap(a[mid], a[lo]);
    if (less(a[hi], a[lo])) std::swap(a[hi], a[lo]);
    if (less(a[mid], a[hi])) std::swap(a[mid], a[hi]);
    // a[hi] now holds the median of the three samples: use it as the pivot.
    const T pivot = a[hi];

    int store = lo;
    for (int i = lo; i < hi; ++i) {
        if (less(a[i], pivot)) std::swap(a[i], a[store++]);
    }
    std::swap(a[store], a[hi]);
    return store;
}

template <typename T, typename Less>
void quickSort(std::vector<T>& a, int lo, int hi, Less& less)
{
    while (lo < hi) {
        const int p = quickSortPartition(a, lo, hi, less);
        if (p - lo < hi - p) {
            quickSort(a, lo, p - 1, less);
            lo = p + 1;
        } else {
            quickSort(a, p + 1, hi, less);
            hi = p - 1;
        }
    }
}

template <typename T, typename Less>
void quickSort(std::vector<T>& a, Less less)
{
    if (a.size() > 1) quickSort(a, 0, static_cast<int>(a.size()) - 1, less);
}

} // namespace ds
