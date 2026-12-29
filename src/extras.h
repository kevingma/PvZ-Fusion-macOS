/* What is drawn in a level: the recharge countdown on seed packets, the plant that comes next, the speed, and where the held plant can
 * fuse. All of it is made of the game's own text and image objects, copied into its level screen. */
#define PACKETS 14
#define SQUARES 64
typedef struct { float x, y, z; } V3; typedef struct { float x, y; } V2; typedef struct { float r, g, b, a; } RGBA;
static struct {
    int ready, fuse; void *(*str)(const char *); uintptr_t (*keep)(void *, int); void *(*kept)(uintptr_t); void (*drop)(uintptr_t); void *(*make)(void *);
    void *copy, *transform, *object, *active, *place, *spot, *scale, *local, *grow, *parent, *under, *first, *text, *size, *biggest, *smallest, *fits, *wrap, *align, *tint, *clicks, *anchor0, *anchor1, *pivot, *area, *shown, *go_transform; /* methods */
    void *options, *text_type, *tick, *child, *part; long a_box, ticked; /* the Settings screen */
    void *go, *go_new, *add, *image; /* a new image */
    long cd, full, cost, picked, ready_now, sample, middle, sun, on_mouse, glove, slow, needless[4]; /* fields */
    void *mix, *rank, *lim, *locked, *advlimit, *name, *box_x; void *board_type; long random[2]; /* fusing */
} ex;
#ifdef PROBE
#define LACKS(what) (fprintf(stderr, "[extras] no %s\n", what), 1)
#else
#define LACKS(what) 1
#endif
static void load_settings(void);
/* the method with this name, number of parameters and first parameter types */
static void *exact(void *k, const char *name, int n, const char *p0, const char *p1)
{
    void *(*methods)(void *, void **) = fn("il2cpp_class_get_methods"), *(*param)(void *, int) = fn("il2cpp_method_get_param"); const char *(*mn)(void *) = fn("il2cpp_method_get_name"); int (*count)(void *) = fn("il2cpp_method_get_param_count");
    char *(*tn)(void *) = fn("il2cpp_type_get_name"); void *it = NULL, *m;
    if (!k || !methods || !param || !mn || !count || !tn) return NULL;
    while ((m = methods(k, &it))) if (!strcmp(mn(m), name) && count(m) == n && !strcmp(tn(param(m, 0)), p0) && (!p1 || !strcmp(tn(param(m, 1)), p1))) return m;
    return NULL;
}
static void look_up_extras(void *(*cls)(const char *, const char *), void *(*method)(void *, const char *, int), void *(*field)(void *, const char *), size_t (*at)(void *))
{
    void *ob = cls("UnityEngine", "Object"), *co = cls("UnityEngine", "Component"), *tr = cls("UnityEngine", "Transform"), *rt = cls("UnityEngine", "RectTransform"), *go = cls("UnityEngine", "GameObject"), *tx = cls("TMPro", "TMP_Text"), *gr = cls("UnityEngine.UI", "Graphic"), *im = cls("UnityEngine.UI", "Image");
    void *ca = cls("", "CardUI"), *ui = cls("", "InGameUI"), *bo = cls("", "Board"), *mo = cls("", "Mouse"), *cr = cls("", "CreatePlant"), *mi = cls("", "MixData"), *la = cls("", "Lawnf"), *ap = cls("", "GameAPP"), *ad = cls("", "AdvantureConfig"), *f;
    void *(*type)(void *) = fn("il2cpp_class_get_type"), *(*object)(void *) = fn("il2cpp_type_get_object");
    ex.str = fn("il2cpp_string_new"); ex.keep = fn("il2cpp_gchandle_new"); ex.kept = fn("il2cpp_gchandle_get_target"); ex.drop = fn("il2cpp_gchandle_free"); ex.make = fn("il2cpp_object_new");
    if (!ob || !co || !tr || !rt || !go || !tx || !gr || !im || !ca || !ui || !bo || !mo || !type || !object || !ex.str || !ex.keep || !ex.kept || !ex.drop || !ex.make) { LACKS("class"); return; }
    struct { void **to; void *of; const char *n; int c; } m[] = {
        {&ex.transform, co, "get_transform", 0}, {&ex.object, co, "get_gameObject", 0}, {&ex.active, go, "SetActive", 1}, {&ex.place, tr, "set_position", 1}, {&ex.spot, tr, "get_position", 0}, {&ex.scale, tr, "get_lossyScale", 0},
        {&ex.local, tr, "set_localPosition", 1}, {&ex.grow, tr, "set_localScale", 1}, {&ex.parent, tr, "get_parent", 0}, {&ex.under, tr, "SetParent", 2}, {&ex.first, tr, "SetAsFirstSibling", 0}, {&ex.text, tx, "set_text", 1}, {&ex.size, tx, "set_fontSize", 1},
        {&ex.biggest, tx, "set_fontSizeMax", 1}, {&ex.smallest, tx, "set_fontSizeMin", 1}, {&ex.fits, tx, "set_enableAutoSizing", 1}, {&ex.wrap, tx, "set_enableWordWrapping", 1}, {&ex.align, tx, "set_alignment", 1}, {&ex.tint, gr, "set_color", 1}, {&ex.clicks, gr, "set_raycastTarget", 1},
        {&ex.anchor0, rt, "set_anchorMin", 1}, {&ex.anchor1, rt, "set_anchorMax", 1}, {&ex.pivot, rt, "set_pivot", 1}, {&ex.area, rt, "set_sizeDelta", 1}, {&ex.go_new, go, ".ctor", 0}, {&ex.shown, go, "get_activeSelf", 0}, {&ex.go_transform, go, "get_transform", 0}};
    for (size_t i = 0; i < sizeof m / sizeof *m; i++) if (!(*m[i].to = method(m[i].of, m[i].n, m[i].c)) && LACKS(m[i].n)) return;
    if (!(ex.copy = exact(ob, "Instantiate", 3, "UnityEngine.Object", "UnityEngine.Transform")) || !(ex.add = exact(go, "AddComponent", 1, "System.Type", NULL))) { LACKS(ex.copy ? "AddComponent" : "Instantiate"); return; }
    struct { long *to; void *of; const char *n; } w[] = {{&ex.cd, ca, "CD"}, {&ex.full, ca, "fullCD"}, {&ex.cost, ca, "theSeedCost"}, {&ex.picked, ca, "isPickUp"}, {&ex.ready_now, ca, "isAvailable"}, {&ex.middle, ui, "LevelName1"}, {&ex.sample, ui, "LevelName2"}, {&ex.sun, bo, SUN_FIELD}, {&ex.on_mouse, mo, "thePlantTypeOnMouse"}, {&ex.glove, mo, "thePlantOnGlove"},
        {&ex.slow, ui, "SlowTrigger"}, {&ex.needless[0], ui, "ChangeGlove"}, {&ex.needless[1], ui, "ShowZombieHealth"}, {&ex.needless[2], ui, "ShowPlantHealth"}, {&ex.needless[3], ui, "IngameMenu"}};
    for (size_t i = 0; i < sizeof w / sizeof *w; i++) { if (!(f = field(w[i].of, w[i].n)) && LACKS(w[i].n)) return; *w[i].to = at(f); }
    ex.go = go; ex.image = object(type(im)); ex.ready = 1;
    void *op = cls("", "OptionMenu"), *tg = cls("UnityEngine.UI", "Toggle"), *tm = cls("TMPro", "TextMeshProUGUI"), *first = op ? field(op, "strongUltiZombieInRandom") : NULL, *ticked = tg ? field(tg, "m_IsOn") : NULL;
    if (first && ticked && tm && (ex.tick = method(tg, "SetIsOnWithoutNotify", 1)) && (ex.child = method(tr, "Find", 1)) && (ex.part = exact(co, "GetComponent", 1, "System.Type", NULL))) {
        ex.a_box = at(first); ex.ticked = at(ticked); ex.text_type = object(type(tm)); ex.options = object(type(op)); load_settings();
    } else LACKS("settings");
    if (!up.ready || !cr || !mi || !la || !ap || !ad) return;
    ex.mix = method(mi, "TryGetMix", 4); ex.rank = method(cr, "GetMixLayerPriority", 1); ex.lim = method(cr, "Lim", 1); ex.locked = method(cr, "LimTravel", 2); ex.advlimit = method(ad, "MixLimit", 1); ex.name = exact(la, "GetName", 1, "PlantType", NULL); ex.board_type = field(ap, "theBoardType"); ex.box_x = method(mo, "GetBoxXFromColumn", 1);
    void *(*inner)(void *, void **) = fn("il2cpp_class_get_nested_types"); const char *(*cn)(void *) = fn("il2cpp_class_get_name"); void *it = NULL, *k, *a = NULL, *b = NULL;
    while ((k = inner(bo, &it))) if (!strcmp(cn(k), "BoardTag")) a = field(k, "isRandomMix"), b = field(k, "isRandomMix2");
    if (!a || !b) return;
    ex.random[0] = at(field(bo, "boardTag")) + at(a) - 0x10; ex.random[1] = at(field(bo, "boardTag")) + at(b) - 0x10;
    if (!ex.mix || !ex.rank || !ex.lim || !ex.locked || !ex.advlimit || !ex.name || !ex.box_x || !ex.board_type) LACKS("fusing");
    ex.fuse = ex.mix && ex.rank && ex.lim && ex.locked && ex.advlimit && ex.name && ex.box_x && ex.board_type;
}
/* objects of ours are held by a handle, so that asking whether the game has destroyed one is safe */
static void *mine(uintptr_t *h)
{
    void *o = *h ? ex.kept(*h) : NULL;
    if (o && *(void **)((char *)o + 0x10)) return o;
    if (*h) ex.drop(*h);
    *h = 0; return NULL;
}
static void *tf(void *component) { return call(ex.transform, component, NULL); }
static V3 spot(void *transform) { char *b = call(ex.spot, transform, NULL); return b ? *(V3 *)(b + 0x10) : (V3){0, 0, 0}; }
static float scale(void *transform) { char *b = call(ex.scale, transform, NULL); float s = b ? *(float *)(b + 0x10) : 0; return s > 0 ? s : 1; }
static void show(void *component, int on) { uint8_t b = on; void *o = call(ex.object, component, NULL); if (o) call(ex.active, o, &b); }
static void say(void *text, const char *s) { call(ex.text, text, ex.str(s)); }
static void frame(void *rect, float w, float h) { V2 mid = {.5f, .5f}, a = {w, h}; call(ex.anchor0, rect, &mid); call(ex.anchor1, rect, &mid); call(ex.pivot, rect, &mid); call(ex.area, rect, &a); }
static void *label(void *parent, float w, float h, float size, int shrink) /* a copy of the level name's text */
{
    char *ui = alive(g.ui); uint8_t no = 0, yes = 1; void *from = ui ? *(void **)(ui + ex.sample) : NULL, *x = NULL, *a[3] = {from, parent, &no}; if (!from || !parent) return NULL;
    void *t = g.invoke(ex.copy, NULL, a, &x); if (!t || x) return NULL;
    int32_t centre = 0x202; float least = 10; V3 one = {1, 1, 1};
    say(t, ""); call(ex.clicks, t, &no); call(ex.fits, t, shrink ? &yes : &no); call(ex.size, t, &size); call(ex.biggest, t, &size); call(ex.smallest, t, &least); call(ex.wrap, t, shrink ? &yes : &no); call(ex.align, t, &centre);
    void *r = tf(t); call(ex.grow, r, &one); frame(r, w, h); show(t, 1); return t;
}

