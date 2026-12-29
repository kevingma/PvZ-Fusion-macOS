/* PvZ Fusion for Mac: number keys pick plants, also ahead of time while a packet recharges; C steps through faster speeds; seed
 * packets count their recharge down; the squares where the held plant can fuse light up and name the result; the level pauses when
 * you switch to another app; and the elemental Repeaters and Split Peas upgrade by themselves. Finds the game's own functions
 * by name, so it does nothing on a version that lacks them. Loaded by the app at start. */
#include <dlfcn.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#define INTERPOSE(n, o) __attribute__((used, section("__DATA,__interpose"))) static struct { const void *a, *b; } ip_##o = {(const void *)n, (const void *)o}
static const float speeds[] = {1, 1.5f, 2, 3, 5}; /* what C steps through */
#include "layout.h" /* moved[]: the keys the game's own tools moved to */

static void *fn(const char *n)
{
    static void *(*find)(void *, const char *); static int (*has)(const char *); static void *mod;
    if (!find) find = dlsym(RTLD_MAIN_ONLY, "so_find_addr_rx"), has = dlsym(RTLD_MAIN_ONLY, "il2_has_export"), mod = dlsym(RTLD_MAIN_ONLY, "il2cpp_mod");
    return find && has && mod && has(n) ? find(mod, n) : NULL;
}
static struct {
    int state; /* 0 not looked up yet, 1 ready, -1 not on this version */
    void *ui, *iz, *mouse, *app, *config; /* fields */
    void *find, *asks[2]; /* screens that take the number keys themselves */
    long held, item, speed;
    void *get_slots, *get_card, *click, *putdown; /* methods */
    float (*get_scale)(void); void (*set_scale)(float);
    void (*sget)(void *, void *); void *(*invoke)(void *, void *, void **, void **);
} g;
/* Snow Repeater -> Split Snow -> Gatling Snow by itself, and the same for Cherry, Hypno, Blaze and Poison. In the game a click does
 * this once the plant's 15 second countdown is over; this does what that click does. The plain ones have no countdown and stay. */
