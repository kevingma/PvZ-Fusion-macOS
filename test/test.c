#define PROBE
#include "../src/keys.c"
/* test add-on: writes the game's own frame, lists classes and sends taps, driven by a pipe (PVZK_CTL) */
#include <dlfcn.h>
#include <objc/runtime.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <SDL2/SDL.h>
extern unsigned eglSwapBuffers(void *, void *); extern unsigned eglQuerySurface(void *, void *, int, int *);
extern void glReadPixels(int, int, int, int, unsigned, unsigned, void *); extern void glGetIntegerv(unsigned, int *);
extern void glBindFramebuffer(unsigned, unsigned); extern void glBindBuffer(unsigned, unsigned);
static char shot[512]; static volatile int want;
static unsigned my_swap(void *d, void *s)
{
    if (want) {
        int w = 0, h = 0, fb = 0, pb = 0; eglQuerySurface(d, s, 0x3057, &w); eglQuerySurface(d, s, 0x3056, &h);
        uint8_t *p = malloc((size_t)w * h * 4);
        glGetIntegerv(0x8CAA, &fb); glGetIntegerv(0x88ED, &pb); glBindFramebuffer(0x8CA8, 0); glBindBuffer(0x88EB, 0);
        glReadPixels(0, 0, w, h, 0x1908, 0x1401, p); glBindFramebuffer(0x8CA8, fb); glBindBuffer(0x88EB, pb);
        for (long i = 0; i < (long)w * h; i++) { uint8_t t = p[4*i]; p[4*i] = p[4*i+2]; p[4*i+2] = t; p[4*i+3] = 255; }
        uint8_t hd[54] = {'B','M'}; uint32_t n = 54 + w * h * 4; memcpy(hd+2,&n,4); hd[10]=54; hd[14]=40; memcpy(hd+18,&w,4); memcpy(hd+22,&h,4); hd[26]=1; hd[28]=32;
        FILE *f = fopen(shot, "wb"); if (f) { fwrite(hd,1,54,f); fwrite(p,4,(size_t)w*h,f); fclose(f); } free(p);
        fprintf(stderr, "[probe] frame %dx%d\n", w, h); want = 0;
    }
    return eglSwapBuffers(d, s);
}
INTERPOSE(my_swap, eglSwapBuffers);
#define F(r, n, ...) r (*n)(__VA_ARGS__) = fn("il2cpp_" #n)
static void dump(const char *ns, const char *name)
{
    void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class");
    void *k = cls(ns, name); fprintf(stderr, "[dump] == %s.%s %p\n", ns, name, k); if (!k) return;
    F(void *, class_get_methods, void *, void **); F(const char *, method_get_name, void *); F(int, method_get_param_count, void *);
    F(void *, method_get_param, void *, int); F(char *, type_get_name, void *); F(void *, method_get_return_type, void *);
    F(void *, class_get_fields, void *, void **); F(const char *, field_get_name, void *); F(void *, field_get_type, void *); F(long, field_get_offset, void *);
    F(uint32_t, method_get_flags, void *, uint32_t *); F(int, field_get_flags, void *);
    void *it = NULL, *m; uint32_t x;
    while ((m = class_get_fields(k, &it))) fprintf(stderr, "[dump] f %s%s %s @%#lx\n", field_get_flags && field_get_flags(m) & 0x10 ? "static " : "", type_get_name(field_get_type(m)), field_get_name(m), field_get_offset(m));
    it = NULL;
    while ((m = class_get_methods(k, &it))) {
        fprintf(stderr, "[dump] m %s%s %s(", method_get_flags && method_get_flags(m, &x) & 0x10 ? "static " : "", type_get_name(method_get_return_type(m)), method_get_name(m));
        for (int i = 0; i < method_get_param_count(m); i++) fprintf(stderr, "%s%s", i ? ", " : "", type_get_name(method_get_param(m, i)));
        fprintf(stderr, ")\n");
    }
}
static void utf8(void *str, char *out, size_t cap)
{
    size_t n = 0; if (str) { int len = *(int *)((char *)str + 0x10); uint16_t *c = (uint16_t *)((char *)str + 0x14);
        for (int i = 0; i < len && n + 4 < cap; i++) { unsigned u = c[i]; if (u == '\n') { out[n++] = '\\'; out[n++] = 'n'; } else if (u < 0x80) out[n++] = u; else if (u < 0x800) { out[n++] = 0xc0 | u >> 6; out[n++] = 0x80 | (u & 63); } else { out[n++] = 0xe0 | u >> 12; out[n++] = 0x80 | (u >> 6 & 63); out[n++] = 0x80 | (u & 63); } } }
    out[n] = 0;
}
static void show_texts(void) /* every text on screen now: its object, the two above it, the words */
{
    void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class");
    F(void *, class_get_method_from_name, void *, const char *, int); F(void *, class_get_type, void *); F(void *, type_get_object, void *);
    void *tk = cls("TMPro", "TMP_Text"), *ok = cls("UnityEngine", "Object"), *rk = cls("UnityEngine", "Resources"), *ck = cls("UnityEngine", "Component"), *tr = cls("UnityEngine", "Transform"), *bh = cls("UnityEngine", "Behaviour");
    void *find = class_get_method_from_name(rk, "FindObjectsOfTypeAll", 1), *name = class_get_method_from_name(ok, "get_name", 0), *txt = class_get_method_from_name(tk, "get_text", 0), *tf = class_get_method_from_name(ck, "get_transform", 0), *up = class_get_method_from_name(tr, "get_parent", 0);
    fprintf(stderr, "[texts] %p %p %p %p %p %p\n", tk, find, name, txt, tf, up); (void)bh; if (!find || !name || !txt || !tf || !up) return;
    void *all = call(find, NULL, type_get_object(class_get_type(tk))); if (!all) return;
    int n = *(int *)((char *)all + 0x18);
    for (int i = 0; i < n; i++) {
        void *t = ((void **)((char *)all + 0x20))[i]; char a[200], b[200] = "", c[200] = "", x[3000];
        utf8(call(name, t, NULL), a, sizeof a); void *q = call(up, call(tf, t, NULL), NULL);
        if (q) { utf8(call(name, q, NULL), b, sizeof b); q = call(up, q, NULL); if (q) utf8(call(name, q, NULL), c, sizeof c); }
        utf8(call(txt, t, NULL), x, sizeof x); fprintf(stderr, "[text] %s/%s/%s | %s\n", c, b, a, x);
    }
}
static void plants(int click) /* every plant on the lawn; click: run its own click action */
{
    void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class");
    F(void *, class_get_method_from_name, void *, const char *, int); F(void *, class_get_type, void *); F(void *, type_get_object, void *); F(void *, object_get_class, void *); F(const char *, class_get_name, void *); F(void *, object_get_virtual_method, void *, void *);
    void *k = cls("", "Plant"), *all;
    void *a[2]; uint8_t inact = 0; a[0] = type_get_object(class_get_type(k)); a[1] = &inact; void *x = NULL;
    all = g.invoke(class_get_method_from_name(cls("UnityEngine", "Object"), "FindObjectsOfType", 2), NULL, a, &x);
    int n = all && !x ? *(int *)((char *)all + 0x18) : 0; fprintf(stderr, "[plants] %d\n", n);
    for (int i = 0; i < n; i++) { char *o = ((char **)((char *)all + 0x20))[i];
        fprintf(stderr, "[plant] %d %s type %d col %d row %d countdown %.2f max %.2f parents %d %d attr %d\n", i, class_get_name(object_get_class(o)), *(int *)(o + 0x1ac), *(int *)(o + 0x10c), *(int *)(o + 0x110), *(float *)(o + 0x1f0), *(float *)(o + 0x1f4), *(int *)(o + 0x1b4), *(int *)(o + 0x1b8), *(int *)(o + 0x124));
        if (click == i) { void *m = object_get_virtual_method(o, class_get_method_from_name(k, "OnClicked", 1)), *r = call(m, o, alive(g.mouse)); fprintf(stderr, "[click] %d -> %d\n", i, r ? *(uint8_t *)((char *)r + 0x10) : -1); } }
}
static char press[99], again2[512]; static int n3;
static void run(char *l)
{
    char again[] = "where NewPVZ MainMenu"; if (sscanf(l, "press %98s", press) == 1) l = again; /* "press " runs a button's own action */
    char a[256] = "", b[256] = ""; int x, y;
    if (sscanf(l, "shot %500s", shot) == 1) want = 1;
    else if (sscanf(l, "dump %255s %255s", a, b) == 2) dump(strcmp(a, "-") ? a : "", b);
    else if (sscanf(l, "tap %d %d", &x, &y) == 2) {
        SDL_Event e = {0}; e.type = SDL_MOUSEMOTION; e.motion.windowID = 1; e.motion.x = x; e.motion.y = y; SDL_PushEvent(&e);
        memset(&e, 0, sizeof e); e.type = SDL_MOUSEBUTTONDOWN; e.button.windowID = 1; e.button.button = 1; e.button.state = 1; e.button.clicks = 1; e.button.x = x; e.button.y = y; SDL_PushEvent(&e);
    } else if (sscanf(l, "up %d %d", &x, &y) == 2) {
        SDL_Event e = {0}; e.type = SDL_MOUSEBUTTONUP; e.button.windowID = 1; e.button.button = 1; e.button.clicks = 1; e.button.x = x; e.button.y = y; SDL_PushEvent(&e);
    } else if (sscanf(l, "key %d", &x) == 1 || sscanf(l, "keyup %d", &x) == 1) {
        int dn = l[3] == ' '; SDL_Event e = {0}; e.type = dn ? SDL_KEYDOWN : SDL_KEYUP; e.key.windowID = 1; e.key.state = dn; e.key.keysym.scancode = x; e.key.keysym.sym = SDL_GetKeyFromScancode(x); SDL_PushEvent(&e);
    } else if (!strcmp(l, "state")) fprintf(stderr, "[state] ready %d status %d ui %d scale %.2f base %.2f speed %g held %p item %p text %d\n", g.state, g.state == 1 ? status() : -99, g.state == 1 && alive(g.ui), g.state == 1 ? g.get_scale() : 0, g.state == 1 ? base_speed() : 0, speeds[fast], g.state == 1 && alive(g.mouse) ? *(void **)((char *)alive(g.mouse) + g.held) : 0, g.state == 1 && alive(g.mouse) ? *(void **)((char *)alive(g.mouse) + g.item) : 0, SDL_IsTextInputActive());
    else if (sscanf(l, "addr %255s %255s %d", a, b, &x) == 3) {
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); char *dot = strrchr(a, '.'); void *k = dot ? (*dot = 0, cls(a, dot + 1)) : cls("", a);
        F(void *, class_get_methods, void *, void **); F(const char *, method_get_name, void *); F(int, method_get_param_count, void *); F(char *, type_get_name, void *); F(void *, method_get_param, void *, int);
        void *it = NULL, *m; uintptr_t dg = (uintptr_t)fn("il2cpp_domain_get");
        while (k && (m = class_get_methods(k, &it))) if (!strcmp(method_get_name(m), b) && method_get_param_count(m) == x) fprintf(stderr, "[addr] %s(%s) %ld from domain_get\n", b, x ? type_get_name(method_get_param(m, 0)) : "", (long)(*(uintptr_t *)m - dg));
    }
    else if (sscanf(l, "move %d %d", &x, &y) == 2) { SDL_Event e = {0}; e.type = SDL_MOUSEMOTION; e.motion.windowID = 1; e.motion.x = x; e.motion.y = y; SDL_PushEvent(&e); }
    else if (!strcmp(l, "mouse")) { void *m = alive(g.mouse); if (m) fprintf(stderr, "[mouse] at %.2f %.2f column %d row %d\n", *(float *)((char *)m + 0x98), *(float *)((char *)m + 0x9c), *(int *)((char *)m + 0x2c), *(int *)((char *)m + 0x28)); }
    else if (!strncmp(l, "where ", 6)) { /* where NewPVZ MainMenu: each button field's object, shown or not, and its place on screen */
        char ns[99], cn[99]; if (sscanf(l + 6, "%98s %98s", ns, cn) != 2) return; void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class");
        F(void *, class_get_method_from_name, void *, const char *, int); F(void *, class_get_type, void *); F(void *, type_get_object, void *); F(void *, class_get_fields, void *, void **); F(const char *, field_get_name, void *); F(size_t, field_get_offset, void *); F(int, field_get_flags, void *); F(void *, field_get_type, void *); F(char *, type_get_name, void *);
        void *k = cls(!strcmp(ns, "-") ? "" : ns, cn), *rk = cls("UnityEngine", "Resources"), *ok = cls("UnityEngine", "Object"), *ck = cls("UnityEngine", "Component"), *gk = cls("UnityEngine", "GameObject"), *tk = cls("UnityEngine", "Transform"), *mk = cls("UnityEngine", "Camera"), *it = NULL, *f;
        if (!k) return; void *all = call(class_get_method_from_name(rk, "FindObjectsOfTypeAll", 1), NULL, type_get_object(class_get_type(k))), *cam = call(class_get_method_from_name(mk, "get_main", 0), NULL, NULL);
        int n = all ? *(int *)((char *)all + 0x18) : 0; fprintf(stderr, "[where] %d of %s, camera %p\n", n, cn, cam);
        for (int i = 0; i < n; i++) { char *o = ((char **)((char *)all + 0x20))[i]; it = NULL;
            while ((f = class_get_fields(k, &it))) { if (field_get_flags(f) & 0x10 || !strstr(type_get_name(field_get_type(f)), "utton")) continue;
                void *b2 = *(void **)(o + field_get_offset(f)); if (!b2 || !*(void **)((char *)b2 + 0x10)) { fprintf(stderr, "[where] %s: none\n", field_get_name(f)); continue; }
                char nm[200]; utf8(call(class_get_method_from_name(ok, "get_name", 0), b2, NULL), nm, sizeof nm);
                void *go = call(class_get_method_from_name(ck, "get_gameObject", 0), b2, NULL), *ac = call(class_get_method_from_name(gk, "get_activeInHierarchy", 0), go, NULL), *tr = call(class_get_method_from_name(ck, "get_transform", 0), b2, NULL), *ps = call(class_get_method_from_name(tk, "get_position", 0), tr, NULL);
                float *v = ps ? (float *)((char *)ps + 0x10) : NULL, *q = NULL; if (v && cam) { void *sp = call(class_get_method_from_name(mk, "WorldToScreenPoint", 1), cam, v); if (sp) q = (float *)((char *)sp + 0x10); }
                if (press[0] && !strcmp(field_get_name(f), press) && ac && *(uint8_t *)((char *)ac + 0x10)) { void *ev = *(void **)((char *)b2 + 0x40), *x = NULL; fprintf(stderr, "[press] %s event %p\n", press, ev); if (ev) g.invoke(class_get_method_from_name(cls("UnityEngine.Events", "UnityEvent"), "Invoke", 0), ev, NULL, &x); fprintf(stderr, "[press] done, error %p\n", x); if (x) { char w[600]; utf8(call(class_get_method_from_name(cls("System", "Exception"), "ToString", 0), x, NULL), w, sizeof w); fprintf(stderr, "[press] %s\n", w); } press[0] = 0; return; }
                fprintf(stderr, "[where] over %d usable %d ", *(uint8_t *)((char *)b2 + 0x70), *(uint8_t *)((char *)b2 + 0x71)); fprintf(stderr, "%s = \"%s\" active %d world %.2f %.2f screen %.0f %.0f\n", field_get_name(f), nm, ac ? *(uint8_t *)((char *)ac + 0x10) : -1, v ? v[0] : 0, v ? v[1] : 0, q ? q[0] : -1, q ? q[1] : -1); } }
    }
    else if (!strncmp(l, "inner ", 6)) { /* methods of the classes nested in this one */
        char ns[99], cn[99]; if (sscanf(l + 6, "%98s %98s", ns, cn) != 2) return; void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); void *k = cls(!strcmp(ns, "-") ? "" : ns, cn), *it = NULL, *c;
        F(void *, class_get_nested_types, void *, void **); F(const char *, class_get_name, void *); F(void *, class_get_methods, void *, void **); F(const char *, method_get_name, void *); uintptr_t dg = (uintptr_t)fn("il2cpp_domain_get");
        while (k && (c = class_get_nested_types(k, &it))) { void *i2 = NULL, *m; while ((m = class_get_methods(c, &i2))) fprintf(stderr, "[inner] %s.%s %ld\n", class_get_name(c), method_get_name(m), (long)(*(uintptr_t *)m - dg)); }
    }
    else if (!strncmp(l, "hits ", 5)) { /* hits x0 y0 x1 y1 step: a map of what is clickable, by the first letter of the button */
        int x0, y0, x1, y1, st; if (sscanf(l + 5, "%d %d %d %d %d", &x0, &y0, &x1, &y1, &st) != 5) return;
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); F(void *, class_get_method_from_name, void *, const char *, int); F(void *, class_get_field_from_name, void *, const char *); F(size_t, field_get_offset, void *); F(void *, object_new, void *); F(void *, object_get_class, void *);
        void *ek = cls("UnityEngine.EventSystems", "EventSystem"), *pk = cls("UnityEngine.EventSystems", "PointerEventData"), *ok = cls("UnityEngine", "Object"), *gk = cls("UnityEngine", "GameObject"), *tk = cls("UnityEngine", "Transform"), *bk = cls("UnityEngine.EventSystems", "BaseInputModule");
        void *es = call(class_get_method_from_name(ek, "get_current", 0), NULL, NULL), *im = es ? call(class_get_method_from_name(ek, "get_currentInputModule", 0), es, NULL) : NULL; if (!im) return;
        void *list = *(void **)((char *)im + field_get_offset(class_get_field_from_name(bk, "m_RaycastResultCache"))), *pd = object_new(pk), *ex = NULL, *ra = class_get_method_from_name(ek, "RaycastAll", 2); call(class_get_method_from_name(pk, ".ctor", 1), pd, es);
        for (int yy = y0; yy <= y1; yy += st) { char row[300]; int c = 0;
            for (int xx = x0; xx <= x1 && c < 299; xx += st) { float v[2] = {xx, 1600 - yy}; call(class_get_method_from_name(pk, "set_position", 1), pd, v); void *a2[2] = {pd, list}; g.invoke(ra, es, a2, &ex); char *arr = *(char **)((char *)list + 0x10); int n = *(int *)((char *)list + 0x18); char h = '-';
                if (n) { void *go = *(void **)(arr + 0x20), *t = call(class_get_method_from_name(gk, "get_transform", 0), go, NULL), *up = call(class_get_method_from_name(tk, "get_parent", 0), t, NULL); char nm[120]; utf8(call(class_get_method_from_name(ok, "get_name", 0), up ? up : t, NULL), nm, sizeof nm); h = strstr(nm, "Button") ? nm[0] : '.'; }
                row[c++] = h; call(class_get_method_from_name(object_get_class(list), "Clear", 0), list, NULL); }
            row[c] = 0; fprintf(stderr, "[hits] %4d %s\n", yy, row); }
    }
    else if (sscanf(l, "under %d %d", &x, &y) == 2) { /* everything the game's own click test finds at this frame position, topmost first */
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); F(void *, class_get_method_from_name, void *, const char *, int); F(void *, class_get_field_from_name, void *, const char *); F(size_t, field_get_offset, void *); F(void *, object_new, void *); F(void *, object_get_class, void *); F(int, array_element_size, void *);
        void *ek = cls("UnityEngine.EventSystems", "EventSystem"), *pk = cls("UnityEngine.EventSystems", "PointerEventData"), *ok = cls("UnityEngine", "Object"), *gk = cls("UnityEngine", "GameObject"), *tk = cls("UnityEngine", "Transform"), *bk = cls("UnityEngine.EventSystems", "BaseInputModule");
        void *es = call(class_get_method_from_name(ek, "get_current", 0), NULL, NULL), *im = es ? call(class_get_method_from_name(ek, "get_currentInputModule", 0), es, NULL) : NULL; if (!im) { fprintf(stderr, "[under] no input module %p\n", es); return; }
        void *list = *(void **)((char *)im + field_get_offset(class_get_field_from_name(bk, "m_RaycastResultCache"))), *pd = object_new(pk), *ex = NULL; call(class_get_method_from_name(pk, ".ctor", 1), pd, es);
        float v[2] = {x, 1600 - y}; call(class_get_method_from_name(pk, "set_position", 1), pd, v); void *a2[2] = {pd, list}; g.invoke(class_get_method_from_name(ek, "RaycastAll", 2), es, a2, &ex);
        char *arr = *(char **)((char *)list + 0x10); int n = *(int *)((char *)list + 0x18), sz = arr ? array_element_size(object_get_class(arr)) : 0; fprintf(stderr, "[under] %d,%d: %d hits (size %d, error %p, touches on)\n", x, y, n, sz, ex);
        for (int i = 0; i < n && i < 12; i++) { void *go = *(void **)(arr + 0x20 + (size_t)i * sz); char w[900] = ""; void *t = go ? call(class_get_method_from_name(gk, "get_transform", 0), go, NULL) : NULL;
            for (int d = 0; t && d < 6; d++) { char nm[120]; utf8(call(class_get_method_from_name(ok, "get_name", 0), t, NULL), nm, sizeof nm); strlcat(w, d ? " < " : "", sizeof w); strlcat(w, nm, sizeof w); t = call(class_get_method_from_name(tk, "get_parent", 0), t, NULL); }
            fprintf(stderr, "[under]   %s\n", w); }
        call(class_get_method_from_name(object_get_class(list), "Clear", 0), list, NULL);
    }
    else if (sscanf(l, "kin %255s", a) == 1) { /* kin Shooter: classes whose name has it, with parents; kin =method: classes with that method */
        F(void *, domain_get, void); F(void **, domain_get_assemblies, void *, size_t *); F(void *, assembly_get_image, void *); F(size_t, image_get_class_count, void *); F(void *, image_get_class, void *, size_t); F(void *, class_get_methods, void *, void **); F(const char *, method_get_name, void *); F(const char *, class_get_name, void *); F(const char *, class_get_namespace, void *); F(void *, class_get_parent, void *); F(const char *, image_get_name, void *);
        size_t na = 0; void **as = domain_get_assemblies(domain_get(), &na); int shown = 0;
        for (size_t i = 0; i < na; i++) { void *im = assembly_get_image(as[i]); if (!strstr(image_get_name(im), "Assembly-CSharp")) continue; size_t n = image_get_class_count(im);
            for (size_t j = 0; j < n && shown < 200; j++) { void *k = image_get_class(im, j), *it = NULL, *m; const char *hit = NULL; if (a[0] != '=') hit = strstr(class_get_name(k), a) ? "" : NULL; else while ((m = class_get_methods(k, &it))) if (strstr(method_get_name(m), a + 1)) { hit = method_get_name(m); break; }
                if (!hit) continue; char w[400] = ""; int d = 0; for (void *q = class_get_parent(k); q && d < 6; q = class_get_parent(q), d++) { strlcat(w, " < ", sizeof w); strlcat(w, class_get_name(q), sizeof w); } shown++;
                fprintf(stderr, "[kin] %s.%s%s %s\n", class_get_namespace(k), class_get_name(k), w, hit); } }
    }
    else if (sscanf(l, "names %500s", again2) == 1) { /* names <file>: every method of every class and where it is */
        F(void *, domain_get, void); F(void **, domain_get_assemblies, void *, size_t *); F(void *, assembly_get_image, void *); F(size_t, image_get_class_count, void *); F(void *, image_get_class, void *, size_t); F(void *, class_get_methods, void *, void **); F(const char *, method_get_name, void *); F(const char *, class_get_name, void *); F(void *, class_get_fields, void *, void **); F(const char *, field_get_name, void *); F(size_t, field_get_offset, void *); F(void *, class_get_declaring_type, void *);
        FILE *o = fopen(again2, "w"); size_t na = 0; void **as = domain_get_assemblies(domain_get(), &na); uintptr_t dg = (uintptr_t)fn("il2cpp_domain_get"); long c = 0;
        for (size_t i = 0; o && i < na; i++) { void *im = assembly_get_image(as[i]); size_t n = image_get_class_count(im);
            for (size_t j = 0; j < n; j++) { void *k = image_get_class(im, j), *it = NULL, *m; if (!k) continue; void *up = class_get_declaring_type(k);
                while ((m = class_get_methods(k, &it))) if (*(uintptr_t *)m) { fprintf(o, "%ld %s%s%s.%s\n", (long)(*(uintptr_t *)m - dg), up ? class_get_name(up) : "", up ? "/" : "", class_get_name(k), method_get_name(m)); c++; } } }
        if (o) fclose(o); fprintf(stderr, "[names] %ld\n", c);
    }
    else if (sscanf(l, "enum %255s %500s", a, again2) == 2) { /* enum PlantType <file> */
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); void *k = cls("", a), *it = NULL, *f; F(void *, class_get_fields, void *, void **); F(const char *, field_get_name, void *); F(int, field_get_flags, void *); FILE *o = fopen(again2, "w");
        while (o && k && (f = class_get_fields(k, &it))) if (field_get_flags(f) & 0x10) { int v = 0; g.sget(f, &v); fprintf(o, "%d %s\n", v, field_get_name(f)); }
        if (o) fclose(o);
    }
    else if (sscanf(l, "make %d %d %d", &x, &y, &n3) == 3) { /* make <type> <column> <row>: plant it for free, on top of what is there */
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); void *k = cls("", "CreatePlant"), *in = NULL, *ex = NULL; F(void *, class_get_method_from_name, void *, const char *, int); F(void *, class_get_field_from_name, void *, const char *);
        g.sget(class_get_field_from_name(k, "Instance"), &in); float v[2] = {0, 0}; uint8_t yes = 1, no = 0; void *a9[9] = {&y, &n3, &x, NULL, v, &no, &yes, NULL, NULL};
        void *r = in ? g.invoke(class_get_method_from_name(k, "SetPlant", 9), in, a9, &ex) : NULL; fprintf(stderr, "[make] %d at %d %d -> %s\n", x, y, n3, ex ? "error" : r ? "planted" : "refused");
    }
    else if (!strcmp(l, "tag")) { /* the current level's mode flags */
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); void *bo = cls("", "Board"), *it = NULL, *k, *f, *in = NULL; F(void *, class_get_nested_types, void *, void **); F(const char *, class_get_name, void *); F(void *, class_get_fields, void *, void **); F(const char *, field_get_name, void *); F(size_t, field_get_offset, void *); F(void *, class_get_field_from_name, void *, const char *);
        g.sget(class_get_field_from_name(bo, "Instance"), &in);
        while ((k = class_get_nested_types(bo, &it))) if (!strcmp(class_get_name(k), "BoardTag")) { void *i2 = NULL; while ((f = class_get_fields(k, &i2))) { long o = 0x240 + field_get_offset(f) - 0x10; fprintf(stderr, "[tag] %lx %s = %d\n", o, field_get_name(f), in ? ((uint8_t *)in)[o] : -1); } }
    }
    else if (sscanf(l, "focus %d", &x) == 1) { SDL_Event e = {0}; e.type = SDL_WINDOWEVENT; e.window.windowID = 1; e.window.event = x ? SDL_WINDOWEVENT_FOCUS_GAINED : SDL_WINDOWEVENT_FOCUS_LOST; SDL_PushEvent(&e); }
    else if (!strcmp(l, "cards")) { /* the seed packets' recharge */
        for (int i = 0; i < 14; i++) { char *c = card_at(i); if (c) fprintf(stderr, "[card] %d type %d cost %d CD %.2f full %.2f available %d picked %d selected %d disabled %d\n", i, *(int *)(c + 0x88), *(int *)(c + 0x24), *(float *)(c + 0x44), *(float *)(c + 0x48), c[0x40], c[0x57], c[0x28], c[0x59]); }
    }
    else if (!strcmp(l, "layout")) { /* where the level screen and the lawn are */
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); F(void *, class_get_method_from_name, void *, const char *, int); F(const char *, class_get_name, void *); F(void *, object_get_class, void *);
        void *ck = cls("UnityEngine", "Component"), *tk = cls("UnityEngine", "Transform"), *mk = cls("UnityEngine", "Camera"), *vk = cls("UnityEngine", "Canvas"), *ok = cls("UnityEngine", "Object"), *gk = cls("UnityEngine.UI", "Graphic");
        void *tf = class_get_method_from_name(ck, "get_transform", 0), *ps = class_get_method_from_name(tk, "get_position", 0), *ls = class_get_method_from_name(tk, "get_lossyScale", 0), *nm = class_get_method_from_name(ok, "get_name", 0), *up2 = class_get_method_from_name(tk, "get_parent", 0);
        char *ui = alive(g.ui), *mo = alive(g.mouse); void *cam = call(class_get_method_from_name(mk, "get_main", 0), NULL, NULL); if (!ui) return;
        void *c0 = call(ps, call(tf, cam, NULL), NULL), *os = call(class_get_method_from_name(mk, "get_orthographicSize", 0), cam, NULL); float *cp = (float *)((char *)c0 + 0x10); fprintf(stderr, "[layout] camera %.2f %.2f %.2f size %.3f\n", cp[0], cp[1], cp[2], os ? *(float *)((char *)os + 0x10) : -1);
        long f2[] = {0x50, 0xd0, 0xd8, 0xe0}; for (int i = 0; i < 4; i++) { void *t = *(void **)(ui + f2[i]); if (!t) continue; void *tr = call(tf, t, NULL); float *q = (float *)((char *)call(ps, tr, NULL) + 0x10), *z = (float *)((char *)call(ls, tr, NULL) + 0x10); char n1[99], n2[99]; utf8(call(nm, tr, NULL), n1, 99); utf8(call(nm, call(up2, tr, NULL), NULL), n2, 99); fprintf(stderr, "[layout] %s/%s at %.3f %.3f %.3f scale %.5f\n", n2, n1, q[0], q[1], q[2], z[0]); }
        void *mc = cls("", "Mouse"); for (int i = 0; i < 9; i++) { void *b = call(class_get_method_from_name(mc, "GetBoxXFromColumn", 1), mo, &i), *c = call(class_get_method_from_name(mc, "GetBoxYFromRow", 1), mo, &i); fprintf(stderr, "[layout] column %d x %.3f row %d y %.3f\n", i, b ? *(float *)((char *)b + 0x10) : -99, i, c ? *(float *)((char *)c + 0x10) : -99); }
        char *li = call(up.all, NULL, NULL), *it = *(char **)(li + 0x10); for (int i = 0; i < *(int *)(li + 0x18); i++) { char *q = ((char **)(it + 0x20))[i]; float *v = (float *)((char *)call(ps, call(tf, q, NULL), NULL) + 0x10); fprintf(stderr, "[layout] plant %d col %d row %d at %.3f %.3f %.3f\n", *(int *)(q + 0x1ac), *(int *)(q + 0x10c), *(int *)(q + 0x110), v[0], v[1], v[2]); }
    }
    else if (!strcmp(l, "plants")) plants(-1);
    else if (!strcmp(l, "keep")) fprintf(stderr, "[keep] split peas %d, file %s\n", keep_split, settings_file());
    else if (!strcmp(l, "glove")) { /* turns the glove tool on, and says which glove it is */
        char *ui = alive(g.ui), *b = ui ? *(char **)(ui + 0x70) : NULL; uint8_t on = 1; if (b) call(ex.active, b, &on);
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); F(void *, class_get_field_from_name, void *, const char *); char *gl = alive(class_get_field_from_name(cls("", "Glove"), "Instance"));
        fprintf(stderr, "[glove] bank %p tool %p zombie glove %d\n", b, gl, gl ? gl[0x70] : -1);
    }
    else if (sscanf(l, "parts %255s", a) == 1) { /* every object with this name: its parents and what it is made of */
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); F(void *, class_get_method_from_name, void *, const char *, int); F(void *, class_get_type, void *); F(void *, type_get_object, void *); F(void *, object_get_class, void *); F(const char *, class_get_name, void *);
        void *ok = cls("UnityEngine", "Object"), *ck = cls("UnityEngine", "Component"), *rk = cls("UnityEngine", "Resources"), *tk = cls("UnityEngine", "Transform"); void *all = call(class_get_method_from_name(rk, "FindObjectsOfTypeAll", 1), NULL, type_get_object(class_get_type(ck)));
        int n = all ? *(int *)((char *)all + 0x18) : 0;
        for (int i = 0; i < n; i++) { void *o = ((void **)((char *)all + 0x20))[i]; char nm[200]; utf8(call(class_get_method_from_name(ok, "get_name", 0), o, NULL), nm, sizeof nm); if (strcmp(nm, a)) continue;
            char w[600] = ""; void *tr = call(class_get_method_from_name(ck, "get_transform", 0), o, NULL);
            for (int d = 0; tr && d < 7; d++) { utf8(call(class_get_method_from_name(ok, "get_name", 0), tr, NULL), nm, sizeof nm); strlcat(w, d ? " < " : "", sizeof w); strlcat(w, nm, sizeof w); tr = call(class_get_method_from_name(tk, "get_parent", 0), tr, NULL); }
            fprintf(stderr, "[part] %s on %s\n", class_get_name(object_get_class(o)), w); }
    }
    else if (sscanf(l, "statics %255s", a) == 1) { /* the class's static numbers */
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); F(void *, class_get_fields, void *, void **); F(const char *, field_get_name, void *); F(int, field_get_flags, void *); void *k = cls("", a), *it = NULL, *f;
        while (k && (f = class_get_fields(k, &it))) if (field_get_flags(f) & 0x10) { int64_t v = 0; g.sget(f, &v); fprintf(stderr, "[static] %s %d\n", field_get_name(f), (int)v); }
    }
    else if (sscanf(l, "clickp %d", &x) == 1) plants(x);
    else if (!strcmp(l, "texts")) show_texts();
    else if (!strncmp(l, "who ", 4)) { /* names the functions around these code positions */
        F(void *, domain_get, void); F(void **, domain_get_assemblies, void *, size_t *); F(void *, assembly_get_image, void *); F(size_t, image_get_class_count, void *); F(void *, image_get_class, void *, size_t); F(void *, class_get_methods, void *, void **); F(const char *, method_get_name, void *); F(const char *, class_get_name, void *); F(const char *, class_get_namespace, void *); F(void *, class_get_declaring_type, void *);
        size_t na = 0; void **as = domain_get_assemblies(domain_get(), &na); uintptr_t dg = (uintptr_t)domain_get;
        for (char *q = strtok(l + 4, " "); q; q = strtok(NULL, " ")) {
            uintptr_t want = dg + atol(q), best = 0; const char *bc = "?", *bm = "?"; void *bk = NULL;
            for (size_t i = 0; i < na; i++) { void *im = assembly_get_image(as[i]); size_t n = image_get_class_count(im);
                for (size_t j = 0; j < n; j++) { void *k = image_get_class(im, j), *it = NULL, *m; while (k && (m = class_get_methods(k, &it))) { uintptr_t a = *(uintptr_t *)m; if (a && a <= want && a > best) best = a, bk = k, bc = class_get_name(k), bm = method_get_name(m); } } }
            void *o = bk ? class_get_declaring_type(bk) : NULL; fprintf(stderr, "[who] %s %s.%s +%ld namespace \"%s\" inside %s\n", q, bc, bm, (long)(want - best), bk ? class_get_namespace(bk) : "", o ? class_get_name(o) : "-");
        }
    }
    else if (sscanf(l, "spawn %255s %255s", a, b) == 2) { /* puts an object of that kind in the scene */
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); void *k = cls(!strcmp(a, "-") ? "" : a, b), *go = cls("UnityEngine", "GameObject");
        F(void *, class_get_method_from_name, void *, const char *, int); F(void *, class_get_type, void *); F(void *, type_get_object, void *); F(void *, object_new, void *);
        void *o = object_new(go); call(class_get_method_from_name(go, ".ctor", 0), o, NULL);
        void *c = k ? call(class_get_method_from_name(go, "AddComponent", 1), o, type_get_object(class_get_type(k))) : NULL; fprintf(stderr, "[spawn] %s %p\n", b, c);
    }
    else if (!strcmp(l, "keycodes")) {
        void *(*cls)(const char *, const char *) = dlsym(RTLD_MAIN_ONLY, "il2_class"); void *k = cls("", "KeyCodeManager"), *it = NULL, *f;
        F(void *, class_get_fields, void *, void **); F(const char *, field_get_name, void *); F(int, field_get_flags, void *);
        while (k && (f = class_get_fields(k, &it))) if (field_get_flags(f) & 0x10) { int v = 0; g.sget(f, &v); fprintf(stderr, "[keycode] %s = %d %c\n", field_get_name(f), v, v > 32 && v < 127 ? v : ' '); }
    }
    else if (!strcmp(l, "quit")) _exit(0);
}
static void probe(void)
{
    static int fd = -2; static char buf[8192]; static size_t n;
    const char *p = getenv("PVZK_CTL"); if (!p) return;
    if (fd == -2) { mkfifo(p, 0600); fd = open(p, O_RDWR | O_NONBLOCK); int w=0,h=0; SDL_GetWindowSize(SDL_GetWindowFromID(1), &w, &h); fprintf(stderr, "[probe] window %dx%d\n", w, h); }
    ssize_t g = read(fd, buf + n, sizeof buf - 1 - n); if (g > 0) n += g;
    char *q; while ((q = memchr(buf, '\n', n))) { *q = 0; run(buf); n -= q + 1 - buf; memmove(buf, q + 1, n); }
}


