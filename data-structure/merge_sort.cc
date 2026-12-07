
// Sorts `nums` in-place according to `comp` and returns the number of
// inversions: pairs (i, j) with i < j and comp(nums[j], nums[i]).
template <typename RandomIt, typename BufferIt, typename Comp>
int64_t merge_sort(RandomIt arr, BufferIt buf,
                   std::ptrdiff_t left, std::ptrdiff_t right,
                   Comp comp) {
    if (right - left <= 1) {
        return 0;
    }
    std::ptrdiff_t mid = left + (right - left) / 2;
    int64_t cnt = merge_sort(arr, buf, left, mid, comp) +
                  merge_sort(arr, buf, mid, right, comp);

    std::ptrdiff_t i = left, j = mid, k = left;
    while (i < mid && j < right) {
        if (!comp(arr[j], arr[i])) {
            cnt += static_cast<int64_t>(j - mid);
            buf[k++] = std::move(arr[i++]);
        } else {
            buf[k++] = std::move(arr[j++]);
        }
    }
    while (i < mid) {
        cnt += static_cast<int64_t>(j - mid);
        buf[k++] = std::move(arr[i++]);
    }
    while (j < right) {
        buf[k++] = std::move(arr[j++]);
    }
    std::move(buf + left, buf + right, arr + left);
    return cnt;
}

template <typename Range, typename Comp>
int64_t count_inversions(Range&& nums, Comp comp) {
    using Iter = decltype(std::begin(nums));
    using Value = typename std::iterator_traits<Iter>::value_type;
    std::ptrdiff_t n = static_cast<std::ptrdiff_t>(
        std::distance(std::begin(nums), std::end(nums)));
    if (n <= 1) {
        return 0;
    }
    std::vector<Value> buffer(static_cast<std::size_t>(n));
    return merge_sort(std::begin(nums), buffer.begin(), 0, n, comp);
}

template <typename Range>
int64_t count_inversions(Range&& nums) {
    using Iter = decltype(std::begin(nums));
    using Value = typename std::iterator_traits<Iter>::value_type;
    return count_inversions(nums, std::less<Value>());
}