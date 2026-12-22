#include <graphics.h>
#include <tchar.h>

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <deque>
#include <functional>
#include <optional>
#include <queue>
#include <unordered_map>
#include <vector>

namespace {

constexpr int Columns = 14;
constexpr int Rows = 9;
constexpr int Pitch = 48;
constexpr int GridX = 138;
constexpr int GridY = 168;
constexpr double BeamSpeed = 82.0;
constexpr double BoostFactor = 2.5;
constexpr double HoldDelay = 0.18;
constexpr double MirrorTurnTime = 0.14;
constexpr double BurstTime = 0.38;
constexpr double VictoryTime = 2.3;
constexpr std::size_t TrailLimit = 256;
constexpr double Pi = 3.141592653589793;

enum Direction { Up, Right, Down, Left };
enum MirrorType { NoMirror = -1, Slash, Backslash };
constexpr int DX[] = {0, 1, 0, -1};
constexpr int DY[] = {-1, 0, 1, 0};
constexpr int Reflected[][4] = {{Right, Up, Left, Down}, {Left, Down, Right, Up}};

const COLORREF Background = RGB(6, 19, 28);
const COLORREF Panel = RGB(12, 33, 43);
const COLORREF Border = RGB(45, 78, 84);
const COLORREF GridLine = RGB(23, 49, 59);
const COLORREF GridDot = RGB(50, 82, 90);
const COLORREF TextColor = RGB(237, 241, 240);
const COLORREF Muted = RGB(162, 194, 196);
const COLORREF Accent = RGB(139, 246, 209);
const COLORREF HintColor = RGB(255, 214, 90);

// S emits to the right. T is a lighthouse the pulse passes through.
constexpr std::array<std::array<const char*, Rows>, 20> Boards{{
    {{  // 1
        "..............",
        "..............",
        "..../...\\.\\.T/",
        "........T.....",
        "S.../.........",
        ".....\\../.\\\\..",
        "..............",
        "........../...",
        "....\\....T...\\"
    }},
    {{  // 2
        "....\\.........",
        "...\\.....T/\\/.",
        ".\\./T.......\\.",
        "..../..T...\\..",
        "............/.",
        "S.../.........",
        "..........T...",
        "....\\...../...",
        ".............."
    }},
    {{  // 3
        ".\\.T.\\\\....\\./",
        "./../.\\..T...\\",
        "....T.........",
        "..../...T..\\..",
        "S..../....\\...",
        "......T.......",
        ".....\\/.......",
        "..............",
        "....\\........\\"
    }},
    {{  // 4
        "....\\./.T.../.",
        "..............",
        "S...../..../T.",
        ".\\T../\\\\......",
        "././..........",
        "....\\\\.T......",
        "..../.......\\.",
        ".../T..\\...../",
        ".......\\......"
    }},
    {{  // 5
        "..\\T.../......",
        "...\\.../...T/.",
        "..../..T....\\.",
        "S.../.........",
        "..T..\\..../...",
        "../.....T.\\...",
        "...../.../....",
        "..............",
        "....\\.T..\\...."
    }},
    {{  // 6
        "...\\.../T.../.",
        "S......\\......",
        "..\\./.......T.",
        "..../....T./..",
        "..T...........",
        ".\\....T\\......",
        "..........././",
        ".T........../\\",
        "./\\.\\........."
    }},
    {{  // 7
        "......./...\\..",
        "..............",
        "S....../../...",
        "...\\T../......",
        ".\\../....\\.T..",
        "./.......T.\\..",
        ".\\T.\\....../..",
        ".///....T/....",
        "../..T...\\...\\"
    }},
    {{  // 8
        "..............",
        "...//.....\\...",
        "..\\....\\...../",
        "S...\\.....T...",
        ".....\\T\\\\../..",
        "...../..\\..T..",
        "..\\......T.\\..",
        "........../.T\\",
        "../T\\.../../.\\"
    }},
    {{  // 9
        ".\\/.\\./..T./\\/",
        "../T........\\.",
        "...\\.T./......",
        "./T....\\......",
        ".../T......\\..",
        "./........../.",
        "S...../.\\../..",
        "......\\.T....\\",
        ".............."
    }},
    {{  // 10
        ".\\..T\\..\\/....",
        ".T..\\......../",
        ".././../T.....",
        "......../..T.\\",
        "./T......../..",
        ".../...../.\\..",
        "S....\\\\.......",
        "...\\./T\\......",
        ".....\\...../.."
    }},
    {{  // 11
        "..............",
        ".........\\\\T/.",
        "...........\\..",
        ".....\\./.T./..",
        "S......\\....T\\",
        ".\\T.//..\\...\\.",
        "././/T....../.",
        "...T..../...\\.",
        "../\\.../../\\.."
    }},
    {{  // 12
        "......\\.../../",
        ".......\\T..../",
        ".../.T\\.....\\.",
        "......\\......T",
        "S..\\/...\\T./..",
        ".\\...././.\\/T\\",
        ".T............",
        "././..........",
        "..\\.../\\...\\.."
    }},
    {{  // 13
        ".\\/.//..T./\\..",
        "S..../\\\\...../",
        ".............T",
        "..\\....\\.\\\\...",
        "........./..T\\",
        ".......\\...../",
        "./...../.T../.",
        "....\\\\.....T.\\",
        "../.T.......\\."
    }},
    {{  // 14
        ".......\\...\\..",
        "./......\\..../",
        "..\\......../.T",
        "../T.../.\\....",
        "S....../T.....",
        "...\\/.../.T./.",
        ".....\\....//\\.",
        "...\\.//\\.T\\...",
        "....../....T.\\"
    }},
    {{  // 15
        ".....\\.../....",
        "....\\.T....../",
        ".\\T.\\./..\\....",
        "..\\/\\/.\\.../..",
        "./..\\/.\\\\...T\\",
        ".........T....",
        "S...../.......",
        "......./...T..",
        "./.\\..\\T\\/.\\.."
    }},
    {{  // 16
        "..\\..../.\\./..",
        "..//\\....\\....",
        ".\\....T././/..",
        "./.\\..\\..T./\\/",
        "S...../.....T.",
        ".\\.....\\T../.\\",
        ".T............",
        ".......\\/.T.\\.",
        ".\\..../...\\..."
    }},
    {{  // 17
        "..\\..T../\\/./.",
        "....../T\\.....",
        "./.....\\..../.",
        "../.....T\\....",
        ".../././/.....",
        "./\\\\......//..",
        "S.....\\....T..",
        "..\\......T..\\.",
        ".//.T././..\\.."
    }},
    {{  // 18
        "..............",
        "..\\T//\\.//\\/..",
        ".\\/...\\..\\.T\\.",
        "............./",
        "..../.T//..../",
        "S....../..T...",
        "..\\.......\\./T",
        "..///.........",
        ".../T../.../.\\"
    }},
    {{  // 19
        "...\\/.\\..T./\\.",
        "..\\T.//.../.\\/",
        "...\\...\\\\../.\\",
        "...\\/.....\\\\./",
        "S......\\.....T",
        "..\\.....T....\\",
        ".\\..../\\..T\\..",
        "......\\.......",
        ".//........T\\."
    }},
    {{  // 20
        ".\\../\\/.\\.....",
        "....../T../\\/.",
        "......\\.\\T.../",
        "...\\....../\\T.",
        "....\\..\\..../.",
        "...../T.\\\\.//.",
        "S....../.....T",
        "./\\......\\./.\\",
        ".//..T./......"
    }},
}};

struct Point {
    int x;
    int y;

