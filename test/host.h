/* A stand-in for Holyland, enough to load the plugin and call its hooks */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (only what is needed of windows.h, whose names clash with the game's headers) */
__declspec(dllimport) void *__stdcall LoadLibraryA(const char *);
__declspec(dllimport) void *__stdcall GetProcAddress(void *, const char *);

#include "holyland_mod.h"
#include "common.h"
#include "player/player.h"

static int failures;
#define CHECK(test) \
    do { \
        if (!(test)) { \
            printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #test); \
            failures++; \
        } \
    } while (0)

typedef struct {
    const char *name;
    void *value;
    void *replacement;
    int number;
} Named;

static PlayerState player;
static Named symbols[16], functions[16], settings[16];

static Named *named(Named *list, const char *name, int add) {
    int i;

    for (i = 0; i < 16 && list[i].name != NULL; i++) {
        if (strcmp(list[i].name, name) == 0) {
            return &list[i];
        }
    }
    if (!add || i == 16) {
        return NULL;
    }
    list[i].name = name;
    return &list[i];
}

static void set(const char *key, int value) { named(settings, key, 1)->number = value; }
static void symbol_of(const char *name, void *value) { named(symbols, name, 1)->value = value; }
static void original_of(const char *name, void *value) { named(functions, name, 1)->value = value; }
static void *hooked(const char *name) { return named(functions, name, 0)->replacement; }

static void host_log(HlMod *mod, const char *format, ...) {
    va_list list;

    (void)mod;
    va_start(list, format);
    printf("[mod] ");
    vprintf(format, list);
    printf("\n");
    va_end(list);
}

static int host_setting(HlMod *mod, const char *key) {
    Named *found = named(settings, key, 0);

    (void)mod;
    return found ? found->number : 0;
}

static void *host_symbol(const char *name) {
    Named *found = named(symbols, name, 0);

    return found ? found->value : NULL;
}

static int host_hook(HlMod *mod, const char *name, void *replacement, void **original) {
    Named *found = named(functions, name, 0);

    (void)mod;
    if (found == NULL) {
        return 0;
    }
    found->replacement = replacement;
    *original = found->value;
    return 1;
}

static void load_mod(int argc, char **argv) {
    static HlApi api;
    void *plugin = argc > 1 ? LoadLibraryA(argv[1]) : NULL;
    HlModInit init = plugin ? (HlModInit)GetProcAddress(plugin, HL_MOD_INIT_NAME) : NULL;
    const char *interface_id = plugin ? (const char *)GetProcAddress(plugin, HL_MOD_GAME_INTERFACE_NAME) : NULL;
    int i;

    symbol_of("player_state", &player);
    api.size = sizeof(api);
    api.major = HL_API_MAJOR;
    api.log = host_log;
    api.setting = host_setting;
    api.symbol = host_symbol;
    api.hook = host_hook;
    if (init == NULL || interface_id == NULL || strcmp(interface_id, GAME_INTERFACE) != 0 ||
        init(&api, NULL) != HL_API_MAJOR) {
        printf("FAILED: the plugin did not load\n");
        _Exit(1);
    }
    for (i = 0; i < 16 && functions[i].name != NULL; i++) {
        CHECK(functions[i].replacement != NULL);
    }
}

static int finish(void) {
    printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
    return failures != 0;
}
