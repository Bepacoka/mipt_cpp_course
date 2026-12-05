#include "flat_map.h"
#include <bits/stdc++.h>
#include <cassert>

int main() {
    flat_map<int, std::string> fm;
    fm.insert({30, "thirty"});
    fm.insert({10, "ten"});
    fm[20] = "twenty";
    fm[10] = "TEN";

    assert(fm.size() == 3);
    assert(fm.contains(20));
    assert(!fm.contains(99));
    assert(fm.at(10) == "TEN");

    std::vector <int> expected_keys = {10, 20, 30};
    std::vector <int> actual_keys(fm.keys().begin(), fm.keys().end());
    assert(expected_keys == actual_keys);    
}