static unsigned long seen(id s, SEL c) { return 2; } /* NSWindowOcclusionStateVisible: draw while covered */
__attribute__((constructor)) static void init(void)
{
    if (getenv("PVZK_CTL")) class_replaceMethod(objc_getClass("NSWindow"), sel_registerName("occlusionState"), (IMP)seen, "Q@:");
}

/* test copies stay out of sight and never take the keyboard */
#include <objc/message.h>
#include <SDL2/SDL_syswm.h>
static void hide(SDL_Window *w)
{
    SDL_SysWMinfo i; SDL_VERSION(&i.version); if (!w || !getenv("PVZK_CTL") || !SDL_GetWindowWMInfo(w, &i)) return;
    id n = (id)i.info.cocoa.window; ((void (*)(id, SEL, double))objc_msgSend)(n, sel_registerName("setAlphaValue:"), 0.0);
    ((void (*)(id, SEL, signed char))objc_msgSend)(n, sel_registerName("setIgnoresMouseEvents:"), 1); ((void (*)(id, SEL, id))objc_msgSend)(n, sel_registerName("orderBack:"), NULL);
}
static SDL_Window *my_window(const char *t, int x, int y, int w, int h, Uint32 f) { SDL_Window *r = SDL_CreateWindow(t, x, y, w, h, f); hide(r); return r; }
INTERPOSE(my_window, SDL_CreateWindow);
static void my_show(SDL_Window *w) { SDL_ShowWindow(w); hide(w); }
INTERPOSE(my_show, SDL_ShowWindow);
static void my_raise(SDL_Window *w) { if (!getenv("PVZK_CTL")) SDL_RaiseWindow(w); }
INTERPOSE(my_raise, SDL_RaiseWindow);