    bool operator==(const Point& other) const { return x == other.x && y == other.y; }
};

struct Pixel {
    double x;
    double y;
};

struct Rect {
    int left;
    int top;
    int right;
    int bottom;

    bool Contains(Point point) const
    {
        return point.x >= left && point.x <= right && point.y >= top && point.y <= bottom;
    }
};

constexpr Rect BoardFrame{44, 137, 856, 583};
constexpr Rect BackButton{751, 51, 856, 85};
constexpr Rect HintButton{418, 628, 529, 672};
constexpr Rect ResetButton{541, 628, 657, 672};
constexpr Rect ActionButton{669, 628, 856, 672};
constexpr Rect BoostButton{693, 615, 833, 664};
constexpr Rect StartButton{342, 410, 558, 468};
constexpr Rect HomeButton{331, 467, 569, 529};
constexpr double ClearTime = 1.1;

enum class Phase { Ready, Traveling, Missed, Won };
enum class End { Boundary, Emitter, Loop };
enum class HintMode { Off, Mirror, Replay, Aligned };
using LightMask = std::uint32_t;

struct Mirror {
    int type = NoMirror;
    double angle = 0;
    double startAngle = 0;
    double turnLeft = 0;
};

struct BeamNode {
    Pixel point;
    double distance;
};

using RayStates = std::array<std::array<std::array<bool, 4>, Columns>, Rows>;

struct Impact {
    Point cell;
    Pixel point;
};

struct Burst {
    Pixel point;
    int direction;
    double age = 0;
};

struct Hint {
    HintMode mode = HintMode::Off;
    Point mirror{-1, -1};
    double age = 0;
    bool restart = false;
};

constexpr int Cells = Rows * Columns;
constexpr int RayCount = Cells * 4;

struct Pulse {
    // The last endpoint is the next impact while the pulse is moving.
    std::deque<BeamNode> nodes;
    Impact impact{};
    int direction = Right;
    RayStates visited{};
    End end = End::Boundary;
};

struct Relay {
    std::size_t board = 0;
    Point source{};
    std::array<std::array<Mirror, Columns>, Rows> cells{};
    std::array<LightMask, Cells> lights{};
    std::array<Impact, RayCount> next{};
    LightMask allLights = 0;
    LightMask lit = 0;
    std::vector<Burst> bursts;
    Hint hint;
    Phase phase = Phase::Ready;
    Pulse pulse;
    double distance = 0;
    double resultAge = 0;
    bool mouseBoost = false;
    double spaceHeld = 0;
};

bool CanBoost(const Relay& run)
{
    return run.phase == Phase::Traveling && run.hint.mode == HintMode::Off;
}

bool Boosting(const Relay& run)
{
    return CanBoost(run) && (run.mouseBoost || run.spaceHeld >= HoldDelay);
}

Pixel Center(Point cell)
{
    return {static_cast<double>(GridX + cell.x * Pitch), static_cast<double>(GridY + cell.y * Pitch)};
}

double MirrorAngle(int type)
{
    return type == Slash ? -Pi / 4 : Pi / 4;
}

bool OnBoard(Point point)
{
    return point.x >= 0 && point.x < Columns && point.y >= 0 && point.y < Rows;
}

int CellIndex(Point p)
{
    return p.y * Columns + p.x;
}

int RayIndex(Point p, int direction)
{
    return CellIndex(p) * 4 + direction;
}

Point RayCell(int ray)
{
    return {(ray / 4) % Columns, (ray / 4) / Columns};
}

Impact ScanImpact(const Relay& run, Point from, int direction)
{
    Point cell = from;
    for (;;)
    {
        const Point next{cell.x + DX[direction], cell.y + DY[direction]};
        if (!OnBoard(next))
        {
            Pixel edge = Center(cell);
            if (DX[direction] != 0)
                edge.x = DX[direction] > 0 ? BoardFrame.right - 1 : BoardFrame.left + 1;
            else
                edge.y = DY[direction] > 0 ? BoardFrame.bottom - 1 : BoardFrame.top + 1;
            return {next, edge};
        }
        if (next == run.source || run.lights[CellIndex(next)] ||
            run.cells[next.y][next.x].type != NoMirror)
            return {next, Center(next)};
        cell = next;
    }
}

struct SearchState {
    int ray;
    LightMask lit;

    bool operator==(const SearchState&) const = default;
};

struct SearchHash {
    std::size_t operator()(const SearchState& state) const
    {
        return std::hash<std::uint64_t>{}(static_cast<std::uint64_t>(state.lit) * RayCount + state.ray);
    }
};

struct SearchNode {
    SearchState state;
    int cost;
    Point firstFlip;

