#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#if defined(__has_include)
#if __has_include(<netinet/tcp.h>)
#include <netinet/tcp.h>
#endif
#endif
#ifdef __WIIU__
#include <proc_ui/procui.h>   /* our own HOME-menu (ProcUI) callbacks, see home_release_cb() */
#include <SDL2/SDL_syswm.h>    /* OK / Cancel events of the Wii U software keyboard */
#endif
#define SCREEN_W 1280
#define SCREEN_H 720
#define TILE 48
#define MAX_COLS 28   /* spare width: every stage is 21 columns, the arrays are sized for up to 28 */
#define MAX_ROWS 31
#define NMAZES 8
#define CHERRY_IDX 6
static int ROWS = 23;   /* rows of the maze currently loaded */
static int COLS = 21;   /* columns of the maze currently loaded (21 for every stage) */
#define WORLD_W (COLS * TILE)
#define WORLD_H (ROWS * TILE)
static const int MAZE_ROWS[NMAZES] = { 23, 23, 27, 31, 23, 23, 22, 21 };
static const int MAZE_COLS[NMAZES] = { 21, 21, 21, 21, 21, 21, 21, 21 };
/* # wall, . pellet, o power pellet, - ghost door, P pac start, G ghost start (above the house door), x solid void (blocks movement like #, but is not drawn and does not join walls together) */
static const char *MAZES[NMAZES][MAX_ROWS] = {
/* maze 1 */ {
"#####################",
"#.........#.........#",
"#.###.###.#.###.###.#",
"#o###.###.#.###.###o#",
"#.###.###.#.###.###.#",
"#...................#",
"#.###.#.#####.#.###.#",
"#.....#...#...#.....#",
"#####.### # ###.#####",
"#####.#   G   #.#####",
"#####.# #---# #.#####",
"     .  #   #  .     ",
"#####.# ##### #.#####",
"#####.#   P   #.#####",
"#####.# ##### #.#####",
"#.........#.........#",
"#.###.###.#.###.###.#",
"#o..#..... .....#..o#",
"###.#.#.#####.#.#.###",
"#.....#...#...#.....#",
"#.#######.#.#######.#",
"#...................#",
"#####################",
},
/* maze 2 */ {
"#####################",
"#######...o...#######",
"#######.#####.#######",
"#####.....#.....#####",
"#####.###.#.###.#####",
"###...###. .###...###",
"###.#.###.#.###.#.###",
"#...#.....#.....#...#",
"#.###.### # ###.###.#",
"#...#.#   G   #.#...#",
"###.#.# #---# #.#.###",
"    ..  #   #  ..    ",
"###.#.# ##### #.#.###",
"#...#.#   P   #.#...#",
"#.###.# ##### #.###.#",
"#...#.....#.....#...#",
"###.#.###.#.###.#.###",
"###...###. .###...###",
"#####.###.#.###.#####",
"#####.....#.....#####",
"#######.#####.#######",
"#######...o...#######",
"#####################",
},
/* maze 3 */ {
"#####################",
"#######.......#######",
"#######.#####.#######",
"#.......#####.......#",
"#.###.#.#####.#.###.#",
"#.###o#.#####.#o###.#",
"#.###.#.#####.#.###.#",
"#.....#.......#.....#",
"# ###.#.#####.#.### #",
"#   #.....#.....#   #",
"### #.### # ###.# ###",
"### #.#   G   #.# ###",
"### #.# #---# #.# ###",
"    #.  #   #  .#    ",
"### #.# ##### #.# ###",
"### #.#   P   #.# ###",
"### #.# ##### #.# ###",
"#   #.....#.....#   #",
"# ###.###.#.###.### #",
"#  ...#... ...#...  #",
"###.#.#.#####.#.#.###",
"#...#o#.#####.#o#...#",
"#.###.#.#####.#.###.#",
"#.......#####.......#",
"#######.#####.#######",
"#######.......#######",
"#####################",
},
/* maze 4 */ {
"#####################",
"#...................#",
"#.###.#.#####.#.###.#",
"#.###.#...#...#.###.#",
"#.###.###.#.###.###.#",
"#....o#... ...#o....#",
"###.###.#####.###.###",
"###.#.....#.....#.###",
"###.#.###.#.###.#.###",
"###.#.#... ...#.#.###",
"###.#.#.#####.#.#.###",
"###. .#.......#. .###",
"### #.# ##### #.# ###",
"### #.#   G   #.# ###",
"### #.# #---# #.# ###",
"    #.  #   #  .#    ",
"### #.# ##### #.# ###",
"### #.#   P   #.# ###",
"### #.# ##### #.# ###",
"###. .#.......#. .###",
"###.#.#.#####.#.#.###",
"###.#.#... ...#.#.###",
"###.#.###.#.###.#.###",
"###.#.....#.....#.###",
"###.###.#####.###.###",
"#....o#... ...#o....#",
"#.###.###.#.###.###.#",
"#.###.....#.....###.#",
"#.###.#########.###.#",
"#...................#",
"#####################",
},
/* maze 5 */ {
"#####################",
"#......... .........#",
"#.###.#.#.#.#.#.###.#",
"#o###.#.#.#.#.#.###o#",
"#.###.#.#.#.#.#.###.#",
"#.....#...#...#.....#",
"#.###.#.#####.#.###.#",
"#.###.....#.....###.#",
"#.###.### # ###.###.#",
"#.....#   G   #.....#",
"#####.# #---# #.#####",
"     .  #   #  .     ",
"#####.# ##### #.#####",
"#.....#   P   #.....#",
"#.##### ##### #####.#",
"#.........#.........#",
"#.#####.#.#.#.#####.#",
"#...#. .#. .#. .#...#",
"#.#.#.#.#.#.#.#.#.#.#",
"#.#. o#. .#. .#o .#.#",
"#.#.#.#.#.#.#.#.#.#.#",
"#...#. .#. .#. .#...#",
"#####################",
},
/* maze 6 */ {
"#####################",
"#######   .   #######",
"####### #.#.# #######",
"#####   .....   #####",
"##### #.#.#.#.# #####",
"###   ....o....   ###",
"### #.#.#.#.#.#.# ###",
"    .............    ",
"###.#.# # # # #.#.###",
"# ....    G    .... #",
"# #.#.# #---# #.#.# #",
"# ....  #   #  .... #",
"# #.#.# ##### #.#.# #",
"# ....    P    .... #",
"###.#.# # # # #.#.###",
"    .............    ",
"### #.#.#.#.#.#.# ###",
"###   ....o....   ###",
"##### #.#.#.#.# #####",
"#####   .....   #####",
"####### #.#.# #######",
"#######   .   #######",
"#####################",
},
/* maze 7 */ {
"#####################",
"#.....#.......#.....#",
"#o###.#.#####.#.###o#",
"#...................#",
"###.#.###.#.###.#.###",
"###.#.###.#.###.#.###",
"   .#.....#.....#.   ",
"###.### ##### ###.###",
"###.      G      .###",
"###.### #---# ###.###",
"###.#   #   #   #.###",
"###.# # ##### # #.###",
"   .  #       #  .   ",
"###.##### # #####.###",
"###.....  #  .....###",
"###.###.#####.###.###",
"#.........P.........#",
"#.###.###.#.###.###.#",
"#o###.#...#...#.###o#",
"#.###.#.#####.#.###.#",
"#...................#",
"#####################",
},
/* maze 8 */ {
"#####################",
"########.....########",
"#o.......###.......o#",
"#.##.##.#####.##.##.#",
"#.......#...#.......#",
"#.#####...#...#####.#",
"#.#... .#####. ...#.#",
"#.#.###   G   ###.#.#",
"#.#...  #---#  ...#.#",
"#.##### #   # #####.#",
"   ..## ##### ##..   ",
"#.##..         ..##.#",
"#.####.##.#.##.####.#",
"#......##...##......#",
"#.####..#####..####.#",
"#...###...P...###...#",
"#.#..##.#####.##..#.#",
"#.##....#...#....##.#",
"#o.####.#.#.#.####.o#",
"##........#........##",
"#####################",
},
};
#define NGHOSTS 3
#define SHOW_FPS 0   /* 1 = yellow FPS / worst-frame-time readout in the TV corner; set 0 to hide */
#define PSEUDO_3D 1   /* default for the "3D ghost view" setting */
static const char *fps_txt = "";
static char time_txt[80] = "";   /* worst ms per part of the frame over the last half second */
static void frame_time(int part, Uint64 *mark) {   /* parts: 0 logic, 1 TV drawing, 2 GamePad drawing, 3 swap (includes the vsync wait) */
    static Uint32 worst[4], t0;
    Uint64 now = SDL_GetPerformanceCounter();
    Uint32 ms = (Uint32)((now - *mark) * 1000 / SDL_GetPerformanceFrequency());
    *mark = now;
    if (ms > worst[part]) worst[part] = ms;
    if (part == 3 && SDL_GetTicks() - t0 >= 500) {
        snprintf(time_txt, sizeof time_txt, "LOGIC %u  TV %u  PAD %u  SWAP %u", (unsigned)worst[0], (unsigned)worst[1], (unsigned)worst[2], (unsigned)worst[3]);
        memset(worst, 0, sizeof worst); t0 = SDL_GetTicks();
    }
}
static bool opt_fps = SHOW_FPS ? true : false, opt_3d = PSEUDO_3D ? true : false;   /* runtime settings (Options panel) */
static volatile int opt_bgm = 50, opt_sfx = 50;   /* Options sliders, 0..100; 50 = the old fixed volume (the mixer thread reads these) */
#define NPLAYERS 4
static int exit_tx = 10, house_ty = 12, fruit_tx = 10, fruit_ty = 17, maze_idx = 0;
static int maze_count(void);   /* number of selectable stages */
static void maze_clamp(void);
#define HOUSE_TY house_ty
#define EXIT_TX  exit_tx
static char maze[MAX_ROWS][MAX_COLS];
static unsigned char tun_l[MAX_ROWS], tun_r[MAX_ROWS];   /* slow-zone depth (tiles) from the left / right edge on each tunnel row, 0 = not a tunnel row */
static bool pellet[MAX_ROWS][MAX_COLS];
static bool power[MAX_ROWS][MAX_COLS];
static int pellets_left, pellets_total;
static int pac_start_tx, pac_start_ty, ghost_start_tx, ghost_start_ty;
/* Speeds are in 1/100 px per 60 Hz frame (step_actor moves 1 px at a time, so turns stay on the tile grid).
   Pac-Man Vs. physics: Pac-Man is slightly SLOWER than the ghosts (no arcade-style edge for him), ghosts are slowed
   when they turn blue, and Pac-Man gets a burst of speed while the power pellet is active. Tweak these four numbers. */
#define PAC_SPEED         280   /* ~3.5 tiles/s */
#define GHOST_SPEED       300   /* ~7% faster than Pac-Man */
#define FRIGHT_SPEED      180   /* blue ghosts are slowed right down (60% of normal) */
#define PAC_POWER_SPEED   340   /* Pac-Man's burst while the power pellet lasts (~+20%) */
/* Tunnel slowdown (arcade Pac-Man / Pac-Man Vs.): ghosts crawl through the side tunnels while Pac-Man keeps his full speed there.
   The Pac-Man Dossier gives ghost tunnel speed as 40/45/50% of max against a normal ghost speed of 75/85/95%, i.e. a constant ~53%
   of the ghost's normal speed, and that slow zone covers the whole tunnel mouth (not just the wrap itself) on both sides of the maze.
   A frightened ghost uses the tunnel speed too if it is lower (the arcade's tunnel speed overrides the fright speed). */
#define GHOST_TUNNEL_PCT        53    /* % of GHOST_SPEED a ghost moves at inside a tunnel */
#define TUNNEL_MIN_TILES         2    /* tunnel zone depth from each screen edge, in tiles (1 = just the very last tile): ghosts slow down AND fade to black inside it */
#define TUNNEL_SLOWS_EYES        0    /* 1 = eaten ghosts (eyes) are slowed in tunnels as well */
#define FRIGHT_FRAMES   420
#define FRIGHT_FLASH    150
#define RESPAWN_FRAMES  150
#define READY_FRAMES     90
#define PTS_PELLET   10
#define PTS_POWER    50
#define PTS_GHOST   200
#define PTS_FRUIT   400   /* every fruit is worth the same */
static const int TARGETS[3] = { 7000, 10000, 15000 };
#define FRUIT_FRAMES 600
#define FRUIT_SPAWNS 4   /* fruits per maze (was 2); they appear after 20 / 40 / 60 / 80 % of the pellets are eaten */
static int FRUIT_AT[FRUIT_SPAWNS] = { 40, 80, 120, 160 };   /* recomputed per maze from the pellet total */
#define VIEW_SMALL 4
#define VIEW_BIG   8
#define VIEW_BIG_FRAMES 600
#define TRAIL_LENGTH 20
/* ---- game-feel tuning (frames are 60 Hz ticks) ---- */
#define EAT_FREEZE_FRAMES    30   /* hit-stop when Pac-Man eats a ghost; the score pops up where the ghost was */
#define DEATH_FREEZE_FRAMES  death_freeze   /* everything stops when Pac-Man is caught (long enough for the 'excellent <colour>' voice)... */
#define DEATH_ANIM_FRAMES    death_anim     /* ...then the death animation plays (ghosts hidden); length depends on the skin... */
/* Dig Dug death: lasts exactly as long as digdugdie.wav. The parts below are percentages of that time (the poof gets the rest). */
#define DD_DEATH_FACE_PCT    25   /* standing, facing the way he was going */
#define DD_DEATH_FALL_PCT    40   /* the 3 falling frames */
#define DD_DEATH_LIE_PCT     15   /* on the floor */
#define DEATH_HOLD_FRAMES    24   /* ...then an empty beat before the role swap */
#define DEATH_TOTAL          (DEATH_FREEZE_FRAMES + DEATH_ANIM_FRAMES + DEATH_HOLD_FRAMES)
#define FRUIT_POPUP_FRAMES   75
#define EYES_SPEED          600   /* eaten ghosts run home at 6 px/frame (same 1/100 px units as above) */
#define INPUT_BUFFER_FRAMES   8   /* a tapped direction is remembered this long */
#define CORNER_SLACK          9   /* px: you may turn this early/late at a junction (cornering) */
#define STICK_DEADZONE    12000
#define FADE_STEP            12   /* screen fade speed, alpha per frame (255 = full) */
#define FREEZE_HIDE_PAC       0   /* 1 = hide Pac-Man during the eat-ghost freeze like the arcade */
#define MIX_QUEUE_CHUNKS      6   /* audio queue depth: lower = less sfx lag, higher = safer vs crackle */
static int trail_x[TRAIL_LENGTH];
static int trail_y[TRAIL_LENGTH];
static int trail_idx = 0;
typedef struct { int x, y, dx, dy, wx, wy, speed, target_speed, face_x, face_y, bt; bool human; int lt_x, lt_y; int sub; } Actor;
typedef struct { Actor a; int house_timer; bool in_house, leaving, scared, eaten, neutral; int view_timer; float zoom; } Ghost;
enum { ST_MENU, ST_PLAYER_SELECT, ST_SCORE_SELECT, ST_ROLE, ST_PLAY, ST_TAKE, ST_DYING, ST_OVER, ST_MAZE_SELECT, ST_SETTINGS, ST_RESULTS, ST_WINNER, ST_ONLINE, ST_SETUP, ST_CUSTOMIZE, ST_SHOP };
static int state = ST_MENU, target_idx = 0, score[NPLAYERS], pac_player, ghost_player[NGHOSTS], winner;
static int player_count = 3;
static bool net_match = false;   /* true while an ONLINE match is running (set by net_begin_match, cleared when back at the main menu) */
static int net_rules = 0, net_skin[4], net_hat[4];   /* this match's house rules and every player's outfit, identical on all consoles */
static int net_my_slot = 0, net_saved_players = 3;   /* which player (0 = host ... 3) this console controls online; the local player_count to restore afterwards */
static int connected_pads = 0;
static bool ghost_is_cpu[NGHOSTS];
static Actor pac;
static Ghost ghosts[NGHOSTS];
static int fright_timer, ready_timer, death_timer;
static int death_freeze = 60;
static int death_anim = 72;      /* set at every catch: 72 normally, the length of the death sound with the Dig Dug / Galaga skins */
#define WIN_LETTER_START  30   /* WINNER screen: frame the first letter appears (the champion voice starts here too) */
#define WIN_LETTER_GAP    24   /* frames between letters (each one fires a confetti burst) */
static int res_timer = 0;    /* frames since the results / winner screen appeared */
static int over_timer = 0;   /* frames since the match ended (drives the GAME CLEARED screen) */
static int freeze_timer = 0;
/* ================= SOLO MODE (1 human vs 3 COM ghosts) =================
   The old solo game had grey, harmless COM ghosts, so it was only "eat everything". Now the three ghosts are real (red / pink / cyan, each
   with its own arcade-style targeting), you have lives, the ghosts alternate between scattering to their corners and hunting you, and every
   cleared maze makes the next one faster and meaner. Reach the match goal score to win. All the numbers below are meant to be tweaked. */
#define SOLO_LIVES            3      /* lives at the start of a run */
#define SOLO_MAX_LIVES        5      /* extra lives stop here */
#define SOLO_1UP_EVERY     4000      /* an extra life every this many points */
#define SOLO_GHOST_BASE     255      /* ghost speed on maze 1 (Pac-Man is 280, so you can out-run them at first)... */
#define SOLO_GHOST_STEP       7      /* ...+7 for every maze cleared... */
#define SOLO_GHOST_CAP      300      /* ...up to the versus-mode ghost speed */
#define SOLO_ELROY_BONUS     12      /* the red ghost speeds up when few pellets are left (arcade "Cruise Elroy") */
#define SOLO_ELROY_PCT       25      /* ...once fewer than this % of the pellets remain */
#define SOLO_FRIGHT_MIN     240      /* blue time shrinks by 30 frames per maze, never below this */
#define SOLO_FRIGHT_STEP     30
#define SOLO_CLEAR_BONUS   1600      /* maze cleared (same as versus) */
#define SOLO_CLEAR_FRAMES    90      /* the world holds this long after the last pellet */
static int solo_lives = 3, solo_level = 1, solo_next_1up = 4000, solo_clear_t = 0;
static int solo_wave_t = 0, solo_wave_i = 0, solo_combo = 0;   /* scatter/chase wave timer + index, ghosts eaten with the current power pellet */
static bool solo_lost = false, solo_go_pending = false;
static bool solo_mode(void);
/* scatter / chase schedule in frames (even index = scatter, odd = chase, 0 = chase for the rest of the maze); scatter gets shorter each maze */
static int solo_wave_len(int i) {
static const int W[8] = { 420, 1200, 420, 1200, 300, 1200, 300, 0 };
int n = W[i < 7 ? i : 7];
if (n && !(i & 1)) { n -= (solo_level - 1) * 45; if (n < 120) n = 120; }
return n;
}
static bool solo_scatter(void) { return solo_wave_i < 7 && !(solo_wave_i & 1); }
static int solo_fright_frames(void) { int f = FRIGHT_FRAMES - SOLO_FRIGHT_STEP * (solo_level - 1); return f < SOLO_FRIGHT_MIN ? SOLO_FRIGHT_MIN : f; }
/* every wave change, the hunting ghosts turn around (like the arcade) */
static void solo_wave_tick(void) {
int wl = solo_wave_len(solo_wave_i);
if (wl == 0 || ++solo_wave_t < wl) return;
solo_wave_t = 0; solo_wave_i++;
for (int i = 0; i < NGHOSTS; i++) {
Ghost *g = &ghosts[i];
if (g->in_house || g->eaten || g->scared) continue;
if (g->a.dx || g->a.dy) { g->a.wx = -g->a.dx; g->a.wy = -g->a.dy; }
}
}
static unsigned freeze_mask = 0, gframe = 0, pac_anim = 3;
#define MAX_POPUPS 6
typedef struct { int x, y, pts, t, dur, rise; Uint8 r, g, b; } Popup;
static Popup popups[MAX_POPUPS];
#define FRUIT_FX_FRAMES 50
static int catch_ghost = -1, catch_px = 0, catch_py = 0;   /* who caught Pac-Man and where (TV effects) */
static int fruit_fx_t = 0;   /* TV-only sparkle burst after Pac-Man eats a fruit */
static int eyes_dist[MAX_ROWS][MAX_COLS];
static int role_n, role_list[NPLAYERS], role_cur, role_hop, role_total, role_phase, role_timer;
static int pad_of_player[NPLAYERS] = { 0, 1, 2, 3 };
#define ROLE_HOLD_FRAMES   60
#define ZOOM_FRAMES        275   /* intro.wav is ~4.58s: camera zoom lasts as long as the jingle */
#define READY_VO_FRAMES     75   /* 32.wav ("ready") is ~1.21s */
#define GO_PAUSE_FRAMES     30   /* silent beat between "ready" and "go" */
static float intro_zoom = 1.0f;
#define TAKE_DIFF_START    15    /* +/- point difference pops up under the two players' scores */
#define TAKE_COUNT_START   75    /* ...then the scores count up/down to their new values... */
#define TAKE_COUNT_END    150
#define TAKE_PASS_START   175    /* ...then the Game Boy Advance is passed (pass.wav plays once from here) */
#define TAKE_PASS_END     330   /* pass takes 155 frames (was 70) */
#define EXCELLENT_LEAD    180    /* the EXCELLENT card appears up to 3 s earlier than before; it still leaves at the same moment */
static int take_timer, take_from, take_to;
static int take_old[NPLAYERS], take_new[NPLAYERS];
static bool fruit_on, fruit_spawned[FRUIT_SPAWNS];
static int fruit_timer;
#define FRUIT_KINDS 8   /* cherry, strawberry, orange, apple, melon, galaxian, bell, key */
#define GULP_VOICE_DELAY 30   /* 60 Hz frames = 0.5 s */
static int fruit_kind, fruit_count, gulp_voice_t;   /* which fruit is out, how many have spawned this match, delay before gulp_voice.wav */
static unsigned frame;
static int fade_alpha = 255;
static int fade_dir = 2;
static bool solo_respawn_pending = false;   /* solo: death animation done -> fade to black -> reset the maze -> fade in with READY / GO */
static void solo_respawn_apply(void);
/* ---- ACHIEVEMENTS: the counters the achievements watch + the hooks the game calls (all the real code is further down, next to the profile code) ---- */
enum { STAT_PELLETS, STAT_POWERS, STAT_GHOSTS, STAT_COMBO, STAT_FRUITS, STAT_GHOST_FRUIT, STAT_CATCHES, STAT_DEATHS, STAT_MAZES, STAT_MATCHES, STAT_WINS,
       STAT_STAGES, STAT_SOLO_BEST, STAT_SOLO_LEVEL, STAT_ONLINE, STAT_ONLINE_WINS, STAT_CHATS, STAT_STYLE, STAT_BOUGHT, STAT_ACH, STAT_N };
static void ach_stat_add(int stat, int n);
static void ach_stat_max(int stat, int v);
static void ach_match_started(void);
static int ach_combo = 0;   /* ghosts eaten on the current power pellet */
static bool ach_local_pac(void) { return !net_match || pac_player == net_my_slot; }   /* offline every human shares the console; online only my own Pac-Man counts */
static int next_state = ST_MENU;
static const Uint8 GHOST_COL[NGHOSTS][3] = {
{ 255,   0,   0 },
{ 255, 184, 255 },
{   0, 230, 255 },
};
static const Uint8 PLAYER_COL[NPLAYERS][3] = {
{ 255,   0,   0 },
{   0, 230, 255 },
{ 255, 184, 255 },
{   0, 255,   0 },
};
static SDL_GameController *pads[8];
static SDL_Renderer *tvRen = NULL;
static SDL_Renderer *drcRen = NULL;
static SDL_Texture *tex_sprites_tv = NULL;
static SDL_Texture *tex_sprites_drc = NULL;
static SDL_Texture *tex_ui_tv = NULL;
#define AUDIO_FREQ     44100
#define AUDIO_FORMAT   AUDIO_S16SYS
#define AUDIO_CHANNELS 2
#define AUDIO_CHUNK    512
#define MAX_SFX        8
#define SFX_UI_SELECT  6
#define SFX_UI_SCROLL  7
#define SFX_UI_BACK    8
#define MUSIC_VOLUME  0.14f   /* menu music (was 0.30) so the menu sfx stand out */
#define SFX_VOLUME    0.32f
#define SIREN_VOLUME  0.20f
#define POWER_SIREN_VOLUME 0.07f   /* scared-ghost loop (was 0.14, originally 0.28) */
#define CHOMP_VOLUME       0.12f   /* waka-waka pellet chomp (was 0.22) */
#define POWER_BLIP_VOLUME  0.20f   /* one-shot played on the pellet (was 0.32) */
#define UI_SFX_VOLUME 0.15f
#define VO_VOLUME     0.50f
typedef struct { Uint8 *data; Uint32 len; } Wav;
static Wav wav_chomp, wav_eat_ghost, wav_death, wav_power, wav_spawn, wav_fruit, wav_intro;
static Wav wav_intro2, wav_intro3;   /* intro_music2.wav / intro_music3.wav: the other two menu tracks (wav_intro is track 1) */
static Wav wav_voice_intro, wav_voice_fruit, wav_voice_power;
static Wav wav_gulp, wav_gulp_voice;
static Wav wav_ending;         /* ending.wav: fanfare that plays when the match is won */
static Wav wav_excellent[4];   /* excellent_red / cyan / pink / green, indexed by the catching player */
static Wav wav_ui_select, wav_ui_scroll, wav_ui_back;
static Wav wav_siren;
static Wav wav_pass;
static Wav wav_ach;            /* coin_credit.wav: plays with every achievement popup */
static Wav wav_intro_jingle;
static Wav wav_dd_start, wav_dd_die;   /* digdugintro.wav / digdugdie.wav: the Dig Dug skin's start jingle / death sound */
static Wav wav_ga_start, wav_ga_die;   /* galagaintro.wav / galagadie.wav: the Galaga skin */
static Wav wav_rx_start, wav_rx_crash;   /* rallyx_start.wav / rallyx_crash.wav: used instead of the intro jingle / death sound while Pac-Man wears the Rally-X skin */
static Wav wav_mario_ready;
static Wav wav_mario_go;
/* announcer lines (pure audio; none of them touches the simulation, so online lockstep stays in sync) */
static Wav wav_v_gogogo, wav_v_youcan, wav_v_500, wav_v_1k, wav_v_10dots, wav_v_notgood, wav_v_pacfruit, wav_v_congrats;
static Wav wav_v_champ[4];     /* red / blue / pink / green _champion.wav, indexed by the winning player */
static Wav wav_v_gotfruit[4];  /* red / blue / pink / green gotafruit.wav, indexed by the ghost's player */
static Wav wav_v_ohno[3];      /* ohno1..3.wav */
static SDL_mutex *sfx_mutex = NULL;
typedef struct {
const Sint16 *samples;
Uint32        frames;
Uint32        pos;
float         volume;
bool          active;
} Voice;
static Voice sfx_voices[MAX_SFX];
static const Sint16 *normal_siren_samples = NULL;
static Uint32        normal_siren_frames  = 0;
static Uint32        normal_siren_pos     = 0;
static bool          normal_siren_active  = false;
#define PASS_VOLUME 0.35f
static const Sint16 *power_siren_samples = NULL;
static Uint32        power_siren_frames  = 0;
static Uint32        power_siren_pos     = 0;
static bool          power_siren_active  = false;
static const Sint16 *vo_samples = NULL;
static Uint32        vo_frames  = 0;
static Uint32        vo_pos     = 0;
static float         vo_volume  = 0.0f;
static bool          vo_active  = false;
/* ending.wav one-shot with its own fade-out (it fades over its last END_FADE_SEC seconds, or quickly if the player leaves early) */
#define END_VOLUME    0.50f
#define END_FADE_SEC  1.6f
static const Sint16 *end_samples = NULL;
static Uint32        end_frames = 0, end_pos = 0, end_fade_start = 0, end_fade_len = 1;
static bool          end_active = false;
static const Sint16 *music_samples = NULL;
static Uint32        music_frames  = 0;
static Uint32        music_pos     = 0;
static float         music_volume  = MUSIC_VOLUME;
static bool          music_active  = false;
static bool          music_fading  = false;
static float         music_fade_step = 0.0f;
/* ---- per-stage background music. Stage 0 (original Pac-Man) has none. Only ONE track is held in RAM at a time
   (loaded when a match starts), so big wavs do not eat memory. Put these files next to the other wavs: ---- */
#define STAGE_MUSIC_VOLUME 0.20f   /* tune me: 0.0 .. 1.0 */
#define STAGE_MUSIC_REPLACES_SIREN 1   /* 1 = no police-siren loop on stages that have music; 0 = siren plays under the music */
static const char *STAGE_MUSIC_FILE[NMAZES] = {
NULL,                       /* 0 Original Pac-Man: no music */
"music_panic_pier.wav",     /* 1 Panic Pier */
"music_frantic_forest.wav", /* 2 Frantic Forest */
"music_rip_park.wav",       /* 3 R.I.P. Park */
"music_manic_manor.wav",    /* 4 Manic Manor */
"music_haunted_hall.wav",   /* 5 Haunted Hall */
NULL,                       /* 6 Cherry Chase: no music track yet (siren plays); drop a wav in and put its name here */
"space.wav",                /* 7 Spooky Spaceship */
};
static Sint16 *      stage_samples = NULL;
static Uint32        stage_frames  = 0;
static Uint32        stage_pos     = 0;
static float         stage_volume  = STAGE_MUSIC_VOLUME;
static bool          stage_active  = false;
static bool          stage_fading  = false;
static float         stage_fade_step = 0.0f;
static int           stage_loaded_idx = -1;   /* which maze's track is currently in RAM (-1 = none) */
static SDL_AudioDeviceID audio_device = 0;
static SDL_Thread       *mixer_thread = NULL;
static volatile bool     mixer_running = false;
static volatile bool     mixer_parked = false;   /* set by the mixer thread while it idles in audio_hold, so the HOME callback knows it is clear of SDL audio */
static volatile bool     audio_hold = false;   /* true while the app is in the background (HOME menu): the mixer thread must not touch SDL audio then */
static inline Sint16 hard_clip(int32_t x) {
if (x > 32767) return 32767;
if (x < -32768) return -32768;
return (Sint16)x;
}
#define MIX_UNITY (255.0f / 128.0f)
static inline void mix_in(int32_t *acc, const Sint16 *src, Uint32 frames, float gain) {
int g = (int)(gain * MIX_UNITY * 256.0f);
for (Uint32 i = 0; i < frames * 2; i++) acc[i] += ((int32_t)src[i] * g) >> 8;
}
/* length in 60 Hz ticks without the silence at the end (0 = not loaded); sounds are 16-bit stereo after load_wav */
static int sound_ticks(const Wav *w) {
    if (!w->data) return 0;
    const Sint16 *v = (const Sint16 *)w->data;
    Uint32 n = w->len / 2;
    while (n > 0 && v[n - 1] > -200 && v[n - 1] < 200) n--;
    return (int)((n / 2) * 60u / AUDIO_FREQ);
}
static void load_wav(const char *filename, Wav *out) {
out->data = NULL; out->len = 0;
SDL_AudioSpec spec; Uint8 *data = NULL; Uint32 data_len = 0;
if (!SDL_LoadWAV(filename, &spec, &data, &data_len)) {
SDL_Log("load_wav: cannot open %s: %s", filename, SDL_GetError());
return;
}
SDL_AudioCVT probe;
int needed = SDL_BuildAudioCVT(&probe, spec.format, spec.channels, spec.freq,
AUDIO_FORMAT, AUDIO_CHANNELS, AUDIO_FREQ);
if (needed < 0) {
SDL_Log("load_wav: BuildAudioCVT failed for %s", filename);
SDL_FreeWAV(data); return;
}
if (needed == 0) {
out->data = data;
out->len  = data_len;
} else {
SDL_AudioCVT cvt = probe;
cvt.len = (int)data_len;
cvt.buf = (Uint8 *)SDL_malloc((size_t)data_len * (size_t)cvt.len_mult);
if (!cvt.buf) { SDL_FreeWAV(data); return; }
SDL_memcpy(cvt.buf, data, data_len);
SDL_FreeWAV(data);
if (SDL_ConvertAudio(&cvt) < 0) {
SDL_Log("load_wav: ConvertAudio failed for %s", filename);
SDL_free(cvt.buf); return;
}
out->data = cvt.buf;
out->len  = (Uint32)cvt.len_cvt;
}
out->len &= ~3u;
if (out->len >= 64) {
Sint16 *s16 = (Sint16 *)out->data;
Uint32 n_frames = out->len / 4;
Sint64 sum_l = 0, sum_r = 0;
for (Uint32 i = 0; i < n_frames; i++) {
sum_l += s16[i * 2 + 0];
sum_r += s16[i * 2 + 1];
}
Sint16 mean_l = (Sint16)(sum_l / (Sint64)n_frames);
Sint16 mean_r = (Sint16)(sum_r / (Sint64)n_frames);
for (Uint32 i = 0; i < n_frames; i++) {
Sint32 l = s16[i * 2 + 0] - mean_l;
Sint32 r = s16[i * 2 + 1] - mean_r;
if (l >  32767) l =  32767; else if (l < -32768) l = -32768;
if (r >  32767) r =  32767; else if (r < -32768) r = -32768;
s16[i * 2 + 0] = (Sint16)l;
s16[i * 2 + 1] = (Sint16)r;
}
Uint32 fade_len = (AUDIO_FREQ * 3) / 1000;
if (fade_len > n_frames / 2) fade_len = n_frames / 2;
for (Uint32 i = 0; i < fade_len; i++) {
float g = (float)i / (float)fade_len;
s16[i * 2 + 0] = (Sint16)(s16[i * 2 + 0] * g);
s16[i * 2 + 1] = (Sint16)(s16[i * 2 + 1] * g);
Uint32 j = n_frames - 1 - i;
s16[j * 2 + 0] = (Sint16)(s16[j * 2 + 0] * g);
s16[j * 2 + 1] = (Sint16)(s16[j * 2 + 1] * g);
}
}
if (out->len < 4) { SDL_free(out->data); out->data = NULL; out->len = 0; }
else SDL_Log("load_wav: %s ok (%u bytes)", filename, out->len);
}
static void free_wav(Wav *w) { if (w->data) SDL_free(w->data); w->data = NULL; w->len = 0; }
static void play_sfx(const Wav *w, float volume) {
if (!w->data || w->len < 4 || !audio_device) return;
SDL_LockMutex(sfx_mutex);
int slot = -1;
for (int i = 0; i < MAX_SFX; i++) if (!sfx_voices[i].active) { slot = i; break; }
if (slot < 0) {
Uint32 worst = UINT32_MAX;
for (int i = 0; i < MAX_SFX; i++) {
Uint32 rem = sfx_voices[i].frames - sfx_voices[i].pos;
if (rem < worst) { worst = rem; slot = i; }
}
}
Voice *v = &sfx_voices[slot];
v->samples = (const Sint16 *)w->data;
v->frames  = w->len / 4;
v->pos     = 0;
v->volume  = volume < 0 ? 0 : volume > 1 ? 1 : volume;
v->active  = true;
SDL_UnlockMutex(sfx_mutex);
}
static void stop_sfx_wav(const Wav *w) {   /* cut any playing one-shot voice that uses this wav */
if (!w->data || !sfx_mutex) return;
SDL_LockMutex(sfx_mutex);
for (int i = 0; i < MAX_SFX; i++) if (sfx_voices[i].active && sfx_voices[i].samples == (const Sint16 *)w->data) sfx_voices[i].active = false;
SDL_UnlockMutex(sfx_mutex);
}
static void play_sfx_named(int idx) {
switch (idx) {
case 0: play_sfx(&wav_chomp,     CHOMP_VOLUME); break;
case 1: play_sfx(&wav_eat_ghost, SFX_VOLUME); break;
case 2: play_sfx(&wav_death,     0.55f);      break;
case 3: play_sfx(&wav_power,     POWER_BLIP_VOLUME); break;
case 4: play_sfx(&wav_spawn,     0.40f);      break;
case 5: play_sfx(&wav_fruit,     SFX_VOLUME); break;
case 6: play_sfx(&wav_ui_select, UI_SFX_VOLUME); break;
case 7: play_sfx(&wav_ui_scroll, UI_SFX_VOLUME); break;
case 8: play_sfx(&wav_ui_back,   UI_SFX_VOLUME); break;
case 9: play_sfx(&wav_pass,     PASS_VOLUME); break;   /* pass.wav: one-shot when the Game Boy starts moving */
}
}
static void play_vo(const Wav *w, float volume) {
if (!w->data || w->len < 4 || !audio_device) return;
SDL_LockMutex(sfx_mutex);
vo_samples = (const Sint16 *)w->data;
vo_frames  = w->len / 4;
vo_pos     = 0;
vo_volume  = volume < 0 ? 0 : volume > 1 ? 1 : volume;
vo_active  = true;
SDL_UnlockMutex(sfx_mutex);
}
static bool vo_busy(void) { return vo_active; }
static unsigned say_rand(void) { Uint32 t = SDL_GetTicks(); t ^= t << 13; t ^= t >> 17; t ^= t << 5; return t * 2654435761u >> 8; }   /* not rand(): must not disturb the simulation's random numbers */
static void say(const Wav *w) { if (w && w->data && !vo_busy()) play_vo(w, VO_VOLUME); }   /* ambient line: never cuts another voice */
static void say_now(const Wav *w) { if (w && w->data) play_vo(w, VO_VOLUME); }              /* event line: takes the voice slot */
static int say_notgood_cool = 0, pac_alive_t = 0;   /* pac_alive_t: frames Pac-Man has survived since the round (re)started */
#define SURVIVE_FRAMES (60 * 45)
static bool say_500 = false, say_1k = false, say_10 = false, say_100 = false, say_50 = false;
static int clear_hold = 0;   /* clear_hold: versus, frames the game stays frozen on "congratulations" after Pac-Man clears the maze (fixed length: part of the simulation) */
#define CLEAR_HOLD_FRAMES 150
static void voice_match_reset(void) { say_500 = say_1k = say_10 = say_100 = say_50 = false; say_notgood_cool = 0; pac_alive_t = 0; clear_hold = 0; }
static void start_normal_siren(void) {
if (!wav_siren.data) return;
SDL_LockMutex(sfx_mutex);
normal_siren_samples = (const Sint16 *)wav_siren.data;
normal_siren_frames  = wav_siren.len / 4;
normal_siren_pos     = 0;
normal_siren_active  = true;
SDL_UnlockMutex(sfx_mutex);
}
static void stop_normal_siren(void) {
SDL_LockMutex(sfx_mutex);
normal_siren_active = false;
SDL_UnlockMutex(sfx_mutex);
}
static void start_power_siren(void) {
if (!wav_power.data) return;
SDL_LockMutex(sfx_mutex);
power_siren_samples = (const Sint16 *)wav_power.data;
power_siren_frames  = wav_power.len / 4;
power_siren_pos     = 0;
power_siren_active  = true;
SDL_UnlockMutex(sfx_mutex);
}
static void stop_power_siren(void) {
SDL_LockMutex(sfx_mutex);
power_siren_active = false;
SDL_UnlockMutex(sfx_mutex);
}
/* silence everything except the bgm (stage music / menu music): one-shots, voice lines, both sirens and any ending fanfare */
static void stop_all_sfx(void) {
if (!sfx_mutex) return;
SDL_LockMutex(sfx_mutex);
for (int i = 0; i < MAX_SFX; i++) sfx_voices[i].active = false;
vo_active = false;
normal_siren_active = false;
power_siren_active = false;
end_active = false;
SDL_UnlockMutex(sfx_mutex);
}
static void play_ending(void) {
if (!wav_ending.data || wav_ending.len < 4 || !audio_device) return;
SDL_LockMutex(sfx_mutex);
end_samples = (const Sint16 *)wav_ending.data;
end_frames  = wav_ending.len / 4;
end_pos     = 0;
end_fade_len = (Uint32)(END_FADE_SEC * (float)AUDIO_FREQ);
if (end_fade_len > end_frames / 2) end_fade_len = end_frames / 2;
if (end_fade_len < 1) end_fade_len = 1;
end_fade_start = end_frames - end_fade_len;
end_active = true;
SDL_UnlockMutex(sfx_mutex);
}
static void ending_fade_now(float seconds) {   /* player left the screen early: fade the fanfare out quickly instead of cutting it */
if (!end_active || !sfx_mutex) return;
SDL_LockMutex(sfx_mutex);
Uint32 len = (Uint32)(seconds * (float)AUDIO_FREQ); if (len < 1) len = 1;
if (end_pos < end_fade_start) {
end_fade_start = end_pos;
end_fade_len = len;
} else {   /* already fading: only shorten it */
Uint32 done = end_pos - end_fade_start, left = end_fade_len > done ? end_fade_len - done : 1;
if (left > len) { end_fade_start = end_pos; end_fade_len = len; }
}
SDL_UnlockMutex(sfx_mutex);
}
static void start_menu_music(void) {
/* MODERN UI on: only intro_music2.wav. MODERN UI off: only intro_music.wav. */
const Wav *w = &wav_intro2;
if (!w->data || w->len < 4) return;
SDL_LockMutex(sfx_mutex);
music_samples   = (const Sint16 *)w->data;
music_frames    = w->len / 4;
music_pos       = 0;
music_volume    = MUSIC_VOLUME;
music_active    = true;
music_fading    = false;
music_fade_step = 0.0f;
SDL_UnlockMutex(sfx_mutex);
}
static void fade_out_menu_music(float seconds) {
if (!music_active || music_fading) return;
SDL_LockMutex(sfx_mutex);
float chunks_per_sec = (float)AUDIO_FREQ / (float)AUDIO_CHUNK;
music_fade_step = music_volume / (seconds * chunks_per_sec);
music_fading    = true;
SDL_UnlockMutex(sfx_mutex);
}
static Wav wav_stage_music;
static void stage_music_unload(void) {
SDL_LockMutex(sfx_mutex);
stage_active = false; stage_fading = false; stage_samples = NULL; stage_frames = 0;
SDL_UnlockMutex(sfx_mutex);
free_wav(&wav_stage_music);
stage_loaded_idx = -1;
}
/* call when a match is set up: loads the track for that stage (or frees the old one) */
static void stage_music_load(int idx) {
if (idx == stage_loaded_idx) return;
stage_music_unload();
if (idx < 0 || idx >= NMAZES || !STAGE_MUSIC_FILE[idx]) return;
char path[256];
snprintf(path, sizeof path, "fs:/vol/content/%s", STAGE_MUSIC_FILE[idx]);
load_wav(path, &wav_stage_music);
stage_loaded_idx = idx;   /* remembered even if the file is missing, so we do not retry the SD card every match */
}
static bool stage_music_ready(int idx) { return stage_loaded_idx == idx && wav_stage_music.data && wav_stage_music.len >= 64; }
static void stage_music_play(int idx) {
if (stage_active || !stage_music_ready(idx) || !audio_device) return;
SDL_LockMutex(sfx_mutex);
stage_samples = (Sint16 *)wav_stage_music.data;
stage_frames  = wav_stage_music.len / 4;
stage_pos     = 0;
stage_volume  = STAGE_MUSIC_VOLUME;
stage_fading  = false;
stage_active  = true;
SDL_UnlockMutex(sfx_mutex);
}
static void stage_music_fade(float seconds) {
if (!stage_active || stage_fading) return;
SDL_LockMutex(sfx_mutex);
float chunks_per_sec = (float)AUDIO_FREQ / (float)AUDIO_CHUNK;
stage_fade_step = stage_volume / (seconds * chunks_per_sec);
stage_fading    = true;
SDL_UnlockMutex(sfx_mutex);
}
static void stage_music_stop(void) {   /* instant cut (no fade) */
SDL_LockMutex(sfx_mutex);
stage_active = false; stage_fading = false;
SDL_UnlockMutex(sfx_mutex);
}
static volatile int pause_audio = 0;   /* 0 = playing, 1 = paused (sirens + voice lines hold, music ducked), 2 = paused on the options page (music stays full so BGM can be judged) */
static int mixer_main(void *arg) {
(void)arg;
const Uint32 chunk_frames = AUDIO_CHUNK;
const Uint32 chunk_bytes  = chunk_frames * 4;
Sint16  *chunk = (Sint16 *)SDL_malloc(chunk_bytes);
int32_t *acc   = (int32_t *)SDL_malloc(chunk_frames * 2 * sizeof(int32_t));
if (!chunk || !acc) { SDL_free(chunk); SDL_free(acc); return 1; }
while (mixer_running) {
if (audio_hold) { mixer_parked = true; SDL_Delay(5); continue; }
mixer_parked = false;   /* HOME menu is up: the Wii U releases the audio hardware, so stay completely off the audio device until we are back */
SDL_memset(acc, 0, chunk_frames * 2 * sizeof(int32_t));
const float bgm_gain = (float)opt_bgm * 0.02f, sfx_gain = (float)opt_sfx * 0.02f;   /* Options sliders: 50 = unchanged, 100 = double, 0 = mute */
SDL_LockMutex(sfx_mutex);
for (int i = 0; i < MAX_SFX; i++) {
Voice *v = &sfx_voices[i];
if (!v->active) continue;
Uint32 rem = v->frames - v->pos;
Uint32 n   = rem < chunk_frames ? rem : chunk_frames;
mix_in(acc, v->samples + v->pos * 2, n, v->volume * sfx_gain);
v->pos += n;
if (v->pos >= v->frames) v->active = false;
}
if (normal_siren_active && normal_siren_frames > 0 && !pause_audio) {
float siren_gain = SIREN_VOLUME * sfx_gain;
Uint32 n = chunk_frames;
if (normal_siren_pos + n > normal_siren_frames) n = normal_siren_frames - normal_siren_pos;
mix_in(acc, normal_siren_samples + normal_siren_pos * 2, n, siren_gain);
normal_siren_pos = (normal_siren_pos + n) % normal_siren_frames;
}
if (power_siren_active && power_siren_frames > 0 && !pause_audio) {
float siren_gain = POWER_SIREN_VOLUME * sfx_gain;
Uint32 n = chunk_frames;
if (power_siren_pos + n > power_siren_frames) n = power_siren_frames - power_siren_pos;
mix_in(acc, power_siren_samples + power_siren_pos * 2, n, siren_gain);
power_siren_pos = (power_siren_pos + n) % power_siren_frames;
}
if (vo_active && vo_frames > 0 && !pause_audio) {
Uint32 n = chunk_frames;
if (vo_pos + n > vo_frames) n = vo_frames - vo_pos;
mix_in(acc, vo_samples + vo_pos * 2, n, vo_volume * sfx_gain);
vo_pos += n;
if (vo_pos >= vo_frames) vo_active = false;
}
if (end_active && end_frames > 0) {   /* ending fanfare with a linear fade-out tail */
Uint32 n = end_frames - end_pos; if (n > chunk_frames) n = chunk_frames;
for (Uint32 i = 0; i < n; i++) {
Uint32 p = end_pos + i;
float g = END_VOLUME * sfx_gain * MIX_UNITY;
if (p >= end_fade_start) { float t = (float)(p - end_fade_start) / (float)end_fade_len; g = t >= 1.0f ? 0.0f : g * (1.0f - t); }
int gi = (int)(g * 256.0f);
acc[i * 2]     += ((int32_t)end_samples[p * 2]     * gi) >> 8;
acc[i * 2 + 1] += ((int32_t)end_samples[p * 2 + 1] * gi) >> 8;
}
end_pos += n;
if (end_pos >= end_frames || (end_pos >= end_fade_start + end_fade_len)) end_active = false;
}
if (music_active && music_frames > 0) {
float music_gain = music_volume * bgm_gain;
Uint32 n = chunk_frames;
if (music_pos + n > music_frames) n = music_frames - music_pos;
mix_in(acc, music_samples + music_pos * 2, n, music_gain);
music_pos += n;
if (music_pos >= music_frames) {
music_pos = 0;
if (music_fading) music_active = false;
}
if (music_fading) {
music_volume -= music_fade_step;
if (music_volume <= 0.0f) { music_volume = 0.0f; music_active = false; music_fading = false; }
}
}
if (stage_active && stage_frames > 0) {   /* looping stage music, wraps seamlessly inside the chunk */
Uint32 left = chunk_frames, off = 0;
while (left > 0) {
Uint32 n = stage_frames - stage_pos; if (n > left) n = left;
mix_in(acc + off * 2, stage_samples + stage_pos * 2, n, stage_volume * bgm_gain * (pause_audio == 1 ? 0.45f : 1.0f));
stage_pos += n; off += n; left -= n;
if (stage_pos >= stage_frames) stage_pos = 0;
}
if (stage_fading) {
stage_volume -= stage_fade_step;
if (stage_volume <= 0.0f) { stage_volume = 0.0f; stage_active = false; stage_fading = false; }
}
}
SDL_UnlockMutex(sfx_mutex);
for (Uint32 i = 0; i < chunk_frames * 2; i++) chunk[i] = hard_clip(acc[i]);
while (mixer_running && !audio_hold && SDL_GetQueuedAudioSize(audio_device) > chunk_bytes * MIX_QUEUE_CHUNKS)
SDL_Delay(2);
if (mixer_running && !audio_hold) SDL_QueueAudio(audio_device, chunk, chunk_bytes);
SDL_Delay(4);
}
SDL_free(chunk);
SDL_free(acc);
return 0;
}
static void audio_shutdown(void) {
mixer_running = false;
if (mixer_thread) { SDL_WaitThread(mixer_thread, NULL); mixer_thread = NULL; }
if (audio_device) { SDL_PauseAudioDevice(audio_device, 1); SDL_CloseAudioDevice(audio_device); audio_device = 0; }
if (sfx_mutex)    { SDL_DestroyMutex(sfx_mutex); sfx_mutex = NULL; }
}
static int cos_skin_of(int p);   /* cosmetics, defined further down */
static const Wav *cos_start_sfx(void);   /* the Pac-Man player's skin start jingle (NULL = normal intro jingle) */
static const Wav *cos_death_sfx(void);   /* the Pac-Man player's skin death sound (NULL = normal death sound) */
static void shop_enter(void);   /* SHOP screen reset, defined with the shop code below */
static void cust_enter(void);   /* CUSTOMIZE screen reset, defined with the customize code below */
static void online_enter(void);   /* ONLINE screen reset, defined with the online code below */
static void net_match_end(void);   /* leaves the online room after a match, defined with the online code below */
static void trigger_transition(int target_state) {
if (fade_dir != 0) return;
next_state = target_state;
fade_dir = 1;
}
/* ---- title screen: random Pac-Man pose (title_sheet.png) ---- */
#define TITLE_NPACS 4
static int title_pac_idx = 0;
static int   menu_sel = 0;                 /* main menu: 0 PLAY, 1 ONLINE, 2 SHOP, 3 OPTIONS, 4 ABOUT, 5 QUIT */
static int   menu_panel = 0, menu_panel_last = 1;   /* left panel target: 0 closed, 1 OPTIONS, 2 ABOUT (last = what it still shows while sliding out) */
static float menu_panel_t = 0.0f;          /* panel slide 0..1 */
/* title intro: 0 = splash (big logo + Pac-Man, waiting for A), 1 = layout animating into the menu, 2 = normal menu */
static int   mm_intro = 0;
static float mm_intro_t = 0.0f;
static Uint32 mm_chase_t0 = 0;   /* SDL ticks when the bottom-right chase starts (set when the intro animation finishes) */
static int   opt_sel = 0;                  /* options rows: 0 BGM, 1 SFX, 2 FPS COUNTER, 3 3D VIEW, 4 BACK */
static int   menu_hold_dir = 0, menu_hold_t = 0;   /* held left/right on a slider */
/* PAUSE (PLUS mid-game) */
static bool  paused = false, pause_want = false, pause_leaving = false;   /* want = panel should be open; leaving = fading out to the main menu */
static int   pause_page = 0, pause_sel = 0;   /* page 0: RESUME / OPTIONS / RETURN TO MAIN MENU, page 1: options (BGM, SFX, FPS COUNTER, BACK - no 3D VIEW) */
static float pause_t = 0.0f;                  /* panel slide 0..1 */
static void pick_title_pac(void) {   /* random pose, never the same one twice in a row */
int n = rand() % (TITLE_NPACS - 1);
if (n >= title_pac_idx) n++;
title_pac_idx = n;
}
/* ---- HOME button / background handling ---- */
static bool app_bg = false, app_resumed = false;
static int  vsync_pending = 0;   /* frames to wait after coming back from HOME before the swap interval is re-asserted */
/* HOME freeze fix: the old code called SDL_PauseAudioDevice() from here while the mixer thread could be inside SDL_QueueAudio() on an audio
   device whose hardware the Wii U had just released (deadlock = frozen console). Now the audio device is never paused/closed by us: the mixer
   thread simply goes idle through audio_hold, and the stale queue is flushed when we come back. */
static void app_set_bg(bool bg) {
if (bg == app_bg) return;
app_bg = bg;
SDL_Log("app %s", bg ? "BACKGROUND (HOME)" : "FOREGROUND");
if (bg) { audio_hold = true; }
else    { if (audio_device) SDL_ClearQueuedAudio(audio_device); audio_hold = false; app_resumed = true; }
}
#ifdef __WIIU__
/* HOME freeze fix, part 2. SDL only reports "entered background" to the app AFTER the app has come back from the HOME menu (its own comment in
   SDL_wiiuvideo.c says so), because the main thread sits inside ProcUIProcessMessages() the whole time it is in the background. So the SDL_APP_*
   events above can never quiet the mixer thread while HOME is actually open; it kept calling SDL_QueueAudio() against hardware the console had
   taken away. These two ProcUI callbacks run on the main thread at the real moment of release / acquire instead. */
static uint32_t home_release_cb(void *arg) {
(void)arg;
audio_hold = true;
for (int i = 0; i < 100 && mixer_thread && !mixer_parked; i++) SDL_Delay(2);   /* wait (max 200 ms) until the mixer thread has finished any in-flight SDL_QueueAudio and parked */
app_bg = true;
SDL_Log("HOME: released foreground, mixer parked=%d", (int)mixer_parked);
return 0;
}
static uint32_t home_acquire_cb(void *arg) {
(void)arg;
if (audio_device) SDL_ClearQueuedAudio(audio_device);   /* drop the stale queue; the mixer is still parked here */
audio_hold = false; app_bg = false; app_resumed = true;
SDL_Log("HOME: back in foreground");
return 0;
}
#endif
static void update_transitions(void) {
if (fade_dir == 1) {
fade_alpha += FADE_STEP;
if (fade_alpha >= 255) { fade_alpha = 255; int from_state = state; state = next_state; res_timer = 0; fade_dir = 2; if (state == ST_ONLINE) online_enter(); if (state == ST_CUSTOMIZE) cust_enter(); if (state == ST_SHOP) shop_enter(); if (solo_respawn_pending) { solo_respawn_pending = false; solo_respawn_apply(); } if (state == ST_MENU) { net_match_end(); pick_title_pac(); menu_panel = 0; menu_panel_t = 0.0f; menu_sel = (from_state == ST_ONLINE) ? 1 : (from_state == ST_SHOP) ? 2 : 0; paused = false; pause_want = false; pause_leaving = false; pause_t = 0.0f; pause_audio = 0; } }
} else if (fade_dir == 2) {
fade_alpha -= FADE_STEP;
if (fade_alpha <= 0) { fade_alpha = 0; fade_dir = 0; }
}
}
static bool name_has_gamepad(const char *n) {
if (!n) return false;
char low[64]; size_t i = 0;
for (; n[i] && i < sizeof low - 1; i++) low[i] = (char)((n[i] >= 'A' && n[i] <= 'Z') ? n[i] + 32 : n[i]);
low[i] = 0;
return strstr(low, "gamepad") != NULL;
}
static SDL_GameController *phys_pad[8];
static int phys_n = 0;
static void open_pads(void) {
for (int i = 0; i < 8; i++)
if (pads[i] && !SDL_GameControllerGetAttached(pads[i])) { SDL_GameControllerClose(pads[i]); pads[i] = NULL; }
int n = SDL_NumJoysticks();
for (int i = 0; i < n; i++) {
if (!SDL_IsGameController(i)) continue;
SDL_JoystickID id = SDL_JoystickGetDeviceInstanceID(i);
bool have = false;
for (int k = 0; k < 8; k++)
if (pads[k] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[k])) == id) have = true;
if (have) continue;
for (int k = 0; k < 8; k++) if (!pads[k]) { pads[k] = SDL_GameControllerOpen(i); break; }
}
phys_n = 0;
int gp = -1;
for (int k = 0; k < 8; k++) if (pads[k] && name_has_gamepad(SDL_GameControllerName(pads[k]))) { gp = k; break; }
if (gp < 0) for (int k = 0; k < 8; k++) if (pads[k]) { gp = k; break; }
if (gp >= 0) phys_pad[phys_n++] = pads[gp];
for (int k = 0; k < 8; k++) if (pads[k] && k != gp) phys_pad[phys_n++] = pads[k];
connected_pads = phys_n;
if (!net_match && player_count > connected_pads) player_count = connected_pads > 0 ? connected_pads : 1;
}
static SDL_GameController *get_pad(int nth) {
return (nth >= 0 && nth < phys_n) ? phys_pad[nth] : NULL;
}
static SDL_GameController *player_pad(int p) {
return (p >= 0 && p < NPLAYERS) ? get_pad(pad_of_player[p]) : NULL;
}
static void give_gamepad_to(int p) {
if (p < 0 || p >= NPLAYERS) return;
for (int q = 0; q < NPLAYERS; q++)
if (q != p && pad_of_player[q] == 0) { pad_of_player[q] = pad_of_player[p]; break; }
pad_of_player[p] = 0;
}
static bool is_wall(int tx, int ty, bool allow_door);
/* sx/sy: digital direction (-1/0/1); ax/ay: raw stick, only used to break ties */
static void apply_input(Actor *a, int sx, int sy, int ax, int ay) {
int nx = 0, ny = 0;
if (sx && sy) {
/* diagonal push (d-pad corner or stick): the part perpendicular to where we are heading is the turn */
if      (a->dx) ny = sy;
else if (a->dy) nx = sx;
else {
/* standing still: take the axis that is actually open; if that doesn't decide it, keep the previous wish so it can't flip-flop */
int tx = ((a->x + TILE / 2) / TILE % COLS + COLS) % COLS, ty = (a->y + TILE / 2) / TILE;
bool open_x = !is_wall(tx + sx, ty, false), open_y = !is_wall(tx, ty + sy, false), horiz;
if (open_x != open_y)             horiz = open_x;
else if (a->wx == sx && !a->wy)   horiz = true;
else if (a->wy == sy && !a->wx)   horiz = false;
else                              horiz = abs(ax) >= abs(ay);
if (horiz) nx = sx; else ny = sy;
}
} else { nx = sx; ny = sy; }
if (nx || ny) { a->wx = nx; a->wy = ny; a->bt = INPUT_BUFFER_FRAMES; }
else if (a->bt <= 0) { a->wx = a->wy = 0; }
}
static void read_input(SDL_GameController *p, Actor *a) {
if (!p) return;
int sx = 0, sy = 0, ax = 0, ay = 0;
if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_LEFT))  sx -= 1;
if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) sx += 1;
if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_UP))    sy -= 1;
if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_DOWN))  sy += 1;
if (!sx && !sy) {
ax = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTX);
ay = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTY);
sx = abs(ax) > STICK_DEADZONE ? (ax < 0 ? -1 : 1) : 0;
sy = abs(ay) > STICK_DEADZONE ? (ay < 0 ? -1 : 1) : 0;
}
apply_input(a, sx, sy, ax, ay);
}
static bool any_start(void) {
for (int i = 0; i < 8; i++) if (pads[i] && SDL_GameControllerGetButton(pads[i], SDL_CONTROLLER_BUTTON_START)) return true;
return false;
}
static bool is_wall(int tx, int ty, bool allow_door) {
if (ty < 0 || ty >= ROWS) return true;
tx = ((tx % COLS) + COLS) % COLS;
char c = maze[ty][tx];
if (c == '-') return !allow_door;
return c == '#' || c == 'x';
}
static int snap_tile(int v) { return v >= 0 ? (v + TILE / 2) / TILE : -((-v + TILE / 2) / TILE); }
/* Cornering: a turn pressed up to CORNER_SLACK px before/after a junction is taken right away. The actor is NOT moved onto the lane
   (that snap was the "teleport"); step_px pulls it back onto the lane 1 px per step while it already moves down the new one, so the corner is a short smooth arc. */
static void try_corner(Actor *a, bool allow_door) {
if (!a->human || !(a->wx || a->wy) || !(a->dx || a->dy)) return;
if (a->wx * a->dx + a->wy * a->dy != 0) return;
if (a->dx) {
if (a->y % TILE) return;
int q = snap_tile(a->x), off = a->x - q * TILE;
if (off == 0 || off > CORNER_SLACK || off < -CORNER_SLACK) return;
int tx = ((q % COLS) + COLS) % COLS, ty = a->y / TILE;
if (tx == a->lt_x && ty == a->lt_y) return;   /* just turned here: don't turn back (corner ping-pong) */
if (is_wall(tx + a->wx, ty + a->wy, allow_door)) return;
a->dx = a->wx; a->dy = a->wy; a->lt_x = tx; a->lt_y = ty;
} else {
if (a->x % TILE) return;
int q = snap_tile(a->y), off = a->y - q * TILE;
if (off == 0 || off > CORNER_SLACK || off < -CORNER_SLACK) return;
int tx = a->x / TILE;
if (tx == a->lt_x && q == a->lt_y) return;
if (is_wall(tx + a->wx, q + a->wy, allow_door)) return;
a->dx = a->wx; a->dy = a->wy; a->lt_x = tx; a->lt_y = q;
}
}
static void step_px(Actor *a, bool allow_door) {
try_corner(a, allow_door);
bool aligned = (a->x % TILE == 0 && a->y % TILE == 0);
if ((a->wx || a->wy) && a->wx == -a->dx && a->wy == -a->dy) { a->dx = a->wx; a->dy = a->wy; }
if (aligned) {
int tx = a->x / TILE, ty = a->y / TILE;
if (tx != a->lt_x || ty != a->lt_y) a->lt_x = a->lt_y = -1;
if ((a->wx || a->wy) && !is_wall(tx + a->wx, ty + a->wy, allow_door)) {
if (a->wx != a->dx || a->wy != a->dy) { a->lt_x = tx; a->lt_y = ty; }
a->dx = a->wx; a->dy = a->wy;
}
if (is_wall(tx + a->dx, ty + a->dy, allow_door)) { a->dx = 0; a->dy = 0; }
}
{   /* off-lane drift: slide the cross-axis coordinate back onto the tile lane 1 px per step */
int adx = 0, ady = 0;
if (a->dy && a->x % TILE)      adx = (a->x > snap_tile(a->x) * TILE) ? -1 : 1;
else if (a->dx && a->y % TILE) ady = (a->y > snap_tile(a->y) * TILE) ? -1 : 1;
a->x += a->dx + adx; a->y += a->dy + ady;
}
if (a->x <= -TILE)   a->x += WORLD_W;
if (a->x >= WORLD_W) a->x -= WORLD_W;
if (a->dx || a->dy) { a->face_x = a->dx; a->face_y = a->dy; }
}
/* one game tick: accumulate target_speed (1/100 px) and walk that many whole pixels */
static void step_actor(Actor *a, bool allow_door) {
if (a->bt > 0) a->bt--;
int bt = a->bt;
a->sub += a->target_speed;
int n = a->sub / 100; a->sub -= n * 100;
for (int i = 0; i < n; i++) {
step_px(a, allow_door);
/* AI actors decide their direction once per frame while sitting exactly on a tile centre; with fractional speeds a frame can
   cross a centre mid-way, so stop there and carry the leftover pixels into the next frame (no speed is lost) */
if (!a->human && (a->dx || a->dy) && i < n - 1 && a->x % TILE == 0 && a->y % TILE == 0) { a->sub += (n - 1 - i) * 100; break; }
}
a->bt = bt;
}
static int tile_of_x(int x) { return (((x + TILE / 2) / TILE) % COLS + COLS) % COLS; }
static int tile_of_y(int y) { return (y + TILE / 2) / TILE; }
/* true while the actor is inside the slow zone of a tunnel row (centre of the actor decides, so the wrap seam is covered too) */
static bool in_tunnel(const Actor *a) {
int ty = tile_of_y(a->y);
if (ty < 0 || ty >= ROWS || !tun_l[ty]) return false;
if (a->y % TILE) return false;   /* only while actually travelling along the tunnel row, not crossing it vertically */
int tx = tile_of_x(a->x);
return tx < (int)tun_l[ty] || tx >= COLS - (int)tun_r[ty];
}
/* 0..255 visibility of an actor travelling through a tunnel mouth: 255 outside the zone, falling to 0 when its centre reaches the screen edge
   (so a ghost fades into black as it enters the tunnel and fades back in as it comes out of the other side) */
static int tunnel_alpha(const Actor *a) {
int ty = tile_of_y(a->y);
if (ty < 0 || ty >= ROWS || !tun_l[ty]) return 255;
float cx = (float)(a->x + TILE / 2), fl = cx / (float)(tun_l[ty] * TILE), fr = ((float)WORLD_W - cx) / (float)(tun_r[ty] * TILE);
float f = fl < fr ? fl : fr;
if (f >= 1.0f) return 255;
if (f <= 0.0f) return 0;
return (int)(f * 255.0f + 0.5f);
}
static int ghost_speed(const Ghost *g) {
int base = GHOST_SPEED;
if (solo_mode()) {
base = SOLO_GHOST_BASE + SOLO_GHOST_STEP * (solo_level - 1);
if (base > SOLO_GHOST_CAP) base = SOLO_GHOST_CAP;
if (g == &ghosts[0] && pellets_left * 100 < pellets_total * SOLO_ELROY_PCT) base += SOLO_ELROY_BONUS;
}
int sp = g->scared ? FRIGHT_SPEED : base;
int tun = base * GHOST_TUNNEL_PCT / 100;
if (in_tunnel(&g->a) && tun < sp) sp = tun;
return sp;
}
static const int DIRS[4][2] = { {1,0}, {-1,0}, {0,1}, {0,-1} };
static void ghost_ai(int i, bool frightened) {
Actor *g = &ghosts[i].a;
if (g->x % TILE || g->y % TILE) return;
int tx = g->x / TILE, ty = g->y / TILE;
int ptx = tile_of_x(pac.x), pty = tile_of_y(pac.y);
int gx = ptx, gy = pty;
if (i == 1) { gx += 4 * pac.face_x; gy += 4 * pac.face_y; }
else if (i == 2) {
int px = ptx + 2 * pac.face_x, py = pty + 2 * pac.face_y;
int bx = tile_of_x(ghosts[0].a.x), by = tile_of_y(ghosts[0].a.y);
gx = px + (px - bx); gy = py + (py - by);
}
if (solo_mode() && !frightened && solo_scatter()) { gx = (i == 1) ? 1 : COLS - 2; gy = (i == 2) ? ROWS + 1 : -2; }   /* scatter: red top-right, pink top-left, cyan bottom-right */
int cand[4], n = 0, best = -1, bestd = 1 << 30;
for (int k = 0; k < 4; k++) {
int nx = tx + DIRS[k][0], ny = ty + DIRS[k][1];
if (is_wall(nx, ny, false)) continue;
if ((g->dx || g->dy) && DIRS[k][0] == -g->dx && DIRS[k][1] == -g->dy) continue;
cand[n++] = k;
nx = ((nx % COLS) + COLS) % COLS;
int d = (nx - gx) * (nx - gx) + (ny - gy) * (ny - gy);
if (d < bestd) { bestd = d; best = k; }
}
if (n == 0) { g->wx = -g->dx; g->wy = -g->dy; return; }
int pick = frightened ? cand[rand() % n] : best;
g->wx = DIRS[pick][0]; g->wy = DIRS[pick][1];
}
static void fruit_eaten_sound(const Wav *own_line) {   /* own_line = the voice line the eater already gets; the generic gulp voice is only the fallback */
play_sfx(&wav_gulp, SFX_VOLUME);
if (!own_line || !own_line->data) gulp_voice_t = GULP_VOICE_DELAY;
}
static bool fruit_here(int tx, int ty) { return fruit_on && tx == fruit_tx && ty == fruit_ty; }
static void pac_ai(void) {
Actor *a = &pac;
if (a->x % TILE || a->y % TILE) return;
int tx = a->x / TILE, ty = a->y / TILE;
static int dist[MAX_ROWS][MAX_COLS]; static int qx[MAX_ROWS * MAX_COLS], qy[MAX_ROWS * MAX_COLS];
int head = 0, tail = 0;
for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) {
dist[y][x] = -1;
if (pellet[y][x] || fruit_here(x, y)) { dist[y][x] = 0; qx[tail] = x; qy[tail] = y; tail++; }
}
while (head < tail) {
int x = qx[head], y = qy[head]; head++;
for (int k = 0; k < 4; k++) {
int nx = x + DIRS[k][0], ny = y + DIRS[k][1];
if (is_wall(nx, ny, false)) continue;
nx = ((nx % COLS) + COLS) % COLS;
if (dist[ny][nx] >= 0) continue;
dist[ny][nx] = dist[y][x] + 1; qx[tail] = nx; qy[tail] = ny; tail++;
}
}
int best = -1, bests = -(1 << 30);
for (int k = 0; k < 4; k++) {
int nx = tx + DIRS[k][0], ny = ty + DIRS[k][1];
if (is_wall(nx, ny, false)) continue;
nx = ((nx % COLS) + COLS) % COLS;
int d = dist[ny][nx] < 0 ? 99 : dist[ny][nx]; int s = -d * 10;
if ((a->dx || a->dy) && DIRS[k][0] == -a->dx && DIRS[k][1] == -a->dy) s -= 5;
for (int i = 0; i < NGHOSTS; i++) {
const Ghost *g = &ghosts[i];
if (g->in_house || g->eaten || g->neutral) continue;
int dg = abs(nx - tile_of_x(g->a.x)) + abs(ny - tile_of_y(g->a.y));
if (!g->scared) { if (dg < 7) s -= (7 - dg) * 40; if (dg <= 1) s -= 2000; }
else if (dg < 9) { s += (9 - dg) * 25; }
}
if (s > bests) { bests = s; best = k; }
}
if (best >= 0) { a->wx = DIRS[best][0]; a->wy = DIRS[best][1]; }
}
static void house_step(Ghost *g) {
int targetx = EXIT_TX * TILE; Actor *a = &g->a;
a->human = false; a->bt = 0;
if (a->x != targetx) { a->wx = (targetx > a->x) ? 1 : -1; a->wy = 0; }
else                 { a->wx = 0; a->wy = -1; }
a->target_speed = GHOST_SPEED; step_actor(a, true);
if (a->x == targetx && a->y <= ghost_start_ty * TILE) {
a->y = ghost_start_ty * TILE; a->dx = a->dy = a->wx = a->wy = 0;
g->leaving = false; g->in_house = false; g->eaten = false;
}
}
/* ---- Match options: local multiplayer only. Solo and online play exactly as before. ---- */
enum { OPT_REMIX, OPT_TURBO, OPT_RADAR, OPT_BOUNTY, OPT_TIME, OPT_N };   /* setup_sel == OPT_N is the START button */
#define TURBO_FINISH_PCT   15   /* top speed bonus for everyone as the last dots go */
#define TURBO_FINISH_FROM  30   /* ...starting once this % of the dots remain */
#define RADAR_EVERY      1200   /* every 20 s of play... */
#define RADAR_FRAMES      180   /* ...all ghosts get the wide view for 3 s */
#define BOUNTY_PTS        800   /* extra loot for catching a Pac-Man who is in first place */
static int cfg[OPT_N], setup_sel = OPT_N, radar_clock = 0, match_clock = 0;
static bool custom(void) { return !net_match && !solo_mode(); }
static bool opt_on(int o) { return net_match ? (net_rules >> o) & 1 : (custom() && cfg[o]); }
static int time_limit(void) { static const int T[3] = { 0, 180 * 60, 300 * 60 }; return net_match ? T[((net_rules >> 8) & 3) % 3] : custom() ? T[cfg[OPT_TIME]] : 0; }

static void reset_actors(void) {
fruit_on = false;   /* a fruit left over from before the restart would be pickable before the round starts */
pac = (Actor){ pac_start_tx * TILE, pac_start_ty * TILE, 0, 0, 0, 0, PAC_SPEED, PAC_SPEED, -1, 0, 0, false, -1, -1 };
for (int i = 0; i < NGHOSTS; i++) {
Ghost *g = &ghosts[i];
int tx = (i == 0) ? exit_tx - 2 : (i == 1) ? exit_tx + 2 : exit_tx;
int ty = ghost_start_ty;
g->a = (Actor){ tx * TILE, ty * TILE, 0, 0, 0, 0, GHOST_SPEED, GHOST_SPEED, 1, 0, 0, false, -1, -1 };
g->in_house = false;
g->leaving = false;
g->scared = false;
g->eaten = false;
g->neutral = (ghost_player[i] < 0) && !solo_mode();   /* solo: the COM ghosts are dangerous and keep their own colours */
g->view_timer = 0;
g->zoom = 0.60f;
g->house_timer = 0;
if (solo_mode() && i > 0) {   /* solo: the red ghost starts outside, the other two wait in the house and come out one after the other (sooner each maze) */
g->a.x = exit_tx * TILE; g->a.y = house_ty * TILE; g->in_house = true;
int d = (i == 1 ? 150 : 330) - 20 * (solo_level - 1); if (d < 45 * i) d = 45 * i;
g->house_timer = d;
}
}
solo_wave_t = 0; solo_wave_i = 0; solo_combo = 0; pac_alive_t = 0;
fright_timer = 0; ready_timer = READY_FRAMES;
freeze_timer = 0; freeze_mask = 0; pac_anim = 3;
memset(popups, 0, sizeof popups);
stop_normal_siren();
stop_power_siren();
if (state == ST_PLAY) play_sfx_named(4);
for (int i = 0; i < TRAIL_LENGTH; i++) { trail_x[i] = -1000; trail_y[i] = -1000; }
trail_idx = 0;
}
static void reset_pellets(void) {
pellets_left = 0;
for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) {
pellet[y][x] = (maze[y][x] == '.' || maze[y][x] == 'o');
power[y][x]  = (maze[y][x] == 'o');
if (pellet[y][x]) pellets_left++;
}
pellets_total = pellets_left; for (int k = 0; k < FRUIT_SPAWNS; k++) { FRUIT_AT[k] = pellets_total * (k + 1) * 20 / 100; fruit_spawned[k] = false; } fruit_on = false;
fruit_timer = 0;
}
static void build_eyes_dist(void) {
static int qx[MAX_ROWS * MAX_COLS], qy[MAX_ROWS * MAX_COLS];
for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) eyes_dist[y][x] = -1;
int head = 0, tail = 0;
eyes_dist[ghost_start_ty][EXIT_TX] = 0; qx[tail] = EXIT_TX; qy[tail] = ghost_start_ty; tail++;
while (head < tail) {
int x = qx[head], y = qy[head]; head++;
for (int k = 0; k < 4; k++) {
int nx = x + DIRS[k][0], ny = y + DIRS[k][1];
if (is_wall(nx, ny, false)) continue;
nx = ((nx % COLS) + COLS) % COLS;
if (eyes_dist[ny][nx] >= 0) continue;
eyes_dist[ny][nx] = eyes_dist[y][x] + 1; qx[tail] = nx; qy[tail] = ny; tail++;
}
}
}
static void build_walls(void);
static void wall_palette_set(int pal);
static void load_maze(int idx) {
if (idx < 0 || idx >= NMAZES) idx = 0;
maze_idx = idx; ROWS = MAZE_ROWS[idx]; COLS = MAZE_COLS[idx];
memset(maze, ' ', sizeof maze);
for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) {
char c = MAZES[idx][y][x];
if (c == 'P') { pac_start_tx = x; pac_start_ty = y; c = ' '; }
if (c == 'G') { ghost_start_tx = x; ghost_start_ty = y; c = ' '; }
maze[y][x] = c;
}
memset(tun_l, 0, sizeof tun_l); memset(tun_r, 0, sizeof tun_r);
for (int y = 0; y < ROWS; y++) {   /* a row whose two edge tiles are open is a wrap-around tunnel; its slow zone is the open mouth at each end */
if (maze[y][0] == '#' || maze[y][COLS - 1] == '#') continue;
tun_l[y] = tun_r[y] = (unsigned char)TUNNEL_MIN_TILES;
}
exit_tx = ghost_start_tx; house_ty = ghost_start_ty + 2;   /* door is the row below G, house interior the row below that */
fruit_tx = pac_start_tx; fruit_ty = pac_start_ty;   /* fruit appears right below the ghost house, like the real game */
build_eyes_dist();
build_walls();
wall_palette_set(maze_idx);   /* wall colours of this stage */
}
static void init_game(void) {
load_maze(maze_idx);
reset_pellets(); reset_actors();
}
static int humans_count(void) {
int h = player_count < 1 ? 1 : player_count;
return h > NPLAYERS ? NPLAYERS : h;
}
static bool solo_mode(void) { return humans_count() == 1; }
static int slot_player(int slot, int humans) {
static const int MAP[NPLAYERS + 1][NPLAYERS] = {
{ -1, -1, -1, -1 }, { 0, -1, -1, -1 }, { 0, 1, -1, -1 }, { 0, 1, 2, -1 }, { 0, 1, 2, 3 },
};
return MAP[humans][slot];
}
static int slot_of_player(int p, int humans) {
for (int s = 0; s < NPLAYERS; s++) if (slot_player(s, humans) == p) return s;
return 0;
}
static void role_begin(void) {
voice_match_reset();
int humans = humans_count(), fi = 0;
role_n = 0;
for (int s = 0; s < NPLAYERS; s++) { int p = slot_player(s, humans); if (p >= 0) role_list[role_n++] = p; }
for (int i = 0; i < role_n; i++) if (role_list[i] == pac_player) fi = i;
int laps = (16 + role_n - 1) / role_n;
role_total = role_n > 1 ? laps * role_n + fi : 0;
role_hop = 0; role_cur = 0; role_timer = 0;
role_phase = role_n > 1 ? 0 : 1;
}
static void role_update(void) {
if (fade_dir != 0) return;
role_timer++;
if (role_phase == 0) {
int wait = role_hop == 0 ? 30 : 5 + role_hop * role_hop / 12;
if (role_timer >= wait) {
role_hop++; role_cur = role_hop % role_n; role_timer = 0;
play_sfx_named(0);
if (role_hop >= role_total) role_phase = 1;
}
} else if (role_phase == 1) {
if (role_timer >= ROLE_HOLD_FRAMES) {
role_phase = 2; role_timer = 0;
}
} else if (role_phase == 2) {
if (role_timer == 1) { const Wav *sw = cos_start_sfx(); play_sfx(sw ? sw : &wav_intro_jingle, 0.45f); }   /* skinned Pac-Man (Rally-X / Dig Dug): its own start jingle */
if (role_timer >= ZOOM_FRAMES) {
role_phase = 3; role_timer = 0;
play_vo(&wav_mario_ready, VO_VOLUME);
}
} else if (role_phase == 3) {
if (role_timer >= READY_VO_FRAMES + GO_PAUSE_FRAMES) {
play_vo(&wav_mario_go, VO_VOLUME);
ready_timer = 0;
state = ST_PLAY;
}
}
}
static void players_clamp(void);
static void start_match(void) {
    radar_clock = match_clock = 0;
    ach_match_started();
maze_clamp();
players_clamp();
int humans = humans_count();
memset(score, 0, sizeof score);
pac_player = rand() % humans;
for (int p = 0; p < NPLAYERS; p++) pad_of_player[p] = p;
give_gamepad_to(pac_player);
score[pac_player] = solo_mode() ? 0 : 1600;   /* solo starts from zero: the match goal is the whole run */
solo_respawn_pending = false; solo_lost = false; solo_lives = SOLO_LIVES; solo_level = 1; solo_next_1up = SOLO_1UP_EVERY; solo_clear_t = 0; solo_go_pending = false;
for (int i = 0; i < NGHOSTS; i++) { ghost_player[i] = -1; ghost_is_cpu[i] = true; }
int g = 0;
for (int p = 0; p < humans && g < NGHOSTS; p++) {
if (p == pac_player) continue;
if (player_pad(p)) { ghost_player[g] = p; ghost_is_cpu[g] = false; g++; }
}
winner = 0; fruit_count = 0; gulp_voice_t = 0; load_maze(maze_idx); reset_pellets(); reset_actors();
stage_music_load(maze_idx);
role_begin();
trigger_transition(ST_ROLE);
}
/* the match is won: freeze the game, cut every sound except the bgm, and play the ending fanfare */
static void begin_over(int w) {
if (!net_match) { ach_stat_add(STAT_MATCHES, 1); if (w >= 0 && w < humans_count()) ach_stat_add(STAT_WINS, 1); }   /* online matches are counted on the results screen */
winner = w;
state = ST_OVER;
over_timer = 0;
fright_timer = 0;
stop_all_sfx();
play_ending();
}
/* solo: out of lives. Same frozen screen as GAME CLEARED but with GAME OVER, then straight back to the main menu */
static void begin_gameover(void) {
if (!net_match) ach_stat_add(STAT_MATCHES, 1);
winner = 0; state = ST_OVER; over_timer = 0; solo_lost = true; fright_timer = 0;
stop_all_sfx();
}
/* solo: the catch animation is over. Lose a life; with lives left the maze stays as it is and everybody goes back to their start spot */
static void solo_respawn_apply(void) {
if (--solo_lives <= 0) { solo_lives = 0; begin_gameover(); return; }
state = ST_PLAY;
reset_actors();
ready_timer = READY_VO_FRAMES + GO_PAUSE_FRAMES; solo_go_pending = true;
play_vo(&wav_mario_ready, VO_VOLUME);
}
static void solo_next_level(void) {
solo_level++; ach_stat_max(STAT_SOLO_LEVEL, solo_level);
reset_pellets(); reset_actors();
role_phase = 2; role_timer = 0;
trigger_transition(ST_ROLE);
}
static void add_score(int player, int pts) {
if (player < 0 || player >= NPLAYERS) return;
score[player] += pts;
if (solo_mode() && player == pac_player) ach_stat_max(STAT_SOLO_BEST, score[player]);
if (solo_mode() && player == pac_player && score[player] >= solo_next_1up) {   /* solo: extra life */
solo_next_1up += SOLO_1UP_EVERY;
if (solo_lives < SOLO_MAX_LIVES) { solo_lives++; }
}
if (!solo_mode() && state == ST_PLAY && score[player] >= TARGETS[target_idx]) { begin_over(player); }   /* solo is endless, like the arcade */
}
/* solo: last pellet eaten. Short hold, then the next (faster) maze with the usual zoom-in intro */
static void solo_level_clear(void) {
if (ach_local_pac()) ach_stat_add(STAT_MAZES, 1);
add_score(pac_player, SOLO_CLEAR_BONUS); if (state != ST_PLAY) return;
fright_timer = 0; freeze_timer = 0; freeze_mask = 0;
for (int i = 0; i < NGHOSTS; i++) ghosts[i].scared = false;
stop_normal_siren(); stop_power_siren();
say_now(&wav_v_congrats);
solo_clear_t = SOLO_CLEAR_FRAMES;
}
static void popup_add(int x, int y, int pts, int dur, int rise, Uint8 r, Uint8 g, Uint8 b) {
int slot = 0;
for (int i = 0; i < MAX_POPUPS; i++) if (popups[i].t <= 0) { slot = i; break; }
popups[slot] = (Popup){ x, y, pts, dur, dur, rise, r, g, b };
}
static void popups_update(void) {
if (fruit_fx_t > 0) fruit_fx_t--;
for (int i = 0; i < MAX_POPUPS; i++) if (popups[i].t > 0) popups[i].t--;
}
static void voice_tick(void) {

pac_alive_t++;
if (say_notgood_cool > 0) say_notgood_cool--;
/* pellet milestones: at 100 and at 50 pellets left the game picks one of "go go go" / "you can do it" at random */
if (pellets_left > 100) say_100 = say_50 = say_10 = false;
if (pellets_left <= 100 && pellets_total > 100 && !say_100) { say_100 = true; say_now((say_rand() & 1) ? &wav_v_gogogo : &wav_v_youcan); }
if (pellets_left <= 50 && pellets_total > 50 && !say_50) { say_50 = true; say_now((say_rand() & 1) ? &wav_v_gogogo : &wav_v_youcan); }
if (pellets_left <= 10 && !say_10) { say_10 = true; say_now(&wav_v_10dots); }
/* "it's looking not so good": two or more hostile ghosts closing in on Pac-Man */
if (fright_timer == 0 && say_notgood_cool == 0 && pac_alive_t >= SURVIVE_FRAMES && !vo_busy()) {
int near = 0;
for (int i = 0; i < NGHOSTS; i++) { const Ghost *g = &ghosts[i]; if (g->in_house || g->eaten || g->neutral || g->scared) continue;
if (abs(pac.x - g->a.x) < TILE * 4 && abs(pac.y - g->a.y) < TILE * 4) near++; }
if (near >= 2) { say_notgood_cool = 60 * 40; say(&wav_v_notgood); }
}
if (solo_mode()) return;
int best = 0; for (int i = 1; i < NPLAYERS; i++) if (score[i] > score[best]) best = i;
int left = TARGETS[target_idx] - score[best];
if (left <= 500 && !say_500) { say_500 = say_1k = true; say_now(&wav_v_500); }
else if (left <= 1000 && !say_1k) { say_1k = true; say_now(&wav_v_1k); }
}
static void menu_update(void);
static int turbo(int speed) {
    if (!opt_on(OPT_TURBO) || pellets_total <= 0) return speed;
    int from = pellets_total * TURBO_FINISH_FROM / 100;
    if (from < 1 || pellets_left >= from) return speed;
    return speed * (100 + TURBO_FINISH_PCT * (from - pellets_left) / from) / 100;
}
static bool rules_tick(void) {   /* one step of active play; true = time is up and the match has ended */
    if (opt_on(OPT_RADAR) && ++radar_clock >= RADAR_EVERY) {
        radar_clock = 0;
        for (int i = 0; i < NGHOSTS; i++) if (ghosts[i].view_timer < RADAR_FRAMES) ghosts[i].view_timer = RADAR_FRAMES;
        play_sfx_named(4);   /* Pac-Man hears it coming too */
    }
    if (time_limit() && ++match_clock >= time_limit()) {
        int top = 0, ties = 0;
        for (int p = 1; p < humans_count(); p++) if (score[p] > score[top]) top = p;
        for (int p = 0; p < humans_count(); p++) if (score[p] == score[top]) ties++;
        if (ties == 1) { begin_over(top); return true; }   /* a tie plays on until someone leads */
    }
    return false;
}
static void update_game(void) {
if (gulp_voice_t > 0 && --gulp_voice_t == 0) play_sfx(&wav_gulp_voice, VO_VOLUME);   /* own voice slot: cuts off no other line */
if (state == ST_OVER) {   /* game is paused behind the GAME CLEARED screen, then it fades into the results */
over_timer++;
if (over_timer >= 220 && fade_dir == 0) { ending_fade_now(0.35f); trigger_transition(solo_lost ? ST_MENU : ST_RESULTS); }
return;
}
if (state == ST_RESULTS || state == ST_WINNER) {
res_timer++;
if (state == ST_WINNER && res_timer == WIN_LETTER_START && winner >= 0 && winner < 4 && wav_v_champ[winner].data) say_now(&wav_v_champ[winner]);   /* "<colour> champion" as the letters pop up */
if (state == ST_RESULTS && res_timer >= 330 && fade_dir == 0) trigger_transition(ST_WINNER);
return;
}
frame++;
if (!(state == ST_PLAY && freeze_timer > 0) && state != ST_DYING) gframe++;
menu_update();
popups_update();
if (state == ST_DYING) {
death_timer--;
if (DEATH_TOTAL - death_timer == DEATH_FREEZE_FRAMES) { const Wav *dw = cos_death_sfx(); if (dw) play_sfx(dw, 0.55f); else play_sfx_named(2); }   /* skinned Pac-Man (Rally-X crash / Dig Dug death): its own sound */
if (death_timer <= 0) {
if (solo_mode()) { if (fade_dir == 0 && !solo_respawn_pending) { solo_respawn_pending = true; trigger_transition(ST_DYING); } return; }   /* stay on the (empty) death screen while it fades to black */
int catcher = winner, old_pac = pac_player;
memcpy(take_old, score, sizeof take_old);
int loot = 1600;
        if (opt_on(OPT_BOUNTY)) {
            bool leader = true;
            for (int p = 0; p < humans_count(); p++) if (p != old_pac && score[p] >= score[old_pac]) leader = false;
            if (leader) loot += BOUNTY_PTS;
        }
        score[catcher] += loot; score[old_pac] -= loot;
if (score[old_pac] < 0) score[old_pac] = 0;
if (score[catcher] >= TARGETS[target_idx]) { begin_over(catcher); return; }
memcpy(take_new, score, sizeof take_new);
pac_player = catcher;
{
int gi = -1;
for (int i = 0; i < NGHOSTS && gi < 0; i++) if (ghost_player[i] == catcher && !ghost_is_cpu[i]) gi = i;
if (gi < 0) for (int i = 0; i < NGHOSTS && gi < 0; i++) if (ghost_player[i] == catcher) gi = i;
if (gi >= 0) { ghost_player[gi] = old_pac; ghosts[gi].neutral = false; }
}
give_gamepad_to(catcher);
for (int i = 0; i < NGHOSTS; i++) { if (ghost_is_cpu[i]) { ghosts[i].neutral = true; ghost_player[i] = -1; } }
take_from = old_pac; take_to = catcher; take_timer = 0;
state = ST_TAKE;
}
return;
}
if (state == ST_ROLE) { role_update(); return; }
if (state == ST_TAKE) {
take_timer++;
if (take_timer == TAKE_PASS_START) play_sfx_named(9);
SDL_GameController *np = get_pad(0);
bool go = np && (SDL_GameControllerGetButton(np, SDL_CONTROLLER_BUTTON_START) ||
SDL_GameControllerGetButton(np, SDL_CONTROLLER_BUTTON_A));
bool adv = net_match ? take_timer > TAKE_PASS_END + 150 : (go || (!np && take_timer > TAKE_PASS_END + 210));   /* online: automatic, so every console moves on at the very same frame */
if (take_timer > TAKE_PASS_END + 10 && fade_dir == 0 && adv) {
stop_sfx_wav(&wav_pass);   /* pass.wav ends as soon as start is pressed */
if (take_from == take_to) reset_pellets();   /* level cleared: new maze */
reset_actors();
role_phase = 2; role_timer = 0;
trigger_transition(ST_ROLE);
}
return;
}
if (state != ST_PLAY) return;
if (solo_clear_t > 0) { if (--solo_clear_t == 0) solo_next_level(); return; }
if (clear_hold > 0) {   /* versus: frozen on the "congratulations" voice, then the swap screen */
if (--clear_hold == 0) {
for (int i = 0; i < NGHOSTS; i++) if (ghost_is_cpu[i]) { ghost_player[i] = -1; ghosts[i].neutral = true; }   /* COM ghosts come back unpainted */
take_from = take_to = pac_player; take_timer = 0;
state = ST_TAKE;
}
return;
}
if (ready_timer > 0) { if (--ready_timer == 0 && solo_go_pending) { solo_go_pending = false; play_vo(&wav_mario_go, VO_VOLUME); } return; }
if (freeze_timer > 0) { freeze_timer--; return; }
    if (rules_tick()) return;
if (solo_mode() && fright_timer == 0) solo_wave_tick();   /* the scatter / chase clock only runs while the ghosts are not blue */
if (fright_timer == 0 && !normal_siren_active && !(STAGE_MUSIC_REPLACES_SIREN && stage_music_ready(maze_idx))) {
start_normal_siren();
}
if (fright_timer > 0 && --fright_timer == 0) {
stop_power_siren();
for (int i = 0; i < NGHOSTS; i++) { ghosts[i].scared = false; if (ghosts[i].in_house) ghosts[i].leaving = true; }
}
if (fruit_on && --fruit_timer <= 0) fruit_on = false;
voice_tick();
pac.target_speed = turbo((fright_timer > 0) ? PAC_POWER_SPEED : PAC_SPEED);
{ int ox = pac.x, oy = pac.y; step_actor(&pac, false); if (pac.x != ox || pac.y != oy) pac_anim++; }
if (frame % 3 == 0) { trail_x[trail_idx] = pac.x; trail_y[trail_idx] = pac.y; trail_idx = (trail_idx + 1) % TRAIL_LENGTH; }
for (int i = 0; i < NGHOSTS; i++) {
Ghost *g = &ghosts[i];
if (g->view_timer > 0) g->view_timer--;
{ float tz = g->view_timer > 0 ? 0.38f : 0.60f; g->zoom += (tz - g->zoom) * 0.12f; }
if (g->eaten) {
Actor *a = &g->a;
a->human = false; a->bt = 0;
a->target_speed = EYES_SPEED;
#if TUNNEL_SLOWS_EYES
if (in_tunnel(a)) a->target_speed = EYES_SPEED * GHOST_TUNNEL_PCT / 100;
#endif
if (a->x % TILE == 0 && a->y % TILE == 0) {
int tx = a->x / TILE, ty = a->y / TILE;
if (tx == EXIT_TX && ty >= ghost_start_ty && ty <= HOUSE_TY) {   /* only the passage through the door; tiles below the house go round via the BFS */
if (ty == HOUSE_TY) {
a->dx = a->dy = a->wx = a->wy = 0;
g->eaten = false; g->in_house = true; g->leaving = false; g->house_timer = RESPAWN_FRAMES;
continue;
}
a->wx = 0; a->wy = 1;
} else {
int best = -1, bd = 1 << 30;
for (int k = 0; k < 4; k++) {
int nx = tx + DIRS[k][0], ny = ty + DIRS[k][1];
if (is_wall(nx, ny, false)) continue;
nx = ((nx % COLS) + COLS) % COLS;
int d = eyes_dist[ny][nx];
if (d >= 0 && d < bd) { bd = d; best = k; }
}
if (best >= 0) { a->wx = DIRS[best][0]; a->wy = DIRS[best][1]; }
}
}
step_actor(a, true);
continue;
}
if (g->in_house) {
if (g->scared) { g->a.dx = g->a.dy = g->a.wx = g->a.wy = 0; continue; }
if (!g->leaving) { if (g->house_timer > 0) g->house_timer--; if (g->house_timer == 0) g->leaving = true; }
if (g->leaving) house_step(g);
} else {
g->a.target_speed = turbo(ghost_speed(g));   /* fright speed, or the slower tunnel speed inside a tunnel */
step_actor(&g->a, g->scared);
if (g->scared) { int tx = g->a.x / TILE, ty = g->a.y / TILE; if (ty == house_ty && tx >= exit_tx - 1 && tx <= exit_tx + 1) { g->in_house = true; g->a.dx = g->a.dy = g->a.wx = g->a.wy = 0; } }
}
}
int ptx = tile_of_x(pac.x), pty = tile_of_y(pac.y);
if (pty >= 0 && pty < ROWS && pellet[pty][ptx]) {
pellet[pty][ptx] = false; pellets_left--;
if (ach_local_pac()) { ach_stat_add(STAT_PELLETS, 1); if (power[pty][ptx]) { ach_stat_add(STAT_POWERS, 1); ach_combo = 0; } }
if (power[pty][ptx]) {
play_sfx_named(3);
} else {
play_sfx_named(0);
}
add_score(pac_player, power[pty][ptx] ? PTS_POWER : PTS_PELLET); if (state != ST_PLAY) return;
if (power[pty][ptx]) {
fright_timer = solo_mode() ? solo_fright_frames() : FRIGHT_FRAMES; solo_combo = 0;
stop_normal_siren();
start_power_siren();
play_vo(&wav_voice_power, VO_VOLUME);
for (int i = 0; i < NGHOSTS; i++) {
Ghost *g = &ghosts[i]; if (g->eaten) continue; g->scared = true;
if (!g->in_house && (g->a.dx || g->a.dy)) { g->a.wx = -g->a.dx; g->a.wy = -g->a.dy; }
}
}
int eaten_count = pellets_total - pellets_left;
for (int k = 0; k < FRUIT_SPAWNS; k++) if (!fruit_spawned[k] && eaten_count >= FRUIT_AT[k]) {
fruit_spawned[k] = true; fruit_on = true; fruit_timer = FRUIT_FRAMES;
fruit_kind = fruit_count++ % FRUIT_KINDS;
play_sfx_named(5);
play_vo(&wav_voice_fruit, VO_VOLUME);
}
}
if (fruit_here(ptx, pty)) { fruit_on = false; fruit_fx_t = FRUIT_FX_FRAMES; if (ach_local_pac()) ach_stat_add(STAT_FRUITS, 1); int fp = PTS_FRUIT; fruit_eaten_sound(&wav_v_pacfruit); say_now(&wav_v_pacfruit); popup_add(fruit_tx * TILE + TILE / 2, fruit_ty * TILE + TILE / 2, fp, FRUIT_POPUP_FRAMES, 24, 255, 184, 255); add_score(pac_player, fp); if (state != ST_PLAY) return; }
for (int i = 0; i < NGHOSTS && fruit_on && !solo_mode(); i++) {   /* solo: the ghosts leave the fruit alone */
Ghost *g = &ghosts[i]; if (g->in_house) continue;
if (fruit_here(tile_of_x(g->a.x), tile_of_y(g->a.y))) { fruit_on = false; g->view_timer = VIEW_BIG_FRAMES; if (ghost_player[i] >= 0 && !ghost_is_cpu[i] && (!net_match || ghost_player[i] == net_my_slot)) ach_stat_add(STAT_GHOST_FRUIT, 1); fruit_eaten_sound((ghost_player[i] >= 0 && ghost_player[i] < 4) ? &wav_v_gotfruit[ghost_player[i]] : NULL); if (ghost_player[i] >= 0 && ghost_player[i] < 4) say_now(&wav_v_gotfruit[ghost_player[i]]); popup_add(fruit_tx * TILE + TILE / 2, fruit_ty * TILE + TILE / 2, PTS_FRUIT, FRUIT_POPUP_FRAMES, 24, 255, 184, 255); add_score(ghost_player[i], PTS_FRUIT); if (state != ST_PLAY) return; }
}
if (pellets_left == 0 && solo_mode()) { solo_level_clear(); return; }
if (pellets_left == 0) {   /* Pac-Man cleared the maze: +1600, "congratulations" (like the catch voice, but for Pac-Man), then the GamePad swap screen (Pac-Man stays Pac-Man) */
memcpy(take_old, score, sizeof take_old);
if (ach_local_pac()) ach_stat_add(STAT_MAZES, 1);
add_score(pac_player, 1600); if (state != ST_PLAY) return;
memcpy(take_new, score, sizeof take_new);
fright_timer = 0; freeze_timer = 0; freeze_mask = 0;
stop_normal_siren(); stop_power_siren(); stage_music_stop();
say_now(&wav_v_congrats);
clear_hold = CLEAR_HOLD_FRAMES;
return;
}
for (int i = 0; i < NGHOSTS; i++) {
Ghost *gi = &ghosts[i]; if (gi->in_house || gi->eaten || gi->neutral) continue; if (ghost_player[i] < 0) continue;
for (int j = 0; j < NGHOSTS; j++) {
if (j == i) continue;
Ghost *gj = &ghosts[j];
if (!gj->neutral || gj->in_house || gj->eaten) continue;
if (abs(gi->a.x - gj->a.x) < TILE - 8 && abs(gi->a.y - gj->a.y) < TILE - 8) {
gj->neutral = false; ghost_player[j] = ghost_player[i]; break;
}
}
}
for (int i = 0; i < NGHOSTS; i++) {
Ghost *g = &ghosts[i]; if (g->in_house || g->eaten) continue;
if (abs(pac.x - g->a.x) < TILE - 12 && abs(pac.y - g->a.y) < TILE - 12) {
if (g->scared) {
g->scared = false; g->eaten = true;
if (ghost_is_cpu[i] && !solo_mode()) { g->neutral = true; ghost_player[i] = -1; }   /* a COM ghost that gets eaten loses its paint and goes back to grey */
g->a.human = false; g->a.bt = 0;
play_sfx_named(1);
if (ach_local_pac()) { ach_stat_add(STAT_GHOSTS, 1); ach_stat_max(STAT_COMBO, ++ach_combo); }
say_now(&wav_v_ohno[say_rand() % 3]);   /* every ghost eaten: one of the three "oh no" lines */
int gpts = PTS_GHOST;
if (solo_mode()) { gpts = PTS_GHOST << (solo_combo < 3 ? solo_combo : 3); solo_combo++; }   /* solo: 200 / 400 / 800 / 1600 for each ghost eaten on one power pellet */
add_score(pac_player, gpts); if (state != ST_PLAY) return;
popup_add(g->a.x + TILE / 2, g->a.y + TILE / 2, gpts, EAT_FREEZE_FRAMES, 0, 0, 255, 255);
if (freeze_timer <= 0) freeze_mask = 0;
freeze_mask |= 1u << i; freeze_timer = EAT_FREEZE_FRAMES;
} else if (!g->neutral) {
winner = ghost_player[i];
if (ach_local_pac()) ach_stat_add(STAT_DEATHS, 1);
if (winner >= 0 && !ghost_is_cpu[i] && (!net_match || winner == net_my_slot)) ach_stat_add(STAT_CATCHES, 1);
{   /* voice first ("excellent <colour>"), then the death sfx + EXCELLENT card after it has finished */
const Wav *ev = (winner >= 0 && winner < 4) ? &wav_excellent[winner] : NULL;
int vf = (ev && ev->data) ? (int)((ev->len / 4) * 60u / AUDIO_FREQ) + 14 : 60;
death_freeze = vf < 60 ? 60 : vf > 240 ? 240 : vf;
if (solo_mode()) death_freeze = 45;
if (ev && ev->data) play_vo(ev, VO_VOLUME);
}
{   /* Dig Dug / Galaga: the death lasts as long as the skin's death sound is audible */
int k = cos_skin_of(pac_player);
int t = k == 2 /* Dig Dug */ ? sound_ticks(&wav_dd_die) : k == 3 /* Galaga */ ? sound_ticks(&wav_ga_die) : 0;
death_anim = t > 0 ? t : 72;
}
state = ST_DYING; death_timer = DEATH_TOTAL;
catch_ghost = i; catch_px = pac.x; catch_py = pac.y;
freeze_timer = 0; freeze_mask = 0;
stop_normal_siren();
stop_power_siren();
stage_music_stop();   /* no bgm under the "excellent <colour>" voice */
return;
}
}
}
}
typedef struct { SDL_Rect area; float scale; int cam_x, cam_y; bool is_circle; } Canvas;
static void color(SDL_Renderer *ren, Uint8 r, Uint8 g, Uint8 b) {
SDL_SetRenderDrawColor(ren, r, g, b, 255);
}
static void color_a(SDL_Renderer *ren, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
SDL_SetRenderDrawColor(ren, r, g, b, a);
}
static void span(SDL_Renderer *ren, const Canvas *c, int x, int y, int w, int h) {
if (w <= 0 || h <= 0) return;
SDL_Rect r = { x, y, w, h };
if (c->is_circle) {
int cx = c->area.x + c->area.w / 2, cy = c->area.y + c->area.h / 2; float rad = c->area.w / 2.0f;
if (x + w <= c->area.x || x >= c->area.x + c->area.w || y + h <= c->area.y || y >= c->area.y + c->area.h) return;
{   /* fast path: a rect that lies fully inside the circle is one draw call instead of one per scanline (this was the main FPS killer) */
float ir2 = (rad - 1.0f) * (rad - 1.0f);
float ax = (float)(x - cx), bx = (float)(x + w - 1 - cx), ay = (float)(y - cy), by = (float)(y + h - 1 - cy);
if (ax * ax + ay * ay <= ir2 && bx * bx + ay * ay <= ir2 && ax * ax + by * by <= ir2 && bx * bx + by * by <= ir2) { SDL_RenderFillRect(ren, &r); return; }
}
int m0 = h, m1 = h;   /* rows [m0,m1) are drawn as a single rect */
{
float axx = fabsf((float)(x - cx)), bxx = fabsf((float)(x + w - 1 - cx)), dxm = axx > bxx ? axx : bxx;
if (dxm < rad - 1.0f) {
float hh = sqrtf((rad - 1.0f) * (rad - 1.0f) - dxm * dxm);
int y0 = (int)ceilf((float)cy - hh), y1 = (int)floorf((float)cy + hh) + 1;
if (y0 < y) y0 = y;
if (y1 > y + h) y1 = y + h;
if (y1 > y0) { SDL_Rect mid = { x, y0, w, y1 - y0 }; SDL_RenderFillRect(ren, &mid); m0 = y0 - y; m1 = y1 - y; }
}
}
for (int py = 0; py < h; py++) {
if (py >= m0 && py < m1) { py = m1 - 1; continue; }
int screen_y = y + py; float dy = screen_y - cy; if (dy * dy > rad * rad) continue;
float dx = sqrtf(rad * rad - dy * dy); int left = (int)(cx - dx), right = (int)(cx + dx);
int clip_l = x > left ? x : left, clip_r = (x + w) < right ? (x + w) : right;
if (clip_r > clip_l) { SDL_Rect out = { clip_l, screen_y, clip_r - clip_l, 1 }; SDL_RenderFillRect(ren, &out); }
}
} else {
SDL_Rect o;
if (SDL_IntersectRect(&r, &c->area, &o)) SDL_RenderFillRect(ren, &o);
}
}
static void fill(SDL_Renderer *ren, const Canvas *c, int wx, int wy, int w, int h, Uint8 r, Uint8 g, Uint8 b) {
int x = c->area.x + (int)((wx - c->cam_x) * c->scale), y = c->area.y + (int)((wy - c->cam_y) * c->scale);
int pw = (int)(w * c->scale + 0.5f), ph = (int)(h * c->scale + 0.5f);
if (pw < 1) pw = 1;
if (ph < 1) ph = 1;
color(ren, r, g, b); span(ren, c, x, y, pw, ph);
}
static void fill_circle(SDL_Renderer *ren, const Canvas *c, int cx, int cy, int r, Uint8 cr, Uint8 cg, Uint8 cb, Uint8 alpha) {
color_a(ren, cr, cg, cb, alpha);
float scx = c->area.x + (cx - c->cam_x) * c->scale, scy = c->area.y + (cy - c->cam_y) * c->scale, sr = r * c->scale;
if (sr < 1.0f) sr = 1.0f;
if (sr <= 4.5f) {   /* small discs (pellets): a single rect is visually the same and far cheaper than one rect per scanline */
int dw = (int)(2.0f * sr + 0.5f); if (dw < 2) dw = 2;
span(ren, c, (int)(scx - dw * 0.5f), (int)(scy - dw * 0.5f), dw, dw);
return;
}
int ir = (int)ceilf(sr);
for (int v = -ir; v <= ir; v++) {
float d = sr * sr - (float)(v * v); if (d < 0) continue;
float hw = sqrtf(d);
span(ren, c, (int)(scx - hw), (int)scy + v, (int)(2 * hw) + 1, 1);
}
}
static void draw_rounded_rect(SDL_Renderer *ren, SDL_Rect rect, int radius, Uint8 r, Uint8 g, Uint8 b) {
SDL_SetRenderDrawColor(ren, r, g, b, 255);
SDL_Rect center = { rect.x + radius, rect.y, rect.w - radius * 2, rect.h };
SDL_Rect top = { rect.x, rect.y + radius, rect.w, rect.h - radius * 2 };
SDL_RenderFillRect(ren, &center); SDL_RenderFillRect(ren, &top);
for (int i = 0; i < radius; i++) {
int dy = radius - i; int dx = (int)(sqrt(radius * radius - dy * dy));
SDL_RenderDrawLine(ren, rect.x + radius - dx, rect.y + i, rect.x + radius, rect.y + i);
SDL_RenderDrawLine(ren, rect.x + rect.w - radius, rect.y + i, rect.x + rect.w - radius + dx, rect.y + i);
SDL_RenderDrawLine(ren, rect.x + radius - dx, rect.y + rect.h - 1 - i, rect.x + radius, rect.y + rect.h - 1 - i);
SDL_RenderDrawLine(ren, rect.x + rect.w - radius, rect.y + rect.h - 1 - i, rect.x + rect.w - radius + dx, rect.y + rect.h - 1 - i);
}
}
static const unsigned char FONT_DIG[10][7] = {
{0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}, {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02},
{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C},
};
static const unsigned char FONT_LET[26][7] = {
{0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}, {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},
{0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, {0x07,0x02,0x02,0x02,0x02,0x12,0x0C},
{0x11,0x12,0x14,0x18,0x14,0x12,0x11}, {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, {0x11,0x11,0x19,0x15,0x13,0x11,0x11}, {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},
{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, {0x1F,0x04,0x04,0x04,0x04,0x04,0x04},
{0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, {0x11,0x11,0x11,0x15,0x15,0x15,0x0A}, {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, {0x11,0x11,0x11,0x0A,0x04,0x04,0x04}, {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F},
};
static const unsigned char FONT_PUN[6][7] = {
{0x04,0x04,0x04,0x04,0x04,0x00,0x04}, {0x02,0x04,0x08,0x10,0x08,0x04,0x02}, {0x08,0x04,0x02,0x01,0x02,0x04,0x08}, {0x00,0x04,0x00,0x00,0x00,0x04,0x00}, {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, {0x00,0x04,0x04,0x1F,0x04,0x04,0x00},
};
static const unsigned char *glyph(char ch) {
if (ch >= '0' && ch <= '9') return FONT_DIG[ch - '0'];
if (ch >= 'A' && ch <= 'Z') return FONT_LET[ch - 'A'];
switch (ch) {
case '!': return FONT_PUN[0]; case '<': return FONT_PUN[1]; case '>': return FONT_PUN[2];
case ':': return FONT_PUN[3]; case '-': return FONT_PUN[4]; case '+': return FONT_PUN[5];
}
return NULL;
}
#define FONT_CELL 24
#define FONT_CAP  17.0f
#define FONT_TOP  4
static SDL_Texture *font_tv = NULL, *font_drc = NULL;
static bool  font_ready = false;
static short font_x0[96], font_w[96];
static int   font_adv_digit = 14;
/* ---- numbers.png: custom digit sprites (1 2 3 4 5 6 7 8 9 0 in one row) used for EVERY digit drawn with the UI font.
   Tinted with the same colour/alpha mods as the font, so every number keeps its colour. Falls back to the old font digits if the file is missing. ---- */
#define DIG_GAP 10   /* sprite px between digit cells */
static SDL_Texture *dig_tv = NULL, *dig_drc = NULL;
static SDL_Rect dig_src[10];
static bool  dig_ready = false;
static float dig_vs = 1.0f;          /* vertical stretch of the digit sprites (1 = normal); grows around the digit's centre line */
static bool  dig_suppress = false;   /* true while drawing the main menus / score popups: they keep the old font digits */
#define DIG_ON (dig_ready && !dig_suppress)
static float dig_maxw = 1.0f, dig_h = 1.0f, dig_adv_units = 14.0f;
static SDL_Texture *font_for(SDL_Renderer *ren) { return ren == tvRen ? font_tv : font_drc; }
static void font_cell_xy(int c, int *sx, int *sy) {
int n = c - 0x20, q = n / 25, k = n % 25;
*sx = ((q & 1)  ? 129 : 1) + (k % 5) * FONT_CELL;
*sy = ((q >> 1) ? 128 : 0) + (k / 5) * FONT_CELL;
}
static float font_adv(int c) {
if (c >= '0' && c <= '9') return DIG_ON ? dig_adv_units : (float)font_adv_digit;
if (c == ' ' || font_w[c - 0x20] <= 0) return 9;
return font_w[c - 0x20] + 3;
}
static void dig_draw(SDL_Renderer *ren, SDL_Texture *ft, int d, float fx, float top, float f) {
SDL_Texture *t = (ren == tvRen) ? dig_tv : dig_drc;
if (!t || d < 0 || d > 9) return;
Uint8 r = 255, g = 255, b = 255, a = 255;
if (ft) { SDL_GetTextureColorMod(ft, &r, &g, &b); SDL_GetTextureAlphaMod(ft, &a); }
float k = FONT_CAP * f / dig_h;   /* digit height = font cap height */
const SDL_Rect *sr = &dig_src[d];
float grow = (dig_vs - 1.0f) * FONT_CAP * f * 0.5f;
SDL_Rect dst = { (int)(fx + (dig_maxw - sr->w) * 0.5f * k + 0.5f), (int)(top - grow + 0.5f), (int)(sr->w * k + 0.5f), (int)(dig_h * k * dig_vs + 0.5f) };
SDL_SetTextureColorMod(t, r, g, b);
SDL_SetTextureAlphaMod(t, a);
SDL_RenderCopy(ren, t, sr, &dst);
}
static void load_digits(const char *path) {
SDL_Surface *raw = IMG_Load(path);
if (!raw) { SDL_Log("load_digits: cannot open %s", path); return; }
SDL_Surface *s = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGBA32, 0);
SDL_FreeSurface(raw);
if (!s) return;
bool has_alpha = false;
for (int y = 0; y < s->h && !has_alpha; y++) { const Uint8 *p = (const Uint8 *)s->pixels + y * s->pitch; for (int x = 0; x < s->w; x++, p += 4) if (p[3] < 255) { has_alpha = true; break; } }
for (int y = 0; y < s->h; y++) {   /* white glyphs + alpha, so SDL colour-mod can tint them */
Uint8 *p = (Uint8 *)s->pixels + y * s->pitch;
for (int x = 0; x < s->w; x++, p += 4) {
if (!has_alpha) p[3] = (Uint8)(255 - (p[0] + p[1] + p[2]) / 3);   /* dark-on-white image without transparency */
p[0] = p[1] = p[2] = 255;
}
}
int runs[10][2], n = 0, y0 = s->h, y1 = -1, start = -1;
for (int x = 0; x <= s->w; x++) {
bool on = false;
if (x < s->w) for (int y = 0; y < s->h; y++) {
if (((const Uint8 *)s->pixels)[y * s->pitch + x * 4 + 3] > 40) { on = true; if (y < y0) y0 = y; if (y > y1) y1 = y; }
}
if (on && start < 0) start = x;
if (!on && start >= 0) { if (n < 10) { runs[n][0] = start; runs[n][1] = x - 1; } n++; start = -1; }
}
if (n != 10 || y1 < y0) { SDL_Log("load_digits: expected 10 digits, found %d", n); SDL_FreeSurface(s); return; }
if (y0 > 0) y0--;
if (y1 < s->h - 1) y1++;
dig_h = (float)(y1 - y0 + 1); dig_maxw = 1.0f;
for (int i = 0; i < 10; i++) {
int d = (i + 1) % 10;   /* sheet order is 1 2 3 4 5 6 7 8 9 0 */
int x0 = runs[i][0] > 0 ? runs[i][0] - 1 : 0, x1 = runs[i][1] < s->w - 1 ? runs[i][1] + 1 : s->w - 1;
dig_src[d] = (SDL_Rect){ x0, y0, x1 - x0 + 1, y1 - y0 + 1 };
if (dig_src[d].w > dig_maxw) dig_maxw = (float)dig_src[d].w;
}
dig_adv_units = (dig_maxw + DIG_GAP) * FONT_CAP / dig_h;   /* fixed-width cells, so counting scores don't jitter */
dig_tv  = SDL_CreateTextureFromSurface(tvRen,  s);
dig_drc = SDL_CreateTextureFromSurface(drcRen, s);
SDL_FreeSurface(s);
SDL_Texture *ts[2] = { dig_tv, dig_drc };
for (int i = 0; i < 2; i++) if (ts[i]) { SDL_SetTextureBlendMode(ts[i], SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(ts[i], SDL_ScaleModeLinear); }
dig_ready = dig_tv && dig_drc;
}
static void load_font(const char *path) {
SDL_Surface *raw = IMG_Load(path);
if (!raw) { SDL_Log("load_font: cannot open %s", path); return; }
SDL_Surface *s = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGBA32, 0);
SDL_FreeSurface(raw);
if (!s) return;
for (int y = 0; y < s->h; y++) {
Uint8 *p = (Uint8 *)s->pixels + y * s->pitch;
for (int x = 0; x < s->w; x++, p += 4) {
bool green = p[1] > 200 && p[0] < 100 && p[2] < 100;
if (green || y >= 256 || p[3] == 0) { p[0] = p[1] = p[2] = p[3] = 0; }
else                                { p[0] = p[1] = p[2] = 255; }
}
}
for (int c = 0x20; c <= 0x7E; c++) {
int sx, sy, minx = 9999, maxx = -1;
font_cell_xy(c, &sx, &sy);
for (int y = sy; y < sy + FONT_CELL && y < s->h; y++) {
const Uint8 *p = (const Uint8 *)s->pixels + y * s->pitch + sx * 4;
for (int x = sx; x < sx + FONT_CELL && x < s->w; x++, p += 4)
if (p[3] > 16) { if (x - sx < minx) minx = x - sx; if (x - sx > maxx) maxx = x - sx; }
}
font_x0[c - 0x20] = (short)(maxx < 0 ? 0 : minx);
font_w[c - 0x20]  = (short)(maxx < 0 ? 0 : maxx - minx + 1);
}
font_adv_digit = 0;
for (int c = '0'; c <= '9'; c++) if (font_w[c - 0x20] > font_adv_digit) font_adv_digit = font_w[c - 0x20];
font_adv_digit += 3;
font_tv  = SDL_CreateTextureFromSurface(tvRen,  s);
font_drc = SDL_CreateTextureFromSurface(drcRen, s);
SDL_FreeSurface(s);
SDL_Texture *ts[2] = { font_tv, font_drc };
for (int i = 0; i < 2; i++) if (ts[i]) {
SDL_SetTextureBlendMode(ts[i], SDL_BLENDMODE_BLEND);
SDL_SetTextureScaleMode(ts[i], SDL_ScaleModeLinear);
}
font_ready = font_tv && font_drc;
}
static int text_width(const char *s, int px) {
if (!font_ready) return (int)strlen(s) * 6 * px - px;
float f = (float)px * 7.0f / FONT_CAP, w = 0.0f;
for (; *s; s++) { int c = (unsigned char)*s; if (c < 0x20 || c > 0x7E) continue; w += font_adv(c) * f; }
return (int)(w - 3.0f * f);
}
static void draw_text(SDL_Renderer *ren, const SDL_Rect *clip, int x, int y, int px, const char *s, Uint8 r, Uint8 g, Uint8 b) {
SDL_Texture *ft = font_ready ? font_for(ren) : NULL;
if (ft) {
float f = (float)px * 7.0f / FONT_CAP, fx = (float)x;
SDL_SetTextureColorMod(ft, r, g, b);
SDL_RenderSetClipRect(ren, clip);
for (; *s; s++) {
int c = (unsigned char)*s; if (c < 0x20 || c > 0x7E) continue;
if (DIG_ON && c >= '0' && c <= '9') { dig_draw(ren, ft, c - '0', fx, (float)y, f); fx += font_adv(c) * f; continue; }
int gw = font_w[c - 0x20];
if (c != ' ' && gw > 0) {
int sx, sy; font_cell_xy(c, &sx, &sy);
SDL_Rect src = { sx + font_x0[c - 0x20], sy, gw, FONT_CELL };
SDL_Rect dst = { (int)(fx + 0.5f), y - (int)(FONT_TOP * f + 0.5f), (int)(gw * f + 0.5f), (int)(FONT_CELL * f + 0.5f) };
SDL_RenderCopy(ren, ft, &src, &dst);
}
fx += font_adv(c) * f;
}
SDL_RenderSetClipRect(ren, NULL);
return;
}
color(ren, r, g, b);
for (; *s; s++, x += 6 * px) {
const unsigned char *gl = glyph(*s); if (!gl) continue;
for (int row = 0; row < 7; row++) for (int col = 0; col < 5; col++)
if (gl[row] & (0x10 >> col)) {
SDL_Rect out = { x + col * px, y + row * px, px, px }, dst;
if (SDL_IntersectRect(&out, clip, &dst)) SDL_RenderFillRect(ren, &dst);
}
}
}
static void draw_text_center(SDL_Renderer *ren, int cx, int y, int px, const char *s, Uint8 r, Uint8 g, Uint8 b) {
SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H };
draw_text(ren, &all, cx - text_width(s, px) / 2, y, px, s, r, g, b);
}
static void draw_pac_prim(SDL_Renderer *ren, const Canvas *c, int cx, int cy, int r, int fx, int fy, float half_angle) {
float scx = c->area.x + (cx - c->cam_x) * c->scale, scy = c->area.y + (cy - c->cam_y) * c->scale, sr = r * c->scale;
if (sr < 1.0f) sr = 1.0f;
if (state == ST_DYING) {
int el = DEATH_TOTAL - death_timer - DEATH_FREEZE_FRAMES;
if (el >= 0) {
if (el >= DEATH_ANIM_FRAMES) return;
float p = (float)el / (float)DEATH_ANIM_FRAMES;
half_angle = 0.05f + p * 1.57f; sr = sr * (1.0f - p); if (sr < 1.0f) return; fy = 0; fx = -1;
}
}
if (fx == 0 && fy == 0) fx = -1;
bool horiz = (fx != 0); float t = tanf(half_angle); int ir = (int)ceilf(sr);
color(ren, 255, 255, 0);
for (int v = -ir; v <= ir; v++) {
float d = sr * sr - (float)(v * v); if (d < 0) continue;
float h = sqrtf(d), edge = (t > 0.02f) ? fminf(h, fabsf((float)v) / t) : h;
float a, b;
if (horiz) { if (fx > 0) { a = -h; b = edge; } else { a = -edge; b = h; } span(ren, c, (int)(scx + a), (int)scy + v, (int)(b - a) + 1, 1); }
else { if (fy > 0) { a = -h; b = edge; } else { a = -edge; b = h; } span(ren, c, (int)scx + v, (int)(scy + a), 1, (int)(b - a) + 1); }
}
}
static void draw_ghost_prim(SDL_Renderer *ren, const Canvas *c, int idx) {
const Ghost *gh = &ghosts[idx]; int cx = gh->a.x + TILE / 2, cy = gh->a.y + TILE / 2; const int R = TILE / 2 - 2;
if (gh->eaten) {
int fx = gh->a.face_x, fy = gh->a.face_y;
fill_circle(ren, c, cx - 8, cy - 4, 6, 255, 255, 255, 255); fill_circle(ren, c, cx + 8, cy - 4, 6, 255, 255, 255, 255);
fill_circle(ren, c, cx - 8 + fx * 2, cy - 4 + fy * 2, 3, 0, 0, 255, 255); fill_circle(ren, c, cx + 8 + fx * 2, cy - 4 + fy * 2, 3, 0, 0, 255, 255);
return;
}
bool scared = gh->scared, flash = scared && fright_timer < FRIGHT_FLASH && ((gframe / 10) % 2 == 0);
Uint8 br = GHOST_COL[idx][0], bg = GHOST_COL[idx][1], bb = GHOST_COL[idx][2];
if (gh->neutral) { br = 128; bg = 128; bb = 128; }
if (scared) { br = 33; bg = 33; bb = 222; }
if (flash)  { br = 255; bg = 255; bb = 255; }
fill_circle(ren, c, cx, cy - 2, R, br, bg, bb, 255); fill(ren, c, cx - R, cy - 2, 2 * R, R + 2, br, bg, bb);
int foot_w = (2 * R) / 3, phase = (gframe / 8) % 2;
for (int i = 0; i < 3; i++) {
if ((i + phase) % 2 == 0) fill(ren, c, cx - R + i * foot_w, cy + R - 8, foot_w, 6, br, bg, bb);
else fill(ren, c, cx - R + i * foot_w, cy + R - 4, foot_w, 2, br, bg, bb);
}
if (!scared) {
int fx = gh->a.face_x, fy = gh->a.face_y;
fill_circle(ren, c, cx - 8, cy - 4, 7, 255, 255, 255, 255); fill_circle(ren, c, cx + 8, cy - 4, 7, 255, 255, 255, 255);
fill_circle(ren, c, cx - 8 + fx * 3, cy - 4 + fy * 3, 4, 0, 0, 255, 255); fill_circle(ren, c, cx + 8 + fx * 3, cy - 4 + fy * 3, 4, 0, 0, 255, 255);
} else {
fill(ren, c, cx - 8, cy - 4, 4, 4, 255, 255, 255); fill(ren, c, cx + 4, cy - 4, 4, 4, 255, 255, 255);
for (int i = 0; i < 5; i++) fill(ren, c, cx - 10 + i * 4, cy + 4 + (i % 2) * 2, 4, 2, 255, 255, 255);
}
}
static void draw_fruit_prim(SDL_Renderer *ren, const Canvas *c) {
int cx = fruit_tx * TILE + TILE / 2, cy = fruit_ty * TILE + TILE / 2;
fill(ren, c, cx - 2, cy - 18, 4, 14, 60, 200, 60);
fill_circle(ren, c, cx - 10, cy + 6, 11, 230, 20, 40, 255); fill_circle(ren, c, cx + 10, cy + 6, 11, 230, 20, 40, 255);
fill_circle(ren, c, cx - 13, cy + 2, 3, 255, 160, 170, 255); fill_circle(ren, c, cx + 7, cy + 2, 3, 255, 160, 170, 255);
}
#define SPR_SCALE 3
#define DOT_MUL   1.9f    /* normal pellets drawn this much bigger than the sprite sheet size */
#define POWER_MUL 1.12f   /* power pellets: only a tiny bit bigger */
#define SPR_BASE  14
typedef struct { short x, y, w, h; signed char ox, oy; } Spr;
typedef struct { SDL_Texture *norm, *chr, *chr_gray, *v3d, *v3d_flash, *v3d_gray, *cosm; } GameTex;   /* norm = game_sprites.png (GBA panel); chr* = game2_sprites.png (Pac-Man, ghosts, dots, fruit); v3d* = 3dview.png */
static bool spr3d_on = false;   /* true only while a 3D ghost view is being rendered */
static GameTex gtex_tv, gtex_drc;
/* All rects below are in game2_sprites.png. Its ghost rows are red, pink, cyan, green; player order is red, cyan, pink, green. */
#define GHOST_ROW_Y(row) ((row) == 1 ? 103 : (row) == 2 ? 86 : 69 + 17 * (row))
#define GHOST_SPR(col, row) { (short)(340 + 17 * (col)), (short)GHOST_ROW_Y(row), 14, 14, 0, 0 }
static const int GHOST_ROW[NGHOSTS] = { 0, 2, 1 };
#define NEUTRAL_ROW 0   /* grey COM ghosts use the red sprite, tinted grey */
static const Spr FRIGHT_SPR[4] = {   /* blue, blue, white, white */
    { 476, 69, 14, 14, 0, 0 }, { 493, 69, 14, 14, 0, 0 }, { 510, 69, 14, 14, 0, 0 }, { 527, 69, 14, 14, 0, 0 },
};
static const Spr EYES_SPR[4] = {   /* right, left, up, down */
    { 479, 89, 10, 5, 3, 3 }, { 494, 89, 10, 5, 1, 3 }, { 512, 87, 10, 5, 2, 1 }, { 529, 90, 10, 5, 2, 4 },
};
static const Spr PAC_SPR[4][2] = {   /* right, left, up, down: { wide open, half open } */
    { { 340,  1,  9, 14, 0, 0 }, { 357,  1, 13, 14, 0, 0 } },
    { { 345, 18,  9, 14, 5, 0 }, { 358, 18, 13, 14, 1, 0 } },
    { { 340, 40, 14,  9, 0, 5 }, { 357, 36, 14, 13, 0, 1 } },
    { { 340, 52, 14,  9, 0, 0 }, { 357, 52, 14, 13, 0, 0 } },
};
static const Spr PAC_CLOSED = { 374, 1, 14, 14, 0, 0 };
static const Spr DEATH_SPR[] = {
    { 374,  1, 14, 14, 0, 0 }, { 357, 36, 14, 13, 0, 1 }, { 340, 40, 14,  9, 0, 5 }, { 391,  6, 14,  9, 0, 5 },
    { 408,  7, 15,  8, 0, 6 }, { 425,  9, 15,  6, 0, 8 }, { 442, 10, 15,  5, 0, 9 }, { 459,  9, 15,  6, 0, 8 },
    { 477,  8, 13,  7, 1, 7 }, { 498,  8,  5,  7, 5, 7 }, { 517,  8,  1,  6, 7, 7 }, { 528,  6, 13, 10, 1, 5 },
};
#define DEATH_SPR_N ((int)(sizeof DEATH_SPR / sizeof DEATH_SPR[0]))
static const Spr DOT_SPR   = { 538, 47, 2, 2, 0, 0 };
static const Spr POWER_SPR = { 545, 45, 7, 7, 0, 0 };
static const Spr FRUIT_SPR[FRUIT_KINDS] = {   /* game2_sprites.png */
    { 375, 52, 12, 12, 1, 1 }, { 392, 52, 11, 12, 1, 1 }, { 409, 52, 12, 12, 1, 1 }, { 426, 52, 12, 12, 1, 1 },   /* cherry, strawberry, orange, apple */
    { 444, 51, 11, 14, 1, 0 }, { 460, 53, 11, 11, 1, 1 }, { 477, 52, 12, 13, 1, 0 }, { 496, 52,  7, 13, 3, 0 },   /* melon, galaxian, bell, key */
};
static int face_dir(int fx, int fy) {
if (fx > 0) return 0;
if (fx < 0) return 1;
if (fy < 0) return 2;
if (fy > 0) return 3;
return 1;
}
static SDL_RendererFlip blit_flip = SDL_FLIP_NONE;   /* set to SDL_FLIP_HORIZONTAL around a blit to mirror it (the pizza ghosts facing left) */
static void blit_spr_ex(SDL_Renderer *ren, const Canvas *c, SDL_Texture *tex, const Spr *s, int cx, int cy, double angle) {
if (!tex) return;
float wx = (float)(cx - (SPR_BASE * SPR_SCALE) / 2 + s->ox * SPR_SCALE);
float wy = (float)(cy - (SPR_BASE * SPR_SCALE) / 2 + s->oy * SPR_SCALE);
int x0 = c->area.x + (int)floorf((wx - c->cam_x) * c->scale + 0.5f);
int y0 = c->area.y + (int)floorf((wy - c->cam_y) * c->scale + 0.5f);
int x1 = c->area.x + (int)floorf((wx + s->w * SPR_SCALE - c->cam_x) * c->scale + 0.5f);
int y1 = c->area.y + (int)floorf((wy + s->h * SPR_SCALE - c->cam_y) * c->scale + 0.5f);
SDL_Rect dst = { x0, y0, x1 - x0, y1 - y0 };
if (dst.w < 1 || dst.h < 1) return;
if (c->is_circle) {
float mx = (float)(c->area.x + c->area.w / 2), my = (float)(c->area.y + c->area.h / 2);
float dx = dst.x + dst.w / 2.0f - mx, dy = dst.y + dst.h / 2.0f - my, rad = c->area.w / 2.0f;
if (dx * dx + dy * dy > rad * rad) return;
}
SDL_Rect src = { s->x, s->y, s->w, s->h };
SDL_RenderSetClipRect(ren, &c->area);
SDL_RenderCopyEx(ren, tex, &src, &dst, angle, NULL, blit_flip);
SDL_RenderSetClipRect(ren, NULL);
}
static void blit_spr(SDL_Renderer *ren, const Canvas *c, SDL_Texture *tex, const Spr *s, int cx, int cy) { blit_spr_ex(ren, c, tex, s, cx, cy, 0.0); }
static void recolor_gray(SDL_Surface *s) {
    for (int y = 0; y < s->h; y++) {
        Uint8 *p = (Uint8 *)s->pixels + y * s->pitch;
        for (int x = 0; x < s->w; x++, p += 4) {
            if (p[3] == 0) continue;
            Uint8 l = (Uint8)((p[0] * 30 + p[1] * 59 + p[2] * 11) / 100);
            p[0] = p[1] = p[2] = l;
        }
    }
}
static SDL_Texture *make_tex(SDL_Renderer *ren, SDL_Surface *s) {
SDL_Texture *t = SDL_CreateTextureFromSurface(ren, s);
if (t) { SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest); }
return t;
}
static SDL_Surface *load_rgba(const char *path) {
    SDL_Surface *raw = IMG_Load(path);
    if (!raw) { SDL_Log("load_rgba: cannot open %s", path); return NULL; }
    SDL_Surface *s = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(raw);
    return s;
}
static void load_game_tex(SDL_Renderer *ren, GameTex *g, const char *path, const char *chr_path) {
    memset(g, 0, sizeof *g);
    SDL_Surface *s = load_rgba(path);
    if (s) { g->norm = make_tex(ren, s); SDL_FreeSurface(s); }
    s = load_rgba(chr_path);
    if (!s) return;
    g->chr = make_tex(ren, s);
    recolor_gray(s); g->chr_gray = make_tex(ren, s);
    SDL_FreeSurface(s);
}
/* 3dview.png: swap body <-> face colours of the frightened ghosts for the white flash; mode 1 = grey (neutral COM ghosts) */
static void recolor3d(SDL_Surface *s, int mode) {
for (int y = 0; y < s->h; y++) {
Uint8 *p = (Uint8 *)s->pixels + y * s->pitch;
for (int x = 0; x < s->w; x++, p += 4) {
if (p[3] == 0) continue;
if (mode == 0) {
if (p[0] == 33 && p[1] == 33 && p[2] == 255)        { p[0] = 248; p[1] = 248; p[2] = 248; }
else if (p[0] == 222 && p[1] == 222 && p[2] == 255) { p[0] = 248; p[1] = 0;   p[2] = 0;   }
} else {
int l = (p[0] * 30 + p[1] * 59 + p[2] * 11) / 100;
l = l * 17 / 10; if (l > 255) l = 255;   /* red is dark in greyscale: lift it to about the COM grey used elsewhere */
p[0] = p[1] = p[2] = (Uint8)l;
}
}
}
}
#define SHEET3D_W 150   /* width of 3dview.png: the loaded texture is 2x this wide, the right half being a mirrored copy */
static void load_game_tex3d(SDL_Renderer *ren, GameTex *g, const char *path) {
SDL_Surface *raw = IMG_Load(path);
if (!raw) return;
SDL_Surface *one = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGBA32, 0);
SDL_FreeSurface(raw);
if (!one) return;
if (one->w != SHEET3D_W) { SDL_FreeSurface(one); return; }
SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, one->w * 2, one->h, 32, SDL_PIXELFORMAT_RGBA32);
if (!s) { SDL_FreeSurface(one); return; }
for (int y = 0; y < one->h; y++) {
const Uint32 *src = (const Uint32 *)((const Uint8 *)one->pixels + y * one->pitch);
Uint32 *dst = (Uint32 *)((Uint8 *)s->pixels + y * s->pitch);
for (int x = 0; x < one->w; x++) { dst[x] = src[x]; dst[one->w * 2 - 1 - x] = src[x]; }
}
SDL_FreeSurface(one);
g->v3d = make_tex(ren, s);
SDL_Surface *v = SDL_DuplicateSurface(s);
if (v) { recolor3d(v, 0); g->v3d_flash = make_tex(ren, v); SDL_FreeSurface(v); }
v = SDL_DuplicateSurface(s);
if (v) { recolor3d(v, 1); g->v3d_gray = make_tex(ren, v); SDL_FreeSurface(v); }
SDL_FreeSurface(s);
}
static void free_game_tex(GameTex *g) {
    SDL_Texture *all[] = { g->norm, g->chr, g->chr_gray, g->v3d, g->v3d_flash, g->v3d_gray, g->cosm };
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) if (all[i]) SDL_DestroyTexture(all[i]);
    memset(g, 0, sizeof *g);
}
static const GameTex *game_tex_for(SDL_Renderer *ren) {
const GameTex *g = (ren == tvRen) ? &gtex_tv : &gtex_drc;
return (g->norm && g->chr) ? g : NULL;
}
/* ================= COSMETICS (accesory.png) =================
   HATS sit on top of the character (or over its eyes for the shades); SKINS replace the whole character and lock the hat slot.
   Every player (P1..P4) has their own loadout, picked on the CUSTOMIZE screen after "How Many Players?". It follows the PLAYER, not the role:
   whoever is Pac-Man or a ghost this round wears it. Offline matches only (online players cannot see each other's cosmetics yet).
   accesory.png: hats in the top row, skins below. Add a hat / skin by adding its rect to HATS / SKIN_SPR and bumping N_HATS / N_SKINS. */
#define N_HATS  13
#define N_SKINS 4   /* skin 1 = Rally-X, 2 = Dig Dug, 3 = Galaga, 4 = Pizza (all in accesory.png); they come in the colour of the character wearing them */
typedef struct { const char *name; short x, y, w, h; bool face; signed char fy; } HatDef;   /* face = sits over the eyes instead of on top of the head; fy = extra pixels down (the mustache sits on the mouth) */
static const HatDef HATS[N_HATS] = {
    { "Santa Hat",  2, 277, 15,  9, false },
    { "Shades",    20, 276, 16, 10, true  },
    { "Pineapple", 39, 277, 14,  9, false },
    { "Fedora",    56, 277, 14,  9, false },
    { "Top Hat",   90, 275, 14, 11, false },
    { "Headband",  74, 283, 12,  3, true, -2 },
    { "Banana Peel",   106, 277, 14,  9, false },
    { "Xmas Lights",   123, 282, 14,  6, false },
    { "Pumpkin",       141, 277, 14,  9, false },
    { "Leaf",          159, 279, 10,  7, false },
    { "Cheetah Bandana", 170, 279, 18,  9, false },
    { "Plunger",       192, 273,  9, 13, false },
    { "Helmet",        204, 276, 14, 10, false },
};
static const char *SKIN_NAME[N_SKINS] = { "Rally-X", "Dig Dug", "Galaga", "Pizza" };
/* Rally-X comes in the colour of the character wearing it. accesory.png order: red, cyan, green, pink, yellow (the art points up; it is rotated to the heading) */
static const Spr SKIN_SPR[5] = {
    {  7, 295, 14, 15, 0, 0 }, { 23, 295, 14, 15, 0, 0 }, { 39, 295, 14, 15, 0, 0 }, { 55, 295, 14, 15, 0, 0 }, { 71, 295, 14, 14, 0, 0 },
};
static const int SKIN_OF_PLAYER[NPLAYERS] = { 0, 1, 3, 2 };   /* ghost players are red, cyan, pink, green -> sheet order red, cyan, green, pink */
#define SKIN_PAC 4                                              /* Pac-Man = yellow */
static const Spr SKIN_SCARED_SPR[2] = { { 112, 295, 14, 14, 0, 0 }, { 128, 295, 14, 14, 0, 0 } };   /* frightened ghost as a car: blue, flashing white */
static const Spr BANG_SPR = { 87, 291, 22, 19, -4, -3 };                                           /* Rally-X crash: replaces Pac-Man's death animation */
static int cos_hat[NPLAYERS], cos_skin[NPLAYERS];   /* equipped per player: 0 = nothing, 1.. = item number */
static unsigned cos_own_hat = (1u << N_HATS) - 1u, cos_own_skin = (1u << N_SKINS) - 1u;   /* what you own: bit (i-1) = item i. Everything starts unlocked; call cos_grant_*() to hand items out instead */
static bool cos_owns(unsigned own, int i) { return i == 0 || ((own >> (i - 1)) & 1u); }
__attribute__((unused)) static void cos_grant_hat(int i)  { if (i >= 1 && i <= N_HATS)  cos_own_hat  |= 1u << (i - 1); }
__attribute__((unused)) static void cos_grant_skin(int i) { if (i >= 1 && i <= N_SKINS) cos_own_skin |= 1u << (i - 1); }
static void cos_clamp(void) {   /* never wear something you do not own (bad save file) */
    for (int p = 0; p < NPLAYERS; p++) {
        if (cos_hat[p]  < 0 || cos_hat[p]  > N_HATS  || !cos_owns(cos_own_hat,  cos_hat[p]))  cos_hat[p]  = 0;
        if (cos_skin[p] < 0 || cos_skin[p] > N_SKINS || !cos_owns(cos_own_skin, cos_skin[p])) cos_skin[p] = 0;
    }
}
static int cos_skin_of(int p) { return (p < 0 || p >= NPLAYERS) ? 0 : net_match ? net_skin[p] : cos_skin[p]; }
static int cos_hat_of(int p)  { return (p < 0 || p >= NPLAYERS || cos_skin_of(p)) ? 0 : net_match ? net_hat[p] : cos_hat[p]; }   /* a skin locks the hat slot (the hat comes back when the skin is taken off) */
/* ---- Dig Dug skin (accesory.png) ----
   Pac-Man = Dig Dug (4 headings x 2 walk frames, the sheet's red pump overlay is removed), ghosts = Pookas in the ghost colours.
   Pooka rows: A = heading right / up, B = heading left / down. Frightened = dark blue Pooka, flashing lavender-white. Eaten = just the goggles. */
#define SKIN_RALLYX 1
#define SKIN_DIGDUG 2
#define SKIN_GALAGA 3
#define SKIN_PIZZA  4
/* ---- Pizza skin (accesory.png, bottom left): Pac-Man = a pizza with a slice missing, ghosts = ghosts with a mouth, a bit of pizza on their chin ----
   Pac-Man: [heading right, left, up, down][0 = small mouth, 1 = wide mouth]; the offsets keep the round body in the same place in the 14x14 box.
   Ghosts: [sheet row: red, pink, cyan, green][heading right, left (= right mirrored), up, down][walk frame]. Frightened: dark blue / flashing lavender-white. */
static const Spr PZ_PAC[4][2] = {
    { { 21, 372, 13, 14, 0, 0 }, {  4, 372, 11, 14, 0, 0 } },   /* right */
    { { 21, 396, 13, 14, 1, 0 }, {  6, 396, 11, 14, 3, 0 } },   /* left  */
    { { 20, 414, 14, 13, 0, 1 }, {  3, 416, 14, 11, 0, 3 } },   /* up    */
    { { 20, 430, 14, 13, 0, 0 }, {  3, 430, 14, 11, 0, 0 } },   /* down  */
};
#define PZG(y) { { { 38, (y), 14, 14, 0, 0 }, { 55, (y), 14, 14, 0, 0 } }, { { 38, (y), 14, 14, 0, 0 }, { 55, (y), 14, 14, 0, 0 } }, \
                 { { 106, (y), 14, 14, 0, 0 }, { 123, (y), 14, 14, 0, 0 } }, { { 140, (y), 14, 14, 0, 0 }, { 157, (y), 14, 14, 0, 0 } } }
static const Spr PZ_GHOST[4][4][2] = { PZG(388), PZG(405), PZG(422), PZG(439) };
static const int PZ_ROW_OF_PLAYER[NPLAYERS] = { 0, 2, 1, 3 };   /* ghost players are red, cyan, pink, green -> pizza sheet rows red, pink, cyan, green */
static const Spr PZ_SCARED[2][2] = { { { 173, 439, 14, 14, 0, 0 }, { 190, 439, 14, 14, 0, 0 } }, { { 207, 439, 14, 14, 0, 0 }, { 224, 439, 14, 14, 0, 0 } } };
static const Spr PZ_BOX[2] = { { 47, 373, 25, 12, -5, 1 }, { 77, 373, 13, 12, 0, 1 } };   /* death: the open pizza box (lid + base side by side, one 25x12 sprite), then the closed box */
static void pz_blit_ghost(SDL_Renderer *ren, const Canvas *c, SDL_Texture *tex, const Spr *sp, int cx, int cy, int dir) {
    if (dir == 1) blit_flip = SDL_FLIP_HORIZONTAL;   /* left = right mirrored */
    blit_spr(ren, c, tex, sp, cx, cy);
    blit_flip = SDL_FLIP_NONE;
}
static const Spr GA_SHIP = { 6, 316, 15, 16, -1, -1 };   /* Pac-Man: the fighter (art points up) */
/* ghosts: [colour red, cyan, green, pink, frightened blue, flashing][walk frame]; the art points left */
#define GA(x) { { (x), 339, 10, 13, 2, 0 }, { (x), 356, 10, 9, 2, 2 } }
static const Spr GA_BUG[6][2] = { GA(8), GA(23), GA(38), GA(52), GA(66), GA(79) };
static const double GA_BUG_ANG[4] = { 180.0, 0.0, 90.0, 270.0 };   /* right, left, up, down */
#define GA_BOOM_STEP  6   /* ticks (60 = 1 second) for each of the first 4 explosion frames */
#define GA_BOOM_LAST  9   /* the last, widest frame stays a bit longer */
static const Spr GA_BOOM[5] = {   /* the exploding particles, small to wide */
    {  52, 322,  8,  8,  3,  3 }, {  70, 320, 12, 13,  1,  0 }, {  92, 318, 16, 16, -1, -1 },
    { 120, 312, 28, 28, -7, -7 }, { 151, 310, 32, 32, -9, -9 },
};
static const Spr DD_PAC[8] = {   /* right, right, up, up, left, left, down, down (14x14, two walk frames per heading) */
    {  1, 17, 14, 14, 0, 0 }, { 17, 17, 14, 14, 0, 0 }, { 33, 17, 14, 14, 0, 0 }, { 49, 17, 14, 14, 0, 0 },
    { 65, 17, 14, 14, 0, 0 }, { 81, 17, 14, 14, 0, 0 }, { 97, 17, 14, 14, 0, 0 }, { 113, 17, 14, 14, 0, 0 },
};
static const int DD_PAC_BASE[4] = { 0, 4, 2, 6 };   /* face_dir() order (right, left, up, down) -> first frame in DD_PAC */
/* Pooka[colour in sheet order red, cyan, green, pink][row A/B][walk frame]; frightened[dark blue / lavender][row][frame] */
#define PK(x, y, ox, oy) { (x), (y), 13, 12, (ox), (oy) }
static const Spr DD_POOKA[4][2][2] = {
    { { PK( 1, 147, 0, 2), PK(17, 145, 0, 0) }, { PK( 2, 163, 1, 2), PK(18, 161, 1, 0) } },   /* red */
    { { PK( 1, 177, 0, 2), PK(17, 175, 0, 0) }, { PK( 2, 193, 1, 2), PK(18, 191, 1, 0) } },   /* cyan */
    { { PK( 1, 209, 0, 2), PK(17, 207, 0, 0) }, { PK( 2, 225, 1, 2), PK(18, 223, 1, 0) } },   /* green */
    { { PK( 1, 241, 0, 2), PK(17, 239, 0, 0) }, { PK( 2, 257, 1, 2), PK(18, 255, 1, 0) } },   /* pink */
};
static const Spr DD_SCARED[2][2][2] = {
    { { PK(36, 240, 0, 2), PK(52, 238, 0, 0) }, { PK(37, 256, 1, 2), PK(53, 254, 1, 0) } },   /* dark blue */
    { { PK(36, 208, 0, 2), PK(52, 206, 0, 0) }, { PK(37, 224, 1, 2), PK(53, 222, 1, 0) } },   /* lavender-white (flashing) */
};
static const Spr DD_EYES = { 50, 149, 12, 7, 1, 3 };   /* a Pooka's goggles = the "eyes only" ghost */
#define DDF(x, y) { (x), (y), 16, 16, -1, -1 }
static const Spr DD_DIE[4][3] = {   /* face_dir() order: the 3 falling frames for each direction */
    { DDF( 0, 112), DDF(16, 112), DDF( 32, 112) },   /* right */
    { DDF( 0, 128), DDF(16, 128), DDF( 32, 128) },   /* left */
    { DDF(64, 112), DDF(80, 112), DDF( 96, 112) },   /* up */
    { DDF(64, 128), DDF(80, 128), DDF( 96, 128) },   /* down */
};
static const Spr DD_POOF = { 48, 112, 16, 16, -1, -1 };
static SDL_Texture *cos_tex_for(const GameTex *g, int skin) { return skin ? g->cosm : NULL; }
static int cos_active(const GameTex *g, int p) {   /* the skin player p really wears right now (0 if its sheet did not load, so the normal art is used instead) */
    int k = cos_skin_of(p);
    return (k && g && cos_tex_for(g, k)) ? k : 0;
}
static const Wav *cos_start_sfx(void) {
    int k = cos_skin_of(pac_player);
    if (k == SKIN_RALLYX && wav_rx_start.data) return &wav_rx_start;
    if (k == SKIN_DIGDUG && wav_dd_start.data) return &wav_dd_start;
    if (k == SKIN_GALAGA && wav_ga_start.data) return &wav_ga_start;
    return NULL;
}
static const Wav *cos_death_sfx(void) {
    int k = cos_skin_of(pac_player);
    if (k == SKIN_RALLYX && wav_rx_crash.data) return &wav_rx_crash;
    if (k == SKIN_DIGDUG && wav_dd_die.data) return &wav_dd_die;
    if (k == SKIN_GALAGA && wav_ga_die.data) return &wav_ga_die;
    return NULL;
}
static void cos_draw_scared(SDL_Renderer *ren, const Canvas *c, const GameTex *g, int skin, bool flash, int cx, int cy, int dir, int anim) {
    static const double ANG[4] = { 90.0, 270.0, 0.0, 180.0 };
    if (skin == SKIN_DIGDUG) {
        if (g->cosm) blit_spr(ren, c, g->cosm, &DD_SCARED[flash ? 1 : 0][(dir == 1 || dir == 3) ? 1 : 0][anim & 1], cx, cy);
        return;
    }
    if (!g->cosm) return;
    if (skin == SKIN_PIZZA) { pz_blit_ghost(ren, c, g->cosm, &PZ_SCARED[flash ? 1 : 0][anim & 1], cx, cy, dir); return; }
    if (skin == SKIN_GALAGA) { blit_spr_ex(ren, c, g->cosm, &GA_BUG[flash ? 5 : 4][anim & 1], cx, cy, GA_BUG_ANG[dir & 3]); return; }
    blit_spr_ex(ren, c, g->cosm, &SKIN_SCARED_SPR[flash ? 1 : 0], cx, cy, ANG[dir & 3]);
}
static void cos_draw_skin(SDL_Renderer *ren, const Canvas *c, const GameTex *g, int skin, int who, int cx, int cy, int dir, int anim) {   /* who = ghost player 0..3, or -1 for Pac-Man; dir = face_dir(): right, left, up, down; anim = walk frame 0 / 1 */
    static const double ANG[4] = { 90.0, 270.0, 0.0, 180.0 };
    if (skin == SKIN_DIGDUG) {
        if (!g->cosm) return;
        if (who >= 0 && who < NPLAYERS) blit_spr(ren, c, g->cosm, &DD_POOKA[SKIN_OF_PLAYER[who]][(dir == 1 || dir == 3) ? 1 : 0][anim & 1], cx, cy);
        else blit_spr(ren, c, g->cosm, &DD_PAC[DD_PAC_BASE[dir & 3] + (anim & 1)], cx, cy);
        return;
    }
    if (!g->cosm || skin < 1 || skin > N_SKINS) return;
    if (skin == SKIN_PIZZA) {
        if (who >= 0 && who < NPLAYERS) pz_blit_ghost(ren, c, g->cosm, &PZ_GHOST[PZ_ROW_OF_PLAYER[who]][dir & 3][anim & 1], cx, cy, dir & 3);
        else blit_spr(ren, c, g->cosm, &PZ_PAC[dir & 3][anim & 1 ? 1 : 0], cx, cy);
        return;
    }
    if (skin == SKIN_GALAGA) {
        if (who >= 0 && who < NPLAYERS) blit_spr_ex(ren, c, g->cosm, &GA_BUG[SKIN_OF_PLAYER[who]][anim & 1], cx, cy, GA_BUG_ANG[dir & 3]);
        else blit_spr_ex(ren, c, g->cosm, &GA_SHIP, cx, cy, ANG[dir & 3]);
        return;
    }
    blit_spr_ex(ren, c, g->cosm, &SKIN_SPR[(who >= 0 && who < NPLAYERS) ? SKIN_OF_PLAYER[who] : SKIN_PAC], cx, cy, ANG[dir & 3]);
}
static void cos_draw_death(SDL_Renderer *ren, const Canvas *c, const GameTex *g, int skin, int el, int cx, int cy, int dir) {   /* el = frames since the death animation began */
    if (skin == SKIN_DIGDUG) {
        const Spr *d;
        int face = death_anim * DD_DEATH_FACE_PCT / 100, fall = death_anim * DD_DEATH_FALL_PCT / 100, lie = death_anim * DD_DEATH_LIE_PCT / 100;
        int t = el - face;   /* time since the fall started */
        if (t < 0) d = &DD_PAC[DD_PAC_BASE[dir & 3]];   /* standing */
        else if (t < fall) d = &DD_DIE[dir & 3][t * 3 / fall];
        else if (t < fall + lie) d = &DD_DIE[dir & 3][2];
        else d = &DD_POOF;
        blit_spr(ren, c, g->cosm, d, cx, cy);
        return;
    }
    if (skin == SKIN_GALAGA) {
        int i = el / GA_BOOM_STEP;
        if (i < 4) blit_spr(ren, c, g->cosm, &GA_BOOM[i < 0 ? 0 : i], cx, cy);
        else if (el < 4 * GA_BOOM_STEP + GA_BOOM_LAST) blit_spr(ren, c, g->cosm, &GA_BOOM[4], cx, cy);   /* then he is gone */
        return;
    }
    if (skin == SKIN_PIZZA) {   /* Pizza: Pac-Man is boxed up - the open box (with the crumbs), then the lid closes (the classic death sound plays as usual) */
        int n = death_anim > 0 ? death_anim : 72;
        blit_spr(ren, c, g->cosm, &PZ_BOX[el * 100 < n * 55 ? 0 : 1], cx, cy);
        return;
    }
    blit_spr(ren, c, g->cosm, &BANG_SPR, cx, cy);   /* Rally-X: crash instead of the normal death animation */
}
/* top = row (in the 14x14 sprite box) of the top of the head, eye_y = row of the eyes, back_view = we only see the back of the head (no eyes) */
static void cos_draw_hat(SDL_Renderer *ren, const Canvas *c, const GameTex *g, int p, int cx, int cy, int dir, int top, int eye_y, bool back_view, int rot) {   /* rot: 0 = hat on top, 1 = on his left side (heading up), 2 = on his right side (heading down) */
    int h = cos_hat_of(p);
    if (h < 1 || h > N_HATS || !g->cosm) return;
    const HatDef *d = &HATS[h - 1];
    int ox = 7 - d->w / 2, oy;
    if (d->face) {
        static const int SX[4] = { 2, -2, 0, 0 }, SY[4] = { 0, 0, -1, 1 };   /* shades slide toward where the character is looking */
        if (back_view) return;
        ox += SX[dir & 3]; oy = eye_y - d->h / 2 + SY[dir & 3] + d->fy;
    } else if (rot == 1) {
        /* Pac-Man heading up: his head is turned, so the hat sits on his left side, rotated a quarter turn counter-clockwise */
        Spr s = { d->x, d->y, d->w, d->h, (signed char)((-3 - d->w) / 2), (signed char)((14 - d->h) / 2) };
        blit_spr_ex(ren, c, g->cosm, &s, cx, cy, 270.0);
        return;
    } else if (rot == 2) {
        /* Pac-Man heading down: the hat sits on his right side, rotated a quarter turn clockwise (mirror of the heading-up placement) */
        Spr s = { d->x, d->y, d->w, d->h, (signed char)((31 - d->w) / 2), (signed char)((14 - d->h) / 2) };
        blit_spr_ex(ren, c, g->cosm, &s, cx, cy, 90.0);
        return;
    } else {
        oy = top + 3 - d->h;   /* bottom edge overlaps the head by 3 sprite pixels */
    }
    Spr s = { d->x, d->y, d->w, d->h, (signed char)ox, (signed char)oy };
    blit_spr(ren, c, g->cosm, &s, cx, cy);
}
static void load_cos_tex(SDL_Renderer *ren, GameTex *g, const char *path) {
    SDL_Surface *s = load_rgba(path);
    if (!s) return;
    g->cosm = make_tex(ren, s);
    SDL_FreeSurface(s);
}
static void draw_fruit(SDL_Renderer *ren, const Canvas *c) {
const GameTex *g = game_tex_for(ren);
if (!g) { draw_fruit_prim(ren, c); return; }
blit_spr(ren, c, g->chr, &FRUIT_SPR[fruit_kind], fruit_tx * TILE + TILE / 2, fruit_ty * TILE + TILE / 2);
}
/* 3dview.png layout (14x14 ghosts, 13x13 Pac-Man, centred in the same 14x14 box as the normal sprites so they never look bigger or smaller).
   Player rows here are 0 red, 1 cyan, 2 pink, 3 green. Side views face right; left = mirrored. Up = back of the head, down = front. */
static const short G3D_FRONT_X[4] = { 52, 84, 100, 68 };   /* y 37 */
static const short G3D_SIDE_X[4]  = { 68, 100, 84, 116 };  /* y 69 (frame 0) / 85 (frame 1) */
static const short G3D_BACK_X[4]  = { 49, 81, 97, 65 };    /* y 117 */
static void blit3d(SDL_Renderer *ren, const Canvas *c, SDL_Texture *tex, int sx, int sy, int sw, int sh, bool flip, int cx, int cy) {
if (flip) sx = SHEET3D_W * 2 - sx - sw;   /* mirrored copy lives in the right half of the texture */
Spr s = { (short)sx, (short)sy, (short)sw, (short)sh, 0, 0 };
blit_spr(ren, c, tex, &s, cx + ((SPR_BASE - sw) * SPR_SCALE) / 2, cy + ((SPR_BASE - sh) * SPR_SCALE) / 2);
}
static void draw_ghost_3d(SDL_Renderer *ren, const Canvas *c, const GameTex *g, int idx, int cx, int cy, int dir, int anim) {
const Ghost *gh = &ghosts[idx];
bool side = (dir == 0 || dir == 1), flip = (dir == 1);
if (gh->scared) {
bool flash = fright_timer < FRIGHT_FLASH && ((gframe / 10) % 2 == 0);
SDL_Texture *t = (flash && g->v3d_flash) ? g->v3d_flash : g->v3d;
if (side) blit3d(ren, c, t, 68 + 16 * anim, 101, 14, 14, flip, cx, cy);
else      blit3d(ren, c, t, 84 + 16 * anim, 53, 14, 14, false, cx, cy);
return;
}
int row = gh->neutral ? 0 : (ghost_player[idx] >= 0 ? ghost_player[idx] : GHOST_ROW[idx]);   /* neutral COM ghost = the red sprite, greyed */
if (row < 0 || row > 3) row = 0;
SDL_Texture *t = (gh->neutral && g->v3d_gray) ? g->v3d_gray : g->v3d;
if (side)          blit3d(ren, c, t, G3D_SIDE_X[row], 69 + 16 * anim, 14, 14, flip, cx, cy);
else if (dir == 2) blit3d(ren, c, t, G3D_BACK_X[row], 117, 14, 14, false, cx, cy);
else               blit3d(ren, c, t, G3D_FRONT_X[row], 37, 14, 14, anim == 1, cx, cy);   /* head-on has one frame: mirror it each step */
}
static void draw_pac_3d(SDL_Renderer *ren, const Canvas *c, const GameTex *g, int cx, int cy, int dir, bool moving) {
blit3d(ren, c, g->v3d, 37, 86, 13, 13, false, cx, cy);   /* back of the head */
}
static void draw_ghost_inner(SDL_Renderer *ren, const Canvas *c, int idx) {
if (freeze_timer > 0 && ((freeze_mask >> idx) & 1u)) return;
const GameTex *g = game_tex_for(ren);
if (!g) { draw_ghost_prim(ren, c, idx); return; }
const Ghost *gh = &ghosts[idx];
int cx = gh->a.x + TILE / 2, cy = gh->a.y + TILE / 2;
int dir = face_dir(gh->a.face_x, gh->a.face_y);
int anim = (int)((gframe / 8) % 2);
int cp = gh->neutral ? -1 : ghost_player[idx];   /* the human playing this ghost (cosmetics); -1 = COM */
int ck = cos_active(g, cp);   /* skin worn by that player (0 = none / sheet missing) */
if (gh->eaten) {
if (ck == SKIN_DIGDUG) { blit_spr(ren, c, g->cosm, &DD_EYES, cx, cy); return; }   /* Dig Dug: a Pooka that was eaten is just its goggles */
static const int EYES_IDX[4] = { 1, 0, 2, 3 };
blit_spr(ren, c, g->chr, &EYES_SPR[EYES_IDX[dir]], cx, cy);
return;
}
if (ck) {   /* Rally-X: a car in the ghost's colour (blue / white while frightened); Dig Dug: a Pooka (dark blue / lavender while frightened) */
if (gh->scared) cos_draw_scared(ren, c, g, ck, fright_timer < FRIGHT_FLASH && ((gframe / 10) % 2 == 0), cx, cy, dir, anim);
else cos_draw_skin(ren, c, g, ck, cp, cx, cy, dir, anim);
return;
}
if (spr3d_on && opt_3d && g->v3d) {
draw_ghost_3d(ren, c, g, idx, cx, cy, dir, anim);
cos_draw_hat(ren, c, g, cp, cx, cy, dir, 3, 5, dir == 2, 0);
return;
}
if (gh->scared) {
bool flash = fright_timer < FRIGHT_FLASH && ((gframe / 10) % 2 == 0);
blit_spr(ren, c, g->chr, &FRIGHT_SPR[(flash ? 2 : 0) + anim], cx, cy);   /* frightened ghosts always look frightened (readability), skins included */
cos_draw_hat(ren, c, g, cp, cx, cy, dir, 3, 5, false, 0);
return;
}
int row = gh->neutral ? NEUTRAL_ROW : (ghost_player[idx] >= 0 ? ghost_player[idx] : GHOST_ROW[idx]);
Spr s = GHOST_SPR(dir * 2 + anim, row);
blit_spr(ren, c, (gh->neutral && g->chr_gray) ? g->chr_gray : g->chr, &s, cx, cy);
cos_draw_hat(ren, c, g, cp, cx, cy, dir, 3, 5, false, 0);
}
static void draw_ghost(SDL_Renderer *ren, const Canvas *c, int idx) {
draw_ghost_inner(ren, c, idx);   /* the ghost itself stays fully opaque in tunnels; it is the ghost's TV circle that fades to black (see draw_tv_game_ui) */
}
static void draw_pac(SDL_Renderer *ren, const Canvas *c, int cx, int cy, int r, int fx, int fy, float half_angle) {
const GameTex *g = game_tex_for(ren);
if (!g) { draw_pac_prim(ren, c, cx, cy, r, fx, fy, half_angle); return; }
if (state == ST_DYING) {
int el = DEATH_TOTAL - death_timer - DEATH_FREEZE_FRAMES;
if (el >= 0) {
if (el >= DEATH_ANIM_FRAMES) return;
if (cos_active(g, pac_player)) { cos_draw_death(ren, c, g, cos_active(g, pac_player), el, cx, cy, face_dir(fx, fy)); return; }   /* skinned Pac-Man: its own death (Rally-X crash / Dig Dug fall + poof) instead of the normal animation */
int i = el * DEATH_SPR_N / DEATH_ANIM_FRAMES;
if (i >= DEATH_SPR_N) i = DEATH_SPR_N - 1;
blit_spr(ren, c, g->chr, &DEATH_SPR[i], cx, cy);
return;
}
}
bool moving = (pac.dx || pac.dy) && ready_timer == 0 && (state == ST_PLAY || state == ST_OVER);
int dir = face_dir(fx, fy);
if (cos_active(g, pac_player)) { cos_draw_skin(ren, c, g, cos_active(g, pac_player), -1, cx, cy, dir, moving ? (int)((pac_anim / 4) % 2) : 0); return; }
if (spr3d_on && opt_3d && g->v3d && dir == 2) { draw_pac_3d(ren, c, g, cx, cy, dir, moving); cos_draw_hat(ren, c, g, pac_player, cx, cy, dir, 1, 4, true, 2); return; }   /* going up in the 3D view: no face */
const Spr *s;
if (!moving)                s = &PAC_SPR[dir][1];
else switch ((pac_anim / 3) % 4) {
case 0:  s = &PAC_CLOSED;      break;
case 2:  s = &PAC_SPR[dir][0]; break;
default: s = &PAC_SPR[dir][1]; break;
}
blit_spr(ren, c, g->chr, s, cx, cy);
cos_draw_hat(ren, c, g, pac_player, cx, cy, dir, 1, 4, dir == 2, (dir == 2 || dir == 3) ? 2 : 0);   /* up and down: hat on his right side, quarter turn clockwise */
}
static bool wall_at(int x, int y) { return (x >= 0 && x < COLS && y >= 0 && y < ROWS) && maze[y][x] == '#'; }
static void draw_text_cf(SDL_Renderer *ren, float cx, float cy, float f, const char *s, Uint8 r, Uint8 g, Uint8 b, Uint8 a);
/* score popup numbers from game2_sprites.png (white, so each popup's colour can tint them) */
static const struct { int pts; SDL_Rect src; } SCORE_SPR[] = {
{  200, { 340, 140, 15, 7 } }, {  400, { 357, 140, 15, 7 } }, {  800, { 374, 140, 15, 7 } }, { 1600, { 392, 140, 15, 7 } },
{  100, { 342, 157, 13, 7 } }, {  300, { 357, 157, 15, 7 } }, {  500, { 374, 157, 15, 7 } }, {  700, { 391, 157, 15, 7 } },
{ 1000, { 409, 157, 14, 7 } }, { 2000, { 408, 174, 15, 7 } }, { 3000, { 408, 191, 15, 7 } }, { 5000, { 408, 208, 15, 7 } },
};
static SDL_Texture *score_tv = NULL, *score_drc = NULL;
static SDL_Texture *load_score_tex(SDL_Renderer *ren, const char *path) {
SDL_Texture *t = IMG_LoadTexture(ren, path);
if (!t) { SDL_Log("load_score_tex: cannot open %s", path); return NULL; }
SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest);
return t;
}
/* draws the popup centred on (sx, sy); false = no sprite for this value, so the caller uses the font */
static bool draw_score_spr(SDL_Renderer *ren, const Canvas *c, const Popup *p, float sx, float sy, Uint8 a) {
SDL_Texture *t = (ren == tvRen) ? score_tv : score_drc;
if (!t) return false;
for (size_t i = 0; i < sizeof SCORE_SPR / sizeof SCORE_SPR[0]; i++) {
if (SCORE_SPR[i].pts != p->pts) continue;
const SDL_Rect *src = &SCORE_SPR[i].src;
float k = SPR_SCALE * c->scale;
SDL_Rect d = { (int)(sx - src->w * k * 0.5f + 0.5f), (int)(sy - src->h * k * 0.5f + 0.5f), (int)(src->w * k + 0.5f), (int)(src->h * k + 0.5f) };
SDL_SetTextureAlphaMod(t, a);
SDL_Rect shadow = { d.x + 2, d.y + 2, d.w, d.h };
SDL_SetTextureColorMod(t, 0, 0, 0);
SDL_RenderCopy(ren, t, src, &shadow);
SDL_SetTextureColorMod(t, p->r, p->g, p->b);
SDL_RenderCopy(ren, t, src, &d);
return true;
}
return false;
}
static void draw_popups(SDL_Renderer *ren, const Canvas *c) {
for (int i = 0; i < MAX_POPUPS; i++) {
const Popup *p = &popups[i];
if (p->t <= 0 || p->dur <= 0) continue;
float prog = 1.0f - (float)p->t / (float)p->dur;
float sx = c->area.x + ((float)p->x - c->cam_x) * c->scale;
float sy = c->area.y + ((float)p->y - (float)p->rise * prog - c->cam_y) * c->scale;
if (c->is_circle) {
float mx = c->area.x + c->area.w / 2.0f, my = c->area.y + c->area.h / 2.0f, rad = c->area.w / 2.0f - 14.0f;
if ((sx - mx) * (sx - mx) + (sy - my) * (sy - my) > rad * rad) continue;
} else if (sx < c->area.x || sx > c->area.x + c->area.w || sy < c->area.y || sy > c->area.y + c->area.h) continue;
char buf[16]; snprintf(buf, sizeof buf, "%d", p->pts);
float f = 28.0f * c->scale / FONT_CAP;
Uint8 a = p->t < 10 ? (Uint8)(p->t * 25) : 255;
if (draw_score_spr(ren, c, p, sx, sy, a)) continue;
bool keep_dig = dig_suppress; dig_suppress = true;   /* eat-ghost / fruit popups: old font digits */
draw_text_cf(ren, sx + 1.5f, sy + 1.5f, f, buf, 0, 0, 0, a);
draw_text_cf(ren, sx, sy, f, buf, p->r, p->g, p->b, a);
dig_suppress = keep_dig;
}
}
/* neon walls sampled from the Pac-Man Vs. stage art: deep-blue glow, bright blue body, pale core line */
static struct { int off, w; Uint8 r, g, b; } WALL_LAYER[3] = {   /* not const: Cherry Chase swaps the colours, see wall_palette_set() */
{ 0, 8,  10,  45, 140 },
{ 2, 4,  42, 118, 217 },
{ 3, 2, 140, 193, 239 },
};
/* ---- rounded neon walls ----
   The outline of the wall region is traced once per maze into straight runs (one rect per layer for a whole
   straight stretch, instead of one per tile edge) plus corner arcs (one small pre-rendered texture each).
   That is both what rounds the corners and what cuts the draw calls per frame to roughly a third to a half. */
#define WALL_RAD  14   /* corner radius in world px (tile = 48). Try 10..20; keep it above 8 (the thickest wall layer). */
#define WALL_SS    2   /* arc textures are rendered at this supersampling factor */
#define MAX_WRUNS 1200
#define MAX_WARCS  900
typedef struct { int x, y, len, side; bool vert, r0, r1, edge; } WallRun;     /* side: +1 = wall lies right of / below the line */
typedef struct { int x, y, qx, qy; bool concave, fillc; } WallArc;             /* (x,y) = grid vertex, (qx,qy) = direction vertex -> arc centre */
static WallRun w_runs[MAX_WRUNS]; static WallArc w_arcs[MAX_WARCS]; static int n_wruns = 0, n_warcs = 0;
#define MAX_WFILL 700
typedef struct { int x, y, w, h; } WallFill;   /* solid wall-block fill (palettes with a fill colour only), world px */
static WallFill w_fill[MAX_WFILL]; static int n_wfill = 0;
static bool wall_outer[MAX_ROWS][MAX_COLS];   /* wall tiles connected to the maze border = the outside walls: outline only, never filled */
/* every stage: the outside walls are a thin filled band with an outline on both sides */
static struct { int off, w; Uint8 r, g, b; } BORDER_LAYER[3];   /* lane line, fill, outer line; set by wall_palette_set() */
static bool border_on = false;
/* a one-tile wall sticking in from the border, with lanes on two opposite sides: drawn like an island block */
/* original six stages only: a one-tile piece of the wall running in from the edge along a tunnel (warp) row is drawn thin, like the outside wall */
static bool wall_warp_stem(int x, int y) {
if (maze_idx >= CHERRY_IDX || !wall_at(x, y)) return false;
for (int dy = -1; dy <= 1; dy += 2) {
int ty = y + dy; if (ty < 0 || ty >= ROWS) continue;
if (!wall_at(0, ty) || !wall_at(COLS - 1, ty)) {   /* ty is a tunnel row: is this wall an unbroken run from the left or right edge? */
bool l = true, r = true;
for (int i = 0; i <= x; i++) if (!wall_at(i, y)) l = false;
for (int i = x; i < COLS; i++) if (!wall_at(i, y)) r = false;
if (l || r) return true;
}
}
return false;
}
static bool wall_stem(int x, int y) {
if (wall_warp_stem(x, y)) return false;
if (x <= 0 || y <= 0 || x >= COLS - 1 || y >= ROWS - 1 || !wall_at(x, y)) return false;
return (!wall_at(x - 1, y) && !wall_at(x + 1, y)) || (!wall_at(x, y - 1) && !wall_at(x, y + 1));
}
static void flood_outer_walls(void) {
static int stk[MAX_ROWS * MAX_COLS]; int sp = 0;
for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) wall_outer[y][x] = false;
for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++)
if ((x == 0 || y == 0 || x == COLS - 1 || y == ROWS - 1) && wall_at(x, y) && !wall_outer[y][x]) { wall_outer[y][x] = true; stk[sp++] = y * COLS + x; }
while (sp > 0) {
int p = stk[--sp], px = p % COLS, py = p / COLS;
static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
for (int d = 0; d < 4; d++) {
int nx = px + DX[d], ny = py + DY[d];
if (nx < 0 || ny < 0 || nx >= COLS || ny >= ROWS || !wall_at(nx, ny) || wall_outer[ny][nx] || wall_stem(nx, ny)) continue;
wall_outer[ny][nx] = true; stk[sp++] = ny * COLS + nx;
}
}
}
static bool wall_inner(int x, int y) { return wall_at(x, y) && !wall_outer[y][x]; }   /* an island block: gets the fill colour */
#define FILL_INSET 3   /* fill stops this far short of an open-corridor edge so it always hides under the outline */
/* wall lookup for tracing the outlines: outside the grid the nearest edge tile is repeated, so a wall that reaches the edge of the maze
   just carries on past it (no outline along the screen edge) and an open tunnel mouth stays open */
#define CLX(x) ((x) < 0 ? 0 : ((x) >= COLS ? COLS - 1 : (x)))
#define CLY(y) ((y) < 0 ? 0 : ((y) >= ROWS ? ROWS - 1 : (y)))
static bool wall_r(int x, int y) { return maze[CLY(y)][CLX(x)] == '#'; }
static bool vtx_round(int gx, int gy) {
int n = wall_r(gx - 1, gy - 1) + wall_r(gx, gy - 1) + wall_r(gx - 1, gy) + wall_r(gx, gy);
return n == 1 || n == 3;
}
static void build_walls(void) {
n_wruns = n_warcs = 0; n_wfill = 0;
flood_outer_walls();
for (int gy = 0; gy < ROWS; gy++) for (int gx = 0; gx < COLS; ) {   /* wall-block fill: row runs, split where the open/closed state above or below changes */
if (!wall_inner(gx, gy)) { gx++; continue; }
int g0 = gx; bool up = wall_at(gx, gy - 1), dn = wall_at(gx, gy + 1);
while (gx < COLS && wall_inner(gx, gy) && wall_at(gx, gy - 1) == up && wall_at(gx, gy + 1) == dn) gx++;
int il = wall_at(g0 - 1, gy) ? 0 : FILL_INSET, ir = wall_at(gx, gy) ? 0 : FILL_INSET;
int it = up ? 0 : FILL_INSET, ib = dn ? 0 : FILL_INSET;
if (n_wfill < MAX_WFILL) w_fill[n_wfill++] = (WallFill){ g0 * TILE + il, gy * TILE + it, (gx - g0) * TILE - il - ir, TILE - it - ib };
}
for (int gy = 0; gy <= ROWS; gy++) for (int gx = 0; gx <= COLS; gx++) {
bool t[4] = { wall_r(gx - 1, gy - 1), wall_r(gx, gy - 1), wall_r(gx - 1, gy), wall_r(gx, gy) };   /* TL TR BL BR */
int n = t[0] + t[1] + t[2] + t[3];
if ((n != 1 && n != 3) || n_warcs >= MAX_WARCS) continue;
int k = 0; for (int i = 0; i < 4; i++) if (t[i] == (n == 1)) k = i;   /* the odd tile out decides the corner's quadrant */
bool fc = false;   /* the corner belongs to an island block (all wall tiles around one corner are one connected piece) */
for (int i = 0; i < 4; i++) if (t[i] && wall_inner(CLX(gx - 1 + (i & 1)), CLY(gy - 1 + (i >> 1)))) fc = true;
w_arcs[n_warcs++] = (WallArc){ gx * TILE, gy * TILE, (k & 1) ? 1 : -1, (k & 2) ? 1 : -1, n == 3, fc };
}
for (int gy = 0; gy <= ROWS; gy++) for (int gx = 0; gx < COLS; ) {   /* horizontal runs */
if (wall_r(gx, gy - 1) == wall_r(gx, gy)) { gx++; continue; }
int side = wall_r(gx, gy) ? 1 : -1, g0 = gx;
while (gx < COLS && wall_r(gx, gy - 1) != wall_r(gx, gy) && (wall_r(gx, gy) ? 1 : -1) == side) gx++;
if (n_wruns < MAX_WRUNS) w_runs[n_wruns++] = (WallRun){ g0 * TILE, gy * TILE, (gx - g0) * TILE, side, false, vtx_round(g0, gy), vtx_round(gx, gy), wall_outer[CLY(side > 0 ? gy : gy - 1)][CLX(g0)] };
}
for (int gx = 0; gx <= COLS; gx++) for (int gy = 0; gy < ROWS; ) {   /* vertical runs */
if (wall_r(gx - 1, gy) == wall_r(gx, gy)) { gy++; continue; }
int side = wall_r(gx, gy) ? 1 : -1, g0 = gy;
while (gy < ROWS && wall_r(gx - 1, gy) != wall_r(gx, gy) && (wall_r(gx, gy) ? 1 : -1) == side) gy++;
if (n_wruns < MAX_WRUNS) w_runs[n_wruns++] = (WallRun){ gx * TILE, g0 * TILE, (gy - g0) * TILE, side, true, vtx_round(gx, g0), vtx_round(gx, gy), wall_outer[CLY(g0)][CLX(side > 0 ? gx : gx - 1)] };
}
}
/* one quarter-ring texture with all three neon layers baked in; centre sits in the bottom-right corner, flips do the other corners */
static bool wall_filled = false; static Uint8 WALL_FILL[3];   /* set by wall_palette_set() */
static SDL_Texture *make_arc_tex(SDL_Renderer *ren, bool concave, bool filled) {
const int S = concave ? WALL_RAD + 14 : WALL_RAD, T = S * WALL_SS;
SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, T, T, 32, SDL_PIXELFORMAT_RGBA32);
if (!s) return NULL;
for (int j = 0; j < T; j++) for (int i = 0; i < T; i++) {
float dx = S - (i + 0.5f) / WALL_SS, dy = S - (j + 0.5f) / WALL_SS, r = sqrtf(dx * dx + dy * dy);
float pr = 0, pg = 0, pb = 0, A = 0;
if (wall_filled && filled) {   /* solid block colour: inside the ring for convex corners, outside it for concave ones; convex corners also black out the tile's square corner */
float fcov = concave ? (r - WALL_RAD) * WALL_SS + 0.5f : (WALL_RAD - r) * WALL_SS + 0.5f;
fcov = fcov < 0.0f ? 0.0f : (fcov > 1.0f ? 1.0f : fcov);
if (!concave) { float m = 1.0f - fcov; A = m; }   /* black, premultiplied colour stays 0 */
pr = WALL_FILL[0] * fcov + pr * (1.0f - fcov); pg = WALL_FILL[1] * fcov + pg * (1.0f - fcov); pb = WALL_FILL[2] * fcov + pb * (1.0f - fcov);
A = fcov + A * (1.0f - fcov);
}
for (int L = 0; L < 3; L++) {
__typeof__(WALL_LAYER[0]) ly; if (border_on && !filled) memcpy(&ly, &BORDER_LAYER[L], sizeof ly); else ly = WALL_LAYER[L];
float lo = concave ? (float)(WALL_RAD + ly.off) : (float)(WALL_RAD - ly.off - ly.w);
float hi = lo + ly.w;
float cov = fminf(r - lo, hi - r) * WALL_SS + 0.5f;
if (cov <= 0.0f) continue;
if (cov > 1.0f) cov = 1.0f;
pr = ly.r * cov + pr * (1.0f - cov); pg = ly.g * cov + pg * (1.0f - cov); pb = ly.b * cov + pb * (1.0f - cov);
A = cov + A * (1.0f - cov);
}
Uint8 *p = (Uint8 *)s->pixels + (size_t)j * s->pitch + (size_t)i * 4;
if (A > 0.0f) { p[0] = (Uint8)(pr / A + 0.5f); p[1] = (Uint8)(pg / A + 0.5f); p[2] = (Uint8)(pb / A + 0.5f); p[3] = (Uint8)(A * 255.0f + 0.5f); }
else { p[0] = p[1] = p[2] = p[3] = 0; }
}
SDL_Texture *t = SDL_CreateTextureFromSurface(ren, s);
SDL_FreeSurface(s);
if (t) { SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear); }
return t;
}
static SDL_Texture *arc_tex[2][2][2];   /* [0 = TV, 1 = GamePad][convex, concave][outline only, filled] */
/* ---- wall palettes, indexed like MAZES / STAGE_NAME ----
   outline = the bright neon line, fill = the solid colour of the wall blocks (filled == false -> blocks stay black, outline drawn as the classic 3-layer glow).
   Cherry Chase (Ms. Pac-Man) and Original Pac-Man keep their old looks; the other stages use bright outline + dark fill of the same hue. */
typedef struct { bool filled; Uint8 glow[3], body[3], core[3], outline[3], fill[3]; } WallPalette;
static const WallPalette WALL_PALETTES[NMAZES] = {
/* 0 Original Pac-Man: neon blue (unchanged) */ { false, { 10, 45, 140 }, { 42, 118, 217 }, { 140, 193, 239 }, { 0, 0, 0 }, { 0, 0, 0 } },
/* 1 Panic Pier:     teal    #00E5CC / #005F6B */ { true,  { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0x00, 0xE5, 0xCC }, { 0x00, 0x5F, 0x6B } },
/* 2 Frantic Forest: green   #00E626 / #006B2B */ { true,  { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0x00, 0xE6, 0x26 }, { 0x00, 0x6B, 0x2B } },
/* 3 R.I.P. Park:    purple  #8600E6 / #57006B */ { true,  { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0x86, 0x00, 0xE6 }, { 0x57, 0x00, 0x6B } },
/* 4 Manic Manor:    crimson #E6004D / #6B000B */ { true,  { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0xE6, 0x00, 0x4D }, { 0x6B, 0x00, 0x0B } },
/* 5 Haunted Hall:   amber   #E66B00 / #6B4B00 */ { true,  { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0xE6, 0x6B, 0x00 }, { 0x6B, 0x4B, 0x00 } },
/* 6 Cherry Chase: red body, pink core (unchanged) */ { true,  { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0xFF, 0x18, 0x18 }, { 0xFF, 0xB7, 0xAE } },
/* 7 Spooky Spaceship: red outline, blue fill (from the reference screenshot) */ { true, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0xE8, 0x10, 0x28 }, { 0x20, 0x30, 0xD0 } },
};
static int wall_pal = -1;   /* -1 so the first stage loaded also sets up its colours */
static void wall_palette_set(int pal) {
if (pal < 0 || pal >= NMAZES) pal = 0;
if (pal == wall_pal) return;
wall_pal = pal;
const WallPalette *P = &WALL_PALETTES[pal];
wall_filled = P->filled;
border_on = true;
{
static const int OFF[3] = { 0, 6, 11 }, W[3] = { 6, 5, 3 };
for (int L = 0; L < 3; L++) { const Uint8 *col = L == 1 ? (P->filled ? P->fill : P->glow) : (P->filled ? P->outline : P->body); BORDER_LAYER[L].off = OFF[L]; BORDER_LAYER[L].w = W[L]; BORDER_LAYER[L].r = col[0]; BORDER_LAYER[L].g = col[1]; BORDER_LAYER[L].b = col[2]; }
}
if (P->filled) {   /* one bright line along the block edge (the three layers share a colour) on top of the solid fill */
static const int OFF[3] = { 0, 1, 2 }, W[3] = { 6, 4, 2 };
for (int L = 0; L < 3; L++) { WALL_LAYER[L].off = OFF[L]; WALL_LAYER[L].w = W[L]; WALL_LAYER[L].r = P->outline[0]; WALL_LAYER[L].g = P->outline[1]; WALL_LAYER[L].b = P->outline[2]; }
for (int i = 0; i < 3; i++) WALL_FILL[i] = P->fill[i];
} else {   /* classic neon: 8 px glow, 4 px body, 2 px core */
static const int OFF[3] = { 0, 2, 3 }, W[3] = { 8, 4, 2 };
const Uint8 *C[3] = { P->glow, P->body, P->core };
for (int L = 0; L < 3; L++) { WALL_LAYER[L].off = OFF[L]; WALL_LAYER[L].w = W[L]; WALL_LAYER[L].r = C[L][0]; WALL_LAYER[L].g = C[L][1]; WALL_LAYER[L].b = C[L][2]; }
}
for (int r = 0; r < 2; r++) for (int k = 0; k < 2; k++) for (int f = 0; f < 2; f++) if (arc_tex[r][k][f]) { SDL_DestroyTexture(arc_tex[r][k][f]); arc_tex[r][k][f] = NULL; }   /* the corner textures have the colours baked in */
}
static void draw_walls(SDL_Renderer *ren, const Canvas *c, float vx0, float vy0, float vx1, float vy1) {
if (wall_filled) {
color(ren, WALL_FILL[0], WALL_FILL[1], WALL_FILL[2]);
for (int i = 0; i < n_wfill; i++) {
const WallFill *f = &w_fill[i];
if (f->x > vx1 || f->x + f->w < vx0 || f->y > vy1 || f->y + f->h < vy0) continue;
int x0 = c->area.x + (int)floorf((f->x - c->cam_x) * c->scale), x1 = c->area.x + (int)floorf((f->x + f->w - c->cam_x) * c->scale);   /* both edges rounded the same way -> no seams between blocks */
int y0 = c->area.y + (int)floorf((f->y - c->cam_y) * c->scale), y1 = c->area.y + (int)floorf((f->y + f->h - c->cam_y) * c->scale);
if (x1 > x0 && y1 > y0) span(ren, c, x0, y0, x1 - x0, y1 - y0);
}
}
for (int i = 0; i < n_wruns; i++) {
const WallRun *r = &w_runs[i];
int ex = r->vert ? r->x : r->x + r->len, ey = r->vert ? r->y + r->len : r->y;
if (r->x > vx1 + 24 || ex < vx0 - 24 || r->y > vy1 + 24 || ey < vy0 - 24) continue;
int a0 = r->r0 ? WALL_RAD - 1 : 0, a1 = r->r1 ? WALL_RAD - 1 : 0;   /* the arc covers the rest; 1px overlap hides seams */
for (int L = 0; L < 3; L++) {
const bool bd = border_on && r->edge;
const int o = bd ? BORDER_LAYER[L].off : WALL_LAYER[L].off, w = bd ? BORDER_LAYER[L].w : WALL_LAYER[L].w;
const Uint8 cr = bd ? BORDER_LAYER[L].r : WALL_LAYER[L].r, cg = bd ? BORDER_LAYER[L].g : WALL_LAYER[L].g, cb = bd ? BORDER_LAYER[L].b : WALL_LAYER[L].b;
if (r->vert) fill(ren, c, r->side > 0 ? r->x + o : r->x - o - w, r->y + a0, w, r->len - a0 - a1, cr, cg, cb);
else         fill(ren, c, r->x + a0, r->side > 0 ? r->y + o : r->y - o - w, r->len - a0 - a1, w, cr, cg, cb);
}
}
const int ri = (ren == tvRen) ? 0 : 1;
for (int i = 0; i < n_warcs; i++) {
const WallArc *a = &w_arcs[i];
if (!arc_tex[ri][a->concave][a->fillc]) { arc_tex[ri][a->concave][a->fillc] = make_arc_tex(ren, a->concave, a->fillc); if (!arc_tex[ri][a->concave][a->fillc]) continue; }
int S = a->concave ? WALL_RAD + 14 : WALL_RAD, cx = a->x + a->qx * WALL_RAD, cy = a->y + a->qy * WALL_RAD;
int rx = a->qx > 0 ? cx - S : cx, ry = a->qy > 0 ? cy - S : cy;
if (rx > vx1 || rx + S < vx0 || ry > vy1 || ry + S < vy0) continue;
int dx0 = c->area.x + (int)((rx - c->cam_x) * c->scale), dy0 = c->area.y + (int)((ry - c->cam_y) * c->scale);
SDL_Rect d = { dx0, dy0, c->area.x + (int)((rx + S - c->cam_x) * c->scale) - dx0, c->area.y + (int)((ry + S - c->cam_y) * c->scale) - dy0 };
if (d.w < 1) d.w = 1;
if (d.h < 1) d.h = 1;
if (c->is_circle) {
float mx = c->area.x + c->area.w * 0.5f, my = c->area.y + c->area.h * 0.5f, rad = c->area.w * 0.5f;
float ox = d.x + d.w * 0.5f - mx, oy = d.y + d.h * 0.5f - my;
if (ox * ox + oy * oy > rad * rad) continue;
} else { SDL_Rect o; if (!SDL_IntersectRect(&d, &c->area, &o)) continue; }
SDL_RenderCopyEx(ren, arc_tex[ri][a->concave][a->fillc], NULL, &d, 0.0, NULL, (SDL_RendererFlip)((a->qx < 0 ? SDL_FLIP_HORIZONTAL : 0) | (a->qy < 0 ? SDL_FLIP_VERTICAL : 0)));
}
if (border_on) for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) {   /* stem junctions: carry the border across */
if (!wall_stem(x, y)) continue;
static const int DX[4] = { 0, 0, -1, 1 }, DY[4] = { -1, 1, 0, 0 };
for (int d = 0; d < 4; d++) {
int nx = x + DX[d], ny = y + DY[d];
if (!wall_at(nx, ny) || !wall_outer[ny][nx]) continue;
if (DY[d] ? !(wall_at(nx - 1, ny) && wall_at(nx + 1, ny)) : !(wall_at(nx, ny - 1) && wall_at(nx, ny + 1))) continue;   /* only where a border really runs past */
const int in = BORDER_LAYER[2].off, w = BORDER_LAYER[2].w, len = TILE + 2 * WALL_RAD;
int px = x * TILE, py = y * TILE;
if (DY[d]) {   /* border above or below */
int edge = DY[d] < 0 ? py : py + TILE;
fill(ren, c, px, DY[d] < 0 ? edge - in : edge, TILE, in, BORDER_LAYER[1].r, BORDER_LAYER[1].g, BORDER_LAYER[1].b);
fill(ren, c, px - WALL_RAD, DY[d] < 0 ? edge - in - w : edge + in, len, w, BORDER_LAYER[2].r, BORDER_LAYER[2].g, BORDER_LAYER[2].b);
} else {       /* border left or right */
int edge = DX[d] < 0 ? px : px + TILE;
fill(ren, c, DX[d] < 0 ? edge - in : edge, py, in, TILE, BORDER_LAYER[1].r, BORDER_LAYER[1].g, BORDER_LAYER[1].b);
fill(ren, c, DX[d] < 0 ? edge - in - w : edge + in, py - WALL_RAD, w, len, BORDER_LAYER[2].r, BORDER_LAYER[2].g, BORDER_LAYER[2].b);
}
}
}
}
/* ---- cheap discs: one textured quad instead of ~2r scanline rects (used for the fog trail and power pellets) ---- */
static SDL_Texture *disc_tex[2];
static SDL_Texture *disc_tex_for(SDL_Renderer *ren) {
SDL_Texture **slot = &disc_tex[ren == tvRen ? 0 : 1];
if (*slot) return *slot;
const int T = 64;
SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, T, T, 32, SDL_PIXELFORMAT_RGBA32);
if (!s) return NULL;
for (int j = 0; j < T; j++) for (int i = 0; i < T; i++) {
float dx = i + 0.5f - T * 0.5f, dy = j + 0.5f - T * 0.5f, cov = T * 0.5f - sqrtf(dx * dx + dy * dy) + 0.5f;
if (cov < 0.0f) cov = 0.0f;
if (cov > 1.0f) cov = 1.0f;
Uint8 *p = (Uint8 *)s->pixels + (size_t)j * s->pitch + (size_t)i * 4;
p[0] = p[1] = p[2] = 255; p[3] = (Uint8)(cov * 255.0f + 0.5f);
}
*slot = SDL_CreateTextureFromSurface(ren, s);
SDL_FreeSurface(s);
if (*slot) { SDL_SetTextureBlendMode(*slot, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(*slot, SDL_ScaleModeLinear); }
return *slot;
}
/* same look as fill_circle; falls back to it for small discs and for discs that touch the edge of a circular/cropped canvas */
static void fill_disc(SDL_Renderer *ren, const Canvas *c, int cx, int cy, int r, Uint8 cr, Uint8 cg, Uint8 cb, Uint8 alpha) {
float scx = c->area.x + (cx - c->cam_x) * c->scale, scy = c->area.y + (cy - c->cam_y) * c->scale, sr = r * c->scale;
SDL_Texture *t = sr > 4.5f ? disc_tex_for(ren) : NULL;
if (t) {
bool inside;
if (c->is_circle) {
float mx = c->area.x + c->area.w * 0.5f, my = c->area.y + c->area.h * 0.5f, rad = c->area.w * 0.5f, dx = scx - mx, dy = scy - my;
inside = sqrtf(dx * dx + dy * dy) + sr <= rad - 1.0f;
} else {
inside = scx - sr >= c->area.x && scx + sr <= c->area.x + c->area.w && scy - sr >= c->area.y && scy + sr <= c->area.y + c->area.h;
}
if (inside) {
SDL_BlendMode bm; SDL_GetRenderDrawBlendMode(ren, &bm);
SDL_SetTextureColorMod(t, cr, cg, cb); SDL_SetTextureAlphaMod(t, bm == SDL_BLENDMODE_NONE ? 255 : alpha);
SDL_Rect d = { (int)(scx - sr + 0.5f), (int)(scy - sr + 0.5f), (int)(2.0f * sr + 0.5f), (int)(2.0f * sr + 0.5f) };
SDL_RenderCopy(ren, t, NULL, &d);
return;
}
}
fill_circle(ren, c, cx, cy, r, cr, cg, cb, alpha);
}
static void draw_doors_walls(SDL_Renderer *ren, const Canvas *c, int vx0, int vy0, int vx1, int vy1) {
for (int y = vy0; y <= vy1; y++) for (int x = vx0; x <= vx1; x++)
if (maze[y][x] == '-') fill(ren, c, x * TILE, y * TILE + TILE / 2 - 3, TILE, 6, 255, 184, 222);
float vw = c->scale > 0.0f ? (float)c->area.w / c->scale : 1e6f, vh = c->scale > 0.0f ? (float)c->area.h / c->scale : 1e6f;
draw_walls(ren, c, (float)c->cam_x, (float)c->cam_y, (float)c->cam_x + vw, (float)c->cam_y + vh);
}
/* dot / power pellet from the sheet, centred on world (cx, cy); clips only at the canvas edge to keep draws cheap */
static bool draw_item_spr(SDL_Renderer *ren, const Canvas *c, const Spr *s, int cx, int cy, float mul) {
    const GameTex *g = game_tex_for(ren);
    if (!g) return false;
    float w = (float)(s->w * SPR_SCALE) * mul, h = (float)(s->h * SPR_SCALE) * mul;
    float wx = cx - w * 0.5f - c->cam_x, wy = cy - h * 0.5f - c->cam_y;
    int x0 = c->area.x + (int)floorf(wx * c->scale + 0.5f), y0 = c->area.y + (int)floorf(wy * c->scale + 0.5f);
    SDL_Rect d = { x0, y0, c->area.x + (int)floorf((wx + w) * c->scale + 0.5f) - x0, c->area.y + (int)floorf((wy + h) * c->scale + 0.5f) - y0 };
    if (d.w < 1) d.w = 1;
    if (d.h < 1) d.h = 1;
    if (c->is_circle) {
        float rad = c->area.w * 0.5f, dx = d.x + d.w * 0.5f - (c->area.x + rad), dy = d.y + d.h * 0.5f - (c->area.y + c->area.h * 0.5f);
        if (dx * dx + dy * dy > rad * rad) return true;
    }
    SDL_Rect src = { s->x, s->y, s->w, s->h };
    bool inside = d.x >= c->area.x && d.y >= c->area.y && d.x + d.w <= c->area.x + c->area.w && d.y + d.h <= c->area.y + c->area.h;
    if (!inside) SDL_RenderSetClipRect(ren, &c->area);
    SDL_RenderCopy(ren, g->chr, &src, &d);
    if (!inside) SDL_RenderSetClipRect(ren, NULL);
    return true;
}
static void draw_normal_pellet(SDL_Renderer *ren, const Canvas *c, int x, int y) {
int cx = x * TILE + TILE / 2, cy = y * TILE + TILE / 2;
if (draw_item_spr(ren, c, &DOT_SPR, cx, cy, DOT_MUL)) return;
if (maze_idx == CHERRY_IDX) { fill_circle(ren, c, cx, cy, 6, 222, 222, 255, 255); return; }
fill_circle(ren, c, cx, cy, 7, 240, 165, 0, 255);
if (c->scale >= 0.9f) fill_circle(ren, c, cx - 2, cy - 2, 3, 255, 215, 90, 255);   /* the highlight is invisible when zoomed out */
}
/* ---- static layer cache: doors + walls + normal pellets of a whole-maze view live in one render-target texture,
   so the GamePad (and the TV when Pac-Man dies) costs one copy instead of hundreds of rects. An eaten pellet is
   punched out of the texture with a single transparent rect. Falls back to direct drawing if targets are unsupported. ---- */
typedef struct { SDL_Texture *tex; int w, h, maze; float scale; bool pel[MAX_ROWS][MAX_COLS], bad; } WorldCache;
static WorldCache wcache[2];
static bool normal_pel(int x, int y) { return pellet[y][x] && !power[y][x]; }
static WorldCache *world_cache(SDL_Renderer *ren, const Canvas *c) {
if (c->is_circle || c->cam_x != 0 || c->cam_y != 0 || c->scale <= 0.0f) return NULL;
WorldCache *wc = &wcache[ren == tvRen ? 0 : 1];
if (wc->bad) return NULL;
bool rebuild = !wc->tex || wc->maze != maze_idx || wc->w != c->area.w || wc->h != c->area.h || wc->scale != c->scale, erase = false;
if (!rebuild) for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) {
bool now = normal_pel(x, y);
if (now && !wc->pel[y][x]) rebuild = true;
else if (!now && wc->pel[y][x]) erase = true;
}
if (!rebuild && !erase) return wc;
if (rebuild && (!wc->tex || wc->w != c->area.w || wc->h != c->area.h)) {
if (wc->tex) { SDL_DestroyTexture(wc->tex); wc->tex = NULL; }
SDL_RendererInfo ri; Uint32 fmt = SDL_PIXELFORMAT_ARGB8888; bool ok = false;
if (SDL_GetRendererInfo(ren, &ri) == 0) {
ok = (ri.flags & SDL_RENDERER_TARGETTEXTURE) != 0;
for (Uint32 i = 0; i < ri.num_texture_formats; i++) if (SDL_ISPIXELFORMAT_ALPHA(ri.texture_formats[i])) { fmt = ri.texture_formats[i]; break; }
}
if (ok) wc->tex = SDL_CreateTexture(ren, fmt, SDL_TEXTUREACCESS_TARGET, c->area.w, c->area.h);
if (!wc->tex) { wc->bad = true; return NULL; }
SDL_SetTextureBlendMode(wc->tex, SDL_BLENDMODE_BLEND);
}
SDL_Texture *prev = SDL_GetRenderTarget(ren);
SDL_BlendMode old_bm; SDL_GetRenderDrawBlendMode(ren, &old_bm);
if (SDL_SetRenderTarget(ren, wc->tex) != 0) { wc->bad = true; return NULL; }
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
if (rebuild) {
SDL_SetRenderDrawColor(ren, 0, 0, 0, 0); SDL_RenderClear(ren);
Canvas cc = { .area = { 0, 0, c->area.w, c->area.h }, .scale = c->scale, .cam_x = 0, .cam_y = 0, .is_circle = false };
draw_doors_walls(ren, &cc, 0, 0, COLS - 1, ROWS - 1);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) if (normal_pel(x, y)) draw_normal_pellet(ren, &cc, x, y);
} else {
SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);   /* paint the eaten pellet over with the opaque black maze background (punching alpha 0 into the target did nothing on this backend) */
int hr = (int)(8 * c->scale) + 2;
for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) if (!normal_pel(x, y) && wc->pel[y][x]) {
SDL_Rect r = { (int)((x * TILE + TILE / 2) * c->scale) - hr, (int)((y * TILE + TILE / 2) * c->scale) - hr, hr * 2, hr * 2 };
SDL_RenderFillRect(ren, &r);
}
}
for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) wc->pel[y][x] = normal_pel(x, y);
wc->maze = maze_idx; wc->w = c->area.w; wc->h = c->area.h; wc->scale = c->scale;
SDL_SetRenderTarget(ren, prev);
SDL_SetRenderDrawBlendMode(ren, old_bm);
return wc;
}
static void draw_world(SDL_Renderer *ren, const Canvas *c, bool fogged) {
color(ren, 0, 0, 0); span(ren, c, c->area.x, c->area.y, c->area.w, c->area.h); fill(ren, c, 0, 0, WORLD_W, WORLD_H, 0, 0, 0);
if (fogged) {
for (int i = 0; i < TRAIL_LENGTH; i++) {
if (trail_x[i] == -1000) continue;
int age = (trail_idx - i + TRAIL_LENGTH) % TRAIL_LENGTH;
Uint8 brightness = 255 - (age * 8); if (brightness < 60) brightness = 60;
int cx = trail_x[i] + TILE / 2, cy = trail_y[i] + TILE / 2;
fill_disc(ren, c, cx, cy, TILE / 2, 0, brightness / 2, 255, 200);
}
}
/* only walk the tiles this canvas can actually see (the ring views show a small part of the maze) */
int vx0 = 0, vx1 = COLS - 1, vy0 = 0, vy1 = ROWS - 1;
if (c->scale > 0.0f) {
float vw = (float)c->area.w / c->scale, vh = (float)c->area.h / c->scale;
vx0 = (int)floorf((float)c->cam_x / TILE) - 1; vx1 = (int)floorf(((float)c->cam_x + vw) / TILE) + 1;
vy0 = (int)floorf((float)c->cam_y / TILE) - 1; vy1 = (int)floorf(((float)c->cam_y + vh) / TILE) + 1;
if (vx0 < 0) vx0 = 0;
if (vy0 < 0) vy0 = 0;
if (vx1 > COLS - 1) vx1 = COLS - 1;
if (vy1 > ROWS - 1) vy1 = ROWS - 1;
}
WorldCache *wc = fogged ? NULL : world_cache(ren, c);
if (wc) { SDL_Rect dst = c->area; SDL_RenderCopy(ren, wc->tex, NULL, &dst); }
else draw_doors_walls(ren, c, vx0, vy0, vx1, vy1);
bool blink_on = ((frame / 15) % 2) == 0, hide_pellets = (fogged && pellets_left < 25);
SDL_BlendMode old_bm; SDL_GetRenderDrawBlendMode(ren, &old_bm); SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
for (int y = vy0; y <= vy1; y++) for (int x = vx0; x <= vx1; x++) {
if (!pellet[y][x] || hide_pellets) continue;
int cx = x * TILE + TILE / 2, cy = y * TILE + TILE / 2;
if (power[y][x]) {
if (blink_on && !draw_item_spr(ren, c, &POWER_SPR, cx, cy, POWER_MUL)) {
            fill_disc(ren, c, cx, cy, 12, 255, 215, 30, 255);
}
} else if (!wc) {
draw_normal_pellet(ren, c, x, y);
}
}
SDL_SetRenderDrawBlendMode(ren, old_bm);
if (fruit_on) draw_fruit(ren, c);
bool dying_anim = (state == ST_DYING && DEATH_TOTAL - death_timer >= DEATH_FREEZE_FRAMES);
if (!dying_anim) for (int i = 0; i < NGHOSTS; i++) draw_ghost(ren, c, i);
bool moving = (pac.dx || pac.dy) && ready_timer == 0 && (state == ST_PLAY || state == ST_OVER);
float half = moving ? 0.05f + 0.55f * fabsf(sinf((float)pac_anim * 0.25f)) : 0.35f;
if (!(FREEZE_HIDE_PAC && freeze_timer > 0))
draw_pac(ren, c, pac.x + TILE / 2, pac.y + TILE / 2, TILE / 2 - 4, pac.face_x, pac.face_y, half);
draw_popups(ren, c);
}
static void menu_pill(SDL_Renderer *ren, SDL_Rect r, int rad, int bw, Uint8 br, Uint8 bg, Uint8 bb, Uint8 ba, Uint8 fr, Uint8 fg, Uint8 fb, Uint8 fa);
static const SDL_Rect TITLE_LOGO     = {  228, 552,  824, 149 };   /* logo in title_sheet.png */
static const SDL_Rect TITLE_PACS[TITLE_NPACS] = {   /* the big Pac-Man vectors (random pose per visit) */
{    1,  23, 321, 315 }, {  336,  35, 312, 318 }, {  663,   0, 289, 351 }, {  988,  31, 250, 323 } };
#define MENU_REF_W 926.0f
#define MENU_REF_H 684.0f
#define MENU_S     ((float)SCREEN_H / MENU_REF_H)
#define MENU_X0    (((float)SCREEN_W - MENU_REF_W * MENU_S) * 0.5f)
static inline int mX(float x) { return (int)(MENU_X0 + x * MENU_S + 0.5f); }
static inline int mY(float y) { return (int)(y * MENU_S + 0.5f); }
static inline int mL(float l) { return (int)(l * MENU_S + 0.5f); }
static SDL_Rect mR(float x, float y, float w, float h) {
int x0 = mX(x), y0 = mY(y), x1 = mX(x + w), y1 = mY(y + h);
SDL_Rect r = { x0, y0, x1 - x0, y1 - y0 };
return r;
}
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static const SDL_Rect SPR_BANNER_PLAYERS = {   9,   7, 628, 116 };
static const SDL_Rect SPR_BANNER_SCORE   = {   9, 589, 628, 116 };
static const SDL_Rect SPR_CONSOLE        = { 301, 139, 148, 191 };
static const SDL_Rect SPR_CTRL           = { 155, 216, 138, 101 };
static const SDL_Rect SPR_GBA            = {   3, 213, 142, 117 };
static const SDL_Rect SPR_LABEL[4]       = { { 459, 139, 102, 58 }, { 459, 205, 102, 58 },
{ 459, 271, 102, 58 }, { 459, 337, 102, 58 } };
static const SDL_Rect SPR_CABLE_P1       = {   1, 341, 196, 112 };
static const SDL_Rect SPR_CABLE_P4       = { 209, 341, 194, 112 };
static const SDL_Rect SPR_CABLE_S        = { 345, 463,  74, 110 };
static const SDL_Rect SPR_BTN_A          = {   2, 148,  55,  55 };
static const SDL_Rect SPR_BTN_B          = {  67, 147,  56,  56 };
static const SDL_Rect SPR_STICK_MID      = { 136, 158,  44,  44 };
static const SDL_Rect SPR_STICK_TILT     = { 194, 156,  44,  40 };
static const SDL_Rect SPR_PAC[3]         = { {   1, 461, 82, 82 }, {  91, 461, 76, 82 }, { 181, 461, 58, 82 } };
typedef struct { SDL_Texture *sheet, *btn_a, *btn_b, *quick; } MenuTex;   /* quick = quickplay.png: Pac-Man, four GamePads and the wifi icons (Quick Play card) */
static MenuTex mtex_tv, mtex_drc;
static SDL_Texture *make_button_tex(SDL_Renderer *ren, SDL_Surface *s, SDL_Rect r, Uint8 fr, Uint8 fg, Uint8 fb) {
if (r.x < 0 || r.y < 0 || r.x + r.w > s->w || r.y + r.h > s->h) return NULL;
SDL_Surface *t = SDL_CreateRGBSurfaceWithFormat(0, r.w, r.h, 32, SDL_PIXELFORMAT_RGBA32);
if (!t) return NULL;
float cx = (r.w - 1) * 0.5f, cy = (r.h - 1) * 0.5f, R = r.w * 0.5f;
for (int y = 0; y < r.h; y++) {
const Uint8 *src = (const Uint8 *)s->pixels + (size_t)(r.y + y) * s->pitch + (size_t)r.x * 4;
Uint8 *dst = (Uint8 *)t->pixels + (size_t)y * t->pitch;
for (int x = 0; x < r.w; x++, src += 4, dst += 4) {
float dx = x - cx, dy = y - cy, d = sqrtf(dx * dx + dy * dy);
float l = (src[0] + src[1] + src[2]) / (3.0f * 255.0f);
if (d < R - 3.5f) {
dst[0] = (Uint8)(fr * (1.0f - l) + 255.0f * l);
dst[1] = (Uint8)(fg * (1.0f - l) + 255.0f * l);
dst[2] = (Uint8)(fb * (1.0f - l) + 255.0f * l);
} else {
dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2];
}
dst[3] = src[3];
}
}
SDL_Texture *tx = SDL_CreateTextureFromSurface(ren, t);
SDL_FreeSurface(t);
if (tx) SDL_SetTextureBlendMode(tx, SDL_BLENDMODE_BLEND);
return tx;
}
static void load_menu_tex(SDL_Renderer *ren, MenuTex *mt, const char *path) {
memset(mt, 0, sizeof *mt);
SDL_Surface *raw = IMG_Load(path);
if (!raw) { SDL_Log("load_menu_tex: cannot open %s", path); return; }
SDL_Surface *s = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGBA32, 0);
SDL_FreeSurface(raw);
if (!s) return;
mt->sheet = SDL_CreateTextureFromSurface(ren, s);
if (mt->sheet) SDL_SetTextureBlendMode(mt->sheet, SDL_BLENDMODE_BLEND);
mt->btn_a = make_button_tex(ren, s, SPR_BTN_A,  25, 165,  70);
mt->btn_b = make_button_tex(ren, s, SPR_BTN_B, 225,  30,  45);
SDL_FreeSurface(s);
mt->quick = IMG_LoadTexture(ren, "fs:/vol/content/quickplay.png");
if (mt->quick) { SDL_SetTextureBlendMode(mt->quick, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(mt->quick, SDL_ScaleModeLinear); }
}
static void free_menu_tex(MenuTex *mt) {
if (mt->sheet) SDL_DestroyTexture(mt->sheet);
if (mt->btn_a) SDL_DestroyTexture(mt->btn_a);
if (mt->btn_b) SDL_DestroyTexture(mt->btn_b);
if (mt->quick) SDL_DestroyTexture(mt->quick);
memset(mt, 0, sizeof *mt);
}
static float text_wf(const char *s, float f) {
if (!font_ready) { int px = (int)(f * FONT_CAP / 7.0f + 0.5f); if (px < 1) px = 1; return (float)(strlen(s) * 6 * px); }
float w = 0.0f;
for (; *s; s++) { int c = (unsigned char)*s; if (c < 0x20 || c > 0x7E) continue; w += font_adv(c) * f; }
return w - 3.0f * f;
}
static float fit_f(const char *s, float target_w) {
float w1 = text_wf(s, 1.0f);
return w1 > 1.0f ? target_w / w1 : 1.0f;
}
static void draw_text_f(SDL_Renderer *ren, float x, float cy, float f, const char *s, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
float top = cy - FONT_CAP * f * 0.5f;
SDL_Texture *ft = font_ready ? font_for(ren) : NULL;
if (!ft) {
SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H };
int px = (int)(f * FONT_CAP / 7.0f + 0.5f); if (px < 1) px = 1;
draw_text(ren, &all, (int)x, (int)top, px, s, r, g, b);
return;
}
SDL_SetTextureColorMod(ft, r, g, b);
SDL_SetTextureAlphaMod(ft, a);
float fx = x;
for (; *s; s++) {
int c = (unsigned char)*s; if (c < 0x20 || c > 0x7E) continue;
if (DIG_ON && c >= '0' && c <= '9') { dig_draw(ren, ft, c - '0', fx, top, f); fx += font_adv(c) * f; continue; }
int gw = font_w[c - 0x20];
if (c != ' ' && gw > 0) {
int sx, sy; font_cell_xy(c, &sx, &sy);
SDL_Rect src = { sx + font_x0[c - 0x20], sy, gw, FONT_CELL };
SDL_Rect dst = { (int)(fx + 0.5f), (int)(top - FONT_TOP * f + 0.5f), (int)(gw * f + 0.5f), (int)(FONT_CELL * f + 0.5f) };
SDL_RenderCopy(ren, ft, &src, &dst);
}
fx += font_adv(c) * f;
}
SDL_SetTextureAlphaMod(ft, 255);
}
static void draw_text_cf(SDL_Renderer *ren, float cx, float cy, float f, const char *s, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
draw_text_f(ren, cx - text_wf(s, f) * 0.5f, cy, f, s, r, g, b, a);
}
static int rr_inset(int y, int h, int rad) {
float dy;
if (rad <= 0) return 0;
if (y < rad)            dy = (float)(rad - y) - 0.5f;
else if (y >= h - rad)  dy = (float)(y - (h - rad)) + 0.5f;
else return 0;
float v = (float)rad * rad - dy * dy; if (v < 0.0f) v = 0.0f;
return (int)((float)rad - sqrtf(v) + 0.5f);
}
static int pill_inner(int y, int h, int rad, int bw, int irad, int ih, int *o) {
*o = rr_inset(y, h, rad);
int iy = y - bw;
if (iy < 0 || iy >= ih) return -1;
int i = bw + rr_inset(iy, ih, irad);
if (i < *o + bw) i = *o + bw;
return i;
}
static void menu_pill(SDL_Renderer *ren, SDL_Rect r, int rad, int bw,
Uint8 br, Uint8 bg, Uint8 bb, Uint8 ba,
Uint8 fr, Uint8 fg, Uint8 fb, Uint8 fa) {
int irad = rad - bw; if (irad < 0) irad = 0;
int ih = r.h - 2 * bw;
for (int y = 0; y < r.h; ) {
int o, o2, i = pill_inner(y, r.h, rad, bw, irad, ih, &o), y2 = y + 1;
while (y2 < r.h && pill_inner(y2, r.h, rad, bw, irad, ih, &o2) == i && o2 == o) y2++;
int hh = y2 - y, ox0 = r.x + o, ox1 = r.x + r.w - o;
if (i >= 0) {
int ix0 = r.x + i, ix1 = r.x + r.w - i;
SDL_Rect left = { ox0, r.y + y, ix0 - ox0, hh }, mid = { ix0, r.y + y, ix1 - ix0, hh }, right = { ix1, r.y + y, ox1 - ix1, hh };
SDL_SetRenderDrawColor(ren, br, bg, bb, ba);
if (left.w  > 0) SDL_RenderFillRect(ren, &left);
if (right.w > 0) SDL_RenderFillRect(ren, &right);
SDL_SetRenderDrawColor(ren, fr, fg, fb, fa);
if (mid.w   > 0) SDL_RenderFillRect(ren, &mid);
} else {
SDL_Rect full = { ox0, r.y + y, ox1 - ox0, hh };
SDL_SetRenderDrawColor(ren, br, bg, bb, ba);
if (full.w > 0) SDL_RenderFillRect(ren, &full);
}
y = y2;
}
}
static int players_min(void) { return 1; }   /* 1P..4P; solo stays selectable with several pads connected */
static int players_max(void) { int m = connected_pads; if (m > NPLAYERS) m = NPLAYERS; return m < 1 ? 1 : m; }
static void players_clamp(void) {
int lo = players_min(), hi = players_max(); if (hi < lo) hi = lo;
if (player_count < lo) player_count = lo;
if (player_count > hi) player_count = hi;
}
static float sc_blend[3] = { 1.0f, 0.0f, 0.0f };
static float pl4_blend[4] = { 0.0f, 0.0f, 1.0f, 0.0f };   /* 1P..4P squares of the modern player select */
static float stg_blend[NMAZES] = { 1.0f };   /* stage list rows of the modern stage select (1 = selected) */
#define SETTINGS_FILE "fs:/vol/external01/wiiu/apps/PacManVsTest/settings.cfg"
#define CHAT_N 24   /* preset quick-chat messages (the first 16 are free, 16.. come from achievements); the player puts 8 of them on L / R + A B X Y */
static int chat_pick[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
static void settings_save(void) {
    FILE *f = fopen(SETTINGS_FILE, "w");
    if (!f) return;
    fprintf(f, "fps=%d\n"
               "3d=%d\n"
               "bgm=%d\n"
               "sfx=%d\n",
            opt_fps ? 1 : 0, opt_3d ? 1 : 0, (int)opt_bgm, (int)opt_sfx);
    fprintf(f, "cos=%d,%d,%d,%d,%d,%d,%d,%d\nown=%u,%u,%d,%d\n", cos_hat[0], cos_skin[0], cos_hat[1], cos_skin[1], cos_hat[2], cos_skin[2], cos_hat[3], cos_skin[3], cos_own_hat, cos_own_skin, N_HATS, N_SKINS);
    fprintf(f, "chat=%d,%d,%d,%d,%d,%d,%d,%d\n", chat_pick[0], chat_pick[1], chat_pick[2], chat_pick[3], chat_pick[4], chat_pick[5], chat_pick[6], chat_pick[7]);
    fclose(f);
}
static void settings_load(void) {
FILE *f = fopen(SETTINGS_FILE, "r");
if (f) {
char line[64];
while (fgets(line, sizeof line, f)) {
int v;
if (sscanf(line, "fps=%d", &v) == 1) opt_fps = v != 0;
else if (sscanf(line, "3d=%d", &v) == 1) opt_3d = v != 0;
else if (sscanf(line, "bgm=%d", &v) == 1) opt_bgm = v < 0 ? 0 : v > 100 ? 100 : v;
else if (sscanf(line, "sfx=%d", &v) == 1) opt_sfx = v < 0 ? 0 : v > 100 ? 100 : v;
else if (!strncmp(line, "cos=", 4)) { int c[8]; if (sscanf(line, "cos=%d,%d,%d,%d,%d,%d,%d,%d", &c[0], &c[1], &c[2], &c[3], &c[4], &c[5], &c[6], &c[7]) == 8) for (int p = 0; p < NPLAYERS; p++) { cos_hat[p] = c[p * 2]; cos_skin[p] = c[p * 2 + 1]; } }
else if (!strncmp(line, "own=", 4)) {   /* items added since the file was saved (index >= the saved count) start unlocked, like everything else does */
    unsigned a, b; int nh = 3, ns = 1;   /* old files had no counts: 3 hats, 1 skin */
    if (sscanf(line, "own=%u,%u,%d,%d", &a, &b, &nh, &ns) >= 2) {
        unsigned all_h = (1u << N_HATS) - 1u, all_s = (1u << N_SKINS) - 1u;
        unsigned old_h = nh >= N_HATS ? all_h : nh <= 0 ? 0u : (1u << nh) - 1u, old_s = ns >= N_SKINS ? all_s : ns <= 0 ? 0u : (1u << ns) - 1u;
        cos_own_hat = (a & old_h) | (all_h & ~old_h); cos_own_skin = (b & old_s) | (all_s & ~old_s);
    }
}
else { int c[8]; if (sscanf(line, "chat=%d,%d,%d,%d,%d,%d,%d,%d", &c[0], &c[1], &c[2], &c[3], &c[4], &c[5], &c[6], &c[7]) == 8)
  for (int i = 0; i < 8; i++) if (c[i] >= 0 && c[i] < CHAT_N) chat_pick[i] = c[i]; }
}
fclose(f);
}
cos_clamp();
}
/* ---- ONLINE: title-menu entry, host / join / lobby screens and the network-layer stub ----
   The screens below are finished UI. All real networking goes through the five net_*() functions: with NET_ENABLED 0 they only fake a lobby so
   the UI can be tried on the console; set NET_ENABLED 1 and fill in the TODO(net) bodies once there is a server / relay to talk to. */
#define NET_CODE_LEN 4
#define NET_ENABLED  1   /* 1 = real online lobby through a free public MQTT broker; 0 = offline UI preview (fake lobby, X adds a test player) */
typedef enum { NET_IDLE, NET_CONNECTING, NET_IN_LOBBY, NET_FAILED } NetStatus;
typedef struct { bool used, me; char name[12]; } NetSlot;
enum { ON_HOME, ON_HOST, ON_FRIENDS, ON_RECORDS, ON_SETTINGS, ON_CHAT };   /* online sub-screens; ON_HOST = the lobby (quick play and friend rooms, host or guest) */
static const char NET_ALPHA[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";   /* no I / O so codes are easy to read out */
#define NET_ALPHA_N ((int)(sizeof NET_ALPHA - 1))
static int on_page = ON_HOME, on_sel = 0;
static int rec_tab = 0, chat_slot = 0, chat_choice = 0;
static bool chat_picking = false;
static char net_code[NET_CODE_LEN + 1] = "";
static NetStatus net_status = NET_IDLE;
static NetSlot net_slots[NPLAYERS];
static bool net_is_host = false;
static const char *net_msg = "";
static Uint32 net_msg_t = 0;
static void net_say(const char *m) { net_msg = m; net_msg_t = SDL_GetTicks(); }
static int net_set_rules = 0, net_pend_rules = 0;
static unsigned net_pend_cos = 0;
static int net_set_maze = 0, net_set_tgt = 0;   /* the host's match settings (stage index, score-target index); guests get them in the roster message */
static Uint32 net_start_t = 0;   /* non-zero while a match start is counting down (SDL ticks when the match begins) */
static int maze_count(void);
/* ---- public room browser: public hosts announce themselves on one shared "directory" topic, the browser listens to it and keeps a list ---- */
#define NET_DIR_TOPIC  "pmvs3/dir"   /* pmvs2 = lockstep protocol; old builds / the old testbot (pmvs1) never see these rooms */
#define NET_DIR_PFX    "\001"        /* first char of an outgoing message that goes to the directory topic instead of the room topic */
#define NET_MAX_ROOMS  24
typedef struct { char code[NET_CODE_LEN + 1]; int n, maze, tgt, elo; Uint32 seen; } NetRoom;
static NetRoom net_rooms[NET_MAX_ROOMS];
static int net_room_n = 0;
static bool net_public = false;      /* host: this is a quick-play room, listed in the matchmaking directory (rated) */
static bool net_quick = false;       /* we are in quick play (searching, or in a quick room as host or guest) */
static bool net_sub_dir = false;     /* next session also listens to the directory (a lone quick host looks for other lone hosts) */
static Uint32 net_count_end = 0, net_unready_t = 0;   /* quick play auto-start countdown */
static bool net_browsing = false;    /* the current network session is the room browser, not a lobby */
static const char *net_abort_msg = NULL;   /* set when a running match had to be abandoned; shown on the ONLINE screen */
static bool net_ls_on = false;       /* lockstep armed (from the match start message until the room is left) */
static int  net_frame = 0;           /* the simulation frame the next ST_PLAY step will run (same number on every console) */
static Uint32 net_stall_since = 0;   /* non-zero while we wait for another player's input */
static int  net_desync_f = -1;       /* >= 0: the consoles disagreed about the game state at this frame (debug aid) */
static int net_player_count(void) { int n = 0; for (int i = 0; i < NPLAYERS; i++) if (net_slots[i].used) n++; return n; }
/* ---- player profile, Elo rating, ready-up ---- */
#define PROFILE_FILE "fs:/vol/external01/wiiu/apps/PacManVsTest/profile.dat"
#define PROFILE_KEY 0x7A3C91E5u
#define NAME_LEN 8
#define HIST_N 8
typedef struct { int place, players, rated, delta, score; } Hist;   /* place 0 = left the match */
static struct { char name[12]; unsigned uid; int elo, wins, losses, pending, pend_n, hist_n; Hist hist[HIST_N]; } prof = { .name = "PLAYER", .elo = 1000 };
typedef struct { char id[9], name[NAME_LEN + 1]; int elo, ready, skin, hat; } PInfo;
static PInfo pinfo[16]; static int pinfo_next = 0;
static char net_myid[9], net_ids[NPLAYERS][9];
static int net_nids = 0, my_ready = 0, match_elo[NPLAYERS], elo_before, elo_after;
static bool net_rated = false, elo_done = false, net_rematch = false;
static Uint32 quick_t = 0;
/* The file is scrambled and carries a keyed checksum, so a hand edit is detected (and the profile starts over). */
static unsigned prof_crypt(unsigned char *b, size_t n) {   /* XOR stream; running it twice restores the data */
unsigned k = PROFILE_KEY;
for (size_t i = 0; i < n; i++) { k = k * 1664525u + 1013904223u; b[i] ^= (unsigned char)(k >> 24); }
return k;
}
static unsigned prof_sum(const unsigned char *b, size_t n) {
unsigned h = 2166136261u ^ PROFILE_KEY;
for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
return h;
}
static void prof_save(void) {
unsigned char b[sizeof prof]; memcpy(b, &prof, sizeof prof);
unsigned sum = prof_sum(b, sizeof b); prof_crypt(b, sizeof b);
FILE *f = fopen(PROFILE_FILE, "wb"); if (!f) return;
fwrite(b, 1, sizeof b, f); fwrite(&sum, 1, sizeof sum, f); fclose(f);
}
static void elo_add(int d) { prof.elo += d; if (prof.elo < 100) prof.elo = 100; }
static void hist_add(int place, int players, int rated, int delta, int pts) {   /* newest first */
memmove(&prof.hist[1], &prof.hist[0], (HIST_N - 1) * sizeof(Hist));
prof.hist[0] = (Hist){ place, players, rated, delta, pts };
if (prof.hist_n < HIST_N) prof.hist_n++;
}
static void prof_forfeit(void) {
if (!prof.pending) return;
elo_add(prof.pending); prof.losses++; hist_add(0, prof.pend_n, 1, prof.pending, 0); prof.pending = 0; prof_save();
}
static void prof_load(void) {
FILE *f = fopen(PROFILE_FILE, "rb");
if (f) {
unsigned char b[sizeof prof]; unsigned sum = 0;
bool ok = fread(b, 1, sizeof b, f) == sizeof b && fread(&sum, 1, sizeof sum, f) == sizeof sum;
fclose(f);
if (ok) { prof_crypt(b, sizeof b); if (prof_sum(b, sizeof b) == sum) memcpy(&prof, b, sizeof prof); }
}
if (!prof.uid) { prof.uid = ((unsigned)rand() << 16 ^ (unsigned)rand() ^ (unsigned)SDL_GetPerformanceCounter()) | 1u; prof_save(); }
prof_forfeit();   /* the app was closed in the middle of a ranked match */
}
/* ---- leaderboard (each player's record is a retained message on the broker) and quick chat ---- */
#define BOARD_TOPIC "pmvs3/lb/"
#define BOARD_MAX 50
typedef struct { unsigned uid; char name[NAME_LEN + 1]; int elo, wins, losses; } Rank;
static Rank board[BOARD_MAX]; static int board_n = 0;
static void board_put(Rank r) {   /* one row per player, kept sorted by rating */
for (int i = 0; i < board_n; i++) if (board[i].uid == r.uid) { memmove(&board[i], &board[i + 1], (size_t)(board_n - i - 1) * sizeof r); board_n--; break; }
int k = 0; while (k < board_n && board[k].elo >= r.elo) k++;
if (k >= BOARD_MAX) return;
if (board_n < BOARD_MAX) board_n++;
memmove(&board[k + 1], &board[k], (size_t)(board_n - k - 1) * sizeof r); board[k] = r;
}
static const char *CHAT[CHAT_N] = { "NICE ONE!", "WHAT A CHASE!", "GREAT TEAMWORK!", "THANKS!", "NO WAY!", "SORRY!", "GOOD LUCK!", "GG",
  "HELLO!", "SO CLOSE!", "CATCH ME!", "OVER HERE!", "CORNER HIM!", "OH NO!", "ONE MORE!", "BYE!",
  "GOTCHA!", "TOO SLOW!", "WAKA WAKA!", "UNSTOPPABLE!", "REMATCH?", "RUN!", "FEVER TIME!", "WELL PLAYED!" };   /* 16.. = unlocked by achievements */
static struct { char text[40]; Uint32 t; } feed[4];
static Uint32 chat_sent[3], chat_until = 0, chat_open_t = 0, chat_from[NPLAYERS];
static int chat_set = -1;   /* -1 = closed, 0 = L messages, 1 = R messages */
/* ================= ACHIEVEMENTS, PAC DOTS (currency) and the unlock system =================
   Every achievement is one row in ACH[]: a name, a description, which counter it watches (STAT_*), the goal and what it gives:
     R_NONE  nothing (bragging rights)        R_DOTS  +N pac dots to spend in the SHOP
     R_HAT   unlocks hat number N (1-based, same numbering as HATS[])        R_SKIN  unlocks skin number N (SKIN_RALLYX / DIGDUG / GALAGA)
     R_CHAT  unlocks quick-chat message N (16 and up, see CHAT[])
   To add one: add a row. To count something new: add a STAT_ name (top of the file) and call ach_stat_add() / ach_stat_max() where it happens.
   Cosmetics are now OWNED, not free: hats / skins / chat lines come from achievements or from the shop (SHOP[] below).
   Progress is saved in achievements.dat (scrambled + checksummed, like profile.dat). */
#define ACH_FILE  "fs:/vol/external01/wiiu/apps/PacManVsTest/achievements.dat"
#define ACH_MAGIC 0x41434832u
#define ACH_MAXN  64
#define CHAT_BASE 16   /* quick-chat messages 0..15 are always yours, 16.. have to be unlocked */
enum { R_NONE, R_DOTS, R_HAT, R_SKIN, R_CHAT };
typedef struct { const char *name, *desc; int stat, goal, rkind, rval; } AchDef;   /* goal 0 on STAT_ACH = "every other achievement" */
static const AchDef ACH[] = {
    /* dots */
    { "First Bite",          "Eat your first dot",                     STAT_PELLETS,     1,      R_NONE, 0 },
    { "Snack Time",          "Eat 500 dots",                           STAT_PELLETS,     500,    R_CHAT, 18 },
    { "Dot Devourer",        "Eat 5,000 dots",                         STAT_PELLETS,     5000,   R_DOTS, 100 },
    { "Waka Waka Legend",    "Eat 25,000 dots",                        STAT_PELLETS,     25000,  R_HAT,  5 },
    /* power pellets + ghosts */
    { "Power Up!",           "Eat a power pellet",                     STAT_POWERS,      1,      R_NONE, 0 },
    { "Pellet Popper",       "Eat 100 power pellets",                  STAT_POWERS,      100,    R_DOTS, 50 },
    { "Ghost Buster",        "Eat your first ghost",                   STAT_GHOSTS,      1,      R_NONE, 0 },
    { "Ghost Hunter",        "Eat 100 ghosts",                         STAT_GHOSTS,      100,    R_CHAT, 19 },
    { "Triple Threat",       "Eat 3 ghosts on one power pellet",       STAT_COMBO,       3,      R_HAT,  2 },
    { "Exorcist",            "Eat 1,000 ghosts",                       STAT_GHOSTS,      1000,   R_DOTS, 300 },
    /* fruit */
    { "Fruit Salad",         "Eat your first fruit",                   STAT_FRUITS,      1,      R_NONE, 0 },
    { "Fruit Fanatic",       "Eat 50 fruits",                          STAT_FRUITS,      50,     R_DOTS, 50 },
    { "Sticky Fingers",      "Grab the fruit as a ghost",              STAT_GHOST_FRUIT, 1,      R_CHAT, 17 },
    /* hunting + surviving */
    { "Gotcha!",             "Catch Pac-Man as a ghost",               STAT_CATCHES,     1,      R_CHAT, 16 },
    { "Ghost Gang",          "Catch Pac-Man 50 times",                 STAT_CATCHES,     50,     R_DOTS, 100 },
    { "Cornered",            "Get caught 10 times as Pac-Man",         STAT_DEATHS,      10,     R_CHAT, 21 },
    { "Maze Runner",         "Clear a maze as Pac-Man",                STAT_MAZES,       1,      R_DOTS, 25 },
    { "Clean Sweep",         "Clear 25 mazes",                         STAT_MAZES,       25,     R_DOTS, 150 },
    /* matches */
    { "Let's Play",          "Finish a match",                         STAT_MATCHES,     1,      R_NONE, 0 },
    { "Winner Winner",       "Win your first match",                   STAT_WINS,        1,      R_HAT,  1 },
    { "Hot Streak",          "Win 5 matches",                          STAT_WINS,        5,      R_CHAT, 22 },
    { "Veteran",             "Play 25 matches",                        STAT_MATCHES,     25,     R_HAT,  4 },
    { "Rally Champion",      "Win 25 matches",                         STAT_WINS,        25,     R_SKIN, SKIN_RALLYX },
    { "Stage Tourist",       "Play on 4 different stages",             STAT_STAGES,      4,      R_DOTS, 40 },
    { "Globetrotter",        "Play on every stage",                    STAT_STAGES,      NMAZES, R_DOTS, 100 },
    /* solo */
    { "Going Solo",          "Reach level 2 in solo",                  STAT_SOLO_LEVEL,  2,      R_DOTS, 25 },
    { "Level Crusher",       "Reach level 5 in solo",                  STAT_SOLO_LEVEL,  5,      R_DOTS, 100 },
    { "High Score Hero",     "Score 30,000 in solo",                   STAT_SOLO_BEST,   30000,  R_SKIN, SKIN_GALAGA },
    /* online + social */
    { "Online Debut",        "Play an online match",                   STAT_ONLINE,      1,      R_CHAT, 20 },
    { "Online Champ",        "Win an online match",                    STAT_ONLINE_WINS, 1,      R_CHAT, 23 },
    { "Chatterbox",          "Send 10 quick chat messages",            STAT_CHATS,       10,     R_DOTS, 30 },
    /* style + shop */
    { "Fashionista",         "Play a match wearing a hat or skin",     STAT_STYLE,       1,      R_DOTS, 30 },
    { "Big Spender",         "Buy something in the shop",              STAT_BOUGHT,      1,      R_NONE, 0 },
    { "Completionist",       "Unlock every other achievement",         STAT_ACH,         0,      R_DOTS, 500 },
    /* hat quests (added after Completionist so existing achievements.dat files keep their slots) */
    { "Locked In",           "Catch Pac-Man 25 times",                 STAT_CATCHES,     25,     R_HAT,  6 },
    { "Slip Up",             "Get caught 50 times as Pac-Man",         STAT_DEATHS,      50,     R_HAT,  7 },
    { "Holiday Lights",      "Clear 10 mazes",                         STAT_MAZES,       10,     R_HAT,  8 },
    { "Spooky Season",       "Play on 6 different stages",             STAT_STAGES,      6,      R_HAT,  9 },
    { "Fresh Start",         "Reach level 3 in solo",                  STAT_SOLO_LEVEL,  3,      R_HAT,  10 },
    { "Cheetah Streak",       "Win 10 matches",                         STAT_WINS,        10,     R_HAT,  11 },
    { "Plumber's Friend",    "Eat 250 ghosts",                         STAT_GHOSTS,      250,    R_HAT,  12 },
    { "Armored Up",          "Play 10 online matches",                 STAT_ONLINE,      10,     R_HAT,  13 },
};
#define ACH_N ((int)(sizeof ACH / sizeof ACH[0]))
_Static_assert(sizeof ACH / sizeof ACH[0] <= ACH_MAXN, "raise ACH_MAXN");
typedef struct {
    unsigned magic;
    int dots, spent;                 /* pac dots in the wallet / spent so far */
    int stat[STAT_N];
    unsigned stage_mask, own_hat, own_skin, own_chat;   /* what you own: bit (i-1) = hat / skin i, bit (i-CHAT_BASE) = chat line i */
    unsigned char got[ACH_MAXN];
} AchSave;
static AchSave ach;
static bool ach_dirty = false;
/* popup (PS4 style, top left): queue of achievement numbers waiting to be shown + the one on screen */
#define ACH_POP_IN     18
#define ACH_POP_HOLD  260
#define ACH_POP_OUT    20
#define ACH_POP_FRAMES (ACH_POP_IN + ACH_POP_HOLD + ACH_POP_OUT)
#define ACH_SFX_VOLUME 0.60f
static int ach_q[24], ach_qn = 0, ach_pop = -1, ach_pop_t = 0;

static bool chat_owned(int i) { return i >= 0 && i < CHAT_N && (i < CHAT_BASE || ((ach.own_chat >> (i - CHAT_BASE)) & 1u)); }
static int ach_goal(int i) { return ACH[i].goal > 0 ? ACH[i].goal : ACH_N - 1; }
static void ach_sync(void) {   /* the hat / skin screens read cos_own_*: keep them equal to what the achievement file says */
    cos_own_hat  = ach.own_hat  & ((1u << N_HATS) - 1u);
    cos_own_skin = ach.own_skin & ((1u << N_SKINS) - 1u);
}
static void ach_defaults(void) { memset(&ach, 0, sizeof ach); ach.magic = ACH_MAGIC; }
static void ach_save(void) {
    unsigned char b[sizeof ach]; memcpy(b, &ach, sizeof b);
    unsigned sum = prof_sum(b, sizeof b); prof_crypt(b, sizeof b);
    FILE *f = fopen(ACH_FILE, "wb"); if (!f) return;
    fwrite(b, 1, sizeof b, f); fwrite(&sum, 1, sizeof sum, f); fclose(f);
    ach_dirty = false;
}
static void ach_flush(void) { if (ach_dirty) ach_save(); }
static void ach_grant(const AchDef *d) {
    switch (d->rkind) {
    case R_DOTS: ach.dots += d->rval; break;
    case R_HAT:  if (d->rval >= 1 && d->rval <= N_HATS)   ach.own_hat  |= 1u << (d->rval - 1); break;
    case R_SKIN: if (d->rval >= 1 && d->rval <= N_SKINS)  ach.own_skin |= 1u << (d->rval - 1); break;
    case R_CHAT: if (d->rval >= CHAT_BASE && d->rval < CHAT_N) ach.own_chat |= 1u << (d->rval - CHAT_BASE); break;
    default: break;
    }
    ach_sync();
}
static void ach_check(int stat);
static void ach_unlock(int i) {
    if (ach.got[i]) return;
    ach.got[i] = 1; ach.stat[STAT_ACH]++; ach_dirty = true;
    ach_grant(&ACH[i]);
    if (ach_qn < (int)(sizeof ach_q / sizeof ach_q[0])) ach_q[ach_qn++] = i;
    ach_check(STAT_ACH);   /* "unlock everything" listens to the unlock counter */
}
static void ach_check(int stat) {
    for (int i = 0; i < ACH_N; i++)
        if (ACH[i].stat == stat && !ach.got[i] && ach.stat[stat] >= ach_goal(i)) ach_unlock(i);
}
static void ach_stat_add(int stat, int n) {
    if (stat < 0 || stat >= STAT_N || n <= 0) return;
    if (ach.stat[stat] < 2000000000 - n) ach.stat[stat] += n;
    ach_dirty = true; ach_check(stat);
}
static void ach_stat_max(int stat, int v) {
    if (stat < 0 || stat >= STAT_N || v <= ach.stat[stat]) return;
    ach.stat[stat] = v; ach_dirty = true; ach_check(stat);
}
static void ach_stage_played(int maze) {
    if (maze < 0 || maze >= 31) return;
    ach.stage_mask |= 1u << maze;
    ach_stat_max(STAT_STAGES, __builtin_popcount(ach.stage_mask));
}
static void ach_match_started(void) {   /* offline match begins: counts the stage, and whether anybody is dressed up */
    ach_stage_played(maze_idx);
    for (int p = 0; p < humans_count(); p++) if (cos_skin[p] || cos_hat[p]) { ach_stat_add(STAT_STYLE, 1); break; }
}
static void ach_load(void) {
    ach_defaults();
    FILE *f = fopen(ACH_FILE, "rb");
    if (f) {
        unsigned char b[sizeof ach]; unsigned sum = 0;
        bool ok = fread(b, 1, sizeof b, f) == sizeof b && fread(&sum, 1, sizeof sum, f) == sizeof sum;
        fclose(f);
        if (ok) { prof_crypt(b, sizeof b); if (prof_sum(b, sizeof b) == sum) { AchSave t; memcpy(&t, b, sizeof t); if (t.magic == ACH_MAGIC) ach = t; } }
    }
    ach_sync(); cos_clamp();   /* nothing equipped that you do not own */
    for (int i = 0; i < 8; i++) if (!chat_owned(chat_pick[i])) chat_pick[i] = i;
    for (int s = 0; s < STAT_N; s++) ach_check(s);   /* anything the counters already satisfy (new achievements added later) pops up now */
}
static void ach_tick(void) {   /* 60 Hz: popup queue + lazy saving (never in the middle of a round, the SD card write can hitch) */
    if (ach_pop < 0) {
        if (ach_qn > 0) {
            ach_pop = ach_q[0]; memmove(ach_q, ach_q + 1, (size_t)(ach_qn - 1) * sizeof ach_q[0]); ach_qn--;
            ach_pop_t = 0; play_sfx(&wav_ach, ACH_SFX_VOLUME);
        }
    } else if (++ach_pop_t >= ACH_POP_FRAMES) ach_pop = -1;
    if (ach_dirty && state != ST_PLAY && state != ST_DYING && state != ST_ROLE && state != ST_TAKE) ach_save();
}
static void ach_reward_text(int i, char *buf, size_t n) {
    const AchDef *d = &ACH[i];
    switch (d->rkind) {
    case R_DOTS: snprintf(buf, n, "+%d PAC DOTS", d->rval); break;
    case R_HAT:  snprintf(buf, n, "HAT: %s", HATS[d->rval - 1].name); break;
    case R_SKIN: snprintf(buf, n, "SKIN: %s", SKIN_NAME[d->rval - 1]); break;
    case R_CHAT: snprintf(buf, n, "CHAT: %s", CHAT[d->rval]); break;
    default:     snprintf(buf, n, "%s", ""); break;
    }
}
static const char *ach_chat_hint(int chat) {   /* name of the achievement that unlocks this quick-chat line */
    for (int i = 0; i < ACH_N; i++) if (ACH[i].rkind == R_CHAT && ACH[i].rval == chat) return ACH[i].name;
    return "";
}

/* ---- SHOP: things you can buy with pac dots (price in dots). Add a row to sell something else. ---- */
typedef struct { int kind, idx, price; } ShopItem;   /* kind R_HAT / R_SKIN, idx = hat / skin number */
static const ShopItem SHOP[] = {
    { R_HAT,  3, 120 },              /* Pineapple Hat */
    { R_SKIN, SKIN_DIGDUG, 400 },    /* Dig Dug skin */
    { R_SKIN, SKIN_PIZZA,  200 },    /* Pizza skin (simple, so cheap) */
};
#define SHOP_N ((int)(sizeof SHOP / sizeof SHOP[0]))
static bool shop_owned(int i) { return SHOP[i].kind == R_HAT ? cos_owns(cos_own_hat, SHOP[i].idx) : cos_owns(cos_own_skin, SHOP[i].idx); }
static const char *shop_name(int i) { return SHOP[i].kind == R_HAT ? HATS[SHOP[i].idx - 1].name : SKIN_NAME[SHOP[i].idx - 1]; }
static bool shop_buy(int i) {   /* true = bought */
    if (shop_owned(i) || ach.dots < SHOP[i].price) return false;
    ach.dots -= SHOP[i].price; ach.spent += SHOP[i].price;
    if (SHOP[i].kind == R_HAT) ach.own_hat |= 1u << (SHOP[i].idx - 1); else ach.own_skin |= 1u << (SHOP[i].idx - 1);
    ach_sync(); ach_dirty = true;
    ach_stat_add(STAT_BOUGHT, 1);
    ach_save();   /* money moved: write it right away */
    return true;
}
static void feed_add(const char *who, const char *what) {
memmove(&feed[0], &feed[1], 3 * sizeof feed[0]);
snprintf(feed[3].text, sizeof feed[3].text, "%s: %s", who, what); feed[3].t = SDL_GetTicks();
}
static const char *tier(int e) { return e < 900 ? "BRONZE" : e < 1100 ? "SILVER" : e < 1300 ? "GOLD" : e < 1500 ? "PLATINUM" : "DIAMOND"; }
static PInfo *pinfo_get(const char *id) { for (int i = 0; i < 16; i++) if (strcmp(pinfo[i].id, id) == 0) return &pinfo[i]; return NULL; }
static void pinfo_put(const char *id, const char *name, int elo, int ready) {
PInfo *p = pinfo_get(id);
if (!p) { p = &pinfo[pinfo_next++ % 16]; snprintf(p->id, sizeof p->id, "%s", id); }
snprintf(p->name, sizeof p->name, "%s", name); p->elo = elo < 100 ? 100 : elo > 4000 ? 4000 : elo; p->ready = ready;
}
static bool all_ready(void) { for (int i = 1; i < net_nids; i++) { PInfo *p = pinfo_get(net_ids[i]); if (!p || !p->ready) return false; } return true; }
/* pairwise Elo: every player is compared with every other one */
static int elo_delta(const int *pts, int n, int me) {
float sum = 0.0f;
for (int j = 0; j < n; j++) if (j != me) {
float expect = 1.0f / (1.0f + powf(10.0f, (float)(match_elo[j] - match_elo[me]) / 400.0f));
sum += (pts[me] > pts[j] ? 1.0f : pts[me] == pts[j] ? 0.5f : 0.0f) - expect;
}
return (int)lroundf(32.0f * sum / (float)(n - 1));
}
#if NET_ENABLED
/* ---- network layer: a tiny MQTT 3.1.1 client (plain TCP, QoS 0) that talks to a free public broker; a room is just a topic named after its code.
   wut starts the Wii U's network connection by itself at launch (ACConnectAsync), so plain BSD sockets work here. The socket work runs in a
   worker thread, so a slow or dead server never freezes the menus; the main thread only swaps short text messages with it through two queues. ---- */
#define NET_BROKER_HOST "broker.hivemq.com"   /* free public broker, no account. If it ever goes away: "test.mosquitto.org" or "broker.emqx.io" also speak plain MQTT on 1883 */
#define NET_BROKER_PORT 1883
#define NET_Q        160   /* roomy: lockstep inputs must never be dropped */
#define NET_MSG_MAX  96
typedef struct {
SDL_mutex *mx;
SDL_atomic_t refs;            /* main thread + worker; whoever lets go last frees it, so leaving never has to wait for a stuck connect */
volatile int stop;            /* main -> worker: shut down */
int state;                    /* worker -> main (under mx): 0 connecting, 1 connected + subscribed, -1 failed */
const char *err;
char topic[32], cid[16];
bool sub_dir;
char out[NET_Q][NET_MSG_MAX]; int out_n;   /* main -> worker: messages to publish */
char in[NET_Q][NET_MSG_MAX];  int in_n;    /* worker -> main: messages received */
} NetSess;
static void ns_release(NetSess *s) { if (SDL_AtomicAdd(&s->refs, -1) == 1) { SDL_DestroyMutex(s->mx); free(s); } }
static void ns_set(NetSess *s, int st, const char *err) { SDL_LockMutex(s->mx); s->state = st; s->err = err; SDL_UnlockMutex(s->mx); }
static bool q_push(NetSess *s, bool out, const char *m) {
SDL_LockMutex(s->mx);
char (*q)[NET_MSG_MAX] = out ? s->out : s->in; int *n = out ? &s->out_n : &s->in_n;
bool ok = *n < NET_Q;
if (ok) { snprintf(q[*n], NET_MSG_MAX, "%s", m); (*n)++; }
SDL_UnlockMutex(s->mx);
return ok;
}
static bool q_pop(NetSess *s, bool out, char *dst) {
SDL_LockMutex(s->mx);
char (*q)[NET_MSG_MAX] = out ? s->out : s->in; int *n = out ? &s->out_n : &s->in_n;
bool ok = *n > 0;
if (ok) { memcpy(dst, q[0], NET_MSG_MAX); memmove(q[0], q[1], (size_t)(*n - 1) * NET_MSG_MAX); (*n)--; }
SDL_UnlockMutex(s->mx);
return ok;
}
static int mq_str(unsigned char *p, const char *s) { int n = (int)strlen(s); p[0] = (unsigned char)(n >> 8); p[1] = (unsigned char)n; memcpy(p + 2, s, (size_t)n); return n + 2; }
static int mq_pack(unsigned char *out, int hdr, const unsigned char *body, int blen) {   /* fixed header + remaining length + body */
int i = 0, r = blen;
out[i++] = (unsigned char)hdr;
do { int b = r % 128; r /= 128; if (r) b |= 128; out[i++] = (unsigned char)b; } while (r);
memcpy(out + i, body, (size_t)blen);
return i + blen;
}
static bool net_send_all(int fd, const unsigned char *b, int n, NetSess *s) {
int off = 0; Uint32 t0 = SDL_GetTicks();
while (off < n) {
int r = (int)send(fd, b + off, (size_t)(n - off), 0);
if (r > 0) { off += r; continue; }
if (r < 0 && (errno == EWOULDBLOCK || errno == EAGAIN) && SDL_GetTicks() - t0 < 3000 && !s->stop) { SDL_Delay(5); continue; }
return false;
}
return true;
}
static const char *mq_parse(NetSess *s, unsigned char *rb, int *rlen, int *flags) {   /* handle every complete packet in rb; flags: 1 = CONNACK ok, 2 = SUBACK */
while (*rlen >= 2) {
int i = 1, mult = 1, rem = 0; bool done = false;
while (i < *rlen && i <= 4) { int b = rb[i++]; rem += (b & 127) * mult; mult *= 128; if (!(b & 128)) { done = true; break; } }
if (!done) { if (i > 4) return "BAD DATA FROM THE SERVER"; break; }
if (rem > 900) return "BAD DATA FROM THE SERVER";
if (*rlen < i + rem) break;
int type = rb[0] >> 4; const unsigned char *body = rb + i;
if (type == 2) { if (rem < 2 || body[1] != 0) return "THE SERVER REFUSED THE CONNECTION"; *flags |= 1; }
else if (type == 9) { if (rem >= 3 && body[2] == 0x80) return "THE SERVER REFUSED THE ROOM"; *flags |= 2; }
else if (type == 3 && rem >= 2) {   /* PUBLISH: topic, (packet id if QoS > 0), payload */
int tl = (body[0] << 8) | body[1], qos = (rb[0] >> 1) & 3, off = 2 + tl + (qos ? 2 : 0), pl = rem - off;
if (off <= rem && pl > 0 && pl < NET_MSG_MAX) { char m[NET_MSG_MAX]; memcpy(m, body + off, (size_t)pl); m[pl] = 0; q_push(s, false, m); }
}
int used = i + rem;
memmove(rb, rb + used, (size_t)(*rlen - used));
*rlen -= used;
}
return NULL;
}
static int net_recv_some(int fd, unsigned char *rb, int *rlen) {   /* 1 = got data, 0 = nothing yet, -1 = connection gone */
int r = (int)recv(fd, rb + *rlen, sizeof(unsigned char) * (size_t)(1024 - *rlen), 0);
if (r > 0) { *rlen += r; return 1; }
if (r < 0 && (errno == EWOULDBLOCK || errno == EAGAIN)) return 0;
return -1;
}
static const char *net_conn_run(NetSess *s, int *fdp) {   /* the worker's whole life; returns an error text, or NULL for a clean stop */
struct hostent *he = gethostbyname(NET_BROKER_HOST);
if (s->stop) return NULL;
if (!he || he->h_addrtype != AF_INET || !he->h_addr_list[0]) return "CANNOT FIND THE SERVER - CHECK YOUR INTERNET";
int fd = socket(AF_INET, SOCK_STREAM, 0);
if (fd < 0) return "NETWORK NOT READY YET";
*fdp = fd;
struct sockaddr_in a; memset(&a, 0, sizeof a);
a.sin_family = AF_INET; { unsigned char pb[2] = { (unsigned char)(NET_BROKER_PORT >> 8), (unsigned char)(NET_BROKER_PORT & 255) }; memcpy(&a.sin_port, pb, 2); }   /* port in network byte order, written out by hand (no htons needed) */
memcpy(&a.sin_addr, he->h_addr_list[0], 4);
if (connect(fd, (struct sockaddr *)&a, sizeof a) < 0) return "CANNOT REACH THE SERVER";
if (s->stop) return NULL;
#ifdef TCP_NODELAY
{ int one = 1; setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one); }   /* no Nagle delay: small input packets must leave at once (best effort, ignored if unsupported) */
#endif
fcntl(fd, F_SETFL, O_NONBLOCK);
unsigned char body[160], pk[200], rb[1024]; int rlen = 0, flags = 0, n = 0;
n += mq_str(body + n, "MQTT"); body[n++] = 4; body[n++] = 0x02; body[n++] = 0; body[n++] = 60;   /* protocol MQTT 3.1.1, clean session, keep-alive 60 s */
n += mq_str(body + n, s->cid);
if (!net_send_all(fd, pk, mq_pack(pk, 0x10, body, n), s)) return "CONNECTION LOST";
Uint32 t0 = SDL_GetTicks(); bool subbed = false;
while (!s->stop && flags != 3) {   /* wait for CONNACK, subscribe to the room topic, wait for SUBACK */
if (SDL_GetTicks() - t0 > 10000) return "THE SERVER DID NOT ANSWER";
if (net_recv_some(fd, rb, &rlen) < 0) return "CONNECTION LOST";
const char *e = mq_parse(s, rb, &rlen, &flags); if (e) return e;
if ((flags & 1) && !subbed) {
n = 0; body[n++] = 0; body[n++] = 1; n += mq_str(body + n, s->topic); body[n++] = 0;
if (s->sub_dir) { n += mq_str(body + n, NET_DIR_TOPIC); body[n++] = 0; }
if (!net_send_all(fd, pk, mq_pack(pk, 0x82, body, n), s)) return "CONNECTION LOST";
subbed = true;
}
if (flags != 3) SDL_Delay(8);
}
if (s->stop) return NULL;
ns_set(s, 1, NULL);
Uint32 ping = SDL_GetTicks();
char m[NET_MSG_MAX];
for (;;) {
while (q_pop(s, true, m)) {   /* publish whatever the game queued (also drains the final "I left" message after stop is set) */
const char *tp = s->topic, *pay = m; int hdr = 0x30; char lb[24];
if (m[0] == '\002') { snprintf(lb, sizeof lb, BOARD_TOPIC "%08x", prof.uid); tp = lb; pay = m + 1; hdr = 0x31; }   /* leaderboard record, retained */
if (m[0] == '\001') { tp = NET_DIR_TOPIC; pay = m + 1; }   /* directory message: public room announce */
int tl = mq_str(body, tp), pl = (int)strlen(pay);
memcpy(body + tl, pay, (size_t)pl);
if (!net_send_all(fd, pk, mq_pack(pk, hdr, body, tl + pl), s)) return "CONNECTION LOST";
}
if (s->stop) break;
if (net_recv_some(fd, rb, &rlen) < 0) return "DISCONNECTED FROM THE SERVER";
{ const char *e = mq_parse(s, rb, &rlen, &flags); if (e) return e; }
if (SDL_GetTicks() - ping > 25000) { pk[0] = 0xC0; pk[1] = 0; if (!net_send_all(fd, pk, 2, s)) return "CONNECTION LOST"; ping = SDL_GetTicks(); }
SDL_Delay(8);
}
pk[0] = 0xE0; pk[1] = 0; net_send_all(fd, pk, 2, s);   /* MQTT DISCONNECT, best effort */
return NULL;
}
static int net_worker(void *arg) {
NetSess *s = (NetSess *)arg; int fd = -1;
const char *err = net_conn_run(s, &fd);
if (fd >= 0) close(fd);
if (err && !s->stop) ns_set(s, -1, err);
ns_release(s);
return 0;
}
/* ---- lobby protocol (text messages on the room topic): J = guest asks to join, P = guest heartbeat, L = guest leaves, F = room full,
   R = host's roster (host id + player ids, repeated every second), X = host closed the room. The host's roster is the truth. ---- */
static NetSess *net_sess = NULL;
static Uint32 net_seen[NPLAYERS], net_t_start = 0, net_t_hb = 0, net_t_join = 0, net_t_roster = 0;
static bool net_joining = false, net_up = false;
static Uint32 net_t_ann = 0;   /* host: last public-room announce */
static void net_gen_id(void) { snprintf(net_myid, sizeof net_myid, "%04X%04X", (unsigned)(rand() & 0xFFFF), (unsigned)((SDL_GetTicks() ^ (unsigned)rand()) & 0xFFFF)); }
static bool net_start_topic(const char *topic) {
NetSess *s = (NetSess *)calloc(1, sizeof *s);
if (!s) return false;
s->mx = SDL_CreateMutex();
if (!s->mx) { free(s); return false; }
SDL_AtomicSet(&s->refs, 2);
snprintf(s->topic, sizeof s->topic, "%s", topic);
snprintf(s->cid, sizeof s->cid, "pmvs-%s", net_myid);
s->sub_dir = net_sub_dir; net_sub_dir = false;
SDL_Thread *th = SDL_CreateThread(net_worker, "net", s);
if (!th) { SDL_DestroyMutex(s->mx); free(s); return false; }
SDL_DetachThread(th);
net_sess = s; net_t_start = SDL_GetTicks(); net_up = false;
return true;
}
static bool net_start(const char *code) { char t[32]; snprintf(t, sizeof t, "pmvs3/%s", code); return net_start_topic(t); }
static void net_stop(void) { if (!net_sess) return; net_sess->stop = 1; ns_release(net_sess); net_sess = NULL; }
static void net_apply_roster(void) {
memset(net_slots, 0, sizeof net_slots);
for (int i = 0; i < net_nids; i++) {
net_slots[i].used = true; net_slots[i].me = strcmp(net_ids[i], net_myid) == 0;
if (net_slots[i].me) strcpy(net_slots[i].name, "YOU");
else if (i == 0) strcpy(net_slots[i].name, "HOST");
else snprintf(net_slots[i].name, sizeof net_slots[i].name, "PLAYER %d", i + 1);
}
}
static void net_send_roster(void) {
char m[NET_MSG_MAX]; int n = snprintf(m, sizeof m, "R %s ", net_myid);
for (int i = 0; i < net_nids && n < (int)sizeof m - 10; i++) n += snprintf(m + n, sizeof m - (size_t)n, "%s%s", i ? "," : "", net_ids[i]);
Uint32 now = SDL_GetTicks();
int left = !net_count_end ? -1 : net_count_end > now ? (int)((net_count_end - now + 999) / 1000) : 0;
snprintf(m + n, sizeof m - (size_t)n, " %d %d %d %x", net_set_maze, net_set_tgt, left, (unsigned)net_set_rules);   /* R hostid ids stage score countdown */
q_push(net_sess, true, m);
}
static int net_find(const char *id) { for (int i = 0; i < net_nids; i++) if (strcmp(net_ids[i], id) == 0) return i; return -1; }
static void net_remove(int k) {
for (int j = k; j < net_nids - 1; j++) { memcpy(net_ids[j], net_ids[j + 1], 9); net_seen[j] = net_seen[j + 1]; }
net_nids--; memset(net_ids[net_nids], 0, 9);
}
static void net_leave(void) {
if (net_sess && net_status == NET_IN_LOBBY && !net_browsing) {
char m[24]; snprintf(m, sizeof m, "%c %s", net_is_host ? 'X' : 'L', net_myid); q_push(net_sess, true, m);   /* tell the others (the worker sends it before it exits) */
if (net_is_host && net_public) { char z[32]; snprintf(z, sizeof z, NET_DIR_PFX "Z %s", net_code); q_push(net_sess, true, z); }   /* and take the room off the public list */
}
net_stop();
net_browsing = false; net_ls_on = false; net_room_n = 0;
memset(net_slots, 0, sizeof net_slots); memset(net_ids, 0, sizeof net_ids); net_nids = 0;
net_status = NET_IDLE; net_is_host = false; net_joining = false; net_up = false; net_code[0] = 0; net_start_t = 0;
net_quick = false; net_public = false; net_count_end = 0; net_unready_t = 0; quick_t = 0;
}
static void net_browse_start(void);
static bool net_in_play_phase(void) { return state == ST_ROLE || state == ST_PLAY || state == ST_DYING || state == ST_TAKE; }
static void net_fail(const char *msg) {   /* drop the connection, show msg; a failed host lobby goes back to the online home */
if (net_match) {   /* mid-match: lockstep needs everybody, so the match is abandoned (net_poll walks us back to the ONLINE screen); after the match it just ends quietly */
if (net_in_play_phase() && !net_abort_msg) net_abort_msg = msg;
net_stop(); net_status = NET_FAILED; return;
}
bool was_quick = net_quick;
net_leave(); net_say(msg); net_status = NET_FAILED;
if (on_page == ON_HOST) { on_page = was_quick ? ON_HOME : ON_FRIENDS; on_sel = 0; }
}
static bool net_host(void) {   /* create a room; true = open its lobby page (it shows CONNECTING until the server answers) */
net_leave(); net_gen_id(); my_ready = 0; pinfo_put(net_myid, prof.name, prof.elo, 0);
for (int i = 0; i < NET_CODE_LEN; i++) net_code[i] = NET_ALPHA[rand() % NET_ALPHA_N];
net_code[NET_CODE_LEN] = 0;
if (!net_start(net_code)) { net_say("COULD NOT START NETWORKING"); net_code[0] = 0; return false; }
net_is_host = true; net_status = NET_CONNECTING; net_public = false; net_t_ann = 0; net_set_rules = 0;
net_set_maze = maze_idx < maze_count() ? maze_idx : 0; net_set_tgt = target_idx < 0 || target_idx > 2 ? 0 : target_idx;
net_nids = 1; strcpy(net_ids[0], net_myid); net_apply_roster();
return true;
}
static bool net_join(const char *code) {   /* ask to join a room; always false here: the lobby page opens from net_poll() once the host answers */
net_leave(); net_gen_id(); my_ready = 0; pinfo_put(net_myid, prof.name, prof.elo, 0);
if (!net_start(code)) { net_say("COULD NOT START NETWORKING"); return false; }
snprintf(net_code, sizeof net_code, "%s", code);
net_is_host = false; net_joining = true; net_status = NET_CONNECTING;
return false;
}
/* ---- match start. Message: S seed stage score pacplayer id0,id1,.. (the roster order decides who is player 1..4: the host is always player 1).
   The host sends it a few times (QoS 0 can lose one) and everybody, host included, starts 0.8 s after the first one they saw. ---- */
static unsigned net_pend_seed = 0;
static int net_pend_maze = 0, net_pend_tgt = 0, net_pend_pac = 0, net_pend_n = 2, net_pend_slot = 0;
static char net_s_msg[NET_MSG_MAX];
static int net_s_left = 0;
static Uint32 net_s_last = 0;
/* ---- LOCKSTEP. Every console runs the very same simulation (same seed, same fixed 60 Hz steps); only the controller inputs travel over the network.
   Each frame every console applies the input of every player for that frame, so the game state is identical everywhere and each player simply
   draws their OWN view of it (Pac-Man: the whole maze, a ghost: its round view). A pressed direction takes effect NET_DELAY frames later on all
   consoles (that is what hides the network latency); when somebody's input is late the step waits ("WAITING FOR PLAYERS").
   Message  I slot firstframe digits   = that player's inputs for frames firstframe, firstframe+1, ...  (one character per frame, see NET_DIG)
            D slot frame               = host: from this frame on that player is COM (it left or timed out), same frame on every console
            C slot frame hash          = a checksum of the game state every 60 frames, so a desync shows up (net_desync_f) instead of being a mystery ---- */
#define NET_DELAY       10      /* input delay in frames (10 = 167 ms). Lower = snappier but stalls more often on a slow connection */
#define NET_RING        1024
#define NET_SEND_EVERY  3       /* inputs are sent in batches of this many frames (20 messages per second) */
static const char NET_DIG[] = "0123456789abcdefgh";   /* 18 inputs: (sx+1)*6 + (sy+1)*2 + horizontal tie-break; 'x' = no input (this player is paused) */
#define NET_NEUTRAL '9'         /* sx = 0, sy = 0 */
static unsigned char net_in[NPLAYERS][NET_RING];
static int net_have[NPLAYERS];        /* per player: inputs for frames 0 .. net_have-1 have arrived */
static int net_drop_from[NPLAYERS];   /* -1 = still playing, otherwise COM from this frame on */
static char net_obuf[16]; static int net_obuf_n = 0, net_obuf_start = 0;
static unsigned net_hash[NPLAYERS][16]; static int net_hash_f[NPLAYERS][16];
static bool net_match_live(void) { return net_ls_on && state != ST_OVER && state != ST_RESULTS && state != ST_WINNER; }
static void net_ls_arm(void) {   /* the match start message was sent / received: get the input exchange ready */
net_ls_on = true; net_frame = 0; net_obuf_n = 0; net_stall_since = 0; net_desync_f = -1;
Uint32 now = SDL_GetTicks();
for (int s = 0; s < NPLAYERS; s++) { net_have[s] = NET_DELAY; net_drop_from[s] = -1; net_seen[s] = now; for (int r = 0; r < 16; r++) net_hash_f[s][r] = -1; }
memset(net_in, NET_NEUTRAL, sizeof net_in);   /* the first NET_DELAY frames nobody has pressed anything yet */
}
static void net_flush_inputs(void) {   /* send the inputs collected so far (also called while stalled, otherwise two waiting consoles could wait for each other forever) */
if (!net_sess || net_obuf_n == 0) return;
char m[NET_MSG_MAX]; net_obuf[net_obuf_n] = 0;
snprintf(m, sizeof m, "I %d %d %s", net_my_slot, net_obuf_start, net_obuf);
if (q_push(net_sess, true, m)) net_obuf_n = 0;
}
static char net_sample_digit(void) {   /* this console's controller right now (GamePad first), same reading as read_input() */
SDL_GameController *p = get_pad(0);
if (!p || paused) return 'x';
int sx = 0, sy = 0, ax = 0, ay = 0;
if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_LEFT))  sx -= 1;
if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) sx += 1;
if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_UP))    sy -= 1;
if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_DOWN))  sy += 1;
if (!sx && !sy) {
ax = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTX);
ay = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTY);
sx = abs(ax) > STICK_DEADZONE ? (ax < 0 ? -1 : 1) : 0;
sy = abs(ay) > STICK_DEADZONE ? (ay < 0 ? -1 : 1) : 0;
}
return NET_DIG[(sx + 1) * 6 + (sy + 1) * 2 + (abs(ax) >= abs(ay) ? 1 : 0)];
}
static void net_apply_digit(Actor *a, char c) {
if (c == 'x') return;
const char *q = strchr(NET_DIG, c);
int v = q ? (int)(q - NET_DIG) : 99;
if (c == 0 || v > 17) return;
int h = v % 2, sy = (v / 2) % 3 - 1, sx = v / 6 - 1;
apply_input(a, sx, sy, h ? 1 : 0, h ? 0 : 1);   /* ax / ay are only used for the "horizontal or vertical" tie-break */
}
static unsigned net_state_hash(void) {
unsigned h = 2166136261u;
#define NH(v) h = (h ^ (unsigned)(v)) * 16777619u
NH(pac.x); NH(pac.y); NH(pac.dx); NH(pac.dy); NH(pellets_left); NH(fright_timer); NH(state); NH(pac_player);
for (int i = 0; i < NGHOSTS; i++) { NH(ghosts[i].a.x); NH(ghosts[i].a.y); NH(ghosts[i].eaten); NH(ghosts[i].scared); NH(ghosts[i].in_house); }
for (int p = 0; p < NPLAYERS; p++) NH(score[p]);
#undef NH
return h;
}
static void net_hash_note(int slot, int f, unsigned h) {
int r = (f / 60) & 15;
net_hash[slot][r] = h; net_hash_f[slot][r] = f;
for (int s = 0; s < NPLAYERS; s++)
if (s != slot && net_hash_f[s][r] == f && net_hash[s][r] != h && net_desync_f < 0) { net_desync_f = f; SDL_Log("NET: OUT OF SYNC at frame %d (players %d and %d disagree)", f, slot + 1, s + 1); }
}
static bool net_inputs_ready(void) {   /* can the next ST_PLAY step run? (every player that is still in the match must have sent that frame's input) */
if (!net_match || !net_ls_on) return true;
for (int s = 0; s < net_pend_n; s++) {
if (net_drop_from[s] >= 0 && net_frame >= net_drop_from[s]) continue;
if (net_have[s] <= net_frame) return false;
}
return true;
}
static void net_apply_inputs(void) {   /* one ST_PLAY step: this replaces the local read_input() calls of the offline game */
int f = net_frame;
if (net_sess && f % 60 == 0) {
unsigned h = net_state_hash(); net_hash_note(net_my_slot, f, h);
char c[40]; snprintf(c, sizeof c, "C %d %d %08x", net_my_slot, f, h); q_push(net_sess, true, c);
}
{   /* my own controller: read it now, it takes effect NET_DELAY frames from now (on every console, mine included) */
char d = net_sample_digit();
net_in[net_my_slot][(f + NET_DELAY) & (NET_RING - 1)] = (unsigned char)d;
net_have[net_my_slot] = f + NET_DELAY + 1;
if (net_obuf_n == 0) net_obuf_start = f + NET_DELAY;
if (net_obuf_n < (int)sizeof net_obuf - 1) net_obuf[net_obuf_n++] = d;
if (net_obuf_n >= NET_SEND_EVERY) net_flush_inputs();
}
{   /* Pac-Man */
int s = pac_player; bool act = !(net_drop_from[s] >= 0 && f >= net_drop_from[s]);
pac.human = act;
if (act) net_apply_digit(&pac, (char)net_in[s][f & (NET_RING - 1)]); else pac_ai();   /* a player who left is played by the COM AI, on every console from the same frame */
}
for (int i = 0; i < NGHOSTS; i++) {
if (ghosts[i].in_house || ghosts[i].eaten) continue;
int s = ghost_player[i];
bool human = !ghosts[i].neutral && !ghost_is_cpu[i] && s >= 0 && s < net_pend_n && !(net_drop_from[s] >= 0 && f >= net_drop_from[s]);
ghosts[i].a.human = human;
if (human) net_apply_digit(&ghosts[i].a, (char)net_in[s][f & (NET_RING - 1)]);
else ghost_ai(i, ghosts[i].scared);
}
net_frame++;
}
static void net_host_drop(int k) {   /* host: guest k is gone mid-match. From frame F on its player is COM everywhere; F = the number of input frames we got from it (all consoles get those) */
if (!net_sess || k <= 0 || k >= net_pend_n || net_drop_from[k] >= 0) return;
net_drop_from[k] = net_have[k];
char d[32]; snprintf(d, sizeof d, "D %d %d", k, net_drop_from[k]);
q_push(net_sess, true, d);
net_say("A PLAYER LEFT - COM TAKES OVER");
}
/* ---- public room browser ---- */
static void net_browse_start(void) {
net_leave(); net_gen_id(); net_room_n = 0;
if (!net_start_topic(NET_DIR_TOPIC)) { net_say("COULD NOT START NETWORKING"); return; }
net_browsing = true; net_status = NET_CONNECTING; net_is_host = false;
}
static void net_quick_search(void) {   /* one matchmaking pool: look for an open quick room, otherwise open one (see net_poll) */
net_browse_start();
if (!net_sess) { on_page = ON_HOME; return; }
net_quick = true; quick_t = SDL_GetTicks() | 1; on_page = ON_HOST; on_sel = 0;
}
static void net_quick_join(const char *code) {
char c[NET_CODE_LEN + 1]; snprintf(c, sizeof c, "%s", code);
net_join(c); net_quick = true; my_ready = 1; on_page = ON_HOST; on_sel = 0;   /* quick guests are always ready */
}
static void net_gone(const char *msg) {   /* a quick room fell through: search again instead of dumping the player in a menu */
if (net_quick && !net_match) { net_quick_search(); net_say("SEARCHING AGAIN..."); }
else net_fail(msg);
}
static void board_publish(void) {
if (!net_sess || prof.wins + prof.losses == 0) return;
char m[NET_MSG_MAX]; snprintf(m, sizeof m, "\002B %x %s %d %d %d", prof.uid, prof.name, prof.elo, prof.wins, prof.losses);
q_push(net_sess, true, m);
}
static void board_start(void) {
net_leave(); net_gen_id(); board_n = 0;
if (!net_start_topic(BOARD_TOPIC "+")) { net_say("COULD NOT START NETWORKING"); return; }
net_browsing = true; net_status = NET_CONNECTING;
}
static void board_poll(void) {
if (!net_up) { net_up = true; net_status = NET_IN_LOBBY; board_publish(); }
char m[NET_MSG_MAX];
while (net_sess && q_pop(net_sess, false, m)) {
Rank r = { 0 };
if (sscanf(m, "B %x %8s %d %d %d", &r.uid, r.name, &r.elo, &r.wins, &r.losses) == 5 && r.elo >= 100 && r.elo <= 4000) board_put(r);
}
}
static void chat_send(int i) {
Uint32 now = SDL_GetTicks();
if (!net_sess || now < chat_until) return;
if (chat_sent[1] && now - chat_sent[1] < 5000) chat_until = now + 6000;   /* third message within 5 s: longer lock */
else chat_until = now + 1500;
chat_sent[1] = chat_sent[0]; chat_sent[0] = now;
char m[32]; snprintf(m, sizeof m, "Q %s %d", net_myid, i); q_push(net_sess, true, m); ach_stat_add(STAT_CHATS, 1);
}
static bool chat_button(int b) {   /* L / R opens a set of four, then A / B / X / Y sends. true = button used */
if (!net_sess || net_browsing || net_status != NET_IN_LOBBY) return false;
if (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) {
chat_set = b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER; chat_open_t = SDL_GetTicks(); return true;
}
if (chat_set < 0 || SDL_GetTicks() - chat_open_t > 3000) { chat_set = -1; return false; }
int k = b == SDL_CONTROLLER_BUTTON_A ? 0 : b == SDL_CONTROLLER_BUTTON_B ? 1 : b == SDL_CONTROLLER_BUTTON_X ? 2 : b == SDL_CONTROLLER_BUTTON_Y ? 3 : -1;
if (k < 0) return false;
chat_send(chat_pick[chat_set * 4 + k]); chat_set = -1; return true;
}
static void net_announce_now(void) {   /* host of a public room: tell the browsers we exist (repeated every 2 s, rooms vanish from the list after 7 s of silence) */
if (!net_sess || !net_is_host) return;
char m[NET_MSG_MAX]; snprintf(m, sizeof m, NET_DIR_PFX "A %s %d %d %d %d", net_code, net_nids, net_set_maze, net_set_tgt, prof.elo);
q_push(net_sess, true, m);
}
static void net_room_remove(int i) { for (int j = i; j < net_room_n - 1; j++) net_rooms[j] = net_rooms[j + 1]; net_room_n--; }
static void net_poll_browse(Uint32 now) {
if (!net_up) { net_up = true; net_status = NET_IN_LOBBY; if (quick_t) quick_t = now | 1; }   /* listen for a full window after connecting */
char m[NET_MSG_MAX];
while (net_sess && q_pop(net_sess, false, m)) {
char code[16] = ""; int n = 0, mz = 0, tg = 0, el = 1000;
if (m[0] == 'A' && sscanf(m, "A %8s %d %d %d %d", code, &n, &mz, &tg, &el) >= 4 && (int)strlen(code) == NET_CODE_LEN && (int)strspn(code, NET_ALPHA) == NET_CODE_LEN && n >= 1 && n <= NPLAYERS) {
int k = -1;
for (int i = 0; i < net_room_n; i++) if (strcmp(net_rooms[i].code, code) == 0) k = i;
if (k < 0 && net_room_n < NET_MAX_ROOMS) k = net_room_n++;
if (k >= 0) { snprintf(net_rooms[k].code, sizeof net_rooms[k].code, "%s", code); net_rooms[k].n = n; net_rooms[k].maze = (mz >= 0 && mz < NMAZES) ? mz : 0; net_rooms[k].tgt = (tg >= 0 && tg <= 2) ? tg : 0; net_rooms[k].seen = now; net_rooms[k].elo = el; }
} else if (m[0] == 'Z' && sscanf(m, "Z %8s", code) == 1) {
for (int i = net_room_n - 1; i >= 0; i--) if (strcmp(net_rooms[i].code, code) == 0) net_room_remove(i);
}
}
for (int i = net_room_n - 1; i >= 0; i--) if (now - net_rooms[i].seen > 7000) net_room_remove(i);
}
static void net_begin_match(void) {   /* same setup as start_match(), but the settings, the Pac-Man pick and the player slots come from the host */
if (fade_dir != 0) { net_start_t = SDL_GetTicks() + 50; return; }
net_saved_players = player_count;
net_match = true; net_my_slot = net_pend_slot;
net_rules = net_pend_rules; radar_clock = match_clock = 0;
for (int i = 0; i < NPLAYERS; i++) {
    int c = (int)((net_pend_cos >> (8 * i)) & 0xFF);
    net_skin[i] = (c >> 4) <= N_SKINS ? c >> 4 : 0; net_hat[i] = (c & 15) <= N_HATS ? c & 15 : 0;
}
elo_done = false; elo_before = elo_after = prof.elo;
if (net_rated) { int last[NPLAYERS] = { 1, 1, 1, 1 }; last[net_my_slot] = 0; prof.pending = elo_delta(last, net_pend_n, net_my_slot); prof.pend_n = net_pend_n; prof_save(); }
my_ready = 0; chat_set = -1; memset(feed, 0, sizeof feed);
srand(net_pend_seed);
frame = 0; gframe = 0; net_frame = 0;   /* the simulation reads these counters, so every console must start from the same values */
player_count = net_pend_n;
maze_idx = (net_pend_maze >= 0 && net_pend_maze < NMAZES) ? net_pend_maze : 0;
target_idx = (net_pend_tgt >= 0 && net_pend_tgt <= 2) ? net_pend_tgt : 0;
int k = 1;
for (int p = 0; p < NPLAYERS; p++) pad_of_player[p] = (p == net_my_slot) ? 0 : k++;   /* this console's own controller (GamePad first) belongs to my slot; every other slot is remote */
memset(score, 0, sizeof score);
pac_player = (net_pend_pac >= 0 && net_pend_pac < net_pend_n) ? net_pend_pac : 0;
score[pac_player] = 1600;
solo_respawn_pending = false; solo_lost = false; solo_lives = SOLO_LIVES; solo_level = 1; solo_next_1up = SOLO_1UP_EVERY; solo_clear_t = 0; solo_go_pending = false;
for (int i = 0; i < NGHOSTS; i++) { ghost_player[i] = -1; ghost_is_cpu[i] = true; }
int g = 0;
for (int p = 0; p < net_pend_n && g < NGHOSTS; p++) { if (p == pac_player) continue; ghost_player[g] = p; ghost_is_cpu[g] = false; g++; }
winner = 0; fruit_count = 0; gulp_voice_t = 0; load_maze(maze_idx); reset_pellets(); reset_actors();
stage_music_load(maze_idx);
role_begin();
trigger_transition(ST_ROLE);
}
static void net_start_match(void) {   /* host only: START MATCH was pressed */
if (!net_sess || !net_is_host || net_start_t || net_nids < 2) return;
unsigned sd = (((unsigned)SDL_GetTicks() * 2654435761u) ^ (unsigned)rand()) & 0x7FFFFFFFu;
net_pend_seed = sd; net_pend_maze = net_set_maze; net_pend_tgt = net_set_tgt; net_pend_n = net_nids;
net_pend_pac = (int)((sd >> 8) % (unsigned)net_nids);
net_pend_slot = net_find(net_myid); if (net_pend_slot < 0) net_pend_slot = 0;
net_rated = net_public;
net_pend_rules = net_public ? 0 : net_set_rules;   /* ranked quick play always uses the standard rules */
net_pend_cos = 0;
for (int i = 0; i < net_nids; i++) {
    PInfo *p = pinfo_get(net_ids[i]);
    int sk = i == net_pend_slot ? cos_skin[0] : p ? p->skin : 0, ht = i == net_pend_slot ? cos_hat[0] : p ? p->hat : 0;
    net_pend_cos |= (unsigned)((sk << 4) | ht) << (8 * i);
}
for (int i = 0; i < net_nids; i++) { PInfo *p = pinfo_get(net_ids[i]); match_elo[i] = i == net_pend_slot ? prof.elo : p ? p->elo : 1000; }
int n = snprintf(net_s_msg, sizeof net_s_msg, "S %u %d %d %d ", sd, net_pend_maze, net_pend_tgt, net_pend_pac);
for (int i = 0; i < net_nids && n < (int)sizeof net_s_msg - 10; i++) n += snprintf(net_s_msg + n, sizeof net_s_msg - (size_t)n, "%s%s", i ? "," : "", net_ids[i]);
snprintf(net_s_msg + n, sizeof net_s_msg - (size_t)n, " %d %x %x", net_rated ? 1 : 0, (unsigned)net_pend_rules, net_pend_cos);
q_push(net_sess, true, net_s_msg);
net_s_left = 2; net_s_last = SDL_GetTicks();
net_start_t = SDL_GetTicks() + 800;
net_ls_arm();
if (net_public) { char z[32]; snprintf(z, sizeof z, NET_DIR_PFX "Z %s", net_code); q_push(net_sess, true, z); }   /* a running match is not joinable: off the public list */
net_say("STARTING THE MATCH...");
}
static void net_poll(void) {   /* 60 Hz */
if (net_abort_msg && prof.pending) { prof.pending = 0; prof_save(); }   /* match abandoned: no rating change */
if (net_match && !elo_done && state == ST_RESULTS) {
elo_done = true;
ach_stat_add(STAT_ONLINE, 1); ach_stat_add(STAT_MATCHES, 1); if (net_my_slot == winner) { ach_stat_add(STAT_ONLINE_WINS, 1); ach_stat_add(STAT_WINS, 1); }
int place = 1;
for (int i = 0; i < net_pend_n; i++) if (i != net_my_slot && (i == winner || (net_my_slot != winner && (net_drop_from[i] < 0 && score[i] > score[net_my_slot])))) place++;
if (net_rated) {
int pts[NPLAYERS];
for (int i = 0; i < net_pend_n; i++) pts[i] = net_drop_from[i] >= 0 ? -1 : i == winner ? 1000000 : score[i];
elo_add(elo_delta(pts, net_pend_n, net_my_slot)); elo_after = prof.elo;
if (net_my_slot == winner) prof.wins++; else prof.losses++;
prof.pending = 0;
}
hist_add(place, net_pend_n, net_rated, net_rated ? elo_after - elo_before : 0, score[net_my_slot]); prof_save();
if (net_rated) board_publish();
}
if (net_abort_msg && net_match && state != ST_ONLINE && fade_dir == 0 && net_in_play_phase()) { stop_all_sfx(); stage_music_stop(); trigger_transition(ST_ONLINE); }   /* the match can't go on: back to the ONLINE screen */
if (!net_sess) return;
Uint32 now = SDL_GetTicks();
int st; const char *err;
SDL_LockMutex(net_sess->mx); st = net_sess->state; err = net_sess->err; SDL_UnlockMutex(net_sess->mx);
if (st < 0 || (st == 0 && now - net_t_start > 15000)) {
const char *e = st < 0 ? (err ? err : "CONNECTION FAILED") : "THE SERVER IS NOT RESPONDING";
if (net_browsing) { net_stop(); net_browsing = false; net_status = NET_FAILED; net_say(e); if (on_page == ON_HOST) { on_page = ON_HOME; on_sel = 0; net_quick = false; } } else net_fail(e);
return;
}
if (st == 0) return;
if (net_browsing && on_page == ON_RECORDS) { board_poll(); return; }
if (net_browsing) {
net_poll_browse(now);
if (quick_t && (Sint32)(now - quick_t) > 3500) {   /* join the open room closest to my rating, otherwise open one */
quick_t = 0; int best = -1;
for (int i = 0; i < net_room_n; i++) if (net_rooms[i].n < NPLAYERS && (best < 0 || abs(net_rooms[i].elo - prof.elo) < abs(net_rooms[best].elo - prof.elo))) best = i;
if (best >= 0) net_quick_join(net_rooms[best].code);
else {
net_sub_dir = true;
if (net_host()) { net_quick = true; net_public = true; net_set_maze = rand() % maze_count(); net_set_tgt = 1; on_page = ON_HOST; on_sel = 0; }
else { net_sub_dir = false; on_page = ON_HOME; }
}
}
return;
}
if (!net_up) {   /* connected + subscribed just now */
net_up = true; net_t_hb = now - 1000; net_t_join = now; net_t_roster = now; net_seen[0] = now;
if (net_is_host) { net_status = NET_IN_LOBBY; net_t_ann = now - 2000; if (!net_quick) net_say("ROOM OPEN - SHARE THE CODE"); }
}
char m[NET_MSG_MAX];
while (net_sess && q_pop(net_sess, false, m)) {
char id[16] = "", host[16] = "", list[64] = ""; int rm = -1, rt = -1, cs = -1; unsigned ru = 0;
if (m[0] == 'A') {   /* only a quick host hears these: if it is alone and another room is gathering, move there (two lone hosts: the lower code wins) */
char code[16] = ""; int n = 0;
if (net_quick && net_is_host && net_nids == 1 && !net_ls_on && !net_start_t && sscanf(m, "A %8s %d", code, &n) == 2 && (int)strlen(code) == NET_CODE_LEN && (int)strspn(code, NET_ALPHA) == NET_CODE_LEN
    && n >= 1 && n < NPLAYERS && strcmp(code, net_code) != 0 && (n > 1 || strcmp(code, net_code) < 0)) { net_quick_join(code); return; }
continue;
}
if (m[0] == 'N') { char nm[16] = ""; int e = 0, rd = 0, sk = 0, ht = 0; if (sscanf(m, "N %8s %8s %d %d %d %d", id, nm, &e, &rd, &sk, &ht) >= 4 && strcmp(id, net_myid)) { pinfo_put(id, nm, e, rd); PInfo *p = pinfo_get(id); if (p) { p->skin = sk >= 0 && sk <= N_SKINS ? sk : 0; p->hat = ht >= 0 && ht <= N_HATS ? ht : 0; } } continue; }
if (m[0] == 'Q') { int c = -1; if (sscanf(m, "Q %8s %d", id, &c) == 2 && c >= 0 && c < CHAT_N) { int k = net_find(id); PInfo *p = pinfo_get(id); if (k >= 0 && p && now - chat_from[k] > 1000) { chat_from[k] = now; feed_add(p->name, CHAT[c]); } } continue; }
if (m[0] == 'J' && sscanf(m, "J %8s", id) == 1) {
if (net_is_host && strcmp(id, net_myid) != 0) {
int k = net_find(id);
if (k >= 0) net_seen[k] = now;
else if (net_match || net_start_t || net_ls_on) { char f[24]; snprintf(f, sizeof f, "F %s", id); q_push(net_sess, true, f); }   /* the match already started: no late joiners */
else if (net_nids < NPLAYERS) { strcpy(net_ids[net_nids], id); net_seen[net_nids] = now; net_nids++; net_apply_roster(); net_send_roster(); net_t_hb = now; net_t_ann = now - 2000; net_say("A PLAYER JOINED"); }
else { char f[24]; snprintf(f, sizeof f, "F %s", id); q_push(net_sess, true, f); }
}
} else if (m[0] == 'P' && sscanf(m, "P %8s", id) == 1) {
if (net_is_host) { int k = net_find(id); if (k > 0) net_seen[k] = now; }
} else if (m[0] == 'L' && sscanf(m, "L %8s", id) == 1) {
if (net_is_host) {
int k = net_find(id);
if (k > 0 && net_ls_on) { if (net_match_live()) net_host_drop(k); }   /* mid-match: the seat stays, its player becomes COM */
else if (k > 0) { net_remove(k); net_apply_roster(); net_send_roster(); net_t_hb = now; net_t_ann = now - 2000; net_say("A PLAYER LEFT"); }
}
} else if (m[0] == 'F' && sscanf(m, "F %8s", id) == 1) {
if (!net_is_host && strcmp(id, net_myid) == 0) { net_gone("THE ROOM IS FULL"); return; }
} else if (m[0] == 'X') {
if (!net_is_host) { net_gone(net_ls_on ? "THE HOST LEFT THE MATCH" : "THE HOST CLOSED THE ROOM"); return; }
} else if (m[0] == 'I') {   /* a player's inputs */
int s = -1, f0 = 0; char dg[40] = "";
if (net_ls_on && sscanf(m, "I %d %d %39s", &s, &f0, dg) == 3 && s >= 0 && s < net_pend_n && s != net_my_slot) {
if (net_is_host) net_seen[s] = now;
for (int i = 0; dg[i]; i++) { int fr = f0 + i; if (fr < net_have[s]) continue; if (fr != net_have[s]) break; net_in[s][fr & (NET_RING - 1)] = (unsigned char)dg[i]; net_have[s]++; }
}
} else if (m[0] == 'D') {   /* host: this player is COM from that frame on */
int s = -1, f0 = 0;
if (net_ls_on && !net_is_host && sscanf(m, "D %d %d", &s, &f0) == 2 && s >= 0 && s < net_pend_n && f0 >= 0) {
if (s == net_my_slot) { net_fail("YOU WERE DISCONNECTED FROM THE MATCH"); return; }
if (net_drop_from[s] < 0) net_drop_from[s] = f0;
}
} else if (m[0] == 'C') {   /* a checksum of someone's game state (desync detector) */
int s = -1, f0 = 0; unsigned h = 0;
if (net_ls_on && sscanf(m, "C %d %d %x", &s, &f0, &h) == 3 && s >= 0 && s < net_pend_n && s != net_my_slot) net_hash_note(s, f0, h);
} else if (m[0] == 'S') {   /* host: match starts. guests: remember the settings and count down */
unsigned sd = 0; int mz = 0, tg = 0, pc = 0, rated = 0; char ls[64] = ""; unsigned rl = 0, co = 0;
if (!net_is_host && !net_match && !net_start_t && net_status == NET_IN_LOBBY && sscanf(m, "S %u %d %d %d %63s %d %x %x", &sd, &mz, &tg, &pc, ls, &rated, &rl, &co) >= 8) {
int slot = -1, cnt = 0;
for (char *p = ls; *p && cnt < NPLAYERS; ) { int len = 0; while (p[len] && p[len] != ',') len++; if (len == 8) { char pid[9]; snprintf(pid, sizeof pid, "%.8s", p); PInfo *pi = pinfo_get(pid); match_elo[cnt] = pi ? pi->elo : 1000; if (strcmp(pid, net_myid) == 0) { slot = cnt; match_elo[cnt] = prof.elo; } cnt++; } p += len; if (*p == ',') p++; }
if (slot >= 0 && cnt >= 2) { net_pend_seed = sd; net_pend_maze = mz; net_pend_tgt = tg; net_pend_pac = pc; net_pend_n = cnt; net_pend_slot = slot; net_rated = rated != 0; net_pend_rules = (int)(rl & 0x30E); net_pend_cos = co; net_start_t = now + 800; net_ls_arm(); net_say("MATCH STARTING!"); }
}
} else if (m[0] == 'R' && sscanf(m, "R %8s %63s %d %d %d %x", host, list, &rm, &rt, &cs, &ru) >= 2) {
if (net_is_host) continue;
if (net_match || net_ls_on) { net_t_roster = now; continue; }   /* mid-match the roster only proves the host is alive */
char tmp[NPLAYERS][9]; int cnt = 0; bool mine = false;
memset(tmp, 0, sizeof tmp);
for (char *p = list; *p && cnt < NPLAYERS; ) {
int len = 0; while (p[len] && p[len] != ',') len++;
if (len == 8) { memcpy(tmp[cnt], p, 8); if (strcmp(tmp[cnt], net_myid) == 0) mine = true; cnt++; }
p += len; if (*p == ',') p++;
}
if (mine) {
memcpy(net_ids, tmp, sizeof net_ids); net_nids = cnt; net_apply_roster(); net_t_roster = now;
if (rm >= 0 && rm < NMAZES) net_set_maze = rm;
if (rt >= 0 && rt <= 2) net_set_tgt = rt;
net_set_rules = (int)(ru & 0x30E);
net_count_end = cs >= 0 ? now + (Uint32)cs * 1000u : 0;
if (net_joining) { net_joining = false; net_status = NET_IN_LOBBY; on_page = ON_HOST; on_sel = 0; net_say(net_quick ? "MATCH FOUND!" : "JOINED THE ROOM"); }
} else if (!net_joining) { net_gone("YOU WERE REMOVED FROM THE ROOM"); return; }
}
}
if (!net_sess) return;
{ static Uint32 t_n = 0; if (now - t_n >= 1000) { char pm[64]; snprintf(pm, sizeof pm, "N %s %s %d %d %d %d", net_myid, prof.name, prof.elo, my_ready, cos_skin[0], cos_hat[0]); q_push(net_sess, true, pm); pinfo_put(net_myid, prof.name, prof.elo, my_ready); t_n = now; } }
if (net_start_t) {   /* match start countdown (host resends the S message twice more) */
if (net_is_host && net_s_left > 0 && now - net_s_last >= 300) { q_push(net_sess, true, net_s_msg); net_s_left--; net_s_last = now; }
if (now >= net_start_t) { net_start_t = 0; net_begin_match(); return; }
}
if (net_is_host && net_quick && !net_ls_on && !net_start_t && !net_match && state == ST_ONLINE && fade_dir == 0) {   /* quick play starts by itself */
if (net_nids >= 2 && all_ready()) {
net_unready_t = 0;
if (!net_count_end) net_count_end = now + 15000;
if (net_nids == NPLAYERS && net_count_end > now + 4000) net_count_end = now + 4000;
if (now >= net_count_end) { net_count_end = 0; net_start_match(); }
} else {
net_count_end = 0;
if (net_nids < 2) net_unready_t = 0;
else if (!net_unready_t) net_unready_t = now;
else if (now - net_unready_t > 20000) {   /* somebody never came back from the results screen: free the seat */
for (int k = net_nids - 1; k >= 1; k--) { PInfo *p = pinfo_get(net_ids[k]); if (!p || !p->ready) net_remove(k); }
net_apply_roster(); net_send_roster(); net_unready_t = 0;
}
}
}
if (net_is_host) {
if (now - net_t_hb >= 1000) { net_send_roster(); net_t_hb = now; }
if (net_public && !net_ls_on && !net_start_t && net_status == NET_IN_LOBBY && now - net_t_ann >= 2000) { net_announce_now(); net_t_ann = now; }
if (net_ls_on) { if (net_match_live()) for (int k = 1; k < net_pend_n; k++) if (now - net_seen[k] > 5000) net_host_drop(k); }   /* silent for 5 s mid-match: COM takes over */
else for (int k = net_nids - 1; k >= 1; k--) if (now - net_seen[k] > 6000) { net_remove(k); net_apply_roster(); net_send_roster(); net_t_ann = now - 2000; net_say("A PLAYER TIMED OUT"); }
} else if (net_joining) {
if (now - net_t_hb >= 1000) { char j[24]; snprintf(j, sizeof j, "J %s", net_myid); q_push(net_sess, true, j); net_t_hb = now; }
if (now - net_t_join > 8000) net_gone("ROOM NOT FOUND - CHECK THE CODE");
} else {
if (now - net_t_hb >= 1000) { char p[24]; snprintf(p, sizeof p, "P %s", net_myid); q_push(net_sess, true, p); net_t_hb = now; }
if (now - net_t_roster > 6000) net_gone("LOST CONTACT WITH THE HOST");
}
}
#else
/* ---- offline UI preview (NET_ENABLED 0): a fake lobby so the screens can be tried without any network ---- */
static void net_leave(void) {
memset(net_slots, 0, sizeof net_slots); net_status = NET_IDLE; net_is_host = false; net_code[0] = 0; net_quick = false;
}
static bool net_host(void) {
for (int i = 0; i < NET_CODE_LEN; i++) net_code[i] = NET_ALPHA[rand() % NET_ALPHA_N];
net_code[NET_CODE_LEN] = 0;
memset(net_slots, 0, sizeof net_slots);
net_slots[0].used = true; net_slots[0].me = true; strcpy(net_slots[0].name, "YOU");
net_status = NET_IN_LOBBY; net_is_host = true;
net_say("PREVIEW ONLY - NO ONLINE SERVER YET");
return true;
}
static bool net_join(const char *code) {
(void)code; net_status = NET_FAILED;
net_say("PREVIEW ONLY - CANNOT JOIN");
return false;
}
static void net_start_match(void) { }
static void net_poll(void) { }
static bool net_inputs_ready(void) { return true; }
static void net_apply_inputs(void) { }
static void net_flush_inputs(void) { }
static void net_quick_search(void) { net_say("PREVIEW ONLY - NO ONLINE SERVER"); }
static void board_start(void) { board_n = 0; }
static bool chat_button(int b) { (void)b; return false; }
#endif
static void net_match_end(void) {   /* back at the main menu: leave the room and give the local player count back */
if (!net_match) return;
prof_forfeit();   /* quit a ranked match */
net_match = false; net_leave(); player_count = net_saved_players;
}
/* ---- Wii U software keyboard (devkitPro SDL2 shows nn::swkbd on the GamePad for SDL_StartTextInput) ---- */
enum { KB_NONE, KB_CODE, KB_NAME };
static int kb_mode = KB_NONE;
static char kb_text[64];
static Uint32 kb_open_t = 0, kb_closed_t = 0;

static void kb_close(void) {
    if (kb_mode == KB_NONE) return;
    kb_mode = KB_NONE; kb_closed_t = SDL_GetTicks();
    SDL_StopTextInput();
}

static void kb_open(int mode) {
#ifdef __WIIU__
    kb_mode = mode; kb_text[0] = 0; kb_open_t = SDL_GetTicks();
    SDL_WiiUSetSWKBDHintText(mode == KB_CODE ? "4-letter room code" : "Your name (8 characters)");
    SDL_WiiUSetSWKBDInitialText(mode == KB_NAME && strcmp(prof.name, "PLAYER") ? prof.name : "");
    SDL_WiiUSetSWKBDHighlightInitialText(SDL_TRUE);
    SDL_WiiUSetSWKBDShowWordSuggestions(SDL_FALSE);
    SDL_WiiUSetSWKBDOKLabel(mode == KB_CODE ? "Join" : "Save");
    SDL_StartTextInput();
#else
    (void)mode; net_say("THE KEYBOARD NEEDS A WII U");
#endif
}

static void online_join_code(const char *typed) {
    char code[NET_CODE_LEN + 1]; int n = 0; bool bad = false;
    for (const char *p = typed; *p; p++) {
        char c = *p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p;
        if (c == ' ') continue;
        if (!strchr(NET_ALPHA, c) || n >= NET_CODE_LEN) { bad = true; break; }
        code[n++] = c;
    }
    code[n] = 0;
    if (bad || n != NET_CODE_LEN) { play_sfx_named(SFX_UI_BACK); net_say("CODES ARE 4 CHARACTERS - NO O, I, 0 OR 1"); return; }
    play_sfx_named(SFX_UI_SELECT);
    net_join(code);   /* the lobby opens from net_poll() once the host answers */
}

static void online_set_name(const char *typed) {   /* names travel as one word: A-Z, 0-9 and _ for spaces */
    char out[NAME_LEN + 1]; int n = 0;
    for (const char *p = typed; *p && n < NAME_LEN; p++) {
        char c = *p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p;
        if (c == ' ') c = '_';
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) continue;
        if (c == '_' && n == 0) continue;
        out[n++] = c;
    }
    while (n > 0 && out[n - 1] == '_') n--;
    out[n] = 0;
    if (!n) return;
    snprintf(prof.name, sizeof prof.name, "%s", out);
    prof_save(); play_sfx_named(SFX_UI_SELECT); net_say("NAME SAVED");
}

/* true = the event belonged to the keyboard and the game must not see it */
static bool kb_event(const SDL_Event *e) {
    bool pad = e->type == SDL_CONTROLLERBUTTONDOWN || e->type == SDL_CONTROLLERAXISMOTION;
    if (kb_mode == KB_NONE) return pad && kb_closed_t && SDL_GetTicks() - kb_closed_t < 300;   /* the button that closed it */
    if (e->type == SDL_TEXTINPUT) {
        size_t n = strlen(kb_text);
        snprintf(kb_text + n, sizeof kb_text - n, "%s", e->text.text);
        return true;
    }
#ifdef __WIIU__
    if (e->type == SDL_SYSWMEVENT && e->syswm.msg && e->syswm.msg->subsystem == SDL_SYSWM_WIIU) {
        unsigned ev = e->syswm.msg->msg.wiiu.event;
        if (ev == SDL_WIIU_SYSWM_SWKBD_OK_START_EVENT) kb_text[0] = 0;
        else if (ev == SDL_WIIU_SYSWM_SWKBD_OK_FINISH_EVENT) {
            int mode = kb_mode; kb_close();
            if (mode == KB_CODE) online_join_code(kb_text); else online_set_name(kb_text);
        } else if (ev == SDL_WIIU_SYSWM_SWKBD_CANCEL_EVENT) kb_close();
        return true;
    }
#endif
    return pad;
}

/* ---- online menu logic ---- */
static float on_blend[8];   /* eased highlight of the buttons on the current page */

static void online_tick(void) {
    for (int i = 0; i < 8; i++) {
        float d = (i == on_sel ? 1.0f : 0.0f) - on_blend[i];
        on_blend[i] += d > 0.22f ? 0.22f : d < -0.22f ? -0.22f : d;
    }
    /* safety net: the keyboard vanished without telling us (HOME menu etc.) */
    if (kb_mode != KB_NONE && SDL_GetTicks() - kb_open_t > 3000 && !SDL_IsScreenKeyboardShown(SDL_GetKeyboardFocus())) kb_close();
}

static void online_goto(int page, int sel) {
    on_page = page; on_sel = sel; chat_picking = false;
    for (int i = 0; i < 8; i++) on_blend[i] = i == sel ? 1.0f : 0.0f;
}

static void online_enter(void) {
    chat_set = -1; kb_close(); quick_t = 0;
    if (net_rematch) {   /* keep the room and go back to its lobby */
        net_rematch = false;
        if (net_sess && net_status == NET_IN_LOBBY) {
            net_match = false; net_ls_on = false; net_start_t = 0; player_count = net_saved_players;
            my_ready = net_quick && !net_is_host ? 1 : 0;
            for (int i = 0; i < 16; i++) pinfo[i].ready = 0;
            for (int i = 0; i < NPLAYERS; i++) net_seen[i] = SDL_GetTicks();
            net_t_roster = SDL_GetTicks(); net_t_ann = 0; net_count_end = 0; net_unready_t = 0; paused = false;
            if (net_quick && net_is_host) net_set_maze = rand() % maze_count();
            online_goto(ON_HOST, 0);
            net_say(net_quick ? "NEXT MATCH" : "REMATCH LOBBY");
            return;
        }
    }
    net_match_end();   /* back from an abandoned match: give the local player count back and drop the room */
    net_leave(); net_msg = ""; online_goto(ON_HOME, 0);
    paused = false; pause_want = false; pause_leaving = false; pause_t = 0.0f; pause_audio = 0;
    if (net_abort_msg) { net_say(net_abort_msg); net_abort_msg = NULL; }   /* why the match ended */
}

static void online_step(int dx, int dy) {
    int before = on_sel, before_slot = chat_slot, before_choice = chat_choice, before_tab = rec_tab;
    if (on_page == ON_HOME) {   /* big QUICK PLAY card on the left, three buttons stacked on the right */
        if (dx < 0) on_sel = 0;
        else if (dx > 0 && on_sel == 0) on_sel = 1;
        else if (dy && on_sel > 0) { on_sel += dy; if (on_sel < 1) on_sel = 1; if (on_sel > 3) on_sel = 3; }
    } else if (on_page == ON_FRIENDS) {
        if (dx) on_sel = dx > 0 ? 1 : 0;
    } else if (on_page == ON_SETTINGS) {
        if (dy) on_sel = dy > 0 ? 1 : 0;
    } else if (on_page == ON_RECORDS) {
        if (dx) rec_tab = dx > 0 ? 1 : 0;
    } else if (on_page == ON_CHAT) {
        if (chat_picking) {   /* 24 messages in three columns of 8 */
            int n = chat_choice + dy + dx * 8;
            if (n >= 0 && n < CHAT_N) chat_choice = n;
        } else {   /* 8 slots: L column and R column of 4 */
            int col = chat_slot / 4, row = chat_slot % 4;
            if (dx) col = dx > 0 ? 1 : 0;
            row += dy; if (row < 0) row = 0; if (row > 3) row = 3;
            chat_slot = col * 4 + row;
        }
    }
    if (on_sel != before || chat_slot != before_slot || chat_choice != before_choice || rec_tab != before_tab) play_sfx_named(SFX_UI_SCROLL);
}
static void online_nav(int dy)  { online_step(0, dy); }   /* up / down */
static void online_move(int dx) { online_step(dx, 0); }   /* left / right */

static void online_back(void) {
    if (net_start_t) return;   /* the match is about to start */
    play_sfx_named(SFX_UI_BACK);
    if (on_page == ON_HOME) { trigger_transition(ST_MENU); return; }
    if (on_page == ON_CHAT) {
        if (chat_picking) chat_picking = false; else online_goto(ON_SETTINGS, 1);
        return;
    }
    if (on_page == ON_FRIENDS) {
        if (net_status == NET_CONNECTING) { net_leave(); net_msg = ""; return; }   /* cancel joining */
        net_leave(); net_msg = ""; online_goto(ON_HOME, 1);
        return;
    }
    if (on_page == ON_HOST) {
        bool quick = net_quick;
        net_leave(); net_msg = ""; online_goto(quick ? ON_HOME : ON_FRIENDS, 0);
        return;
    }
    int sel = on_page == ON_RECORDS ? 2 : 3;
    net_leave(); net_msg = ""; online_goto(ON_HOME, sel);
}

static void online_confirm(void) {
    if (on_page == ON_HOME) {
        play_sfx_named(SFX_UI_SELECT); net_msg = "";
        if (on_sel == 0) { online_goto(ON_HOST, 0); net_quick_search(); }
        else if (on_sel == 1) online_goto(ON_FRIENDS, 0);
        else if (on_sel == 2) { rec_tab = 0; online_goto(ON_RECORDS, 0); board_start(); }
        else online_goto(ON_SETTINGS, 0);
    } else if (on_page == ON_FRIENDS) {
        if (net_status == NET_CONNECTING) return;
        if (on_sel == 0) { play_sfx_named(SFX_UI_SELECT); if (net_host()) online_goto(ON_HOST, 0); }
        else { play_sfx_named(SFX_UI_SELECT); kb_open(KB_CODE); }
    } else if (on_page == ON_SETTINGS) {
        play_sfx_named(SFX_UI_SELECT);
        if (on_sel == 0) kb_open(KB_NAME);
        else { chat_slot = 0; online_goto(ON_CHAT, 1); }
    } else if (on_page == ON_CHAT) {
        play_sfx_named(SFX_UI_SELECT);
        if (!chat_picking) { chat_picking = true; chat_choice = chat_pick[chat_slot]; }
        else if (!chat_owned(chat_choice)) { play_sfx_named(SFX_UI_BACK); net_say("LOCKED - EARN IT WITH AN ACHIEVEMENT"); }
        else { chat_pick[chat_slot] = chat_choice; chat_picking = false; settings_save(); }
    } else if (on_page == ON_HOST) {
        if (net_quick) return;   /* quick play needs no buttons */
        if (!net_is_host) { my_ready = !my_ready; play_sfx_named(SFX_UI_SELECT); }
        else if (net_player_count() < 2) { play_sfx_named(SFX_UI_BACK); net_say("NEED AT LEAST 2 PLAYERS"); }
        else if (!all_ready()) { play_sfx_named(SFX_UI_BACK); net_say("WAITING FOR EVERYONE TO BE READY"); }
        else if (!NET_ENABLED) { play_sfx_named(SFX_UI_BACK); net_say("PREVIEW ONLY - CANNOT START AN ONLINE MATCH YET"); }
        else { play_sfx_named(SFX_UI_SELECT); net_start_match(); }
    }
}

static void online_button(int b) {
    if (b == SDL_CONTROLLER_BUTTON_DPAD_UP)    online_nav(-1);
    if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN)  online_nav(+1);
    if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT)  online_move(-1);
    if (b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) online_move(+1);
    if (on_page == ON_HOST && chat_button(b)) return;
    if (b == SDL_CONTROLLER_BUTTON_A) online_confirm();
    if (b == SDL_CONTROLLER_BUTTON_B) online_back();
#if NET_ENABLED
    if (on_page == ON_HOST && !net_quick && net_is_host && net_status == NET_IN_LOBBY && !net_start_t) {   /* friend rooms: X = stage, Y = score */
        if (b == SDL_CONTROLLER_BUTTON_X) { net_set_maze = (net_set_maze + 1) % maze_count(); net_t_hb = 0; play_sfx_named(SFX_UI_SCROLL); }
        if (b == SDL_CONTROLLER_BUTTON_Y) { net_set_tgt = (net_set_tgt + 1) % 3; net_t_hb = 0; play_sfx_named(SFX_UI_SCROLL); }
        if (b == SDL_CONTROLLER_BUTTON_BACK) {   /* MINUS = house rules */
            static const int P[6] = { 0, 0x00E, 0x10E, 0x20E, 0x100, 0x200 };
            int k = 0; while (k < 5 && P[k] != net_set_rules) k++;
            net_set_rules = P[(k + 1) % 6]; net_t_hb = 0; play_sfx_named(SFX_UI_SCROLL);
        }
    }
#endif
}

/* ================= UPDATER =================
   On launch a worker thread downloads UPD_INFO_URL (a tiny text file in the GitHub repo, see update.txt) and compares its version with APP_VERSION.
   If the repo has a newer one: a popup with the (scrollable) changelog opens on the title screen, A downloads the new .wuhb, and ONLINE stays locked
   until the game has been updated. Press Y on the title screen to reopen the popup at any time. Needs libcurl (HAVE_CURL, set by CMake). */
#define APP_VERSION   "0.2.1"
#define UPD_INFO_URL  "https://raw.githubusercontent.com/blueshellmods/Pac-Man-Vs.-Unofficial-Wii-U-Rewrite/main/update.txt"
#define UPD_URL_PREFIX "https://github.com/blueshellmods/"   /* the download link in update.txt has to start with this, anything else is ignored */
#define UPD_APPS_DIR  "fs:/vol/external01/wiiu/apps/"
#define UPD_TMP_FILE  UPD_APPS_DIR "PacManVsTest/update.tmp"
#define UPD_DEST_FILE UPD_APPS_DIR "PacManVsTest.wuhb"                    /* where the installed game normally lives */
#define UPD_ALT_FILE  UPD_APPS_DIR "PacManVsTest/PacManVsTest_new.wuhb"   /* used when the installed file can't be replaced while it runs */
#define UPD_CA_FILE   "fs:/vol/content/cacert.pem"                        /* optional: if this file is shipped, HTTPS is fully verified */
enum { UPD_IDLE, UPD_CHECKING, UPD_UPTODATE, UPD_AVAILABLE, UPD_FAILED, UPD_DOWNLOADING, UPD_DONE, UPD_DL_FAILED };
#define UPD_MAX_LINES 200
#define UPD_LH 34
static SDL_atomic_t upd_st, upd_pct;
static char upd_latest[24] = "", upd_url[320] = "", upd_log[4096] = "", upd_err[96] = "", upd_where[200] = "";
typedef struct { char t[110]; char kind; } UpdLine;   /* kind: 0 normal, 1 heading (yellow) */
static UpdLine upd_lines[UPD_MAX_LINES];
static int   upd_nlines = 0;
static bool  upd_open = false, upd_auto_done = false;
static float upd_open_t = 0.0f, upd_scroll = 0.0f;
static const char *upd_note = NULL;
#define UPD_PANEL_W 900
#define UPD_PANEL_H 570
#define UPD_BODY_H  (UPD_PANEL_H - 112 - 92)

static int upd_ver_cmp(const char *a, const char *b) {   /* >0 when a is newer than b ("0.2.1" > "0.2.0", leading v ignored) */
    for (int i = 0; i < 4; i++) {
        while (*a && (*a < '0' || *a > '9') && *a != '.') a++;
        while (*b && (*b < '0' || *b > '9') && *b != '.') b++;
        long x = 0, y = 0;
        if (*a >= '0' && *a <= '9') x = strtol(a, (char **)&a, 10);
        if (*b >= '0' && *b <= '9') y = strtol(b, (char **)&b, 10);
        if (x != y) return x > y ? 1 : -1;
        if (*a == '.') a++;
        if (*b == '.') b++;
    }
    return 0;
}
static bool upd_blocks_online(void) {   /* a newer version exists (or was downloaded but not started yet): no online play */
    int s = SDL_AtomicGet(&upd_st);
    return s == UPD_AVAILABLE || s == UPD_DOWNLOADING || s == UPD_DL_FAILED || s == UPD_DONE;
}
static void upd_build_lines(void) {   /* word-wrap the changelog to the popup width. "# Title" lines are headings, "- item" lines get a hanging indent */
    const float f = 24.0f / FONT_CAP, maxw = (float)(UPD_PANEL_W - 68 - 26 - 44);
    upd_nlines = 0;
    const char *p = upd_log;
    while (*p && upd_nlines < UPD_MAX_LINES) {
        char src[400]; int n = 0;
        while (*p && *p != '\n' && n < (int)sizeof src - 1) { if (*p != '\r') src[n++] = *p; p++; }
        src[n] = 0; if (*p == '\n') p++;
        char kind = 0; const char *s = src;
        if (s[0] == '#') { kind = 1; s++; while (*s == '#' || *s == ' ') s++; }
        if (!*s) { upd_lines[upd_nlines].t[0] = 0; upd_lines[upd_nlines++].kind = 0; continue; }
        bool bullet = (s[0] == '-' || s[0] == '*') && s[1] == ' ';
        char cur[110] = ""; bool first = true;
        const char *w = s;
        while (*w && upd_nlines < UPD_MAX_LINES) {
            char word[110]; int wl = 0;
            while (*w == ' ') w++;
            while (*w && *w != ' ' && wl < 100) word[wl++] = *w++;
            word[wl] = 0; if (!wl) break;
            char test[220]; snprintf(test, sizeof test, "%s%s%s", cur, cur[0] ? " " : "", word);
            if (cur[0] && text_wf(test, f) > maxw) {
                snprintf(upd_lines[upd_nlines].t, sizeof upd_lines[0].t, "%s%s", first || !bullet ? "" : "   ", cur);
                upd_lines[upd_nlines++].kind = kind; first = false;
                if (upd_nlines >= UPD_MAX_LINES) break;
                snprintf(cur, sizeof cur, "%s", word);
            } else snprintf(cur, sizeof cur, "%s", test);
        }
        if (cur[0] && upd_nlines < UPD_MAX_LINES) {
            snprintf(upd_lines[upd_nlines].t, sizeof upd_lines[0].t, "%s%s", first || !bullet ? "" : "   ", cur);
            upd_lines[upd_nlines++].kind = kind;
        }
    }
}
static float upd_scroll_max(void) { float m = (float)(upd_nlines * UPD_LH + 36 - UPD_BODY_H); return m > 0.0f ? m : 0.0f; }
static void upd_show(const char *note) {
    upd_note = note; upd_scroll = 0.0f; upd_open = true; upd_build_lines();
    play_sfx_named(SFX_UI_SELECT);
}
#ifdef HAVE_CURL
#include <curl/curl.h>
typedef struct { char *p; size_t n, cap; } UBuf;
static size_t upd_wr_mem(char *d, size_t sz, size_t nm, void *u) {
    UBuf *b = (UBuf *)u; size_t n = sz * nm;
    if (b->n + n + 1 > b->cap) return 0;   /* the info file is tiny; refuse anything bigger */
    memcpy(b->p + b->n, d, n); b->n += n; b->p[b->n] = 0; return n;
}
static size_t upd_wr_file(char *d, size_t sz, size_t nm, void *u) { return fwrite(d, sz, nm, (FILE *)u); }
static int upd_xfer(void *u, curl_off_t dt, curl_off_t dn, curl_off_t ut, curl_off_t un) {
    if (dt > 0) SDL_AtomicSet(&upd_pct, (int)(dn * 100 / dt));
    return 0;
}
static void upd_curl_setup(CURL *c, const char *url) {
    curl_easy_setopt(c, CURLOPT_URL, url);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);   /* GitHub release downloads are redirected */
    curl_easy_setopt(c, CURLOPT_MAXREDIRS, 6L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, "PacManVs-WiiU/" APP_VERSION);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 12L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    FILE *ca = fopen(UPD_CA_FILE, "rb");
    if (ca) { fclose(ca); curl_easy_setopt(c, CURLOPT_CAINFO, UPD_CA_FILE); }
    else { curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 0L); curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 0L); }   /* no CA bundle shipped: encrypted but not verified */
}
static int upd_check_thread(void *arg) {
    static char buf[6144]; bool ok = false;
    for (int attempt = 0; attempt < 3 && !ok; attempt++) {
        if (attempt) SDL_Delay(3000);   /* the console's network may still be coming up right after launch */
        UBuf b = { buf, 0, sizeof buf }; buf[0] = 0;
        CURL *c = curl_easy_init(); if (!c) break;
        upd_curl_setup(c, UPD_INFO_URL);
        curl_easy_setopt(c, CURLOPT_TIMEOUT, 20L);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, upd_wr_mem);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &b);
        CURLcode rc = curl_easy_perform(c);
        long code = 0; curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
        curl_easy_cleanup(c);
        if (rc == CURLE_OK && code == 200 && b.n > 0) ok = true;
    }
    if (!ok) { SDL_AtomicSet(&upd_st, UPD_FAILED); return 0; }
    /* update.txt:  version=0.2.1 / url=https://github.com/... / changelog:  and then the text */
    char ver[24] = "", url[320] = ""; const char *log = NULL; char *p = buf;
    while (*p) {
        char *e = strchr(p, '\n'); size_t len = e ? (size_t)(e - p) : strlen(p);
        char line[400]; if (len >= sizeof line) len = sizeof line - 1;
        memcpy(line, p, len); line[len] = 0; if (len && line[len - 1] == '\r') line[len - 1] = 0;
        if (!strncmp(line, "version=", 8)) snprintf(ver, sizeof ver, "%s", line + 8);
        else if (!strncmp(line, "url=", 4)) snprintf(url, sizeof url, "%s", line + 4);
        else if (!strncmp(line, "changelog:", 10)) { log = e ? e + 1 : ""; break; }
        p = e ? e + 1 : p + len;
    }
    if (!ver[0]) { SDL_AtomicSet(&upd_st, UPD_FAILED); return 0; }
    snprintf(upd_latest, sizeof upd_latest, "%s", ver);
    snprintf(upd_log, sizeof upd_log, "%s", log ? log : "");
    if (strncmp(url, UPD_URL_PREFIX, strlen(UPD_URL_PREFIX)) == 0) snprintf(upd_url, sizeof upd_url, "%s", url); else upd_url[0] = 0;
    SDL_AtomicSet(&upd_st, upd_ver_cmp(ver, APP_VERSION) > 0 ? (upd_url[0] ? UPD_AVAILABLE : UPD_FAILED) : UPD_UPTODATE);
    return 0;
}
static int upd_download_thread(void *arg) {
    const char *err = NULL;
    FILE *f = fopen(UPD_TMP_FILE, "wb");
    if (!f) err = "CANNOT WRITE TO THE SD CARD";
    else {
        CURL *c = curl_easy_init();
        if (!c) err = "NETWORK ERROR";
        else {
            upd_curl_setup(c, upd_url);
            curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, upd_wr_file);
            curl_easy_setopt(c, CURLOPT_WRITEDATA, f);
            curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
            curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, upd_xfer);
            curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 1024L);   /* give up when nothing arrives for a minute */
            curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 60L);
            CURLcode rc = curl_easy_perform(c);
            long code = 0; curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
            curl_easy_cleanup(c);
            if (rc != CURLE_OK) err = "DOWNLOAD INTERRUPTED - CHECK YOUR INTERNET";
            else if (code != 200) err = "THE UPDATE FILE WAS NOT FOUND";
        }
        fclose(f);
    }
    if (!err) {   /* sanity check: a .wuhb starts with "WUHB" and is not tiny */
        FILE *r = fopen(UPD_TMP_FILE, "rb"); unsigned char m[4] = { 0 }; long sz = 0;
        if (r) { if (fread(m, 1, 4, r) != 4) m[0] = 0; fseek(r, 0, SEEK_END); sz = ftell(r); fclose(r); }
        if (!r || memcmp(m, "WUHB", 4) != 0 || sz < 200000) err = "THE DOWNLOADED FILE IS NOT VALID";
    }
    if (err) { remove(UPD_TMP_FILE); snprintf(upd_err, sizeof upd_err, "%s", err); SDL_AtomicSet(&upd_st, UPD_DL_FAILED); return 0; }
    /* never delete the installed game first: try to replace it in one step, and if the system refuses (it is running), keep the old file and save the new one next to it */
    if (rename(UPD_TMP_FILE, UPD_DEST_FILE) == 0) snprintf(upd_where, sizeof upd_where, "INSTALLED - CLOSE THE GAME AND START IT AGAIN");
    else if (remove(UPD_ALT_FILE), rename(UPD_TMP_FILE, UPD_ALT_FILE) == 0) snprintf(upd_where, sizeof upd_where, "SAVED AS PacManVsTest_new.wuhb IN wiiu/apps/PacManVsTest - CLOSE THE GAME, THEN REPLACE THE OLD FILE WITH IT");
    else { remove(UPD_TMP_FILE); snprintf(upd_err, sizeof upd_err, "COULD NOT SAVE THE UPDATE"); SDL_AtomicSet(&upd_st, UPD_DL_FAILED); return 0; }
    SDL_AtomicSet(&upd_st, UPD_DONE);
    return 0;
}
static void upd_start_check(void) {
    int s = SDL_AtomicGet(&upd_st);
    if (s == UPD_CHECKING || s == UPD_DOWNLOADING) return;
    SDL_AtomicSet(&upd_st, UPD_CHECKING);
    SDL_Thread *t = SDL_CreateThread(upd_check_thread, "upd_check", NULL);
    if (t) SDL_DetachThread(t); else SDL_AtomicSet(&upd_st, UPD_FAILED);
}
static void upd_start_download(void) {
    int s = SDL_AtomicGet(&upd_st);
    if (s != UPD_AVAILABLE && s != UPD_DL_FAILED) return;
    SDL_AtomicSet(&upd_pct, 0); SDL_AtomicSet(&upd_st, UPD_DOWNLOADING);
    SDL_Thread *t = SDL_CreateThread(upd_download_thread, "upd_dl", NULL);
    if (t) SDL_DetachThread(t); else { snprintf(upd_err, sizeof upd_err, "OUT OF MEMORY"); SDL_AtomicSet(&upd_st, UPD_DL_FAILED); }
}
#else
static void upd_start_check(void) { SDL_AtomicSet(&upd_st, UPD_FAILED); }
static void upd_start_download(void) {}
#endif
static void upd_close(void) { upd_open = false; }
static bool upd_button(int b) {   /* the popup owns the pad while it is open */
    if (!upd_open) return false;
    int s = SDL_AtomicGet(&upd_st);
    if (b == SDL_CONTROLLER_BUTTON_A) {
        if (s == UPD_AVAILABLE || s == UPD_DL_FAILED) { play_sfx_named(SFX_UI_SELECT); upd_start_download(); }
        else if (s == UPD_FAILED) { play_sfx_named(SFX_UI_SELECT); upd_start_check(); }
        else if (s != UPD_DOWNLOADING && s != UPD_CHECKING) { play_sfx_named(SFX_UI_BACK); upd_close(); }
    } else if (b == SDL_CONTROLLER_BUTTON_B) { play_sfx_named(SFX_UI_BACK); upd_close(); }
    else if (b == SDL_CONTROLLER_BUTTON_DPAD_UP)   { upd_scroll -= UPD_LH; if (upd_scroll < 0.0f) upd_scroll = 0.0f; }
    else if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN) { upd_scroll += UPD_LH; if (upd_scroll > upd_scroll_max()) upd_scroll = upd_scroll_max(); }
    return true;
}
static void upd_update(bool menu_ready) {   /* 60 Hz: popup slide, held scrolling, auto-open when a new version is found */
    float tgt = upd_open ? 1.0f : 0.0f;
    if (upd_open_t < tgt) { upd_open_t += 0.14f; if (upd_open_t > tgt) upd_open_t = tgt; }
    else if (upd_open_t > tgt) { upd_open_t -= 0.14f; if (upd_open_t < tgt) upd_open_t = tgt; }
    int s = SDL_AtomicGet(&upd_st);
    if (!upd_auto_done && s != UPD_IDLE && s != UPD_CHECKING) {
        if (s == UPD_AVAILABLE) { if (menu_ready) { upd_auto_done = true; upd_show(NULL); } }
        else upd_auto_done = true;
    }
    { static int last_s = -1; if (upd_open && s != last_s) upd_build_lines(); last_s = s; }   /* the text changes when the check finishes */
    if (upd_open) {   /* hold D-pad up/down or push either stick to scroll */
        float v = 0.0f;
        for (int i = 0; i < 8; i++) {
            SDL_GameController *p = pads[i]; if (!p) continue;
            if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_UP))   v -= 1.0f;
            if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) v += 1.0f;
            int ay = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_RIGHTY), ly = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTY);
            if (abs(ay) < 8000) ay = 0;
            if (abs(ly) < 8000) ly = 0;
            v += (float)(ay + ly) / 32768.0f;
        }
        if (v > 1.5f) v = 1.5f;
        if (v < -1.5f) v = -1.5f;
        upd_scroll += v * 9.0f;
        if (upd_scroll < 0.0f) upd_scroll = 0.0f;
        if (upd_scroll > upd_scroll_max()) upd_scroll = upd_scroll_max();
    }
}

/* ---- main menu logic (draw code is further down) ---- */
static void menu_main_nav(int dir) {
int before = menu_sel;
menu_sel += dir;
if (menu_sel < 0) menu_sel = 0;
if (menu_sel > 5) menu_sel = 5;
if (menu_sel != before) play_sfx_named(SFX_UI_SCROLL);
}
static void opt_nav(int dir) {
int before = opt_sel;
opt_sel += dir;
if (opt_sel < 0) opt_sel = 0;
if (opt_sel > 4) opt_sel = 4;
if (opt_sel != before) play_sfx_named(SFX_UI_SCROLL);
}
static void opt_adjust(int dir, bool tap) {   /* BGM / SFX slider: 5 per step */
if (opt_sel > 1) return;
volatile int *v = (opt_sel == 0) ? &opt_bgm : &opt_sfx;
int n = *v + dir * 5;
if (n < 0) n = 0;
if (n > 100) n = 100;
if (n != *v) { *v = n; if (tap && opt_sel == 1) play_sfx_named(SFX_UI_SCROLL); }   /* the menu music already lets you hear BGM; SFX gets a blip */
}
static void menu_open_panel(int p) {
play_sfx_named(SFX_UI_SELECT);
menu_panel = p; menu_panel_last = p; opt_sel = 0;
}
static void menu_close_panel(void) {
play_sfx_named(SFX_UI_BACK);
settings_save();
menu_panel = 0;
}
static bool mm_settled(void) { return menu_panel_t <= 0.0f || menu_panel_t >= 1.0f; }
static void mm_nav_stick(int dir) {
if (upd_open) return;   /* the update popup scrolls with the stick by itself */
if (mm_intro != 2 || !mm_settled()) return;
if (menu_panel == 0) menu_main_nav(dir);
else if (menu_panel == 1) opt_nav(dir);
}
static void mm_start_intro(void) {   /* splash -> menu: any button or a touch */
if (mm_intro != 0) return;
play_sfx_named(SFX_UI_SELECT); mm_intro = 1; mm_intro_t = 0.0f;
}
static bool mm_button(int b) {   /* returns true when QUIT was chosen */
if (upd_button(b)) return false;   /* update popup open: it takes every button */
if (mm_intro != 2) {   /* splash: any button brings the menu in; everything else waits until the animation is over */
mm_start_intro();
return false;
}
if (!mm_settled()) return false;
if (menu_panel == 0) {
if (b == SDL_CONTROLLER_BUTTON_DPAD_UP)   menu_main_nav(-1);
if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN) menu_main_nav(+1);
if (b == SDL_CONTROLLER_BUTTON_Y) upd_show(NULL);   /* Y: changelog / update popup */
if (b == SDL_CONTROLLER_BUTTON_A) {
if (menu_sel == 0) { play_sfx_named(SFX_UI_SELECT); trigger_transition(ST_PLAYER_SELECT); }
else if (menu_sel == 1) {
if (upd_blocks_online()) { play_sfx_named(SFX_UI_BACK); upd_show("ONLINE PLAY IS LOCKED UNTIL YOU UPDATE THE GAME"); }
else { play_sfx_named(SFX_UI_SELECT); trigger_transition(ST_ONLINE); }
}
else if (menu_sel == 2) { play_sfx_named(SFX_UI_SELECT); trigger_transition(ST_SHOP); }
else if (menu_sel == 3) menu_open_panel(1);
else if (menu_sel == 4) menu_open_panel(2);
else return true;
}
} else if (b == SDL_CONTROLLER_BUTTON_B) {
menu_close_panel();
} else if (menu_panel == 1) {
if (b == SDL_CONTROLLER_BUTTON_DPAD_UP)   opt_nav(-1);
if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN) opt_nav(+1);
if (b == SDL_CONTROLLER_BUTTON_A) {
if (opt_sel == 2) { opt_fps = !opt_fps; play_sfx_named(SFX_UI_SELECT); settings_save(); }
else if (opt_sel == 3) { opt_3d = !opt_3d; play_sfx_named(SFX_UI_SELECT); settings_save(); }
else if (opt_sel == 4) menu_close_panel();
}
} else if (b == SDL_CONTROLLER_BUTTON_A) {
menu_close_panel();
}
return false;
}
static void mm_update(void) {   /* 60 Hz: panel slide + held left/right on the sliders */
upd_update(mm_intro == 2 && fade_dir == 0 && state == ST_MENU && menu_panel == 0);
if (mm_intro == 1) { mm_intro_t += 1.0f / 30.0f; if (mm_intro_t >= 1.0f) { mm_intro_t = 1.0f; mm_intro = 2; mm_chase_t0 = SDL_GetTicks(); } }
float tgt = menu_panel ? 1.0f : 0.0f;
if (menu_panel_t < tgt) { menu_panel_t += 0.17f; if (menu_panel_t > tgt) menu_panel_t = tgt; }
else if (menu_panel_t > tgt) { menu_panel_t -= 0.17f; if (menu_panel_t < tgt) menu_panel_t = tgt; }
int dir = 0;
if (menu_panel == 1 && menu_panel_t >= 1.0f && fade_dir == 0 && opt_sel < 2) {
for (int i = 0; i < 8; i++) if (pads[i]) {
if (SDL_GameControllerGetButton(pads[i], SDL_CONTROLLER_BUTTON_DPAD_LEFT)) dir = -1;
else if (SDL_GameControllerGetButton(pads[i], SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) dir = 1;
else { int ax = SDL_GameControllerGetAxis(pads[i], SDL_CONTROLLER_AXIS_LEFTX); if (ax < -16000) dir = -1; else if (ax > 16000) dir = 1; }
}
}
if (dir == 0) { menu_hold_dir = 0; menu_hold_t = 0; }
else if (dir != menu_hold_dir) { menu_hold_dir = dir; menu_hold_t = 0; opt_adjust(dir, true); }
else { menu_hold_t++; if (menu_hold_t > 20 && menu_hold_t % 4 == 0) opt_adjust(dir, false); }
}
static void menu_nav(int dir) {
int before = (state == ST_PLAYER_SELECT) ? player_count : target_idx;
if (state == ST_PLAYER_SELECT) { player_count += dir; players_clamp(); }
else if (state == ST_SCORE_SELECT) {
target_idx += dir;
if (target_idx < 0) target_idx = 0;
if (target_idx > 2) target_idx = 2;
}
int after = (state == ST_PLAYER_SELECT) ? player_count : target_idx;
if (after != before) play_sfx_named(SFX_UI_SCROLL);
}
static int maze_count(void) { return NMAZES; }
static void maze_clamp(void) { int hi = maze_count() - 1; if (maze_idx > hi) maze_idx = hi; if (maze_idx < 0) maze_idx = 0; }
static void maze_nav(int dx, int dy) {   /* the stage list is vertical: up/down (or left/right) step through it */
int before = maze_idx, n = maze_idx + (dy ? dy : dx);
if (n < 0) n = 0;
if (n > maze_count() - 1) n = maze_count() - 1;
maze_idx = n;
if (maze_idx != before) play_sfx_named(SFX_UI_SCROLL);
}
static void setup_nav(int dir) {
    int n = setup_sel + dir;
    if (n >= 0 && n <= OPT_N) { setup_sel = n; play_sfx_named(SFX_UI_SCROLL); }
}
static void setup_change(int dir) {
    if (setup_sel >= OPT_N) return;
    if (setup_sel == OPT_REMIX) {   /* one switch for all three rule changes */
        int on = !(cfg[OPT_TURBO] && cfg[OPT_RADAR] && cfg[OPT_BOUNTY]);
        cfg[OPT_TURBO] = cfg[OPT_RADAR] = cfg[OPT_BOUNTY] = on;
    } else {
        int n = setup_sel == OPT_TIME ? 3 : 2;
        cfg[setup_sel] = (cfg[setup_sel] + dir + n) % n;
    }
    play_sfx_named(SFX_UI_SCROLL);
}
static void menu_update(void) {
if (state == ST_MENU) {
mm_update();
} else if (state == ST_PLAYER_SELECT) {
players_clamp();
for (int i = 0; i < 4; i++) {
float tgt = (i + 1 == player_count) ? 1.0f : 0.0f, d = tgt - pl4_blend[i];
pl4_blend[i] += d > 0.22f ? 0.22f : d < -0.22f ? -0.22f : d;
}
} else if (state == ST_SCORE_SELECT) {
for (int i = 0; i < 3; i++) {
float tgt = (target_idx == i) ? 1.0f : 0.0f, d = tgt - sc_blend[i];
sc_blend[i] += d > 0.22f ? 0.22f : d < -0.22f ? -0.22f : d;
}
} else if (state == ST_MAZE_SELECT) {
maze_clamp();
for (int i = 0; i < NMAZES; i++) {
float tgt = (maze_idx == i) ? 1.0f : 0.0f, d = tgt - stg_blend[i];
stg_blend[i] += d > 0.22f ? 0.22f : d < -0.22f ? -0.22f : d;
}
}
}
/* ---- stage select ---- */
static const char *STAGE_NAME[NMAZES] = { "Original Pac-Man", "Panic Pier", "Frantic Forest", "R.I.P. Park", "Manic Manor", "Haunted Hall", "Cherry Chase", "Spooky Spaceship" };
/* accent colour of each stage (sampled from its maze art): glow + rim of the preview card, frame of the list icon */
static const Uint8 STAGE_COL[NMAZES][3] = { { 50, 100, 255 }, { 0, 230, 215 }, { 20, 220, 50 }, { 160, 40, 230 }, { 240, 20, 70 }, { 240, 130, 10 }, { 255, 110, 110 }, { 80, 90, 255 } };
/* contact_sheet.png (2390x1280): one tile per stage, same order as MAZES / STAGE_NAME. The labels around the tiles are never drawn. */
static const SDL_Rect STG_SRC[NMAZES] = {
{   30,  60, 511, 560 }, {  620,  60, 511, 560 }, { 1210,  60, 435, 560 }, { 1800,  60, 379, 560 },
{   30, 690, 511, 560 }, {  620, 690, 511, 560 }, { 1210, 690, 534, 560 }, { 1800, 690, 560, 560 } };
static void ui_disc(SDL_Renderer *ren, int cx, int cy, int r);
/* ---- main menu look (Pac-Man Vs. itch.io style): dark gradient, logo with the big Pac-Man vector, orange diagonal bar bottom-right with
   PLAY / OPTIONS / ABOUT / QUIT; OPTIONS and ABOUT slide in from the left as an orange panel with a red divider.  Everything is
   pre-rendered once into small textures (per renderer), so the menu costs a handful of draw calls per frame. ---- */
#define MM_PANEL_W  576
#define MM_DIV_W    8
#define MM_PAD      24
#define MM_ORANGE   241, 115, 27
#define MM_RED      212, 16, 36
#define MM_NAVY     24, 16, 104
#define MM_YEL      250, 196, 0
#define MM_OXFORD   0, 33, 71          /* oxford blue #002147: the "blueshellmods" credit */
#define MM_EDGE_X0  1280.0f            /* the diagonal runs from (1280, 176) down-left to the bottom edge */
#define MM_EDGE_Y0  176.0f
#define MM_EDGE_K   1.0588f            /* px to the left per px down */
#define MM_CHASE_Y0    800.0   /* Pac-Man enters from below the screen at this edge y ... */
#define MM_CHASE_Y1    100.0   /* ... and has left the screen (top / right) at this one */
#define MM_CHASE_GAP   64.0    /* edge-y distance between neighbours in the Pac-Man + 4 ghosts chain */
#define MM_CHASE_PAUSE 150.0   /* empty time before the next lap starts */
#define MM_CHASE_SPEED 150.0   /* edge-y px per second */
#define MM_TRI_W    576
#define MM_TRI_H    544
#define MM_LOGO_W   740
#define MM_LOGO_PLATE 0                /* 1 = orange plate with a red border behind the logo like the reference; 0 = bare logo sprite */
typedef struct { SDL_Texture *grad, *tri; } MMTex;
static MMTex mm_tex[2];
static void mm_px(SDL_Surface *s, int x, int y, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
if (x < 0 || y < 0 || x >= s->w || y >= s->h) return;
Uint8 *q = (Uint8 *)s->pixels + (size_t)y * s->pitch + (size_t)x * 4;
q[0] = r; q[1] = g; q[2] = b; q[3] = a;
}
static SDL_Surface *mm_surf(int w, int h) {
SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
if (s) SDL_memset(s->pixels, 0, (size_t)s->pitch * (size_t)h);
return s;
}
static SDL_Texture *mm_tex_from(SDL_Renderer *ren, SDL_Surface *s) {
if (!s) return NULL;
SDL_Texture *t = SDL_CreateTextureFromSurface(ren, s);
SDL_FreeSurface(s);
if (t) { SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest); }
return t;
}
static void mm_build(SDL_Renderer *ren, MMTex *t) {
SDL_Surface *s = mm_surf(SCREEN_W, SCREEN_H);   /* background: the brown gradient + a soft vignette + faint diagonal bands (parallel to the orange bar) + a staggered grid of tiny pellets; built once */
if (s) for (int y = 0; y < SCREEN_H; y++) {
float k = (float)y / (float)(SCREEN_H - 1), br = 66.0f - 42.0f * k, bg = 37.0f - 24.0f * k;
float ny = ((float)y - SCREEN_H * 0.5f) / (SCREEN_H * 0.5f);
for (int x = 0; x < SCREEN_W; x++) {
float nx = ((float)x - SCREEN_W * 0.5f) / (SCREEN_W * 0.5f);
float v = 1.0f - 0.22f * (nx * nx + ny * ny) * 0.5f;   /* darker towards the corners */
if (fmodf((float)x + (float)y * MM_EDGE_K, 176.0f) < 88.0f) v *= 1.09f;   /* faint lighter band, same slant as the bar's edge */
float r = br * v, g = bg * v;
int dx = (x + ((y / 64) & 1) * 32) % 64 - 32, dy = y % 64 - 32;
if (dx * dx + dy * dy <= 7) { r += 22.0f * v; g += 13.0f * v; }   /* tiny pellet, same brown tint */
mm_px(s, x, y, (Uint8)(r > 255.0f ? 255.0f : r), (Uint8)(g > 255.0f ? 255.0f : g), 0, 255);
}
}
t->grad = mm_tex_from(ren, s);
s = mm_surf(MM_TRI_W, MM_TRI_H);   /* orange triangle with a red edge, bottom-right corner of the screen */
if (s) for (int y = 0; y < MM_TRI_H; y++) {
float ex = (float)MM_TRI_W - (float)y * MM_EDGE_K;
for (int x = 0; x < MM_TRI_W; x++) {
float fx = (float)x + 0.5f;
if (fx < ex) continue;
if (fx < ex + 7.0f) mm_px(s, x, y, MM_RED, 255); else mm_px(s, x, y, MM_ORANGE, 255);
}
}
t->tri = mm_tex_from(ren, s);
}
#define MM_FLASH_WHITE_MS  190   /* hovered text button: white phase ... */
#define MM_FLASH_YELLOW_MS 110   /* ... then yellow phase (hard switch) */
static bool mm_flash_white(void) { return (SDL_GetTicks() % (MM_FLASH_WHITE_MS + MM_FLASH_YELLOW_MS)) < MM_FLASH_WHITE_MS; }
static void mm_text(SDL_Renderer *ren, float x, float cy, float f, const char *s, Uint8 r, Uint8 g, Uint8 b) {   /* yellow/white text with the navy drop shadow */
float o = f * 1.4f; if (o < 2.0f) o = 2.0f;
draw_text_f(ren, x + o, cy + o, f, s, MM_NAVY, 255);
draw_text_f(ren, x, cy, f, s, r, g, b, 255);
}
static void mm_item_text(SDL_Renderer *ren, float x, float cy, float f, const char *s, Uint8 r, Uint8 g, Uint8 b) {   /* bottom-right buttons: thin navy outline + navy underline */
float w = text_wf(s, f), half = FONT_CAP * f * 0.5f;
SDL_Rect ul = { (int)x - 2, (int)(cy + half + 2.0f), (int)w + 8, 7 };
color(ren, MM_NAVY); SDL_RenderFillRect(ren, &ul);
for (int dy = -2; dy <= 2; dy += 2) for (int dx = -2; dx <= 2; dx += 2) if (dx || dy) draw_text_f(ren, x + (float)dx, cy + (float)dy, f, s, MM_NAVY, 255);
draw_text_f(ren, x, cy, f, s, r, g, b, 255);
}
static void upd_btn(SDL_Renderer *ren, SDL_Rect r, const char *s, bool primary) {   /* same capsule style as the title buttons */
    if (primary) { bool w = mm_flash_white(); menu_pill(ren, r, r.h / 2, 4, MM_NAVY, 255, w ? 255 : 250, w ? 255 : 196, w ? 255 : 0, 255); }
    else         menu_pill(ren, r, r.h / 2, 3, MM_RED, 255, MM_NAVY, 240);
    float f = fminf(24.0f / FONT_CAP, fit_f(s, (float)(r.w - 36)));
    if (primary) draw_text_f(ren, (float)r.x + (r.w - text_wf(s, f)) * 0.5f, (float)(r.y + r.h / 2), f, s, MM_NAVY, 255);
    else         draw_text_f(ren, (float)r.x + (r.w - text_wf(s, f)) * 0.5f, (float)(r.y + r.h / 2), f, s, 250, 196, 0, 255);
}
static void upd_draw(SDL_Renderer *ren) {
    if (upd_open_t <= 0.001f) return;
    float e = upd_open_t; e = e * e * (3.0f - 2.0f * e);
    int s = SDL_AtomicGet(&upd_st);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 10, 6, 40, (Uint8)(190.0f * e));
    SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H }; SDL_RenderFillRect(ren, &all);
    SDL_Rect pn = { (SCREEN_W - UPD_PANEL_W) / 2, (SCREEN_H - UPD_PANEL_H) / 2 + (int)((1.0f - e) * 50.0f), UPD_PANEL_W, UPD_PANEL_H };
    SDL_Rect sh = { pn.x + 6, pn.y + 10, pn.w, pn.h }; menu_pill(ren, sh, 30, 1, 0, 0, 0, (Uint8)(110.0f * e), 0, 0, 0, (Uint8)(110.0f * e));
    menu_pill(ren, pn, 30, 7, MM_RED, 255, MM_ORANGE, 255);
    /* header: navy band with the status in yellow and the versions below it */
    SDL_Rect hd = { pn.x + 7, pn.y + 7, pn.w - 14, 92 };
    menu_pill(ren, hd, 24, 1, MM_NAVY, 255, MM_NAVY, 255);
    const char *title = s == UPD_AVAILABLE ? "UPDATE AVAILABLE" : s == UPD_UPTODATE ? "YOU'RE UP TO DATE" : s == UPD_CHECKING ? "CHECKING FOR UPDATES..." :
                        s == UPD_DOWNLOADING ? "DOWNLOADING..." : s == UPD_DONE ? "UPDATE DOWNLOADED" : s == UPD_DL_FAILED ? "DOWNLOAD FAILED" : "COULD NOT CHECK FOR UPDATES";
    draw_text_f(ren, (float)pn.x + 40.0f + 2.0f, (float)(pn.y + 40) + 2.0f, 40.0f / FONT_CAP, title, 0, 0, 0, 120);
    draw_text_f(ren, (float)pn.x + 40.0f, (float)(pn.y + 40), 40.0f / FONT_CAP, title, 250, 196, 0, 255);
    char sub[120];
    if (upd_note) snprintf(sub, sizeof sub, "%s", upd_note);
    else if (s == UPD_AVAILABLE || s == UPD_DOWNLOADING || s == UPD_DONE || s == UPD_DL_FAILED) snprintf(sub, sizeof sub, "VERSION %s  >  %s", APP_VERSION, upd_latest);
    else snprintf(sub, sizeof sub, "YOUR VERSION: %s%s%s", APP_VERSION, upd_latest[0] ? "   LATEST: " : "", upd_latest);
    draw_text_f(ren, (float)pn.x + 40.0f, (float)(pn.y + 76), fminf(22.0f / FONT_CAP, fit_f(sub, (float)(pn.w - 80))), sub, upd_note ? 255 : 255, upd_note ? 120 : 255, upd_note ? 120 : 255, 255);
    /* changelog box */
    SDL_Rect bx = { pn.x + 34, pn.y + 112, pn.w - 68 - 26, UPD_BODY_H };
    menu_pill(ren, bx, 16, 3, MM_RED, 255, MM_NAVY, 235);
    SDL_Rect clip = { bx.x + 6, bx.y + 6, bx.w - 12, bx.h - 12 };
    SDL_RenderSetClipRect(ren, &clip);
    const float f = 24.0f / FONT_CAP;
    for (int i = 0; i < upd_nlines; i++) {
        float cy = (float)(bx.y + 28 + i * UPD_LH) - upd_scroll;
        if (cy < (float)bx.y - 20.0f || cy > (float)(bx.y + bx.h) + 20.0f) continue;
        if (upd_lines[i].kind) draw_text_f(ren, (float)bx.x + 24.0f, cy, 26.0f / FONT_CAP, upd_lines[i].t, 250, 196, 0, 255);
        else                   draw_text_f(ren, (float)bx.x + 24.0f, cy, f, upd_lines[i].t, 255, 255, 255, 255);
    }
    if (upd_nlines == 0) draw_text_f(ren, (float)bx.x + 24.0f, (float)(bx.y + 28), f, s == UPD_CHECKING ? "PLEASE WAIT..." : "NO CHANGELOG AVAILABLE", 255, 255, 255, 255);
    SDL_RenderSetClipRect(ren, NULL);
    /* scrollbar, same look as the option sliders */
    SDL_Rect tr = { bx.x + bx.w + 10, bx.y + 8, 12, bx.h - 16 };
    menu_pill(ren, tr, 6, 1, MM_NAVY, 255, MM_NAVY, 255);
    float mx = upd_scroll_max();
    if (mx > 0.0f) {
        int kh = (int)((float)tr.h * (float)UPD_BODY_H / (float)(UPD_BODY_H + mx)); if (kh < 40) kh = 40;
        SDL_Rect kn = { tr.x - 2, tr.y + (int)((float)(tr.h - kh) * upd_scroll / mx), 16, kh };
        menu_pill(ren, kn, 8, 1, MM_RED, 255, MM_RED, 255);
    }
    /* footer: progress / message on the left, buttons on the right */
    int fy = pn.y + pn.h - 74;
    SDL_Rect b1 = { pn.x + pn.w - 34 - 250, fy, 250, 54 }, b2 = { b1.x - 16 - 180, fy, 180, 54 };
    if (s == UPD_DOWNLOADING) {
        int pct = SDL_AtomicGet(&upd_pct); char pb[16]; snprintf(pb, sizeof pb, "%d%%", pct);
        SDL_Rect trk = { pn.x + 34, fy + 12, 400, 30 };
        menu_pill(ren, trk, 15, 3, MM_RED, 255, MM_NAVY, 255);
        if (pct > 0) { SDL_Rect fl = { trk.x + 5, trk.y + 5, (trk.w - 10) * pct / 100, trk.h - 10 }; if (fl.w > 20) menu_pill(ren, fl, 10, 1, 250, 196, 0, 255, 250, 196, 0, 255); }
        draw_text_f(ren, (float)trk.x + trk.w + 18.0f, (float)(fy + 27), 26.0f / FONT_CAP, pb, MM_NAVY, 255);
        upd_btn(ren, b1, "B  HIDE", false);
    } else {
        const char *msg = s == UPD_DONE ? upd_where : s == UPD_DL_FAILED ? upd_err : s == UPD_AVAILABLE ? "ONLINE PLAY IS LOCKED UNTIL YOU UPDATE" : NULL;
        if (msg) {
            float mf = fminf(19.0f / FONT_CAP, fit_f(msg, (float)(b2.x - pn.x - 60)));
            draw_text_f(ren, (float)pn.x + 34.0f, (float)(fy + 27), mf, msg, MM_NAVY, 255);
        } else if (mx > 0.0f) draw_text_f(ren, (float)pn.x + 34.0f, (float)(fy + 27), 20.0f / FONT_CAP, "UP / DOWN  SCROLL", MM_NAVY, 255);
        if (s == UPD_AVAILABLE) { upd_btn(ren, b2, "B  LATER", false); upd_btn(ren, b1, "A  DOWNLOAD", true); }
        else if (s == UPD_FAILED || s == UPD_DL_FAILED) { upd_btn(ren, b2, "B  CLOSE", false); upd_btn(ren, b1, "A  TRY AGAIN", true); }
        else if (s == UPD_CHECKING) upd_btn(ren, b1, "B  CLOSE", false);
        else upd_btn(ren, b1, "A  OK", true);
    }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
static void mm_check(SDL_Renderer *ren, SDL_Rect b) {   /* yellow tick */
color(ren, MM_YEL);
float ax = b.x + b.w * 0.20f, ay = b.y + b.h * 0.52f, mx = b.x + b.w * 0.42f, my = b.y + b.h * 0.76f, bx = b.x + b.w * 0.82f, by = b.y + b.h * 0.26f;
for (int k = 0; k <= 16; k++) {
float t = (float)k / 16.0f;
SDL_Rect r1 = { (int)(ax + (mx - ax) * t) - 3, (int)(ay + (my - ay) * t) - 3, 7, 7 };
SDL_Rect r2 = { (int)(mx + (bx - mx) * t) - 3, (int)(my + (by - my) * t) - 3, 7, 7 };
SDL_RenderFillRect(ren, &r1); SDL_RenderFillRect(ren, &r2);
}
}
static void mm_draw_options_n(SDL_Renderer *ren, int ox, int rows, int sel_row) {   /* rows: 4 = main menu (with 3D VIEW), 3 = pause (no 3D VIEW); BACK is row index == rows */
static const char *NAME[4] = { "BGM", "SFX", "FPS COUNTER", "3D VIEW" };
float f = 40.0f / FONT_CAP, fw = fit_f("FPS COUNTER", 440.0f);
if (fw < f) f = fw;
int val_w = (int)text_wf("100", f), val_x = ox + MM_PANEL_W - MM_PAD - val_w;
for (int i = 0; i < rows; i++) {
int cy = 64 + 66 * i;
bool sel = (sel_row == i);
mm_text(ren, (float)(ox + MM_PAD), (float)cy, f, NAME[i], 255, sel ? 255 : 196, sel ? 255 : 0);
if (i < 2) {
int v = (i == 0) ? opt_bgm : opt_sfx, tx0 = ox + 190, tx1 = val_x - 24;
SDL_Rect tr = { tx0, cy - 4, tx1 - tx0, 8 };
color(ren, MM_NAVY); SDL_RenderFillRect(ren, &tr);
int kx = tx0 + (tx1 - tx0) * v / 100;
SDL_Rect kn = { kx - 3, cy - 16, 6, 32 };
color(ren, MM_RED); SDL_RenderFillRect(ren, &kn);
char buf[8]; snprintf(buf, sizeof buf, "%03d", v);
mm_text(ren, (float)val_x, (float)cy, f, buf, 255, 255, 255);
} else {
SDL_Rect box = { ox + MM_PANEL_W - MM_PAD - 46, cy - 23, 46, 46 };
menu_pill(ren, box, 8, 2, MM_NAVY, 255, MM_NAVY, 255);
if (i == 2 ? opt_fps : opt_3d) mm_check(ren, box);
}
}
mm_text(ren, (float)(ox + MM_PAD), 660.0f, 40.0f / FONT_CAP, "BACK", 255, sel_row == rows ? 255 : 196, sel_row == rows ? 255 : 0);
}
static void mm_draw_options(SDL_Renderer *ren, int ox) { mm_draw_options_n(ren, ox, 4, opt_sel); }
static void mm_draw_about(SDL_Renderer *ren, int ox) {   /* credits as five small cards: yellow caption + white name, smaller text so everything fits the panel */
static const char *HEAD[5] = { "GAME MADE BY", "ORIGINAL GAME CHARACTERS AND ASSETS", "PAC-MAN VS. DESIGNED BY", "PAC-MAN VECTORS", "PAC-MAN REIMAGINED SPRITES" };
static const char *NAME[5] = { "blueshellmods", "NAMCO BANDAI Games Inc.", "Nintendo Co., Ltd.", "Crazy-Otto on DeviantArt", "Pac-Stick on DeviantArt" };
const int bx = ox + MM_PAD, bw = MM_PANEL_W - 2 * MM_PAD, inner = bw - 48;
mm_text(ren, (float)bx, 52.0f, 40.0f / FONT_CAP, "ABOUT", 255, 230, 0);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
for (int i = 0; i < 5; i++) {
SDL_Rect c = { bx, 96 + 98 * i, bw, 86 };
SDL_Rect shd = { c.x + 3, c.y + 5, c.w, c.h };
menu_pill(ren, shd, 18, 1, 90, 30, 0, 90, 90, 30, 0, 90);   /* soft drop shadow */
menu_pill(ren, c, 18, 3, MM_RED, 255, MM_NAVY, 238);
float hf = fminf(15.0f / FONT_CAP, fit_f(HEAD[i], (float)inner));
float nf = fminf(26.0f / FONT_CAP, fit_f(NAME[i], (float)inner));
draw_text_f(ren, (float)(c.x + 24), (float)(c.y + 27), hf, HEAD[i], 250, 196, 0, 255);
if (i == 0) draw_text_f(ren, (float)(c.x + 24), (float)(c.y + 60), nf, NAME[i], 255, 230, 0, 255);   /* the creator's name stands out */
else        draw_text_f(ren, (float)(c.x + 24), (float)(c.y + 60), nf, NAME[i], 255, 255, 255, 255);
}
char vb[64]; snprintf(vb, sizeof vb, "VERSION %s  -  UNOFFICIAL FAN PROJECT", APP_VERSION);
draw_text_f(ren, (float)bx, 618.0f, fminf(15.0f / FONT_CAP, fit_f(vb, (float)bw)), vb, 255, 255, 255, 255);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
mm_text(ren, (float)(ox + MM_PAD), 664.0f, 40.0f / FONT_CAP, "BACK", 255, 255, 255);
}
#define MMT_SCALE 1.25f   /* the title screen draws its orange bar 25% bigger than the other menus so the six buttons have room */
#define MMT_W  ((int)((float)MM_TRI_W * MMT_SCALE))
#define MMT_H  ((int)((float)MM_TRI_H * MMT_SCALE))
#define MMT_EY0 (SCREEN_H - MMT_H)   /* y where the diagonal edge meets the right side of the screen */
static void draw_menu(SDL_Renderer *ren) {
MMTex *t = &mm_tex[ren == tvRen ? 0 : 1];
if (!t->grad && !t->tri) mm_build(ren, t);
float e = menu_panel_t; e = e * e * (3.0f - 2.0f * e);
float kin = mm_intro == 0 ? 0.0f : mm_intro == 1 ? mm_intro_t : 1.0f; kin = kin * kin * (3.0f - 2.0f * kin);   /* 0 = splash layout, 1 = menu layout */
SDL_Rect full = { 0, 0, SCREEN_W, SCREEN_H };
if (t->grad) SDL_RenderCopy(ren, t->grad, NULL, &full); else { color(ren, 45, 25, 0); SDL_RenderFillRect(ren, &full); }
/* logo with the big Pac-Man vector below it: left of centre on the main menu, centred in the free area right of the panel when it is open */
float cx = lerpf(lerpf(640.0f, 430.0f, kin), (float)(MM_PANEL_W + MM_DIV_W + SCREEN_W) * 0.5f, e), logo_cy = lerpf(152.0f, 132.0f, kin);   /* sizes never change between splash and menu, only the position */
SDL_Texture *lt = (ren == tvRen) ? tex_sprites_tv : tex_sprites_drc;
if (lt) {
int lw = (int)lerpf((float)MM_LOGO_W, 640.0f, e), lh = lw * TITLE_LOGO.h / TITLE_LOGO.w;
SDL_Rect ld = { (int)(cx - lw * 0.5f), (int)(logo_cy - lh * 0.5f), lw, lh };
#if MM_LOGO_PLATE
SDL_Rect plate = { ld.x - 16, ld.y - 14, lw + 32, lh + 28 };
menu_pill(ren, plate, 16, 5, MM_RED, 255, MM_ORANGE, 255);
#endif
SDL_RenderCopy(ren, lt, &TITLE_LOGO, &ld);
const SDL_Rect *ps = &TITLE_PACS[title_pac_idx];
const float pk = 1.1f;
int pw = (int)(ps->w * pk), ph = (int)(ps->h * pk);
SDL_Rect pd = { (int)(cx - pw * 0.5f), (int)lerpf(440.0f, 420.0f, kin) - ph / 2, pw, ph };
SDL_RenderCopy(ren, lt, ps, &pd);
}
/* diagonal bar + buttons (slide off to the right while a panel is open) */
int slide = (int)(e * 640.0f) + (int)((1.0f - kin) * 800.0f);   /* the bar + buttons pop in from the right after A on the splash */
if (e < 0.999f && kin > 0.001f) {
if (t->tri) { SDL_Rect td = { SCREEN_W - MMT_W + slide, SCREEN_H - MMT_H, MMT_W, MMT_H }; SDL_RenderCopy(ren, t->tri, NULL, &td); }
{   /* Pac-Man runs up the slanted edge and off the top, then comes back in from the bottom; the four ghosts chase him in a line */
const MenuTex *mt = (ren == tvRen) ? &mtex_tv : &mtex_drc;
const GameTex *gt = game_tex_for(ren);
Uint32 now = SDL_GetTicks();
const double span = MM_CHASE_Y0 - 10.0, period = span + MM_CHASE_GAP * 4.0 + MM_CHASE_PAUSE;
double u = (mm_intro == 2) ? fmod((double)(now - mm_chase_t0) * 0.001 * MM_CHASE_SPEED, period) : -1.0;   /* how far Pac-Man has travelled this lap (the chase only starts once the intro animation is done); ghost i is (i+1) gaps behind */
if (gt) {
static const int GORDER[4] = { 0, 2, 1, 3 };   /* player colours: red, pink, cyan, green */
int ganim = (int)((now / 130) % 2);
for (int i = 3; i >= 0; i--) {
double d = u - MM_CHASE_GAP * (double)(i + 1);
if (d < 0.0 || d > span) continue;
float ye = (float)(MM_CHASE_Y0 - d), xe = MM_EDGE_X0 - (ye - MMT_EY0) * MM_EDGE_K;
float wob = sinf((float)(now % 6283) * 0.005f + (float)i * 1.7f) * 4.0f;   /* small sideways weave so they look like they are hunting */
float gx = xe - 36.0f + (float)slide + wob * 0.687f, gy = ye - 38.0f + wob * 0.727f;
Spr gs = GHOST_SPR(2 * 2 + ganim, GORDER[i]);   /* facing up */
SDL_Rect src = { gs.x, gs.y, gs.w, gs.h };
SDL_Rect dst = { (int)(gx - 28.0f), (int)(gy - 28.0f), 56, 56 };
SDL_RenderCopy(ren, gt->chr, &src, &dst);
}
}
if (mt->sheet && u >= 0.0 && u <= span) {
float ye = (float)(MM_CHASE_Y0 - u), xe = MM_EDGE_X0 - (ye - MMT_EY0) * MM_EDGE_K;
float pcx = xe - 36.0f + (float)slide, pcy = ye - 38.0f;
static const int seq[4] = { 0, 1, 2, 1 };
const SDL_Rect *src = &SPR_PAC[seq[(now / 110) % 4]];
const float dia = 54.0f, k = dia / 82.0f;
int w = (int)(src->w * k + 0.5f), di = (int)dia;
SDL_Rect dst = { (int)(pcx - dia * 0.5f), (int)(pcy - dia * 0.5f), w, di };
SDL_Point ctr = { di / 2, di / 2 };
SDL_RenderCopyEx(ren, mt->sheet, src, &dst, -43.4, &ctr, SDL_FLIP_NONE);
}
}
static const char *ITEM[6] = { "PLAY", "ONLINE", "SHOP", "OPTIONS", "ABOUT", "QUIT" };
/* six capsule buttons stacked up the slanted bar: each one starts a fixed margin inside the diagonal edge, so the stack steps to the left going down */
const float RIGHT = 1262.0f, PH = 62.0f, PITCH = 72.0f, BOTTOM = 698.0f, MARG = 28.0f, TXT_L = 34.0f, TXT_R = 54.0f;
const float TOP0 = BOTTOM - (PITCH * 5.0f + PH);
float pl[6], f = 50.0f / FONT_CAP;   /* one text size for all six, shrunk only if the tightest row needs it */
for (int i = 0; i < 6; i++) {
float top = TOP0 + PITCH * (float)i;
pl[i] = MM_EDGE_X0 - (top - MMT_EY0) * MM_EDGE_K + MARG;
f = fminf(f, fit_f(ITEM[i], RIGHT - pl[i] - TXT_L - TXT_R));
}
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
for (int i = 0; i < 6; i++) {
bool sel = (menu_sel == i) && mm_intro == 2;
float shift = sel ? 12.0f : 0.0f;   /* the highlighted button pushes out to the left */
SDL_Rect r = { (int)(pl[i] - shift) + slide, (int)(TOP0 + PITCH * (float)i), (int)(RIGHT - pl[i] + shift), (int)PH };
SDL_Rect shd = { r.x + 3, r.y + 6, r.w, r.h };
menu_pill(ren, shd, r.h / 2, 1, 90, 30, 0, 110, 90, 30, 0, 110);   /* soft drop shadow */
float cy = (float)r.y + PH * 0.5f;
if (sel) {
bool white = mm_flash_white();   /* the highlighted button flashes white <-> yellow, hard switch (same rhythm as before) */
menu_pill(ren, r, r.h / 2, 4, MM_NAVY, 255, white ? 255 : 250, white ? 255 : 196, white ? 255 : 0, 255);
draw_text_f(ren, (float)r.x + TXT_L, cy, f, ITEM[i], MM_NAVY, 255);
draw_text_f(ren, (float)(r.x + r.w) - 46.0f, cy, f * 0.8f, ">", MM_NAVY, 255);
} else {
menu_pill(ren, r, r.h / 2, 3, MM_RED, 255, MM_NAVY, 238);
draw_text_f(ren, (float)r.x + TXT_L, cy, f, ITEM[i], 250, 196, 0, 255);
}
}
/* version + update hint, bottom left */
if (mm_intro != 0) {
int us = SDL_AtomicGet(&upd_st);
char vb[40]; snprintf(vb, sizeof vb, "v%s", APP_VERSION);
mm_text(ren, 28.0f, 690.0f, 22.0f / FONT_CAP, vb, 255, 255, 255);
if (mm_intro == 2) {
const char *hint = us == UPD_AVAILABLE ? "UPDATE AVAILABLE!  PRESS Y" : us == UPD_CHECKING ? "CHECKING FOR UPDATES..." : us == UPD_DONE ? "UPDATE READY - RESTART THE GAME" : "Y  CHANGELOG";
bool hot = us == UPD_AVAILABLE || us == UPD_DONE;
mm_text(ren, 28.0f + text_wf(vb, 22.0f / FONT_CAP) + 26.0f, 690.0f, 22.0f / FONT_CAP, hint, hot && mm_flash_white() ? 255 : 250, hot && mm_flash_white() ? 255 : 196, hot && mm_flash_white() ? 255 : 0);
}
}
}
if (e > 0.001f) {
int ox = (int)lerpf(-(float)(MM_PANEL_W + MM_DIV_W), 0.0f, e);
SDL_Rect p = { ox, 0, MM_PANEL_W, SCREEN_H }, d = { ox + MM_PANEL_W, 0, MM_DIV_W, SCREEN_H };
color(ren, MM_ORANGE); SDL_RenderFillRect(ren, &p);
color(ren, MM_RED);    SDL_RenderFillRect(ren, &d);
if (menu_panel_last == 1) mm_draw_options(ren, ox); else mm_draw_about(ren, ox);
}
upd_draw(ren);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
/* ---- MODERN UI (title-screen style): background, diagonal bar + chase, choice items, hints ---- */
static MMTex *mm_modern_bg(SDL_Renderer *ren) {
MMTex *t = &mm_tex[ren == tvRen ? 0 : 1];
if (!t->grad && !t->tri) mm_build(ren, t);
SDL_Rect full = { 0, 0, SCREEN_W, SCREEN_H };
if (t->grad) SDL_RenderCopy(ren, t->grad, NULL, &full); else { color(ren, 45, 25, 0); SDL_RenderFillRect(ren, &full); }
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
return t;
}
static void mm_modern_bar(SDL_Renderer *ren, const MMTex *t) {   /* orange diagonal bar + Pac-Man being chased up its edge (same as the main menu) */
if (t->tri) { SDL_Rect td = { SCREEN_W - MM_TRI_W, SCREEN_H - MM_TRI_H, MM_TRI_W, MM_TRI_H }; SDL_RenderCopy(ren, t->tri, NULL, &td); }
const MenuTex *mt = (ren == tvRen) ? &mtex_tv : &mtex_drc;
const GameTex *gt = game_tex_for(ren);
Uint32 now = SDL_GetTicks();
const double spanv = MM_CHASE_Y0 - MM_CHASE_Y1, period = spanv + MM_CHASE_GAP * 4.0 + MM_CHASE_PAUSE;
double u = fmod((double)now * 0.001 * MM_CHASE_SPEED, period);
if (gt) {
static const int GORDER[4] = { 0, 2, 1, 3 };
int ganim = (int)((now / 130) % 2);
for (int i = 3; i >= 0; i--) {
double d = u - MM_CHASE_GAP * (double)(i + 1);
if (d < 0.0 || d > spanv) continue;
float ye = (float)(MM_CHASE_Y0 - d), xe = MM_EDGE_X0 - (ye - MM_EDGE_Y0) * MM_EDGE_K;
float wob = sinf((float)(now % 6283) * 0.005f + (float)i * 1.7f) * 4.0f;
float gx = xe - 36.0f + wob * 0.687f, gy = ye - 38.0f + wob * 0.727f;
Spr gs = GHOST_SPR(2 * 2 + ganim, GORDER[i]);
SDL_Rect src = { gs.x, gs.y, gs.w, gs.h };
SDL_Rect dst = { (int)(gx - 28.0f), (int)(gy - 28.0f), 56, 56 };
SDL_RenderCopy(ren, gt->chr, &src, &dst);
}
}
if (mt->sheet && u <= spanv) {
float ye = (float)(MM_CHASE_Y0 - u), xe = MM_EDGE_X0 - (ye - MM_EDGE_Y0) * MM_EDGE_K;
float pcx = xe - 36.0f, pcy = ye - 38.0f;
static const int seq[4] = { 0, 1, 2, 1 };
const SDL_Rect *src = &SPR_PAC[seq[(now / 110) % 4]];
const float dia = 54.0f, k = dia / 82.0f;
int w = (int)(src->w * k + 0.5f), di = (int)dia;
SDL_Rect dst = { (int)(pcx - dia * 0.5f), (int)(pcy - dia * 0.5f), w, di };
SDL_Point ctr = { di / 2, di / 2 };
SDL_RenderCopyEx(ren, mt->sheet, src, &dst, -43.4, &ctr, SDL_FLIP_NONE);
}
}
/* ---- player amount select (reference layout): chevron header top right, four square 1P..4P buttons, hint bar, orange diagonal with the chase ---- */
static const Uint8 PS_COL[4][3] = { { 232, 30, 36 }, { 24, 96, 232 }, { 238, 120, 190 }, { 40, 200, 60 } };   /* red, blue, pink, green: colour of the P in the 1P..4P label */
static void ps_ray(SDL_Renderer *ren, float x, float y, float ang, float len, float w) {
int n = (int)len; if (n < 2) return;
float ca = cosf(ang), sa = sinf(ang);
for (int i = 0; i <= n; i++) {
int ww = (int)(w * (1.0f - 0.8f * (float)i / (float)n)) + 1;
SDL_Rect d = { (int)(x + ca * (float)i) - ww / 2, (int)(y + sa * (float)i) - ww / 2, ww, ww };
SDL_RenderFillRect(ren, &d);
}
}
static void ps_label(SDL_Renderer *ren, int cx, int cy, int n, bool outline_only_shadow) {
char d[2] = { (char)('0' + n), 0 };
float f = 2.7f, wd = text_wf(d, f), wp = text_wf("P", f), gap = 4.0f, x0 = (float)cx - (wd + gap + wp) * 0.5f;
Uint8 pr = PS_COL[n - 1][0], pg = PS_COL[n - 1][1], pb = PS_COL[n - 1][2];
for (int dy = -3; dy <= 3; dy += 3) for (int dx = -3; dx <= 3; dx += 3) {
if (!dx && !dy) continue;
draw_text_f(ren, x0 + (float)dx, (float)(cy + dy), f, d, 24, 10, 4, 255);
draw_text_f(ren, x0 + wd + gap + (float)dx, (float)(cy + dy), f, "P", 24, 10, 4, 255);
}
draw_text_f(ren, x0, (float)cy, f, d, 255, 255, 255, 255);
draw_text_f(ren, x0 + wd + gap, (float)cy, f, "P", pr, pg, pb, 255);
(void)outline_only_shadow;
}
static void ps_card_rays(SDL_Renderer *ren, SDL_Rect r, float b) {
Uint32 now = SDL_GetTicks();
if (b > 0.5f) {   /* burst of rays over the top-left corner */
float pulse = 0.5f + 0.5f * sinf((float)now * 0.012f);
SDL_SetRenderDrawColor(ren, 255, 226, 40, 255);
ps_ray(ren, (float)r.x + 4.0f, (float)r.y - 4.0f, -2.75f, 30.0f + 12.0f * pulse, 11.0f);
ps_ray(ren, (float)r.x + 4.0f, (float)r.y - 4.0f, -2.25f, 36.0f + 12.0f * (1.0f - pulse), 11.0f);
ps_ray(ren, (float)r.x + 4.0f, (float)r.y - 4.0f, -1.85f, 30.0f + 12.0f * pulse, 11.0f);
}
}
static void ps_card_frame(SDL_Renderer *ren, SDL_Rect r, float b) {   /* glow + orange rounded body with the lighter lower band (shared by the 1P..4P and score cards) */
if (b > 0.02f) {   /* soft glow round the selected button */
for (int i = 3; i >= 1; i--) {
SDL_Rect g = { r.x - i * 5, r.y - i * 5, r.w + i * 10, r.h + i * 10 };
menu_pill(ren, g, 26 + i * 4, 6, 255, 200, 40, (Uint8)((70 - i * 18) * b), 0, 0, 0, 0);
}
}
Uint8 br = (Uint8)lerpf(226, 255, b), bg = (Uint8)lerpf(72, 238, b), bb = (Uint8)lerpf(12, 170, b);
Uint8 ur = (Uint8)lerpf(146, 255, b), ug = (Uint8)lerpf(70, 194, b), ub = (Uint8)lerpf(8, 12, b);
Uint8 lr = (Uint8)lerpf(172, 255, b), lg = (Uint8)lerpf(92, 168, b), lb = (Uint8)lerpf(10, 0, b);
menu_pill(ren, r, 26, 7, br, bg, bb, 255, ur, ug, ub, 255);
SDL_Rect band = { r.x, r.y + r.h * 62 / 100, r.w, r.h - r.h * 62 / 100 + 1 };   /* lighter lower part with the label */
SDL_RenderSetClipRect(ren, &band);
menu_pill(ren, r, 26, 7, br, bg, bb, 255, lr, lg, lb, 255);
SDL_RenderSetClipRect(ren, NULL);
}
static void ps_button(SDL_Renderer *ren, SDL_Rect r, int n, float b, bool locked) {
Uint32 now = SDL_GetTicks();
ps_card_frame(ren, r, b);
{   /* one ghost per player (red, blue, pink, green in that order), overlapping, black outline, animated while hovered */
const GameTex *gt = game_tex_for(ren);
if (gt) {
int sz = n == 1 ? 100 : n == 2 ? 88 : n == 3 ? 76 : 64, th = sz / 25 + 1;
float pitch = (float)sz * 0.76f;
int gcx0 = r.x + r.w / 2 - (int)(pitch * (float)(n - 1) * 0.5f), gcy = r.y + r.h * 37 / 100;
int anim = b > 0.5f ? (int)((now / 130) % 2) : 0;
int bob = b > 0.5f ? (int)(3.0f * sinf((float)now * 0.012f)) : 0;
for (int i = 0; i < n; i++) {
Spr gs = GHOST_SPR(3 * 2 + anim, i);   /* facing down, row = player colour */
SDL_Rect src = { gs.x, gs.y, gs.w, gs.h };
int cx = gcx0 + (int)(pitch * (float)i), cy = gcy + bob;
SDL_SetTextureColorMod(gt->chr, 0, 0, 0);
for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
if (!dx && !dy) continue;
SDL_Rect o = { cx - sz / 2 + dx * th, cy - sz / 2 + dy * th, sz, sz };
SDL_RenderCopy(ren, gt->chr, &src, &o);
}
SDL_SetTextureColorMod(gt->chr, 255, 255, 255);
SDL_Rect d = { cx - sz / 2, cy - sz / 2, sz, sz };
SDL_RenderCopy(ren, gt->chr, &src, &d);
}
}
}
ps_label(ren, r.x + r.w / 2, r.y + r.h * 77 / 100, n, false);
ps_card_rays(ren, r, b);
if (locked) menu_pill(ren, r, 26, 0, 0, 0, 0, 0, 0, 0, 0, 150);
}
static void ps_hint_bar_l(SDL_Renderer *ren, const MenuTex *mt, const char *l0, const char *l1, const char *l2) {
const int y0 = 650;
for (int y = y0; y < SCREEN_H; y++) {
int xr = 690 + (y - y0);
SDL_SetRenderDrawColor(ren, 10, 6, 4, 255);
SDL_Rect row = { 0, y, xr, 1 }; SDL_RenderFillRect(ren, &row);
SDL_SetRenderDrawColor(ren, 246, 176, 20, 255);
SDL_Rect edge = { xr - 3, y, 3, 1 }; SDL_RenderFillRect(ren, &edge);
}
SDL_SetRenderDrawColor(ren, 246, 176, 20, 255);
SDL_Rect line = { 0, y0, 690, 3 }; SDL_RenderFillRect(ren, &line);
const int cy = 686;
const float f = 24.0f / FONT_CAP;
float x = 60.0f;
static const SDL_Rect *ICON[3] = { &SPR_STICK_MID, &SPR_BTN_A, &SPR_BTN_B };   /* joystick (white) + A / B (black) straight from the sheet */
const char *LABEL[3] = { l0, l1, l2 };
for (int i = 0; i < 3; i++) {
if (mt->sheet) { SDL_Rect d = { (int)x, cy - 20, 40, 40 }; SDL_RenderCopy(ren, mt->sheet, ICON[i], &d); }
x += 52.0f;
draw_text_f(ren, x, (float)cy, f, LABEL[i], 235, 235, 235, 255);
x += text_wf(LABEL[i], f) + 44.0f;
}
}
static void ps_hint_bar(SDL_Renderer *ren, const MenuTex *mt) { ps_hint_bar_l(ren, mt, "SELECT", "CONFIRM", "BACK"); }
static void ps_header(SDL_Renderer *ren, const MenuTex *mt, const char *title) {   /* dark chevron with an orange outline, Pac-Man icon + title */
const int y0 = 34, h = 58, xtip = 718;
for (int y = 0; y < h; y++) {
int xl = xtip + (int)(fabsf((float)y - (float)(h - 1) * 0.5f) * 0.75f);
SDL_SetRenderDrawColor(ren, 12, 7, 5, 255);
SDL_Rect row = { xl, y0 + y, SCREEN_W - xl, 1 }; SDL_RenderFillRect(ren, &row);
SDL_SetRenderDrawColor(ren, 246, 176, 20, 255);
SDL_Rect edge = { xl, y0 + y, 4, 1 }; SDL_RenderFillRect(ren, &edge);
if (y < 3 || y >= h - 3) { SDL_Rect ln = { xl, y0 + y, SCREEN_W - xl, 1 }; SDL_RenderFillRect(ren, &ln); }
}
if (mt->sheet) {
const SDL_Rect *src = &SPR_PAC[1];
const float dia = 44.0f;
SDL_Rect d = { xtip + 40, y0 + h / 2 - (int)(dia * 0.5f), (int)(src->w * dia / 82.0f), (int)dia };
SDL_RenderCopy(ren, mt->sheet, src, &d);
}
float tf = fit_f(title, 410.0f); if (tf > 1.5f) tf = 1.5f;
draw_text_f(ren, (float)(xtip + 108), (float)(y0 + h / 2), tf, title, 240, 240, 240, 255);
}
static void draw_players_menu_modern(SDL_Renderer *ren, const MenuTex *mt) {
MMTex *t = mm_modern_bg(ren);
mm_modern_bar(ren, t);
const int S = 224, GAP = 40, X0 = (SCREEN_W - (4 * S + 3 * GAP)) / 2, Y0 = 240;
for (int i = 0; i < 4; i++) {
SDL_Rect r = { X0 + i * (S + GAP), Y0, S, S };
ps_button(ren, r, i + 1, pl4_blend[i], (i + 1) < players_min() || (i + 1) > players_max());
}
ps_header(ren, mt, "How Many Players?");
ps_hint_bar(ren, mt);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
/* ---- CUSTOMIZE screen (after "How Many Players?"): every player picks a skin and a hat with their own controller ----
   left / right = change item, up / down = switch between SKIN and HAT, A = ready (everyone ready -> on to the next screen), B = un-ready / back, PLUS = go now */
static int  cust_row[NPLAYERS];     /* 0 = SKIN row, 1 = HAT row */
static bool cust_ready[NPLAYERS];
static bool cust_latch_x[NPLAYERS], cust_latch_y[NPLAYERS];
static void cust_enter(void) {
    memset(cust_row, 0, sizeof cust_row); memset(cust_ready, 0, sizeof cust_ready);
    memset(cust_latch_x, 0, sizeof cust_latch_x); memset(cust_latch_y, 0, sizeof cust_latch_y);
    cos_clamp();
}
static void cust_go(void) { settings_save(); trigger_transition(player_count == 1 ? ST_MAZE_SELECT : ST_SCORE_SELECT); }
static void cust_check_all(void) {
    int n = humans_count();
    for (int p = 0; p < n; p++) if (!cust_ready[p]) return;
    cust_go();
}
static int cos_cycle(unsigned own, int n, int cur, int dir) {   /* next owned item in that direction, wrapping through "nothing" (0) */
    for (int k = 1; k <= n + 1; k++) {
        int i = ((cur + dir * k) % (n + 1) + (n + 1)) % (n + 1);
        if (cos_owns(own, i)) return i;
    }
    return cur;
}
static bool cos_any_owned(unsigned own, int n) { for (int i = 1; i <= n; i++) if (cos_owns(own, i)) return true; return false; }
static void cust_change(int p, int dir) {
    if (cust_row[p] == 0 ? !cos_any_owned(cos_own_skin, N_SKINS) : (cos_skin[p] || !cos_any_owned(cos_own_hat, N_HATS))) return;   /* nothing to cycle (or hat slot locked by a skin): no change, no sound */
    cust_ready[p] = false;
    if (cust_row[p] == 0) cos_skin[p] = cos_cycle(cos_own_skin, N_SKINS, cos_skin[p], dir);
    else cos_hat[p] = cos_cycle(cos_own_hat, N_HATS, cos_hat[p], dir);
    play_sfx_named(SFX_UI_SCROLL);
}
static void cust_move(int p, int dir) {
    int r = cust_row[p] + dir;
    if (r < 0 || r > 1 || r == cust_row[p]) return;
    cust_row[p] = r; cust_ready[p] = false; play_sfx_named(SFX_UI_SCROLL);
}
static int cust_player_of(SDL_JoystickID which) {   /* controller number = player number before a match starts */
    for (int k = 0; k < phys_n; k++)
        if (phys_pad[k] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(phys_pad[k])) == which) return k < humans_count() ? k : -1;
    return -1;
}
static void cust_button(SDL_JoystickID which, int b) {
    int p = cust_player_of(which);
    if (p < 0) return;
    if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT)  cust_change(p, -1);
    if (b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) cust_change(p, +1);
    if (b == SDL_CONTROLLER_BUTTON_DPAD_UP)    cust_move(p, -1);
    if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN)  cust_move(p, +1);
    if (b == SDL_CONTROLLER_BUTTON_A) { cust_ready[p] = !cust_ready[p]; play_sfx_named(SFX_UI_SELECT); cust_check_all(); }
    if (b == SDL_CONTROLLER_BUTTON_START) { play_sfx_named(SFX_UI_SELECT); cust_go(); }
    if (b == SDL_CONTROLLER_BUTTON_B) {
        play_sfx_named(SFX_UI_BACK);
        if (cust_ready[p]) cust_ready[p] = false;
        else { settings_save(); trigger_transition(ST_PLAYER_SELECT); }
    }
}
static void cust_axis(SDL_JoystickID which, int axis, int v) {
    int p = cust_player_of(which);
    if (p < 0) return;
    bool *latch = axis == SDL_CONTROLLER_AXIS_LEFTX ? &cust_latch_x[p] : axis == SDL_CONTROLLER_AXIS_LEFTY ? &cust_latch_y[p] : NULL;
    if (!latch) return;
    if (v > -10000 && v < 10000) { *latch = false; return; }
    if (*latch || (v < 20000 && v > -20000)) return;
    *latch = true;
    if (axis == SDL_CONTROLLER_AXIS_LEFTX) cust_change(p, v > 0 ? +1 : -1); else cust_move(p, v > 0 ? +1 : -1);
}
static void cust_arrow(SDL_Renderer *ren, int cx, int cy, int s, int dir, Uint8 r, Uint8 g, Uint8 b) {   /* filled triangle, dir > 0 points right */
    SDL_SetRenderDrawColor(ren, r, g, b, 255);
    for (int col = 0; col <= s; col++) {
        int hh = s - col, x = dir > 0 ? cx - s + col * 2 : cx + s - col * 2 - 2;
        SDL_Rect q = { x, cy - hh, 2, hh * 2 + 1 };
        SDL_RenderFillRect(ren, &q);
    }
}
static void cust_ellipse(SDL_Renderer *ren, int cx, int cy, int rx, int ry, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {   /* filled, alpha-blended */
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, r, g, b, a);
    for (int dy = -ry; dy <= ry; dy++) {
        float t = (float)dy / (float)ry;
        int hw = (int)(rx * sqrtf(1.0f - t * t) + 0.5f);
        SDL_Rect q = { cx - hw, cy + dy, hw * 2, 1 };
        SDL_RenderFillRect(ren, &q);
    }
}
static void cust_preview(SDL_Renderer *ren, int p, int icx, int icy, int k) {   /* the player's ghost (or Rally-X car / Dig Dug Pooka) looking right, only the walk frames animate */
    const GameTex *gt = game_tex_for(ren);
    if (!gt) return;
    int anim = (int)((SDL_GetTicks() / 130) % 2);
    float sc = (float)k / (float)SPR_SCALE;
    Canvas cv = { .area = { 0, 0, SCREEN_W, SCREEN_H }, .scale = sc, .cam_x = (int)(-icx / sc), .cam_y = (int)(-icy / sc), .is_circle = false };
    if (cos_active(gt, p)) { cos_draw_skin(ren, &cv, gt, cos_active(gt, p), p, 0, 0, 0, anim); return; }
    Spr s = GHOST_SPR(anim, p);   /* heading right */
    blit_spr(ren, &cv, gt->chr, &s, 0, 0);
    cos_draw_hat(ren, &cv, gt, p, 0, 0, 0, 3, 5, false, false);
}
static void draw_customize(SDL_Renderer *ren, const MenuTex *mt) {
    MMTex *t = mm_modern_bg(ren);
    mm_modern_bar(ren, t);
    int n = humans_count();
    const int CW = 262, CH = 446, GAP = 20, X0 = (SCREEN_W - (n * CW + (n - 1) * GAP)) / 2, Y0 = 112;
    static const char *TITLE[2] = { "SKIN", "HAT" };
    for (int i = 0; i < n; i++) {
        SDL_Rect r = { X0 + i * (CW + GAP), Y0, CW, CH };
        int cx = r.x + CW / 2;
        bool rdy = cust_ready[i];
        Uint8 pr = rdy ? 60 : PLAYER_COL[i][0], pg = rdy ? 224 : PLAYER_COL[i][1], pb = rdy ? 70 : PLAYER_COL[i][2];
        menu_pill(ren, r, 24, 6, pr, pg, pb, 255, 24, 13, 6, 255);

        /* spotlight stage: a beam from above, a pool of light on the floor and a round shadow under the character */
        SDL_Rect st = { r.x + 12, r.y + 12, CW - 24, 214 };
        menu_pill(ren, st, 16, 3, 74, 44, 14, 255, 9, 5, 3, 255);
        int fy = st.y + 176, top = st.y + 6;
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        for (int y = top; y < fy; y++) {
            float tt = (float)(y - top) / (float)(fy - top);
            int hw = 16 + (int)(tt * 76.0f);
            SDL_SetRenderDrawColor(ren, 255, 238, 190, 9);
            SDL_Rect q = { cx - hw, y, hw * 2, 1 }; SDL_RenderFillRect(ren, &q);
            hw = 8 + (int)(tt * 40.0f);
            SDL_Rect q2 = { cx - hw, y, hw * 2, 1 }; SDL_RenderFillRect(ren, &q2);
        }
        for (int k = 0; k < 6; k++) cust_ellipse(ren, cx, fy, 98 - k * 13, 24 - k * 3, 255, 236, 170, 26);
        cust_ellipse(ren, cx, fy + 2, 46, 10, 0, 0, 0, 120);
        cust_ellipse(ren, cx, fy + 2, 32, 6, 0, 0, 0, 80);
        cust_preview(ren, i, cx, fy - 51, 7);

        SDL_Rect bd = { st.x + 10, st.y + 10, 58, 30 };   /* player badge */
        menu_pill(ren, bd, 15, 2, PLAYER_COL[i][0], PLAYER_COL[i][1], PLAYER_COL[i][2], 255, PLAYER_COL[i][0], PLAYER_COL[i][1], PLAYER_COL[i][2], 255);
        char pn[4]; snprintf(pn, sizeof pn, "P%d", i + 1);
        draw_text_cf(ren, (float)(bd.x + bd.w / 2), (float)(bd.y + bd.h / 2), 20.0f / FONT_CAP, pn, 24, 12, 4, 255);

        /* SKIN / HAT selectors */
        const char *vals[2];
        vals[0] = cos_skin[i] ? SKIN_NAME[cos_skin[i] - 1] : "None";
        vals[1] = cos_skin[i] ? "Locked" : (cos_hat[i] ? HATS[cos_hat[i] - 1].name : "None");
        for (int row = 0; row < 2; row++) {
            int y0 = r.y + 238 + row * 72;
            bool sel = cust_row[i] == row, locked = row == 1 && cos_skin[i];
            SDL_Rect pl = { r.x + 14, y0, CW - 28, 62 };
            if (sel) menu_pill(ren, pl, 16, 4, 255, 214, 40, 255, 58, 32, 10, 255);
            else     menu_pill(ren, pl, 16, 3, 96, 62, 24, 255, 36, 20, 9, 255);
            Uint8 ar = locked ? 110 : sel ? 255 : 170, ag = locked ? 100 : sel ? 214 : 130, ab = locked ? 90 : sel ? 40 : 70;
            draw_text_cf(ren, (float)cx, (float)(y0 + 13), 16.0f / FONT_CAP, TITLE[row], ar, ag, ab, 255);
            float f = fminf(26.0f / FONT_CAP, fit_f(vals[row], (float)(CW - 120)));
            draw_text_cf(ren, (float)cx, (float)(y0 + 34), f, vals[row], locked ? 130 : 255, locked ? 120 : 255, locked ? 110 : 255, 255);
            if (!locked && cos_any_owned(row == 0 ? cos_own_skin : cos_own_hat, row == 0 ? N_SKINS : N_HATS)) {   /* arrows only when there is something to switch to */
                cust_arrow(ren, pl.x + 24, y0 + 33, 8, -1, ar, ag, ab);
                cust_arrow(ren, pl.x + pl.w - 24, y0 + 33, 8, +1, ar, ag, ab);
            }
        }

        SDL_Rect rp = { r.x + 14, r.y + CH - 58, CW - 28, 44 };
        if (rdy) {
            menu_pill(ren, rp, 22, 3, 90, 235, 100, 255, 26, 110, 36, 255);
            draw_text_cf(ren, (float)cx, (float)(rp.y + rp.h / 2), 26.0f / FONT_CAP, "READY!", 235, 255, 235, 255);
        } else {
            menu_pill(ren, rp, 22, 3, 110, 74, 30, 255, 30, 16, 8, 255);
            draw_text_cf(ren, (float)cx, (float)(rp.y + rp.h / 2), 18.0f / FONT_CAP, "Press A", 170, 140, 90, 255);
        }
    }
    ps_header(ren, mt, "Customize!");
    ps_hint_bar_l(ren, mt, "CHANGE", "READY", "BACK");
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
/* ---- ONLINE screens (same look as the modern-UI player select; used by both UI settings) ---- */
static void on_text(SDL_Renderer *ren, float cx, float cy, float f, const char *s, Uint8 r, Uint8 g, Uint8 b) {   /* centred, dark outline */
    float x = cx - text_wf(s, f) * 0.5f;
    for (int dy = -3; dy <= 3; dy += 3) for (int dx = -3; dx <= 3; dx += 3)
        if (dx || dy) draw_text_f(ren, x + (float)dx, cy + (float)dy, f, s, 24, 10, 4, 255);
    draw_text_f(ren, x, cy, f, s, r, g, b, 255);
}
static void on_line(SDL_Renderer *ren, float cx, float cy, float px, float maxw, const char *s, Uint8 r, Uint8 g, Uint8 b) {   /* plain centred text that shrinks to fit */
    draw_text_cf(ren, cx, cy, fminf(px / FONT_CAP, fit_f(s, maxw)), s, r, g, b, 255);
}
static void on_ghost(SDL_Renderer *ren, int cx, int cy, int sz, int i, bool dim) {   /* outlined ghost in player colour i */
    const GameTex *gt = game_tex_for(ren);
    if (!gt) return;
    Spr gs = GHOST_SPR(3 * 2 + (int)((SDL_GetTicks() / 130) % 2), i);
    SDL_Rect src = { gs.x, gs.y, gs.w, gs.h };
    int th = sz / 25 + 1;
    SDL_SetTextureColorMod(gt->chr, 0, 0, 0);
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        if (!dx && !dy) continue;
        SDL_Rect o = { cx - sz / 2 + dx * th, cy - sz / 2 + dy * th, sz, sz };
        SDL_RenderCopy(ren, gt->chr, &src, &o);
    }
    Uint8 v = dim ? 70 : 255;
    SDL_SetTextureColorMod(gt->chr, v, v, v);
    SDL_Rect d = { cx - sz / 2, cy - sz / 2, sz, sz };
    SDL_RenderCopy(ren, gt->chr, &src, &d);
    SDL_SetTextureColorMod(gt->chr, 255, 255, 255);
}
static void on_pac(SDL_Renderer *ren, const MenuTex *mt, int cx, int cy, int dia) {   /* chomping Pac-Man from the menu sheet */
    if (!mt->sheet) return;
    static const int seq[4] = { 0, 1, 2, 1 };
    const SDL_Rect *src = &SPR_PAC[seq[(SDL_GetTicks() / 110) % 4]];
    SDL_Rect d = { cx - dia / 2, cy - dia / 2, src->w * dia / 82, dia };
    SDL_RenderCopy(ren, mt->sheet, src, &d);
}
static void on_btn(SDL_Renderer *ren, SDL_Rect r, const char *label, bool sel, bool dim) {
    menu_pill(ren, r, 22, 5, sel ? 250 : 24, sel ? 196 : 16, sel ? 0 : 104, 255, 12, 7, 5, 235);
    float f = fminf(40.0f / FONT_CAP, fit_f(label, (float)(r.w - 40)));
    bool white = sel && mm_flash_white();
    Uint8 c = dim ? 110 : sel ? (white ? 255 : 250) : 235, g = dim ? 100 : sel ? (white ? 255 : 196) : 235, b = dim ? 90 : sel ? (white ? 255 : 0) : 235;
    draw_text_cf(ren, (float)(r.x + r.w / 2), (float)(r.y + r.h / 2), f, label, c, g, b, 255);
}
static void on_card_title(SDL_Renderer *ren, float cx, float cy, float px, float maxw, const char *s, bool sel) {
    bool flash = sel && !mm_flash_white();
    on_text(ren, cx, cy, fminf(px / FONT_CAP, fit_f(s, maxw)), s, 255, flash ? 235 : 255, flash ? 40 : 255);
}
static const char *on_goal(char *buf, size_t n) {
    int mz = (net_set_maze < 0 || net_set_maze >= NMAZES) ? 0 : net_set_maze, tg = (net_set_tgt < 0 || net_set_tgt > 2) ? 0 : net_set_tgt;
    int t = (net_set_rules >> 8) & 3;
    snprintf(buf, n, "%s  -  FIRST TO %d,%03d%s%s%s", STAGE_NAME[mz], TARGETS[tg] / 1000, TARGETS[tg] % 1000,
             (net_set_rules & 0xE) ? "  -  REMIX" : "", t == 1 ? "  -  3 MIN" : t == 2 ? "  -  5 MIN" : "",
             (net_is_host && !net_quick) ? "  (- RULES)" : "");
    return buf;
}

/* ================= SHOP + ACHIEVEMENTS screens, and the unlock popup ================= */
static void ach_fmt_int(char *buf, size_t n, int v) {   /* 1,250 */
    if (v >= 1000000) snprintf(buf, n, "%d,%03d,%03d", v / 1000000, v / 1000 % 1000, v % 1000);
    else if (v >= 1000) snprintf(buf, n, "%d,%03d", v / 1000, v % 1000);
    else snprintf(buf, n, "%d", v);
}
static void ach_trophy(SDL_Renderer *ren, int cx, int cy, int s) {   /* placeholder icon for achievements that give nothing: a little gold cup (swap for a sprite any time) */
    int u = s / 10 < 1 ? 1 : s / 10;
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    color(ren, 255, 214, 40);
    SDL_Rect cup = { cx - 3 * u, cy - 4 * u, 6 * u, 4 * u };          SDL_RenderFillRect(ren, &cup);
    SDL_Rect low = { cx - 2 * u, cy,         4 * u, 1 * u };          SDL_RenderFillRect(ren, &low);
    SDL_Rect stem = { cx - u / 2, cy + u, u, 2 * u }; SDL_RenderFillRect(ren, &stem);
    SDL_Rect base = { cx - 2 * u, cy + 3 * u, 4 * u, u };             SDL_RenderFillRect(ren, &base);
    color(ren, 255, 170, 20);
    SDL_Rect hl = { cx - 4 * u, cy - 3 * u, u, 2 * u }, hr = { cx + 3 * u, cy - 3 * u, u, 2 * u };
    SDL_RenderFillRect(ren, &hl); SDL_RenderFillRect(ren, &hr);
    SDL_Rect hl2 = { cx - 4 * u, cy - 3 * u, 2 * u, u }, hr2 = { cx + 2 * u, cy - 3 * u, 2 * u, u };
    SDL_RenderFillRect(ren, &hl2); SDL_RenderFillRect(ren, &hr2);
    color(ren, 255, 244, 170);
    SDL_Rect shine = { cx - 2 * u, cy - 3 * u, u, 2 * u };            SDL_RenderFillRect(ren, &shine);
}
static void ach_icon(SDL_Renderer *ren, int kind, int val, int cx, int cy, int sz) {   /* the art for a reward: pellet, the hat / skin sprite itself, a chat bubble, or the trophy placeholder */
    const GameTex *g = game_tex_for(ren);
    SDL_Texture *tex = NULL; SDL_Rect src = { 0, 0, 1, 1 }; double ang = 0.0; int box = sz;
    if (kind == R_DOTS && g && g->chr) { tex = g->chr; src = (SDL_Rect){ POWER_SPR.x, POWER_SPR.y, POWER_SPR.w, POWER_SPR.h }; box = sz * 6 / 10; }
    else if (kind == R_HAT && g && g->cosm && val >= 1 && val <= N_HATS) { const HatDef *h = &HATS[val - 1]; tex = g->cosm; src = (SDL_Rect){ h->x, h->y, h->w, h->h }; }
    else if (kind == R_SKIN && g && g->cosm && val >= 1 && val <= N_SKINS) {
        const Spr *s = val == SKIN_DIGDUG ? &DD_PAC[0] : val == SKIN_GALAGA ? &GA_SHIP : val == SKIN_PIZZA ? &PZ_PAC[0][0] : &SKIN_SPR[SKIN_PAC];
        tex = g->cosm; src = (SDL_Rect){ s->x, s->y, s->w, s->h }; ang = (val == SKIN_DIGDUG || val == SKIN_PIZZA) ? 0.0 : 90.0;   /* the car and the fighter point up: turn them to face right */
    }
    if (tex) {
        float k = (float)box / (float)(src.w > src.h ? src.w : src.h);
        int w = (int)(src.w * k + 0.5f), h = (int)(src.h * k + 0.5f);
        SDL_Rect d = { cx - w / 2, cy - h / 2, w, h };
        SDL_RenderCopyEx(ren, tex, &src, &d, ang, NULL, SDL_FLIP_NONE);
        return;
    }
    if (kind == R_CHAT) {   /* speech bubble with three dots */
        SDL_Rect b = { cx - sz * 4 / 10, cy - sz * 3 / 10, sz * 8 / 10, sz * 5 / 10 };
        menu_pill(ren, b, b.h / 3, 2, 235, 235, 235, 255, 245, 245, 245, 255);
        SDL_Rect tl = { b.x + b.w / 4, b.y + b.h - 1, sz / 8 + 1, sz / 8 + 1 };
        color(ren, 245, 245, 245); SDL_RenderFillRect(ren, &tl);
        for (int k = -1; k <= 1; k++) cust_ellipse(ren, cx + k * sz / 6, b.y + b.h / 2, sz / 16 + 1, sz / 16 + 1, 60, 60, 70, 255);
        return;
    }
    ach_trophy(ren, cx, cy, sz);
}
static void ach_pellet(SDL_Renderer *ren, int cx, int cy, int sz) { ach_icon(ren, R_DOTS, 0, cx, cy, sz); }   /* the pac dot (power pellet sprite) used as the currency symbol */

/* ---- the popup: slides in from the left, top corner, like a PS4 trophy ---- */
static void ach_draw_popup(SDL_Renderer *ren) {
    if (ach_pop < 0 || ach_pop >= ACH_N) return;
    const AchDef *d = &ACH[ach_pop];
    float k = 1.0f;
    if (ach_pop_t < ACH_POP_IN)                          { k = (float)ach_pop_t / (float)ACH_POP_IN; k = 1.0f - (1.0f - k) * (1.0f - k); }
    else if (ach_pop_t > ACH_POP_IN + ACH_POP_HOLD)      { k = 1.0f - (float)(ach_pop_t - ACH_POP_IN - ACH_POP_HOLD) / (float)ACH_POP_OUT; k = k * k; }
    const int W = 430, H = 92;
    SDL_Rect r = { 14 - (int)((1.0f - k) * (float)(W + 30)), 14, W, H };
    menu_pill(ren, r, 20, 4, 250, 196, 0, 255, 14, 10, 8, 240);
    int icx = r.x + 52, icy = r.y + H / 2;
    cust_ellipse(ren, icx, icy, 36, 36, 250, 196, 0, 255);
    cust_ellipse(ren, icx, icy, 32, 32, 44, 30, 12, 255);
    ach_icon(ren, d->rkind, d->rval, icx, icy, 40);
    float tx = (float)(r.x + 104), mw = (float)(W - 104 - 18);
    draw_text_f(ren, tx, (float)(r.y + 18), 14.0f / FONT_CAP, "ACHIEVEMENT UNLOCKED", 250, 196, 0, 255);
    draw_text_f(ren, tx, (float)(r.y + 44), fminf(28.0f / FONT_CAP, fit_f(d->name, mw)), d->name, 255, 255, 255, 255);
    char rw[48]; ach_reward_text(ach_pop, rw, sizeof rw);
    if (rw[0]) draw_text_f(ren, tx, (float)(r.y + 72), fminf(18.0f / FONT_CAP, fit_f(rw, mw)), rw, 190, 235, 255, 255);
    else       draw_text_f(ren, tx, (float)(r.y + 72), fminf(16.0f / FONT_CAP, fit_f(d->desc, mw)), d->desc, 190, 190, 190, 255);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}

/* ---- controller lost during a local match: the game drops back to the main menu and a banner says which controller it was ---- */
#define DISC_SHOW_MS 6000
static char   disc_l1[64] = "", disc_l2[64] = "";   /* banner text (filled by controller_lost) */
static bool   disc_pending = false;                  /* a controller dropped out: go to the menu as soon as no fade is running */
static bool   disc_show = false;                     /* banner armed; it starts its timer once the main menu is up */
static Uint32 disc_t0 = 0;
static void draw_disc_notice(SDL_Renderer *ren) {
    if (!disc_show) return;
    if (state != ST_MENU) { if (disc_t0) { disc_show = false; disc_t0 = 0; } return; }   /* the player already moved on */
    Uint32 now = SDL_GetTicks();
    if (!disc_t0) disc_t0 = now;
    Uint32 el = now - disc_t0;
    if (el > DISC_SHOW_MS) { disc_show = false; disc_t0 = 0; return; }
    float k = 1.0f;
    if (el < 250) k = (float)el / 250.0f;
    else if (el > DISC_SHOW_MS - 400) k = (float)(DISC_SHOW_MS - el) / 400.0f;
    k = k * k * (3.0f - 2.0f * k);   /* slides in from the top, then back out */
    const int W = 760, H = 116;
    SDL_Rect r = { (SCREEN_W - W) / 2, (int)lerpf(-(float)H - 12.0f, 24.0f, k), W, H };
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_Rect shd = { r.x + 4, r.y + 7, r.w, r.h };
    menu_pill(ren, shd, 26, 1, 0, 0, 0, 110, 0, 0, 0, 110);
    menu_pill(ren, r, 26, 5, MM_RED, 255, MM_NAVY, 248);
    float f1 = fminf(34.0f / FONT_CAP, fit_f(disc_l1, (float)(W - 70))), f2 = fminf(24.0f / FONT_CAP, fit_f(disc_l2, (float)(W - 70)));
    draw_text_cf(ren, (float)(SCREEN_W / 2), (float)(r.y + 44), f1, disc_l1, 250, 196, 0, 255);
    draw_text_cf(ren, (float)(SCREEN_W / 2), (float)(r.y + 88), f2, disc_l2, 255, 255, 255, 255);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}

/* ---- shop screen ---- */
static int shop_page = 0, shop_sel = 0, shop_last = 0, shop_confirm = -1, ach_sel = 0, ach_scroll = 0;
static char shop_msg[48] = ""; static Uint32 shop_msg_t = 0;
#define ACH_VIS 6
static void shop_say(const char *m) { snprintf(shop_msg, sizeof shop_msg, "%s", m); shop_msg_t = SDL_GetTicks(); }
static void shop_enter(void) { shop_page = 0; shop_sel = 0; shop_last = 0; shop_confirm = -1; ach_sel = 0; ach_scroll = 0; shop_msg[0] = 0; }
static void shop_nav(int dx, int dy) {
    int b_sel = shop_sel, b_ach = ach_sel;
    if (shop_page == 0) {
        if (dx && shop_sel < SHOP_N) { shop_sel += dx; if (shop_sel < 0) shop_sel = 0; if (shop_sel > SHOP_N - 1) shop_sel = SHOP_N - 1; shop_last = shop_sel; }
        if (dy > 0 && shop_sel < SHOP_N) shop_sel = SHOP_N;
        if (dy < 0 && shop_sel == SHOP_N) shop_sel = shop_last;
        if (shop_sel != b_sel) { shop_confirm = -1; play_sfx_named(SFX_UI_SCROLL); }
    } else {
        ach_sel += dy + dx * ACH_VIS;
        if (ach_sel < 0) ach_sel = 0;
        if (ach_sel > ACH_N - 1) ach_sel = ACH_N - 1;
        if (ach_sel < ach_scroll) ach_scroll = ach_sel;
        if (ach_sel >= ach_scroll + ACH_VIS) ach_scroll = ach_sel - ACH_VIS + 1;
        if (ach_sel != b_ach) play_sfx_named(SFX_UI_SCROLL);
    }
}
static void shop_button(int b) {
    if (b == SDL_CONTROLLER_BUTTON_DPAD_UP)    shop_nav(0, -1);
    if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN)  shop_nav(0, +1);
    if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT)  shop_nav(-1, 0);
    if (b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) shop_nav(+1, 0);
    if (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER  && shop_page == 1) shop_nav(-1, 0);   /* page up / down through the list */
    if (b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER && shop_page == 1) shop_nav(+1, 0);
    if (b == SDL_CONTROLLER_BUTTON_A) {
        if (shop_page == 1) { play_sfx_named(SFX_UI_BACK); shop_page = 0; return; }
        if (shop_sel == SHOP_N) { play_sfx_named(SFX_UI_SELECT); shop_page = 1; return; }
        if (shop_owned(shop_sel)) { play_sfx_named(SFX_UI_BACK); shop_say("YOU ALREADY OWN THIS"); return; }
        if (ach.dots < SHOP[shop_sel].price) { play_sfx_named(SFX_UI_BACK); shop_say("NOT ENOUGH PAC DOTS"); shop_confirm = -1; return; }
        if (shop_confirm != shop_sel) { shop_confirm = shop_sel; play_sfx_named(SFX_UI_SELECT); return; }   /* first press arms it, second press buys */
        shop_confirm = -1;
        if (shop_buy(shop_sel)) { play_sfx_named(SFX_UI_SELECT); shop_say("PURCHASED!  EQUIP IT IN CUSTOMIZE"); }
    }
    if (b == SDL_CONTROLLER_BUTTON_B) {
        play_sfx_named(SFX_UI_BACK);
        if (shop_confirm >= 0) { shop_confirm = -1; return; }
        if (shop_page == 1) { shop_page = 0; return; }
        ach_flush(); trigger_transition(ST_MENU);
    }
}
static void shop_balance(SDL_Renderer *ren) {   /* wallet, top left */
    SDL_Rect r = { 40, 26, 340, 64 };
    menu_pill(ren, r, 20, 4, 246, 176, 20, 255, 12, 7, 5, 235);
    ach_pellet(ren, r.x + 40, r.y + r.h / 2, 46);
    char n[16], l[32]; ach_fmt_int(n, sizeof n, ach.dots); snprintf(l, sizeof l, "%s", n);
    draw_text_f(ren, (float)(r.x + 76), (float)(r.y + 22), fminf(30.0f / FONT_CAP, fit_f(l, 240.0f)), l, 255, 255, 255, 255);
    draw_text_f(ren, (float)(r.x + 76), (float)(r.y + 48), 15.0f / FONT_CAP, "PAC DOTS", 250, 196, 0, 255);
}
static void shop_card(SDL_Renderer *ren, SDL_Rect r, int i, bool sel) {
    bool own = shop_owned(i), arm = shop_confirm == i, can = ach.dots >= SHOP[i].price;
    bool flash = sel && !mm_flash_white();
    menu_pill(ren, r, 24, 6, sel ? (flash ? 255 : 250) : 110, sel ? (flash ? 235 : 196) : 74, sel ? (flash ? 40 : 0) : 30, 255, 24, 13, 6, 255);
    int cx = r.x + r.w / 2;
    SDL_Rect st = { r.x + 12, r.y + 12, r.w - 24, 190 };   /* spotlight stage */
    menu_pill(ren, st, 16, 3, 74, 44, 14, 255, 9, 5, 3, 255);
    for (int k = 0; k < 5; k++) cust_ellipse(ren, cx, st.y + 150, 100 - k * 15, 22 - k * 3, 255, 236, 170, 26);
    cust_ellipse(ren, cx, st.y + 152, 48, 9, 0, 0, 0, 110);
    ach_icon(ren, SHOP[i].kind, SHOP[i].idx, cx, st.y + 92, 110);
    draw_text_cf(ren, (float)(st.x + 46), (float)(st.y + 20), 15.0f / FONT_CAP, SHOP[i].kind == R_HAT ? "HAT" : "SKIN", 250, 196, 0, 255);
    const char *nm = shop_name(i);
    draw_text_cf(ren, (float)cx, (float)(r.y + 232), fminf(30.0f / FONT_CAP, fit_f(nm, (float)(r.w - 30))), nm, 255, 255, 255, 255);
    SDL_Rect pb = { r.x + 14, r.y + r.h - 62, r.w - 28, 46 };
    if (own) {
        menu_pill(ren, pb, 22, 3, 90, 235, 100, 255, 26, 110, 36, 255);
        draw_text_cf(ren, (float)cx, (float)(pb.y + pb.h / 2), 24.0f / FONT_CAP, "OWNED", 235, 255, 235, 255);
    } else if (arm) {
        menu_pill(ren, pb, 22, 3, 255, 214, 40, 255, 58, 32, 10, 255);
        draw_text_cf(ren, (float)cx, (float)(pb.y + pb.h / 2), fminf(22.0f / FONT_CAP, fit_f("PRESS A TO BUY", (float)(pb.w - 30))), "PRESS A TO BUY", mm_flash_white() ? 255 : 250, mm_flash_white() ? 255 : 196, mm_flash_white() ? 255 : 0, 255);
    } else {
        menu_pill(ren, pb, 22, 3, 110, 74, 30, 255, 30, 16, 8, 255);
        char p[16]; ach_fmt_int(p, sizeof p, SHOP[i].price);
        float f = 28.0f / FONT_CAP, w = text_wf(p, f), x0 = (float)cx - (w + 40.0f) * 0.5f;
        ach_pellet(ren, (int)x0 + 16, pb.y + pb.h / 2, 38);
        draw_text_f(ren, x0 + 40.0f, (float)(pb.y + pb.h / 2), f, p, 255, can ? 255 : 110, can ? 255 : 110, 255);
    }
}
static void draw_shop_main(SDL_Renderer *ren) {
    const int CW = 300, CH = 330, GAP = 40, Y0 = 118;
    int total = SHOP_N * CW + (SHOP_N - 1) * GAP, X0 = (SCREEN_W - total) / 2;
    for (int i = 0; i < SHOP_N; i++) { SDL_Rect r = { X0 + i * (CW + GAP), Y0, CW, CH }; shop_card(ren, r, i, shop_sel == i); }
    int got = ach.stat[STAT_ACH];
    char l[48]; snprintf(l, sizeof l, "ACHIEVEMENTS  %d / %d", got, ACH_N);
    SDL_Rect br = { (SCREEN_W - 620) / 2, 478, 620, 84 };
    bool bsel = shop_sel == SHOP_N, white = bsel && mm_flash_white();
    menu_pill(ren, br, 22, 5, bsel ? 250 : 24, bsel ? 196 : 16, bsel ? 0 : 104, 255, 12, 7, 5, 235);
    ach_trophy(ren, br.x + 56, br.y + br.h / 2, 50);
    draw_text_cf(ren, (float)(br.x + 110 + (br.w - 140) / 2), (float)(br.y + br.h / 2), fminf(36.0f / FONT_CAP, fit_f(l, (float)(br.w - 160))), l,
                 bsel ? (white ? 255 : 250) : 235, bsel ? (white ? 255 : 196) : 235, bsel ? (white ? 255 : 0) : 235, 255);
}
static void draw_ach_list(SDL_Renderer *ren) {
    const int RH = 76, RG = 6, X = 50, W = 1170, Y0 = 136;
    char c[32]; snprintf(c, sizeof c, "%d / %d UNLOCKED", ach.stat[STAT_ACH], ACH_N);
    draw_text_f(ren, (float)(X + W) - text_wf(c, 20.0f / FONT_CAP), 112.0f, 20.0f / FONT_CAP, c, 250, 196, 0, 255);
    for (int k = 0; k < ACH_VIS; k++) {
        int i = ach_scroll + k; if (i >= ACH_N) break;
        const AchDef *d = &ACH[i];
        bool got = ach.got[i], sel = i == ach_sel;
        SDL_Rect r = { X, Y0 + k * (RH + RG), W, RH };
        int cy = r.y + RH / 2;
        if (sel) menu_pill(ren, r, 18, 4, 250, 196, 0, 255, got ? 44 : 26, got ? 30 : 16, got ? 10 : 8, 255);
        else     menu_pill(ren, r, 18, 3, got ? 150 : 80, got ? 110 : 58, got ? 30 : 30, 255, got ? 34 : 18, got ? 22 : 12, got ? 8 : 7, 255);
        int icx = r.x + 46;
        cust_ellipse(ren, icx, cy, 29, 29, got ? 250 : 90, got ? 196 : 80, got ? 0 : 70, 255);
        cust_ellipse(ren, icx, cy, 26, 26, 44, 30, 12, 255);
        ach_icon(ren, d->rkind, d->rval, icx, cy, 34);
        if (!got) cust_ellipse(ren, icx, cy, 26, 26, 0, 0, 0, 150);   /* locked: dimmed */
        float tx = (float)(r.x + 98), mw = 700.0f;
        Uint8 v = got ? 255 : 170;
        draw_text_f(ren, tx, (float)(cy - 15), fminf(26.0f / FONT_CAP, fit_f(d->name, mw)), d->name, v, v, v, 255);
        draw_text_f(ren, tx, (float)(cy + 16), fminf(18.0f / FONT_CAP, fit_f(d->desc, mw)), d->desc, got ? 210 : 140, got ? 210 : 140, got ? 210 : 140, 255);
        float rx = (float)(r.x + W - 26);
        char rw[48]; ach_reward_text(i, rw, sizeof rw);
        if (rw[0]) { float f = fminf(20.0f / FONT_CAP, fit_f(rw, 300.0f)); draw_text_f(ren, rx - text_wf(rw, f), (float)(cy - 14), f, rw, 190, 235, 255, 255); }
        if (got) {
            draw_text_f(ren, rx - text_wf("UNLOCKED", 18.0f / FONT_CAP), (float)(cy + 15), 18.0f / FONT_CAP, "UNLOCKED", 90, 235, 100, 255);
        } else {
            int goal = ach_goal(i), cur = ach.stat[d->stat]; if (cur > goal) cur = goal;
            char pg[32]; char a[16], b2[16]; ach_fmt_int(a, sizeof a, cur); ach_fmt_int(b2, sizeof b2, goal); snprintf(pg, sizeof pg, "%s / %s", a, b2);
            float f = 16.0f / FONT_CAP;
            draw_text_f(ren, rx - text_wf(pg, f), (float)(cy + 8), f, pg, 200, 200, 200, 255);
            SDL_Rect bar = { (int)rx - 220, cy + 22, 220, 8 }, fill = { bar.x, bar.y, (int)(220.0f * (float)cur / (float)goal), 8 };
            color(ren, 60, 40, 20); SDL_RenderFillRect(ren, &bar);
            color(ren, 255, 226, 40); SDL_RenderFillRect(ren, &fill);
        }
    }
    if (ACH_N > ACH_VIS) {   /* scroll bar */
        int th = ACH_VIS * (RH + RG) - RG, bh = th * ACH_VIS / ACH_N, by = Y0 + (th - bh) * ach_scroll / (ACH_N - ACH_VIS);
        SDL_Rect tr = { X + W + 12, Y0, 6, th }, kn = { X + W + 12, by, 6, bh };
        color(ren, 60, 40, 20); SDL_RenderFillRect(ren, &tr);
        color(ren, 250, 196, 0); SDL_RenderFillRect(ren, &kn);
    }
}
static void draw_shop(SDL_Renderer *ren, const MenuTex *mt) {
    MMTex *t = mm_modern_bg(ren);
    mm_modern_bar(ren, t);
    if (shop_page == 0) draw_shop_main(ren); else draw_ach_list(ren);
    shop_balance(ren);
    ps_header(ren, mt, shop_page == 0 ? "Shop" : "Achievements");
    if (shop_page == 0) ps_hint_bar_l(ren, mt, "SELECT", "CONFIRM", "BACK"); else ps_hint_bar_l(ren, mt, "SCROLL", "BACK", "BACK");
    if (shop_msg[0] && SDL_GetTicks() - shop_msg_t < 3000) on_line(ren, 640.0f, 626.0f, 24.0f, 1100.0f, shop_msg, 250, 196, 0);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}

static void on_draw_rank(SDL_Renderer *ren) {   /* rating panel, top left of the online home */
    static const int LIM[6] = { 100, 900, 1100, 1300, 1500, 1700 };
    SDL_Rect r = { 40, 24, 560, 108 };
    menu_pill(ren, r, 20, 4, 246, 176, 20, 255, 12, 7, 5, 235);
    on_ghost(ren, r.x + 52, r.y + r.h / 2, 64, 0, false);
    draw_text_f(ren, (float)(r.x + 100), (float)(r.y + 30), 32.0f / FONT_CAP, prof.name, 255, 255, 255, 255);
    char l[64]; snprintf(l, sizeof l, "%s %d    %d W  %d L", tier(prof.elo), prof.elo, prof.wins, prof.losses);
    draw_text_f(ren, (float)(r.x + 100), (float)(r.y + 64), fminf(22.0f / FONT_CAP, fit_f(l, 430.0f)), l, 250, 196, 0, 255);
    int t = 0; while (t < 4 && prof.elo >= LIM[t + 1]) t++;
    float k = (float)(prof.elo - LIM[t]) / (float)(LIM[t + 1] - LIM[t]);
    if (k < 0.0f) k = 0.0f;
    if (k > 1.0f) k = 1.0f;
    SDL_Rect bar = { r.x + 100, r.y + 84, 430, 10 }, fill = { bar.x, bar.y, (int)(430.0f * k), 10 };
    color(ren, 60, 40, 20); SDL_RenderFillRect(ren, &bar);
    color(ren, 255, 226, 40); SDL_RenderFillRect(ren, &fill);
}

/* Quick Play card art (quickplay.png): Pac-Man above four GamePads. The sheet also holds the wifi icon in three strengths (4 / 3 / 2 bars);
   one is drawn inside each GamePad screen, animated 4 -> 3 -> 2 -> 3 -> 4 bars on a loop. */
static void on_quick_art(SDL_Renderer *ren, const MenuTex *mt, SDL_Rect q) {
    static const SDL_Rect ART = { 46, 108, 628, 312 };   /* Pac-Man + GamePads (the wifi icons sit above this area) */
    static const SDL_Rect WIFI[3] = { { 14, 13, 84, 66 }, { 108, 29, 78, 51 }, { 201, 46, 40, 35 } };   /* 4 bars, 3 bars, 2 bars */
    static const float SCR[4][3] = { { 128.3f, 364.5f, 6.0f }, { 282.0f, 374.5f, 0.0f }, { 434.5f, 374.5f, 0.0f }, { 589.5f, 363.8f, -6.7f } };   /* GamePad screen: centre x, y in the sheet, tilt in degrees */
    static const int SEQ[4] = { 0, 1, 2, 1 };   /* 4, 3, 2, 3 ... and round again to 4 */
    const float S = 0.86f, K = 0.48f * S;
    float ox = q.x + q.w * 0.5f - ART.w * S * 0.5f, oy = (float)q.y + 12.0f;
    SDL_Rect d = { (int)ox, (int)oy, (int)(ART.w * S), (int)(ART.h * S) };
    SDL_RenderCopy(ren, mt->quick, &ART, &d);
    const SDL_Rect *w = &WIFI[SEQ[(SDL_GetTicks() / 280) % 4]];
    for (int i = 0; i < 4; i++) {
        float cx = ox + (SCR[i][0] - ART.x) * S, cy = oy + (SCR[i][1] - ART.y) * S;
        float cw = WIFI[0].w * K, ch = WIFI[0].h * K;   /* the icon cell is the 4-bar size; smaller icons sit on its bottom edge so the dot never moves */
        SDL_Rect dst = { (int)(cx - w->w * K * 0.5f + 0.5f), (int)(cy + ch * 0.5f - w->h * K + 0.5f), (int)(w->w * K + 0.5f), (int)(w->h * K + 0.5f) };
        SDL_Point pivot = { (int)(cx - dst.x), (int)(cy - dst.y) };
        (void)cw;
        SDL_RenderCopyEx(ren, mt->quick, w, &dst, (double)SCR[i][2], &pivot, SDL_FLIP_NONE);
    }
}
static void on_draw_home(SDL_Renderer *ren, const MenuTex *mt) {
    SDL_Rect q = { 70, 164, 636, 436 };
    SDL_Rect side[3] = { { 746, 164, 464, 132 }, { 746, 316, 464, 132 }, { 746, 468, 464, 132 } };
    ps_card_frame(ren, q, on_blend[0]);
    if (mt->quick) on_quick_art(ren, mt, q);
    else {
    on_pac(ren, mt, q.x + 116, q.y + 142, 124);
    for (int i = 0; i < 4; i++) on_ghost(ren, q.x + 262 + i * 98, q.y + 142 + (on_sel == 0 ? (int)(4.0f * sinf((float)SDL_GetTicks() * 0.01f + (float)i)) : 0), 104, i, false);
    }
    on_card_title(ren, (float)(q.x + q.w / 2), (float)(q.y + 322), 78.0f, 560.0f, "QUICK PLAY", on_sel == 0);
    on_line(ren, (float)(q.x + q.w / 2), (float)(q.y + 396), 24.0f, 560.0f, "RANKED  -  2 TO 4 PLAYERS", 255, 255, 255);
    ps_card_rays(ren, q, on_blend[0]);
    static const char *LBL[3] = { "PLAY WITH FRIENDS", "RANKINGS", "SETTINGS" };
    for (int i = 0; i < 3; i++) {
        ps_card_frame(ren, side[i], on_blend[i + 1]);
        on_ghost(ren, side[i].x + 62, side[i].y + side[i].h / 2, 60, (i + 1) % 4, false);
        on_card_title(ren, (float)(side[i].x + 280), (float)(side[i].y + side[i].h / 2), 34.0f, 310.0f, LBL[i], on_sel == i + 1);
    }
}

static void on_draw_friends(SDL_Renderer *ren) {
    SDL_Rect a = { 190, 180, 410, 390 }, b = { 680, 180, 410, 390 };
    ps_card_frame(ren, a, on_blend[0]);
    on_ghost(ren, a.x + 140, a.y + 140, 130, 0, false); on_ghost(ren, a.x + 270, a.y + 140, 130, 1, false);
    on_card_title(ren, (float)(a.x + a.w / 2), (float)(a.y + 310), 42.0f, 360.0f, "CREATE ROOM", on_sel == 0);
    ps_card_frame(ren, b, on_blend[1]);
    for (int i = 0; i < NET_CODE_LEN; i++) {
        SDL_Rect k = { b.x + 55 + i * 78, b.y + 100, 66, 80 };
        menu_pill(ren, k, 12, 4, 250, 196, 0, 255, 12, 7, 5, 240);
        on_text(ren, (float)(k.x + k.w / 2), (float)(k.y + k.h / 2), 40.0f / FONT_CAP, "?", 255, 255, 255);
    }
    on_card_title(ren, (float)(b.x + b.w / 2), (float)(b.y + 310), 42.0f, 360.0f, "ENTER CODE", on_sel == 1);
    ps_card_rays(ren, on_sel ? b : a, on_blend[on_sel ? 1 : 0]);
}

static void on_slot(SDL_Renderer *ren, SDL_Rect r, int i) {
    const NetSlot *s = &net_slots[i];
    bool used = s->used, me = s->me;
    if (net_quick && !net_sess) used = false;
    if (net_quick && (net_browsing || net_status != NET_IN_LOBBY) && i == 0) used = me = true;   /* still searching: show yourself */
    if (used) ps_card_frame(ren, r, me ? 1.0f : 0.0f);
    else menu_pill(ren, r, 26, 5, 90, 55, 20, 255, 12, 7, 5, 225);
    ps_label(ren, r.x + r.w / 2, r.y + 30, i + 1, false);
    on_ghost(ren, r.x + r.w / 2, r.y + 104, 96, i, !used);
    if (!used) { on_line(ren, (float)(r.x + r.w / 2), (float)(r.y + r.h - 50), 22.0f, 190.0f, net_quick ? "SEARCHING" : "OPEN", 170, 150, 130); return; }
    PInfo *p = net_browsing ? NULL : pinfo_get(net_ids[i]);
    const char *name = me ? prof.name : p ? p->name : s->name;
    on_text(ren, (float)(r.x + r.w / 2), (float)(r.y + 166), fminf(28.0f / FONT_CAP, fit_f(name, 190.0f)), name, 255, 255, 255);
    int elo = me ? prof.elo : p ? p->elo : 1000;
    char rk[32]; snprintf(rk, sizeof rk, "%s %d", tier(elo), elo);
    on_line(ren, (float)(r.x + r.w / 2), (float)(r.y + 193), 18.0f, 196.0f, rk, 255, 255, 255);
    const char *st = net_quick ? (me ? "YOU" : "") : i == 0 ? (me ? "YOU - HOST" : "HOST") : (p && p->ready) ? "READY" : "NOT READY";
    if (st[0]) on_text(ren, (float)(r.x + r.w / 2), (float)(r.y + 219), 20.0f / FONT_CAP, st, 255, 235, 0);
}

static void on_draw_lobby(SDL_Renderer *ren) {
    const int W = 224, GAP = 24, X0 = (SCREEN_W - (4 * W + 3 * GAP)) / 2;
    char buf[96];
    if (net_quick) {
        static const char *DOTS[4] = { "", ".", "..", "..." };
        const char *head; char t[48];
        Uint32 now = SDL_GetTicks();
        if (net_start_t) head = "HERE WE GO!";
        else if (net_count_end) { int left = net_count_end > now ? (int)((net_count_end - now + 999) / 1000) : 0; snprintf(t, sizeof t, "MATCH STARTS IN %d", left); head = t; }
        else { snprintf(t, sizeof t, "FINDING PLAYERS%s", DOTS[(now / 350) % 4]); head = t; }
        on_text(ren, 640.0f, 178.0f, 52.0f / FONT_CAP, head, 255, 235, 40);
        for (int i = 0; i < NPLAYERS; i++) { SDL_Rect r = { X0 + i * (W + GAP), 248, W, 260 }; on_slot(ren, r, i); }
        if (!net_browsing && net_status == NET_IN_LOBBY) on_line(ren, 640.0f, 560.0f, 30.0f, 1000.0f, on_goal(buf, sizeof buf), 255, 255, 255);
        return;
    }
    on_line(ren, 640.0f, 118.0f, 24.0f, 600.0f, "ROOM CODE", 255, 255, 255);
    for (int i = 0; i < NET_CODE_LEN; i++) {
        SDL_Rect r = { 640 - (4 * 96 + 3 * 16) / 2 + i * 112, 138, 96, 96 };
        menu_pill(ren, r, 18, 5, 250, 196, 0, 255, 12, 7, 5, 240);
        char c[2] = { net_code[i] ? net_code[i] : '-', 0 };
        on_text(ren, (float)(r.x + r.w / 2), (float)(r.y + r.h / 2), 60.0f / FONT_CAP, c, 255, 255, 255);
    }
    for (int i = 0; i < NPLAYERS; i++) { SDL_Rect r = { X0 + i * (W + GAP), 256, W, 234 }; on_slot(ren, r, i); }
    on_line(ren, 640.0f, 520.0f, 24.0f, 1000.0f, on_goal(buf, sizeof buf), 255, 255, 255);
    SDL_Rect a = { 440, 540, 400, 64 };
    if (net_is_host) on_btn(ren, a, "START MATCH", true, net_player_count() < 2 || !all_ready());
    else on_btn(ren, a, my_ready ? "READY!  (A CANCELS)" : "READY UP", true, false);
}

static void on_draw_records(SDL_Renderer *ren) {
    SDL_Rect a = { 300, 132, 330, 52 }, b = { 650, 132, 330, 52 };
    on_btn(ren, a, "LEADERBOARD", rec_tab == 0, false);
    on_btn(ren, b, "MY MATCHES", rec_tab == 1, false);
    int n = rec_tab ? prof.hist_n : board_n;
    if (n > 8) n = 8;
    if (!n) on_line(ren, 640.0f, 380.0f, 30.0f, 900.0f, rec_tab ? "NO MATCHES YET - TRY QUICK PLAY" : net_status == NET_CONNECTING ? "CONNECTING..." : "NO RANKED PLAYERS YET", 210, 210, 210);
    for (int i = 0; i < n; i++) {
        SDL_Rect r = { 190, 200 + i * 50, 900, 44 };
        bool me = !rec_tab && board[i].uid == prof.uid;
        menu_pill(ren, r, 14, 3, me ? 255 : 120, me ? 226 : 70, me ? 40 : 20, 255, 12, 7, 5, 230);
        char l[96];
        if (!rec_tab) snprintf(l, sizeof l, "%d.  %s    %s %d    %dW %dL", i + 1, board[i].name, tier(board[i].elo), board[i].elo, board[i].wins, board[i].losses);
        else {
            const Hist *h = &prof.hist[i]; char res[24], rt[24];
            if (h->place) snprintf(res, sizeof res, "PLACE %d OF %d", h->place, h->players); else snprintf(res, sizeof res, "LEFT MATCH");
            if (h->rated) snprintf(rt, sizeof rt, "RATING %+d", h->delta); else snprintf(rt, sizeof rt, "CASUAL");
            snprintf(l, sizeof l, "%s    %d PTS    %s", res, h->score, rt);
        }
        on_line(ren, 640.0f, (float)(r.y + 22), 24.0f, 860.0f, l, 255, me ? 235 : 255, me ? 40 : 255);
    }
}

static void on_draw_settings(SDL_Renderer *ren) {
    static const char *LBL[2] = { "CHANGE NAME", "QUICK CHAT" };
    for (int i = 0; i < 2; i++) {
        SDL_Rect r = { 290, 200 + i * 188, 700, 160 };
        ps_card_frame(ren, r, on_blend[i]);
        on_ghost(ren, r.x + 80, r.y + 80, 80, i + 2, false);
        on_card_title(ren, (float)(r.x + 400), (float)(r.y + 56), 44.0f, 500.0f, LBL[i], on_sel == i);
        on_line(ren, (float)(r.x + 400), (float)(r.y + 126), 24.0f, 500.0f, i == 0 ? prof.name : "CHOOSE YOUR 8 MESSAGES", 255, 255, 255);
    }
}

static void on_draw_chat(SDL_Renderer *ren) {
    static const char KEY[4] = { 'A', 'B', 'X', 'Y' };
    if (chat_picking) {
        char head[48]; snprintf(head, sizeof head, "MESSAGE FOR  %c  THEN  %c", chat_slot < 4 ? 'L' : 'R', KEY[chat_slot % 4]);
        on_line(ren, 640.0f, 130.0f, 26.0f, 600.0f, head, 255, 235, 40);
        for (int i = 0; i < CHAT_N; i++) {
            SDL_Rect r = { 35 + (i / 8) * 415, 156 + (i % 8) * 56, 395, 48 };
            on_btn(ren, r, chat_owned(i) ? CHAT[i] : "LOCKED", i == chat_choice, !chat_owned(i));
        }
        return;
    }
    for (int col = 0; col < 2; col++) {
        on_line(ren, (float)(375 + col * 530), 165.0f, 30.0f, 400.0f, col ? "PRESS R, THEN..." : "PRESS L, THEN...", 255, 235, 40);
        for (int row = 0; row < 4; row++) {
            int i = col * 4 + row;
            SDL_Rect r = { 130 + col * 530, 200 + row * 96, 490, 80 };
            char l[40]; snprintf(l, sizeof l, "%c   %s", KEY[row], CHAT[chat_pick[i]]);
            on_btn(ren, r, l, i == chat_slot, false);
        }
    }
}

static void draw_online(SDL_Renderer *ren, const MenuTex *mt) {
    MMTex *t = mm_modern_bg(ren);
    mm_modern_bar(ren, t);
    const char *title = "ONLINE", *tip = "";
    if (on_page == ON_HOME) { on_draw_rank(ren); on_draw_home(ren, mt); }
    else if (on_page == ON_FRIENDS) {
        title = "Friends"; on_draw_friends(ren);
        if (net_status == NET_CONNECTING) tip = "JOINING THE ROOM...    B CANCELS";
    } else if (on_page == ON_HOST) {
        title = net_quick ? "Quick Play" : "Friend Room"; on_draw_lobby(ren);
        if (net_status == NET_CONNECTING && !net_quick) tip = "CONNECTING TO THE SERVER...";
        else if (net_quick) tip = net_browsing || net_status != NET_IN_LOBBY ? "B CANCELS" : "L / R QUICK CHAT     B LEAVES";
        else tip = net_is_host ? "X STAGE     Y SCORE     L / R QUICK CHAT" : "WAITING FOR THE HOST     L / R QUICK CHAT";
    } else if (on_page == ON_RECORDS) { title = "Rankings"; on_draw_records(ren); }
    else if (on_page == ON_SETTINGS) { title = "Settings"; on_draw_settings(ren); }
    else {
        static char chat_tip[64];
        title = "Quick Chat"; on_draw_chat(ren);
        if (chat_picking && !chat_owned(chat_choice)) { snprintf(chat_tip, sizeof chat_tip, "UNLOCK WITH THE ACHIEVEMENT: %s", ach_chat_hint(chat_choice)); tip = chat_tip; }
    }

    bool msg = net_msg[0] && SDL_GetTicks() - net_msg_t < 4000;
    if (msg) on_line(ren, 640.0f, 628.0f, 24.0f, 1100.0f, net_msg, 250, 196, 0);
    else if (tip[0]) on_line(ren, 640.0f, 628.0f, 22.0f, 1100.0f, tip, 210, 210, 210);
    if (on_page != ON_HOME) {   /* small connection badge, top left (only where a connection matters) */
        if (on_page == ON_HOST || on_page == ON_RECORDS || net_status != NET_IDLE) {
            SDL_Rect bd = { 40, 38, 300, 50 };
            menu_pill(ren, bd, 14, 3, 246, 176, 20, 255, 12, 7, 5, 235);
            bool live = net_status == NET_IN_LOBBY && NET_ENABLED;
            SDL_Rect dot = { bd.x + 18, bd.y + 17, 16, 16 };
            if (live) color(ren, 40, 200, 60); else color(ren, 232, 30, 36);
            SDL_RenderFillRect(ren, &dot);
            draw_text_f(ren, (float)(bd.x + 46), (float)(bd.y + 25), 22.0f / FONT_CAP, NET_ENABLED ? (live ? "ONLINE" : net_status == NET_CONNECTING ? "CONNECTING..." : "NOT CONNECTED") : "PREVIEW - NO SERVER", 235, 235, 235, 255);
        }
    }
    ps_header(ren, mt, title);
    ps_hint_bar(ren, mt);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
static void ui_grad_number(SDL_Renderer *ren, int cx, int y, int px, const char *s);   /* the yellow -> orange -> red pellet-counter number (defined with the game UI) */
static void draw_score_menu_modern(SDL_Renderer *ren, const MenuTex *mt) {   /* same layout as the player select, cards show the target in the in-game pellet-counter number style */
MMTex *t = mm_modern_bg(ren);
mm_modern_bar(ren, t);
bool keep_dig = dig_suppress; dig_suppress = false;   /* use the in-game numbers.png digits here */
const int W = 300, H = 224, GAP = 40, X0 = (SCREEN_W - (3 * W + 2 * GAP)) / 2, Y0 = 240;
int px = 8;   /* one number size for all three cards: the widest ("15,000") has to fit inside the black pill */
while (px > 2 && text_width("15,000", px) > W - 36 - 56) px--;
for (int i = 0; i < 3; i++) {
SDL_Rect r = { X0 + i * (W + GAP), Y0, W, H };
float b = sc_blend[i];
ps_card_frame(ren, r, b);
SDL_Rect pill = { r.x + 18, r.y + 26, r.w - 36, 100 };   /* black pill with the gold rim, like the pellet counter */
menu_pill(ren, pill, 23, 6, 250, 188, 0, 255, 0, 0, 0, 255);
char buf[16]; snprintf(buf, sizeof buf, "%d,%03d", TARGETS[i] / 1000, TARGETS[i] % 1000);
ui_grad_number(ren, pill.x + pill.w / 2, pill.y + (pill.h - 7 * px) / 2, px, buf);
if (b < 0.98f) menu_pill(ren, pill, 23, 0, 0, 0, 0, 0, 0, 0, 0, (Uint8)(130.0f * (1.0f - b)));   /* unselected cards are dimmed */
{   /* "POINTS" label in the lower band, white with a dark outline like the 1P..4P labels */
const char *lab = "POINTS"; float lf = 1.9f, lw = text_wf(lab, lf); int lcx = r.x + r.w / 2, lcy = r.y + r.h * 77 / 100;
for (int dy = -2; dy <= 2; dy += 2) for (int dx = -2; dx <= 2; dx += 2) { if (!dx && !dy) continue; draw_text_f(ren, (float)lcx - lw * 0.5f + (float)dx, (float)(lcy + dy), lf, lab, 24, 10, 4, 255); }
draw_text_f(ren, (float)lcx - lw * 0.5f, (float)lcy, lf, lab, 255, 255, 255, 255);
}
ps_card_rays(ren, r, b);
}
dig_suppress = keep_dig;
ps_header(ren, mt, "Choose a Score!");
ps_hint_bar(ren, mt);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
/* ---- stage select art: ONE sheet (contact_sheet.png) holds all eight maze pictures.
   stg_sheet_* = the full sheet (big preview card, filtered when scaled);
   stg_icons_* = a small atlas built once at load by box-filtering each tile down to STG_ICON px, so the list icons are crisp 1:1 copies
   (a plain 10x bilinear downscale of thin neon walls would shimmer on the Wii U GPU) ---- */
#define STG_ICON 48
static SDL_Texture *stg_sheet_tv, *stg_sheet_drc, *stg_icons_tv, *stg_icons_drc;   /* zero-initialised (NULL) */
static int stg_icon_w[NMAZES], stg_icon_h[NMAZES];
static void stg_box_scale(SDL_Surface *src, SDL_Rect sr, SDL_Surface *dst, int dx, int dy, int dw, int dh) {
for (int y = 0; y < dh; y++) {
int y0 = sr.y + y * sr.h / dh, y1 = sr.y + (y + 1) * sr.h / dh; if (y1 <= y0) y1 = y0 + 1;
for (int x = 0; x < dw; x++) {
int x0 = sr.x + x * sr.w / dw, x1 = sr.x + (x + 1) * sr.w / dw; if (x1 <= x0) x1 = x0 + 1;
unsigned r = 0, g = 0, b = 0, n = 0;
for (int yy = y0; yy < y1; yy++) {
const Uint8 *p = (const Uint8 *)src->pixels + (size_t)yy * src->pitch + (size_t)x0 * 4;
for (int xx = x0; xx < x1; xx++, p += 4) { r += p[0]; g += p[1]; b += p[2]; n++; }
}
r = r * 3 / (2 * n); g = g * 3 / (2 * n); b = b * 3 / (2 * n);   /* x1.5: averaging thin bright lines with black would otherwise dim them */
Uint8 *q = (Uint8 *)dst->pixels + (size_t)(dy + y) * dst->pitch + (size_t)(dx + x) * 4;
q[0] = (Uint8)(r > 255 ? 255 : r); q[1] = (Uint8)(g > 255 ? 255 : g); q[2] = (Uint8)(b > 255 ? 255 : b); q[3] = 255;
}
}
}
static void load_modern_thumbs(void) {
SDL_Surface *raw = IMG_Load("fs:/vol/content/contact_sheet.png");
if (!raw) return;   /* missing file: the stage select falls back to a mini map drawn from the maze table */
SDL_Surface *src = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGBA32, 0);
SDL_FreeSurface(raw);
if (!src) return;
SDL_Surface *atlas = SDL_CreateRGBSurfaceWithFormat(0, STG_ICON * NMAZES, STG_ICON, 32, SDL_PIXELFORMAT_RGBA32);
if (atlas) {
SDL_memset(atlas->pixels, 0, (size_t)atlas->pitch * (size_t)atlas->h);
for (int i = 0; i < NMAZES; i++) {
const SDL_Rect *sr = &STG_SRC[i];
float k = fminf((float)STG_ICON / (float)sr->w, (float)STG_ICON / (float)sr->h);
int w = (int)((float)sr->w * k + 0.5f), h = (int)((float)sr->h * k + 0.5f);
w = w < 1 ? 1 : w > STG_ICON ? STG_ICON : w;
h = h < 1 ? 1 : h > STG_ICON ? STG_ICON : h;
stg_icon_w[i] = w; stg_icon_h[i] = h;
stg_box_scale(src, *sr, atlas, i * STG_ICON, 0, w, h);
}
}
for (int r = 0; r < 2; r++) {
SDL_Renderer *ren = r ? drcRen : tvRen;
SDL_Texture *sheet = SDL_CreateTextureFromSurface(ren, src);
SDL_Texture *icons = atlas ? SDL_CreateTextureFromSurface(ren, atlas) : NULL;
if (sheet) { SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(sheet, SDL_ScaleModeLinear); }
if (icons) { SDL_SetTextureBlendMode(icons, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(icons, SDL_ScaleModeNearest); }
if (r) { stg_sheet_drc = sheet; stg_icons_drc = icons; } else { stg_sheet_tv = sheet; stg_icons_tv = icons; }
}
SDL_FreeSurface(src);
if (atlas) SDL_FreeSurface(atlas);
}
static void free_modern_thumbs(void) {
if (stg_sheet_tv)  { SDL_DestroyTexture(stg_sheet_tv);  stg_sheet_tv  = NULL; }
if (stg_sheet_drc) { SDL_DestroyTexture(stg_sheet_drc); stg_sheet_drc = NULL; }
if (stg_icons_tv)  { SDL_DestroyTexture(stg_icons_tv);  stg_icons_tv  = NULL; }
if (stg_icons_drc) { SDL_DestroyTexture(stg_icons_drc); stg_icons_drc = NULL; }
}
/* fallback when contact_sheet.png is missing: a mini map drawn from the maze table in the stage's colour */
static void draw_maze_fallback(SDL_Renderer *ren, int mi, int ccx, int top, int maxw, int maxh) {
const int cols = MAZE_COLS[mi], rows = MAZE_ROWS[mi];
int sz = (int)fminf((float)maxw / (float)cols, (float)maxh / (float)rows); if (sz < 1) sz = 1;
int ox = ccx - sz * cols / 2, oy = top + (maxh - sz * rows) / 2;
for (int y = 0; y < rows; y++) for (int x = 0; x < cols; x++) {
char c = MAZES[mi][y][x];
SDL_Rect r = { ox + x * sz, oy + y * sz, sz, sz };
if (c == '#') { SDL_SetRenderDrawColor(ren, STAGE_COL[mi][0], STAGE_COL[mi][1], STAGE_COL[mi][2], 255); SDL_RenderFillRect(ren, &r); }
else if (c == '.' || c == 'o') { SDL_SetRenderDrawColor(ren, 222, 222, 255, 255); SDL_Rect q = { r.x + sz / 2 - 1, r.y + sz / 2 - 1, c == 'o' ? 4 : 2, c == 'o' ? 4 : 2 }; SDL_RenderFillRect(ren, &q); }
}
}
static void stage_stats(int mi, int *dots, int *pows) {   /* pellet counts shown under the preview, counted once from the maze table */
static int cd[NMAZES], cp[NMAZES]; static bool ok[NMAZES];
if (!ok[mi]) {
int d = 0, p = 0;
for (int y = 0; y < MAZE_ROWS[mi]; y++) for (int x = 0; x < MAZE_COLS[mi]; x++) { char c = MAZES[mi][y][x]; if (c == '.') d++; else if (c == 'o') p++; }
cd[mi] = d; cp[mi] = p; ok[mi] = true;
}
*dots = cd[mi]; *pows = cp[mi];
}
static Uint8 stg_lerp(int a, int b, float t) { return (Uint8)(a + (int)((float)(b - a) * t)); }
/* ---- stage select, MODERN UI.
   Left: a big preview card of the highlighted stage (glow + rim in the stage's own colour, name, pellet counts) that pops in when you change stage.
   Right: the orange settings-style panel with one row per stage: framed map icon + name; the highlighted row turns navy with a yellow
   border, flashes its text, slides inwards and gets a chomping Pac-Man pointer. ---- */
static void draw_maze_menu_modern(SDL_Renderer *ren, const MenuTex *mt) {
const bool tvr = (ren == tvRen);
SDL_Texture *sheet = tvr ? stg_sheet_tv : stg_sheet_drc, *icons = tvr ? stg_icons_tv : stg_icons_drc;
mm_modern_bg(ren);
const int px0 = SCREEN_W - MM_PANEL_W;   /* panel left edge */
{   /* the settings bar: orange panel + red divider, same colours as the OPTIONS panel on the title screen */
SDL_Rect p = { px0, 0, MM_PANEL_W, SCREEN_H }, d = { px0 - MM_DIV_W, 0, MM_DIV_W, SCREEN_H };
color(ren, MM_ORANGE); SDL_RenderFillRect(ren, &p);
color(ren, MM_RED);    SDL_RenderFillRect(ren, &d);
}
{   /* preview card */
const Uint8 *sc = STAGE_COL[maze_idx];
const float bl = stg_blend[maze_idx];
SDL_Rect card = { (px0 - MM_DIV_W - 500) / 2, 104, 500, 520 };
int ccx = card.x + card.w / 2;
char buf[64];
snprintf(buf, sizeof buf, "STAGE %d / %d", maze_idx + 1, NMAZES);
mm_text(ren, (float)card.x + 6.0f, 66.0f, 28.0f / FONT_CAP, buf, 250, 196, 0);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);   /* soft glow: three fading rings around the card */
for (int g = 3; g >= 1; g--) {
SDL_Rect gr = { card.x - g * 6, card.y - g * 6, card.w + g * 12, card.h + g * 12 };
menu_pill(ren, gr, 26 + g * 6, 6, sc[0], sc[1], sc[2], (Uint8)(26 + (3 - g) * 28), 0, 0, 0, 0);
}
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
menu_pill(ren, card, 26, 6, sc[0], sc[1], sc[2], 255, 0, 0, 0, 255);   /* black body, rim in the stage colour */
const int strip_h = 104;
SDL_Rect box = { card.x + 24, card.y + 22, card.w - 48, card.h - 44 - strip_h };
if (sheet) {
const SDL_Rect *src = &STG_SRC[maze_idx];
float k = fminf((float)box.w / (float)src->w, (float)box.h / (float)src->h) * (0.93f + 0.07f * bl);   /* pop-in */
int dw = (int)((float)src->w * k), dh = (int)((float)src->h * k);
SDL_Rect d = { box.x + (box.w - dw) / 2, box.y + (box.h - dh) / 2, dw, dh };
SDL_SetTextureAlphaMod(sheet, (Uint8)(110.0f + 145.0f * bl));
SDL_SetTextureBlendMode(sheet, SDL_BLENDMODE_BLEND);
SDL_RenderCopy(ren, sheet, src, &d);
SDL_SetTextureAlphaMod(sheet, 255);
} else {
draw_maze_fallback(ren, maze_idx, ccx, box.y, box.w, box.h);
}
{   /* name strip */
SDL_SetRenderDrawColor(ren, sc[0], sc[1], sc[2], 255);
SDL_Rect ln = { card.x + 22, card.y + card.h - strip_h, card.w - 44, 3 }; SDL_RenderFillRect(ren, &ln);
const char *nm = STAGE_NAME[maze_idx];
float nf = fit_f(nm, (float)(card.w - 70)); if (nf > 40.0f / FONT_CAP) nf = 40.0f / FONT_CAP;
mm_text(ren, (float)ccx - text_wf(nm, nf) * 0.5f, (float)(card.y + card.h - strip_h + 36), nf, nm, 255, 255, 255);
int dots, pows; stage_stats(maze_idx, &dots, &pows);
snprintf(buf, sizeof buf, "%d DOTS   %d POWER PELLETS", dots, pows);
float inf = fit_f(buf, (float)(card.w - 70)); if (inf > 22.0f / FONT_CAP) inf = 22.0f / FONT_CAP;
draw_text_cf(ren, (float)ccx, (float)(card.y + card.h - 28), inf, buf, 250, 196, 0, 255);
}
}
{   /* the list */
const int rx0 = px0 + 28, rw = MM_PANEL_W - 56 - 16;
const float tf = fminf(fit_f("Spooky Spaceship", (float)(rw - 74 - 52)), 28.0f / FONT_CAP);
static const int pseq[4] = { 0, 1, 2, 1 };
for (int i = 0; i < NMAZES; i++) {
const float bl = stg_blend[i];
const bool sel = (i == maze_idx);
SDL_Rect r = { rx0 + (int)(16.0f * bl), 110 + 62 * i, rw, 58 };
menu_pill(ren, r, 16, 4,
stg_lerp(176, 250, bl), stg_lerp(80, 196, bl), stg_lerp(14, 0, bl), 255,
stg_lerp(176, 24, bl),  stg_lerp(80, 16, bl),  stg_lerp(14, 104, bl), 255);
{   /* map icon: 1 px frame in the stage colour around a black square, the picture 1:1 from the pre-scaled atlas */
SDL_Rect fr = { r.x + 9, r.y + (r.h - STG_ICON) / 2 - 1, STG_ICON + 2, STG_ICON + 2 };
SDL_SetRenderDrawColor(ren, STAGE_COL[i][0], STAGE_COL[i][1], STAGE_COL[i][2], 255); SDL_RenderFillRect(ren, &fr);
SDL_Rect in = { fr.x + 1, fr.y + 1, STG_ICON, STG_ICON };
SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderFillRect(ren, &in);
if (icons && stg_icon_w[i] > 0) {
SDL_Rect s2 = { i * STG_ICON, 0, stg_icon_w[i], stg_icon_h[i] };
SDL_Rect d2 = { in.x + (STG_ICON - stg_icon_w[i]) / 2, in.y + (STG_ICON - stg_icon_h[i]) / 2, stg_icon_w[i], stg_icon_h[i] };
Uint8 m = sel ? 255 : 190;
SDL_SetTextureColorMod(icons, m, m, m);
SDL_RenderCopy(ren, icons, &s2, &d2);
SDL_SetTextureColorMod(icons, 255, 255, 255);
}
}
bool white = sel && mm_flash_white();
float tx = (float)(r.x + 9 + STG_ICON + 2 + 16);
draw_text_f(ren, tx, (float)(r.y + r.h / 2), tf, STAGE_NAME[i], white ? 255 : sel ? 250 : 255, white ? 255 : sel ? 196 : 236, white ? 255 : sel ? 0 : 205, 255);
if (sel && mt->sheet) {   /* chomping Pac-Man pointer, facing the text */
const SDL_Rect *ps = &SPR_PAC[pseq[(SDL_GetTicks() / 110) % 4]];
const float dia = 34.0f;
SDL_Rect pd = { r.x + r.w - 16 - (int)((float)ps->w * dia / 82.0f), r.y + (r.h - (int)dia) / 2, (int)((float)ps->w * dia / 82.0f), (int)dia };
SDL_RenderCopyEx(ren, mt->sheet, ps, &pd, 0.0, NULL, SDL_FLIP_HORIZONTAL);
}
}
}
ps_header(ren, mt, "Select a Stage!");
ps_hint_bar(ren, mt);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
static void draw_setup(SDL_Renderer *ren, const MenuTex *mt) {
    static const char *NAME[OPT_N] = { "REMIX", "TURBO FINISH", "GHOST RADAR", "BOUNTY", "TIME LIMIT" };
    static const char *HELP[OPT_N + 1] = { "Turns all three rules below on or off.", "Everyone speeds up for the last dots.", "Every 20 seconds the ghosts see further.", "Catching the leader pays 800 extra.", "Most points wins when time runs out.", "Ready when you are!" };
    static const char *TIME[3] = { "OFF", "3 MIN", "5 MIN" };
    mm_modern_bg(ren);
    char buf[96]; snprintf(buf, sizeof buf, "%s   %d PLAYERS   GOAL %d", STAGE_NAME[maze_idx], player_count, TARGETS[target_idx]);
    draw_text_cf(ren, 640.0f, 160.0f, 1.5f, buf, 255, 255, 255, 255);
    int rules = cfg[OPT_TURBO] + cfg[OPT_RADAR] + cfg[OPT_BOUNTY];
    for (int i = 0; i < OPT_N; i++) {
        float y = 220.0f + 62.0f * (float)i; bool sel = setup_sel == i;
        const char *v = i == OPT_TIME ? TIME[cfg[i]] : i == OPT_REMIX ? (rules == 3 ? "ON" : rules ? "CUSTOM" : "OFF") : cfg[i] ? "ON" : "OFF";
        mm_text(ren, 300.0f, y, 1.8f, NAME[i], 255, sel ? 255 : 196, sel ? 255 : 0);
        snprintf(buf, sizeof buf, sel ? "<  %s  >" : "%s", v);
        mm_text(ren, 740.0f, y, 1.8f, buf, 255, 255, 255);
    }
    draw_text_cf(ren, 640.0f, 530.0f, 1.2f, HELP[setup_sel], 250, 196, 0, 255);
    SDL_Rect go = { 490, 562, 300, 70 };
    menu_pill(ren, go, 30, 6, 250, 188, 0, 255, setup_sel == OPT_N ? 200 : 0, setup_sel == OPT_N ? 40 : 0, 0, 255);
    draw_text_cf(ren, 640.0f, 597.0f, 2.2f, "START", 255, 255, 255, 255);
    ps_header(ren, mt, "Match Setup");
    ps_hint_bar(ren, mt);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
typedef struct { bool com, pac, claimed; int player, ghost; } Seat;
static void build_seats(Seat out[NPLAYERS]) {
int humans = humans_count();
int com_ghost[NGHOSTS], ncom = 0, next_com = 0;
for (int i = 0; i < NGHOSTS; i++) if (ghost_is_cpu[i]) com_ghost[ncom++] = i;
for (int s = 0; s < NPLAYERS; s++) {
int p = slot_player(s, humans);
Seat *e = &out[s];
memset(e, 0, sizeof *e);
e->player = p < 0 ? s : p; e->ghost = -1;
if (p >= 0) {
e->pac = (p == pac_player);
if (!e->pac) {
for (int i = 0; i < NGHOSTS && e->ghost < 0; i++) if (ghost_player[i] == p && !ghost_is_cpu[i]) e->ghost = i;
for (int i = 0; i < NGHOSTS && e->ghost < 0; i++) if (ghost_player[i] == p) e->ghost = i;
}
} else {
e->com = true;
if (next_com < ncom) {
int j = com_ghost[next_com++];
e->ghost = j;
}
}
}
}
#define PAN_S 4
static const Uint8 PAN_DARK[4][3] = { { 184, 0, 0 }, { 0, 48, 136 }, { 128, 0, 80 }, { 0, 64, 0 } };
static const short PAN_DIG_X[10] = { 78, 85, 93, 101, 109, 117, 78, 85, 93, 101 };
static const short PAN_DIG_Y[10] = { 34, 34, 34, 34, 34, 34, 43, 43, 43, 43 };
static void pan_blit(SDL_Renderer *ren, SDL_Texture *tex, int sx, int sy, int sw, int sh, int dx, int dy, int ox, int oy) {
SDL_Rect src = { sx, sy, sw, sh };
SDL_Rect dst = { ox + (dx - 1) * PAN_S, oy + (dy - 1) * PAN_S, sw * PAN_S, sh * PAN_S };
SDL_RenderCopy(ren, tex, &src, &dst);
}
static void pan_fill(SDL_Renderer *ren, int dx, int dy, int w, int h, Uint8 r, Uint8 g, Uint8 b, int ox, int oy) {
SDL_Rect dst = { ox + (dx - 1) * PAN_S, oy + (dy - 1) * PAN_S, w * PAN_S, h * PAN_S };
color(ren, r, g, b); SDL_RenderFillRect(ren, &dst);
}
static void pan_digits(SDL_Renderer *ren, SDL_Texture *tex, const char *s, int dx, int dy, int pitch,
Uint8 r, Uint8 g, Uint8 b, int ox, int oy) {
SDL_SetTextureColorMod(tex, r, g, b);
for (int i = 0; s[i]; i++) {
int d = s[i] - '0'; if (d < 0 || d > 9) continue;
pan_blit(ren, tex, PAN_DIG_X[d], PAN_DIG_Y[d], 6, 7, dx + i * pitch, dy, ox, oy);
}
SDL_SetTextureColorMod(tex, 255, 255, 255);
}
static void draw_gamepad_panel(SDL_Renderer *ren, int ox, int oy) {
const GameTex *g = game_tex_for(ren);
char buf[16];
if (!g) {
SDL_Rect r = { ox, oy, 72 * PAN_S, 160 * PAN_S };
color(ren, 248, 168, 64); SDL_RenderFillRect(ren, &r);
snprintf(buf, sizeof buf, "%d", TARGETS[target_idx]);
draw_text_center(ren, ox + r.w / 2, oy + 20, 4, buf, 0, 0, 0);
return;
}
SDL_Texture *tex = g->norm;
pan_blit(ren, tex, 1, 1, 72, 160, 1, 1, ox, oy);
int target = TARGETS[target_idx]; if (target > 99999) target = 99999;
snprintf(buf, sizeof buf, "%d", target);
int n = (int)strlen(buf);
pan_fill(ren, 21, 17, 32, 9, 248, 216, 0, ox, oy);
pan_digits(ren, tex, buf, 21 + (32 - 6 * n) / 2, 17, 6, 0, 0, 0, ox, oy);
Seat seats[NPLAYERS]; build_seats(seats);
for (int k = 0; k < NPLAYERS; k++) {
const Seat *st = &seats[k];
int by = 33 + 32 * k;
bool is_com = st->com;
if (is_com) {
pan_fill(ren, 2, by - 1, 70, 31, 248, 168, 64, ox, oy);
if (st->claimed) {
SDL_SetTextureColorMod(tex, PLAYER_COL[st->player][0], PLAYER_COL[st->player][1], PLAYER_COL[st->player][2]);
pan_blit(ren, tex, 78, 1, 68, 28, 3, by, ox, oy);
SDL_SetTextureColorMod(tex, 255, 255, 255);
pan_blit(ren, tex, 77 + 19 * st->player, 53, 17, 16, 5, by + 6, ox, oy);
} else {
pan_blit(ren, tex, 78, 1, 68, 28, 3, by, ox, oy);
}
} else {
if (st->pac)             pan_blit(ren, tex, 77 + 19 * st->player, 71, 17, 16, 5, by + 8, ox, oy);
else if (st->ghost >= 0) pan_blit(ren, tex, 77 + 19 * st->player, 53, 17, 16, 5, by + 8, ox, oy);
pan_fill(ren, 25, by + 11, 39, 9, PAN_DARK[st->player][0], PAN_DARK[st->player][1], PAN_DARK[st->player][2], ox, oy);
int sc = score[st->player]; if (sc > 99999) sc = 99999;
snprintf(buf, sizeof buf, "%05d", sc);
pan_digits(ren, tex, buf, 26, by + 12, 8, 255, 255, 255, ox, oy);
}
}
}
#define UI_BG_SCALE 2
#define UI_BG_SPEED 22   /* px/s the TV background drifts toward the top right (each axis) */
static const SDL_Rect UI_BG_TILE   = {   1,   1, 256, 256 };
static const SDL_Rect UI_SCORE_BOX = { 300, 328, 130,  78 };
static const SDL_Rect UI_PNUM[4]   = {
{ 266, 211, 38, 41 }, { 316, 211, 47, 41 },
{ 369, 210, 48, 42 }, { 422, 211, 48, 41 },
};
static const SDL_Rect UI_PAUSE_SPR = { 2, 331, 293, 72 };     /* PAUSE lettering */
static SDL_Texture *tex_pnum_white[4] = { NULL };
static SDL_Texture *tex_pnum_white_drc[4] = { NULL };   /* textures belong to ONE renderer, so the gamepad needs its own copies */
static SDL_Texture *tex_ui_drc = NULL;
static SDL_Texture *pnum_tex(SDL_Renderer *ren, int p) { return ren == drcRen ? tex_pnum_white_drc[p] : tex_pnum_white[p]; }
static SDL_Texture *ui_tex(SDL_Renderer *ren) { return ren == drcRen ? tex_ui_drc : tex_ui_tv; }
static bool sheet_cluster(const SDL_Surface *s, int sx, int sy, int gx, int gy, SDL_Rect *out) {
const int W = s->w, H = s->h;
const Uint8 *px = (const Uint8 *)s->pixels;
int fx = -1, fy = -1;
for (int r = 0; r <= 48 && fx < 0; r++)
for (int dy = -r; dy <= r && fx < 0; dy++)
for (int dx = -r; dx <= r; dx++) {
if (abs(dx) != r && abs(dy) != r) continue;
int x = sx + dx, y = sy + dy;
if (x < 0 || y < 0 || x >= W || y >= H) continue;
if (px[(size_t)y * s->pitch + (size_t)x * 4 + 3] > 24) { fx = x; fy = y; break; }
}
if (fx < 0) return false;
Uint8 *seen  = (Uint8 *)SDL_calloc((size_t)W * H, 1);
int   *stack = (int *)SDL_malloc(sizeof(int) * (size_t)W * H);
if (!seen || !stack) { SDL_free(seen); SDL_free(stack); return false; }
int sp = 0, minx = fx, maxx = fx, miny = fy, maxy = fy;
stack[sp++] = fy * W + fx; seen[fy * W + fx] = 1;
while (sp > 0) {
int idx = stack[--sp], x = idx % W, y = idx / W;
if (x < minx) minx = x;
if (x > maxx) maxx = x;
if (y < miny) miny = y;
if (y > maxy) maxy = y;
for (int dy = -gy; dy <= gy; dy++) {
int ny = y + dy; if (ny < 0 || ny >= H) continue;
for (int dx = -gx; dx <= gx; dx++) {
int nx = x + dx; if (nx < 0 || nx >= W) continue;
int ni = ny * W + nx;
if (seen[ni] || px[(size_t)ny * s->pitch + (size_t)nx * 4 + 3] <= 24) continue;
seen[ni] = 1; stack[sp++] = ni;
}
}
}
SDL_free(seen); SDL_free(stack);
out->x = minx; out->y = miny; out->w = maxx - minx + 1; out->h = maxy - miny + 1;
return true;
}
static SDL_Rect ui_com_rect = { 421, 277, 49, 19 };
static SDL_Texture *make_white_tex(SDL_Renderer *ren, SDL_Surface *s, SDL_Rect r) {
SDL_Surface *t = SDL_CreateRGBSurfaceWithFormat(0, r.w, r.h, 32, SDL_PIXELFORMAT_RGBA32);
if (!t) return NULL;
for (int y = 0; y < r.h; y++) {
const Uint8 *src = (const Uint8 *)s->pixels + (size_t)(r.y + y) * s->pitch + (size_t)r.x * 4;
Uint8 *dst = (Uint8 *)t->pixels + (size_t)y * t->pitch;
for (int x = 0; x < r.w; x++, src += 4, dst += 4) {
dst[0] = dst[1] = dst[2] = 255;
dst[3] = src[3];
}
}
SDL_Texture *tx = SDL_CreateTextureFromSurface(ren, t);
SDL_FreeSurface(t);
if (tx) SDL_SetTextureBlendMode(tx, SDL_BLENDMODE_BLEND);
return tx;
}
static void load_ui_sheet(const char *path) {
SDL_Surface *raw = IMG_Load(path);
if (!raw) { SDL_Log("load_ui_sheet: cannot open %s", path); return; }
SDL_Surface *s = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGBA32, 0);
SDL_FreeSurface(raw);
if (!s) return;
SDL_Rect r;
if (sheet_cluster(s, 445, 287, 8, 2, &r) && r.w >= 30 && r.w <= 90 && r.h >= 10 && r.h <= 40) ui_com_rect = r;
tex_ui_tv = SDL_CreateTextureFromSurface(tvRen, s);
tex_ui_drc = drcRen ? SDL_CreateTextureFromSurface(drcRen, s) : NULL;
if (tex_ui_drc) SDL_SetTextureBlendMode(tex_ui_drc, SDL_BLENDMODE_BLEND);
for (int i = 0; i < 4; i++) {
tex_pnum_white[i] = make_white_tex(tvRen, s, UI_PNUM[i]);
tex_pnum_white_drc[i] = drcRen ? make_white_tex(drcRen, s, UI_PNUM[i]) : NULL;
}
SDL_FreeSurface(s);
}
static void ui_disc(SDL_Renderer *ren, int cx, int cy, int r) {
for (int y = -r; y <= r; y++) {
int hw = (int)sqrtf((float)(r * r - y * y));
SDL_Rect s = { cx - hw, cy + y, hw * 2 + 1, 1 };
SDL_RenderFillRect(ren, &s);
}
}
static void ui_text(SDL_Renderer *ren, int x, int y, int px, const char *s,
Uint8 fr, Uint8 fg, Uint8 fb, Uint8 orr, Uint8 og, Uint8 ob) {
SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H };
int o = px >= 4 ? 2 : 1;
for (int dy = -1; dy <= 1; dy += 2) for (int dx = -1; dx <= 1; dx += 2) draw_text(ren, &all, x + dx * o, y + dy * o, px, s, orr, og, ob);
draw_text(ren, &all, x, y, px, s, fr, fg, fb);
}
static void ui_pnum(SDL_Renderer *ren, int cx, int cy, int h, int p, Uint8 cr, Uint8 cg, Uint8 cb) {
if (p < 0) {
SDL_Texture *uit = ui_tex(ren);
if (uit) {
int w = h * 13 / 10, hh = w * ui_com_rect.h / ui_com_rect.w;
SDL_Rect dst = { cx - w / 2, cy - hh / 2, w, hh };
SDL_RenderCopy(ren, uit, &ui_com_rect, &dst);
} else {
SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H };
draw_text(ren, &all, cx - text_width("COM", 4) / 2, cy - 14, 4, "COM", 105, 105, 105);
}
return;
}
if (p > 3) p = 3;
SDL_Texture *pt = pnum_tex(ren, p);
if (!pt) {
char b[8]; snprintf(b, sizeof b, "P%d", p + 1);
ui_text(ren, cx - text_width(b, 4) / 2, cy - 14, 4, b, cr, cg, cb, 0, 0, 0);
return;
}
int w = UI_PNUM[p].w * h / UI_PNUM[p].h;
SDL_Rect dst = { cx - w / 2, cy - h / 2, w, h };
SDL_SetTextureColorMod(pt, cr, cg, cb);
SDL_RenderCopy(ren, pt, NULL, &dst);
SDL_SetTextureColorMod(pt, 255, 255, 255);
}

static float fx_clamp(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
static Uint8 fx_lerp8(float a, float b, float t) { return (Uint8)(a + (b - a) * fx_clamp(t) + 0.5f); }
/* number with the vertical yellow -> orange -> red gradient, dark outline and soft orange glow */
static void ui_grad_number(SDL_Renderer *ren, int cx, int y, int px, const char *s) {
SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H };
SDL_Texture *ft = font_ready ? font_for(ren) : NULL;
int w = text_width(s, px), x = cx - w / 2, H = 7 * px;
if (ft) SDL_SetTextureAlphaMod(ft, 60);
for (int dy = -4; dy <= 4; dy += 2) for (int dx = -4; dx <= 4; dx += 2) {
if (!dx && !dy) continue;
draw_text(ren, &all, x + dx, y + dy, px, s, 255, 110, 0);
}
if (ft) SDL_SetTextureAlphaMod(ft, 255);
for (int dy = -2; dy <= 2; dy += 2) for (int dx = -2; dx <= 2; dx += 2) {
if (!dx && !dy) continue;
draw_text(ren, &all, x + dx, y + dy, px, s, 120, 18, 0);
}
for (int b = -2; b < H + 3; b += 2) {
float t = fx_clamp((float)b / (float)H);
Uint8 r, g, bl = 0;
if (t < 0.45f) { float k = t / 0.45f;          r = fx_lerp8(255, 255, k); g = fx_lerp8(218, 150, k); }
else           { float k = (t - 0.45f) / 0.55f; r = fx_lerp8(255, 205, k); g = fx_lerp8(150, 40, k); }
SDL_Rect clip = { x - 10, y + b, w + 20, 2 };
draw_text(ren, &clip, x, y, px, s, r, g, bl);
}
}
static void fx_star(SDL_Renderer *ren, float fx, float fy, float L, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
int cx = (int)fx, cy = (int)fy, l = (int)L; if (l < 2) l = 2;
int m = l / 2 + 1, c = l / 3 + 1;
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
SDL_SetRenderDrawColor(ren, r, g, b, (Uint8)(a / 2));
SDL_Rect h1 = { cx - l, cy - 1, 2 * l + 1, 2 }, v1 = { cx - 1, cy - l, 2, 2 * l + 1 };
SDL_RenderFillRect(ren, &h1); SDL_RenderFillRect(ren, &v1);
SDL_SetRenderDrawColor(ren, r, g, b, a);
SDL_Rect h2 = { cx - m, cy - 2, 2 * m + 1, 4 }, v2 = { cx - 2, cy - m, 4, 2 * m + 1 };
SDL_RenderFillRect(ren, &h2); SDL_RenderFillRect(ren, &v2);
SDL_SetRenderDrawColor(ren, 255, 255, 255, a);
SDL_Rect cc = { cx - c, cy - c, 2 * c + 1, 2 * c + 1 };
SDL_RenderFillRect(ren, &cc);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
/* sparkles that spiral outwards and fade, centred on (cx, cy) - TV UI only, never drawn in the maze */
static void draw_fruit_sparkles(SDL_Renderer *ren, int cx, int cy) {
if (fruit_fx_t <= 0) return;
const float TAU = 6.2831853f;
float t = 1.0f - (float)fruit_fx_t / (float)FRUIT_FX_FRAMES;
static const Uint8 COL[3][3] = { { 255, 255, 255 }, { 255, 240, 110 }, { 255, 184, 255 } };
for (int ring = 0; ring < 2; ring++) {
int n = ring ? 10 : 14;
for (int i = 0; i < n; i++) {
for (int tr = 0; tr < 3; tr++) {
float tt = t - tr * 0.045f; if (tt < 0.0f) continue;
float e = 1.0f - (1.0f - tt) * (1.0f - tt) * (1.0f - tt);
float rad = 6.0f + e * (ring ? 700.0f : 860.0f);
float ang = (float)i * TAU / (float)n + (ring ? 0.35f : 0.0f) + e * TAU * (ring ? -0.9f : 1.15f);
float sz = (ring ? 12.0f : 16.0f) * (0.45f + 1.1f * e) * (1.0f - 0.22f * tr);
float al = 255.0f * (1.0f - tt * tt * tt) * (tr == 0 ? 1.0f : tr == 1 ? 0.55f : 0.28f);
const Uint8 *c = COL[(i + ring) % 3];
fx_star(ren, cx + cosf(ang) * rad, cy + sinf(ang) * rad, sz, c[0], c[1], c[2], (Uint8)(al < 0 ? 0 : al));
}
}
}
}

/* gold rays that burst out of the catch point inside the catching ghost's TV circle */
static void draw_catch_rays(SDL_Renderer *ren, SDL_Rect clip, int cx, int cy) {
const int DUR = 46;
int el = DEATH_TOTAL - death_timer;
if (el < 0 || el >= DUR) return;
const float TAU = 6.2831853f;
float t = (float)el / (float)DUR, e = 1.0f - (1.0f - t) * (1.0f - t);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
SDL_RenderSetClipRect(ren, &clip);
const int N = 12;
for (int i = 0; i < N; i++) {
float ang = (float)i * TAU / (float)N + 0.13f + e * 0.18f;
float len = ((i & 1) ? 44.0f : 62.0f) * (0.30f + 0.70f * e);
float r0 = 24.0f + 24.0f * e;
int steps = (int)(len / 2.0f); if (steps < 1) steps = 1;
float ca = cosf(ang), sa = sinf(ang);
for (int k = 0; k <= steps; k++) {
float f = (float)k / (float)steps, rad = r0 + f * len;
int w = (int)(8.0f - 6.0f * f + 0.5f); if (w < 2) w = 2;
float al = 120.0f * (1.0f - t * t);
SDL_SetRenderDrawColor(ren, fx_lerp8(255, 225, f), fx_lerp8(205, 140, f), fx_lerp8(40, 0, f), (Uint8)(al < 0 ? 0 : al));
SDL_Rect d = { cx + (int)(ca * rad) - w / 2, cy + (int)(sa * rad) - w / 2, w, w };
SDL_RenderFillRect(ren, &d);
}
}
SDL_RenderSetClipRect(ren, NULL);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
static void ui_gold_text(SDL_Renderer *ren, int x, int y, int px, const char *s, Uint8 a) {
SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H };
SDL_Texture *ft = font_ready ? font_for(ren) : NULL;
int w = text_width(s, px), H = 7 * px;
if (ft) SDL_SetTextureAlphaMod(ft, a);
for (int dy = -3; dy <= 3; dy += 3) for (int dx = -3; dx <= 3; dx += 3) {
if (!dx && !dy) continue;
draw_text(ren, &all, x + dx, y + dy, px, s, 70, 45, 0);
}
for (int b = -2; b < H + 3; b += 2) {
float t = fx_clamp((float)b / (float)H);
SDL_Rect clip = { x - 10, y + b, w + 20, 2 };
draw_text(ren, &clip, x, y, px, s, fx_lerp8(255, 255, t), fx_lerp8(252, 200, t), fx_lerp8(185, 0, t));
}
if (ft) SDL_SetTextureAlphaMod(ft, 255);
}
/* "EXCELLENT" card shown on the TV when a ghost catches Pac-Man: gold-tinted dim over the normal UI, then the card */
static void draw_excellent(SDL_Renderer *ren) {
int lead = death_freeze < EXCELLENT_LEAD ? death_freeze : EXCELLENT_LEAD;   /* can't start before the catch itself */
int el = DEATH_TOTAL - death_timer - (death_freeze - lead);
if (el < 0) return;
float fin = fx_clamp((float)el / 30.0f), fout = fx_clamp((float)death_timer / 22.0f);
float f = fin < fout ? fin : fout;
if (f <= 0.0f) return;
f = f * f * (3.0f - 2.0f * f);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
for (int y = 0; y < SCREEN_H; y += 6) {
float t = (float)y / (float)SCREEN_H;
SDL_SetRenderDrawColor(ren, fx_lerp8(25, 130, t), fx_lerp8(14, 75, t), 0, (Uint8)(175.0f * f));
SDL_Rect b = { 0, y, SCREEN_W, 6 };
SDL_RenderFillRect(ren, &b);
}
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
Uint8 a = (Uint8)(255.0f * f);
float sc = 0.92f + 0.08f * f;
int bw = (int)(580 * sc), bh = (int)(170 * sc);
SDL_Rect box = { SCREEN_W / 2 - bw / 2, SCREEN_H / 2 - bh / 2, bw, bh };
menu_pill(ren, box, 28, 7, 255, 140, 0, a, 0, 0, 0, a);
int cy = box.y + box.h / 2;
int p = winner;
Uint8 pr = 130, pg = 130, pb = 130;
if (p >= 0 && p < NPLAYERS) { pr = PLAYER_COL[p][0]; pg = PLAYER_COL[p][1]; pb = PLAYER_COL[p][2]; } else p = -1;
int isz = (int)(92 * sc), pw = (int)(64 * sc);
int right_w = isz + 14 + pw;
int tx = box.x + 38, avail = box.w - 38 - 34 - right_w - 20, px = 7;
while (px > 3 && text_width("EXCELLENT", px) > avail) px--;
ui_gold_text(ren, tx, cy - 7 * px / 2, px, "EXCELLENT", a);
SDL_Rect ic = { box.x + box.w - 34 - right_w, cy - isz / 2, isz, isz };
menu_pill(ren, ic, 20, 6, pr, pg, pb, a, pr / 3, pg / 3, pb / 3, a);
const GameTex *gt = game_tex_for(ren);
if (gt) {
Spr gs = GHOST_SPR(3 * 2 + 0, p >= 0 ? p : NEUTRAL_ROW);
SDL_Texture *tex = (p < 0 && gt->chr_gray) ? gt->chr_gray : gt->chr;
float k = (float)(isz - 24) / (float)(14 * SPR_SCALE);
int icx = ic.x + ic.w / 2, icy = ic.y + ic.h / 2;
Canvas cv = { .area = { 0, 0, SCREEN_W, SCREEN_H }, .scale = k, .cam_x = (int)(-icx / k), .cam_y = (int)(-icy / k), .is_circle = false };
SDL_SetTextureAlphaMod(tex, a);
blit_spr(ren, &cv, tex, &gs, 0, 0);
SDL_SetTextureAlphaMod(tex, 255);
}
int ph = (int)(58 * sc);
int pcx = ic.x + ic.w + 14 + pw / 2, pcy = cy + 8;
SDL_Texture *pnt = (p >= 0) ? pnum_tex(ren, p) : NULL;
if (pnt) SDL_SetTextureAlphaMod(pnt, a);
ui_pnum(ren, pcx, pcy, ph, p, pr, pg, pb);
if (pnt) SDL_SetTextureAlphaMod(pnt, 255);
}
/* ---- GAME CLEARED screen (match won): gold dim over the frozen game UI, "GAME CLEARED!!" sprite spins/zooms in, quick sparkles ---- */
#define GC_DIM_FRAMES   10    /* gold gradient fade-in */
#define GC_SPIN_START   4     /* banner starts here... */
#define GC_SPIN_FRAMES  20    /* ...and finishes its spin + zoom this many frames later (60 fps, so ~0.33 s) */
#define GC_W            1040  /* banner width on screen */
#define GC_CY           330   /* banner centre y */
static const SDL_Rect SPR_GAME_CLEARED = { 1, 271, 372, 47 };   /* in ui_sheet.png */
static float gc_hash(unsigned n) {
n = n * 747796405u + 2891336453u;
n = ((n >> ((n >> 28) + 4)) ^ n) * 277803737u;
n = (n >> 22) ^ n;
return (float)(n & 0xFFFFu) / 65535.0f;
}
static void draw_game_cleared(SDL_Renderer *ren) {
int t = over_timer;
float dim = fx_clamp((float)t / (float)GC_DIM_FRAMES);
dim = dim * dim * (3.0f - 2.0f * dim);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);   /* same gold gradient as the EXCELLENT card */
for (int y = 0; y < SCREEN_H; y += 6) {
float k = (float)y / (float)SCREEN_H;
SDL_SetRenderDrawColor(ren, fx_lerp8(25, 130, k), fx_lerp8(14, 75, k), 0, (Uint8)(175.0f * dim));
SDL_Rect b = { 0, y, SCREEN_W, 6 };
SDL_RenderFillRect(ren, &b);
}
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
float p = fx_clamp((float)(t - GC_SPIN_START) / (float)GC_SPIN_FRAMES);
if (t < GC_SPIN_START) return;
float inv = 1.0f - p;
float ease = 1.0f - inv * inv * inv;                                 /* fast start, soft stop */
float back = 1.0f + 2.2f * (p - 1.0f) * (p - 1.0f) * (p - 1.0f) + 1.2f * (p - 1.0f) * (p - 1.0f);   /* overshoots ~10% then settles */
float scale = back * fx_clamp(p * 4.0f + 0.05f);
if (p >= 1.0f) scale = 1.0f;
double angle = -(double)(1.0f - ease) * 720.0;                         /* two quick turns that unwind into place */
Uint8 alpha = (Uint8)(255.0f * fx_clamp(p * 5.0f));
int bw = (int)(GC_W * scale), bh = (int)(GC_W * (float)SPR_GAME_CLEARED.h / (float)SPR_GAME_CLEARED.w * scale);
SDL_Rect box = { SCREEN_W / 2 - GC_W / 2, GC_CY - (int)(GC_W * (float)SPR_GAME_CLEARED.h / (float)SPR_GAME_CLEARED.w) / 2,
GC_W, (int)(GC_W * (float)SPR_GAME_CLEARED.h / (float)SPR_GAME_CLEARED.w) };
SDL_Texture *ut = ui_tex(ren);
if (ut && bw > 0 && bh > 0) {
SDL_Rect dst = { SCREEN_W / 2 - bw / 2, GC_CY - bh / 2, bw, bh };
SDL_Rect src = SPR_GAME_CLEARED;
SDL_ScaleMode old_sm = SDL_ScaleModeNearest;
SDL_GetTextureScaleMode(ut, &old_sm);
SDL_SetTextureScaleMode(ut, SDL_ScaleModeLinear);   /* smooth when scaled up */
SDL_SetTextureAlphaMod(ut, alpha);
SDL_RenderCopyEx(ren, ut, &src, &dst, angle, NULL, SDL_FLIP_NONE);
SDL_SetTextureAlphaMod(ut, 255);
SDL_SetTextureScaleMode(ut, old_sm);
} else if (bw > 0) {
ui_gold_text(ren, SCREEN_W / 2 - text_width("GAME CLEARED!!", 10) / 2, GC_CY - 35, 10, "GAME CLEARED!!", alpha);
}
/* landing burst: stars shoot out sideways from the banner centre */
int tl = t - (GC_SPIN_START + GC_SPIN_FRAMES);
if (tl >= 0 && tl < 16) {
float q = (float)tl / 16.0f, e = 1.0f - (1.0f - q) * (1.0f - q);
for (int i = 0; i < 14; i++) {
float ang = (float)i * 6.2831853f / 14.0f + 0.2f;
float rx = e * (GC_W * 0.55f), ry = e * 120.0f;
float sz = 16.0f * (1.0f - q) + 3.0f;
fx_star(ren, SCREEN_W / 2 + cosf(ang) * rx, GC_CY + sinf(ang) * ry, sz, 255, (i & 1) ? 240 : 255, (i & 1) ? 110 : 255, (Uint8)(255.0f * (1.0f - q * q)));
}
}
/* quick twinkles over the lettering: short cycles (14-22 frames) at fresh random spots each time */
int ts0 = GC_SPIN_START + GC_SPIN_FRAMES - 6;
if (t >= ts0) {
for (int i = 0; i < 26; i++) {
int period = 14 + (i * 5) % 9, phase = (i * 7) % period;
int tt = t - ts0 - phase; if (tt < 0) continue;
unsigned cyc = (unsigned)(tt / period);
float ph = (float)(tt % period) / (float)period, pulse = sinf(3.14159265f * ph);
float sx = (float)box.x + (gc_hash((unsigned)i * 131u + cyc * 977u + 1u) * 1.04f - 0.02f) * (float)box.w;
float sy = (float)box.y + (gc_hash((unsigned)i * 313u + cyc * 619u + 2u) * 1.5f - 0.25f) * (float)box.h;
float sz = (6.0f + 12.0f * gc_hash((unsigned)i * 57u + cyc * 31u + 3u)) * pulse;
if (sz < 2.0f) continue;
bool gold = (i + (int)cyc) % 3 == 0;
fx_star(ren, sx, sy, sz, 255, gold ? 235 : 255, gold ? 110 : 255, (Uint8)(255.0f * pulse));
}
}
/* small prompt once the screen has settled */
if (t > 90 && (t / 30) % 2 == 0) {
SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H };
draw_text(ren, &all, SCREEN_W / 2 - text_width("PRESS A FOR THE MENU", 3) / 2 + 2, 560 + 2, 3, "PRESS A FOR THE MENU", 40, 20, 0);
draw_text(ren, &all, SCREEN_W / 2 - text_width("PRESS A FOR THE MENU", 3) / 2, 560, 3, "PRESS A FOR THE MENU", 255, 240, 160);
}
}
/* red gradient + dark outline + drop shadow, same recipe as ui_gold_text */
static void ui_red_text(SDL_Renderer *ren, int x, int y, int px, const char *s, Uint8 a) {
SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H };
SDL_Texture *ft = font_ready ? font_for(ren) : NULL;
int w = text_width(s, px), H = 7 * px;
if (ft) SDL_SetTextureAlphaMod(ft, a);
draw_text(ren, &all, x + px, y + px, px, s, 20, 0, 0);
for (int dy = -3; dy <= 3; dy += 3) for (int dx = -3; dx <= 3; dx += 3) {
if (!dx && !dy) continue;
draw_text(ren, &all, x + dx, y + dy, px, s, 60, 0, 0);
}
for (int b = -2; b < H + 3; b += 2) {
float t = fx_clamp((float)b / (float)H);
SDL_Rect clip = { x - 10, y + b, w + 20, 2 };
draw_text(ren, &clip, x, y, px, s, fx_lerp8(255, 200, t), fx_lerp8(120, 10, t), fx_lerp8(100, 10, t));
}
if (ft) SDL_SetTextureAlphaMod(ft, 255);
}
/* solo: GAME OVER card (dark red gradient + vignette, red title, gold-rimmed score panel, bobbing ghosts; same timing as GAME CLEARED) */
static void draw_game_over(SDL_Renderer *ren) {
int t = over_timer;
float dim = fx_clamp((float)t / 20.0f);
SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H };
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
for (int y = 0; y < SCREEN_H; y += 6) {
float k = (float)y / (float)SCREEN_H;
SDL_SetRenderDrawColor(ren, fx_lerp8(22, 125, k), fx_lerp8(0, 12, k), fx_lerp8(8, 18, k), (Uint8)(205.0f * dim));
SDL_Rect b = { 0, y, SCREEN_W, 6 };
SDL_RenderFillRect(ren, &b);
}
for (int i = 0; i < 8; i++) {   /* vignette: dark frame that thickens towards the edges */
Uint8 a = (Uint8)((14 + i * 5) * dim);
SDL_SetRenderDrawColor(ren, 0, 0, 0, a);
int m = (8 - i) * 14;
SDL_Rect l = { 0, 0, m, SCREEN_H }, r = { SCREEN_W - m, 0, m, SCREEN_H }, tp = { 0, 0, SCREEN_W, m / 2 }, bt = { 0, SCREEN_H - m / 2, SCREEN_W, m / 2 };
SDL_RenderFillRect(ren, &l); SDL_RenderFillRect(ren, &r); SDL_RenderFillRect(ren, &tp); SDL_RenderFillRect(ren, &bt);
}
if (t < 10) { SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE); return; }
float p = fx_clamp((float)(t - 10) / 24.0f), e = 1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p);
const char *title = "GAME OVER";
int px = 12, y = 120 - (int)(80.0f * (1.0f - e)), x = SCREEN_W / 2 - text_width(title, px) / 2;
ui_red_text(ren, x, y, px, title, (Uint8)(255.0f * e));
if (t > 40) {
float pe = fx_clamp((float)(t - 40) / 16.0f); pe = 1.0f - (1.0f - pe) * (1.0f - pe);
int sc = score[pac_player] > 99999 ? 99999 : score[pac_player];
int best = ach.stat[STAT_SOLO_BEST] > 99999 ? 99999 : ach.stat[STAT_SOLO_BEST];
SDL_Rect panel = { 290, 270 + (int)(30.0f * (1.0f - pe)), 700, 190 };
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
menu_pill(ren, panel, 28, 5, 250, 188, 0, (Uint8)(255.0f * pe), 0, 0, 0, (Uint8)(215.0f * pe));
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
if (pe > 0.6f) {
char buf[24];
int colw = panel.w / 2 - 30;
for (int c = 0; c < 2; c++) {
int ccx = panel.x + panel.w / 4 + c * panel.w / 2;
snprintf(buf, sizeof buf, "%d", c == 0 ? sc : solo_level);
int npx = 7; while (npx > 2 && text_width(buf, npx) > colw) npx--;
draw_text_center(ren, ccx, panel.y + 26, 3, c == 0 ? "SCORE" : "MAZE", 255, 255, 255);
ui_grad_number(ren, ccx, panel.y + 70, npx, buf);
}
color(ren, 250, 188, 0); SDL_Rect dv = { panel.x + panel.w / 2 - 1, panel.y + 24, 3, 100 }; SDL_RenderFillRect(ren, &dv);
snprintf(buf, sizeof buf, "BEST %d", best);
draw_text_center(ren, panel.x + panel.w / 2, panel.y + 150, 3, buf, 255, 240, 160);
if (sc > 0 && sc >= best && (t / 15) % 2 == 0) draw_text_center(ren, panel.x + panel.w / 2, panel.y - 36, 3, "NEW BEST!", 255, 230, 0);
}
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
if (t > 60) {   /* three ghosts bobbing under the panel */
const GameTex *gt = game_tex_for(ren);
static const int ROWS[3] = { 0, 2, 1 };   /* red, pink, cyan */
int anim = (t / 8) % 2;
float k = 4.0f;
for (int i = 0; gt && i < 3; i++) {
int gx = SCREEN_W / 2 + (i - 1) * 110, gy = 585 + (int)(8.0f * sinf((float)t * 0.12f + (float)i * 1.3f));
Spr gs = GHOST_SPR(3 * 2 + anim, ROWS[i]);
Canvas cv = { .area = { 0, 0, SCREEN_W, SCREEN_H }, .scale = k, .cam_x = (int)(-gx / k), .cam_y = (int)(-gy / k), .is_circle = false };
blit_spr(ren, &cv, gt->chr, &gs, 0, 0);
}
}
}
}
static void draw_game_end(SDL_Renderer *ren) { if (solo_lost) draw_game_over(ren); else draw_game_cleared(ren); }
/* ---- results screens (after GAME CLEARED): 1) orange RESULTS board with every player's score, crown flashing on the winner;
   2) black WINNER screen: letters appear one at a time, each with its own confetti burst. Sprites come from results_sheet.png ---- */
static SDL_Texture *tex_res_tv = NULL;
static const SDL_Rect RS_BANNER = {   1,   3, 690, 192 };
static const SDL_Rect RS_CROWN  = {   3, 203, 126,  96 };
static const SDL_Rect RS_PAC    = { 595, 205,  70,  76 };   /* faces left in the sheet */
static const SDL_Rect RS_LETTER[5] = { { 141, 209, 76, 72 }, { 251, 209, 36, 72 }, { 329, 209, 58, 72 }, { 415, 209, 64, 74 }, { 505, 209, 66, 74 } };   /* W I N E R */
static const int WIN_LETTER[6] = { 0, 1, 2, 2, 3, 4 };   /* W I N N E R (the one N sprite is used twice) */
static void load_results_sheet(const char *path) {
SDL_Surface *raw = IMG_Load(path);
if (!raw) { SDL_Log("load_results_sheet: cannot open %s", path); return; }
tex_res_tv = SDL_CreateTextureFromSurface(tvRen, raw);
SDL_FreeSurface(raw);
if (tex_res_tv) { SDL_SetTextureBlendMode(tex_res_tv, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(tex_res_tv, SDL_ScaleModeLinear); }
}
static void rs_blit(SDL_Renderer *ren, const SDL_Rect *src, float cx, float cy, float w, float h, double ang, Uint8 a, SDL_RendererFlip flip) {
if (!tex_res_tv || w < 1.0f || h < 1.0f) return;
SDL_FRect d = { cx - w * 0.5f, cy - h * 0.5f, w, h };
SDL_SetTextureAlphaMod(tex_res_tv, a);
SDL_RenderCopyExF(ren, tex_res_tv, src, &d, ang, NULL, flip);
SDL_SetTextureAlphaMod(tex_res_tv, 255);
}
static void res_banner(SDL_Renderer *ren) {
float w = 500.0f;
rs_blit(ren, &RS_BANNER, SCREEN_W * 0.5f, 12.0f + w * RS_BANNER.h / RS_BANNER.w * 0.5f, w, w * RS_BANNER.h / RS_BANNER.w, 0.0, 255, SDL_FLIP_NONE);
}
static void res_ghost(SDL_Renderer *ren, int p, float cx, float cy, int scale, int anim) {   /* player p's ghost, big and crisp */
const GameTex *gt = game_tex_for(ren);
if (!gt) return;
Spr gs = GHOST_SPR(3 * 2 + anim, p);
SDL_Rect src = { gs.x, gs.y, gs.w, gs.h };
SDL_Rect dst = { (int)cx - gs.w * scale / 2, (int)cy - gs.h * scale / 2, gs.w * scale, gs.h * scale };
SDL_RenderCopy(ren, gt->chr, &src, &dst);
}
static void res_text(SDL_Renderer *ren, float cx, float cy, float f, const char *s, Uint8 r, Uint8 g, Uint8 b, Uint8 orr, Uint8 og, Uint8 ob) {
float o = f * 1.5f; if (o < 1.0f) o = 1.0f;
for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { if (!dx && !dy) continue; draw_text_cf(ren, cx + dx * o, cy + dy * o, f, s, orr, og, ob, 255); }
draw_text_cf(ren, cx, cy, f, s, r, g, b, 255);
}
#define MINIMAP_WALLS 0
static void draw_scrolling_bg(SDL_Renderer *ren) {
SDL_Texture *t = ui_tex(ren);
if (!t) return;
int tw = UI_BG_TILE.w * UI_BG_SCALE, th = UI_BG_TILE.h * UI_BG_SCALE;
/* sub-pixel, real-time scroll toward the top right: no integer stepping, so it glides smoothly */
double secs = (double)SDL_GetPerformanceCounter() / (double)SDL_GetPerformanceFrequency();
float offx = (float)fmod(secs * UI_BG_SPEED, (double)tw);
float offy = (float)fmod(secs * UI_BG_SPEED, (double)th);
for (float ty = -offy; ty < SCREEN_H; ty += th) for (float tx = offx - tw; tx < SCREEN_W; tx += tw) {   /* drifts right + up */
SDL_FRect dst = { tx, ty, (float)tw + 1.0f, (float)th + 1.0f };   /* +1 px overlap hides seams between tiles */
SDL_RenderCopyF(ren, t, &UI_BG_TILE, &dst);
}
}
/* the match-goal digits in the yellow box sit close together like the original game (not in the wide fixed-width cells used elsewhere) */
#define SCORE_BOX_W_FRAC   0.66f   /* width the goal number may use inside the yellow score box (was 0.52) */
#define SCORE_BOX_VS       1.25f   /* extra height of the goal number (1 = same proportions as the sprite) */
#define BAR_SCORE_PX       4       /* player score in the TV score bars: font size (was 3) */
#define BAR_SCORE_VS       1.25f   /* ...and its extra height; the bar's inner area is 50 px tall, the digits end up ~35 px */
#define RESULTS_SCORE_VS   1.20f   /* TOTAL SCORE digits on the TV leaderboard (black pill is 38 px tall, digits go from 25 to ~31 px) */
#define SCORE_DIG_GAP_FRAC 0.08f   /* gap between digits as a fraction of digit height */
static float score_dig_sprite_w(const char *s) {   /* width of the string in numbers.png pixels */
float w = 0.0f, gap = SCORE_DIG_GAP_FRAC * dig_h;
for (; *s; s++) { if (*s < '0' || *s > '9') continue; w += (float)dig_src[*s - '0'].w - 2.0f + gap; }
return w > 0.0f ? w - gap : 0.0f;
}
static void draw_score_digits_tight(SDL_Renderer *ren, float cx, float cy, float f, const char *s, Uint8 r, Uint8 g, Uint8 b) {
SDL_Texture *t = (ren == tvRen) ? dig_tv : dig_drc;
if (!t) return;
float k = FONT_CAP * f / dig_h, gap = SCORE_DIG_GAP_FRAC * dig_h;
float pen = cx - score_dig_sprite_w(s) * k * 0.5f, top = cy - FONT_CAP * f * 0.5f;
SDL_SetTextureColorMod(t, r, g, b);
SDL_SetTextureAlphaMod(t, 255);
for (; *s; s++) {
if (*s < '0' || *s > '9') continue;
const SDL_Rect *sr = &dig_src[*s - '0'];
SDL_Rect dst = { (int)(pen - k + 0.5f), (int)(top - (dig_vs - 1.0f) * FONT_CAP * f * 0.5f + 0.5f), (int)(sr->w * k + 0.5f), (int)(dig_h * k * dig_vs + 0.5f) };   /* -k: each cell carries a 1px margin */
SDL_RenderCopy(ren, t, sr, &dst);
pen += ((float)sr->w - 2.0f + gap) * k;
}
SDL_SetTextureColorMod(t, 255, 255, 255);
}
/* score goal inside the yellow box: scaled so the widest goal ("15000") always fits inside the box */
static void draw_score_box_num(SDL_Renderer *ren, int cx, int cy, int boxw, float fmax, const char *buf) {
float f;
bool tight = dig_ready;
if (tight) { float w1 = score_dig_sprite_w("00000") * FONT_CAP / dig_h; f = w1 > 1.0f ? boxw * SCORE_BOX_W_FRAC / w1 : 1.0f; }
else       f = fit_f("00000", boxw * SCORE_BOX_W_FRAC);
if (f > fmax) f = fmax;
int o = (int)(f * 1.2f + 0.5f); if (o < 1) o = 1;
if (tight) {
dig_vs = SCORE_BOX_VS;
draw_score_digits_tight(ren, (float)(cx + o), (float)(cy + o), f, buf, 171, 101, 17);   /* soft orange-brown shadow */
draw_score_digits_tight(ren, (float)cx, (float)cy, f, buf, 51, 20, 3);                  /* dark brown digits */
dig_vs = 1.0f;
return;
}
draw_text_cf(ren, (float)(cx + o), (float)(cy + o), f, buf, 171, 101, 17, 255);
draw_text_cf(ren, (float)cx, (float)cy, f, buf, 51, 20, 3, 255);
}
/* ---- pseudo-3D ghost views (Pac-Man Vs. look) ----
   The flat maze view is rendered into an off-screen texture that is wider/taller than the circle, then copied to the circle in thin
   horizontal strips: far rows (top) are squeezed narrower and shorter, near rows (bottom) are 1:1, and the far rows are darkened a bit.
   Characters are scaled by depth along with the floor. Set PSEUDO_3D to 0 for the old flat circles. */
#define VIEW_ZOOM_3D   1.55f   /* ghost camera zoom (smaller field of view): bigger = more zoomed in */
#define VIEW_ZOOM_2D   1.30f   /* flat view: a little less zoomed than the 3D one */
#define P3D_K0         0.60f   /* scale at the top (horizon) of the circle; 1.0 = no tilt, lower = stronger perspective (and a bigger off-screen view = slower) */
#define P3D_STRIP      3       /* strip height in px; bigger = faster but steppier (try 4) */
#define P3D_GHOST_T    0.58f   /* where the ghost sits vertically in the circle (0 top .. 1 bottom) */
#define P3D_FAR_SHADE  150     /* brightness of the farthest row (255 = no shading) */
static SDL_Texture *p3d_tex[NGHOSTS];
static int p3d_camx[NGHOSTS], p3d_camy[NGHOSTS], p3d_tw = 0, p3d_th = 0;
static bool p3d_bad = false;
static float p3d_ys(float t, int S) { float k = P3D_K0 + (1.0f - P3D_K0) * t; return (float)S * logf(k / P3D_K0) / (1.0f - P3D_K0); }
static bool p3d_ready(SDL_Renderer *ren, int i, int S) {
if (p3d_bad) return false;
if (p3d_tex[i]) return true;
p3d_tw = (int)ceilf((float)S / P3D_K0) + 2; p3d_th = (int)ceilf(p3d_ys(1.0f, S)) + 2;
SDL_RendererInfo ri; Uint32 fmt = SDL_PIXELFORMAT_ARGB8888; bool ok = false;
if (SDL_GetRendererInfo(ren, &ri) == 0) {
ok = (ri.flags & SDL_RENDERER_TARGETTEXTURE) != 0;
for (Uint32 k = 0; k < ri.num_texture_formats; k++) if (SDL_ISPIXELFORMAT_ALPHA(ri.texture_formats[k])) { fmt = ri.texture_formats[k]; break; }
}
if (ok) p3d_tex[i] = SDL_CreateTexture(ren, fmt, SDL_TEXTUREACCESS_TARGET, p3d_tw, p3d_th);
if (!p3d_tex[i]) { p3d_bad = true; return false; }
SDL_SetTextureBlendMode(p3d_tex[i], SDL_BLENDMODE_NONE);
SDL_SetTextureScaleMode(p3d_tex[i], SDL_ScaleModeLinear);
return true;
}
/* world point -> screen point inside the perspective circle (used for the catch rays) */
static void p3d_map(int i, SDL_Rect area, float sc, int wx, int wy, int *ox, int *oy) {
int S = area.w;
float sx = (wx - p3d_camx[i]) * sc, sy = (wy - p3d_camy[i]) * sc;
float k = P3D_K0 * expf(sy * (1.0f - P3D_K0) / (float)S), t = (k - P3D_K0) / (1.0f - P3D_K0);
*oy = area.y + (int)(t * (float)S);
*ox = area.x + S / 2 + (int)((sx - p3d_tw * 0.5f) * k);
}
static bool draw_ghost_view3d(SDL_Renderer *ren, int i, SDL_Rect area, float sc) {
int S = area.w;
if (!p3d_ready(ren, i, S)) return false;
int gx = ghosts[i].a.x + TILE / 2, gy = ghosts[i].a.y + TILE / 2;
p3d_camx[i] = gx - (int)((float)p3d_tw * 0.5f / sc);
p3d_camy[i] = gy - (int)(p3d_ys(P3D_GHOST_T, S) / sc);
Canvas c = { .area = { 0, 0, p3d_tw, p3d_th }, .scale = sc, .cam_x = p3d_camx[i], .cam_y = p3d_camy[i], .is_circle = false };
SDL_Texture *prev = SDL_GetRenderTarget(ren);
if (SDL_SetRenderTarget(ren, p3d_tex[i]) != 0) { p3d_bad = true; return false; }
spr3d_on = true;
draw_world(ren, &c, true);
spr3d_on = false;
SDL_RenderSetClipRect(ren, NULL);
SDL_SetRenderTarget(ren, prev);
int cx = area.x + S / 2, cy = area.y + S / 2;
float R = S * 0.5f;
for (int y = 0; y < S; y += P3D_STRIP) {
int h = (S - y) < P3D_STRIP ? (S - y) : P3D_STRIP;
float t0 = (float)y / S, t1 = (float)(y + h) / S, tm = 0.5f * (t0 + t1), k = P3D_K0 + (1.0f - P3D_K0) * tm;
float dy = fmaxf(fabsf((float)(area.y + y - cy)), fabsf((float)(area.y + y + h - cy)));
if (dy >= R) continue;
float half = sqrtf(R * R - dy * dy), sh = half / k;
int sy0 = (int)(p3d_ys(t0, S) + 0.5f), sy1 = (int)(p3d_ys(t1, S) + 0.5f);
if (sy1 <= sy0) sy1 = sy0 + 1;
if (sy1 > p3d_th) { sy1 = p3d_th; if (sy0 >= sy1) sy0 = sy1 - 1; }
int sx0 = (int)((float)p3d_tw * 0.5f - sh + 0.5f), sw = (int)(2.0f * sh + 0.5f);
if (sx0 < 0) sx0 = 0;
if (sx0 + sw > p3d_tw) sw = p3d_tw - sx0;
SDL_Rect src = { sx0, sy0, sw, sy1 - sy0 }, dst = { (int)((float)cx - half), area.y + y, (int)(2.0f * half), h };
Uint8 m = (Uint8)(P3D_FAR_SHADE + (255 - P3D_FAR_SHADE) * tm);
SDL_SetTextureColorMod(p3d_tex[i], m, m, m);
SDL_RenderCopy(ren, p3d_tex[i], &src, &dst);
}
SDL_SetTextureColorMod(p3d_tex[i], 255, 255, 255);
return true;
}
/* bright, saturated version of a player colour (used for the P1..P4 / COM lettering) */
static void bright_col(const Uint8 *c, Uint8 *r, Uint8 *g, Uint8 *b) {
int m = c[0] > c[1] ? c[0] : c[1]; if (c[2] > m) m = c[2];
if (m < 1) m = 1;
int v[3];
for (int k = 0; k < 3; k++) { v[k] = c[k] * 255 / m; v[k] += (255 - v[k]) / 6; }   /* full brightness + a touch of white */
*r = (Uint8)v[0]; *g = (Uint8)v[1]; *b = (Uint8)v[2];
}
/* ---- ghost TV rings: thick player-coloured ring + name tab (square corner for P1 / P2, pointed teardrop for the third view) ----
   The shapes are generated once as white masks with analytic anti-aliasing and tinted per player at draw time, so they scale exactly with GHOST_VIEW_R.
   Inside the tab sits a dark round badge with a dim "P" and a bright number (or "COM"). */
#define GHOST_VIEW_R   186                                  /* radius of the round TV view */
#define GR_THICK       12.0f                                /* ring thickness */
#define GR_HOLE        ((float)GHOST_VIEW_R - 1.0f)         /* the ring starts a hair inside the view so no edge pixels leak out */
#define GR_RO          ((float)GHOST_VIEW_R + GR_THICK)     /* outer radius */
#define GR_TIP         (1.39f * GR_RO)                      /* distance from the centre to the tip of the teardrop */
#define GR_TIP_R       (0.09f * GR_RO)                      /* the tip is rounded off */
#define GR_CORNER_R    (0.11f * GR_RO)                      /* rounded outer corner of the square tabs */
#define GR_BADGE_R     (0.155f * GR_RO)
#define GR_TOP         ((int)GR_TIP + 3)                    /* rows above the ring centre in the mask */
#define GR_TEX_W       (2 * ((int)GR_RO + 2))
#define GR_TEX_H       (GR_TOP + (int)GR_RO + 2)
static SDL_Texture *tex_ghost_ring[NGHOSTS] = { NULL };
static SDL_Texture *tex_badge_out = NULL, *tex_badge_in = NULL;
static int badge_d_out = 0, badge_d_in = 0;

static float gr_clamp01(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
/* signed distance (negative inside) of the outer silhouette; x, y measured from the ring centre, y pointing down */
static float gr_sd(int shape, float x, float y) {
float dc = sqrtf(x * x + y * y) - GR_RO;
if (shape == 2) {   /* teardrop: the hull of the ring circle and a small circle at the tip (round cone) */
float r1 = GR_RO, r2 = GR_TIP_R, h = GR_TIP - GR_TIP_R;
float b = (r1 - r2) / h, a = sqrtf(1.0f - b * b);
float qx = fabsf(x), qy = -y;
float k = -qx * b + qy * a;
if (k < 0.0f) return sqrtf(qx * qx + qy * qy) - r1;
if (k > a * h) { float dy = qy - h; return sqrtf(qx * qx + dy * dy) - r2; }
return qx * a + qy * b - r1;
}
/* square corner: the quadrant box of the circle's bounding square, only its outer corner is rounded (shape 0 = top-left, 1 = top-right) */
float u = (shape == 0) ? x : -x, v = y;   /* mirror so the corner is always top-left: u, v in [-RO, 0] */
float half = GR_RO * 0.5f, rc = GR_CORNER_R, db;
if (u < -GR_RO + rc && v < -GR_RO + rc) {
float dx = u - (-GR_RO + rc), dy = v - (-GR_RO + rc);
db = sqrtf(dx * dx + dy * dy) - rc;
} else {
float qx = fabsf(u + half) - half, qy = fabsf(v + half) - half;
float mx = qx > 0.0f ? qx : 0.0f, my = qy > 0.0f ? qy : 0.0f;
float inner = qx > qy ? qx : qy; if (inner > 0.0f) inner = 0.0f;
db = sqrtf(mx * mx + my * my) + inner;
}
return dc < db ? dc : db;
}
static SDL_Texture *gr_make_disc(SDL_Renderer *ren, int d) {
SDL_Surface *t = SDL_CreateRGBSurfaceWithFormat(0, d, d, 32, SDL_PIXELFORMAT_RGBA32);
if (!t) return NULL;
float r = d * 0.5f;
for (int y = 0; y < d; y++) {
Uint8 *row = (Uint8 *)t->pixels + (size_t)y * t->pitch;
for (int x = 0; x < d; x++) {
float dx = x + 0.5f - r, dy = y + 0.5f - r;
float a = gr_clamp01(r - sqrtf(dx * dx + dy * dy));
row[x * 4] = row[x * 4 + 1] = row[x * 4 + 2] = 255; row[x * 4 + 3] = (Uint8)(a * 255.0f + 0.5f);
}
}
SDL_Texture *tx = SDL_CreateTextureFromSurface(ren, t);
SDL_FreeSurface(t);
if (tx) SDL_SetTextureBlendMode(tx, SDL_BLENDMODE_BLEND);
return tx;
}
static void build_ghost_rings(SDL_Renderer *ren) {
const int W = GR_TEX_W, H = GR_TEX_H;
for (int shape = 0; shape < NGHOSTS; shape++) {
SDL_Surface *t = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_RGBA32);
if (!t) continue;
for (int y = 0; y < H; y++) {
Uint8 *row = (Uint8 *)t->pixels + (size_t)y * t->pitch;
for (int x = 0; x < W; x++) {
float fx = x + 0.5f - W * 0.5f, fy = y + 0.5f - (float)GR_TOP;
float r = sqrtf(fx * fx + fy * fy);
float cov = gr_clamp01(0.5f - gr_sd(shape, fx, fy));      /* inside the silhouette */
float out = gr_clamp01(0.5f + (r - GR_HOLE));              /* outside the view hole */
float a = cov < out ? cov : out;
float e = gr_clamp01((r - GR_HOLE) / 3.5f);                /* darker band hugging the view, like the reference */
float shade = 0.58f + 0.42f * e * e * (3.0f - 2.0f * e);
Uint8 g = (Uint8)(shade * 255.0f + 0.5f);
row[x * 4] = row[x * 4 + 1] = row[x * 4 + 2] = g; row[x * 4 + 3] = (Uint8)(a * 255.0f + 0.5f);
}
}
tex_ghost_ring[shape] = SDL_CreateTextureFromSurface(ren, t);
SDL_FreeSurface(t);
if (tex_ghost_ring[shape]) SDL_SetTextureBlendMode(tex_ghost_ring[shape], SDL_BLENDMODE_BLEND);
}
badge_d_out = (int)(2.0f * GR_BADGE_R + 0.5f); badge_d_in = badge_d_out - 6;
tex_badge_out = gr_make_disc(ren, badge_d_out);
tex_badge_in  = gr_make_disc(ren, badge_d_in);
}
/* round badge on the tab: dark player-coloured disc with a thin lighter rim, dim "P" + bright number */
static void draw_player_tab(SDL_Renderer *ren, int cx, int cy, int p) {
Uint8 pr = 128, pg = 128, pb = 128;
if (p >= 0) { pr = PLAYER_COL[p][0]; pg = PLAYER_COL[p][1]; pb = PLAYER_COL[p][2]; }
if (tex_badge_out && tex_badge_in) {
SDL_Rect o = { cx - badge_d_out / 2, cy - badge_d_out / 2, badge_d_out, badge_d_out };
SDL_Rect n = { cx - badge_d_in / 2,  cy - badge_d_in / 2,  badge_d_in,  badge_d_in };
SDL_SetTextureColorMod(tex_badge_out, pr * 40 / 100, pg * 40 / 100, pb * 40 / 100);
SDL_RenderCopy(ren, tex_badge_out, NULL, &o);
SDL_SetTextureColorMod(tex_badge_in, pr * 15 / 100, pg * 15 / 100, pb * 15 / 100);
SDL_RenderCopy(ren, tex_badge_in, NULL, &n);
}
if (p < 0) {
ui_text(ren, cx - text_width("COM", 2) / 2, cy - 7, 2, "COM", 200, 200, 200, 30, 30, 30);
return;
}
Uint8 r, g, b;
bright_col(PLAYER_COL[p], &r, &g, &b);
r = (Uint8)(r + (255 - r) / 5); g = (Uint8)(g + (255 - g) / 5); b = (Uint8)(b + (255 - b) / 5);   /* the number is a slightly pastel version of the player colour */
SDL_Texture *pt = pnum_tex(ren, p);
if (!pt) { char bf[8]; snprintf(bf, sizeof bf, "P%d", p + 1); ui_text(ren, cx - text_width(bf, 3) / 2, cy - 10, 3, bf, r, g, b, 0, 0, 0); return; }
const int H = (int)(badge_d_out * 0.60f);
const float s = (float)H / (float)UI_PNUM[p].h;
const int PW = 14, GAP = 15;                                   /* the small "P" is columns 0..13 of the sprite, the digit starts at column 15 */
int fullw = (int)(UI_PNUM[p].w * s + 0.5f);
int x0 = cx - fullw / 2, y0 = cy - H / 2;
SDL_Rect ps = { 0, 0, PW, UI_PNUM[p].h },                   pd = { x0, y0, (int)(PW * s + 0.5f), H };
SDL_Rect ds = { GAP, 0, UI_PNUM[p].w - GAP, UI_PNUM[p].h }, dd = { x0 + (int)(GAP * s + 0.5f), y0, fullw - (int)(GAP * s + 0.5f), H };
SDL_SetTextureColorMod(pt, r * 72 / 100, g * 72 / 100, b * 72 / 100);
SDL_RenderCopy(ren, pt, &ps, &pd);
SDL_SetTextureColorMod(pt, r, g, b);
SDL_RenderCopy(ren, pt, &ds, &dd);
SDL_SetTextureColorMod(pt, 255, 255, 255);
}

/* ---- PAUSE: the main-menu side panel slides in over the game ---- */
static void pause_open(void) {
paused = true; pause_want = true; pause_leaving = false; pause_page = 0; pause_sel = 0; pause_audio = 1;
play_sfx_named(SFX_UI_SELECT);
}
static void pause_resume(void) {
settings_save();
pause_want = false;   /* panel slides out, then pause_update() clears 'paused' */
play_sfx_named(SFX_UI_BACK);
}
static void pause_options_back(void) {
settings_save(); pause_page = 0; pause_audio = 1; play_sfx_named(SFX_UI_BACK);
}
static bool pause_settled(void) { return paused && pause_want && pause_t >= 1.0f && !pause_leaving; }
static void pause_nav(int dir) {
if (!pause_settled()) return;
if (pause_page == 0) {
int before = pause_sel; pause_sel += dir;
if (pause_sel < 0) pause_sel = 0;
if (pause_sel > 2) pause_sel = 2;
if (pause_sel != before) play_sfx_named(SFX_UI_SCROLL);
} else {
int before = opt_sel; opt_sel += dir;
if (opt_sel < 0) opt_sel = 0;
if (opt_sel > 3) opt_sel = 3;
if (opt_sel != before) play_sfx_named(SFX_UI_SCROLL);
}
}
static void pause_button(int b) {
if (!pause_settled()) return;
if (b == SDL_CONTROLLER_BUTTON_START) { if (pause_page == 1) settings_save(); pause_resume(); return; }
if (b == SDL_CONTROLLER_BUTTON_DPAD_UP)   { pause_nav(-1); return; }
if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN) { pause_nav(+1); return; }
if (pause_page == 0) {
if (b == SDL_CONTROLLER_BUTTON_B) pause_resume();
else if (b == SDL_CONTROLLER_BUTTON_A) {
if (pause_sel == 0) pause_resume();
else if (pause_sel == 1) { pause_page = 1; opt_sel = 0; pause_audio = 2; play_sfx_named(SFX_UI_SELECT); }
else {   /* RETURN TO MAIN MENU */
pause_leaving = true;
stop_all_sfx();
stage_music_fade(0.6f);
play_sfx_named(SFX_UI_SELECT);
trigger_transition(ST_MENU);
}
}
} else {
if (b == SDL_CONTROLLER_BUTTON_B) pause_options_back();
else if (b == SDL_CONTROLLER_BUTTON_A) {
if (opt_sel == 2) { opt_fps = !opt_fps; play_sfx_named(SFX_UI_SELECT); settings_save(); }
else if (opt_sel == 3) pause_options_back();
}
}
}
static void pause_update(void) {   /* 60 Hz while paused: panel slide + held left/right on the sliders */
float tgt = pause_want ? 1.0f : 0.0f;
if (pause_t < tgt) { pause_t += 0.17f; if (pause_t > tgt) pause_t = tgt; }
else if (pause_t > tgt) { pause_t -= 0.17f; if (pause_t < tgt) pause_t = tgt; }
if (!pause_want && pause_t <= 0.0f) { paused = false; pause_audio = 0; menu_hold_dir = 0; menu_hold_t = 0; return; }
int dir = 0;
if (pause_settled() && pause_page == 1 && fade_dir == 0 && opt_sel < 2) {
for (int i = 0; i < 8; i++) if (pads[i]) {
if (SDL_GameControllerGetButton(pads[i], SDL_CONTROLLER_BUTTON_DPAD_LEFT)) dir = -1;
else if (SDL_GameControllerGetButton(pads[i], SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) dir = 1;
else { int ax = SDL_GameControllerGetAxis(pads[i], SDL_CONTROLLER_AXIS_LEFTX); if (ax < -16000) dir = -1; else if (ax > 16000) dir = 1; }
}
}
if (dir == 0) { menu_hold_dir = 0; menu_hold_t = 0; }
else if (dir != menu_hold_dir) { menu_hold_dir = dir; menu_hold_t = 0; opt_adjust(dir, true); }
else { menu_hold_t++; if (menu_hold_t > 20 && menu_hold_t % 4 == 0) opt_adjust(dir, false); }
}
/* ---- GamePad pause look: same orange side panel, but with a header plaque, title-screen style capsule buttons (each with a one-line
   description), slider / tick rows for the options page and a button hint bar at the bottom ---- */
static void pp_button(SDL_Renderer *ren, SDL_Rect r, const char *label, const char *sub, bool sel, float f) {
if (sel) { r.x -= 8; r.w += 16; }   /* the highlighted capsule grows a little */
SDL_Rect shd = { r.x + 3, r.y + 6, r.w, r.h };
menu_pill(ren, shd, r.h / 2, 1, 90, 30, 0, 110, 90, 30, 0, 110);   /* soft drop shadow */
float cy = sub ? (float)r.y + (float)r.h * 0.37f : (float)r.y + (float)r.h * 0.5f;
float sy = (float)r.y + (float)r.h * 0.74f, sf = 17.0f / FONT_CAP;
if (sel) {
bool white = mm_flash_white();   /* flashes white <-> yellow like the title menu */
menu_pill(ren, r, r.h / 2, 4, MM_NAVY, 255, white ? 255 : 250, white ? 255 : 196, white ? 255 : 0, 255);
draw_text_f(ren, (float)r.x + 34.0f, cy, f, label, MM_NAVY, 255);
if (sub) draw_text_f(ren, (float)r.x + 34.0f, sy, sf, sub, MM_NAVY, 210);
draw_text_f(ren, (float)(r.x + r.w) - 50.0f, (float)r.y + (float)r.h * 0.5f, f * 0.85f, ">", MM_NAVY, 255);
} else {
menu_pill(ren, r, r.h / 2, 3, MM_RED, 255, MM_NAVY, 238);
draw_text_f(ren, (float)r.x + 34.0f, cy, f, label, 250, 196, 0, 255);
if (sub) draw_text_f(ren, (float)r.x + 34.0f, sy, sf, sub, 205, 205, 240, 255);
}
}
static void pp_option_row(SDL_Renderer *ren, SDL_Rect r, const char *name, int val, bool is_check, bool sel, float f) {
if (sel) { r.x -= 8; r.w += 16; }
SDL_Rect shd = { r.x + 3, r.y + 6, r.w, r.h };
menu_pill(ren, shd, r.h / 2, 1, 90, 30, 0, 110, 90, 30, 0, 110);
bool white = sel && mm_flash_white();
if (sel) menu_pill(ren, r, r.h / 2, 4, MM_NAVY, 255, white ? 255 : 250, white ? 255 : 196, white ? 255 : 0, 255);
else     menu_pill(ren, r, r.h / 2, 3, MM_RED, 255, MM_NAVY, 238);
float cy = (float)r.y + (float)r.h * 0.5f;
draw_text_f(ren, (float)r.x + 32.0f, cy, f, name, sel ? 24 : 250, sel ? 16 : 196, sel ? 104 : 0, 255);
if (is_check) {
SDL_Rect box = { r.x + r.w - 32 - 46, r.y + (r.h - 46) / 2, 46, 46 };
if (sel) menu_pill(ren, box, 10, 3, MM_NAVY, 255, MM_NAVY, 255); else menu_pill(ren, box, 10, 3, 250, 196, 0, 255, 10, 6, 50, 255);
if (val) mm_check(ren, box);
return;
}
char buf[8]; snprintf(buf, sizeof buf, "%03d", val);
float vw = text_wf("100", f);
int vx = r.x + r.w - 30 - (int)vw, tx0 = r.x + 32 + 200, tx1 = vx - 22;
SDL_Rect tr = { tx0, (int)cy - 5, tx1 - tx0, 10 };
if (sel) color(ren, MM_NAVY); else color(ren, 66, 54, 150);
SDL_RenderFillRect(ren, &tr);
int kx = tx0 + (tx1 - tx0) * val / 100;
SDL_Rect fl = { tx0, (int)cy - 5, kx - tx0, 10 };
if (sel) color(ren, MM_RED); else color(ren, 250, 196, 0);
if (fl.w > 0) SDL_RenderFillRect(ren, &fl);
SDL_Rect kn = { kx - 5, (int)cy - 17, 10, 34 };
if (sel) color(ren, MM_NAVY); else color(ren, 255, 255, 255);
SDL_RenderFillRect(ren, &kn);
draw_text_f(ren, (float)vx, cy, f, buf, sel ? 24 : 255, sel ? 16 : 255, sel ? 104 : 255, 255);
}
static float pp_hint_item(SDL_Renderer *ren, const MenuTex *mt, float x, int cy, const SDL_Rect *icon, const char *glyph, const char *label, float f) {
if (icon && mt->sheet) { SDL_Rect d = { (int)x, cy - 17, 34, 34 }; SDL_RenderCopy(ren, mt->sheet, icon, &d); x += 42.0f; }
else if (glyph) { draw_text_f(ren, x, (float)cy, f * 1.25f, glyph, 250, 196, 0, 255); x += text_wf(glyph, f * 1.25f) + 12.0f; }
draw_text_f(ren, x, (float)cy, f, label, 235, 235, 235, 255);
return x + text_wf(label, f) + 30.0f;
}
static void pp_plaque(SDL_Renderer *ren, int ox, bool pause_sprite, const char *title) {
SDL_Rect pl = { ox + MM_PAD, 34, MM_PANEL_W - 2 * MM_PAD, 100 };
SDL_Rect shd = { pl.x + 3, pl.y + 6, pl.w, pl.h };
menu_pill(ren, shd, 28, 1, 90, 30, 0, 110, 90, 30, 0, 110);
menu_pill(ren, pl, 28, 5, MM_RED, 255, MM_NAVY, 245);
SDL_Texture *ut = ui_tex(ren);
if (pause_sprite && ut) {
int h = 66, w = h * UI_PAUSE_SPR.w / UI_PAUSE_SPR.h;
SDL_Rect d = { pl.x + (pl.w - w) / 2, pl.y + (pl.h - h) / 2, w, h };
SDL_RenderCopy(ren, ut, &UI_PAUSE_SPR, &d);
} else {
draw_text_cf(ren, (float)(pl.x + pl.w / 2), (float)(pl.y + pl.h / 2), 60.0f / FONT_CAP, title, 250, 196, 0, 255);
}
}
static void draw_pause_pad(SDL_Renderer *ren, int ox) {
const MenuTex *mt = &mtex_drc;
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
const int bx = ox + MM_PAD, bw = MM_PANEL_W - 2 * MM_PAD;
const SDL_Rect hint = { bx, 630, bw, 60 };
if (pause_page == 1) {
pp_plaque(ren, ox, false, "OPTIONS");
static const char *NAME[3] = { "BGM", "SFX", "FPS COUNTER" };
float f = fminf(32.0f / FONT_CAP, fit_f("FPS COUNTER", 210.0f));
for (int i = 0; i < 3; i++) {
SDL_Rect r = { bx, 170 + 96 * i, bw, 78 };
pp_option_row(ren, r, NAME[i], i == 0 ? opt_bgm : i == 1 ? opt_sfx : (opt_fps ? 1 : 0), i == 2, opt_sel == i, f);
}
SDL_Rect back = { bx, 170 + 96 * 3 + 6, bw, 70 };
pp_button(ren, back, "BACK", NULL, opt_sel == 3, 36.0f / FONT_CAP);
menu_pill(ren, hint, 30, 3, MM_RED, 255, MM_NAVY, 238);
float x = (float)(hint.x + 26), f2 = 20.0f / FONT_CAP; int cy = hint.y + hint.h / 2;
x = pp_hint_item(ren, mt, x, cy, &SPR_BTN_A, NULL, "TOGGLE", f2);
x = pp_hint_item(ren, mt, x, cy, &SPR_BTN_B, NULL, "BACK", f2);
pp_hint_item(ren, mt, x, cy, NULL, "< >", "ADJUST", f2);
} else {
pp_plaque(ren, ox, true, "PAUSE");
{   /* which stage is running */
char sb[64]; snprintf(sb, sizeof sb, "STAGE  %s", STAGE_NAME[maze_idx]);
float sf = fminf(22.0f / FONT_CAP, fit_f(sb, (float)bw));
mm_text(ren, (float)ox + (float)MM_PANEL_W * 0.5f - text_wf(sb, sf) * 0.5f, 162.0f, sf, sb, 255, 255, 255);
}
static const char *ITEM[3] = { "RESUME", "OPTIONS", "RETURN TO MAIN MENU" };
static const char *SUB[3]  = { "Back to the game", "BGM, SFX and FPS counter", "Leave this match" };
float f = fminf(36.0f / FONT_CAP, fit_f("RETURN TO MAIN MENU", (float)(bw - 110)));
for (int i = 0; i < 3; i++) {
SDL_Rect r = { bx, 204 + 108 * i, bw, 88 };
pp_button(ren, r, ITEM[i], SUB[i], pause_sel == i, f);
}
menu_pill(ren, hint, 30, 3, MM_RED, 255, MM_NAVY, 238);
float x = (float)(hint.x + 30), f2 = 20.0f / FONT_CAP; int cy = hint.y + hint.h / 2;
x = pp_hint_item(ren, mt, x, cy, &SPR_BTN_A, NULL, "SELECT", f2);
pp_hint_item(ren, mt, x, cy, &SPR_BTN_B, NULL, "RESUME", f2);
}
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
static void draw_pause(SDL_Renderer *ren) {
if (pause_t <= 0.001f) return;
float e = pause_t; e = e * e * (3.0f - 2.0f * e);
SDL_Rect full = { 0, 0, SCREEN_W, SCREEN_H };
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
color_a(ren, 0, 0, 0, (Uint8)(150.0f * e));
SDL_RenderFillRect(ren, &full);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
int ox = (int)lerpf(-(float)(MM_PANEL_W + MM_DIV_W), 0.0f, e);
SDL_Rect pn = { ox, 0, MM_PANEL_W, SCREEN_H }, dv = { ox + MM_PANEL_W, 0, MM_DIV_W, SCREEN_H };
color(ren, MM_ORANGE); SDL_RenderFillRect(ren, &pn);
color(ren, MM_RED);    SDL_RenderFillRect(ren, &dv);
if (ren == drcRen) { draw_pause_pad(ren, ox); return; }   /* GamePad: the richer layout */
if (pause_page == 1) { mm_draw_options_n(ren, ox, 3, opt_sel); return; }
SDL_Texture *ut = ui_tex(ren);
if (ut) {
int w = MM_PANEL_W - 2 * MM_PAD, h = w * UI_PAUSE_SPR.h / UI_PAUSE_SPR.w;
SDL_Rect d = { ox + MM_PAD, 48, w, h };
SDL_RenderCopy(ren, ut, &UI_PAUSE_SPR, &d);
} else {
mm_text(ren, (float)(ox + MM_PAD), 100.0f, 90.0f / FONT_CAP, "PAUSE", 255, 230, 0);
}
static const char *ITEM[3] = { "RESUME", "OPTIONS", "RETURN TO MAIN MENU" };
float f = 40.0f / FONT_CAP, fw = fit_f("RETURN TO MAIN MENU", (float)(MM_PANEL_W - 2 * MM_PAD));
if (fw < f) f = fw;
for (int i = 0; i < 3; i++) {
float cy = 290.0f + 96.0f * (float)i;
bool sel = (pause_sel == i);
bool white = sel && mm_flash_white();   /* hovered item flashes white <-> yellow like the main menu */
mm_text(ren, (float)(ox + MM_PAD), cy, f, ITEM[i], white ? 255 : 255, white ? 255 : (sel ? 235 : 196), white ? 255 : 0);
}
}
/* solo HUD pill: maze number + remaining lives (TV: under the score box, GamePad: top-left of the maze view) */
static void draw_solo_hud(SDL_Renderer *ren, int cx, int cy) {
char buf[16]; snprintf(buf, sizeof buf, "LIVES");
const int icon = 40;
int tw = text_width(buf, 3), w = 22 + tw + 26 + SOLO_MAX_LIVES * icon + 14;
SDL_Rect box = { cx - w / 2, cy - 31, w, 62 };
SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H };
menu_pill(ren, box, 22, 4, 250, 188, 0, 255, 0, 0, 0, 215);
draw_text(ren, &all, box.x + 22, cy - 10, 3, buf, 255, 255, 255);
const GameTex *gt = game_tex_for(ren);
int n = solo_lives < 0 ? 0 : solo_lives > SOLO_MAX_LIVES ? SOLO_MAX_LIVES : solo_lives;
float k = 0.78f;
for (int i = 0; gt && i < n; i++) {
int icx = box.x + 22 + tw + 26 + icon / 2 + i * icon, icy = cy;
Canvas cv = { .area = { 0, 0, SCREEN_W, SCREEN_H }, .scale = k, .cam_x = (int)(-icx / k), .cam_y = (int)(-icy / k), .is_circle = false };
blit_spr(ren, &cv, gt->chr, &PAC_SPR[0][1], 0, 0);
}
}
static int net_my_ghost(void) {   /* online: which ghost this console steers (-1 when I am Pac-Man) */
for (int i = 0; i < NGHOSTS; i++) if (!ghost_is_cpu[i] && ghost_player[i] == net_my_slot) return i;
return -1;
}
static void draw_tv_game_ui(SDL_Renderer *ren) {
const Canvas full = { .area = { 0, 0, SCREEN_W, SCREEN_H }, .scale = 1, .cam_x = 0, .cam_y = 0, .is_circle = false };
char buf[32];
color(ren, 0, 0, 0); SDL_RenderClear(ren);
draw_scrolling_bg(ren);
int highest = TARGETS[target_idx];
SDL_Rect sbox = { SCREEN_W / 2 - 115, 14, 230, 138 };
if (tex_ui_tv) {
SDL_RenderCopy(ren, tex_ui_tv, &UI_SCORE_BOX, &sbox);
} else {
draw_text_center(ren, SCREEN_W / 2, 20, 6, "SCORE", 255, 230, 0);
}
snprintf(buf, sizeof buf, "%d", highest);
draw_score_box_num(ren, SCREEN_W / 2, sbox.y + (int)(sbox.h * 0.492f) + 21, sbox.w, 7.0f * 7.0f / FONT_CAP, buf);
const int   R_IN   = GHOST_VIEW_R;
if (!tex_ghost_ring[0]) build_ghost_rings(ren);
int CX[NGHOSTS] = { 295, 985, 640 };
int CY[NGHOSTS] = { 216, 216, 502 };
const int only = net_match ? net_my_ghost() : -1;   /* online: this TV shows only MY ghost's round view (same size and zoom as offline), in the middle */
if (only >= 0) { CX[only] = 640; CY[only] = 440; }
for (int i = 0; i < NGHOSTS; i++) {
if (net_match && i != only) continue;
SDL_Rect area = { CX[i] - R_IN, CY[i] - R_IN, R_IN * 2, R_IN * 2 };
float sc = (ghosts[i].zoom > 0.1f ? ghosts[i].zoom : 0.60f) * intro_zoom * (opt_3d ? VIEW_ZOOM_3D : VIEW_ZOOM_2D);
Canvas v = { .area = area, .scale = sc,
.cam_x = ghosts[i].a.x + TILE / 2 - (int)(area.w / 2 / sc),
.cam_y = ghosts[i].a.y + TILE / 2 - (int)(area.h / 2 / sc),
.is_circle = true };
if (opt_3d && draw_ghost_view3d(ren, i, area, sc)) {
if (state == ST_DYING && i == catch_ghost) {
int rx, ry; p3d_map(i, area, sc, catch_px + TILE / 2, catch_py + TILE / 2, &rx, &ry);
draw_catch_rays(ren, area, rx, ry);
}
} else
{
draw_world(ren, &v, true);
if (state == ST_DYING && i == catch_ghost)
draw_catch_rays(ren, area, area.x + (int)((catch_px + TILE / 2 - v.cam_x) * sc), area.y + (int)((catch_py + TILE / 2 - v.cam_y) * sc));
}
{   /* ghost inside a tunnel mouth: its round TV view fades to black (fully black when the ghost reaches the screen edge), then fades back in on the other side */
int ta = tunnel_alpha(&ghosts[i].a);
if (ta < 255) {
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
color_a(ren, 0, 0, 0, (Uint8)(255 - ta));
span(ren, &v, area.x, area.y, area.w, area.h);   /* v.is_circle = true, so this only paints the circle */
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
}
int p = ghost_is_cpu[i] ? -1 : ghost_player[i];
Uint8 tr, tg, tb;
if (p >= 0) { tr = PLAYER_COL[p][0]; tg = PLAYER_COL[p][1]; tb = PLAYER_COL[p][2]; }
else if (solo_mode()) { tr = GHOST_COL[i][0]; tg = GHOST_COL[i][1]; tb = GHOST_COL[i][2]; }   /* solo: the rings take the ghosts' own colours */
else        { tr = tg = tb = 128; }
if (tex_ghost_ring[i]) {   /* ring + name tab in one mask, tinted with the player colour */
SDL_Texture *rt = tex_ghost_ring[i];
SDL_SetTextureColorMod(rt, (Uint8)(tr * 85 / 100), (Uint8)(tg * 85 / 100), (Uint8)(tb * 85 / 100));
SDL_SetTextureAlphaMod(rt, 235);
SDL_Rect dst = { CX[i] - GR_TEX_W / 2, CY[i] - GR_TOP, GR_TEX_W, GR_TEX_H };
SDL_RenderCopy(ren, rt, NULL, &dst);
SDL_SetTextureColorMod(rt, 255, 255, 255);
SDL_SetTextureAlphaMod(rt, 255);
}
{   /* badge: top-left corner / top-right corner / the tip of the teardrop */
int bx = CX[i] + (i == 0 ? -(int)(0.83f * GR_RO) : i == 1 ? (int)(0.83f * GR_RO) : 0);
int by = CY[i] - (int)((i == 2 ? 1.18f : 0.83f) * GR_RO);
draw_player_tab(ren, bx, by, p);
}
}
Seat seats[NPLAYERS]; build_seats(seats);
const GameTex *gt = game_tex_for(ren);
for (int p = 0; p < NPLAYERS; p++) {
const Seat *st = &seats[p];
SDL_Rect bar = { 30, 419 + p * 70, 345, 60 };
bool is_com  = st->com;
bool neutral = is_com && !st->claimed;
Uint8 r = 124, g = 124, b = 124;
if (!neutral) {
r = PLAYER_COL[st->player][0];
g = PLAYER_COL[st->player][1];
b = PLAYER_COL[st->player][2];
}
SDL_Rect inner = { bar.x + 5, bar.y + 5, bar.w - 10, bar.h - 10 };
if (neutral)         menu_pill(ren, bar, 16, 5, r, g, b, 255, 31, 31, 31, 255);
else if (st->pac)    menu_pill(ren, bar, 16, 5, r, g, b, 255, r / 6, g / 6, b / 6, 255);
else                 menu_pill(ren, bar, 16, 5, r, g, b, 255, r / 6, g / 6, b / 6, 255);
if (st->pac) {
float ph = (float)(SDL_GetTicks() % 1700) / 1700.0f;
float wpos = 0.5f - 0.5f * cosf(ph * 6.2831853f);   /* 0 -> 1 -> 0 : the bright band sweeps down and back up */
int y0 = inner.y + 7, y1 = inner.y + inner.h - 6;
for (int dy = y0; dy < y1; dy += 9)
for (int dx = inner.x + 100; dx < inner.x + inner.w - 12; dx += 9) {
float yn = (float)(dy - y0) / (float)(y1 - y0 - 4);
float br = 1.0f - fabsf(yn - wpos) / 0.55f; br = br < 0 ? 0 : br * br * (3.0f - 2.0f * br);
color(ren, fx_lerp8(40.0f, 18.0f + r * 0.5f, br),   /* dim green-grey dots that glow in the player colour as the band passes */
fx_lerp8(64.0f, 20.0f + g * 0.5f, br),
fx_lerp8(48.0f, 10.0f + b * 0.45f, br));
SDL_Rect d = { dx, dy, 4, 4 }; SDL_RenderFillRect(ren, &d);
}
}
if (!is_com) ui_pnum(ren, bar.x + 38, bar.y + bar.h / 2, 42, st->player, r, g, b);
if (gt) {
int icx = bar.x + 122, icy = bar.y + bar.h / 2;
if (st->pac) {
blit_spr(ren, &full, gt->chr, &PAC_SPR[0][1], icx, icy);
} else if (st->ghost >= 0) {
int row = neutral ? NEUTRAL_ROW : st->player;
Spr s = GHOST_SPR(3 * 2 + 0, row);
blit_spr(ren, &full, (neutral && gt->chr_gray) ? gt->chr_gray : gt->chr, &s, icx, icy);
}
}
if (is_com) {   /* real game: light-grey bold COM, ~46% of the bar height */
ui_text(ren, bar.x + bar.w - 38 - text_width("COM", 4), bar.y + (bar.h - 28) / 2, 4, "COM",
166, 166, 166, 40, 40, 40);
} else {        /* real game: white score, ~36% of the bar height, right aligned */
snprintf(buf, sizeof buf, "%d", score[st->player]);
dig_vs = BAR_SCORE_VS;
ui_text(ren, bar.x + bar.w - 32 - text_width(buf, BAR_SCORE_PX), bar.y + (bar.h - (int)(BAR_SCORE_PX * 7.0f + 0.5f)) / 2, BAR_SCORE_PX, buf,
255, 255, 255, 0, 0, 0);
dig_vs = 1.0f;
}
}
const int BW = 208, BX = 1207 - BW, BY = 412;
SDL_Rect cnt = { BX, BY + 6, BW, 50 };
draw_rounded_rect(ren, cnt, 23, 250, 188, 0);
draw_rounded_rect(ren, (SDL_Rect){ cnt.x + 6, cnt.y + 6, cnt.w - 12, cnt.h - 12 }, 17, 0, 0, 0);
color(ren, 255, 170, 0);   ui_disc(ren, cnt.x + 36, cnt.y + cnt.h / 2, 12);
color(ren, 255, 225, 20);  ui_disc(ren, cnt.x + 36, cnt.y + cnt.h / 2, 10);
color(ren, 255, 255, 190); ui_disc(ren, cnt.x + 33, cnt.y + cnt.h / 2 - 3, 3);
snprintf(buf, sizeof buf, "%d", pellets_left);
ui_grad_number(ren, cnt.x + cnt.w / 2 + 8, cnt.y + (cnt.h - 28) / 2, 4, buf);
SDL_Rect mm = { BX, BY + 56 + 7, BW, 226 };
draw_rounded_rect(ren, mm, 30, 250, 188, 0);
SDL_Rect mi = { mm.x + 10, mm.y + 10, mm.w - 20, mm.h - 20 };
draw_rounded_rect(ren, mi, 20, 0, 16, 120);
float ms = fminf((float)(mi.w - 24) / (float)WORLD_W, (float)(mi.h - 24) / (float)WORLD_H);
int ox = mi.x + (mi.w - (int)(WORLD_W * ms)) / 2, oy = mi.y + (mi.h - (int)(WORLD_H * ms)) / 2;
#if MINIMAP_WALLS
color(ren, 255, 210, 0);
for (int y = 0; y < ROWS; y++) {
for (int x = 0; x < COLS; x++) {
if (maze[y][x] == '#') {
SDL_Rect d = { ox + (int)(x * TILE * ms), oy + (int)(y * TILE * ms), (int)(TILE * ms) + 1, (int)(TILE * ms) + 1 };
SDL_RenderFillRect(ren, &d);
}
}
}
#endif
for (int i = 0; i < NGHOSTS; i++) {
if (ghosts[i].in_house) continue;
int gpl = ghost_player[i];
bool grey = ghosts[i].neutral || ghost_is_cpu[i] || gpl < 0 || gpl >= NPLAYERS;
Uint8 mr = grey ? 128 : PLAYER_COL[gpl][0];
Uint8 mg = grey ? 128 : PLAYER_COL[gpl][1];
Uint8 mb = grey ? 128 : PLAYER_COL[gpl][2];
if (solo_mode()) {   /* solo: minimap dots in the ghosts' colours, blue while they are frightened */
if (ghosts[i].eaten) continue;
if (ghosts[i].scared) { mr = 33; mg = 33; mb = 222; } else { mr = GHOST_COL[i][0]; mg = GHOST_COL[i][1]; mb = GHOST_COL[i][2]; }
}
color(ren, mr, mg, mb);
SDL_Rect d = { ox + (int)((ghosts[i].a.x + TILE / 2) * ms) - 6,
oy + (int)((ghosts[i].a.y + TILE / 2) * ms) - 6, 12, 12 };
SDL_RenderFillRect(ren, &d);
}
if (solo_mode()) draw_solo_hud(ren, SCREEN_W / 2, 205);
draw_fruit_sparkles(ren, SCREEN_W / 2, SCREEN_H / 2);
}
enum { GS_RING, GS_G_P1, GS_G_P2, GS_G_P3, GS_G_P4, GS_G_COM, GS_PAC, GS_PAC_ICON, GS_ARROW_DN,
GS_GHOST_ICON, GS_ARROW_L, GS_TAKE, GS_YOURE, GS_GBA, GS_COUNT };
typedef struct { short sx, sy, gx, gy, minw, minh, maxw, maxh; } GsHint;
static const GsHint GS_HINT[GS_COUNT] = {
{  243,    8, 1, 1, 380, 380, 560, 560 },
{  655,  150, 3, 3, 100, 100, 320, 320 },
{  995,  155, 3, 3, 100, 100, 320, 320 },
{  660,  480, 3, 3, 100, 100, 320, 320 },
{  985,  485, 3, 3, 100, 100, 320, 320 },
{ 1320,  165, 3, 3, 100, 100, 320, 340 },
{ 1290,  495, 3, 3, 150, 150, 360, 360 },
{ 1537,   60, 1, 1,  60,  60, 160, 160 },
{ 1537,  157, 1, 1,  30,  40, 130, 130 },
{ 1533,  260, 1, 1,  60,  60, 160, 160 },
{  130,  727, 1, 1, 150,  40, 340, 140 },
{  420,  846, 2, 2, 600,  30, 1100, 110 },
{  390,  948, 2, 2, 500,  80, 1000, 180 },
{  160,  580, 3, 3, 250, 140,  420, 240 },
};
static SDL_Texture *tex_gsel = NULL;
static SDL_Texture *tex_lbl[5];
static SDL_Rect     lbl_sz[5];
static int          lbl_pad = 4;
static float        lbl_unit = 1.0f;
static const short  LBL_SEED[5][2] = { { 380, 517 }, { 380, 575 }, { 380, 633 }, { 380, 692 }, { 380, 750 } };
static int surf_alpha(const SDL_Surface *s, int x, int y) {
if (x < 0 || y < 0 || x >= s->w || y >= s->h) return 0;
return ((const Uint8 *)s->pixels)[(size_t)y * s->pitch + (size_t)x * 4 + 3];
}
static SDL_Texture *make_white_label(SDL_Renderer *ren, const SDL_Surface *s, SDL_Rect r, int pad, int rad) {
int W = r.w + 2 * pad, H = r.h + 2 * pad;
SDL_Surface *t = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_RGBA32);
if (!t) return NULL;
SDL_memset(t->pixels, 0, (size_t)t->pitch * H);
for (int y = 0; y < H; y++) {
Uint8 *dst = (Uint8 *)t->pixels + (size_t)y * t->pitch;
for (int x = 0; x < W; x++, dst += 4) {
int sx = r.x + x - pad, sy = r.y + y - pad;
int a = surf_alpha(s, sx, sy), o = a;
for (int dy = -rad; dy <= rad; dy++)
for (int dx = -rad; dx <= rad; dx++) {
if (dx * dx + dy * dy > rad * rad) continue;
int v = surf_alpha(s, sx + dx, sy + dy);
if (v > o) o = v;
}
if (o == 0) continue;
int c = (255 * a) / o;
dst[0] = dst[1] = dst[2] = (Uint8)c; dst[3] = (Uint8)o;
}
}
SDL_Texture *tx = SDL_CreateTextureFromSurface(ren, t);
SDL_FreeSurface(t);
if (tx) { SDL_SetTextureBlendMode(tx, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(tx, SDL_ScaleModeLinear); }
return tx;
}
static bool ui_wlabel(SDL_Renderer *ren, int cx, int cy, int idx, float k, Uint8 cr, Uint8 cg, Uint8 cb) {
if (idx < 0 || idx > 4 || !tex_lbl[idx]) return false;
float f = k * lbl_unit;
int w = (int)((lbl_sz[idx].w + 2 * lbl_pad) * f + 0.5f), h = (int)((lbl_sz[idx].h + 2 * lbl_pad) * f + 0.5f);
SDL_Rect d = { cx - w / 2, cy - h / 2, w, h };
if (idx == 4) {
SDL_RenderCopy(ren, tex_lbl[idx], NULL, &d);
} else {
SDL_SetTextureColorMod(tex_lbl[idx], cr, cg, cb);
SDL_RenderCopy(ren, tex_lbl[idx], NULL, &d);
SDL_SetTextureColorMod(tex_lbl[idx], 255, 255, 255);
}
return true;
}
static SDL_Rect     gs_rect[GS_COUNT];
static bool         gs_ok[GS_COUNT];
static void load_gsel(const char *path) {
SDL_Surface *raw = IMG_Load(path);
if (!raw) { SDL_Log("load_gsel: cannot open %s", path); return; }
SDL_Surface *s = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_RGBA32, 0);
SDL_FreeSurface(raw);
if (!s) return;
float k = (float)s->w / 1600.0f;
for (int i = 0; i < GS_COUNT; i++) {
const GsHint *h = &GS_HINT[i];
SDL_Rect r;
gs_ok[i] = sheet_cluster(s, (int)(h->sx * k), (int)(h->sy * k),
(int)ceilf(h->gx * k), (int)ceilf(h->gy * k), &r)
&& r.w >= h->minw * k && r.h >= h->minh * k && r.w <= h->maxw * k && r.h <= h->maxh * k;
if (gs_ok[i]) gs_rect[i] = r; else SDL_Log("load_gsel: sprite %d not found", i);
}
lbl_unit = 1.0f / k;
lbl_pad  = (int)(4 * k + 0.5f); if (lbl_pad < 2) lbl_pad = 2;
for (int i = 0; i < 5; i++) {
SDL_Rect r;
if (sheet_cluster(s, (int)(LBL_SEED[i][0] * k), (int)(LBL_SEED[i][1] * k), (int)ceilf(12 * k), (int)ceilf(3 * k), &r)
&& r.w >= 20 * k && r.h >= 20 * k && r.w <= 140 * k && r.h <= 60 * k) {
int rad = (int)(3 * k + 0.5f); if (rad < 2) rad = 2;
tex_lbl[i] = make_white_label(tvRen, s, r, lbl_pad, rad);
lbl_sz[i] = r;
} else SDL_Log("load_gsel: label %d not found", i);
}
tex_gsel = SDL_CreateTextureFromSurface(tvRen, s);
SDL_FreeSurface(s);
if (tex_gsel) { SDL_SetTextureBlendMode(tex_gsel, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(tex_gsel, SDL_ScaleModeLinear); }
}
static bool gs_draw(SDL_Renderer *ren, int id, int cx, int cy, int fit_w, int fit_h, bool flip,
Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
if (!tex_gsel || !gs_ok[id]) return false;
const SDL_Rect *s = &gs_rect[id];
float k = fminf((float)fit_w / s->w, (float)fit_h / s->h);
int w = (int)(s->w * k + 0.5f), h = (int)(s->h * k + 0.5f);
SDL_Rect dst = { cx - w / 2, cy - h / 2, w, h };
SDL_SetTextureColorMod(tex_gsel, r, g, b);
SDL_SetTextureAlphaMod(tex_gsel, a);
SDL_RenderCopyEx(ren, tex_gsel, s, &dst, 0.0, NULL, flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
SDL_SetTextureColorMod(tex_gsel, 255, 255, 255);
SDL_SetTextureAlphaMod(tex_gsel, 255);
return true;
}
/* big cartoon character of player p from gamepad_select_sheet.png (falls back to the pixel ghost); returns half of its drawn height */
static float res_char(SDL_Renderer *ren, int p, float cx, float cy, int size, int anim) {
int id = GS_G_P1 + p;
if (gs_draw(ren, id, (int)cx, (int)cy, size, size, false, 255, 255, 255, 255)) {
float k = fminf((float)size / gs_rect[id].w, (float)size / gs_rect[id].h);
return gs_rect[id].h * k * 0.5f;
}
res_ghost(ren, p, cx, cy, 14, anim);
return 98.0f;
}
static void draw_results_screen(SDL_Renderer *ren) {
color(ren, 255, 140, 0); SDL_RenderClear(ren);
color(ren, 214, 104, 0);
for (int y = 6; y < SCREEN_H; y += 24) { SDL_Rect l = { 0, y, SCREEN_W, 3 }; SDL_RenderFillRect(ren, &l); }
res_banner(ren);
int n = humans_count(), win = winner;
for (int i = 0; i < n; i++) {
float cx = SCREEN_W * 0.5f + ((float)i - (float)(n - 1) * 0.5f) * 300.0f;
float cy = 360.0f + sinf((float)res_timer * 0.10f + (float)i * 1.7f) * 5.0f;
float hh = res_char(ren, i, cx, cy, 230, (res_timer / 14) % 2);
if (i == win && (res_timer / 12) % 2 == 0) {   /* the crown flashes on the winner */
float cw = 120.0f, ch = cw * RS_CROWN.h / RS_CROWN.w;
rs_blit(ren, &RS_CROWN, cx, cy - hh - ch * 0.5f + 14.0f, cw, ch, 0.0, 255, SDL_FLIP_NONE);
}
SDL_Rect pr = { (int)cx - 125, 520, 250, 140 };
menu_pill(ren, pr, 28, 6, PAN_DARK[i][0], PAN_DARK[i][1], PAN_DARK[i][2], 255, PLAYER_COL[i][0], PLAYER_COL[i][1], PLAYER_COL[i][2], 255);
ui_pnum(ren, (int)cx + (i == win ? 22 : 0), pr.y + 34, 46, i, 255, 255, 255);
if (i == win) rs_blit(ren, &RS_PAC, (float)pr.x + 40.0f, (float)pr.y + 32.0f, 54.0f, 58.0f, 0.0, 255, SDL_FLIP_HORIZONTAL);
float f = fit_f("TOTAL SCORE", 200.0f); if (f > 1.2f) f = 1.2f;
res_text(ren, cx, (float)pr.y + 75.0f, f, "TOTAL SCORE", 255, 255, 255, PAN_DARK[i][0], PAN_DARK[i][1], PAN_DARK[i][2]);
SDL_Rect sb = { pr.x + 14, pr.y + 90, pr.w - 28, 38 };
menu_pill(ren, sb, 12, 2, 0, 0, 0, 255, 0, 0, 0, 255);
char buf[16]; snprintf(buf, sizeof buf, "%d", score[i] > 99999 ? 99999 : score[i]);
dig_vs = RESULTS_SCORE_VS;
draw_text_cf(ren, cx, (float)sb.y + 19.0f, 1.5f, buf, 255, 255, 255, 255);
dig_vs = 1.0f;
}
}
static void draw_winner_screen(SDL_Renderer *ren) {
color(ren, 0, 0, 0); SDL_RenderClear(ren);
res_banner(ren);
int p = winner; if (p < 0 || p >= NPLAYERS) p = 0;
const float gx = SCREEN_W * 0.5f, gy = 455.0f;
float bob = sinf((float)res_timer * 0.09f) * 5.0f;
float hh = res_char(ren, p, gx, gy + bob, 250, (res_timer / 14) % 2);
float chh = 120.0f * RS_CROWN.h / RS_CROWN.w;
rs_blit(ren, &RS_CROWN, gx, gy + bob - hh - chh * 0.5f + 14.0f, 120.0f, chh, 0.0, 255, SDL_FLIP_NONE);
static const Uint8 CONF[6][3] = { { 255, 150, 20 }, { 80, 220, 60 }, { 255, 220, 40 }, { 60, 120, 255 }, { 255, 70, 70 }, { 255, 130, 220 } };
for (int i = 0; i < 6; i++) {
int tl = res_timer - (WIN_LETTER_START + WIN_LETTER_GAP * i);
if (tl < 0) continue;
float ang = (270.0f + ((float)i - 2.5f) * 26.0f) * 3.14159265f / 180.0f;
float lx = gx + cosf(ang) * 240.0f, ly = (gy - 10.0f) + sinf(ang) * 240.0f;
float q = fx_clamp((float)tl / 10.0f), m = q - 1.0f;
float sc = 1.0f + 2.2f * m * m * m + 1.2f * m * m;   /* quick pop with a little overshoot */
const SDL_Rect *ls = &RS_LETTER[WIN_LETTER[i]];
rs_blit(ren, ls, lx, ly, ls->w * 0.78f * sc, ls->h * 0.78f * sc, (double)(ang * 180.0f / 3.14159265f + 90.0f), (Uint8)(255.0f * fx_clamp(q * 3.0f)), SDL_FLIP_NONE);
if (tl < 70) {   /* confetti burst for this letter */
float tt = (float)tl, fade = 1.0f - (tt / 70.0f) * (tt / 70.0f);
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
for (int k = 0; k < 40; k++) {
unsigned h = (unsigned)(i * 977 + k * 131);
float a = gc_hash(h + 1u) * 6.2831853f, sp = 2.0f + gc_hash(h + 2u) * 8.0f;
float dist = sp * (1.0f - powf(0.93f, tt)) / 0.07f;
float px = lx + cosf(a) * dist, py = ly + sinf(a) * dist * 0.9f + 0.07f * tt * tt;
const Uint8 *c = CONF[(k + i) % 6];
SDL_SetRenderDrawColor(ren, c[0], c[1], c[2], (Uint8)(255.0f * fade));
SDL_Rect r = { (int)px, (int)py, 4 + (int)(gc_hash(h + 3u) * 4.0f), 7 + (int)(gc_hash(h + 4u) * 6.0f) };
SDL_RenderFillRect(ren, &r);
}
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
}
SDL_Rect pill = { SCREEN_W / 2 - 190, 596, 380, 84 };
menu_pill(ren, pill, 30, 7, PLAYER_COL[p][0], PLAYER_COL[p][1], PLAYER_COL[p][2], 255, 0, 0, 0, 255);
float fw = text_wf("PLAYER", 1.8f), nw = text_wf("0", 3.2f), total = fw + 24.0f + nw, x0 = SCREEN_W * 0.5f - total * 0.5f;
char nb[4]; snprintf(nb, sizeof nb, "%d", p + 1);
draw_text_f(ren, x0, 638.0f, 1.8f, "PLAYER", PLAYER_COL[p][0], PLAYER_COL[p][1], PLAYER_COL[p][2], 255);
draw_text_f(ren, x0 + fw + 24.0f, 638.0f, 3.2f, nb, PLAYER_COL[p][0], PLAYER_COL[p][1], PLAYER_COL[p][2], 255);
if (res_timer > 190 && (res_timer / 30) % 2 == 0) draw_text_cf(ren, SCREEN_W * 0.5f, 702.0f, 1.0f, "PRESS A FOR THE MENU", 255, 240, 160, 255);
}
static void portrait_fallback(SDL_Renderer *ren, int cx, int cy, int pp, bool pacman) {
const GameTex *g = game_tex_for(ren);
if (!g) return;
const float sc = 3.4f;
Canvas c = { .area = { 0, 0, SCREEN_W, SCREEN_H }, .scale = sc,
.cam_x = -(int)(cx / sc), .cam_y = -(int)(cy / sc), .is_circle = false };
if (pacman) blit_spr(ren, &c, g->chr, &PAC_SPR[0][1], 0, 0);
else {
Spr s = GHOST_SPR(6, pp < 0 ? NEUTRAL_ROW : pp);
blit_spr(ren, &c, (pp < 0 && g->chr_gray) ? g->chr_gray : g->chr, &s, 0, 0);
}
}
static float clamp01(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
static float smooth01(float t) { t = clamp01(t); return t * t * (3.0f - 2.0f * t); }
static float pop_scale(int t) {
if (t < 0) return 1.0f;
float u = clamp01((float)t / 22.0f);
return 1.0f + 0.28f * sinf(u * 3.14159265f) * (1.0f - u * 0.4f);
}
static void draw_pac_marker(SDL_Renderer *ren, int x, int bob, float scale) {
int s = (int)(scale * 100.0f);
if (!gs_draw(ren, GS_PAC_ICON, x, 92, s, s, false, 255, 255, 255, 255)) {
color(ren, 255, 200, 0); ui_disc(ren, x, 92, (int)(34 * scale));
}
gs_draw(ren, GS_ARROW_DN, x, 160 + bob, (int)(scale * 62.0f), (int)(scale * 70.0f), false, 255, 255, 255, 255);
}
static int take_shown(int pp) {
if (pp < 0 || pp >= NPLAYERS) return 0;
float u = smooth01((float)(take_timer - TAKE_COUNT_START) / (float)(TAKE_COUNT_END - TAKE_COUNT_START));
if (u >= 1.0f) return take_new[pp];
int v = take_old[pp] + (int)((float)(take_new[pp] - take_old[pp]) * u);
return v / 10 * 10;
}
static void draw_roles_screen(SDL_Renderer *ren, bool take) {
static const int CXS[NPLAYERS] = { 190, 490, 790, 1090 };
const int CY = 318, R = 125, PILL_Y = 494, PASS_Y = 594;
const float LBL_K = 0.80f;
const int humans = humans_count();
char buf[24];
color(ren, 0, 0, 0); SDL_RenderClear(ren);
int from_slot = take ? slot_of_player(take_from, humans) : -1;
int to_slot   = take ? slot_of_player(take_to,   humans) : -1;
float pass_t  = take ? smooth01((float)(take_timer - TAKE_PASS_START) / (float)(TAKE_PASS_END - TAKE_PASS_START)) : 0.0f;
bool  arrived = take && take_timer >= TAKE_PASS_END;
int   since   = arrived ? take_timer - TAKE_PASS_END : -1;
int   pop_t   = take ? since : (role_phase >= 2 ? role_timer : -1);
int near_idx = role_cur;
float mx = (float)CXS[slot_of_player(role_list[role_cur], humans)];
int bob = (int)(6.0f * sinf((float)frame * 0.25f));
if (take) {
SDL_Rect sbox = { SCREEN_W / 2 - 100, 10, 200, 120 };
if (tex_ui_tv) SDL_RenderCopy(ren, tex_ui_tv, &UI_SCORE_BOX, &sbox);
else           draw_text_center(ren, SCREEN_W / 2, 20, 5, "SCORE", 255, 230, 0);
snprintf(buf, sizeof buf, "%d", TARGETS[target_idx]);
draw_score_box_num(ren, SCREEN_W / 2, sbox.y + (int)(sbox.h * 0.492f) + 17, sbox.w, 5.0f * 7.0f / FONT_CAP, buf);
}
for (int s = 0; s < NPLAYERS; s++) {
int  pp  = slot_player(s, humans), cx = CXS[s];
bool com = pp < 0;
bool pacman;
if (take)  pacman = !com && (arrived ? pp == take_to : pp == take_from);
else       pacman = !com && role_phase >= 1 && role_list[near_idx] == pp;
int lit = 255;
if (!take && !com) {
if (role_phase >= 1)       lit = pacman ? 255 : 120;
else                       lit = (role_list[near_idx] == pp) ? 255 : 150;
}
if (com) lit = 255;
Uint8 base = 150;
Uint8 fr = (Uint8)((com ? base : PLAYER_COL[pp][0]) * lit / 255);
Uint8 fg = (Uint8)((com ? base : PLAYER_COL[pp][1]) * lit / 255);
Uint8 fb = (Uint8)((com ? base : PLAYER_COL[pp][2]) * lit / 255);
bool hot = !com && !take && role_list[near_idx] == pp;
if (hot) { color(ren, 255, 240, 120); ui_disc(ren, cx, CY, R + 9); }
Uint8 rr = (Uint8)(fr * 58 / 100), rg = (Uint8)(fg * 58 / 100), rb = (Uint8)(fb * 58 / 100);
color(ren, rr, rg, rb); ui_disc(ren, cx, CY, R + 4);
color(ren, fr, fg, fb); ui_disc(ren, cx, CY, R - 3);
gs_draw(ren, GS_RING, cx, CY, 2 * R + 8, 2 * R + 8, false, rr, rg, rb, 255);
int  gid = com ? GS_G_COM : pacman ? GS_PAC : GS_G_P1 + pp;
float sc = pacman ? pop_scale(pop_t) : 1.0f;
int  box = (int)(2 * R * (take ? 0.77f : 0.84f) * sc);
Uint8 pm = (Uint8)(com ? 255 : lit);
Uint8 alpha = (com && !take) ? 170 : 255;
if (!gs_draw(ren, gid, cx, CY + 4, box, box, false, pm, pm, pm, alpha))
portrait_fallback(ren, cx, CY, com ? -1 : pp, pacman);
if (!take) {
SDL_Rect pill = { cx - 85, PILL_Y - 25, 170, 50 };
menu_pill(ren, pill, 22, 4, com ? 120 : fr, com ? 120 : fg, com ? 120 : fb, 255, 0, 0, 0, 255);
if (!ui_wlabel(ren, cx, PILL_Y, com ? 4 : pp, LBL_K, fr, fg, fb)) ui_pnum(ren, cx, PILL_Y, 40, com ? -1 : pp, fr, fg, fb);
} else {
int lx = cx + (int)(R * 0.80f), ly = CY + (int)(R * 0.82f);
if (!ui_wlabel(ren, lx, ly, com ? 4 : pp, LBL_K, fr, fg, fb)) ui_pnum(ren, lx, ly, 46, com ? -1 : pp, fr, fg, fb);
if (!com) {
SDL_Rect pill = { cx - 128, PILL_Y - 30, 256, 60 };
menu_pill(ren, pill, 24, 4, fr, fg, fb, 255, 0, 0, 0, 255);
snprintf(buf, sizeof buf, "%d", take_shown(pp));
ui_text(ren, cx - text_width(buf, 4) / 2, PILL_Y - 14, 4, buf, 255, 255, 255, 0, 0, 0);
{   /* +/- difference, shown before the scores count to their new values */
int d = take_new[pp] - take_old[pp];
if (d != 0 && take_timer >= TAKE_DIFF_START && take_timer < TAKE_COUNT_END + 20) {
float fa = fminf(clamp01((float)(take_timer - TAKE_DIFF_START) / 12.0f), clamp01((float)(TAKE_COUNT_END + 20 - take_timer) / 20.0f));
Uint8 da = (Uint8)(255.0f * smooth01(fa));
SDL_Texture *dft = font_ready ? font_for(ren) : NULL;
if (dft) SDL_SetTextureAlphaMod(dft, da);
char db[16]; snprintf(db, sizeof db, "%c%d", d > 0 ? '+' : '-', d > 0 ? d : -d);
int dpx = (take_timer - TAKE_DIFF_START) < 8 ? 6 : 5;
ui_text(ren, cx - text_width(db, dpx) / 2, PILL_Y + 38 - (dpx == 6 ? 4 : 0), dpx, db,
255, 255, 255, 0, 0, 0);
if (dft) SDL_SetTextureAlphaMod(dft, 255);
}
}
}
}
}
if (!take) {
if (role_n > 0) {
float s = 1.0f;
if (role_phase >= 1) s = pop_scale(role_timer);
draw_pac_marker(ren, (int)mx, role_phase >= 1 ? bob : 0, s);
}
for (int s = 0; s < NPLAYERS; s++)
if (slot_player(s, humans) < 0)
gs_draw(ren, GS_GHOST_ICON, CXS[s], 92, 92, 92, false, 255, 255, 255, 255);
if (role_phase >= 1) {
float u = smooth01((float)role_timer / 14.0f);
int w = (int)(640 * (0.6f + 0.4f * u));
if (!gs_draw(ren, GS_YOURE, SCREEN_W / 2, 618, w, 110, false, 255, 255, 255, (Uint8)(255 * u))) {
SDL_Rect b = { SCREEN_W / 2 - 300, 575, 600, 90 };
menu_pill(ren, b, 14, 5, 200, 20, 10, 255, 255, 150, 10, 255);
draw_text_center(ren, SCREEN_W / 2, 600, 6, "YOU'RE PAC-MAN!", 255, 235, 0);
}
}
return;
}
int sx = CXS[from_slot], dx = CXS[to_slot];
int dir = dx > sx ? 1 : -1;
bool same = (from_slot == to_slot);
bool show_pass = take_timer >= TAKE_PASS_START;
Uint8 pa = (Uint8)(255.0f * smooth01((float)(take_timer - TAKE_PASS_START) / 18.0f));   /* fade in with the diff fading out */   /* arrow + Game Boy only appear once the points are settled */
if (show_pass && !same && !gs_draw(ren, GS_ARROW_L, sx, PASS_Y, 190, 58, dir > 0, 255, 255, 255, pa)) {
SDL_Rect r = { sx - 80, PASS_Y - 14, 160, 28 };
color(ren, 255, 200, 0); SDL_RenderFillRect(ren, &r);
}
float gx = lerpf((float)sx, (float)dx, pass_t);
int   gy = PASS_Y + ((arrived || same) ? bob / 2 : -(int)(18.0f * sinf(pass_t * 3.14159265f)));
if (show_pass && !gs_draw(ren, GS_GBA, (int)gx, gy, 150, 96, false, 255, 255, 255, pa)) {
if (mtex_tv.sheet) { SDL_Rect d = { (int)gx - 70, gy - 58, 140, 115 }; SDL_RenderCopy(ren, mtex_tv.sheet, &SPR_GBA, &d); }
else { SDL_Rect d = { (int)gx - 60, gy - 40, 120, 80 }; menu_pill(ren, d, 12, 5, 70, 60, 150, 255, 120, 150, 120, 255); }
}
Uint8 ba = (Uint8)(arrived && ((frame / 25) % 2) ? 170 : 255); if (ba > pa) ba = pa;
if (show_pass && !gs_draw(ren, GS_TAKE, SCREEN_W / 2, 680, 900, 60, false, 255, 255, 255, ba)) {
SDL_Rect b = { 90, 652, 1100, 56 };
color(ren, 200, 0, 0); SDL_RenderFillRect(ren, &b);
SDL_Rect in = { b.x, b.y + 4, b.w, b.h - 8 };
color(ren, 0, 0, 0); SDL_RenderFillRect(ren, &in);
draw_text_center(ren, SCREEN_W / 2, b.y + 15, 3, "TAKE THE GAME BOY ADVANCE AND PRESS START.", 235, 235, 0);
}
}
#define INTRO_ZOOM_START 0.45f
static void update_intro_zoom(void) {
if (solo_mode()) { intro_zoom = 1.0f; return; }   /* 1 player: the camera stays as it is during the intro */
if (state == ST_ROLE && role_phase == 2) {
float t = clamp01((float)role_timer / (float)ZOOM_FRAMES);
t = 0.5f * t + 0.5f * smooth01(t);
intro_zoom = INTRO_ZOOM_START * powf(1.0f / INTRO_ZOOM_START, t);
} else intro_zoom = 1.0f;
}
/* ================= NEW SPLIT: TV = the game only, GamePad = dashboard ================= */
static void drc_spr(SDL_Renderer *ren, SDL_Texture *tex, const Spr *s, int cx, int cy, float k) {
if (!tex) return;
Canvas cv = { .area = { 0, 0, SCREEN_W, SCREEN_H }, .scale = k, .cam_x = (int)(-cx / k), .cam_y = (int)(-cy / k), .is_circle = false };
blit_spr(ren, &cv, tex, s, 0, 0);
}
/* TV: the whole maze and nothing else (zoom > 1 = intro camera that follows Pac-Man and pulls back) */
#define TV_FRAME_T 12   /* thickness of the gold frame around the solo maze (px) */
static void draw_gold_frame(SDL_Renderer *ren, SDL_Rect in, int t) {
static const Uint8 L[3][3] = { { 255, 236, 150 }, { 250, 188, 0 }, { 120, 76, 0 } };   /* inner highlight, gold body, dark outer edge */
static const int W[3] = { 3, 6, 3 };
int off = 0;
for (int i = 0; i < 3; i++) {
SDL_Rect o = { in.x - off - W[i], in.y - off - W[i], in.w + 2 * (off + W[i]), in.h + 2 * (off + W[i]) };
SDL_Rect b[4] = { { o.x, o.y, o.w, W[i] }, { o.x, o.y + o.h - W[i], o.w, W[i] }, { o.x, o.y + W[i], W[i], o.h - 2 * W[i] }, { o.x + o.w - W[i], o.y + W[i], W[i], o.h - 2 * W[i] } };
color(ren, L[i][0], L[i][1], L[i][2]);
for (int k = 0; k < 4; k++) SDL_RenderFillRect(ren, &b[k]);
off += W[i];
}
(void)t;
}
static void draw_tv_game(SDL_Renderer *ren, float zoom) {
color(ren, 0, 0, 0); SDL_RenderClear(ren);
draw_scrolling_bg(ren);
float base = (float)(SCREEN_H - 2 * TV_FRAME_T) / (float)WORLD_H;
int mw = (int)(WORLD_W * base);
Canvas c = { .area = { (SCREEN_W - mw) / 2, TV_FRAME_T, mw, SCREEN_H - 2 * TV_FRAME_T }, .scale = base, .cam_x = 0, .cam_y = 0, .is_circle = false };
if (zoom > 1.001f) {
c.scale = base * zoom;
float vw = (float)c.area.w / c.scale, vh = (float)c.area.h / c.scale;
int cx = pac.x + TILE / 2 - (int)(vw * 0.5f), cy = pac.y + TILE / 2 - (int)(vh * 0.5f);
if (cx > WORLD_W - (int)vw) cx = WORLD_W - (int)vw;
if (cy > WORLD_H - (int)vh) cy = WORLD_H - (int)vh;
if (cx < 0) cx = 0;
if (cy < 0) cy = 0;
c.cam_x = cx; c.cam_y = cy;
}
draw_world(ren, &c, false);
draw_gold_frame(ren, c.area, TV_FRAME_T);
}
/* the in-game TV picture. Online every console shows its OWN view of the shared game: Pac-Man the whole maze (like the 1 player mode), a ghost its own round view */
static void draw_tv_play(SDL_Renderer *ren) {
if (net_match && pac_player == net_my_slot) draw_tv_game(ren, 1.0f); else draw_tv_game_ui(ren);
}
static void draw_clock(SDL_Renderer *ren) {
    if (!time_limit() || state != ST_PLAY) return;
    int sec = (time_limit() - match_clock + 59) / 60; char b[16];
    if (sec > 0) snprintf(b, sizeof b, "%d:%02d", sec / 60, sec % 60); else snprintf(b, sizeof b, "OVERTIME");
    draw_text_cf(ren, 110.0f, 62.0f, 2.0f, b, 255, sec > 30 ? 255 : 80, sec > 30 ? 255 : 80, 255);
}
static void draw_net_overlay(SDL_Renderer *ren) {   /* online: "waiting" banner while another player's input is late, plus the desync warning */
if (net_match || (state == ST_ONLINE && on_page == ON_HOST)) {
Uint32 now = SDL_GetTicks(); int row = 0;
for (int k = 0; k < 4; k++) if (feed[k].t && now - feed[k].t < 4000) {
SDL_Rect box = { 12, 100 + row * 40, 330, 34 }; draw_rounded_rect(ren, box, 10, 12, 7, 5);
float f = fminf(20.0f / FONT_CAP, fit_f(feed[k].text, 310.0f));
draw_text_f(ren, 22.0f, (float)(box.y + 17), f, feed[k].text, 255, 255, 255, 255); row++;
}
if (chat_set >= 0 && now - chat_open_t < 3000) {
static const char KEY[4] = { 'A', 'B', 'X', 'Y' };
for (int k = 0; k < 4; k++) {
char l[40]; snprintf(l, sizeof l, "%c  %s", KEY[k], CHAT[chat_pick[chat_set * 4 + k]]);
SDL_Rect box = { 12, 280 + k * 44, 330, 38 }; draw_rounded_rect(ren, box, 10, 24, 16, 104);
draw_text_f(ren, 24.0f, (float)(box.y + 19), 20.0f / FONT_CAP, l, 250, 196, 0, 255);
}
if (now < chat_until) draw_text_f(ren, 24.0f, 470.0f, 20.0f / FONT_CAP, "CHAT COOLING DOWN", 255, 90, 90, 255);
}
}
if (net_match && state == ST_WINNER && res_timer > 190) draw_text_cf(ren, 640.0f, 625.0f, 24.0f / FONT_CAP, net_sess && net_status == NET_IN_LOBBY ? (net_quick ? "A  PLAY AGAIN        B  LEAVE        L / R  CHAT" : "A  REMATCH        B  LEAVE        L / R  CHAT") : "THE ROOM HAS CLOSED  -  A TO LEAVE", 255, 255, 255, 255);
if (net_match && (state == ST_RESULTS || state == ST_WINNER) && elo_done) {
char l[80];
if (net_rated) snprintf(l, sizeof l, "%s   %s %d   %+d", prof.name, tier(elo_after), elo_after, elo_after - elo_before);
else snprintf(l, sizeof l, "CASUAL MATCH - RATING UNCHANGED");
SDL_Rect box = { 290, 650, 700, 56 }; draw_rounded_rect(ren, box, 20, 12, 7, 5);
draw_text_cf(ren, 640.0f, 678.0f, 28.0f / FONT_CAP, l, 250, 196, 0, 255);
}
if (!net_match) return;
if (net_stall_since && SDL_GetTicks() - net_stall_since > 400) {
SDL_Rect bar = { 0, SCREEN_H / 2 - 40, SCREEN_W, 80 };
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND); color_a(ren, 0, 0, 0, 170); SDL_RenderFillRect(ren, &bar); SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
draw_text_cf(ren, SCREEN_W / 2.0f, SCREEN_H / 2.0f, 40.0f / FONT_CAP, "WAITING FOR PLAYERS...", 250, 196, 0, 255);
}
if (net_desync_f >= 0) { char b[48]; snprintf(b, sizeof b, "OUT OF SYNC (FRAME %d)", net_desync_f); draw_text_cf(ren, SCREEN_W / 2.0f, 24.0f, 22.0f / FONT_CAP, b, 255, 60, 60, 255); }
}
static void draw_drc_dashboard(SDL_Renderer *ren) {
char buf[32];
mm_modern_bg(ren);   /* background only: no orange triangle and no Pac-Man chase on the GamePad dashboard */
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
const GameTex *gt = game_tex_for(ren);
/* ---- top band: goal, pellets left, lives (solo) / who is Pac-Man (versus) ---- */
SDL_Rect sbox = { 40, 14, 230, 138 };
SDL_Texture *ut = ui_tex(ren);
if (ut) SDL_RenderCopy(ren, ut, &UI_SCORE_BOX, &sbox);
else draw_text_center(ren, sbox.x + sbox.w / 2, 24, 5, solo_mode() ? "SCORE" : "GOAL", 255, 230, 0);
snprintf(buf, sizeof buf, "%d", solo_mode() ? (score[pac_player] > 99999 ? 99999 : score[pac_player]) : TARGETS[target_idx]);
draw_score_box_num(ren, sbox.x + sbox.w / 2, sbox.y + (int)(sbox.h * 0.492f) + 21, sbox.w, 7.0f * 7.0f / FONT_CAP, buf);
{
SDL_Rect cnt = { 300, 52, 208, 50 };
draw_rounded_rect(ren, cnt, 23, 250, 188, 0);
draw_rounded_rect(ren, (SDL_Rect){ cnt.x + 6, cnt.y + 6, cnt.w - 12, cnt.h - 12 }, 17, 0, 0, 0);
color(ren, 255, 170, 0);   ui_disc(ren, cnt.x + 36, cnt.y + cnt.h / 2, 12);
color(ren, 255, 225, 20);  ui_disc(ren, cnt.x + 36, cnt.y + cnt.h / 2, 10);
color(ren, 255, 255, 190); ui_disc(ren, cnt.x + 33, cnt.y + cnt.h / 2 - 3, 3);
snprintf(buf, sizeof buf, "%d", pellets_left);
ui_grad_number(ren, cnt.x + cnt.w / 2 + 8, cnt.y + (cnt.h - 28) / 2, 4, buf);
draw_text_cf(ren, (float)(cnt.x + cnt.w / 2), 128.0f, 0.9f, "PELLETS LEFT", 235, 235, 235, 255);
}
if (solo_mode()) draw_solo_hud(ren, 770, 83);
else {
SDL_Rect box = { 770 - 150, 83 - 31, 300, 62 };
menu_pill(ren, box, 22, 4, 250, 188, 0, 255, 0, 0, 0, 215);
if (gt) drc_spr(ren, gt->chr, &PAC_SPR[0][1], box.x + 38, 83, 0.9f);
draw_text_f(ren, (float)(box.x + 72), 83.0f, 1.3f, "PAC-MAN", 255, 255, 255, 255);
Uint8 br, bg, bb; bright_col(PLAYER_COL[pac_player], &br, &bg, &bb);
ui_pnum(ren, box.x + box.w - 50, 83, 38, pac_player, br, bg, bb);
}
/* ---- leaderboard (humans sorted by score, COM seats last) ---- */
Seat seats[NPLAYERS]; build_seats(seats);
int order[NPLAYERS], n = 0;
for (int s = 0; s < NPLAYERS; s++) if (!seats[s].com) order[n++] = s;
for (int i = 1; i < n; i++) {
int key = order[i], j = i - 1;
while (j >= 0 && score[seats[order[j]].player] < score[seats[key].player]) { order[j + 1] = order[j]; j--; }
order[j + 1] = key;
}
int humans_n = n;
for (int s = 0; s < NPLAYERS; s++) if (seats[s].com) order[n++] = s;
for (int k = 0; k < NPLAYERS; k++) {
const Seat *st = &seats[order[k]];
SDL_Rect bar = { 40, 172 + k * 112, 580, 100 };
bool is_com = st->com, neutral = is_com && !st->claimed;
Uint8 r = 124, g = 124, b = 124;
if (!neutral) { r = PLAYER_COL[st->player][0]; g = PLAYER_COL[st->player][1]; b = PLAYER_COL[st->player][2]; }
if (st->pac) { SDL_Rect o = { bar.x - 6, bar.y - 6, bar.w + 12, bar.h + 12 }; menu_pill(ren, o, 22, 4, 255, 230, 0, 255, 0, 0, 0, 0); }
if (neutral) menu_pill(ren, bar, 18, 5, r, g, b, 255, 31, 31, 31, 255);
else         menu_pill(ren, bar, 18, 5, r, g, b, 255, r / 6, g / 6, b / 6, 255);
if (!is_com && k < humans_n) { char rk[4]; snprintf(rk, sizeof rk, "%d", k + 1); draw_text_cf(ren, (float)(bar.x + 38), (float)(bar.y + bar.h / 2), 1.6f, rk, 255, 255, 255, 255); }
if (!is_com) ui_pnum(ren, bar.x + 112, bar.y + bar.h / 2, 54, st->player, r, g, b);
if (gt) {
int icx = bar.x + 214, icy = bar.y + bar.h / 2;
if (st->pac) drc_spr(ren, gt->chr, &PAC_SPR[0][1], icx, icy, 1.5f);
else if (st->ghost >= 0 || neutral) {
Spr s = GHOST_SPR(3 * 2 + 0, neutral ? NEUTRAL_ROW : st->player);
drc_spr(ren, (neutral && gt->chr_gray) ? gt->chr_gray : gt->chr, &s, icx, icy, 1.5f);
}
}
if (is_com) ui_text(ren, bar.x + bar.w - 38 - text_width("COM", 5), bar.y + (bar.h - 35) / 2, 5, "COM", 166, 166, 166, 40, 40, 40);
else {
snprintf(buf, sizeof buf, "%d", score[st->player]);
dig_vs = BAR_SCORE_VS;
ui_text(ren, bar.x + bar.w - 34 - text_width(buf, 6), bar.y + (bar.h - 42) / 2, 6, buf, 255, 255, 255, 0, 0, 0);
dig_vs = 1.0f;
}
}
/* ---- minimap with walls, pellets, Pac-Man, ghosts ---- */
{
const bool blind = net_match && pac_player != net_my_slot;   /* online ghost: the GamePad minimap shows walls and ghosts only, like the TV one, never Pac-Man */
SDL_Rect mm = { 650, 176, 232, 360 };
draw_rounded_rect(ren, mm, 26, 250, 188, 0);
SDL_Rect mi = { mm.x + 9, mm.y + 9, mm.w - 18, mm.h - 18 };
draw_rounded_rect(ren, mi, 18, 0, 16, 120);
float ms = fminf((float)(mi.w - 20) / (float)WORLD_W, (float)(mi.h - 20) / (float)WORLD_H);
int ox = mi.x + (mi.w - (int)(WORLD_W * ms)) / 2, oy = mi.y + (mi.h - (int)(WORLD_H * ms)) / 2;
int ts = (int)(TILE * ms) + 1;
for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) {
SDL_Rect d = { ox + (int)(x * TILE * ms), oy + (int)(y * TILE * ms), ts, ts };
if (maze[y][x] == '#') { color(ren, 36, 70, 205); SDL_RenderFillRect(ren, &d); }
else if (maze[y][x] == '-') { color(ren, 255, 184, 222); SDL_Rect dd = { d.x, d.y + ts / 2 - 1, ts, 2 }; SDL_RenderFillRect(ren, &dd); }
else if (!blind && pellet[y][x]) {
int sz = power[y][x] ? 5 : 2;
color(ren, 255, 235, 190);
SDL_Rect dd = { d.x + ts / 2 - sz / 2, d.y + ts / 2 - sz / 2, sz, sz }; SDL_RenderFillRect(ren, &dd);
}
}
if (fruit_on && !blind) { color(ren, 230, 20, 40); ui_disc(ren, ox + (int)((fruit_tx * TILE + TILE / 2) * ms), oy + (int)((fruit_ty * TILE + TILE / 2) * ms), 4); }
for (int i = 0; i < NGHOSTS; i++) {
if (ghosts[i].in_house) continue;
int gpl = ghost_player[i];
bool grey = ghosts[i].neutral || ghost_is_cpu[i] || gpl < 0 || gpl >= NPLAYERS;
Uint8 mr = grey ? 128 : PLAYER_COL[gpl][0], mg = grey ? 128 : PLAYER_COL[gpl][1], mb = grey ? 128 : PLAYER_COL[gpl][2];
if (solo_mode()) {
if (ghosts[i].eaten) continue;
if (ghosts[i].scared) { mr = 33; mg = 33; mb = 222; } else { mr = GHOST_COL[i][0]; mg = GHOST_COL[i][1]; mb = GHOST_COL[i][2]; }
}
color(ren, mr, mg, mb);
SDL_Rect d = { ox + (int)((ghosts[i].a.x + TILE / 2) * ms) - 5, oy + (int)((ghosts[i].a.y + TILE / 2) * ms) - 5, 10, 10 };
SDL_RenderFillRect(ren, &d);
}
if (!blind) { color(ren, 255, 230, 0);
ui_disc(ren, ox + (int)((pac.x + TILE / 2) * ms), oy + (int)((pac.y + TILE / 2) * ms), 6); }
}
/* ---- power meter ---- */
{
draw_text_f(ren, 910.0f, 192.0f, 1.0f, "POWER", 235, 235, 235, 255);
SDL_Rect tr = { 910, 212, 280, 26 };
menu_pill(ren, tr, 10, 3, 24, 16, 104, 255, 0, 0, 0, 255);
int den = solo_mode() ? solo_fright_frames() : FRIGHT_FRAMES; if (den < 1) den = 1;
float f = fright_timer > 0 ? (float)fright_timer / (float)den : 0.0f; if (f > 1.0f) f = 1.0f;
int w = (int)((float)(tr.w - 12) * f);
if (w > 0) { SDL_Rect fl = { tr.x + 6, tr.y + 6, w, tr.h - 12 }; bool blink = fright_timer < FRIGHT_FLASH && ((gframe / 10) % 2 == 0); color(ren, blink ? 255 : 60, blink ? 255 : 120, 255); SDL_RenderFillRect(ren, &fl); }
}
SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}
static void draw_intro_cams(SDL_Renderer *ren) {
update_intro_zoom();
if (solo_mode()) draw_tv_game(ren, 1.0f / intro_zoom); else draw_tv_play(ren);
intro_zoom = 1.0f;
}
static void draw_drc_notice(SDL_Renderer *ren, SDL_Rect area, bool press_start) {
if (press_start) {
color(ren, 245, 245, 245); SDL_RenderFillRect(ren, &area);
SDL_Rect pill = { area.x + area.w / 2 - 190, area.y + area.h / 2 - 40, 380, 80 };
bool on = ((frame / 20) % 2) == 0;
menu_pill(ren, pill, 26, 6, 200, 30, 10, 255, 255, on ? 150 : 110, 10, 255);
ui_text(ren, area.x + area.w / 2 - text_width("PRESS START!", 5) / 2, pill.y + 23, 5, "PRESS START!", 255, 235, 0, 110, 20, 0);
} else {
color(ren, 0, 40, 140); SDL_RenderFillRect(ren, &area);
draw_text_center(ren, area.x + area.w / 2, area.y + area.h / 2 - 12, 3, "LOOK AT THE TV SCREEN !", 120, 230, 255);
}
}
/* SDL_CONTROLLERDEVICEREMOVED, handled BEFORE open_pads() closes the handle: if the controller belonged to a player in a local match,
   remember which one it was and queue the trip back to the main menu (disc_apply() runs it as soon as no fade is in progress). */
static void controller_lost(SDL_JoystickID id) {
if (net_match) return;   /* online matches have their own disconnect handling */
if (!(state == ST_ROLE || state == ST_PLAY || state == ST_TAKE || state == ST_DYING)) return;
SDL_GameController *lost = NULL;
for (int k = 0; k < 8; k++)
if (pads[k] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[k])) == id) { lost = pads[k]; break; }
if (!lost) return;
int idx = -1;
for (int i = 0; i < phys_n; i++) if (phys_pad[i] == lost) { idx = i; break; }
if (idx < 0) return;
int who = -1, humans = humans_count();
for (int p = 0; p < humans && p < NPLAYERS; p++) if (pad_of_player[p] == idx) { who = p; break; }
if (who < 0) return;   /* a spare controller nobody is playing with */
bool is_gp = name_has_gamepad(SDL_GameControllerName(lost));
snprintf(disc_l1, sizeof disc_l1, "PLAYER %d %s DISCONNECTED", who + 1, is_gp ? "GAMEPAD" : "CONTROLLER");
snprintf(disc_l2, sizeof disc_l2, "RETURNING TO THE MAIN MENU");
disc_pending = true;
}
static void disc_apply(void) {
if (!disc_pending || fade_dir != 0) return;
disc_pending = false;
if (!(state == ST_ROLE || state == ST_PLAY || state == ST_TAKE || state == ST_DYING)) return;   /* the match ended by itself meanwhile */
disc_show = true; disc_t0 = 0;
pause_leaving = true;   /* silences the match audio, same as RETURN TO MAIN MENU in the pause menu */
stop_all_sfx();
stage_music_fade(0.6f);
trigger_transition(ST_MENU);
}
int main(int argc, char **argv) {
(void)argc; (void)argv;
if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_AUDIO) != 0) return 1;
#ifdef __WIIU__
ProcUIRegisterCallback(PROCUI_CALLBACK_RELEASE, home_release_cb, NULL, 50);    /* ProcUI is up now (SDL's video init started it); SDL's own callbacks use priority 100 */
ProcUIRegisterCallback(PROCUI_CALLBACK_ACQUIRE, home_acquire_cb, NULL, 150);
SDL_EventState(SDL_SYSWMEVENT, SDL_ENABLE);   /* software keyboard OK / Cancel */
#endif
load_wav("fs:/vol/content/chomp.wav",        &wav_chomp);
load_wav("fs:/vol/content/eat_ghost.wav",    &wav_eat_ghost);
load_wav("fs:/vol/content/death.wav",        &wav_death);
load_wav("fs:/vol/content/power.wav",        &wav_power);
load_wav("fs:/vol/content/spawn.wav",        &wav_spawn);
load_wav("fs:/vol/content/fruit_spawn.wav",  &wav_fruit);
load_wav("fs:/vol/content/intro_music.wav",  &wav_intro);
load_wav("fs:/vol/content/intro_music2.wav", &wav_intro2);
load_wav("fs:/vol/content/intro_music3.wav", &wav_intro3);
load_wav("fs:/vol/content/voice_fruit.wav",  &wav_voice_fruit);
load_wav("fs:/vol/content/voice_power.wav",  &wav_voice_power);
load_wav("fs:/vol/content/gulp.wav",         &wav_gulp);
load_wav("fs:/vol/content/gulp_voice.wav",   &wav_gulp_voice);
load_wav("fs:/vol/content/excellent_red.wav",   &wav_excellent[0]);
load_wav("fs:/vol/content/excellent_cyan.wav",  &wav_excellent[1]);
load_wav("fs:/vol/content/excellent_pink.wav",  &wav_excellent[2]);
load_wav("fs:/vol/content/excellent_green.wav", &wav_excellent[3]);
load_wav("fs:/vol/content/coin_credit.wav",   &wav_ach);
load_wav("fs:/vol/content/menu_select.wav",  &wav_ui_select);
load_wav("fs:/vol/content/menu_scroll.wav",  &wav_ui_scroll);
load_wav("fs:/vol/content/menu_back.wav",    &wav_ui_back);
load_wav("fs:/vol/content/siren.wav",        &wav_siren);
load_wav("fs:/vol/content/ending.wav",       &wav_ending);
load_wav("fs:/vol/content/pass.wav",         &wav_pass);
load_wav("fs:/vol/content/intro.wav",        &wav_intro_jingle);
load_wav("fs:/vol/content/galagaintro.wav", &wav_ga_start);
load_wav("fs:/vol/content/galagadie.wav",   &wav_ga_die);
load_wav("fs:/vol/content/rallyx_start.wav", &wav_rx_start);
load_wav("fs:/vol/content/rallyx_crash.wav", &wav_rx_crash);
load_wav("fs:/vol/content/digdugintro.wav",  &wav_dd_start);
load_wav("fs:/vol/content/digdugdie.wav",    &wav_dd_die);
load_wav("fs:/vol/content/32.wav",           &wav_mario_ready);
load_wav("fs:/vol/content/31.wav",           &wav_mario_go);
load_wav("fs:/vol/content/gogogo.wav", &wav_v_gogogo);
load_wav("fs:/vol/content/you_can_do_it.wav", &wav_v_youcan);
load_wav("fs:/vol/content/500ptsleft.wav", &wav_v_500);
load_wav("fs:/vol/content/1kptsleft.wav", &wav_v_1k);
load_wav("fs:/vol/content/10dotsleft.wav", &wav_v_10dots);
load_wav("fs:/vol/content/itslookingnotsogood.wav", &wav_v_notgood);
load_wav("fs:/vol/content/pacmanatethefruit.wav", &wav_v_pacfruit);
load_wav("fs:/vol/content/congratulations.wav", &wav_v_congrats);
load_wav("fs:/vol/content/red_champion.wav", &wav_v_champ[0]);
load_wav("fs:/vol/content/blue_champion.wav", &wav_v_champ[1]);
load_wav("fs:/vol/content/pink_champion.wav", &wav_v_champ[2]);
load_wav("fs:/vol/content/green_champion.wav", &wav_v_champ[3]);
load_wav("fs:/vol/content/redgotafruit.wav", &wav_v_gotfruit[0]);
load_wav("fs:/vol/content/bluegotafruit.wav", &wav_v_gotfruit[1]);
load_wav("fs:/vol/content/pinkgotafruit.wav", &wav_v_gotfruit[2]);
load_wav("fs:/vol/content/greengotafruit.wav", &wav_v_gotfruit[3]);
load_wav("fs:/vol/content/ohno1.wav", &wav_v_ohno[0]);
load_wav("fs:/vol/content/ohno2.wav", &wav_v_ohno[1]);
load_wav("fs:/vol/content/ohno3.wav", &wav_v_ohno[2]);
sfx_mutex = SDL_CreateMutex();
SDL_AudioSpec want, have;
SDL_memset(&want, 0, sizeof(want));
want.freq     = AUDIO_FREQ;
want.format   = AUDIO_FORMAT;
want.channels = AUDIO_CHANNELS;
want.samples  = 1024;
want.callback = NULL;
audio_device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
if (audio_device == 0) {
SDL_Log("Audio failed: %s", SDL_GetError());
} else {
SDL_PauseAudioDevice(audio_device, 0);
mixer_running = true;
mixer_thread = SDL_CreateThread(mixer_main, "mixer", NULL);
}
SDL_SetHint(SDL_HINT_RENDER_VSYNC, "1");
SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
SDL_Window *tvWin = SDL_CreateWindow("PacVs TV", 0, 0, SCREEN_W, SCREEN_H, SDL_WINDOW_WIIU_TV_ONLY);
tvRen = SDL_CreateRenderer(tvWin, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
/* TEARING FIX: on the Wii U the GX2 swap interval is ONE GLOBAL setting, not per renderer. The old code set the vsync hint to "0" before
   creating the GamePad renderer, which silently switched vsync OFF for the TV too (so every flip tore). Keep the hint at "1" for both.
   The 30 fps problem the old comment mentions came from each RenderPresent calling GX2SwapScanBuffers (= two swaps = two vblanks per loop):
   the GamePad window is therefore created PREVENT_SWAP (it only copies its frame into the DRC scan buffer) and the TV window's present
   performs the single swap for both screens, so both flip together on the same vblank. */
SDL_Window *drcWin = SDL_CreateWindow("PacVs GamePad", 0, 0, SCREEN_W, SCREEN_H, SDL_WINDOW_WIIU_GAMEPAD_ONLY | SDL_WINDOW_WIIU_PREVENT_SWAP);
drcRen = SDL_CreateRenderer(drcWin, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
IMG_Init(IMG_INIT_PNG);
tex_sprites_tv   = IMG_LoadTexture(tvRen,  "fs:/vol/content/title_sheet.png");
tex_sprites_drc  = IMG_LoadTexture(drcRen, "fs:/vol/content/title_sheet.png");
load_menu_tex(tvRen,  &mtex_tv,  "fs:/vol/content/players_select_sheet.png");
load_menu_tex(drcRen, &mtex_drc, "fs:/vol/content/players_select_sheet.png");
load_modern_thumbs();   /* stage select art: contact_sheet.png (preview card + list icons) */
load_ui_sheet("fs:/vol/content/ui_sheet.png");
load_results_sheet("fs:/vol/content/results_sheet.png");
load_game_tex(tvRen,  &gtex_tv,  "fs:/vol/content/game_sprites.png", "fs:/vol/content/game2_sprites.png");
load_game_tex(drcRen, &gtex_drc, "fs:/vol/content/game_sprites.png", "fs:/vol/content/game2_sprites.png");
load_cos_tex(tvRen,  &gtex_tv,  "fs:/vol/content/accesory.png");
load_cos_tex(drcRen, &gtex_drc, "fs:/vol/content/accesory.png");


score_tv  = load_score_tex(tvRen,  "fs:/vol/content/game2_sprites.png");
score_drc = load_score_tex(drcRen, "fs:/vol/content/game2_sprites.png");
load_game_tex3d(tvRen,  &gtex_tv,  "fs:/vol/content/3dview.png");
load_game_tex3d(drcRen, &gtex_drc, "fs:/vol/content/3dview.png");
load_font("fs:/vol/content/font_sheet.png");
load_digits("fs:/vol/content/numbers.png");
load_gsel("fs:/vol/content/gamepad_select_sheet.png");
if (tex_sprites_tv)  SDL_SetTextureBlendMode(tex_sprites_tv,  SDL_BLENDMODE_BLEND);
if (tex_sprites_drc) SDL_SetTextureBlendMode(tex_sprites_drc, SDL_BLENDMODE_BLEND);
if (tex_ui_tv)       SDL_SetTextureBlendMode(tex_ui_tv,       SDL_BLENDMODE_BLEND);
srand(SDL_GetTicks()); title_pac_idx = rand() % TITLE_NPACS; open_pads(); init_game(); mkdir("fs:/vol/external01/wiiu/apps/PacManVsTest", 0777); settings_load(); prof_load(); ach_load(); upd_start_check();
start_menu_music();
const int pan_w = 72 * PAN_S, pan_h = 160 * PAN_S;
Canvas tv_view, drc_view; int pan_x = 0; const int pan_y = (SCREEN_H - pan_h) / 2;
bool stick_latched = false, stick_latched_x = false;
Uint64 next_slot = 0;
bool running = true; Uint32 prev_ticks = SDL_GetTicks(); double acc_ms = 0.0; const double STEP_MS = 1000.0 / 60.0;
while (running) {
SDL_Event e;
while (SDL_PollEvent(&e)) {
if (kb_event(&e)) continue;   /* the software keyboard owns input while it is open */
if (e.type == SDL_QUIT) running = false;
else if (e.type == SDL_APP_WILLENTERBACKGROUND || e.type == SDL_APP_DIDENTERBACKGROUND) app_set_bg(true);
else if (e.type == SDL_APP_WILLENTERFOREGROUND || e.type == SDL_APP_DIDENTERFOREGROUND) app_set_bg(false);
else if (e.type == SDL_CONTROLLERDEVICEADDED || e.type == SDL_CONTROLLERDEVICEREMOVED || e.type == SDL_CONTROLLERDEVICEREMAPPED) {
if (e.type == SDL_CONTROLLERDEVICEREMOVED) controller_lost(e.cdevice.which);   /* before open_pads() drops the handle */
open_pads();
}
else if (e.type == SDL_CONTROLLERAXISMOTION && e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY && fade_dir == 0
&& (state == ST_MENU || state == ST_PLAYER_SELECT || state == ST_SCORE_SELECT || state == ST_MAZE_SELECT || state == ST_ONLINE || state == ST_SHOP || paused)) {
int v = e.caxis.value;
if (v > -10000 && v < 10000) stick_latched = false;
else if (!stick_latched && (v > 20000 || v < -20000)) { stick_latched = true; if (paused) pause_nav(v > 0 ? +1 : -1); else if (state == ST_MAZE_SELECT) maze_nav(0, v > 0 ? +1 : -1); else if (state == ST_MENU) mm_nav_stick(v > 0 ? +1 : -1); else if (state == ST_ONLINE) online_nav(v > 0 ? +1 : -1); else if (state == ST_SHOP) shop_nav(0, v > 0 ? +1 : -1); else if (state == ST_SETUP) setup_nav(v > 0 ? +1 : -1); else menu_nav(v > 0 ? +1 : -1); }
}
else if (e.type == SDL_CONTROLLERAXISMOTION && e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX && fade_dir == 0 && (state == ST_MAZE_SELECT || state == ST_PLAYER_SELECT || state == ST_SCORE_SELECT || state == ST_ONLINE || state == ST_SHOP || state == ST_SETUP)) {
int v = e.caxis.value;
if (v > -10000 && v < 10000) stick_latched_x = false;
else if (!stick_latched_x && (v > 20000 || v < -20000)) { stick_latched_x = true; if (state == ST_PLAYER_SELECT || state == ST_SCORE_SELECT) menu_nav(v > 0 ? +1 : -1); else if (state == ST_ONLINE) online_move(v > 0 ? +1 : -1); else if (state == ST_SHOP) shop_nav(v > 0 ? +1 : -1, 0); else if (state == ST_SETUP) setup_change(v > 0 ? +1 : -1); else maze_nav(v > 0 ? +1 : -1, 0); }
}
else if ((e.type == SDL_FINGERDOWN || e.type == SDL_MOUSEBUTTONDOWN) && fade_dir == 0 && !paused && state == ST_MENU) {
mm_start_intro();   /* tap the GamePad screen to bring the menu in */
}
else if (e.type == SDL_CONTROLLERAXISMOTION && fade_dir == 0 && state == ST_CUSTOMIZE) {
cust_axis(e.caxis.which, e.caxis.axis, e.caxis.value);
}
else if (e.type == SDL_CONTROLLERBUTTONDOWN && fade_dir == 0) {
int b = e.cbutton.button;
if (paused) {
pause_button(b);
} else if (net_match && state != ST_WINNER && chat_button(b)) {
} else if (state == ST_PLAY) {
if (b == SDL_CONTROLLER_BUTTON_START) pause_open();   /* PLUS = pause */
} else if (state == ST_MENU) {
if (mm_button(b)) running = false;
} else if (state == ST_ONLINE) {
online_button(b);
} else if (state == ST_SHOP) {
shop_button(b);
} else if (state == ST_PLAYER_SELECT) {
if (b == SDL_CONTROLLER_BUTTON_DPAD_UP   || b == SDL_CONTROLLER_BUTTON_DPAD_LEFT)  menu_nav(-1);
if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN || b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) menu_nav(+1);
if (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_START) { play_sfx_named(SFX_UI_SELECT); players_clamp(); trigger_transition(ST_CUSTOMIZE); }
if (b == SDL_CONTROLLER_BUTTON_B) { play_sfx_named(SFX_UI_BACK); trigger_transition(ST_MENU); }
} else if (state == ST_CUSTOMIZE) {
cust_button(e.cbutton.which, b);
} else if (state == ST_SCORE_SELECT) {
if (b == SDL_CONTROLLER_BUTTON_DPAD_UP   || b == SDL_CONTROLLER_BUTTON_DPAD_LEFT)  menu_nav(-1);
if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN || b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) menu_nav(+1);
if (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_START) { play_sfx_named(SFX_UI_SELECT); trigger_transition(ST_MAZE_SELECT); }
if (b == SDL_CONTROLLER_BUTTON_B) { play_sfx_named(SFX_UI_BACK); trigger_transition(ST_CUSTOMIZE); }
} else if (state == ST_SETUP) {
                    if (b == SDL_CONTROLLER_BUTTON_DPAD_UP)    setup_nav(-1);
                    if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN)  setup_nav(+1);
                    if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT)  setup_change(-1);
                    if (b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) setup_change(+1);
                    if (b == SDL_CONTROLLER_BUTTON_START || (b == SDL_CONTROLLER_BUTTON_A && setup_sel == OPT_N)) { play_sfx_named(SFX_UI_SELECT); start_match(); }
                    else if (b == SDL_CONTROLLER_BUTTON_A) setup_change(+1);
                    if (b == SDL_CONTROLLER_BUTTON_B) { play_sfx_named(SFX_UI_BACK); trigger_transition(ST_MAZE_SELECT); }
                }
                else if (state == ST_MAZE_SELECT) {
if (b == SDL_CONTROLLER_BUTTON_DPAD_UP)    maze_nav(0, -1);
if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN)  maze_nav(0, +1);
if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT)  maze_nav(-1, 0);
if (b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) maze_nav(+1, 0);
if (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_START) { play_sfx_named(SFX_UI_SELECT); if (player_count > 1) { setup_sel = OPT_N; trigger_transition(ST_SETUP); } else start_match(); }
if (b == SDL_CONTROLLER_BUTTON_B) { play_sfx_named(SFX_UI_BACK); trigger_transition(player_count == 1 ? ST_CUSTOMIZE : ST_SCORE_SELECT); }
} else if (state == ST_OVER) {
if (over_timer > 45 && fade_dir == 0 && (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_START)) { ending_fade_now(0.35f); play_sfx_named(SFX_UI_SELECT); trigger_transition(solo_lost ? ST_MENU : ST_RESULTS); }
} else if (state == ST_RESULTS) {
if (res_timer > 30 && fade_dir == 0 && (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_START)) { play_sfx_named(SFX_UI_SELECT); trigger_transition(ST_WINNER); }
} else if (state == ST_WINNER) {
if (res_timer > 190 && fade_dir == 0 && (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_START)) { play_sfx_named(SFX_UI_SELECT); net_rematch = net_match && net_sess && net_status == NET_IN_LOBBY; trigger_transition(net_rematch ? ST_ONLINE : ST_MENU); }
else if (net_match && res_timer > 190 && b == SDL_CONTROLLER_BUTTON_B) { play_sfx_named(SFX_UI_BACK); trigger_transition(ST_MENU); }
else chat_button(b);
}
}
}
disc_apply();   /* a controller dropped out of a local match: back to the main menu */
if (app_bg) { SDL_Delay(50); continue; }   /* HOME menu is up: don't draw/present, the TV/GamePad buffers aren't ours right now (this was the flicker) */
if (app_resumed) { app_resumed = false; prev_ticks = SDL_GetTicks(); acc_ms = 0.0; next_slot = 0; vsync_pending = 20; }   /* re-assert the (global) swap interval a few frames after the HOME menu, not in the very first frame back (that was risky) */
if (vsync_pending > 0 && --vsync_pending == 0) SDL_RenderSetVSync(tvRen, 1);
if (fade_dir == 1 && (next_state == ST_ROLE || next_state == ST_PLAY)) fade_out_menu_music(0.6f);
if ((state == ST_MENU || state == ST_PLAYER_SELECT || state == ST_CUSTOMIZE || state == ST_SCORE_SELECT || state == ST_MAZE_SELECT || state == ST_SETUP || state == ST_SETTINGS || state == ST_ONLINE || state == ST_SHOP || state == ST_RESULTS || state == ST_WINNER) && fade_dir != 1 && !music_active)
start_menu_music();
{   /* stage music: plays while a match is running, fades out on game over / when back in the menus */
bool in_match = (state == ST_PLAY && !pause_leaving) || (state == ST_OVER && !solo_lost && fade_dir == 0);   /* silent during the catch / pass screens; keeps playing under GAME CLEARED */
if (in_match) stage_music_play(maze_idx); else stage_music_fade(0.6f);
}
Uint32 now = SDL_GetTicks();
{ static Uint32 f_last = 0, f_t0 = 0; static int f_n = 0; static Uint32 f_max = 0; static char f_txt[40] = "";
if (f_last) { Uint32 d = now - f_last; if (d > f_max) f_max = d; }
f_last = now; f_n++;
if (now - f_t0 >= 500) { snprintf(f_txt, sizeof f_txt, "%d FPS  MAX %u MS", (int)(f_n * 1000 / (int)(now - f_t0 ? now - f_t0 : 1)), (unsigned)f_max); f_n = 0; f_max = 0; f_t0 = now; }
fps_txt = f_txt; }
double dt = (double)(now - prev_ticks); prev_ticks = now;
if (dt > 250.0) dt = STEP_MS;
if (dt > STEP_MS - 2.5 && dt < STEP_MS + 2.5) dt = STEP_MS;
acc_ms += dt;
Uint64 mark = SDL_GetPerformanceCounter();
int steps = 0;
while (acc_ms >= STEP_MS - 0.001 && steps < 5) {
if (net_match) {   /* LOCKSTEP: this frame can only run once every player's input for it has arrived */
if (state == ST_PLAY && fade_dir == 0 && !net_inputs_ready()) { if (!net_stall_since) net_stall_since = now; net_flush_inputs(); net_poll(); break; }
net_stall_since = 0;
}
if (state == ST_PLAY && fade_dir == 0 && (!paused || net_match)) {   /* online the world keeps running behind the pause menu */
SDL_GameController *gamepad = get_pad(0);
if (net_match) {
net_apply_inputs();   /* every player (remote ones too) steers with the input that arrived over the network for this frame */
} else {
pac.human = (gamepad != NULL);
if (gamepad) read_input(gamepad, &pac); else pac_ai();
for (int i = 0; i < NGHOSTS; i++) {
if (ghosts[i].in_house || ghosts[i].eaten) continue;
SDL_GameController *ghost_pad = NULL;
if (!ghosts[i].neutral && ghost_player[i] >= 0 && !ghost_is_cpu[i]) ghost_pad = player_pad(ghost_player[i]);
ghosts[i].a.human = (ghost_pad != NULL);
if (ghost_pad) read_input(ghost_pad, &ghosts[i].a);
else ghost_ai(i, ghosts[i].scared);
}
}
}
{ bool was_paused = paused; if (paused) pause_update(); if (!was_paused || net_match) update_game(); }   /* the world is frozen while paused (not online: the others keep playing) */
if (state == ST_ONLINE || net_match) net_poll();
if (state == ST_ONLINE) online_tick();
update_transitions();
ach_tick();
acc_ms -= STEP_MS; steps++;
}
if (steps >= 5) acc_ms = 0.0;
if (net_stall_since && acc_ms > 100.0) acc_ms = 100.0;   /* waiting for a player: don't save up a huge burst of steps */
frame_time(0, &mark);
{   /* the maze can change size between matches, so lay the views out every frame */
float sc_drc = (float)SCREEN_H / (float)WORLD_H;
int mw = (int)(WORLD_W * sc_drc);
tv_view = (Canvas){ .area = { (SCREEN_W - mw) / 2, 0, mw, SCREEN_H }, .scale = sc_drc, .is_circle = false };
int drc_ox = (SCREEN_W - (mw + pan_w)) / 2;
drc_view = (Canvas){ .area = { drc_ox, 0, mw, SCREEN_H }, .scale = sc_drc, .is_circle = false };
pan_x = drc_ox + mw;
}
dig_suppress = (state == ST_MENU || state == ST_PLAYER_SELECT || state == ST_CUSTOMIZE || state == ST_SCORE_SELECT || state == ST_MAZE_SELECT || state == ST_SETUP || state == ST_SETTINGS || state == ST_ONLINE || state == ST_SHOP);   /* main menus keep the old font digits */
color(tvRen, 15, 15, 25); SDL_RenderClear(tvRen);
if (state == ST_MENU) draw_menu(tvRen);
else if (state == ST_ONLINE) draw_online(tvRen, &mtex_tv);
else if (state == ST_PLAYER_SELECT) draw_players_menu_modern(tvRen, &mtex_tv);
else if (state == ST_CUSTOMIZE) draw_customize(tvRen, &mtex_tv);
else if (state == ST_SHOP) draw_shop(tvRen, &mtex_tv);
else if (state == ST_SCORE_SELECT) draw_score_menu_modern(tvRen, &mtex_tv);
else if (state == ST_SETUP) draw_setup(tvRen, &mtex_tv);
        else if (state == ST_MAZE_SELECT) draw_maze_menu_modern(tvRen, &mtex_tv);
else if (state == ST_ROLE) {
if (role_phase >= 2) {
draw_intro_cams(tvRen);
} else {
draw_roles_screen(tvRen, false);
}
}
else if (state == ST_TAKE) draw_roles_screen(tvRen, true);
else if (state == ST_DYING) { if (solo_mode()) draw_tv_game(tvRen, 1.0f); else draw_tv_play(tvRen); if (!solo_mode()) draw_excellent(tvRen); }
else if (state == ST_OVER) { if (solo_mode()) draw_tv_game(tvRen, 1.0f); else draw_tv_play(tvRen); draw_game_end(tvRen); }
else if (state == ST_RESULTS) draw_results_screen(tvRen);
else if (state == ST_WINNER) draw_winner_screen(tvRen);
else if (!solo_mode()) {
draw_tv_play(tvRen);
if (paused) draw_pause(tvRen);
}
else {
draw_tv_game(tvRen, 1.0f);
if (paused) { SDL_Rect pall = { 0, 0, SCREEN_W, SCREEN_H }; SDL_SetRenderDrawBlendMode(tvRen, SDL_BLENDMODE_BLEND); color_a(tvRen, 0, 0, 0, (Uint8)(150.0f * pause_t)); SDL_RenderFillRect(tvRen, &pall); SDL_SetRenderDrawBlendMode(tvRen, SDL_BLENDMODE_NONE); }
}
draw_clock(tvRen);
        draw_net_overlay(tvRen);
if (fade_alpha > 0) {
SDL_Rect fade = {0, 0, SCREEN_W, SCREEN_H};
SDL_SetRenderDrawColor(tvRen, 0, 0, 0, fade_alpha);
SDL_SetRenderDrawBlendMode(tvRen, SDL_BLENDMODE_BLEND);
SDL_RenderFillRect(tvRen, &fade);
SDL_SetRenderDrawBlendMode(tvRen, SDL_BLENDMODE_NONE);
}
draw_disc_notice(tvRen);
ach_draw_popup(tvRen);
if (opt_fps) { SDL_Rect all = { 0, 0, SCREEN_W, SCREEN_H }; draw_text(tvRen, &all, 8, 6, 3, fps_txt, 255, 255, 0); draw_text(tvRen, &all, 8, 36, 3, time_txt, 255, 255, 0); }
frame_time(1, &mark);
color(drcRen, 40, 50, 70); SDL_RenderClear(drcRen);
if (state == ST_MENU) draw_menu(drcRen);
else if (state == ST_ONLINE) draw_online(drcRen, &mtex_drc);
else if (state == ST_PLAYER_SELECT) draw_players_menu_modern(drcRen, &mtex_drc);
else if (state == ST_CUSTOMIZE) draw_customize(drcRen, &mtex_drc);
else if (state == ST_SHOP) draw_shop(drcRen, &mtex_drc);
else if (state == ST_SCORE_SELECT) draw_score_menu_modern(drcRen, &mtex_drc);
else if (state == ST_SETUP) draw_setup(drcRen, &mtex_drc);
        else if (state == ST_MAZE_SELECT) draw_maze_menu_modern(drcRen, &mtex_drc);
else if ((state == ST_ROLE && role_phase < 2) || state == ST_RESULTS || state == ST_WINNER) {   /* GamePad: LOOK AT THE TV SCREEN ! (role roulette / results only; the intro zoom shows the game, Pac-Man just can't move yet) */
SDL_Rect drc_all = { 0, 0, SCREEN_W, SCREEN_H };
draw_drc_notice(drcRen, drc_all, false);
} else {
SDL_Rect drc_all = { 0, 0, SCREEN_W, SCREEN_H };
if (net_match && state == ST_TAKE) draw_drc_notice(drcRen, drc_all, false);   /* online: the pass is automatic, nobody presses START */
else if (solo_mode() || net_match) draw_drc_dashboard(drcRen);   /* solo / online: GamePad dashboard (the TV shows this player's own view) */
else {
color(drcRen, 0, 0, 0); SDL_RenderFillRect(drcRen, &drc_all);
draw_scrolling_bg(drcRen);
if (state == ST_TAKE) draw_drc_notice(drcRen, drc_view.area, take_timer >= TAKE_PASS_END);
else                  draw_world(drcRen, &drc_view, false);
draw_gamepad_panel(drcRen, pan_x, pan_y);
}
if (paused) draw_pause(drcRen);
if (state == ST_DYING && !solo_mode()) draw_excellent(drcRen);
if (state == ST_OVER) draw_game_end(drcRen);
}
draw_clock(drcRen);
        draw_net_overlay(drcRen);
if (fade_alpha > 0) {
SDL_Rect fade = {0, 0, SCREEN_W, SCREEN_H};
SDL_SetRenderDrawColor(drcRen, 0, 0, 0, fade_alpha);
SDL_SetRenderDrawBlendMode(drcRen, SDL_BLENDMODE_BLEND);
SDL_RenderFillRect(drcRen, &fade);
SDL_SetRenderDrawBlendMode(drcRen, SDL_BLENDMODE_NONE);
}
draw_disc_notice(drcRen);
ach_draw_popup(drcRen);
frame_time(2, &mark);
SDL_RenderPresent(drcRen);   /* GamePad first: copy only (PREVENT_SWAP), no flip yet */
SDL_RenderPresent(tvRen);    /* then the TV copies and does the ONE vsynced GX2SwapScanBuffers that flips both screens together */
frame_time(3, &mark);
{   /* 60 fps pacing: sleep until the next 1/60 s slot */
Uint64 fq = SDL_GetPerformanceFrequency(), per = fq / 66, t = SDL_GetPerformanceCounter();
if (next_slot == 0 || t > next_slot + per * 4) next_slot = t;
next_slot += per;
while ((t = SDL_GetPerformanceCounter()) < next_slot) { if ((next_slot - t) * 500 > fq) SDL_Delay(1); }
}   /* fallback cap slightly ABOVE 60 fps, so it never fights vsync: with no vsync wait the loop would run uncapped and the fixed 60 Hz step would judder */
}
ach_flush();
audio_shutdown();
free_wav(&wav_ach);
free_wav(&wav_stage_music);
free_wav(&wav_intro);  free_wav(&wav_intro2); free_wav(&wav_intro3); free_wav(&wav_chomp);     free_wav(&wav_eat_ghost);
free_wav(&wav_death);  free_wav(&wav_power);     free_wav(&wav_spawn);
free_wav(&wav_fruit);
for (int k = 0; k < 4; k++) free_wav(&wav_excellent[k]);
free_wav(&wav_voice_intro); free_wav(&wav_voice_fruit); free_wav(&wav_voice_power);
free_wav(&wav_gulp); free_wav(&wav_gulp_voice);
free_wav(&wav_ui_select); free_wav(&wav_ui_scroll); free_wav(&wav_ui_back);
free_wav(&wav_siren);
free_wav(&wav_ending);
free_wav(&wav_intro_jingle); free_wav(&wav_rx_start); free_wav(&wav_rx_crash); free_wav(&wav_dd_start); free_wav(&wav_dd_die); free_wav(&wav_ga_start); free_wav(&wav_ga_die);
free_wav(&wav_mario_ready);
free_wav(&wav_mario_go);
free_wav(&wav_v_gogogo); free_wav(&wav_v_youcan); free_wav(&wav_v_500); free_wav(&wav_v_1k); free_wav(&wav_v_10dots); free_wav(&wav_v_notgood); free_wav(&wav_v_pacfruit); free_wav(&wav_v_congrats);
for (int k = 0; k < 4; k++) { free_wav(&wav_v_champ[k]); free_wav(&wav_v_gotfruit[k]); }
for (int k = 0; k < 3; k++) free_wav(&wav_v_ohno[k]);
if (tex_sprites_tv)  SDL_DestroyTexture(tex_sprites_tv);
if (tex_sprites_drc) SDL_DestroyTexture(tex_sprites_drc);
free_menu_tex(&mtex_tv); free_menu_tex(&mtex_drc);
free_modern_thumbs();
if (tex_ui_tv)       SDL_DestroyTexture(tex_ui_tv);
if (tex_ui_drc)      SDL_DestroyTexture(tex_ui_drc);
if (tex_res_tv)      SDL_DestroyTexture(tex_res_tv);
for (int i = 0; i < 4; i++) if (tex_pnum_white_drc[i]) SDL_DestroyTexture(tex_pnum_white_drc[i]);
for (int i = 0; i < 4; i++) if (tex_pnum_white[i]) SDL_DestroyTexture(tex_pnum_white[i]);
if (tex_gsel)        SDL_DestroyTexture(tex_gsel);
for (int i = 0; i < NGHOSTS; i++) if (p3d_tex[i]) SDL_DestroyTexture(p3d_tex[i]);
for (int i = 0; i < 5; i++) if (tex_lbl[i]) SDL_DestroyTexture(tex_lbl[i]);
free_game_tex(&gtex_tv); free_game_tex(&gtex_drc);
if (score_tv) SDL_DestroyTexture(score_tv);
if (score_drc) SDL_DestroyTexture(score_drc);
if (dig_tv)   SDL_DestroyTexture(dig_tv);
if (dig_drc)  SDL_DestroyTexture(dig_drc);
if (font_tv)  SDL_DestroyTexture(font_tv);
if (font_drc) SDL_DestroyTexture(font_drc);
for (int i = 0; i < 8; i++) if (pads[i]) SDL_GameControllerClose(pads[i]);
for (int r = 0; r < 2; r++) { for (int k = 0; k < 2; k++) for (int f = 0; f < 2; f++) if (arc_tex[r][k][f]) SDL_DestroyTexture(arc_tex[r][k][f]); if (disc_tex[r]) SDL_DestroyTexture(disc_tex[r]); if (wcache[r].tex) SDL_DestroyTexture(wcache[r].tex); }
SDL_DestroyRenderer(tvRen); SDL_DestroyWindow(tvWin);
SDL_DestroyRenderer(drcRen); SDL_DestroyWindow(drcWin);
IMG_Quit();
SDL_Quit();
return 0;
}