#ifndef BTREE_MAP_H_
#define BTREE_MAP_H_

#include <stdexcept>
#include <vector>

// A B-tree based ordered map.
//
// A B-tree of order M is an M-ary search tree:
//   - Each internal node has at most M children and M-1 keys.
//   - Each non-root internal node has at least ceil(M/2) children.
//   - All leaves are at the same depth.
//   - The root has at least 2 children (if it is not a leaf).
//
// This class stores key-value pairs in all nodes (not just leaves).
// Keys are kept in sorted order within each node.
//
// Template parameters:
//   K - Key type (must support < and == operators)
//   V - Value type
template <typename K, typename V>
class BTreeMap {
 public:
  // Construct an empty B-tree map with the given order.
  // Order must be at least 3.
  explicit BTreeMap(int order = 4);

  // Destructor: free all allocated nodes.
  ~BTreeMap();

  // Insert a key-value pair. If the key already exists, update its value.
  void Put(const K& key, const V& value);

  // Return a reference to the value associated with key.
  // Throws std::runtime_error if key is not found.
  V& Get(const K& key);
  const V& Get(const K& key) const;

  // Return true if the key exists in the map.
  bool ContainsKey(const K& key) const;

  // Return the number of key-value pairs in the map.
  size_t Size() const;

  // Return all keys in sorted (ascending) order via in-order traversal.
  std::vector<K> Keys() const;

  // Disallow copy and assignment.
  BTreeMap(const BTreeMap&) = delete;
  BTreeMap& operator=(const BTreeMap&) = delete;

  // Allow move construction and assignment.
  BTreeMap(BTreeMap&& other) noexcept;
  BTreeMap& operator=(BTreeMap&& other) noexcept;

 private:
  struct Node {
    std::vector<K> keys;          // Keys stored in this node
    std::vector<V> values;        // Values corresponding to each key
    std::vector<Node*> children;  // Child pointers (empty if leaf)
    bool is_leaf;                 // True if this is a leaf node

    explicit Node(bool leaf) : is_leaf(leaf) {}

    // Return true if this node is full (has M-1 keys).
    bool IsFull(int order) const {
      return static_cast<int>(keys.size()) >= order - 1;
    }
  };

  int order_;    // Maximum number of children per node (M)
  Node* root_;   // Root of the B-tree (nullptr if empty)
  size_t size_;  // Number of key-value pairs

  // Search for key starting from the given node.
  // Returns a pointer to the node containing the key, or nullptr if not found.
  // Sets idx to the index of the key within that node's keys vector.
  Node* Search(Node* node, const K& key, int& idx) const;

  // Split the i-th child of parent, which must be full (has M-1 keys).
  // The median key moves up to parent, and the right half becomes a new node.
  void SplitChild(Node* parent, int i);

  // Insert key-value into a node that is guaranteed to be non-full.
  // Uses top-down splitting: if a child is full, split it before descending.
  void InsertNonFull(Node* node, const K& key, const V& value);

  // Collect all keys in sorted order via in-order traversal starting at node.
  void InOrderKeys(const Node* node, std::vector<K>& result) const;

  // Recursively free all nodes in the subtree rooted at node.
  void DestroyTree(Node* node);
};

// ===========================================================================
// TODO: Implement all BTreeMap methods below.
// ===========================================================================

template <typename K, typename V>
BTreeMap<K, V>::BTreeMap(int order)
    : order_(order), root_(nullptr), size_(0) {
  // TODO
  if (order_ < 3)
      throw std::runtime_error("Invalid number of arguments");
}

template <typename K, typename V>
BTreeMap<K, V>::~BTreeMap() {
  // TODO: Call DestroyTree on root_
  DestroyTree(root_);
}

template <typename K, typename V>
BTreeMap<K, V>::BTreeMap(BTreeMap&& other) noexcept
    : order_(other.order_), root_(other.root_), size_(other.size_) {
  other.root_ = nullptr;
  other.size_ = 0;
}

template <typename K, typename V>
BTreeMap<K, V>& BTreeMap<K, V>::operator=(BTreeMap&& other) noexcept {
  if (this != &other) {
    DestroyTree(root_);
    order_ = other.order_;
    root_ = other.root_;
    size_ = other.size_;
    other.root_ = nullptr;
    other.size_ = 0;
  }
  return *this;
}

template <typename K, typename V>
void BTreeMap<K, V>::DestroyTree(Node* node) {
  // TODO: Recursively free all nodes
  if (node == nullptr)  // safety check
  return;
  for (unsigned i = 0; i < node->children.size(); i++)  // loop through the children and call recursive function
    DestroyTree(node->children[i]);
  delete node;  // delete each node
}

template <typename K, typename V>
typename BTreeMap<K, V>::Node* BTreeMap<K, V>::Search(
    Node* node, const K& key, int& idx) const {
  // TODO: Search for key in the B-tree
  // 1. Find position i in node->keys where key would fit
  // 2. If keys[i] == key, set idx = i and return node
  if (node == nullptr) {  // safety checl=k
    return nullptr;
  }
    size_t i = 0;
    while (i < node->keys.size() && node->keys[i] < key)
      i++;
    if (i < node->keys.size() && node->keys[i] == key) {
      idx = i;
      return node;
  }
  // 3. If node is a leaf, return nullptr (not found)
  if (node->is_leaf) {
    return nullptr;
  }
  if (i >= node->children.size()) {  // safety check
    return nullptr;
  }
  // 4. Otherwise, recurse into children[i]
  return Search(node->children[i], key, idx);
}