    bool operator>(const SearchNode& other) const { return cost > other.cost; }
};

// The state is the next impact and the lamps already lit. Choosing an angle
// at each future collision models the live flips the player can perform.
std::optional<Point> FindPlan(const Relay& run, Impact impact, int incoming, LightMask lit)
{
    std::priority_queue<SearchNode, std::vector<SearchNode>, std::greater<>> pending;
    std::unordered_map<SearchState, int, SearchHash> best;
    const auto add = [&](Impact next, int dir, LightMask mask, int cost, Point first) {
        if (!OnBoard(next.cell) || next.cell == run.source)
            return;
        const SearchState state{RayIndex(next.cell, dir), mask | run.lights[CellIndex(next.cell)]};
        auto [it, inserted] = best.try_emplace(state, cost);
        if (!inserted && it->second <= cost)
            return;
        it->second = cost;
        pending.push({state, cost, first});
    };
    add(impact, incoming, lit, 0, {-1, -1});
    while (!pending.empty())
    {
        const SearchNode node = pending.top();
        pending.pop();
        if (best.at(node.state) != node.cost)
            continue;
        if (node.state.lit == run.allLights)
            return node.firstFlip;

        const Point cell = RayCell(node.state.ray);
        const int dir = node.state.ray % 4;
        const int type = run.cells[cell.y][cell.x].type;
        if (type == NoMirror)
        {
            add(run.next[RayIndex(cell, dir)], dir, node.state.lit, node.cost + 1, node.firstFlip);
            continue;
        }
        for (int choice : {type, 1 - type})
        {
            const bool flip = choice != type;
            const int outgoing = Reflected[choice][dir];
            const Point first = flip && !OnBoard(node.firstFlip) ? cell : node.firstFlip;
            add(run.next[RayIndex(cell, outgoing)], outgoing, node.state.lit,
                node.cost + 1 + (flip ? 32 : 0), first);
        }
    }
    return std::nullopt;
}

void LoadBoard(Relay& run, std::size_t index)
{
    run = Relay{};
    run.board = index;
    LightMask bit = 1;
    for (int y = 0; y < Rows; ++y)
    {
        for (int x = 0; x < Columns; ++x)
        {
            const char tile = Boards[index][y][x];
            if (tile == 'S')
                run.source = {x, y};
            else if (tile == 'T')
            {
                run.lights[CellIndex({x, y})] = bit;
                run.allLights |= bit;
                bit <<= 1;
            }
            else if (tile == '/' || tile == '\\')
            {
                auto& mirror = run.cells[y][x];
                mirror.type = tile == '/' ? Slash : Backslash;
                mirror.angle = MirrorAngle(mirror.type);
            }
        }
    }
    for (int y = 0; y < Rows; ++y)
        for (int x = 0; x < Columns; ++x)
            for (int d = Up; d <= Left; ++d)
                run.next[RayIndex({x, y}, d)] = ScanImpact(run, {x, y}, d);
    run.phase = Phase::Ready;
}

void SetNextImpact(Relay& run, Point cell)
{
    auto& pulse = run.pulse;
    pulse.impact = run.next[RayIndex(cell, pulse.direction)];
    const auto& last = pulse.nodes.back();
    const Pixel point = pulse.impact.point;
    const double length = std::abs(point.x - last.point.x) + std::abs(point.y - last.point.y);
    pulse.nodes.push_back({point, last.distance + length});
    if (pulse.nodes.size() > TrailLimit)
        pulse.nodes.pop_front();
}

void Fire(Relay& run)
{
    run.mouseBoost = false;
    run.spaceHeld = 0;
    run.pulse = Pulse{};
    run.pulse.nodes.push_back({Center(run.source), 0});
    SetNextImpact(run, run.source);
    run.bursts.clear();
    run.distance = 0;
    run.resultAge = 0;
    run.phase = Phase::Traveling;
}

bool CanEdit(const Relay& run)
{
    return run.phase != Phase::Won;
}

void ToggleHint(Relay& run)
{
    if (!CanEdit(run))
        return;
    if (run.hint.mode != HintMode::Off)
    {
        run.hint = {};
        return;
    }
    const bool moving = run.phase == Phase::Traveling;
    auto plan = moving
        ? FindPlan(run, run.pulse.impact, run.pulse.direction, run.lit)
        : FindPlan(run, run.next[RayIndex(run.source, Right)], Right, run.lit);
    const bool restart = moving && !plan;
    if (restart)
        plan = FindPlan(run, run.next[RayIndex(run.source, Right)], Right, run.lit);

    if (!plan)
        run.hint.mode = HintMode::Replay;
    else if (OnBoard(*plan))
        run.hint = {HintMode::Mirror, *plan, 0, restart};
    else if (restart)
        run.hint.mode = HintMode::Replay;
    else
        run.hint.mode = HintMode::Aligned;
}

void ReplayPulse(Relay& run)
{
    run.hint = {};
    Fire(run);
}

void FlipMirror(Relay& run, Point cell)
{
    if (!CanEdit(run) || !OnBoard(cell))
        return;
    if (run.hint.mode != HintMode::Off &&
        (run.hint.mode != HintMode::Mirror || !(run.hint.mirror == cell)))
        return;
    auto& mirror = run.cells[cell.y][cell.x];
    if (mirror.type == NoMirror)
        return;
    const bool restart = run.hint.restart;
    run.hint = {};
    mirror.startAngle = mirror.angle;
    mirror.type = mirror.type == Slash ? Backslash : Slash;
    mirror.turnLeft = MirrorTurnTime;
    if (restart)
        ReplayPulse(run);
    else if (run.phase == Phase::Traveling)
        run.pulse.visited = {};  // The old loop may now have an exit.
    else if (run.phase == Phase::Missed)
    {
        run.phase = Phase::Ready;
        run.pulse.nodes.clear();
        run.bursts.clear();
    }
}

void HandleImpact(Relay& run)
{
    auto& pulse = run.pulse;
    const Point cell = pulse.impact.cell;
    const int incoming = pulse.direction;
    if (!OnBoard(cell))
    {
        pulse.end = End::Boundary;
        run.phase = Phase::Missed;
        return;
    }
    if (cell == run.source)
    {
        pulse.end = End::Emitter;
        run.phase = Phase::Missed;
        return;
    }

    const LightMask newLight = run.lights[CellIndex(cell)] & ~run.lit;
    if (newLight)
    {
        run.lit |= newLight;
        pulse.visited = {};
        if (run.lit == run.allLights)
        {
            run.phase = Phase::Won;
            run.resultAge = 0;
            return;
        }
    }
    auto& visited = pulse.visited[cell.y][cell.x][incoming];
    if (visited)
    {
        pulse.end = End::Loop;
        run.phase = Phase::Missed;
        return;
    }
    visited = true;

    auto& mirror = run.cells[cell.y][cell.x];
    if (mirror.type != NoMirror)
    {
        mirror.angle = MirrorAngle(mirror.type);
        mirror.turnLeft = 0;
        pulse.direction = Reflected[mirror.type][incoming];
        if (FindPlan(run, run.next[RayIndex(cell, pulse.direction)], pulse.direction, run.lit))
            run.bursts.push_back({pulse.impact.point, pulse.direction});
    }
    SetNextImpact(run, cell);
}

void Update(Relay& run, double seconds, double speed)
{
    if (run.hint.mode != HintMode::Off)
    {
        run.hint.age += seconds;
        return;
    }
    for (auto& row : run.cells)
    {
        for (auto& mirror : row)
        {
            if (mirror.turnLeft <= 0)
                continue;
            mirror.turnLeft = std::max(0.0, mirror.turnLeft - seconds);
            const double progress = 1 - mirror.turnLeft / MirrorTurnTime;
            const double eased = progress * progress * (3 - 2 * progress);
            mirror.angle = mirror.startAngle + (MirrorAngle(mirror.type) - mirror.startAngle) * eased;
        }
    }

    const double destination = run.distance + seconds * speed;
    double remaining = seconds;
    while (run.phase == Phase::Traveling && run.pulse.nodes.back().distance <= destination)
    {
        const double impactDistance = run.pulse.nodes.back().distance;
        const double untilImpact = (impactDistance - run.distance) / speed;
        for (auto& burst : run.bursts)
            burst.age += untilImpact;
        remaining = std::max(0.0, remaining - untilImpact);
        run.distance = impactDistance;
        HandleImpact(run);
    }
    for (auto& burst : run.bursts)
        burst.age += remaining;
    std::erase_if(run.bursts, [](const Burst& burst) { return burst.age >= BurstTime; });

    if (run.phase == Phase::Traveling)
        run.distance = destination;
    else if (run.phase == Phase::Missed || run.phase == Phase::Won)
        run.resultAge += remaining;
}

Point MirrorAt(Point cursor)
{
    const Point cell{(cursor.x - GridX + Pitch / 2) / Pitch,
                     (cursor.y - GridY + Pitch / 2) / Pitch};
    if (OnBoard(cell))
    {
        const Pixel center = Center(cell);
        if (std::abs(center.x - cursor.x) <= 21 && std::abs(center.y - cursor.y) <= 21)
            return cell;
    }
    return {-1, -1};
}

void Font(int size, COLORREF color, int weight)
{
    settextstyle(-size, 0, _T("Microsoft YaHei"), 0, 0, weight, false, false, false,
                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                 ANTIALIASED_QUALITY, DEFAULT_PITCH);
    settextcolor(color);
}

void Text(int x, int y, int size, COLORREF color, LPCTSTR value, int weight = FW_NORMAL)
{
    Font(size, color, weight);
    outtextxy(x, y, value);
}

void CenterText(Rect box, int size, COLORREF color, LPCTSTR value, int weight = FW_NORMAL)
{
    Font(size, color, weight);
    outtextxy((box.left + box.right - textwidth(value)) / 2,
              (box.top + box.bottom - textheight(value)) / 2, value);
}

void Fill(Rect box, COLORREF color, int radius = 0)
{
    setfillcolor(color);
    if (radius > 0)
        solidroundrect(box.left, box.top, box.right, box.bottom, radius, radius);
    else
        solidrectangle(box.left, box.top, box.right, box.bottom);
}

void Outline(Rect box, COLORREF color, int radius)
{
    setlinecolor(color);
    setlinestyle(PS_SOLID, 1);
    roundrect(box.left, box.top, box.right, box.bottom, radius, radius);
}

void Line(Pixel from, Pixel to, COLORREF color, int width = 1)
{
    setlinecolor(color);
    setlinestyle(PS_SOLID, width);
    line(static_cast<int>(std::lround(from.x)), static_cast<int>(std::lround(from.y)),
         static_cast<int>(std::lround(to.x)), static_cast<int>(std::lround(to.y)));
}

void Dot(Pixel center, int radius, COLORREF color)
{
    setfillcolor(color);
    solidcircle(static_cast<int>(std::lround(center.x)), static_cast<int>(std::lround(center.y)), radius);
}

void Ring(Pixel center, int radius, COLORREF color)
{
    setlinecolor(color);
    setlinestyle(PS_SOLID, 1);
    circle(static_cast<int>(std::lround(center.x)), static_cast<int>(std::lround(center.y)), radius);
}

COLORREF Mix(COLORREF base, COLORREF light, double amount)
{
    const auto channel = [amount](int from, int to) {
        return static_cast<int>(std::lround(from + (to - from) * amount));
    };
    return RGB(channel(GetRValue(base), GetRValue(light)),
               channel(GetGValue(base), GetGValue(light)),
               channel(GetBValue(base), GetBValue(light)));
}

void DrawButton(Rect box, Point cursor, LPCTSTR label, bool enabled = true, bool primary = false)
{
    const bool hover = enabled && box.Contains(cursor);
    if (primary && enabled)
    {
        Fill(box, hover ? RGB(208, 254, 237) : Accent, 14);
        CenterText(box, 17, RGB(16, 30, 26), label, FW_BOLD);
    }
    else
    {
        Fill(box, hover ? RGB(30, 65, 76) : Panel, 14);
        Outline(box, hover ? Muted : Border, 14);
        CenterText(box, 16, enabled ? TextColor : Muted, label);
    }
}

void DrawGrid()
{
    Fill(BoardFrame, Panel, 24);
    Outline(BoardFrame, Border, 24);
    const double right = Center({Columns - 1, 0}).x;
    const double bottom = Center({0, Rows - 1}).y;

    for (int x = 0; x < Columns; ++x)
    {
        const double px = Center({x, 0}).x;
        Line({px, GridY - 14.0}, {px, bottom + 14}, GridLine);
    }
    for (int y = 0; y < Rows; ++y)
    {
        const double py = Center({0, y}).y;
        Line({GridX - 14.0, py}, {right + 14, py}, GridLine);
        for (int x = 0; x < Columns; ++x)
            Dot(Center({x, y}), 2, GridDot);
    }
}

void DrawTerminals(const Relay& run, double time)
{
    const Pixel source = Center(run.source);
    Dot(source, 19, Panel);
    Ring(source, 19, Border);
    Dot(source, 14, RGB(45, 72, 64));
    const int sx = static_cast<int>(source.x);
    const int sy = static_cast<int>(source.y);
    POINT arrow[] = {{sx - 4, sy - 7}, {sx + 7, sy}, {sx - 4, sy + 7}};
    setfillcolor(Accent);
    solidpolygon(arrow, 3);

    for (int y = 0; y < Rows; ++y)
    {
        for (int x = 0; x < Columns; ++x)
        {
            const LightMask bit = run.lights[CellIndex({x, y})];
            if (!bit)
                continue;
            const bool lit = (run.lit & bit) != 0;
            const Pixel lamp = Center({x, y});
            const int lx = static_cast<int>(lamp.x);
            const int ly = static_cast<int>(lamp.y);
            if (lit)
            {
                const double wave = 0.5 + 0.5 * std::sin(4 * time + x + y);
                Ring(lamp, 21, Mix(Panel, Accent, 0.22 + 0.28 * wave));
                Ring(lamp, 23, Mix(Panel, Accent, 0.08 + 0.12 * wave));
            }
            Dot(lamp, 19, lit ? RGB(28, 54, 46) : Panel);
            Ring(lamp, 19, lit ? RGB(96, 162, 142) : Border);
            setfillcolor(lit ? Accent : Muted);
            POINT tower[] = {{lx - 7, ly + 11}, {lx + 7, ly + 11},
                             {lx + 4, ly - 4}, {lx - 4, ly - 4}};
            solidpolygon(tower, 4);
            Fill({lx - 6, ly - 9, lx + 6, ly - 3}, lit ? TextColor : RGB(105, 117, 113));
            Line({lamp.x - 7, lamp.y - 10}, {lamp.x, lamp.y - 14}, lit ? Accent : Muted, 2);
            Line({lamp.x, lamp.y - 14}, {lamp.x + 7, lamp.y - 10}, lit ? Accent : Muted, 2);
            Fill({lx - 4, ly + 1, lx + 4, ly + 3}, lit ? RGB(72, 157, 137) : RGB(65, 103, 116));
            if (lit)
            {
                Line({lamp.x - 15, lamp.y - 8}, {lamp.x - 9, lamp.y - 7}, Accent);
                Line({lamp.x + 9, lamp.y - 7}, {lamp.x + 15, lamp.y - 8}, Accent);
            }
        }
    }
}

void DrawMirrorBases(const Relay& run, Point hovered)
{
    for (int y = 0; y < Rows; ++y)
    {
        for (int x = 0; x < Columns; ++x)
        {
            if (run.cells[y][x].type == NoMirror)
                continue;
            const Pixel center = Center({x, y});
            const bool hover = hovered == Point{x, y};
            Dot(center, 18, hover ? RGB(47, 82, 92) : RGB(22, 48, 59));
            Ring(center, 18, hover ? Muted : Border);
        }
    }
}

void DrawMirrorFaces(const Relay& run)
{
    for (int y = 0; y < Rows; ++y)
    {
        for (int x = 0; x < Columns; ++x)
        {
            const auto& mirror = run.cells[y][x];
            if (mirror.type == NoMirror)
                continue;

            const Pixel center = Center({x, y});
            const double dx = std::cos(mirror.angle) * 14;
            const double dy = std::sin(mirror.angle) * 14;
            const Pixel a{center.x - dx, center.y - dy};
            const Pixel b{center.x + dx, center.y + dy};
            Line(a, b, RGB(89, 132, 144), 6);
            Line(a, b, RGB(226, 244, 247), 2);
        }
    }
}

Pixel OnSegment(const BeamNode& from, const BeamNode& to, double distance)
{
    const double progress = (distance - from.distance) / (to.distance - from.distance);
    return {from.point.x + (to.point.x - from.point.x) * progress,
            from.point.y + (to.point.y - from.point.y) * progress};
}

void DrawBeamTrail(const Relay& run)
{
    if (run.pulse.nodes.empty())
        return;

    const auto& nodes = run.pulse.nodes;
    const bool moving = run.phase == Phase::Traveling;
    const double tail = std::max(0.0, run.distance - (Boosting(run) ? 175.0 : 119.0));
    const COLORREF trail = run.phase == Phase::Missed ? RGB(88, 123, 126) : RGB(99, 193, 168);

    for (std::size_t i = 1; i < nodes.size() && nodes[i - 1].distance < run.distance; ++i)
    {
        const auto& from = nodes[i - 1];
        const auto& to = nodes[i];
        const double distance = std::min(run.distance, to.distance);
        const Pixel end = OnSegment(from, to, distance);
        Line(from.point, end, Mix(Panel, trail, 0.35), 6);
        Line(from.point, end, trail, 2);
        if (moving && distance > tail)
        {
            const Pixel start = OnSegment(from, to, std::max(tail, from.distance));
            Line(start, end, RGB(53, 99, 86), 8);
            Line(start, end, Accent, 2);
            if (Boosting(run))
                Line(start, end, RGB(224, 255, 247));
        }
    }
}

void DrawPulse(const Relay& run)
{
    if (run.pulse.nodes.empty())
        return;

    const auto& nodes = run.pulse.nodes;
    if (run.phase == Phase::Traveling)
    {
        const Pixel head = OnSegment(nodes[nodes.size() - 2], nodes.back(), run.distance);
        Dot(head, 7, RGB(48, 92, 81));
        Dot(head, 4, Accent);
        Dot(head, 2, RGB(250, 255, 253));
    }
    else if (run.phase == Phase::Missed && run.resultAge < 0.28)
    {
        const int radius = 2 + static_cast<int>(4 * (1 - run.resultAge / 0.28));
        Dot(nodes.back().point, radius, Mix(Panel, Muted, 1 - run.resultAge / 0.28));
    }
}

void DrawBursts(const Relay& run)
{
    for (const auto& burst : run.bursts)
    {
        const double progress = burst.age / BurstTime;
        const double fade = (1 - progress) * (1 - progress);
        const double expansion = 1 - fade;
        const double rotation = std::atan2(DY[burst.direction], DX[burst.direction]);
        Ring(burst.point, 5 + static_cast<int>(17 * expansion), Mix(Panel, Accent, 0.55 * fade));
        for (int i = 0; i < 12; ++i)
        {
            const double angle = rotation + (2 * Pi * i) / 12;
            const double reach = (14 + (i * 11) % 21) * expansion;
            const Pixel spark{burst.point.x + std::cos(angle) * reach,
                              burst.point.y + std::sin(angle) * reach};
            const Pixel tail{spark.x - std::cos(angle) * 5 * fade,
                             spark.y - std::sin(angle) * 5 * fade};
            Line(tail, spark, Mix(Panel, Accent, fade), 2);
            Dot(spark, fade > 0.6 ? 2 : 1, Mix(Panel, TextColor, fade));
        }
    }
}

LPCTSTR Status(const Relay& run)
{
    if (run.hint.mode != HintMode::Off)
        return _T("已暂停");
    switch (run.phase)
    {
    case Phase::Ready: return _T("调整光路");
    case Phase::Traveling: return Boosting(run) ? _T("光束加速中  ×2.5") : _T("光束传播中");
    case Phase::Won: return _T("全部灯塔已点亮");
    case Phase::Missed:
        switch (run.pulse.end)
        {
        case End::Emitter: return _T("光束返回发射端");
        case End::Loop: return _T("光束进入闭合回路");
        default: return _T("光束离开棋盘");
        }
    }
    return _T("");
}

LPCTSTR ActionLabel(const Relay& run)
{
    if (run.hint.mode == HintMode::Replay)
        return _T("重新发射  Space");
    if (run.hint.mode != HintMode::Off)
        return _T("继续  Space");
    switch (run.phase)
    {
    case Phase::Ready: return _T("发射光束  Space");
    case Phase::Traveling: return _T("");
    case Phase::Missed: return _T("再次发射  Space");
    case Phase::Won:
        return run.board + 1 == Boards.size() ? _T("返回选关") : _T("下一关  Space");
    }
    return _T("");
}

void DrawHint(const Hint& hint)
{
    if (hint.mode != HintMode::Mirror)
        return;
    const Pixel p = Center(hint.mirror);
    const double glow = 0.55 + 0.45 * std::cos(hint.age * 4 * Pi);
    for (int radius = 20; radius <= 24; ++radius)
        Ring(p, radius, Mix(Panel, HintColor, glow * (25 - radius) / 5));
    for (int i = 0; i < 4; ++i)
    {
        const double angle = Pi / 4 + i * Pi / 2;
        const double x = std::cos(angle);
        const double y = std::sin(angle);
        Line({p.x + x * 24, p.y + y * 24}, {p.x + x * 29, p.y + y * 29},
             Mix(Panel, HintColor, glow), 2);
    }
}

void DrawVictory(const Relay& run)
{
    const double age = run.resultAge;
    for (int y = 0; y < Rows; ++y)
    {
        for (int x = 0; x < Columns; ++x)
        {
            if (!run.lights[CellIndex({x, y})])
                continue;
            const Pixel lamp = Center({x, y});
            const double t = (age - 0.04 * ((x + y) % 5)) / 1.35;
            if (t < 0 || t >= 1)
                continue;
            const double fade = (1 - t) * (1 - t);
            const double travel = 1 - fade;
            Ring(lamp, 18 + static_cast<int>(travel * 42), Mix(Panel, Accent, fade * 0.8));
            for (int i = 0; i < 12; ++i)
            {
                const double angle = i * Pi / 6 + 0.15 * (x + y);
                const double reach = 16 + travel * (28 + (i * 17) % 46);
                const Pixel spark{lamp.x + std::cos(angle) * reach,
                                  lamp.y + std::sin(angle) * reach};
                if (BoardFrame.Contains({static_cast<int>(spark.x), static_cast<int>(spark.y)}))
                    Dot(spark, i % 3 == 0 ? 3 : 2, Mix(Panel, Accent, fade));
            }
        }
    }
    if (age >= 0.65)
    {
        const double t = std::min(1.0, (age - 0.65) / 0.6);
        const Rect card{289, 205 + static_cast<int>((1 - t) * 12), 611, 333};
        Fill(card, Background, 18);
        Outline(card, Mix(Border, Accent, t * 0.58), 18);
        CenterText({card.left, card.top + 9, card.right, 286}, 35,
                   Mix(Background, Accent, t), _T("通关成功"), FW_BOLD);
        CenterText({card.left, 289, card.right, 318}, 16, Muted, _T("灯塔已全部点亮"));
    }
}

void DrawBoostButton(const Relay& run, Point cursor, double time)
{
    const bool active = Boosting(run);
    const bool hover = BoostButton.Contains(cursor);
    const int x = (BoostButton.left + BoostButton.right) / 2;
    const int y = (BoostButton.top + BoostButton.bottom) / 2;
    const COLORREF ink = active ? RGB(6, 47, 45) : Accent;
    if (active)
    {
        const double glow = 0.5 + 0.25 * std::sin(time * 12);
        const Rect rim{BoostButton.left - 3, BoostButton.top - 3, BoostButton.right + 3, BoostButton.bottom + 3};
        Outline(rim, Mix(Panel, Accent, glow), 25);
    }
    Fill(BoostButton, active ? Accent : (hover ? RGB(27, 78, 82) : RGB(17, 56, 64)), 22);
    Outline(BoostButton, active || hover ? Accent : RGB(61, 132, 125), 22);
    POINT bolt[] = {{x + 2, y - 15}, {x - 11, y + 2}, {x - 2, y + 2},
                    {x - 6, y + 15}, {x + 11, y - 3}, {x + 2, y - 3}, {x + 7, y - 15}};
    setfillcolor(ink);
    solidpolygon(bolt, 7);
    if (active)
    {
        for (int side : {-1, 1})
        {
            const double end = x + side * (38 + 4 * std::sin(12 * time));
            Line({x + 20.0 * side, double(y)}, {end, double(y)}, ink, 2);
            Line({x + 23.0 * side, y - 6.0}, {end - 6 * side, y - 6.0}, ink);
            Line({x + 23.0 * side, y + 6.0}, {end - 6 * side, y + 6.0}, ink);
        }
    }
    CenterText({ActionButton.left, 671, ActionButton.right, 695}, 15,
               active ? Accent : Muted, _T("长按空格键加速"));
}

void DrawRelay(const Relay& run, Point cursor, double time)
{
    Text(45, 43, 32, TextColor, _T("反射接力"), FW_BOLD);
    Text(46, 89, 16, Muted, _T("点亮棋盘上的所有灯塔"));
    TCHAR level[32];
    _stprintf_s(level, _T("第 %02d 关"), static_cast<int>(run.board + 1));
    Text(620, 56, 18, TextColor, level, FW_BOLD);
    DrawButton(BackButton, cursor, _T("选关  Esc"));

    DrawGrid();
    DrawMirrorBases(run, CanEdit(run) ? MirrorAt(cursor) : Point{-1, -1});
    DrawBeamTrail(run);
    DrawMirrorFaces(run);
    DrawTerminals(run, time);
    DrawPulse(run);
    DrawBursts(run);
    DrawHint(run.hint);
    if (run.phase == Phase::Won)
        DrawVictory(run);

    TCHAR lights[32];
    _stprintf_s(lights, _T("灯塔  %d / %d"), std::popcount(run.lit), std::popcount(run.allLights));
    Text(481, 57, 18, Accent, lights);
    Line({44, 605}, {856, 605}, Border);
    Text(44, 626, 21, run.phase == Phase::Won ? Accent : TextColor, Status(run), FW_BOLD);
    LPCTSTR instructions = _T("点击镜面调整，空格发射");
    if (run.hint.mode == HintMode::Mirror)
        instructions = run.hint.restart ? _T("点击闪烁的镜面，翻转后重新发射") : _T("点击闪烁的镜面翻转并继续");
    else if (run.hint.mode == HintMode::Replay)
        instructions = _T("重新发射，继续点亮剩余灯塔");
    else if (run.hint.mode == HintMode::Aligned)
        instructions = run.phase == Phase::Traveling ? _T("当前光路已对准，继续即可") : _T("当前光路已对准，可以发射");
    else if (run.phase == Phase::Traveling)
        instructions = _T("光束抵达前，点击镜面翻转");
    else if (run.phase == Phase::Won)
        instructions = run.resultAge >= VictoryTime ? _T("按空格继续") : _T("");
    else if (run.phase == Phase::Missed)
        instructions = _T("已亮灯塔保留，调整光路后再发射");
    Text(44, 657, 15, Muted, instructions);
    DrawButton(HintButton, cursor, run.hint.mode == HintMode::Off ? _T("提示  H") : _T("关闭提示"), CanEdit(run));
    DrawButton(ResetButton, cursor, _T("重置  R"));
    if (CanBoost(run))
        DrawBoostButton(run, cursor, time);
    else
        DrawButton(ActionButton, cursor, ActionLabel(run), run.phase != Phase::Won || run.resultAge >= VictoryTime, true);
}

constexpr int Width = 900;
constexpr int Height = 720;
constexpr int CardsPerRow = 5;
enum class Screen { Home, Clearing, Select, BeforeLevel, Playing };

struct Game {
    Screen screen = Screen::Home;
    Relay run;
    std::array<bool, Boards.size()> completed{};
    std::size_t selected = 0;
    double time = 0;
    double transition = 0;
    bool finished = false;
};

Rect LevelCard(std::size_t index)
{
    const int left = 148 + static_cast<int>(index % CardsPerRow) * 124;
    const int top = 156 + static_cast<int>(index / CardsPerRow) * 124;
    return {left, top, left + 108, top + 108};
}

double Smooth(double t)
{
    t = std::clamp(t, 0.0, 1.0);
    return t * t * (3 - 2 * t);
}

// A seamless cloud texture is generated once. Two layers drift independently.
class Mist {
    static constexpr int Size = 512;
    std::vector<float> density = std::vector<float>(Size * Size);

