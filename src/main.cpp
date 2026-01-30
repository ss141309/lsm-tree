import std;

import lsm_tree.skip_list;

auto main() -> int {
    lsm_tree::SkipList<int> sl;

    for (int i = 0; i < 10; i++) {
        sl.Insert(i);
    }


    //std::print("{}", sl);
    std::cout << sl << "\n";
  return 0;
}
