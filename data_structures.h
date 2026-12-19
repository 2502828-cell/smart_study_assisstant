#pragma once
#include <string>
using namespace std;
template <class A, class B>
struct pair_of {
    A first;
    B second;
    bool operator<(const pair_of& o) const {
        if (first < o.first) return true;
        if (o.first < first) return false;
        return second < o.second;
    }
};
template <class A, class B>
pair_of<A, B> make_pair_of(const A& a, const B& b) { pair_of<A, B> p; p.first = a; p.second = b; return p; }

template <class T>
void swap_values(T& x, T& y) { T temp = x; x = y; y = temp; }
template <class T>
class dynamic_array {
    T* data;
    size_t count;
    size_t capacity;

    void grow() {
        size_t new_capacity = capacity ? capacity * 2 : 4;
        T* larger_block = new T[new_capacity];
        for (size_t i = 0; i < count; i++) larger_block[i] = data[i];
        delete[] data;
        data = larger_block;
        capacity = new_capacity;
    }
    void copy_from(const dynamic_array& other) { for (size_t i = 0; i < other.count; i++) push_back(other.data[i]); }

public:
    dynamic_array() : data(nullptr), count(0), capacity(0) {}
    dynamic_array(const dynamic_array& other) : data(nullptr), count(0), capacity(0) { copy_from(other); }
    dynamic_array& operator=(const dynamic_array& other) {
        if (this != &other) { delete[] data; data = nullptr; count = capacity = 0; copy_from(other); }
        return *this;
    }
    ~dynamic_array() { delete[] data; }

    void push_back(const T& item) { if (count == capacity) grow(); data[count++] = item; }
    void pop_back() { if (count > 0) count--; }
    void erase(size_t index) {
        for (size_t i = index; i + 1 < count; i++) data[i] = data[i + 1];
        if (count > 0) count--;
    }
    void clear() { count = 0; }
    size_t size() const { return count; }
    bool empty() const { return count == 0; }
    T& operator[](size_t i) { return data[i]; }
    const T& operator[](size_t i) const { return data[i]; }
    T& back() { return data[count - 1]; }
    T* begin() { return data; }
    T* end() { return data + count; }
    const T* begin() const { return data; }
    const T* end() const { return data + count; }
};
template <class T>
class linked_stack {
    struct node { T value; node* next; };
    node* top_node;
public:
    linked_stack() : top_node(nullptr) {}
    linked_stack(const linked_stack&) = delete;
    linked_stack& operator=(const linked_stack&) = delete;
    ~linked_stack() { while (!empty()) pop(); }

    void push(const T& value) { top_node = new node{value, top_node}; }
    void pop() { if (top_node) { node* old = top_node; top_node = top_node->next; delete old; } }
    T& top() { return top_node->value; }
    bool empty() const { return top_node == nullptr; }
};
template <class T>
class linked_queue {
    struct node { T value; node* next; };
    node* head;
    node* tail;
public:
    linked_queue() : head(nullptr), tail(nullptr) {}
    linked_queue(const linked_queue&) = delete;
    linked_queue& operator=(const linked_queue&) = delete;
    ~linked_queue() { while (!empty()) dequeue(); }

    void enqueue(const T& value) {
        node* added = new node{value, nullptr};
        if (tail) tail->next = added; else head = added;
        tail = added;
    }
    T dequeue() {
        node* old = head;
        T value = old->value;
        head = head->next;
        if (!head) tail = nullptr;
        delete old;
        return value;
    }
    bool empty() const { return head == nullptr; }
};
inline unsigned long hash_key(const string& s) {
    unsigned long h = 5381;
    for (size_t i = 0; i < s.size(); i++) h = h * 33 + (unsigned char)s[i];
    return h;
}
inline unsigned long hash_key(int k) { return (unsigned long)k * 2654435761UL; }

template <class K, class V>
class hash_map {
    struct node { K key; V value; node* next; };
    node** buckets;
    size_t bucket_count;
    size_t item_count;

