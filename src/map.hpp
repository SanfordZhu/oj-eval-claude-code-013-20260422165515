/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<class Key, class T, class Compare = std::less<Key>>
class map {
 public:
  typedef pair<const Key, T> value_type;

 private:
  struct Node {
    value_type val;
    Node *left, *right, *parent;
    int height;
    Node(const value_type &v, Node *p) : val(v), left(nullptr), right(nullptr), parent(p), height(1) {}
  };

  Node *root = nullptr;
  size_t sz = 0;
  Compare comp = Compare();

  static int h(Node *x) { return x ? x->height : 0; }
  static int bf(Node *x) { return x ? h(x->left) - h(x->right) : 0; }
  static void upd(Node *x) { if (x) x->height = 1 + (h(x->left) > h(x->right) ? h(x->left) : h(x->right)); }

  void rotateLeft(Node *x) {
    Node *y = x->right;
    x->right = y->left;
    if (y->left) y->left->parent = x;
    y->parent = x->parent;
    if (!x->parent) root = y;
    else if (x == x->parent->left) x->parent->left = y; else x->parent->right = y;
    y->left = x; x->parent = y;
    upd(x); upd(y);
  }
  void rotateRight(Node *x) {
    Node *y = x->left;
    x->left = y->right;
    if (y->right) y->right->parent = x;
    y->parent = x->parent;
    if (!x->parent) root = y;
    else if (x == x->parent->left) x->parent->left = y; else x->parent->right = y;
    y->right = x; x->parent = y;
    upd(x); upd(y);
  }
  void rebalance(Node *x) {
    while (x) {
      upd(x);
      int b = bf(x);
      if (b > 1) {
        if (bf(x->left) < 0) rotateLeft(x->left);
        rotateRight(x);
      } else if (b < -1) {
        if (bf(x->right) > 0) rotateRight(x->right);
        rotateLeft(x);
      }
      x = x->parent;
    }
  }

  Node *minNode(Node *x) const { while (x && x->left) x = x->left; return x; }
  Node *maxNode(Node *x) const { while (x && x->right) x = x->right; return x; }
  Node *succ(Node *x) const {
    if (!x) return nullptr;
    if (x->right) return minNode(x->right);
    Node *p = x->parent; Node *cur = x;
    while (p && cur == p->right) { cur = p; p = p->parent; }
    return p;
  }
  Node *pred(Node *x) const {
    if (!x) return nullptr;
    if (x->left) return maxNode(x->left);
    Node *p = x->parent; Node *cur = x;
    while (p && cur == p->left) { cur = p; p = p->parent; }
    return p;
  }

  void destroy(Node *x) {
    if (!x) return;
    destroy(x->left); destroy(x->right);
    delete x;
  }

  Node *findNode(const Key &key) const {
    Node *cur = root;
    while (cur) {
      if (comp(key, cur->val.first)) cur = cur->left;
      else if (comp(cur->val.first, key)) cur = cur->right;
      else return cur;
    }
    return nullptr;
  }

  void transplant(Node *u, Node *v) {
    if (!u->parent) root = v;
    else if (u == u->parent->left) u->parent->left = v; else u->parent->right = v;
    if (v) v->parent = u->parent;
  }

  void eraseNode(Node *z) {
    Node *rebStart = nullptr;
    if (!z->left) {
      rebStart = z->parent;
      transplant(z, z->right);
    } else if (!z->right) {
      rebStart = z->parent;
      transplant(z, z->left);
    } else {
      Node *y = minNode(z->right);
      if (y->parent != z) {
        rebStart = y->parent;
        transplant(y, y->right);
        y->right = z->right; if (y->right) y->right->parent = y;
      } else {
        rebStart = y;
      }
      transplant(z, y);
      y->left = z->left; if (y->left) y->left->parent = y;
      upd(y);
    }
    delete z;
    if (rebStart) rebalance(rebStart);
    if (root) rebalance(root);
  }

 public:
  class const_iterator;
  class iterator {
   private:
    Node *node;
    const map *owner;
   public:
    iterator() : node(nullptr), owner(nullptr) {}
    iterator(Node *n, const map *o) : node(n), owner(o) {}
    iterator(const iterator &other) : node(other.node), owner(other.owner) {}

    iterator operator++(int) {
      if (!owner || !node) throw invalid_iterator();
      iterator tmp = *this;
      node = owner->succ(node);
      return tmp;
    }
    iterator &operator++() {
      if (!owner || !node) throw invalid_iterator();
      node = owner->succ(node);
      return *this;
    }
    iterator operator--(int) {
      iterator tmp = *this;
      if (!owner) throw invalid_iterator();
      if (!node) {
        Node *m = owner->maxNode(owner->root);
        if (!m) throw invalid_iterator();
        node = m;
        return tmp;
      }
      Node *p = owner->pred(node);
      if (!p) throw invalid_iterator();
      node = p;
      return tmp;
    }
    iterator &operator--() {
      if (!owner) throw invalid_iterator();
      if (!node) {
        Node *m = owner->maxNode(owner->root);
        if (!m) throw invalid_iterator();
        node = m; return *this;
      }
      Node *p = owner->pred(node);
      if (!p) throw invalid_iterator();
      node = p; return *this;
    }

