#include <cstddef>
#include <initializer_list>
#include <vector>
#include <algorithm>
#include <stdexcept>

template <typename Key, typename T>
class flat_map {
  public:
    using key_type = Key;
    using mapped_type = T;
    using value_type = std::pair<key_type, mapped_type>;
    using iterator_value_type = std::pair<const key_type, mapped_type>;
    using const_iterator_value_type = std::pair<const key_type, const mapped_type>;
    using size_type = size_t;

    // фанфакт, я почитал исходники std::flat_map, там местный итератор это пара итераторов векторов, а значит оно видимо не очень то и устойчиво к изменениям
    // я так поизучал вопрос, стабильные итераторы писать очень больно, 
    class Iterator {
      public:
        Iterator(std::vector<key_type>::iterator key_it, std::vector<mapped_type>::iterator values_it) : key_it_(key_it), values_it_(values_it) {}
        Iterator(const Iterator& it) : key_it_(it.key_it_), values_it_(it.values_it_) {}

        Iterator& operator++() noexcept {
            ++key_it_;
            ++values_it_;
            return *this;
        }

        Iterator& operator--() noexcept {
            --key_it_;
            --values_it_;
            return *this;
        }

        Iterator operator++(int) noexcept {
            Iterator copy = *this;
            ++key_it_;
            ++values_it_;              
            return copy;
        }

        Iterator operator--(int) noexcept {
            Iterator copy = *this;
            --key_it_;
            --values_it_;
            return copy;
        }

        Iterator operator+(int x) const noexcept {
            return Iterator(key_it_ + x, values_it_ + x);
        }

        Iterator operator-(int x) const noexcept {
            return *this + (-x);
        }

        ptrdiff_t operator-(Iterator other) const noexcept {
            return key_it_ - other.key_it_;
        }

        bool operator==(Iterator other) const {
            return key_it_ == other.key_it_; // && values_it_ == other.values_it_; // поверим, что иного не бывает
        }

        bool operator!=(Iterator other) const {
            return !(*this == other);
        }

        iterator_value_type operator*() {
            return {*key_it_, *values_it_};
        }

        iterator_value_type* operator->() {
            return &**this; // че то я так и не выкупил что от меня хотят, так что пока так
        }

        const_iterator_value_type operator*() const {
            return {*key_it_, *values_it_};
        }

        const_iterator_value_type* operator->() const {
            return &**this;
        }
      private:
        std::vector<key_type>::iterator key_it_;
        std::vector<mapped_type>::iterator values_it_;
        friend class flat_map; // ну так надо
    };

    using iterator = Iterator;
    using const_iterator = const Iterator;

    iterator begin() {
        return iterator(keys_.begin(), values_.begin());
    }

    iterator end() {
        return iterator(keys_.end(), values_.end());
    }

    const_iterator begin() const {
        return const_iterator(keys_.cbegin(), values_.cbegin());
    }

    const_iterator end() const {
        return const_iterator(keys_.cend(), values_.cend());
    }

    const_iterator cbegin() const {
        return const_iterator(keys_.cbegin(), values_.cbegin());
    }

    const_iterator cend() const {
        return const_iterator(keys_.cend(), values_.cend());
    }

    flat_map() = default;
    flat_map(const flat_map& other) {
        keys_ = other.keys_;
        values_ = other.values_;
    }
    flat_map(flat_map&& other) {
        keys_ = std::move(other.keys_);
        values_ = std::move(other.values_);
        other.keys_ = {}; // ради приличия
        other.values_ = {};
    }

    template <typename ValueTypeIterator>
    flat_map(ValueTypeIterator first, ValueTypeIterator last) {
        for (auto it = first; it != last; ++it) {
            insert(*it);
        }
    }

    flat_map(std::initializer_list<value_type> lst) {
        for (auto it = lst.begin(); it != lst.end(); ++it) {
            insert(*it);
        }
    }

    flat_map& operator=(const flat_map& other) {
        keys_ = other.keys_;
        values_ = other.values_;
        return *this;
    }

    flat_map& operator=(flat_map&& other) {
        keys_ = std::move(other.keys_);
        values_ = std::move(other.values_);
        other.keys_ = {};
        other.values_ = {};
        return *this;
    }
    