static const char *const kinds[] = {"DoubleCherry", "DoubleSnow", "SnowSplit", "CherrySplit", "HypnoRepeater", "HypnoSplit", "JalaDoubleshooter", "JalaSplit", "GarlicRepeater", "GarlicSplit"};
#define KINDS (int)(sizeof kinds / sizeof *kinds)
static const char *const no_upgrades[] = {UPGRADE_FLAGS}; /* the modes in which it stays off */
static struct {
    int ready, type[KINDS], pea; long flag[sizeof no_upgrades / sizeof *no_upgrades]; int flags;
    void *board, *creator, *all, *set; long kind, col, row, left, dying, glove;
} up;
static void look_up_upgrades(void *(*cls)(const char *, const char *), void *(*method)(void *, const char *, int), void *(*field)(void *, const char *), size_t (*at)(void *))
{
    void *(*inner)(void *, void **) = fn("il2cpp_class_get_nested_types"); const char *(*name)(void *) = fn("il2cpp_class_get_name");
    void *pl = cls("", "Plant"), *bo = cls("", "Board"), *cr = cls("", "CreatePlant"), *la = cls("", "Lawnf"), *ty = cls("", "PlantType"), *mo = cls("", "Mouse"), *tag = NULL, *it = NULL, *k, *f;
    if (!inner || !name || !pl || !bo || !cr || !la || !ty || !mo) return;
    while ((k = inner(bo, &it))) if (!strcmp(name(k), "BoardTag")) tag = k;
    void *tf = field(bo, "boardTag"); if (!tag || !tf) return;
    for (size_t i = 0; i < sizeof no_upgrades / sizeof *no_upgrades; i++) { if (!(f = field(tag, no_upgrades[i]))) return; up.flag[up.flags++] = at(tf) + at(f) - 0x10; } /* a struct's own offsets count an object header */
    for (int i = 0; i < KINDS; i++) { if (!(f = field(ty, kinds[i]))) return; g.sget(f, &up.type[i]); }
    if (!(f = field(ty, "Peashooter"))) return;
    g.sget(f, &up.pea);
    struct { long *to; void *of; const char *n; } w[] = {{&up.kind, pl, "thePlantType"}, {&up.col, pl, "thePlantColumn"}, {&up.row, pl, "thePlantRow"}, {&up.left, pl, "attributeCountdown"}, {&up.dying, pl, "dying"}, {&up.glove, mo, "thePlantOnGlove"}};
    for (size_t i = 0; i < sizeof w / sizeof *w; i++) { if (!(f = field(w[i].of, w[i].n))) return; *w[i].to = at(f); }
    up.board = field(bo, "Instance"); up.creator = field(cr, "Instance"); up.all = method(la, "GetAllPlants", 0); up.set = method(cr, "SetPlant", 9);
    up.ready = up.board && up.creator && up.all && up.set;
}
static void look_up_extras(void *(*)(const char *, const char *), void *(*)(void *, const char *, int), void *(*)(void *, const char *), size_t (*)(void *));
static void look_up(void)
{
    int (*ready)(void) = dlsym(RTLD_MAIN_ONLY, "il2_ready"); void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class");
    if (!ready || !cls) { g.state = -1; return; }
    if (!ready()) return;
    void *(*method)(void *, const char *, int) = fn("il2cpp_class_get_method_from_name"), *(*field)(void *, const char *) = fn("il2cpp_class_get_field_from_name");
    size_t (*at)(void *) = fn("il2cpp_field_get_offset"); void *(*icall)(const char *) = fn("il2cpp_resolve_icall");
    g.sget = fn("il2cpp_field_static_get_value"); g.invoke = fn("il2cpp_runtime_invoke");
    void *(*type)(void *) = fn("il2cpp_class_get_type"), *(*object)(void *) = fn("il2cpp_type_get_object");
    g.state = -1;
    void *ui = cls("", "InGameUI"), *sl = cls("", "CardSlotManager"), *mo = cls("", "Mouse"), *ap = cls("", "GameAPP"), *cf = cls("", "GameConfig");
    if (!method || !field || !at || !icall || !g.sget || !g.invoke || !ui || !sl || !mo || !ap || !cf) return;
    void *h = field(mo, "theCardOnMouse"), *it = field(mo, "theItemOnMouse"), *sp = field(cf, "gameSpeed");
    g.ui = field(ui, "Instance"); g.mouse = field(mo, "Instance"); g.app = field(ap, "theGameStatus"); g.config = field(ap, "config");
    g.get_slots = method(ui, "get_CardSlotManager", 0); g.get_card = method(sl, "GetCardAtIndex", 1);
    g.click = method(mo, "ClickOnCard", 1); g.putdown = method(mo, "PutDownItem", 0);
    g.get_scale = icall("UnityEngine.Time::get_timeScale()"); g.set_scale = icall("UnityEngine.Time::set_timeScale(System.Single)");
    if (!h || !it || !sp || !g.ui || !g.mouse || !g.app || !g.config || !g.get_slots || !g.get_card || !g.click || !g.putdown || !g.get_scale || !g.set_scale) return;
    void *iz = cls("", "InGameUI_IZ"), *ob = cls("UnityEngine", "Object"), *k; g.iz = iz ? field(iz, "Instance") : NULL;
    if (ob && type && object) {
        g.find = method(ob, "FindObjectOfType", 2);
        if ((k = cls("", "MultipleChoiceMenu"))) g.asks[0] = object(type(k));
        if ((k = cls(NINJA_SPACE, "GodFruitNinjaController"))) g.asks[1] = object(type(k));
    }
    g.held = at(h); g.item = at(it); g.speed = at(sp); g.state = 1;
    look_up_upgrades(cls, method, field, at); look_up_extras(cls, method, field, at);
}
static void *alive(void *field) /* a static Unity object that hasn't been destroyed */
{
    void *o = NULL; g.sget(field, &o);
    return o && *(void **)((char *)o + 0x10) ? o : NULL;
}
static int status(void) { int s = -99; g.sget(g.app, &s); return s; }
static int level_open(void) { return g.state == 1 && (alive(g.ui) || (g.iz && alive(g.iz))); } /* a level or I, Zombie, also while paused */
static float base_speed(void)
{
    void *c = NULL; g.sget(g.config, &c);
    float s = c ? *(float *)((char *)c + g.speed) : 1.f;
    return s > 0.05f && s < 20.f ? s : 1.f;
}
static void *call(void *m, void *self, void *arg) { void *x = NULL, *a[1] = {arg}, *r = g.invoke(m, self, a, &x); return x ? NULL : r; }
static void *card_at(int slot)
{
    void *ui = alive(g.ui), *sl = ui ? call(g.get_slots, ui, NULL) : NULL; int32_t i = slot;
    void *card = sl ? call(g.get_card, sl, &i) : NULL;
    return card && *(void **)((char *)card + 0x10) ? card : NULL;
}
static void pick(int slot)
{
    void *mo = alive(g.mouse), *card = card_at(slot);
    if (!card || !mo) return;
    void *held = *(void **)((char *)mo + g.held), *item = *(void **)((char *)mo + g.item);
    if (held || item) call(g.putdown, mo, NULL); /* put back what is held; the same key again only puts it back */
    if (held != card) call(g.click, mo, card);
}
static int game_wants_numbers(void) /* a menu asking to choose 1-5, Fruit Ninja, or time standing still */
{
    if (g.get_scale() <= 0) return 1;
    for (int i = 0; g.find && i < 2; i++) {
        uint8_t hidden = 0; void *x = NULL, *a[2] = {g.asks[i], &hidden}, *r = a[0] ? g.invoke(g.find, NULL, a, &x) : NULL;
        if (r && !x && *(void **)((char *)r + 0x10)) return 1;
    }
    return 0;
}
static int keep_split; /* a checkbox in the game's Settings: Split Peas stay as they are, for zombies that come from behind */
static void upgrades(void)
{
    static uint32_t next, turn; uint32_t t = SDL_GetTicks();
    if (!up.ready || (int32_t)(t - next) < 0) return;
    next = t + 250;
    char *bo = alive(up.board), *cr = alive(up.creator), *mo = alive(g.mouse);
    if (!bo || !cr || !mo || !alive(g.ui) || status() != 0 || g.get_scale() <= 0) return;
    for (int i = 0; i < up.flags; i++) if (bo[up.flag[i]]) return;
    char *list = call(up.all, NULL, NULL); if (!list) return;
    char *items = *(char **)(list + 0x10), *due[64]; int count = *(int *)(list + 0x18), n = 0; void *held = *(void **)(mo + up.glove);
    for (int i = 0; i < count && n < 64; i++) {
        char *p = ((char **)(items + 0x20))[i]; if (!p || !*(void **)(p + 0x10)) continue;
        int k = 0; while (k < KINDS && up.type[k] != *(int *)(p + up.kind)) k++;
        if (k < KINDS && keep_split && strstr(kinds[k], "Split")) continue;
        if (k < KINDS && *(float *)(p + up.left) <= 0 && p != held && !p[up.dying]) due[n++] = p;
    }
    if (!n) return;
    char *p = due[turn++ % n]; /* one at a time, in turn, so one the game refuses doesn't hold up the others */
    float at[2] = {0, 0}; uint8_t yes = 1, no = 0; void *x = NULL, *a[9] = {p + up.col, p + up.row, &up.pea, NULL, at, &no, &yes, NULL, NULL};
    next = t + (g.invoke(up.set, cr, a, &x) && !x ? 60 : 2000);
}
static int fast; /* place in speeds[] */
static void title(void)
{
    static char was[256]; SDL_Window *w = SDL_GetWindowFromID(1); if (!w) return;
    if (!was[0]) snprintf(was, sizeof was, "%s", SDL_GetWindowTitle(w));
    char t[300]; if (fast) snprintf(t, sizeof t, "%s  (%gx speed)", was, speeds[fast]); else snprintf(t, sizeof t, "%s", was);
    SDL_SetWindowTitle(w, t);
}
static int runs_at(float s) { return fabsf(g.get_scale() - s) < 0.01f; }
static void set_fast(int to)
{
    float b = base_speed();
    if (runs_at(b * speeds[fast]) || runs_at(SLOW)) g.set_scale(b * speeds[to]); /* also ends slow mode; a pause stays */
    fast = to; title();
}
static void keep_speed(void) /* within a level; the next one starts at the normal speed */
{
    static void *in; void *ui = alive(g.ui); float b = base_speed();
    if (ui != in) {
        if (in && fast) { if (runs_at(b * speeds[fast])) g.set_scale(b); fast = 0; title(); }
        in = ui;
    }
    if (ui && fast && status() == 0 && runs_at(b)) g.set_scale(b * speeds[fast]); /* after slow mode */
}
#include "extras.h"
static void tick(void)
{
    if (!g.state) look_up();
    if (g.state != 1) return;
    keep_speed(); upgrades(); extras();
}
static int slot_key(int k)
{
    if (k >= SDL_SCANCODE_1 && k <= SDL_SCANCODE_0) return k - SDL_SCANCODE_1;
    return k == SDL_SCANCODE_MINUS ? 10 : k == SDL_SCANCODE_EQUALS ? 11 : k == SDL_SCANCODE_LEFTBRACKET ? 12 : k == SDL_SCANCODE_RIGHTBRACKET ? 13 : -1;
}