template <typename K, typename V>
void BTreeMap<K, V>::SplitChild(Node* parent, int i) {
  // TODO: Split parent->children[i] which is full
  Node* child = parent->children[i];
  // 1. Create a new node for the right half
  Node* right = new Node(child->is_leaf);
  // 2. Find the median index: mid = (order_ - 1) / 2
  int mid = (order_ - 1) / 2;
  // store median key and median value values
  K median_key = child->keys[mid];
  V median_value = child->values[mid];
  // 3. Move keys[mid+1..end] and values[mid+1..end] to the new node
  for (size_t m = mid + 1; m < child->keys.size(); m++) {
    right->keys.push_back(child->keys[m]);
    right->values.push_back(child->values[m]);
  }
  // 4. If not a leaf, move children[mid+1..end] to the new node
  if (!child->is_leaf) {
    for (unsigned m = mid + 1; m < child->children.size(); m++) {
      right->children.push_back(child->children[m]);
    }
  }
  child->keys.resize(mid);
  child->values.resize(mid);
  if (!child->is_leaf)  // condition to check
    child->children.resize(mid + 1);
  // 5. Insert the median key/value into parent at position i
  parent->keys.insert(parent->keys.begin() + i, median_key);
  parent->values.insert(parent->values.begin() + i, median_value);
  // 6. Insert the new node into parent->children at position i+1
  parent->children.insert(parent->children.begin() + i + 1, right);
  // 7. Remove the moved keys/values/children from the original child
}

template <typename K, typename V>
void BTreeMap<K, V>::InsertNonFull(Node* node, const K& key, const V& value) {
  // TODO: Insert into a non-full node
  // 1. Find position i where key should go
  size_t i = 0;
  while (i < node->keys.size() && node->keys[i] < key)
    i++;
  // 2. If key already exists at position i, update the value and return
  if (i < node->keys.size() && node->keys[i] == key) {
    node->values[i] = value;
    return;
  }
  // 3. If node is a leaf, insert key/value at position i
  if (node->is_leaf) {
    node->keys.insert(node->keys.begin() + i, key);
    node->values.insert(node->values.begin() + i, value);
    size_++;
    return;
  }
  // 4. If node is internal:
  //    a. If children[i] is full, split it (SplitChild)
  if (i < node->children.size() && node->children[i]->IsFull(order_)) {
    SplitChild(node, i);
  //    b. After split, determine which child to descend into
    if (key < node->keys[i]) {
    // Descend into the left child (child)
    InsertNonFull(node->children[i], key, value);
  } else {
      // Descend into the right child (child's sibling after split)
      InsertNonFull(node->children[i+1], key, value);
    }
    // child isn't full, just recurse
  } else {
    InsertNonFull(node->children[i], key, value);
  }
}

template <typename K, typename V>
void BTreeMap<K, V>::Put(const K& key, const V& value) {
  // TODO: Insert key-value pair
  // 1. If tree is empty, create a new root leaf node
  if (root_ == nullptr)
    root_ = new Node(true);
  // 2. If root is full, create a new root, make old root its child,
  //    split the old root, then call InsertNonFull on new root
  if (root_->IsFull(order_)) {
    Node* root_new = new Node(false);
    root_new->children.push_back(root_);
    SplitChild(root_new,0);
    root_ = root_new;
    InsertNonFull(root_, key, value);
  } else {
    // 3. Otherwise, call InsertNonFull on root
    InsertNonFull(root_, key, value);
  }
}

template <typename K, typename V>
V& BTreeMap<K, V>::Get(const K& key) {
  // TODO: Search for key and return reference to its value
  int index = 0;
  Node* n = Search(root_, key, index);
  // Throw std::runtime_error("Key not found") if not found
  if (!n)
    throw std::runtime_error("Key not found");
  return n->values[index];
}

template <typename K, typename V>
const V& BTreeMap<K, V>::Get(const K& key) const {
  // TODO: Const version of Get
  int index = 0;
  Node* n = Search(root_, key, index);  // search for node
  if (!n)  // safety check
    throw std::runtime_error("Key not found");
  return n->values[index];  // return value
}

template <typename K, typename V>
bool BTreeMap<K, V>::ContainsKey(const K& key) const {
  // TODO: Return true if key exists
  if (root_ == nullptr) // safety check
    return false;
  int idx = 0;
  return Search(root_, key, idx) != nullptr;
}

template <typename K, typename V>
size_t BTreeMap<K, V>::Size() const {
  // TODO: Return size_
  return size_;
}

template <typename K, typename V>
std::vector<K> BTreeMap<K, V>::Keys() const {
  // TODO: Return all keys in sorted order using InOrderKeys
  std::vector<K> v;
  InOrderKeys(root_, v);
  return v;
}

template <typename K, typename V>
void BTreeMap<K, V>::InOrderKeys(
    const Node* node, std::vector<K>& result) const {
  // TODO: In-order traversal
  if (!node)
      return;
  // leaf node
  if (node->is_leaf) {
    for (unsigned i = 0; i < node->keys.size(); i++) {
      const K& key = node->keys[i];
      result.push_back(key);
    }
    return;
  }
  // For an internal node with k keys and k+1 children:
  for (unsigned i = 0; i < node->keys.size(); i++) {
    InOrderKeys(node->children[i], result);
    result.push_back(node->keys[i]);
  }
  // traverse last child
  InOrderKeys(node->children[node->keys.size()], result);
  //   traverse child[0], output key[0],
  //   traverse child[1], output key[1],
  //   ...
  //   traverse child[k-1], output key[k-1],
  //   traverse child[k]
}

#endif  // BTREE_MAP_H_
