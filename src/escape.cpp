#include <algorithm>
#include <cmath>
#include <cstring>

// Map symbols: # wall, . floor, P runner, H hunter, K access key, E exit.
const int Rows = 17, Cols = 25, Capacity = Rows * Cols;
const char layouts[3][Rows][Cols + 1] = {
    {"#################", "#P....#.......K.#", "#.###.#.###.###.#",
     "#.....#...#.....#", "###.#####.#.###.#", "#...K.....#...#.#",
     "#.###.###.###.#.#", "#.....#.....#...#", "#.###.#.###.#.###",
     "#...#.....#....E#", "#.#.#####.#.###.#", "#.........H.....#",
     "#################"},
    {"#####################", "#P....#...K...#....E#", "#.###.#.###.#.#.###.#",
     "#...#.....#.#.....#.#", "#.#.#####.#.#####.#.#", "#.#...#...#...#.....#",
     "#.###.#.#####.#.###.#", "#...#.....K...#...#.#", "###.#.###.###.###.#.#",
     "#.....#.....#.....#.#", "#.#####.###.#.#####.#", "#...K...#...#.......#",
     "#.###.###.#####.###.#", "#.......#...H.......#", "#####################"},
    {"#########################", "#P....#.....#....K......#", "#.###.#.###.#.###.#####.#",
     "#...#.....#.....#.....#.#", "###.#####.#####.###.#.#.#", "#K..#.....#.....#...#...#",
     "#.#.#.###.#.###.#.#####.#", "#.#.....#...#...#.....#.#", "#.#####.#####.#####.#.#.#",
     "#.....#.....#...K...#...#", "#.###.#####.#.#####.###.#", "#...#.....#.....#.....#.#",
     "###.###.#.#####.#.###.#.#", "#...#...#...K...#...#..E#", "#.###.#####.###.###.###.#",
     "#.........H.............#", "#########################"}
};
const char* levels[] = {"The Laboratory", "The Research Facility", "The Security Core"};
const char* modes[] = {"Training Mode", "Security Breach", "Lockdown"};
enum Screen { Menu, Playing, Paused, Recovery, Cleared, Lost, Victory };
enum Behavior { Patrol, Chase, Search, Intercept };
struct Rules { float speed, reaction, search; int sight, lookAhead; };
const Rules settings[] = {{2.65f,.46f,2.5f,5,0},{3.35f,.29f,4,7,2},{4.05f,.15f,6,10,4}};
struct Cell { int x, y; };
bool operator==(Cell a, Cell b) { return a.x == b.x && a.y == b.y; }
bool operator!=(Cell a, Cell b) { return !(a == b); }
Cell add(Cell a, Cell b) { return {a.x+b.x,a.y+b.y}; }
const Cell steps[] = {{0,-1},{1,0},{0,1},{-1,0}};
const Cell none = {-1,-1};
struct Actor { Cell cell, next; float fraction; };
struct Route { Cell cells[Capacity]; int count; };
struct Session {
    char map[Rows][Cols+1];
    int level, difficulty, lives, score, keys, needed, waypoint, probe;
    float elapsed, levelTime, recovery, reaction, unseen, pickup;
    Cell spawn, nest, door, patrol[6], target, last, heading, buffered, held, flashCell;
    Actor runner, hunter;
    Behavior behavior;
    Screen screen;
    Route path;
    bool observed, debug;
} g;
bool openCell(Cell p) {
    return p.x>=0 && p.x<Cols && p.y>=0 && p.y<Rows &&
           g.map[p.y][p.x] && g.map[p.y][p.x]!='#';
}
// Backtrack through parent cells. Reverse once so index zero is the first step.
Route shortest(Cell start, Cell goal) {
    Route path{};
    if (!openCell(start) || !openCell(goal) || start==goal) return path;
    Cell queue[Capacity], parent[Rows][Cols];
    bool visited[Rows][Cols]{};
    int front=0, end=0;
    queue[end++]=start;
    visited[start.y][start.x]=true;
    while (front<end && !visited[goal.y][goal.x]) {
        Cell here=queue[front++];
        for (Cell delta: steps) {
            Cell next=add(here,delta);
            if (!openCell(next) || visited[next.y][next.x]) continue;
            visited[next.y][next.x]=true;
            parent[next.y][next.x]=here;
            queue[end++]=next;
        }
    }
    if (!visited[goal.y][goal.x]) return path;
    for (Cell p=goal; p!=start; p=parent[p.y][p.x]) path.cells[path.count++]=p;
    std::reverse(path.cells,path.cells+path.count);
    return path;
}
void resetActors() {
    g.runner={g.spawn,g.spawn,0};
    g.hunter={g.nest,g.nest,0};
    g.behavior=Patrol;
    g.waypoint=g.probe=0;
    g.target=g.patrol[0];
    g.last=none;
    g.heading=g.buffered=g.held={0,0};
    g.reaction=g.unseen=0;
    g.observed=false;
    g.path.count=0;
}
void loadLevel(int level) {
    g.level=level;
    g.keys=g.needed=0;
    g.levelTime=g.pickup=0;
    std::memcpy(g.map,layouts[level],sizeof g.map);
    for (int y=0;y<Rows;y++) for (int x=0;x<Cols;x++) {
        Cell p{x,y};
        switch (g.map[y][x]) {
            case 'P': g.spawn=p; break;
            case 'H': g.nest=p; break;
            case 'K': g.patrol[g.needed++]=p; break;
            case 'E': g.door=p; break;
        }
    }
    g.patrol[g.needed]=g.door;
    g.patrol[g.needed+1]=g.spawn;
    resetActors();
    g.screen=Playing;
}
void newRun(int difficulty) {
    g=Session{};
    g.lives=3;
    g.difficulty=difficulty;
    loadLevel(0);
}
// A sighting requires one unobstructed row or column.
bool visible(Cell from, Cell to, int range) {
    int dx=to.x-from.x, dy=to.y-from.y;
    if ((dx && dy) || std::abs(dx)+std::abs(dy)>range) return false;
    Cell direction{(dx>0)-(dx<0),(dy>0)-(dy<0)};
    while (from!=to) {
        from=add(from,direction);
        if (!openCell(from)) return false;
    }
    return true;
}
void observe() {
    Rules r=settings[g.difficulty];
    Cell here=g.hunter.cell, player=g.runner.cell;
    if (visible(here,player,r.sight)) {
        // Infer direction only from consecutive visible, aligned samples.
        if (!g.observed) g.heading={0,0};
        else if (player!=g.last) {
            int dx=player.x-g.last.x, dy=player.y-g.last.y;
            g.heading=(dx && dy) ? Cell{0,0} : Cell{(dx>0)-(dx<0),(dy>0)-(dy<0)};
        }
        g.observed=true;
        g.last=g.target=player;
        g.unseen=0;
        g.behavior=Chase;
        int direct=shortest(here,player).count;
        Cell prediction=player;
        for (int ahead=1;ahead<=r.lookAhead && g.heading!=Cell{0,0};ahead++) {
            prediction=add(prediction,g.heading);
            if (!openCell(prediction)) break;
            Route cut=shortest(here,prediction);
            if (cut.count && cut.count<direct+ahead) {
                g.target=prediction;
                g.behavior=Intercept;
            }
        }
    } else {
        if (g.observed) {
            g.behavior=Search;
            g.target=g.last;
            g.probe=0;
        }
        g.observed=false;
        if (g.behavior==Search && g.unseen>=r.search) g.behavior=Patrol;
    }
}
void chooseHunterStep() {
    Cell here=g.hunter.cell;
    if (g.behavior==Patrol) {
        if (here==g.patrol[g.waypoint]) g.waypoint=(g.waypoint+1)%(g.needed+2);
        g.target=g.patrol[g.waypoint];
    } else if (g.behavior==Search && here==g.target) {
        // Visit the junction again between probes into its adjoining corridors.
        g.target=g.last;
        if (here==g.last) for (int i=0;i<4;i++) {
            Cell branch=add(g.last,steps[g.probe++%4]);
            if (openCell(branch)) { g.target=branch; break; }
        }
    }
    g.path=shortest(here,g.target);
    if (g.path.count) g.hunter.next=g.path.cells[0];
}
float coord(int a,int b,float f) { return a+(b-a)*f; }
float px(Actor a) { return coord(a.cell.x,a.next.x,a.fraction); }
float py(Actor a) { return coord(a.cell.y,a.next.y,a.fraction); }
void advance(Actor &a,float distance) {
    if (a.cell==a.next) return;
    a.fraction+=distance;
    if (a.fraction>=1) { a.cell=a.next; a.fraction=0; }
}
void tick(float dt) {
    if (g.screen==Recovery) {
        g.recovery-=dt;
        if (g.recovery<=0) g.screen=Playing;
        return;
    }
    if (g.screen!=Playing) return;
    g.elapsed+=dt;
    g.levelTime+=dt;
    g.pickup=std::max(0.f,g.pickup-dt);
    if (!g.observed) g.unseen+=dt;
    g.reaction-=dt;
    if (g.reaction<=0) { observe(); g.reaction=settings[g.difficulty].reaction; }
    if (g.runner.cell==g.runner.next) {
        Cell dir=g.buffered;
        if (dir==Cell{0,0} || !openCell(add(g.runner.cell,dir))) dir=g.held;
        if (openCell(add(g.runner.cell,dir))) {
            g.runner.next=add(g.runner.cell,dir);
            if (dir==g.buffered) g.buffered={0,0};
        }
    }
    if (g.hunter.cell==g.hunter.next) chooseHunterStep();
    advance(g.runner,5.4f*dt);
    advance(g.hunter,(settings[g.difficulty].speed+.12f*g.level)*dt);
    float dx=px(g.runner)-px(g.hunter), dy=py(g.runner)-py(g.hunter);
    if (dx*dx+dy*dy<.48f*.48f) {
        g.score=std::max(0,g.score-100);
        if (--g.lives==0) g.screen=Lost;
        else { resetActors(); g.recovery=1.5f; g.screen=Recovery; }
        return;
    }
    Cell p=g.runner.cell;
    if (g.map[p.y][p.x]=='K') {
        g.map[p.y][p.x]='.';
        g.keys++;
        g.score+=100;
        g.flashCell=p;
        g.pickup=.65f;
    }
    if (p==g.door && g.keys==g.needed) {
        g.score+=500;
        g.screen=g.level==2 ? Victory : Cleared;
    }
}
void confirm() {
    switch (g.screen) {
        case Menu: case Victory: case Lost: newRun(g.difficulty); break;
        case Paused: g.screen=Playing; break;
        case Cleared: loadLevel(g.level+1); break;
        default: break;
    }
}