    static double Noise(int x, int y, int period)
    {
        std::uint32_t seed = (x % period) * 1381u + (y % period) * 9137u + period * 511u;
        seed ^= seed >> 16;
        seed *= 0x7feb352du;
        seed ^= seed >> 15;
        seed *= 0x846ca68bu;
        seed ^= seed >> 16;
        return seed / 4294967295.0;
    }

    static double Octave(double x, double y, int period)
    {
        const int ix = static_cast<int>(x);
        const int iy = static_cast<int>(y);
        const double u = Smooth(x - ix);
        const double v = Smooth(y - iy);
        const double a = std::lerp(Noise(ix, iy, period), Noise(ix + 1, iy, period), u);
        const double b = std::lerp(Noise(ix, iy + 1, period), Noise(ix + 1, iy + 1, period), u);
        return std::lerp(a, b, v);
    }

    double Sample(double x, double y) const
    {
        const int ix = static_cast<int>(std::floor(x));
        const int iy = static_cast<int>(std::floor(y));
        const auto at = [&](int col, int row) {
            return density[(row & (Size - 1)) * Size + (col & (Size - 1))];
        };
        const double a = std::lerp(at(ix, iy), at(ix + 1, iy), x - ix);
        const double b = std::lerp(at(ix, iy + 1), at(ix + 1, iy + 1), x - ix);
        return std::lerp(a, b, y - iy);
    }

public:
    Mist()
    {
        for (int y = 0; y < Size; ++y)
        {
            for (int x = 0; x < Size; ++x)
            {
                double value = 0;
                double strength = 0.48;
                for (int period = 4; period <= 256; period *= 2)
                {
                    value += strength * Octave(x * period / double(Size), y * period / double(Size), period);
                    strength *= 0.55;
                }
                density[y * Size + x] = static_cast<float>(value);
            }
        }
    }