    bool empty() const {
        return keys_.empty();
    }

    size_t size() const {
        return keys_.size();
    }

    const_iterator find(const Key &key) const {
        auto it = std::lower_bound(keys_.cbegin(), keys_.cend(), key);
        if (it != keys_.cend() && *it == key) return iterator(it, values_.cbegin() + (it - keys_.cbegin()));
        return cend();
    }

    iterator find(const Key& key) {        
        auto it = std::lower_bound(keys_.begin(), keys_.end(), key);
        if (it != keys_.end() && *it == key) return iterator(it, values_.begin() + (it - keys_.begin()));
        return end();
    }

    bool contains(const Key &key) const {
        auto it = std::lower_bound(keys_.begin(), keys_.end(), key);
        return it != keys_.end() && *it == key;
    }

    size_t count(const Key &key) const {
        return contains(key); // чудеса неявных кастов
    }

    const T& at(const Key &key) const {
        Iterator it = find(key);
        if (it != end()) {
            return *it.values_it_;;
        }
        throw std::out_of_range("no such key");
    }

    T& at(const Key &key) {
        Iterator it = find(key);
        if (it != end()) {
            return *it.values_it_;;
        }
        throw std::out_of_range("no such key");
    }

    T& operator[](const Key &key) {
        iterator it = find(key);
        if (it != end()) {
            return *it.values_it_;
        }
        return *(insert(value_type{key, T()}).first.values_it_);
    }

    const T& operator[](const Key &key) const {
        Iterator it = find(key);
        if (it != end()) {
            return *it.values_it_;
        }
        return *(insert(value_type{key, T()}).first.values_it_);
    }

    std::pair<iterator, bool> insert(const value_type &x) {
        if (contains(x.first)) return {end(), false};
        auto idx = std::lower_bound(keys_.begin(), keys_.end(), x.first) - keys_.begin();
        keys_.insert(keys_.begin() + idx, x.first);
        values_.insert(values_.begin() + idx, x.second);
        return {begin() + idx, true};
    }

    template <typename ValueTypeIterator>
    void insert(ValueTypeIterator first, ValueTypeIterator last) {
        for (auto it = first; it != last; ++it) {
            insert(*it);
        }
    }

    void insert(std::initializer_list<value_type> lst) {
        for (auto it = lst.begin(); it != lst.end(); ++it) {
            insert(*it);
        }
    }

    template <typename... Args>
    std::pair<iterator, bool> emplace(Args... args) {
        return insert(value_type(std::forward<value_type>(args)...));
    }

    template <typename... Args>
    std::pair<iterator, bool> try_emplace(const Key &key, Args... args) {
        if (contains(key)) return {end(), false};
        return emplace(value_type{key, args...});
    }

    template <typename... Args>
    std::pair<iterator, bool> try_emplace(Key &&key, Args... args) {
        if (contains(key)) return {end(), false};
        return emplace(value_type{std::move(key), args...});
    }

    iterator erase(iterator pos) {
        auto key_it = keys_.erase(pos.keys_it_);
        auto value_it = values_.erase(pos.values_it_);
        return iterator(key_it, value_it);
    }

    const_iterator erase(const_iterator pos) const {
        auto key_it = keys_.erase(pos.keys_it_);
        auto value_it = values_.erase(pos.values_it_);
        return iterator(key_it, value_it);
    }

    iterator erase(iterator first, iterator last) {
        for (auto it = first; it != last; it = erase(it)); // хаха смешной цикл
        return last;
    }

    size_t erase(Key key) {
        auto it = find(key);
        if (it == end()) return 0;
        erase(it);
        return 1;
    }

    void clear() {
        keys_.clear();
        values_.clear();
    }

    void swap(flat_map& other) noexcept {
        using std::swap;
        keys_.swap(other.keys_);
        values_.swap(other.values_);
    }

    const std::vector <Key> &keys() const {
        return keys_;
    }

    const std::vector <T> &values() const {
        return values_;
    }

    bool operator==(const flat_map& other) const {
        return keys_ == other.keys_ && values_ == other.values_;
    }

    bool operator!=(const flat_map &other) const {
        return !(*this == other);
    }
    
  private:
    std::vector <Key> keys_;
    std::vector <T> values_;
};
