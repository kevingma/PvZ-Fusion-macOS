#define FAST_KEY SDL_SCANCODE_C
static const struct { int key, game; } moved[] = {
    {SDL_SCANCODE_X, SDL_SCANCODE_1},     /* shovel, as in DLC Edition */
    {SDL_SCANCODE_G, SDL_SCANCODE_2},     /* gloves */
    {SDL_SCANCODE_GRAVE, SDL_SCANCODE_3}, /* slow mode */
    {SDL_SCANCODE_M, SDL_SCANCODE_4},     /* mallet */
    {SDL_SCANCODE_N, SDL_SCANCODE_5},     /* wheelbarrow */
    {SDL_SCANCODE_L, SDL_SCANCODE_C},     /* look a plant up in the Almanac */
};
#define NINJA_SPACE "GodFruitNinja"
/* the game's own three, then modes where plants are puzzle pieces, the other side's, or being laid out in an editor */
#define UPGRADE_FLAGS "isIZ", "isShooting", "is2048", "isBejeweled", "isChess", "isSnake", "isBubbleGame", "imZombieBoss", "zombieBattle", "customEdit", "superCustomEditorMode"
#define SUN_FIELD "theSun"
#define PACKET_TEXT 58
#define SPEED_TEXT 36
#define NAME_TEXT 28
#define SPEED_X -3.6f /* from the middle of the screen: right of the zombie count */
#define SPEED_Y .2f
#define SQUARE_W 1.3f
#define SQUARE_H 1.6f
#define SQUARE_UP .47f /* plants stand below the middle of their square */
#define SLOW 0.2f /* the speed of the game's slow mode */
#define KEEP_SPLIT_LABEL "Keep elemental Split Peas\n(don't upgrade them to Gatling Peas)"