    void Draw(double time, double opening, bool home) const
    {
        // Sample at quarter resolution and interpolate, keeping the animation inexpensive.
        constexpr int Step = 4;
        constexpr int Stride = Width / Step + 1;
        std::array<float, Stride * (Height / Step + 1)> fog{};
        const double split = Smooth(opening);
        for (int y = 0; y <= Height; y += Step)
        {
            for (int x = 0; x <= Width; x += Step)
            {
                const double u = (x - 450) / 450.0;
                const double v = (y - 360) / 360.0;
                const double drift = u * 145 * split;
                const double low = Sample(x * 0.38 - time * 5 - drift, y * 0.62 + time * 2.5);
                const double high = Sample(x * 0.72 + time * 7 - drift, y * 1.12 + time * 3 + low * 62);
                const double volume = Smooth((low * 0.65 + high * 0.35 - 0.27) * 2.05);
                const double rim = std::min(1.0, 0.95 * u * u + 0.66 * v * v);
                const double clear = Smooth((std::abs(u) + volume * 0.46 + 0.12 - split * 1.72) * 3.5);
                const double haze = home ? clear * (0.13 + 0.68 * rim) : 0;
                fog[(y / Step) * Stride + x / Step] = static_cast<float>(
                    0.045 + 0.075 * (1 - v) + (0.11 * rim + haze) * volume);
            }
        }
        GdiFlush();
        DWORD* pixels = GetImageBuffer();
        for (int y = 0; y < Height; ++y)
        {
            const float* row = fog.data() + (y / Step) * Stride;
            const float fy = (y % Step) / float(Step);
            for (int x = 0; x < Width; x += Step)
            {
                const int i = x / Step;
                const float a = row[i] + (row[i + Stride] - row[i]) * fy;
                const float b = row[i + 1] + (row[i + Stride + 1] - row[i + 1]) * fy;
                for (int j = 0; j < Step; ++j)
                {
                    const float f = a + (b - a) * (j / float(Step));
                    const int red = 4 + static_cast<int>(130 * f * f);
                    const int green = 15 + static_cast<int>(139 * f);
                    const int blue = 26 + static_cast<int>(133 * f);
                    *pixels++ = (red << 16) | (green << 8) | blue;
                }
            }
        }
    }
};

void DrawGlint(Pixel p, int r, COLORREF color)
{
    Line({p.x - r, p.y}, {p.x + r, p.y}, color);
    Line({p.x, p.y - r}, {p.x, p.y + r}, color);
    Dot(p, 1, color);
}

void DrawStars(double time, Screen screen)
{
    for (int i = 0; i < 61; ++i)
    {
        const double x = 14 + (i * 173 + i * i * 97) % 876;
        const double y = 15 + (i * 277 + i * i * 5) % 686 + std::sin(i + time * 0.7) * 5;
        if (screen == Screen::Playing && x > 38 && x < 862)
            continue;
        if (screen == Screen::BeforeLevel && x > 280 && x < 620 && y > 240 && y < 490)
            continue;
        const double flicker = 0.35 + 0.26 * std::sin(i * 13 + time * 1.4);
        const COLORREF tint = Mix(RGB(25, 65, 79), Accent, flicker);
        if (i % 9 == 0)
            DrawGlint({x, y}, 3, tint);
        else
            Dot({x, y}, 1, tint);
    }
}

// Decorative board behind the title. It never uses a playable level.
void DrawGhostBoard(double time, double fade)
{
    GdiFlush();
    const DWORD* pixels = GetImageBuffer();
    const auto tint = [&](int x, int y, double alpha) {
        const DWORD rgb = pixels[y * Width + x];
        const auto under = RGB((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
        return Mix(under, RGB(178, 230, 223), alpha * fade);
    };
    for (int x = 30; x < Width; x += 60)
    {
        for (int y = 30; y < Height; y += 60)
        {
            const double edge = Smooth((std::abs(x - 450) + std::abs(y - 340) * 0.53 - 110) / 220.0);
            if (edge <= 0)
                continue;
            const COLORREF tone = tint(x, y, 0.09 * edge);
            Line({x - 28.0, double(y)}, {x + 28.0, double(y)}, tone);
            Line({double(x), y - 28.0}, {double(x), y + 28.0}, tone);
            Dot({double(x), double(y)}, 2, tint(x, y, 0.18 * edge));
        }
    }
    constexpr Point glass[] = {{90,150}, {210,150}, {210,270}, {90,450}, {270,570},
                               {630,150}, {750,270}, {810,450}, {630,510}, {750,570}};
    for (const auto [x,y] : glass)
    {
        const int dy = (x + y) % 120 ? 12 : -12;
        const double alpha = 0.22 + 0.07 * std::sin(x + time * 0.85);
        Ring({double(x), double(y)}, 23, tint(x, y, alpha * 0.55));
        Line({x - 12.0, double(y - dy)}, {x + 12.0, double(y + dy)}, tint(x, y, alpha), 4);
    }
}

void DrawBeacon(double time)
{
    const double bob = 3.0 * std::sin(time * 1.6);
    const int y = 198 + static_cast<int>(std::lround(bob));
    const double sweep = std::sin(time * 1.3) * 0.25;
    GdiFlush();
    DWORD* pixels = GetImageBuffer();
    for (int side : {-1, 1})
    {
        for (int i = 128; i >= 13; --i)
        {
            const int x = 450 + side * i;
            const double center = y + side * i * sweep;
            const double radius = 2 + i * 0.14;
            for (int row = static_cast<int>(std::ceil(center - radius)); row <= center + radius; ++row)
            {
                DWORD& pixel = pixels[row * Width + x];
                const double alpha = 0.78 * (1 - Smooth(i / 128.0)) *
                    (1 - Smooth(std::abs(row - center) / radius));
                const COLORREF rgb = Mix(RGB((pixel >> 16) & 255, (pixel >> 8) & 255, pixel & 255), Accent, alpha);
                pixel = RGB(GetBValue(rgb), GetGValue(rgb), GetRValue(rgb));
            }
        }
    }
    for (int r = 30; r > 0; --r)
        Dot({450, double(y)}, r, Mix(RGB(12, 46, 57), Accent, std::pow(1.0 - r / 31.0, 2)));
    setfillcolor(TextColor);
    POINT tower[] = {{441, y + 11}, {459, y + 11}, {466, y + 58}, {434, y + 58}};
    solidpolygon(tower, 4);
    setfillcolor(RGB(78, 172, 158));
    POINT stripe[] = {{438, y + 30}, {460, y + 20}, {462, y + 32}, {436, y + 43}};
    solidpolygon(stripe, 4);
    Fill({434, y + 7, 466, y + 12}, Accent, 4);
    Fill({440, y - 7, 460, y + 6}, TextColor, 4);
    setfillcolor(Accent);
    POINT roof[] = {{435, y - 9}, {450, y - 22}, {465, y - 9}};
    solidpolygon(roof, 3);
    DrawGlint({450, y - 28.0}, 4, TextColor);
    for (int row = 0; row < 3; ++row)
    {
        const int span = 48 - row * 11;
        for (int i = -span; i < span; ++i)
        {
            const double wave = y + 60 + row * 7 + 1.6 * std::sin(i * 0.14 + row - 2 * time);
            Dot({450.0 + i, wave}, 1, Mix(Panel, Accent, 0.82 - row * 0.22));
        }
    }
}

void DrawPrimary(Rect box, Point cursor, LPCTSTR label)
{
    const bool over = box.Contains(cursor);
    if (over)
        Outline({box.left - 5, box.top - 5, box.right + 5, box.bottom + 5}, RGB(98, 183, 165), 56);
    Fill(box, over ? RGB(194, 255, 232) : Accent, 48);
    CenterText(box, 21, RGB(7, 40, 42), label, FW_BOLD);
}

void DrawHome(const Game& game, Point cursor)
{
    DrawBeacon(game.time);
    CenterText({0, 291, Width, 377}, 72, TextColor, _T("反射接力"), FW_BOLD);
    CenterText({0, 386, Width, 424}, 19, RGB(192, 229, 225), _T("转动镜面，让光穿过每一座灯塔"));
    DrawPrimary(HomeButton, cursor, _T("开始游戏"));
}

void DrawSelection(const Game& game, Point cursor)
{
    DrawButton(BackButton, cursor, _T("首页  Esc"));
    Text(148, 51, 35, TextColor, _T("选择关卡"), FW_BOLD);
    TCHAR progress[48];
    const int done = static_cast<int>(std::count(game.completed.begin(), game.completed.end(), true));
    _stprintf_s(progress, _T("本次已通关   %d / %d"), done, static_cast<int>(Boards.size()));
    Text(151, 105, 16, Muted, progress);
    for (std::size_t i = 0; i < Boards.size(); ++i)
    {
        Rect card = LevelCard(i);
        const bool active = card.Contains(cursor);
        const bool won = game.completed[i];
        if (active)
        {
            card.top -= 4;
            card.bottom -= 4;
        }
        const COLORREF rim = active ? Accent : (won ? RGB(68, 159, 139) : RGB(54, 95, 107));
        Fill(card, active ? RGB(28, 84, 88) : (won ? RGB(13, 57, 59) : RGB(14, 41, 54)), 28);
        Outline(card, rim, 28);
        TCHAR number[8];
        _stprintf_s(number, _T("%02d"), static_cast<int>(i + 1));
        CenterText(card, 34, won || active ? Accent : TextColor, number, FW_BOLD);
        if (won)
        {
            const double x = card.right - 18;
            const double y = card.top + 18;
            Line({x - 5, y}, {x - 1, y + 4}, Accent, 2);
            Line({x - 1, y + 4}, {x + 6, y - 4}, Accent, 2);
        }
    }
}

void DrawBeforeLevel(const Game& game, Point cursor)
{
    DrawButton(BackButton, cursor, _T("选关  Esc"));
    TCHAR level[24];
    _stprintf_s(level, _T("第 %02d 关"), static_cast<int>(game.selected + 1));
    CenterText({0, 267, Width, 348}, 54, TextColor, level, FW_BOLD);
    CenterText({0, 348, Width, 382}, 17, Muted, _T("开始后光束立即出发，可随时翻转镜面"));
    DrawPrimary(StartButton, cursor, _T("开始"));
}


void DrawGame(const Game& game, Point cursor, const Mist& mist)
{
    setbkmode(TRANSPARENT);
    const bool home = game.screen == Screen::Home;
    const bool clearing = game.screen == Screen::Clearing;
    const double opening = clearing ? game.transition / ClearTime : 0;
    mist.Draw(game.time, opening, home || clearing);
    DrawStars(game.time, game.screen);
    if (home || clearing)
        DrawGhostBoard(game.time, 1 - Smooth(opening * 1.6));
    if (home)
        DrawHome(game, cursor);
    else if (game.screen == Screen::Select || (clearing && opening >= 0.68))
        DrawSelection(game, cursor);
    else if (game.screen == Screen::BeforeLevel)
        DrawBeforeLevel(game, cursor);
    else if (game.screen == Screen::Playing)
        DrawRelay(game.run, cursor, game.time);
    FlushBatchDraw();
}

void BeginLevel(Game& game)
{
    LoadBoard(game.run, game.selected);
    Fire(game.run);
    game.screen = Screen::Playing;
}

void Activate(Game& game)
{
    auto& run = game.run;
    switch (game.screen)
    {
    case Screen::Home:
        game.transition = 0;
        game.screen = Screen::Clearing;
        break;
    case Screen::Clearing:
    case Screen::Select:
        break;
    case Screen::BeforeLevel:
        BeginLevel(game);
        break;
    case Screen::Playing:
        if (run.hint.mode == HintMode::Replay)
            ReplayPulse(run);
        else if (run.hint.mode != HintMode::Off)
            run.hint = {};
        else if (run.phase == Phase::Won)
        {
            if (run.resultAge < VictoryTime)
                break;
            if (game.selected + 1 < Boards.size())
            {
                ++game.selected;
                game.screen = Screen::BeforeLevel;
            }
            else
                game.screen = Screen::Select;
        }
        else if (run.phase != Phase::Traveling)
            Fire(run);
        break;
    }
}

void Back(Game& game)
{
    switch (game.screen)
    {
    case Screen::Home:
        game.finished = true;
        break;
    case Screen::Clearing:
    case Screen::Select:
        game.screen = Screen::Home;
        break;
    case Screen::Playing:
    case Screen::BeforeLevel:
        game.screen = Screen::Select;
        break;
    }
}

void Click(Game& game, Point cursor)
{
    if (game.screen == Screen::Clearing)
    {
        if (game.transition < ClearTime * 0.68)
            return;
        game.screen = Screen::Select;
    }
    if (game.screen != Screen::Home && BackButton.Contains(cursor))
    {
        Back(game);
        return;
    }
    switch (game.screen)
    {
    case Screen::Home:
        if (HomeButton.Contains(cursor))
            Activate(game);
        break;
    case Screen::Select:
        for (std::size_t i = 0; i < Boards.size(); ++i)
        {
            if (LevelCard(i).Contains(cursor))
            {
                game.selected = i;
                game.screen = Screen::BeforeLevel;
                break;
            }
        }
        break;
    case Screen::BeforeLevel:
        if (StartButton.Contains(cursor))
            Activate(game);
        break;
    case Screen::Playing:
        if (ResetButton.Contains(cursor))
            BeginLevel(game);
        else if (HintButton.Contains(cursor))
            ToggleHint(game.run);
        else if (CanBoost(game.run) && BoostButton.Contains(cursor))
            game.run.mouseBoost = true;
        else if (!CanBoost(game.run) && ActionButton.Contains(cursor))
            Activate(game);
        else
            FlipMirror(game.run, MirrorAt(cursor));
        break;
    case Screen::Clearing:
        break;
    }
}

void KeyDown(Game& game, int key)
{
    if (key == VK_ESCAPE)
    {
        if (game.screen == Screen::Playing && game.run.hint.mode != HintMode::Off)
            game.run.hint = {};
        else
            Back(game);
    }
    else if (key == VK_SPACE || key == VK_RETURN)
        Activate(game);
    else if (game.screen == Screen::Playing)
    {
        if (key == 'H')
            ToggleHint(game.run);
        else if (key == 'R')
            BeginLevel(game);
    }
}

void Tick(Game& game, double seconds, bool spaceDown = false)
{
    if (game.screen == Screen::Playing)
    {
        auto& run = game.run;
        const double previousHold = run.spaceHeld;
        run.spaceHeld = spaceDown && CanBoost(run) ? std::min(HoldDelay, previousHold + seconds) : 0;
        // A frame can straddle the long-press threshold. Only accelerate its remaining time.
        const double normalTime = Boosting(run) && !run.mouseBoost ? HoldDelay - previousHold : 0;
        if (normalTime > 0)
            Update(run, normalTime, BeamSpeed);
        Update(run, std::max(0.0, seconds - normalTime), Boosting(run) ? BeamSpeed * BoostFactor : BeamSpeed);
        if (!CanBoost(run))
        {
            run.mouseBoost = false;
            run.spaceHeld = 0;
        }
        if (game.run.phase == Phase::Won)
            game.completed[game.selected] = true;
        if (game.run.hint.mode != HintMode::Off)
            return;
    }
    if (game.screen == Screen::Clearing)
    {
        game.transition += seconds;
        if (game.transition >= ClearTime)
            game.screen = Screen::Select;
    }
    game.time += seconds;
}

void AdvanceFrame(Game& game, double elapsed, bool active, bool spaceDown, bool mouseDown)
{
    if (!active || !mouseDown)
        game.run.mouseBoost = false;
    Tick(game, active ? std::min(elapsed, 0.05) : 0.0, active && spaceDown);
}

} // namespace

int main()
{
    initgraph(Width, Height);
    SetWindowText(GetHWnd(), _T("反射接力"));
    Game game;
    const Mist mist;
    using Clock = std::chrono::steady_clock;
    auto previous = Clock::now();
    Point cursor{-1, -1};
    flushmessage();
    BeginBatchDraw();
    while (!game.finished)
    {
        const auto now = Clock::now();
        const double elapsed = std::chrono::duration<double>(now - previous).count();
        previous = now;
        ExMessage message;
        while (peekmessage(&message))
        {
            if (message.message == WM_MOUSEMOVE || message.message == WM_LBUTTONDOWN)
                cursor = {message.x, message.y};
            if (message.message == WM_LBUTTONDOWN)
                Click(game, cursor);
            else if (message.message == WM_LBUTTONUP)
                game.run.mouseBoost = false;
            else if (message.message == WM_KEYDOWN && !message.prevdown)
                KeyDown(game, message.vkcode);
            if (game.finished)
                break;
        }
        if (game.finished)
            break;
        const bool active = GetForegroundWindow() == GetHWnd();
        const bool spaceDown = active && (GetAsyncKeyState(VK_SPACE) & 0x8000);
        const bool mouseDown = active && (GetAsyncKeyState(VK_LBUTTON) & 0x8000);
        AdvanceFrame(game, elapsed, active, spaceDown, mouseDown);
        DrawGame(game, cursor, mist);
        Sleep(active ? 12 : 70);
    }
    EndBatchDraw();
    closegraph();
    return 0;
}
