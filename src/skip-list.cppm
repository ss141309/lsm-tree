module;

export module lsm_tree.skip_list;

import std;

export namespace lsm_tree {

constexpr int K_MAX_HEIGHT = 32;

template <typename T>
class SkipList {
 private:
  mutable std::shared_mutex mutex_;

  struct alignas(void*) Node {
    T elem_;
    auto Forward() -> Node** { return reinterpret_cast<Node**>(this + 1); }
    explicit Node(const T& elem) : elem_(elem) {}
  };

  auto CreateNode(const T& value, int level) -> Node* {
    std::size_t size = sizeof(Node) + (level * sizeof(Node*));
    void* mem = ::operator new(size);
    Node* node = new (mem) Node(value);
    std::fill_n(node->Forward(), level, nullptr);

    return node;
  }

  auto FreeNode(Node* node) -> void {
    if (node) {
      node->~Node();
      ::operator delete(node);
    }
  }

  Node* head_;
  int curr_level_{};
  int max_level_;
  float p_;

  auto RandomLevel() const -> int {
    thread_local std::mt19937 rng(std::random_device{}());
    thread_local std::uniform_real_distribution<float> dist(0.0, 1.0);

    int level = 1;
    while (dist(rng) < p_ && level < max_level_) {
      level++;
    }

    return level;
  }

 public:
  explicit SkipList(int max_level = 16, float p = 0.5)
      : max_level_(std::min(max_level, K_MAX_HEIGHT)), p_(p) {
    head_ = CreateNode(T{}, max_level_);
  }

  SkipList(std::initializer_list<T> init, int max_level = 16, float p = 0.5)
      : SkipList(max_level, p) {
    for (const T& val : init) {
      Insert(val);
    }
  }

  ~SkipList() {
    Node* curr = head_;
    while (curr) {
      Node* next = curr->Forward()[0];
      FreeNode(curr);
      curr = next;
    }
  }

  SkipList(SkipList&& other) noexcept
      : max_level_(other.max_level_),
        p_(other.max_level_),
        curr_level_(std::exchange(other.curr_level_, 0)),
        head_(std::exchange(other.head_, nullptr)) {}

  auto operator=(SkipList&& other) noexcept -> SkipList {
    if (this != &other) {
      std::swap(head_, other.head_);
      std::swap(max_level_, other.max_level_);
      std::swap(curr_level_, other.curr_level_);
      std::swap(p_, other.p_);
    }

    return *this;
  }

  SkipList(const SkipList&) = delete;
  auto operator=(const SkipList&) -> SkipList& = delete;

  template <typename OutputIt>
  auto FormatTo(OutputIt out) const -> OutputIt {
    std::shared_lock<std::shared_mutex> lock(mutex_);

    if (curr_level_ == 0) {
      return std::format_to(out, "SkipList is empty.");
    }

    out = std::format_to(out, "SkipList (Levels: {}, Max: {}, P: {}):\n", curr_level_, max_level_,
                         p_);

    for (int i = curr_level_ - 1; i >= 0; i--) {
      out = std::format_to(out, "Level {:2}: [HEAD]", i);
      Node* curr = head_->Forward()[i];
      while (curr) {
        out = std::format_to(out, " -> ({})", curr->elem_);
        curr = curr->Forward()[i];
      }
      out = std::format_to(out, " -> nullptr");
      if (i > 0) {
        out = std::format_to(out, "\n");
      }
    }
    return out;
  }

  auto Search(const T& search_key) const -> bool {
    std::shared_lock<std::shared_mutex> lock(mutex_);

    Node* curr = head_;

    for (int i = curr_level_ - 1; i >= 0; i--) {
      while (curr->Forward()[i] != nullptr && curr->Forward()[i]->elem_ < search_key) {
        curr = curr->Forward()[i];
      }
    }

    curr = curr->Forward()[0];

    return curr != nullptr && curr->elem_ == search_key;
  }

  auto Insert(const T& value) -> void {
    std::unique_lock<std::shared_mutex> lock(mutex_);

    std::array<Node*, K_MAX_HEIGHT> update;

    Node* curr = head_;

    for (int i = curr_level_ - 1; i >= 0; i--) {
      while (curr->Forward()[i] != nullptr && curr->Forward()[i]->elem_ < value) {
        curr = curr->Forward()[i];
      }
      update[i] = curr;
    }

    Node* next = curr->Forward()[0];
    if (next != nullptr && next->elem_ == value) {
      next->elem_ = value;
      return;
    }

    int level = RandomLevel();

    if (level > curr_level_) {
      for (int i = curr_level_; i < level; i++) {
        update[i] = head_;
      }
      curr_level_ = level;
    }

    Node* new_node = CreateNode(value, level);

    Node** new_forward = new_node->Forward();
    for (int i = 0; i < level; i++) {
      new_forward[i] = update[i]->Forward()[i];
      update[i]->Forward()[i] = new_node;
    }
  }

  auto Delete(const T& search_key) -> void {
    std::unique_lock<std::shared_mutex> lock(mutex_);

    std::array<Node*, K_MAX_HEIGHT> update{};
    Node* curr = head_;

    for (int i = curr_level_ - 1; i >= 0; i--) {
      while (curr->Forward()[i] != nullptr && curr->Forward()[i]->elem_ < search_key) {
        curr = curr->Forward()[i];
      }
      update[i] = curr;
    }

    Node* target = curr->Forward()[0];
    if (target != nullptr && target->elem_ == search_key) {
      for (int i = 0; i < curr_level_; i++) {
        if (update[i]->Forward()[i] != target) {
          break;
        }
        update[i]->Forward()[i] = target->Forward()[i];
      }

      FreeNode(target);

      while (curr_level_ > 1 && head_->Forward()[curr_level_ - 1] == nullptr) {
        curr_level_--;
      }
    }
  }
};
}  // namespace lsm_tree

template <typename T>
struct std::formatter<lsm_tree::SkipList<T>> {
  constexpr auto parse(std::format_parse_context& ctx) { return ctx.begin(); }

  auto format(const lsm_tree::SkipList<T>& sl, std::format_context& ctx) const {
    return sl.FormatTo(ctx.out());
  }
};

export namespace lsm_tree {
template <typename T>
auto operator<<(std::ostream& os, const SkipList<T>& sl) -> std::ostream& {
  std::ostreambuf_iterator<char> out(os);
  sl.FormatTo(out);
  return os;
}
}  // namespace lsm_tree
