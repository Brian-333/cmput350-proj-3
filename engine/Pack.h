#ifndef PACK_H
#define PACK_H

#include <type_traits>

namespace pack_detail {

// (a) packSize

// base case, empty list
template <typename... Args>
constexpr int packSize = 0;

// recursion step, non-empty list
template <typename Arg, typename... Args>
constexpr int packSize<Arg, Args...> = 1 + packSize<Args...>;

// Always false, but dependent on QueryIndex so the static_assert below only fires on instantiation
template <int QueryIndex>
constexpr bool _indexOutOfRange = false;

// (b) packTypeToIndex
template <int QueryIndex, typename... Args>
struct _packIndexToType {
    // empty args and any index -- base case, type does not exist in pack
    static_assert(_indexOutOfRange<QueryIndex>, "QueryIndex is out of range for this pack");
};

template <typename Arg, typename... Args>
struct _packIndexToType<0, Arg, Args...> {
    // non-empty args and zero index -- base case, just return Arg
    using type = Arg;
};

template <int QueryIndex, typename Arg, typename... Args>
    requires(QueryIndex >= 0)
struct _packIndexToType<QueryIndex, Arg, Args...> {
    // non-empty args and non-zero index -- iterate over on list, decrementing index.
    using type = typename _packIndexToType<QueryIndex - 1, Args...>::type;
};

// copied over alias
template <int QueryIndex, typename... Args>
using packIndexToType = typename _packIndexToType<QueryIndex, Args...>::type;

// (c) packTypeToIndex

// helper:
// If no types left in list and we are still searching, it doesn't exist -- return -1
template <int Accumulated, typename QueryType, typename... Args>
constexpr int _packTypeToIndex = -1;

// Recursion case: check equality. If equal, return Accumulated, else recurse.
template <int Accumulated, typename QueryType, typename Arg, typename... Args>
constexpr int _packTypeToIndex<Accumulated, QueryType, Arg, Args...> =
    std::is_same_v<QueryType, Arg> ? Accumulated
                                   : _packTypeToIndex<Accumulated + 1, QueryType, Args...>;

template <typename QueryType, typename... Args>
constexpr int packTypeToIndex = _packTypeToIndex<0, QueryType, Args...>;

}  // namespace pack_detail

/**
 * Compile-time queries on a list of types, used to map component types to storage indices.
 */
template <typename... Args>
struct Pack {
    // (d)
    /**
     * The number of types in the pack.
     */
    static constexpr int size = pack_detail::packSize<Args...>;

    // (e)
    /**
     * The index of QueryType in the pack, or -1 if it is not in the pack.
     */
    template <typename QueryType>
    static constexpr int index = pack_detail::packTypeToIndex<QueryType, Args...>;

    // (f)
    /**
     * The type at QueryIndex in the pack.
     */
    template <int QueryIndex>
        requires((QueryIndex >= 0) && (QueryIndex < size))
    using type = pack_detail::packIndexToType<QueryIndex, Args...>;

    // Trivial addition:
    /**
     * Whether QueryType is in the pack.
     */
    template <typename QueryType>
    static constexpr bool contains = (index<QueryType> != -1);
};

#endif  // PACK_H