    void rehash() {
        size_t new_count = bucket_count * 2;
        node** fresh = new node*[new_count];
        for (size_t i = 0; i < new_count; i++) fresh[i] = nullptr;
        for (size_t i = 0; i < bucket_count; i++) {
            node* current = buckets[i];
            while (current) {
                node* next = current->next;
                size_t b = hash_key(current->key) % new_count;
                current->next = fresh[b];
                fresh[b] = current;
                current = next;
            }
        }
        delete[] buckets;
        buckets = fresh;
        bucket_count = new_count;
    }
    void init() {
        bucket_count = 16;
        item_count = 0;
        buckets = new node*[bucket_count];
        for (size_t i = 0; i < bucket_count; i++) buckets[i] = nullptr;
    }
    void free_all() {
        clear();
        delete[] buckets;
    }

public:
    hash_map() { init(); }
    hash_map(const hash_map& other) {
        init();
        for (size_t i = 0; i < other.bucket_count; i++)
            for (node* n = other.buckets[i]; n; n = n->next) (*this)[n->key] = n->value;
    }
    hash_map& operator=(const hash_map& other) {
        if (this != &other) {
            clear();
            for (size_t i = 0; i < other.bucket_count; i++)
                for (node* n = other.buckets[i]; n; n = n->next) (*this)[n->key] = n->value;
        }
        return *this;
    }
    ~hash_map() { free_all(); }

    V* find(const K& key) {
        for (node* n = buckets[hash_key(key) % bucket_count]; n; n = n->next)
            if (n->key == key) return &n->value;
        return nullptr;
    }
    bool has(const K& key) { return find(key) != nullptr; }

    V& operator[](const K& key) {
        V* found = find(key);
        if (found) return *found;
        if (item_count > bucket_count * 2) rehash();
        size_t b = hash_key(key) % bucket_count;
        buckets[b] = new node{key, V(), buckets[b]};
        item_count++;
        return buckets[b]->value;
    }

    size_t size() const { return item_count; }

    dynamic_array<K> keys() const {
        dynamic_array<K> list;
        for (size_t i = 0; i < bucket_count; i++)
            for (node* n = buckets[i]; n; n = n->next) list.push_back(n->key);
        return list;
    }

    void clear() {
        for (size_t i = 0; i < bucket_count; i++) {
            node* n = buckets[i];
            while (n) { node* next = n->next; delete n; n = next; }
            buckets[i] = nullptr;
        }
        item_count = 0;
    }
};
template <class K>
class hash_set {
    hash_map<K, bool> map;
public:
    bool insert(const K& key) {
        if (map.has(key)) return false;
        map[key] = true;
        return true;
    }
    bool has(const K& key) { return map.has(key); }
    size_t size() const { return map.size(); }
    dynamic_array<K> items() const { return map.keys(); }
};
template <class T>
class priority_heap {
    dynamic_array<T> a;
    bool min_mode;
    bool is_lower(const T& x, const T& y) const { return min_mode ? (y < x) : (x < y); }

    void bubble_up(size_t i) {
        while (i > 0) {
            size_t parent = (i - 1) / 2;
            if (!is_lower(a[parent], a[i])) break;
            swap_values(a[parent], a[i]);
            i = parent;
        }
    }
    void sink_down(size_t i) {
        while (true) {
            size_t left = 2 * i + 1, right = left + 1, best = i;
            if (left < a.size() && is_lower(a[best], a[left])) best = left;
            if (right < a.size() && is_lower(a[best], a[right])) best = right;
            if (best == i) break;
            swap_values(a[i], a[best]);
            i = best;
        }
    }
public:
    priority_heap(bool use_min = false) : min_mode(use_min) {}
    void push(const T& item) { a.push_back(item); bubble_up(a.size() - 1); }
    T& top() { return a[0]; }
    void pop() {
        a[0] = a[a.size() - 1];
        a.pop_back();
        if (!a.empty()) sink_down(0);
    }
    bool empty() const { return a.empty(); }
    size_t size() const { return a.size(); }
    void clear() { a.clear(); }
};