static int take(SDL_Event *e) /* 1: the game doesn't see this key */
{
    static uint8_t ours[SDL_NUM_SCANCODES], as[SDL_NUM_SCANCODES];
    int k = e->key.keysym.scancode, down = e->type == SDL_KEYDOWN;
    if (k <= 0 || k >= SDL_NUM_SCANCODES) return 0;
    if (!down || e->key.repeat) { /* a release or a repeat goes where the press went */
        if (as[k]) { e->key.keysym.scancode = as[k]; e->key.keysym.sym = SDL_GetKeyFromScancode(as[k]); if (!down) as[k] = 0; return 0; }
        int o = ours[k]; if (!down) ours[k] = 0; return o;
    }
    if ((e->key.keysym.mod & (KMOD_GUI | KMOD_CTRL | KMOD_ALT)) || SDL_IsTextInputActive() || !level_open()) return 0;
    int play = status() == 0, cards = play && card_at(0) != NULL, s = slot_key(k); /* a mini-game without plant cards keeps its number keys and C */
    if (s >= 0 && cards && !game_wants_numbers()) { if (!queue(s)) pick(s); return ours[k] = 1; }
    if (k == SDL_SCANCODE_3 && play) return ours[k] = 1; /* the game's own key for slow mode, which moved */
    if (k == FAST_KEY && cards) { set_fast((fast + 1) % (int)(sizeof speeds / sizeof *speeds)); return ours[k] = 1; }
    for (size_t i = 0; i < sizeof moved / sizeof *moved; i++)
        if (moved[i].key == k) {
            if (!play) return ours[k] = k == SDL_SCANCODE_X || k == SDL_SCANCODE_G; /* the game's own X is a developer switch and G a window mode: not while paused */
            as[k] = moved[i].game; e->key.keysym.scancode = as[k]; e->key.keysym.sym = SDL_GetKeyFromScancode(as[k]); return 0;
        }
    return 0;
}
#ifdef PROBE
static void probe(void);
#else
#define probe()
#endif
/* The app tells the game where the mouse is only while a button is down or the wheel turns, so a picked plant stayed on the
 * last clicked square. A wheel event that turns nothing, once a frame while the mouse moves, makes it follow the cursor. */
