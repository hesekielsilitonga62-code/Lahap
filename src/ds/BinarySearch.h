#pragma once

#include <vector>

namespace ds {

// Binary search for the first position whose element is NOT less than `key`
// (classic lower bound). The vector must be sorted consistently with
// `lessThanKey(element, key)`. `steps` (optional) receives the number of
// halving iterations performed, which the UI shows to the user.
template <typename T, typename Key, typename LessThanKey>
int lowerBound(const std::vector<T>& a, const Key& key, LessThanKey lessThanKey, int* steps = nullptr)
{
    int lo = 0;
    int hi = static_cast<int>(a.size());
    int n = 0;
    while (lo < hi) {
        ++n;
        const int mid = lo + (hi - lo) / 2;
        if (lessThanKey(a[mid], key))
            lo = mid + 1;
        else
            hi = mid;
    }
    if (steps) *steps = n;
    return lo;
}

// Exact-match binary search. Returns the index of `key`, or -1 if absent.
template <typename T, typename Key, typename LessThanKey, typename KeyLessThan>
int binarySearch(const std::vector<T>& a, const Key& key, LessThanKey lessThanKey, KeyLessThan keyLessThan)
{
    const int i = lowerBound(a, key, lessThanKey);
    if (i < static_cast<int>(a.size()) && !keyLessThan(key, a[i])) return i;
    return -1;
}

} // namespace ds