/* --- seed packets: the countdown, and the plant that comes next --- */
static void *next_card; /* only compared, or used after finding it in a slot again */
static int charging(void *card) { return !((char *)card)[ex.picked] && *(float *)((char *)card + ex.cd) < *(float *)((char *)card + ex.full) - 0.02f; }
static int queue(int slot) /* 1: this key asked for a packet that is still recharging, or took that back */
{
    void *card = ex.ready ? card_at(slot) : NULL; if (!card) return 0;
    if (card == next_card) { next_card = NULL; return 1; }
    if (!charging(card)) return 0;
    next_card = card; return 1;
}
static void packets(char *bo, char *mo)
{
    static struct { void *card; uintptr_t text; int shown; } p[PACKETS * 2]; const int N = PACKETS * 2; int found = 0;
    for (int i = 0; i < N; i++) if (p[i].card && !mine(&p[i].text)) p[i].card = NULL;
    for (int s = 0; s < PACKETS; s++) {
        char *card = card_at(s); if (!card) continue;
        int busy = charging(card), next = card == next_card; found |= next;
        if (next && !busy && card[ex.ready_now] && !*(void **)(mo + g.held) && !*(void **)(mo + g.item) && *(int *)(bo + ex.sun) >= *(int *)(card + ex.cost)) { next_card = NULL; next = 0; call(g.click, mo, card); }
        int want = (busy ? (int)ceilf(*(float *)(card + ex.full) - *(float *)(card + ex.cd)) : 0) * 2 + next, i = 0;
        while (i < N && p[i].card != card) i++;
        if (i == N) { if (!want) continue; i = 0; while (i < N && p[i].card) i++; if (i == N) continue;
            void *r = tf(card), *t = label(r, 60, 60, PACKET_TEXT, 0); if (!t) continue;
            V3 v = spot(r); call(ex.place, tf(t), &v); p[i].card = card; p[i].text = ex.keep(t, 0); p[i].shown = 0; }
        if (p[i].shown == want) continue;
        void *t = mine(&p[i].text); RGBA white = {1, 1, 1, 1}, green = {.45f, 1, .3f, 1}; char w[64] = ""; p[i].shown = want;
        if (want / 2) snprintf(w, sizeof w, next ? "%d\n<size=55%%>NEXT</size>" : "%d", want / 2); else if (next) snprintf(w, sizeof w, "<size=70%%>NEXT</size>");
        call(ex.tint, t, next ? &green : &white); say(t, w);
    }
    if (!found) next_card = NULL;
}
/* the buttons at the bottom left that only repeat a key; the ones without a key (unstuck, and some modes' own) stay */
static void no_buttons(char *ui)
{
    uint8_t off = 0; V3 none = {0, 0, 0};
    for (int i = 0; i < 4; i++) {
        char *b = *(char **)(ui + ex.needless[i]), *on = b && *(void **)(b + 0x10) ? call(ex.shown, b, NULL) : NULL;
        if (on && on[0x10]) call(ex.active, b, &off);
    }
    char *b = *(char **)(ui + ex.slow); if (b && *(void **)(b + 0x10)) call(ex.grow, call(ex.go_transform, b, NULL), &none); /* this one reads its key itself, so it stays on, at no size */
}
static void speed_label(char *ui)
{
    static uintptr_t h; static int shown; void *t = mine(&h); int playing = status() == 0, now = playing || status() == 1 ? fast : 0; /* not while plants are being chosen */
    if (playing && runs_at(SLOW)) now = -1;
    if (!t) { shown = 0; if (!now) return; void *from = *(void **)(ui + ex.sample), *middle = *(void **)(ui + ex.middle); if (!from || !middle) return;
        t = label(call(ex.parent, tf(from), NULL), 200, 30, SPEED_TEXT, 0); if (!t) return;
        h = ex.keep(t, 0); V3 v = spot(tf(from)); float k = scale(tf(from)) * 60; v.x = spot(tf(middle)).x + SPEED_X * k; v.y += SPEED_Y * k; call(ex.place, tf(t), &v);
    }
    if (shown == now) return;
    char w[32] = ""; if (now > 0) snprintf(w, sizeof w, "Speed: %gx (C)", speeds[now]); else if (now) snprintf(w, sizeof w, "Slow mode (~)"); say(t, w); shown = now;
}