static int my_poll(SDL_Event *e)
{
    static uint32_t moved_in, esc_up;
    for (;;) {
        int r = SDL_PollEvent(e);
        if (!r && e && moved_in) { memset(e, 0, sizeof *e); e->type = SDL_MOUSEWHEEL; e->wheel.windowID = moved_in; moved_in = 0; return 1; }
        if (!r && e && esc_up && (int32_t)(SDL_GetTicks() - esc_up) >= 0) { /* let the pause key go again */
            memset(e, 0, sizeof *e); e->type = SDL_KEYUP; e->key.windowID = 1; e->key.keysym.scancode = SDL_SCANCODE_ESCAPE; e->key.keysym.sym = SDLK_ESCAPE; esc_up = 0; return 1;
        }
        if (!r) { tick(); probe(); return 0; }
        if (e && e->type == SDL_WINDOWEVENT && e->window.event == SDL_WINDOWEVENT_FOCUS_LOST && level_open() && status() == 0 && g.get_scale() > 0) { /* pause, with the game's own key */
            SDL_Event k = {0}; k.type = SDL_KEYDOWN; k.key.windowID = e->window.windowID; k.key.state = SDL_PRESSED; k.key.keysym.scancode = SDL_SCANCODE_ESCAPE; k.key.keysym.sym = SDLK_ESCAPE; SDL_PushEvent(&k);
            esc_up = SDL_GetTicks() + 100;
        }
        if (e && e->type == SDL_MOUSEMOTION) moved_in = e->motion.state & SDL_BUTTON_LMASK ? 0 : e->motion.windowID;
        if (e && (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP) && take(e)) continue;
        return r;
    }
}
INTERPOSE(my_poll, SDL_PollEvent);
