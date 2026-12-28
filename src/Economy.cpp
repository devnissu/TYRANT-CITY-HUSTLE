#include "Economy.hpp"
#include <algorithm>
#include <cstdio>
#include <fstream>
const std::vector<Product> PRODUCTS{{"Food", 8, 13}, {"Drinks", 5, 9}, {"Clothing", 20, 31}, {"Electronics", 60, 88}};
// title, pickup place, destination place, units, pay, time limit, deliveries needed
const std::vector<Job> JOBS{{"Lunch run", 0, 3, 1, 60, 90, 0}, {"Urgent parcel", 0, 6, 2, 110, 70, 1},
    {"Grocery crates", 1, 4, 8, 260, 120, 3}, {"Electronics order", 0, 7, 16, 520, 140, 5}, {"Harbour cargo", 1, 5, 40, 1300, 180, 8}};
State newGame() {
    State s;
    s.bag.assign(PRODUCTS.size(), 0);
    s.shops = {{"Corner Grocery", 1500, 20}, {"Quick Mart", 3500, 45}, {"City Supermarket", 9000, 120}, {"Harbour Warehouse", 18000, 220}};
    // name, sprite set, price, cargo, speed, acceleration, turning, tank
    s.cars = {{"Hatchback", 0, 0, 10, 150, 110, 3.0f, 40, true}, {"Delivery van", 1, 2200, 24, 130, 80, 2.4f, 60, false},
              {"Cargo truck", 2, 6500, 60, 110, 55, 1.8f, 90, false}};
    return s;
}
void note(State& s, const std::string& what, int amount) {
    s.money += amount;
    s.log.push_back("Day " + std::to_string(s.day) + "  " + what + "  " + (amount >= 0 ? "+$" : "-$") + std::to_string(amount >= 0 ? amount : -amount));
    if (s.log.size() > 10) s.log.erase(s.log.begin());
}
static bool pay(State& s, int cost, const std::string& what) {
    if (cost < 0 || s.money < cost) return false;
    note(s, what, -cost);
    return true;
}
int carried(const State& s) { int n = 0; for (int q : s.bag) n += q; return n; }
bool buyGoods(State& s, int p, int q, int cap) {
    if (q <= 0 || carried(s) + q > cap || !pay(s, PRODUCTS[p].buy * q, "Bought " + PRODUCTS[p].name)) return false;
    s.bag[p] += q;
    return true;
}
bool sellGoods(State& s, int p, int q) {
    if (q <= 0 || s.bag[p] < q) return false;
    s.bag[p] -= q;
    note(s, "Sold " + PRODUCTS[p].name, PRODUCTS[p].sell * q);
    return true;
}
bool buyShop(State& s, int i) {
    auto& b = s.shops[i];
    if (b.owned || !pay(s, b.price, "Bought " + b.name)) return false;
    return b.owned = true;
}
bool buyCar(State& s, int i) {
    auto& c = s.cars[i];
    if (c.owned || !pay(s, c.price, "Bought " + c.name)) return false;
    return c.owned = true;
}
bool restock(State& s, int i, int q) {
    auto& b = s.shops[i];
    if (!b.owned || b.stock + q > 100 * b.level || !pay(s, q * 8, "Restock " + b.name)) return false;
    b.stock += q;
    return true;
}
bool hire(State& s, int i) {
    auto& b = s.shops[i];
    if (!b.owned || b.staff >= 2 * b.level || !pay(s, 200, "Hired a worker")) return false;
    b.staff++;
    return true;
}
bool upgrade(State& s, int i) {
    auto& b = s.shops[i];
    if (!b.owned || b.level >= 3 || !pay(s, b.price / 2, "Upgraded " + b.name)) return false;
    b.level++;
    return true;
}
void nextDay(State& s) {
    s.day++;
    for (auto& b : s.shops) {
        if (!b.owned) continue;
        int sold = std::min(b.stock, 4 * b.level + 6 * b.staff);
        b.stock -= sold;
        b.till += sold * 13 - b.rent - b.staff * 30;   // wages 30 per worker
    }
}
static const char* GOALS[] = {"Complete your first delivery", "Build $500 capital", "Buy your first shop", "Stock a shop",
    "Hire your first worker", "Complete 6 deliveries", "Buy the delivery van", "Own two businesses", "Buy the warehouse", "Own every business"};
std::string goalText(int i) { return i < 10 ? GOALS[i] : "City tycoon: all goals complete"; }
int goalsDone(const State& s) {
    int owned = 0, stock = 0, staff = 0;
    for (auto& b : s.shops) { owned += b.owned; stock += b.stock; staff += b.staff; }
    bool ok[] = {s.deliveries >= 1, s.money >= 500 || owned, owned >= 1, stock > 0, staff > 0, s.deliveries >= 6,
                 s.cars[1].owned, owned >= 2, s.shops[3].owned, owned == 4};
    int n = 0;
    while (n < 10 && ok[n]) n++;
    return n;
}
bool save(const State& s, const std::string& path) {
    std::ofstream f(path + ".tmp");
    f << "TYRANT1 " << s.money << ' ' << s.day << ' ' << s.deliveries << ' ' << s.earned << ' ' << s.vehicle << ' '
      << s.x << ' ' << s.y << ' ' << s.fuel << ' ' << s.damage << '\n';
    for (int q : s.bag) f << q << ' ';
    for (auto& b : s.shops) f << b.owned << ' ' << b.stock << ' ' << b.staff << ' ' << b.level << ' ' << b.till << ' ';
    for (auto& c : s.cars) f << c.owned << ' ';
    f << "END\n";
    f.close();
    if (!f) return false;
    std::remove(path.c_str());
    return std::rename((path + ".tmp").c_str(), path.c_str()) == 0;
}
bool load(State& out, const std::string& path) {
    std::ifstream f(path);
    State s = newGame();
    std::string tag, end;
    f >> tag >> s.money >> s.day >> s.deliveries >> s.earned >> s.vehicle >> s.x >> s.y >> s.fuel >> s.damage;
    for (int& q : s.bag) f >> q;
    for (auto& b : s.shops) f >> b.owned >> b.stock >> b.staff >> b.level >> b.till;
    for (auto& c : s.cars) f >> c.owned;
    f >> end;
    if (!f || tag != "TYRANT1" || end != "END" || s.vehicle < 0 || s.vehicle > 2) return false;
    out = s;
    return true;
}
