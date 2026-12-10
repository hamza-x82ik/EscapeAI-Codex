#define ESCAPE_RULES_ONLY
#include "../src/escape.cpp"
#include <cassert>
#include <cstdio>
#include <set>

// Independent layer-by-layer distance check against BFS reconstruction.
void mapsAndRoutes() {
    for (int level=0; level<3; level++) {
        loadLevel(level);
        int w=std::strlen(g.map[0]), h=13+2*level, spawns=0, nests=0, exits=0;
        std::set<int> reached{g.spawn.y*Cols+g.spawn.x}, frontier=reached;
        int depth=0;
        while (!frontier.empty()) {
            std::set<int> next;
            for (int id:frontier) {
                Cell p{id%Cols,id/Cols};
                Route route=shortest(g.spawn,p);
                assert(route.count==depth);
                Cell previous=g.spawn;
                for (int i=0;i<route.count;i++) {
                    Cell step=route.cells[i];
                    assert(openCell(step) && std::abs(previous.x-step.x)+std::abs(previous.y-step.y)==1);
                    previous=step;
                }
                assert(previous==p);
                for (Cell d:steps) {
                    Cell n=add(p,d);
                    int k=n.y*Cols+n.x;
                    if (openCell(n) && reached.insert(k).second) next.insert(k);
                }
            }
            frontier=next;
            depth++;
        }
        for (int y=0;y<h;y++) {
            assert((int)std::strlen(g.map[y])==w);
            for (int x=0;x<w;x++) {
                char t=g.map[y][x];
                if (x==0 || y==0 || x==w-1 || y==h-1) assert(t=='#');
                if (t!='#') assert(reached.count(y*Cols+x));
                spawns+=t=='P'; nests+=t=='H'; exits+=t=='E';
            }
        }
        assert(spawns==1 && nests==1 && exits==1 && g.needed==2+level);
        assert(shortest(none,g.door).count==0 && shortest(g.spawn,{0,0}).count==0);
        for (Cell d:steps) g.map[g.door.y+d.y][g.door.x+d.x]='#';
        assert(shortest(g.spawn,g.door).count==0);
    }
}
void put(Actor &actor,Cell p) { actor={p,p,0}; }
void runTicks(int n) { while (n-->0) tick(1.f/120); }
void objectives() {
    newRun(2);
    for (int l=0;l<3;l++) {
        put(g.runner,g.door);
        tick(.001f);
        assert(g.screen==Playing);
        for (int k=0;k<g.needed;k++) {
            put(g.runner,g.patrol[k]);
            int before=g.score;
            tick(.001f); tick(.001f);
            assert(g.keys==k+1 && g.score==before+100);
        }
        put(g.runner,g.door);
        tick(.001f);
        assert(g.screen==(l==2?Victory:Cleared));
        if (l<2) confirm();
    }
    assert(g.score==2400);
    confirm();
    assert(g.score==0 && g.level==0 && g.lives==3);
    put(g.runner,g.patrol[0]); tick(.001f);
    for (int i=2;i>=0;i--) {
        // Opposite directions on one edge, before either reaches the next cell.
        g.runner={{1,1},{2,1},.48f};
        g.hunter={{2,1},{1,1},.48f};
        tick(.001f);
        assert(g.lives==i && g.keys==1 && g.score==0);
        if (i) {
            assert(g.screen==Recovery && g.runner.cell==g.spawn && !g.observed);
            float time=g.elapsed;
            runTicks(100);
            assert(g.elapsed==time && g.lives==i);
            runTicks(85);
            assert(g.screen==Playing);
        }
    }
    assert(g.screen==Lost);
}
void aiAndMotion() {
    newRun(2);
    assert(!visible({5,1},{7,1},10));
    put(g.hunter,{1,1}); put(g.runner,{5,1});
    observe();
    assert(g.behavior==Chase);
    put(g.runner,{4,1}); observe();
    assert(g.behavior==Intercept && g.target.x<4);
    put(g.runner,{5,3}); observe();
    assert((g.behavior==Search && g.target==Cell{4,1}));
    g.unseen=7; observe(); chooseHunterStep();
    assert(g.behavior==Patrol && g.path.count);
    newRun(0);
    g.held={0,-1}; runTicks(10);
    assert(g.runner.cell==g.spawn && g.runner.next==g.spawn);
    g.held={1,0}; runTicks(25);
    assert(g.runner.cell.x==2);
    g.screen=Paused;
    float frozen=g.elapsed;
    runTicks(100);
    assert(frozen==g.elapsed);
    confirm();
    assert(g.screen==Playing);
    for (int l=0;l<3;l++) for (int d=0;d<3;d++) {
        newRun(d); loadLevel(l);
        for (int i=0;i<7200;i++) {
            if (g.screen!=Playing) break;
            Cell former=g.hunter.cell;
            tick(1.f/120);
            if (g.screen==Playing) {
                assert(openCell(g.hunter.cell) && openCell(g.hunter.next));
                assert(std::abs(former.x-g.hunter.cell.x)+std::abs(former.y-g.hunter.cell.y)<=1);
            }
        }
    }
}
int main() {
    mapsAndRoutes(); objectives(); aiAndMotion();
    std::puts("PASS: maps, shortest routes, pursuit, intercept, search, movement, scoring, progression and recovery.");
}