/* --- where the held plant can fuse --- */
static int yes(void *m, void *self, void **a) { void *x = NULL; char *r = g.invoke(m, self, a, &x); return r && !x && r[0x10]; }
static int fuses(char *cr, int32_t with, int32_t held, int32_t *result) /* the game's own checks, without the messages it shows when one says no */
{
    uint8_t on = 1, quiet = 0; int32_t type = -1; void *a[4] = {&with, &held, result, &on}, *b[2] = {result, &quiet};
    if (!yes(ex.mix, NULL, a)) return 0;
    g.sget(ex.board_type, &type);
    return !(type == 10 ? yes(ex.advlimit, NULL, b) : yes(ex.lim, cr, b)) && !yes(ex.locked, cr, b);
}
static void hints(char *ui, char *bo, char *mo)
{
    static struct { uintptr_t box, text; int result, on; } s[SQUARES]; static struct { int col, row, rank, result; V3 at; } f[SQUARES]; int n = 0;
    char *cr = alive(up.creator), *gloved = *(char **)(mo + ex.glove); int32_t held = gloved ? *(int32_t *)(gloved + up.kind) : *(void **)(mo + g.held) ? *(int32_t *)(mo + ex.on_mouse) : -1;
    char *list = cr && held >= 0 && status() == 0 && !bo[ex.random[0]] && !bo[ex.random[1]] ? call(up.all, NULL, NULL) : NULL, *items = list ? *(char **)(list + 0x10) : NULL;
    for (int i = 0, count = list ? *(int *)(list + 0x18) : 0; i < count; i++) {
        char *p = ((char **)(items + 0x20))[i]; int32_t result = -1; if (!p || !*(void **)(p + 0x10) || p == gloved || p[up.dying]) continue;
        if (!fuses(cr, *(int32_t *)(p + up.kind), held, &result)) continue;
        char *r = call(ex.rank, NULL, p); int rank = r ? *(int *)(r + 0x10) : 0, col = *(int *)(p + up.col), row = *(int *)(p + up.row), j = 0;
        while (j < n && (f[j].col != col || f[j].row != row)) j++;
        if (j == SQUARES || (j < n && f[j].rank <= rank)) continue; /* the game fuses with the lowest rank on the square */
        f[j].col = col; f[j].row = row; f[j].rank = rank; f[j].result = result; f[j].at = spot(tf(p)); if (j == n) n++;
        char *x = call(ex.box_x, mo, &col); if (x) f[j].at.x = *(float *)(x + 0x10); /* the middle of the square; plants stand a little off it */
    }
    for (int i = 0; i < SQUARES; i++) {
        void *box = mine(&s[i].box), *text = mine(&s[i].text);
        if (i >= n) { if (box && s[i].on) show(box, 0), s[i].on = 0; continue; }
        if (!box || !text) {
            void *from = *(void **)(ui + ex.sample), *home = from ? call(ex.parent, tf(from), NULL) : NULL, *x = NULL, *o = home ? ex.make(ex.go) : NULL; if (!o) return;
            call(ex.go_new, o, NULL); box = call(ex.add, o, ex.image); if (!box) return;
            uint8_t no = 0; void *a[2] = {home, &no}, *r = tf(box); V3 one = {1, 1, 1}; RGBA glow = {.35f, 1, .25f, .28f};
            g.invoke(ex.under, r, a, &x); call(ex.first, r, NULL); call(ex.grow, r, &one); call(ex.clicks, box, &no); call(ex.tint, box, &glow);
            s[i].box = ex.keep(box, 0); text = label(r, 10, 10, NAME_TEXT, 1); if (!text) return;
            s[i].text = ex.keep(text, 0); s[i].result = -1; s[i].on = 1;
        }
        void *r = tf(box); float z = scale(r); V3 v = f[i].at; v.y += SQUARE_UP; v.z = spot(call(ex.parent, r, NULL)).z; frame(r, SQUARE_W / z, SQUARE_H / z); call(ex.place, r, &v);
        if (s[i].result != f[i].result) {
            char *a = call(ex.name, NULL, &f[i].result); void *q = tf(text); frame(q, SQUARE_W / z + 6, 40); V3 low = {0, -SQUARE_H / z / 2 + 16, 0}; call(ex.local, q, &low);
            if (a) call(ex.text, text, a); s[i].result = f[i].result;
        }
        if (!s[i].on) show(box, 1), s[i].on = 1;
    }
}
/* --- the checkbox in the game's Settings, kept in a small file beside the saves --- */
static const char *settings_file(void) { static char p[1024]; const char *h = getenv("HOME"); snprintf(p, sizeof p, "%s/Library/Application Support/pvzf/mod-settings.txt", h ? h : ""); return p; }
static void load_settings(void)
{
    FILE *f = fopen(settings_file(), "r"); if (!f) return;
    if (fscanf(f, "keep split peas %d", &keep_split) != 1) keep_split = 0;
    fclose(f);
}
static void save_settings(void) { FILE *f = fopen(settings_file(), "w"); if (f) fprintf(f, "keep split peas %d\n", keep_split), fclose(f); }
static void settings(void)
{
    static uintptr_t h; static uint32_t next; uint32_t t = SDL_GetTicks(); char *box = mine(&h);
    if (box) { int on = box[ex.ticked] != 0; if (on != keep_split) keep_split = on, save_settings(); return; }
    if (!ex.options || !g.find || (int32_t)(t - next) < 0 || (alive(g.ui) && status() == 0)) return;
    next = t + 100;
    uint8_t no = 0, on = keep_split; void *x = NULL, *a[2] = {ex.options, &no}; char *menu = g.invoke(g.find, NULL, a, &x); if (!menu || x || !*(void **)(menu + 0x10)) return;
    void *from = *(void **)(menu + ex.a_box), *c[3] = {from, from ? call(ex.parent, tf(from), NULL) : NULL, &no}; if (!c[1]) return;
    box = g.invoke(ex.copy, NULL, c, &x); if (!box || x) return;
    h = ex.keep(box, 0); call(ex.tick, box, &on); call(ex.first, tf(box), NULL);
    void *w = call(ex.child, tf(box), ex.str("Label")), *text = w ? call(ex.part, w, ex.text_type) : NULL; if (text) say(text, KEEP_SPLIT_LABEL);
}
static void extras(void)
{
    static uint32_t next; uint32_t t = SDL_GetTicks(); if (!ex.ready || (int32_t)(t - next) < 0) return;
    next = t + 50; settings();
    char *ui = alive(g.ui), *bo = up.board ? alive(up.board) : NULL, *mo = alive(g.mouse); if (!ui || !bo || !mo) { next_card = NULL; return; }
    no_buttons(ui); packets(bo, mo); speed_label(ui); if (ex.fuse) hints(ui, bo, mo);
}
