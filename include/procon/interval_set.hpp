#ifndef PROCON_INTERVAL_SET_HPP
#define PROCON_INTERVAL_SET_HPP

#include <cassert>
#include <cstddef>
#include <iterator>
#include <ostream>
#include <set>
#include <vector>

// Stores disjoint half-open intervals [l, r), merging adjacent equal values.
template <class T, class VAL = long long>
struct IntervalSet {
    struct Node {
        T l, r;
        VAL val;

        Node(const T& left, const T& right, const VAL& value)
            : l(left), r(right), val(value) {}

        bool operator<(const Node& rhs) const {
            if (l != rhs.l) return l < rhs.l;
            return r < rhs.r;
        }

        friend std::ostream& operator<<(std::ostream& out, const Node& node) {
            return out << "([" << node.l << ", " << node.r << "): " << node.val
                       << ")";
        }
    };

   private:
    struct Compare {
        using is_transparent = void;

        bool operator()(const Node& lhs, const Node& rhs) const {
            return lhs < rhs;
        }
        bool operator()(const Node& node, const T& point) const {
            return node.l < point;
        }
        bool operator()(const T& point, const Node& node) const {
            return point < node.l;
        }
    };

    using Set = std::set<Node, Compare>;

   public:
    using const_iterator = typename Set::const_iterator;

    const VAL identity;
    Set S;

    IntervalSet(const VAL& default_value = VAL()) : identity(default_value) {}

    IntervalSet(const std::vector<VAL>& v, const VAL& default_value = VAL())
        : identity(default_value) {
        for (std::size_t l = 0; l < v.size();) {
            std::size_t r = l + 1;
            while (r < v.size() && v[r] == v[l]) ++r;
            S.emplace_hint(S.end(), l, r, v[l]);
            l = r;
        }
    }

    const_iterator begin() const { return S.begin(); }
    const_iterator end() const { return S.end(); }

    // Returns the interval containing p, or end().
    const_iterator get(const T& p) const {
        auto it = lower_bound(p);
        return it != end() && !(p < it->l) ? it : end();
    }

    // Returns the interval containing p or the first interval to its right.
    const_iterator lower_bound(const T& p) const {
        auto it = S.upper_bound(p);
        if (it != begin()) {
            auto previous = std::prev(it);
            if (p < previous->r) return previous;
        }
        return it;
    }

    bool covered(const T& p) const { return get(p) != end(); }

    // Checks whether a single stored interval contains [l, r).
    bool covered(const T& l, const T& r) const {
        assert(l <= r);
        if (l == r) return true;
        auto it = get(l);
        return it != end() && r <= it->r;
    }

    bool same(const T& p, const T& q) const {
        auto it = get(p);
        return it != end() && it->l <= q && q < it->r;
    }

    VAL get_val(const T& p) const {
        auto it = get(p);
        return it == end() ? identity : it->val;
    }

    VAL operator[](const T& p) const { return get_val(p); }

    // Returns the first uncovered point at or after p.
    T get_mex(const T& p = 0) const {
        auto it = get(p);
        if (it == end()) return p;
        T mex = it->r;
        for (++it; it != end() && it->l == mex; ++it) {
            mex = it->r;
        }
        return mex;
    }

    // Assigns val to [l, r). Callbacks receive whole intervals as (l, r, val).
    // Calls del on an old interval before calling add on any replacement.
    template <class ADDFUNC, class DELFUNC>
    void update(T l, T r, VAL val, const ADDFUNC& add, const DELFUNC& del) {
        assert(l <= r);
        if (l == r) return;

        auto first = S.lower_bound(l);
        if (first != begin()) {
            auto previous = std::prev(first);
            if (l <= previous->r && previous->val == val) {
                l = previous->l;
                first = previous;
            } else if (l < previous->r) {
                first = previous;
            }
        }
        auto right = get(r);
        if (right != end() && right->val == val) r = right->r;

        auto hint = remove_range(first, l, r, add, del);
        add_interval(hint, l, r, val, add);
    }

    void update(const T& l, const T& r, const VAL& val) {
        update(l, r, val, ignore_interval, ignore_interval);
    }

    template <class ADDFUNC, class DELFUNC>
    void insert(T l, T r, const ADDFUNC& add, const DELFUNC& del) {
        update(l, r, VAL(), add, del);
    }

    void insert(const T& l, const T& r) { update(l, r, VAL()); }

    // Removes [l, r). Callbacks use the same convention as update.
    template <class ADDFUNC, class DELFUNC>
    void erase(T l, T r, const ADDFUNC& add, const DELFUNC& del) {
        assert(l <= r);
        if (l == r) return;

        remove_range(lower_bound(l), l, r, add, del);
    }

    void erase(const T& l, const T& r) {
        erase(l, r, ignore_interval, ignore_interval);
    }

    friend std::ostream& operator<<(std::ostream& out,
                                    const IntervalSet& intervals) {
        for (const auto& node : intervals) out << node << ' ';
        return out;
    }

   private:
    static void ignore_interval(const T&, const T&, const VAL&) {}

    template <class ADDFUNC>
    const_iterator add_interval(const_iterator hint, const T& l, const T& r,
                                const VAL& val, const ADDFUNC& add) {
        auto it = S.emplace_hint(hint, l, r, val);
        add(it->l, it->r, it->val);
        return it;
    }

    template <class ADDFUNC, class DELFUNC>
    const_iterator remove_range(const_iterator it, const T& l, const T& r,
                                const ADDFUNC& add, const DELFUNC& del) {
        while (it != end() && it->l < r) {
            del(it->l, it->r, it->val);
            auto next = std::next(it);
            auto removed = S.extract(it);
            const auto& node = removed.value();
            if (node.l < l) add_interval(next, node.l, l, node.val, add);
            if (r < node.r) return add_interval(next, r, node.r, node.val, add);
            it = next;
        }
        return it;
    }
};

#endif
