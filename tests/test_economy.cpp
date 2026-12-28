#include "Economy.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
int main() {
    State s = newGame();
    assert(!buyShop(s, 0) && s.money == 150);
    assert(buyGoods(s, 0, 2, 10) && s.money == 134 && sellGoods(s, 0, 2) && s.money == 160);
    assert(!sellGoods(s, 0, 1) && !buyGoods(s, 1, 11, 10));
    s.money = 5000;
    assert(buyShop(s, 0) && !buyShop(s, 0) && restock(s, 0, 50) && hire(s, 0));
    nextDay(s);
    assert(s.shops[0].stock == 40 && s.shops[0].till == 80);
    assert(buyCar(s, 1) && save(s, "test.sav"));
    State t;
    assert(load(t, "test.sav") && t.money == s.money && t.shops[0].stock == 40 && t.cars[1].owned);
    std::ofstream("bad.sav") << "garbage";
    assert(!load(t, "bad.sav") && !load(t, "missing.sav"));
    std::cout << "All economy tests passed\n";
}
