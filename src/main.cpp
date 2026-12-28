// TYRANT - City Hustle: world, driving, NPCs and UI (raylib)
#include "Economy.hpp"
#include "raylib.h"
#include "raymath.h"
#include <functional>
#include <string>
#include <vector>
constexpr int MW = 80, MH = 56, T = 16;
enum { GRASS, ROAD, WALK, SOLID };
static int mapT[MH][MW];
static Texture2D tex;
static Sound sCash, sCrash, sStep, sEngine;
static Music music;
struct Building { Rectangle r; int style; };
struct Place { std::string name; Vector2 door; int shop; };
static std::vector<Building> buildings;
static std::vector<Vector2> trees;
// 0 depot, 1 wholesaler, 2 garage/fuel, 3-7 customers, 8-11 businesses for sale
static std::vector<Place> places;
static const char* DISTRICT[] = {"Downtown", "Shopping District", "Commercial District", "Harbour", "Residential", "Suburbs", "Industrial", "Warehouse District"};
struct Npc { Vector2 p, v; int kind; float t; };
static std::vector<Npc> peds, traffic;
struct Item { std::string label; std::function<void()> act; };

static void buildCity() {
    const char* names[] = {"Delivery Depot", "Wholesaler", "Garage & Fuel", "Noodle House", "Maple Flats", "Harbour Office", "Tech Hub", "Hill Villa",
                           "Corner Grocery", "Quick Mart", "City Supermarket", "Harbour Warehouse"};
    const int slot[] = {0, 1, 2, 5, 8, 7, 3, 9, 4, 6, 10, 11};   // which lot each place uses
    std::vector<Vector2> lots;
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int bx = x % 20, by = y % 18;
            mapT[y][x] = (bx < 4 || (by < 4)) ? ROAD : (bx < 6 || bx >= 18 || by < 6 || by >= 16) ? WALK : GRASS;
        }
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 4; i++) {
            for (int k = 0; k < 2; k++) {
                Building b{{float(i * 20 + 6 + k * 7), float(j * 18 + 7), 5, 5}, (i + j * 3 + k) % 4};
                buildings.push_back(b);
                for (int y = b.r.y; y < b.r.y + 5; y++)
                    for (int x = b.r.x; x < b.r.x + 5; x++) mapT[y][x] = SOLID;
                lots.push_back({(b.r.x + 2.5f) * T, (b.r.y + 6) * T});
            }
            for (int k = 0; k < 5; k++) trees.push_back({float((i * 20 + 7 + k * 2) * T), float((j * 18 + 13) * T)});
        }
    for (int i = 0; i < 12; i++) places.push_back({names[i], lots[slot[i] * 2 % 24 + (slot[i] >= 12)], i >= 8 ? i - 8 : -1});
    for (int i = 0; i < 36; i++) peds.push_back({{float((5 + (i % 4) * 20) * T), float((6 + i % 10 + (i / 12) * 18) * T)}, {0, i % 2 ? 22.f : -22.f}, i % 6, float(i % 5)});
    for (int i = 0; i < 8; i++) traffic.push_back({{float(i * 170), float((i % 3) * 18 * T + (i % 2 ? 48 : 16))}, {i % 2 ? 60.f : -60.f, 0}, i % 3, 0});
}
static void tile(int id, float x, float y) { DrawTextureRec(tex, {float(id % 27 * T), float(id / 27 * T), T, T}, {x, y}, WHITE); }
static void person(int kind, Vector2 p, Vector2 v, float t) {
    int col = fabsf(v.x) > fabsf(v.y) ? (v.x < 0 ? 23 : 26) : (v.y < 0 ? 25 : 24);
    int frame = Vector2Length(v) > 1 ? 1 + int(t * 8) % 2 : 0;
    DrawEllipse(p.x, p.y + 7, 5, 2, Fade(BLACK, .3f));
    tile((kind * 3 + frame) * 27 + col, p.x - 8, p.y - 8);
}
static void vehicle(int set, Vector2 p, float angle) {
    int d = (int(floorf((angle + PI / 4) / (PI / 2))) % 4 + 4) % 4;   // 0 right, 1 down, 2 left, 3 up
    const Rectangle R[3][4] = {{{292, 266, 22, 22}, {272, 267, 16, 21}, {245, 266, 22, 22}, {320, 267, 16, 21}},
                               {{292, 234, 24, 22}, {272, 235, 16, 21}, {244, 234, 24, 22}, {320, 235, 16, 21}},
                               {{336, 272, 32, 16}, {336, 236, 16, 20}, {336, 256, 32, 16}, {352, 236, 16, 20}}};
    Rectangle s = R[set][d];
    DrawEllipse(p.x, p.y + s.height / 2 - 1, s.width / 2, 4, Fade(BLACK, .3f));
    DrawTextureRec(tex, s, {roundf(p.x - s.width / 2), roundf(p.y - s.height / 2)}, WHITE);
}
static bool blocked(Vector2 p, float r) {
    for (float dx : {-r, r})
        for (float dy : {-r, r}) {
            int x = (p.x + dx) / T, y = (p.y + dy) / T;
            if (p.x + dx < 0 || p.y + dy < 0 || x >= MW || y >= MH || mapT[y][x] == SOLID) return true;
        }
    return false;
}
int main(int argc, char** argv) {
    const bool shots = argc > 1 && std::string(argv[1]) == "--shots";
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "TYRANT - City Hustle");
    InitAudioDevice();
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    ChangeDirectory(GetApplicationDirectory());
    buildCity();
    // loading screen: one real asset per step
    std::vector<std::function<void()>> steps{[] { tex = LoadTexture("assets/sprites/urban.png"); }, [] { sCash = LoadSound("assets/sounds/cash.wav"); },
        [] { sCrash = LoadSound("assets/sounds/crash.wav"); }, [] { sStep = LoadSound("assets/sounds/step.wav"); },
        [] { sEngine = LoadSound("assets/sounds/engine.wav"); }, [] { music = LoadMusicStream("assets/sounds/music.wav"); }};
    for (size_t i = 0; i <= steps.size(); i++) {
        BeginDrawing();
        ClearBackground({14, 15, 20, 255});
        DrawText("TYRANT", 640 - MeasureText("TYRANT", 120) / 2, 200, 120, RAYWHITE);
        DrawText("CITY HUSTLE", 640 - MeasureText("CITY HUSTLE", 40) / 2, 330, 40, GOLD);
        DrawRectangle(340, 500, 600 * i / steps.size(), 16, GOLD);
        DrawText(TextFormat("Loading %d%%", int(100 * i / steps.size())), 580, 530, 24, GRAY);
        EndDrawing();
        if (i < steps.size()) steps[i]();
    }
    if (!IsTextureReady(tex)) { TraceLog(LOG_ERROR, "Missing assets folder"); return 1; }

    State s = newGame();
    Vector2 pos{}, carPos{}, face{0, 1};
    float angle = 0, speed = 0, walk = 0, dayTime = 0, jobTime = 0, toastT = 0, volume = 0.6f;
    int job = -1, slot = 1, sel = 0, frames = 0;
    bool driving = false, loaded = false, playing = false, showMap = false, quit = false;
    std::string toast, title = "Main menu";
    std::vector<Item> menu;
    std::function<std::vector<Item>()> page;   // current menu, rebuilt every frame
    if (FileExists("settings.txt")) { char* t = LoadFileText("settings.txt"); volume = Clamp(TextToInteger(t) / 100.f, 0, 1); UnloadFileText(t); }
    auto say = [&](const std::string& m) { toast = m; toastT = 3; };
    auto result = [&](bool ok, const char* good) { if (ok) { PlaySound(sCash); say(good); } else say("Not enough money or space"); };
    auto savePath = [&] { return "save" + std::to_string(slot) + ".sav"; };
    auto start = [&](bool fromFile) {
        State n = newGame();
        if (fromFile && !load(n, savePath())) { say("No valid save in this slot"); return; }
        s = n;
        if (!fromFile) { s.x = places[0].door.x; s.y = places[0].door.y; }
        pos = {s.x, s.y}; carPos = {s.x - 60, s.y + 20}; angle = 0; speed = 0;
        driving = false; job = -1; playing = true; page = nullptr;
    };
    std::function<std::vector<Item>()> mainMenu = [&]() -> std::vector<Item> {
        std::vector<Item> m;
        if (playing) m.push_back({"Resume", [&] { page = nullptr; }});
        if (playing) m.push_back({"Save game", [&] { s.x = pos.x; s.y = pos.y; say(save(s, savePath()) ? "Game saved" : "Save failed"); }});
        m.push_back({"Load game", [&] { start(true); }});
        m.push_back({FileExists(savePath().c_str()) ? "New game (keeps save until you save)" : "New game", [&] { start(false); }});
        m.push_back({"Save slot: " + std::to_string(slot), [&] { slot = slot % 3 + 1; }});
        m.push_back({TextFormat("Volume: %d%%", int(volume * 100 + .5f)), [&] { volume = volume > .95f ? 0 : volume + .2f; std::string v = std::to_string(int(volume * 100 + .5f)); SaveFileText("settings.txt", &v[0]); }});
        m.push_back({"Toggle fullscreen", [] { ToggleFullscreen(); }});
        m.push_back({"Exit", [&] { quit = true; }});
        return m;
    };
    auto open = [&](const std::string& t, std::function<std::vector<Item>()> p) { title = t; page = p; sel = 0; };
    auto capacity = [&] { return driving || Vector2Distance(pos, carPos) < 70 ? s.cars[s.vehicle].cargo : 2; };
    auto interact = [&](int i) {
        if (job >= 0) {
            const Job& j = JOBS[job];
            if (!loaded && i == j.from) {
                if (j.units > capacity()) say("Bring a bigger vehicle close to the door");
                else { loaded = true; say("Cargo loaded - deliver it!"); }
                return;
            }
            if (loaded && i == j.to) {
                if (j.units > capacity()) { say("Your cargo is in the vehicle - park closer"); return; }
                int bonus = jobTime > j.seconds / 2.f ? j.pay / 5 : 0;
                note(s, j.title, j.pay + bonus); s.earned += j.pay + bonus; s.deliveries++; job = -1; PlaySound(sCash);
                say(TextFormat("DELIVERY COMPLETE  +$%d", j.pay + bonus));
                return;
            }
        }
        const Place& p = places[i];
        if (i == 0) open(p.name, [&] {
            std::vector<Item> m;
            for (int k = 0; k < (int)JOBS.size(); k++) {
                const Job& j = JOBS[k];
                if (s.deliveries < j.need) m.push_back({TextFormat("Locked: needs %d deliveries", j.need), [] {}});
                else m.push_back({TextFormat("%s  $%d  %d units  %ds", j.title.c_str(), j.pay, j.units, j.seconds),
                    [&, k] { job = k; loaded = false; jobTime = JOBS[k].seconds; page = nullptr; say("Go to the pickup marker"); }});
            }
            return m; });
        else if (i == 1) open(p.name, [&] {
            std::vector<Item> m;
            for (int k = 0; k < (int)PRODUCTS.size(); k++)
                m.push_back({TextFormat("Buy %s $%d  (have %d)", PRODUCTS[k].name.c_str(), PRODUCTS[k].buy, s.bag[k]), [&, k] { result(buyGoods(s, k, 1, capacity()), "Bought"); }});
            return m; });
        else if (i == 2) open(p.name, [&] {
            std::vector<Item> m{{"Refuel and repair ($40)", [&] { bool ok = s.money >= 40; if (ok) { note(s, "Fuel & repair", -40); s.fuel = s.cars[s.vehicle].tank; s.damage = 0; } result(ok, "Good as new"); }}};
            for (int k = 0; k < (int)s.cars.size(); k++) {
                const Car& c = s.cars[k];
                m.push_back({c.owned ? TextFormat("Drive %s (cargo %d)", c.name.c_str(), c.cargo) : TextFormat("Buy %s $%d (cargo %d)", c.name.c_str(), c.price, c.cargo),
                    [&, k] { if (s.cars[k].owned) { s.vehicle = k; s.fuel = fminf(s.fuel, s.cars[k].tank); say("Vehicle ready"); } else result(buyCar(s, k), "Vehicle purchased"); }});
            }
            return m; });
        else if (p.shop >= 0) { int b = p.shop; open(p.name, [&, b] {
            const Business& o = s.shops[b];
            if (!o.owned) return std::vector<Item>{{TextFormat("Buy this business for $%d", o.price), [&, b] { result(buyShop(s, b), "It's yours!"); }}};
            return std::vector<Item>{{TextFormat("Restock 10 for $80  (stock %d)", o.stock), [&, b] { result(restock(s, b, 10), "Restocked"); }},
                {TextFormat("Hire worker $200, $30/day  (staff %d)", o.staff), [&, b] { result(hire(s, b), "Hired"); }},
                {TextFormat("Upgrade $%d  (level %d)", o.price / 2, o.level), [&, b] { result(upgrade(s, b), "Upgraded"); }},
                {TextFormat("Collect till: $%d  (rent $%d/day)", o.till, o.rent), [&, b] { int v = s.shops[b].till; s.shops[b].till = 0; note(s, "Till " + s.shops[b].name, v); s.earned += v; PlaySound(sCash); }}};
            }); }
        else open(p.name, [&] {
            std::vector<Item> m;
            for (int k = 0; k < (int)PRODUCTS.size(); k++)
                m.push_back({TextFormat("Sell %s $%d  (have %d)", PRODUCTS[k].name.c_str(), PRODUCTS[k].sell, s.bag[k]), [&, k] { result(sellGoods(s, k, 1), "Sold"); }});
            return m; });
    };
    PlayMusicStream(music);
    open("TYRANT - City Hustle", mainMenu);
    Camera2D cam{{640, 360}, {640, 450}, 0, 3};

    while (!quit && !WindowShouldClose()) {
        float dt = fminf(GetFrameTime(), 0.033f);
        SetMasterVolume(volume);
        UpdateMusicStream(music);
        if (!IsMusicStreamPlaying(music)) PlayMusicStream(music);
        toastT -= dt;
        // scripted run used to capture the screenshots
        if (shots) {
            frames++;
            if (frames == 10) TakeScreenshot("menu.png");
            if (frames == 11) start(false);
            if (frames == 40) TakeScreenshot("city.png");
            if (frames == 41) { driving = true; carPos = {2 * T, 14 * T}; angle = PI / 2; }
            if (frames == 80) TakeScreenshot("driving.png");
            if (frames == 81) { driving = false; interact(0); }
            if (frames == 90) TakeScreenshot("jobs.png");
            if (frames == 91) { s.money = 5000; buyShop(s, 0); page = nullptr; interact(8); }
            if (frames == 100) TakeScreenshot("business.png");
            if (frames == 102) break;
        }
        if (IsKeyPressed(KEY_ESCAPE)) { if (page) { if (playing) page = nullptr; } else open("Paused", mainMenu); }
        Vector2 me = driving ? carPos : pos;
        int near = -1;
        for (int i = 0; i < (int)places.size(); i++) if (Vector2Distance(me, places[i].door) < 34) near = i;
        if (!page && playing) {
            dayTime += dt;
            if (dayTime > 60) { dayTime = 0; nextDay(s); say("A new business day"); }
            if (job >= 0 && (jobTime -= dt) <= 0) { job = -1; say("MISSION FAILED - out of time"); }
            if (IsKeyPressed(KEY_M)) showMap = !showMap;
            if (IsKeyPressed(KEY_TAB)) open("Accounts and inventory", [&] {
                std::vector<Item> m{{TextFormat("Deliveries %d   Total earned $%d   Carrying %d", s.deliveries, s.earned, carried(s)), [] {}}};
                for (auto it = s.log.rbegin(); it != s.log.rend(); ++it) m.push_back({*it, [] {}});
                return m; });
            if (IsKeyPressed(KEY_E) && near >= 0) interact(near);
            if (IsKeyPressed(KEY_F)) {
                if (driving) { for (Vector2 o : {Vector2{0, 20}, {0, -20}, {24, 0}, {-24, 0}}) if (!blocked(Vector2Add(carPos, o), 5)) { pos = Vector2Add(carPos, o); driving = false; speed = 0; break; } }
                else if (Vector2Distance(pos, carPos) < 28) driving = true;
            }
            float up = (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) - (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
            float side = (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) - (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
            if (driving) {
                const Car& c = s.cars[s.vehicle];
                if (s.fuel > 0) speed += up * c.accel * dt;
                speed *= IsKeyDown(KEY_SPACE) ? 1 - 5 * dt : 1 - 0.6f * dt;
                speed = Clamp(speed, -c.speed / 3, c.speed * (1 - s.damage / 200));
                angle += side * c.turn * dt * Clamp(speed / 50, -1, 1);
                Vector2 next = Vector2Add(carPos, {cosf(angle) * speed * dt, sinf(angle) * speed * dt});
                bool hit = blocked(next, 7);
                for (auto& t : traffic) if (Vector2Distance(next, t.p) < 16 && Vector2Distance(next, t.p) < Vector2Distance(carPos, t.p)) hit = true;
                if (hit) { if (fabsf(speed) > 40) { PlaySound(sCrash); s.damage = fminf(100, s.damage + fabsf(speed) / 15); } speed *= -0.3f; }
                else carPos = next;
                s.fuel = fmaxf(0, s.fuel - fabsf(speed) * dt / 400);
                if (fabsf(speed) > 5 && !IsSoundPlaying(sEngine)) { SetSoundPitch(sEngine, 0.7f + fabsf(speed) / 150); PlaySound(sEngine); }
                pos = carPos;
            } else {
                Vector2 v = Vector2Scale(Vector2Normalize({side, -up}), IsKeyDown(KEY_LEFT_SHIFT) ? 90 : 52);
                if (!blocked({pos.x + v.x * dt, pos.y}, 4)) pos.x += v.x * dt;
                if (!blocked({pos.x, pos.y + v.y * dt}, 4)) pos.y += v.y * dt;
                if (Vector2Length(v) > 0) { face = v; walk += dt; if (!IsSoundPlaying(sStep)) PlaySound(sStep); } else walk = 0;
            }
            for (auto& n : peds) {
                n.t += dt;
                Vector2 q = Vector2Add(n.p, Vector2Scale(n.v, dt));
                if (blocked(q, 4) || mapT[int(q.y) / T][int(q.x) / T] != WALK || GetRandomValue(0, 400) == 0) n.v = {-n.v.y, n.v.x};
                else n.p = q;
            }
            for (auto& t : traffic) {
                Vector2 q{t.p.x + t.v.x * dt, t.p.y};
                if (Vector2Distance(q, me) > 30 || fabsf(q.x - me.x) > fabsf(t.p.x - me.x)) t.p = q;   // wait behind the player
                if (t.p.x < 8) t.p.x = MW * T - 9;
                if (t.p.x > MW * T - 8) t.p.x = 9;
            }
        }
        me = driving ? carPos : pos;
        float hw = 640 / cam.zoom, hh = 360 / cam.zoom;
        Vector2 want{Clamp(me.x, hw, MW * T - hw), Clamp(me.y, hh, MH * T - hh)};
        if (playing) cam.target = Vector2Lerp(cam.target, want, shots ? 1 : fminf(1, 8 * dt));
        cam.zoom = Clamp(cam.zoom + GetMouseWheelMove() * .25f, 2, 4);
        if (page) menu = page();
        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode2D(cam);
        for (int y = 0; y < MH; y++)
            for (int x = 0; x < MW; x++) {
                int t = mapT[y][x], bx = x % 20, by = y % 18;
                tile(t == ROAD ? 439 : t == WALK ? 36 : 5, x * T, y * T);
                if (t == ROAD && bx >= 4 && by == 2 && x % 2) DrawRectangle(x * T + 2, y * T - 1, 10, 2, Fade(RAYWHITE, .7f));
                if (t == ROAD && by >= 4 && bx == 2 && y % 2) DrawRectangle(x * T - 1, y * T + 2, 2, 10, Fade(RAYWHITE, .7f));
                if (t == ROAD && (bx == 4 || bx == 19) && by < 4) DrawRectangle(x * T + 4, y * T + 3, 8, 3, Fade(RAYWHITE, .8f));
            }
        const int roof[4][3] = {{17, 71, 98}, {125, 179, 206}, {89, 116, 143}, {81, 108, 135}};
        for (auto& b : buildings) {
            DrawRectangle(b.r.x * T + 6, b.r.y * T + 8, 5 * T, 5 * T, Fade(BLACK, .3f));
            for (int y = 0; y < 5; y++)
                for (int x = 0; x < 5; x++) tile(roof[b.style][y == 0 ? 0 : y == 4 ? 2 : 1] + (x == 0 ? 0 : x == 4 ? 2 : 1), (b.r.x + x) * T, (b.r.y + y) * T);
            for (int x : {0, 1, 3, 4}) tile(363, (b.r.x + x) * T, (b.r.y + 4) * T);
            tile(283, (b.r.x + 2) * T, (b.r.y + 4) * T);
        }
        for (auto& p : places) {
            tile(221, p.door.x - 16, p.door.y - 34); tile(222, p.door.x, p.door.y - 34);
            DrawRectangle(p.door.x - MeasureText(p.name.c_str(), 10) / 2 - 3, p.door.y - 108, MeasureText(p.name.c_str(), 10) + 6, 12, Fade(BLACK, .7f));
            DrawText(p.name.c_str(), p.door.x - MeasureText(p.name.c_str(), 10) / 2, p.door.y - 107, 10, p.shop >= 0 && s.shops[p.shop].owned ? GOLD : RAYWHITE);
        }
        for (auto& t : traffic) vehicle(t.kind, t.p, t.v.x > 0 ? 0 : PI);
        vehicle(s.cars[s.vehicle].sprite, carPos, angle);
        for (auto& n : peds) person(n.kind == 0 ? 1 : n.kind, n.p, n.v, n.t);
        if (!driving && playing) person(0, pos, walk > 0 ? face : Vector2{0, 1}, walk);
        for (auto& v : trees) { tile(232, v.x - 8, v.y - 8); tile(259, v.x - 8, v.y + 8); }
        int target = job >= 0 ? (loaded ? JOBS[job].to : JOBS[job].from) : -1;
        if (target >= 0) DrawCircleLines(places[target].door.x, places[target].door.y, 14 + 3 * sinf(GetTime() * 5), YELLOW);
        EndMode2D();
        if (playing) {
            DrawRectangle(12, 12, 470, 92, Fade(BLACK, .75f));
            DrawText(TextFormat("$%d   Day %d   %s", s.money, s.day, DISTRICT[(int(me.y) / (18 * T) > 0) * 4 + int(me.x) / (20 * T) % 4]), 24, 22, 24, GOLD);
            DrawText(TextFormat("Goal: %s", goalText(goalsDone(s)).c_str()), 24, 52, 18, RAYWHITE);
            if (job >= 0) DrawText(TextFormat("%s: %s %s  %ds", JOBS[job].title.c_str(), loaded ? "deliver to" : "collect at", places[target].name.c_str(), int(jobTime)), 24, 76, 18, SKYBLUE);
            if (driving) DrawText(TextFormat("%d km/h   Fuel %d   Damage %d%%", int(fabsf(speed) * .6f), int(s.fuel), int(s.damage)), 24, 684, 22, RAYWHITE);
            DrawText("E interact  F vehicle  Tab accounts  M map  Esc menu", 700, 694, 18, Fade(RAYWHITE, .8f));
            if (near >= 0 && !page) DrawText(TextFormat("[E] %s", places[near].name.c_str()), 560, 640, 26, YELLOW);
            float k = showMap ? 8 : 2.5f, ox = showMap ? 320 : 1280 - MW * 2.5f - 12, oy = showMap ? 136 : 12;
            DrawRectangle(ox, oy, MW * k, MH * k, Fade(BLACK, .8f));
            for (auto& b : buildings) DrawRectangle(ox + b.r.x * k, oy + b.r.y * k, 5 * k, 5 * k, GRAY);
            auto dot = [&](Vector2 p, Color c, float r) { DrawCircle(ox + p.x / T * k, oy + p.y / T * k, r, c); };
            if (target >= 0) dot(places[target].door, YELLOW, 5);
            dot(carPos, SKYBLUE, 3); dot(me, RED, 3);
        }
        if (toastT > 0) DrawText(toast.c_str(), 640 - MeasureText(toast.c_str(), 30) / 2, 130, 30, YELLOW);
        if (page) {
            int n = menu.size(), h = 100 + n * 40;
            DrawRectangle(0, 0, 1280, 720, Fade(BLACK, playing ? .4f : .65f));
            DrawRectangle(340, 360 - h / 2, 600, h, {22, 24, 32, 245});
            DrawText(title.c_str(), 370, 380 - h / 2, 32, GOLD);
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) sel++;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) sel--;
            sel = (sel % n + n) % n;
            int chosen = IsKeyPressed(KEY_ENTER) ? sel : -1;
            for (int i = 0; i < n; i++) {
                Rectangle r{360, float(435 - h / 2 + i * 40), 560, 36};
                bool over = CheckCollisionPointRec(GetMousePosition(), r);
                if (over && Vector2Length(GetMouseDelta()) > 0) sel = i;
                if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) chosen = i;
                if (i == sel) DrawRectangleRec(r, {62, 66, 84, 255});
                DrawText(menu[i].label.c_str(), 374, r.y + 8, 20, RAYWHITE);
            }
            if (chosen >= 0) menu[chosen].act();
        }
        EndDrawing();
    }
    UnloadTexture(tex);
    CloseAudioDevice();
    CloseWindow();
}
