#pragma once
#include <string>
#include <vector>
struct Product { std::string name; int buy, sell; };
struct Job { std::string title; int from, to, units, pay, seconds, need; };
struct Business { std::string name; int price, rent; bool owned = false; int stock = 0, staff = 0, level = 1, till = 0; };
struct Car { std::string name; int sprite, price, cargo; float speed, accel, turn, tank; bool owned; };
struct State {
    int money = 150, day = 1, deliveries = 0, earned = 0, vehicle = 0;
    float x = 0, y = 0, fuel = 40, damage = 0;
    std::vector<int> bag;
    std::vector<Business> shops;
    std::vector<Car> cars;
    std::vector<std::string> log;
};
extern const std::vector<Product> PRODUCTS;
extern const std::vector<Job> JOBS;
State newGame();
void note(State&, const std::string&, int amount);
int carried(const State&);
bool buyGoods(State&, int product, int qty, int capacity);
bool sellGoods(State&, int product, int qty);
bool buyShop(State&, int i);
bool buyCar(State&, int i);
bool restock(State&, int i, int qty);
bool hire(State&, int i);
bool upgrade(State&, int i);
void nextDay(State&);
int goalsDone(const State&);
std::string goalText(int i);
bool save(const State&, const std::string& path);
bool load(State&, const std::string& path);
