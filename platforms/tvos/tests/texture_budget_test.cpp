#include "tvos_texture_budget.hpp"
#include <cassert>
#include <iostream>
using namespace aurora::texture;
int main() {
  assert(tvos_texture_budget(2048*MiB, 1500*MiB, 0) == 512*MiB);
  assert(tvos_texture_budget(6144*MiB, 5000*MiB, 0) == 3072*MiB);
  assert(tvos_texture_budget(6144*MiB, 300*MiB, 2048*MiB) == 1536*MiB);
  assert(tvos_texture_budget(2048*MiB, 200*MiB, 512*MiB) == 320*MiB);
  assert(tvos_texture_budget(6144*MiB, 0, 128*MiB) == 128*MiB);
  assert(tvos_texture_budget(6144*MiB, 1024*MiB, 2048*MiB) == 2304*MiB);
  std::cout << "Adaptive texture cache policy checks passed\n";
}