    value_type &operator*() const { if (!node) throw invalid_iterator(); return node->val; }
    bool operator==(const iterator &rhs) const { return node == rhs.node && owner == rhs.owner; }
    bool operator==(const const_iterator &rhs) const;
    bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
    bool operator!=(const const_iterator &rhs) const;
    value_type *operator->() const noexcept { return &node->val; }

    friend class map;
  };

  class const_iterator {
   private:
    Node *node;
    const map *owner;
   public:
    const_iterator() : node(nullptr), owner(nullptr) {}
    const_iterator(Node *n, const map *o) : node(n), owner(o) {}
    const_iterator(const const_iterator &other) : node(other.node), owner(other.owner) {}
    const_iterator(const iterator &other) : node(other.node), owner(other.owner) {}

    const_iterator operator++(int) {
      if (!owner || !node) throw invalid_iterator();
      const_iterator tmp = *this;
      node = owner->succ(node);
      return tmp;
    }
    const_iterator &operator++() {
      if (!owner || !node) throw invalid_iterator();
      node = owner->succ(node); return *this;
    }
    const_iterator operator--(int) {
      const_iterator tmp = *this;
      if (!owner) throw invalid_iterator();
      if (!node) {
        Node *m = owner->maxNode(owner->root);
        if (!m) throw invalid_iterator();
        node = m; return tmp;
      }
      Node *p = owner->pred(node);
      if (!p) throw invalid_iterator();
      node = p; return tmp;
    }
    const_iterator &operator--() {
      if (!owner) throw invalid_iterator();
      if (!node) {
        Node *m = owner->maxNode(owner->root);
        if (!m) throw invalid_iterator();
        node = m; return *this;
      }
      Node *p = owner->pred(node);
      if (!p) throw invalid_iterator();
      node = p; return *this;
    }

    const value_type &operator*() const { if (!node) throw invalid_iterator(); return node->val; }
    bool operator==(const const_iterator &rhs) const { return node == rhs.node && owner == rhs.owner; }
    bool operator==(const iterator &rhs) const { return node == rhs.node && owner == rhs.owner; }
    bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
    bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
    const value_type *operator->() const noexcept { return &node->val; }

    friend class map;
  };

  map() {}
  map(const map &other) : root(nullptr), sz(0), comp(other.comp) {
    for (const_iterator it = other.cbegin(); it != other.cend(); ++it) insert(*it);
  }
  map &operator=(const map &other) {
    if (this == &other) return *this;
    clear(); comp = other.comp;
    for (const_iterator it = other.cbegin(); it != other.cend(); ++it) insert(*it);
    return *this;
  }
  ~map() { clear(); }

  T &at(const Key &key) {
    Node *n = findNode(key); if (!n) throw index_out_of_bound(); return n->val.second;
  }
  const T &at(const Key &key) const {
    Node *n = findNode(key); if (!n) throw index_out_of_bound(); return n->val.second;
  }

  T &operator[](const Key &key) {
    Node *cur = root; Node *parent = nullptr; bool leftChild = false;
    while (cur) {
      if (comp(key, cur->val.first)) { parent = cur; cur = cur->left; leftChild = true; }
      else if (comp(cur->val.first, key)) { parent = cur; cur = cur->right; leftChild = false; }
      else return cur->val.second;
    }
    value_type v(key, T());
    Node *nn = new Node(v, parent);
    if (!parent) root = nn;
    else if (leftChild) parent->left = nn; else parent->right = nn;
    sz++;
    rebalance(parent);
    return nn->val.second;
  }

  const T &operator[](const Key &key) const {
    Node *n = findNode(key); if (!n) throw index_out_of_bound(); return n->val.second;
  }

  iterator begin() { return iterator(minNode(root), this); }
  const_iterator cbegin() const { return const_iterator(minNode(root), this); }
  iterator end() { return iterator(nullptr, this); }
  const_iterator cend() const { return const_iterator(nullptr, this); }

  bool empty() const { return sz == 0; }
  size_t size() const { return sz; }

  void clear() {
    destroy(root); root = nullptr; sz = 0;
  }

  pair<iterator, bool> insert(const value_type &value) {
    Node *cur = root; Node *parent = nullptr; bool leftChild = false;
    while (cur) {
      if (comp(value.first, cur->val.first)) { parent = cur; cur = cur->left; leftChild = true; }
      else if (comp(cur->val.first, value.first)) { parent = cur; cur = cur->right; leftChild = false; }
      else return pair<iterator, bool>(iterator(cur, this), false);
    }
    Node *nn = new Node(value, parent);
    if (!parent) root = nn; else if (leftChild) parent->left = nn; else parent->right = nn;
    sz++;
    rebalance(parent);
    return pair<iterator, bool>(iterator(nn, this), true);
  }

  void erase(iterator pos) {
    if (pos.owner != this || pos.node == nullptr) throw invalid_iterator();
    eraseNode(pos.node); sz--;
  }

  size_t count(const Key &key) const { return findNode(key) ? 1 : 0; }

  iterator find(const Key &key) { return iterator(findNode(key), this); }
  const_iterator find(const Key &key) const { return const_iterator(findNode(key), this); }
};

template<class Key, class T, class Compare>
bool map<Key,T,Compare>::iterator::operator==(const const_iterator &rhs) const { return node == rhs.node && owner == rhs.owner; }

template<class Key, class T, class Compare>
bool map<Key,T,Compare>::iterator::operator!=(const const_iterator &rhs) const { return !(*this == rhs); }

}

#endif