#ifndef ESCAPE_RULES_ONLY
#include "raylib.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
const Color ink={7,14,21,255}, panel={14,27,37,255}, line={44,65,76,255},
    paper={223,237,231,255}, dim={143,166,169,255}, mint={126,247,204,255},
    cyan={52,219,241,255}, red={255,87,95,255}, gold={255,202,106,255};
const char* states[]={"PATROL","CHASE","SEARCH","INTERCEPT"};
const int Width=1000, Height=640;
void label(const char* s,int x,int y,int size,Color color) {
    DrawText(s,x,y,size,color);
}
bool action(const char* s,int x,int y,int width,bool primary=false) {
    Rectangle box={(float)x,(float)y,(float)width,40};
    bool hover=CheckCollisionPointRec(GetMousePosition(),box);
    DrawRectangleRec(box,primary ? mint : (hover ? line : panel));
    DrawRectangleLinesEx(box,1,primary ? mint : line);
    label(s,x+12,y+12,16,primary ? ink : paper);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
void icon(float x,float y,float radius,bool hunter) {
    Color c=hunter ? red : cyan;
    DrawCircleV({x,y},radius*1.65f,Fade(c,.09f));
    DrawPoly({x,y},hunter?4:6,radius,0,c);
    DrawRectangle((int)(x-radius*.55f),(int)(y-radius*.24f),(int)(radius*1.1f),4,ink);
}
void keyIcon(int x,int y,int size) {
    DrawCircleLines(x-size/3,y,size*.40f,gold);
    DrawLineEx({(float)x,(float)y},{(float)x+size,(float)y},3,gold);
    DrawRectangle(x+size-3,y,3,5,gold);
}
void menu() {
    float t=(float)GetTime();
    for (int x=0;x<Width;x+=32) DrawLine(x,0,x,Height,Fade(line,.26f));
    for (int y=0;y<Height;y+=32) DrawLine(0,y,Width,y,Fade(line,.26f));
    label("FACILITY SECURITY   /   OPERATOR CONSOLE",44,36,16,mint);
    DrawLine(44,70,956,70,line);
    label("ESCAPE",42,116,78,paper);
    label("THE AI",42,192,78,mint);
    label("You Can Run. It Can Think.",46,284,24,paper);
    label("A security hunter controls the research facility.",46,337,18,dim);
    label("Recover the access keys and reach the emergency exit.",46,365,18,dim);
    label("DIFFICULTY",46,436,14,dim);
    const char* choices[]={"1  Easy","2  Medium","3  Hard"};
    for (int i=0;i<3;i++) if (action(choices[i],46+122*i,460,112,i==g.difficulty)) g.difficulty=i;
    if (action("ENTER   /   START RUN",46,524,356,true)) confirm();
    // A schematic security sensor, drawn from concentric range rings and a rotating beam.
    Vector2 center={770,273};
    for (int r=40;r<=160;r+=40) DrawCircleLines(770,273,(float)r,line);
    DrawLine(600,273,940,273,line);
    DrawLine(770,103,770,443,line);
    DrawLineEx(center,{770+158*std::cos(t*.65f),273+158*std::sin(t*.65f)},2,mint);
    icon(711,240,11,false);
    icon(818,321,13,true);
    label("SENSOR ARRAY   /   ONLINE",650,466,16,mint);
    label(modes[g.difficulty],651,497,24,paper);
    DrawLine(44,589,956,589,line);
    label("WASD / Arrows   Move       P   Pause       V   Inspect AI       R   Restart       Esc   Menu",46,607,16,dim);
}
struct Board { int left,top,tile; };
Board board() {
    int w=(int)std::strlen(g.map[0]), h=13+2*g.level;
    int tile=std::min(730/w,488/h);
    return {23+(730-w*tile)/2,83+(488-h*tile)/2,tile};
}
Vector2 center(Board b,float x,float y) {
    return {b.left+(x+.5f)*b.tile,b.top+(y+.5f)*b.tile};
}
void stat(const char* name,const char* value,int y,Color color) {
    label(name,790,y,14,dim);
    label(value,790,y+22,24,color);
}
void arena() {
    Board b=board();
    label(TextFormat("SECTOR 0%d    /    %s",g.level+1,levels[g.level]),24,27,26,paper);
    DrawLine(24,65,976,65,line);
    for (int y=0;y<Rows;y++) for (int x=0;g.map[y][x];x++) {
        int left=b.left+x*b.tile, top=b.top+y*b.tile, n=b.tile;
        Vector2 c=center(b,(float)x,(float)y);
        char tile=g.map[y][x];
        if (tile=='#') {
            DrawRectangle(left,top,n-1,n-1,{35,55,68,255});
            DrawRectangle(left+2,top+2,n-4,2,{65,92,101,255});
            DrawPixel(left+n-5,top+n-5,dim);
        } else {
            DrawRectangle(left,top,n-1,n-1,panel);
            DrawPixel(left+3,top+3,line);
            if (tile=='K') keyIcon((int)c.x-2,(int)(c.y+2*std::sin(g.elapsed*3+x)),n/3);
            if (tile=='E') {
                Color color=g.keys==g.needed ? mint : gold;
                DrawRectangleLinesEx({(float)left+3,(float)top+3,(float)n-6,(float)n-6},2,color);
                label(g.keys==g.needed ? ">" : "X",(int)c.x-5,(int)c.y-8,16,color);
            }
        }
    }
    if (g.debug) {
        Vector2 prev=center(b,px(g.hunter),py(g.hunter));
        for (int i=0;i<g.path.count;i++) {
            Cell p=g.path.cells[i];
            Vector2 next=center(b,p.x,p.y);
            DrawLineEx(prev,next,2,gold);
            prev=next;
        }
        if (g.path.count) DrawCircleLines((int)prev.x,(int)prev.y,8,gold);
        if (g.last!=none) {
            Vector2 last=center(b,g.last.x,g.last.y);
            DrawCircleLines((int)last.x,(int)last.y,9,cyan);
        }
    }
    Vector2 p=center(b,px(g.runner),py(g.runner)), h=center(b,px(g.hunter),py(g.hunter));
    icon(p.x,p.y,b.tile*.34f,false);
    icon(h.x,h.y,b.tile*.37f,true);
    if (g.pickup>0) {
        Vector2 f=center(b,g.flashCell.x,g.flashCell.y);
        DrawCircleLines((int)f.x,(int)f.y,(1-g.pickup/.65f)*b.tile,Fade(gold,g.pickup/.65f));
    }
    DrawRectangle(766,79,210,495,panel);
    label("SECURITY MONITOR",790,99,16,mint);
    stat("HUNTER STATE",states[g.behavior],144,g.observed?red:paper);
    stat("ACCESS KEYS",TextFormat("%d / %d",g.keys,g.needed),207,gold);
    stat("RUN SCORE",TextFormat("%04d",g.score),270,paper);
    stat("ATTEMPTS",TextFormat("%d",g.lives),333,paper);
    stat("ACTIVE TIME",TextFormat("%02d:%02d",(int)g.elapsed/60,(int)g.elapsed%60),396,paper);
    label(modes[g.difficulty],790,480,18,dim);
    label(g.observed?"CONTACT ALERT":(g.keys==g.needed?"EXIT UNLOCKED":"EXIT LOCKED"),790,528,16,g.observed?red:mint);
    DrawLine(24,590,976,590,line);
    label("WASD / Arrows   Move      P   Pause      V   Inspect AI      R   Restart      Esc   Menu",24,607,16,dim);
}
void overlay() {
    DrawRectangle(0,0,Width,Height,Fade(ink,.84f));
    DrawRectangle(230,166,540,310,panel);
    DrawRectangle(230,166,540,3,g.screen==Lost ? red : mint);
    label(TextFormat("SECTOR 0%d   /   %s",g.level+1,levels[g.level]),254,190,17,dim);
    const char* title="Paused";
    const char* go="ENTER   Resume";
    switch (g.screen) {
        case Recovery: title="Signal intercepted"; break;
        case Cleared: title="Sector cleared"; go="ENTER   Next sector"; break;
        case Lost: title="Captured"; go="ENTER   Retry"; break;
        case Victory: title="Facility escaped"; go="ENTER   Replay"; break;
        default: break;
    }
    label(title,254,237,42,paper);
    if (g.screen==Recovery) {
        label(TextFormat("Returning to spawn in %.1f s",g.recovery),254,318,24,gold);
        return;
    }
    label(TextFormat("Score %d    /    Attempts %d    /    %s %.1fs",g.score,g.lives,
          g.screen==Cleared?"Sector":"Total",g.screen==Cleared?g.levelTime:g.elapsed),254,316,20,dim);
    if (action(go,254,373,240,true)) confirm();
    if (action("ESC   Menu",506,373,236)) g.screen=Menu;
    if (g.screen==Paused && action("R   Restart run",254,424,240)) newRun(g.difficulty);
}
void frame() {
    bool entered=IsKeyPressed(KEY_ENTER);
    if (g.screen==Menu) {
        for (int i=0;i<3;i++) if (IsKeyPressed(KEY_ONE+i)) g.difficulty=i;
    } else if (IsKeyPressed(KEY_ESCAPE)) g.screen=Menu;
    else if (IsKeyPressed(KEY_R)) newRun(g.difficulty);
    else if (IsKeyPressed(KEY_P)) {
        if (g.screen==Playing) g.screen=Paused;
        else if (g.screen==Paused) g.screen=Playing;
    }
    if (entered) confirm();
    if (g.screen==Playing) {
        const int arrows[]={KEY_UP,KEY_RIGHT,KEY_DOWN,KEY_LEFT};
        const int letters[]={KEY_W,KEY_D,KEY_S,KEY_A};
        Cell held={0,0};
        for (int i=0;i<4;i++) {
            if (IsKeyPressed(arrows[i]) || IsKeyPressed(letters[i])) g.buffered=steps[i];
            if (IsKeyDown(arrows[i]) || IsKeyDown(letters[i])) {
                if (held==Cell{0,0} || g.held==steps[i] || g.buffered==steps[i]) held=steps[i];
            }
        }
        g.held=held;
        if (IsKeyPressed(KEY_V)) g.debug=!g.debug;
    }
    static float accumulator=0;
    if (g.screen==Playing || g.screen==Recovery) {
        accumulator+=std::min(GetFrameTime(),.05f);
        while (accumulator>=1.f/120) { tick(1.f/120); accumulator-=1.f/120; }
    } else accumulator=0;
    BeginDrawing();
    ClearBackground(ink);
    if (g.screen==Menu) menu();
    else { arena(); if (g.screen!=Playing) overlay(); }
    EndDrawing();
}
#ifdef __EMSCRIPTEN__
extern "C" EMSCRIPTEN_KEEPALIVE void suspendRun() {
    if (g.screen==Playing) g.screen=Paused;
    g.buffered=g.held={0,0};
}
// Read-only browser test probe. Time and positions come from the simulation.
extern "C" EMSCRIPTEN_KEEPALIVE double readRunState(int field) {
    switch (field) {
        case 0: return g.screen;
        case 1: return g.elapsed;
        case 2: return px(g.runner);
        case 3: return py(g.runner);
        case 4: return px(g.hunter);
        case 5: return py(g.hunter);
        default: return -1;
    }
}
#endif
int main() {
    InitWindow(Width,Height,"Escape the AI");
    SetExitKey(KEY_NULL);
    g.difficulty=1;
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(frame,0,1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose()) frame();
    CloseWindow();
#endif
    return 0;
}
#endif
