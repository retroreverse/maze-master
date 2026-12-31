/* MAZE.H: records, limits and shared names of Maze Master.  (TTIMAZE.H is the list of message numbers that BBSMSX
 * makes from TTIMAZE.MSG.) */

#define GAMES            5         /* games that run at the same time          */
#define MAX_PLAYERS      8         /* places in a game                         */
#define NOBODY           (-1)      /* no channel                               */
#define NO_GAME          (-1)      /* not signed up                            */
#define NOWHERE          (-1)      /* no place in the maze                     */
#define NAME_SIZE        30        /* a user-ID and its terminator             */
#define SHORT_NAME       16        /* the start of it, for the list on screen  */
#define CODE_SIZE        15
#define HIGH_ROWS        10        /* entries of the high score list           */

#define GAME_DELAY       120       /* seconds until the next games             */
#define GET_READY        15        /* seconds between the maze and the start   */
#define TIME_LIMIT       180       /* seconds that a game may take             */
#define NO_RECORD        999
#define SLOWEST_BAUD     1200L     /* range of the options BAUDR1 to BAUDR5    */
#define FASTEST_BAUD     2000000L

#define MAZE_LINES       24        /* lines of maze[], of which 20 are used    */
#define MAZE_ROWS        20
#define LINE_SIZE        80
#define LAST_ROW         18        /* inside the border                        */
#define LAST_COL         57
#define EXIT_ROW         19        /* where a player leaves the maze           */
#define EXIT_COL         57

#define NO_MOVE          (-1)      /* directions                               */
#define UP               0
#define DOWN             1
#define RIGHT            2
#define LEFT             3
#define DIRECTIONS       4

#define TILES            15        /* entries of tiles[]                       */
#define TILES_USED       13
#define PATH_TILES       11        /*   the ones that are a piece of a path    */
#define CROSSING         10
#define BLANK            11
#define EXIT             12
#define UNKNOWN          40        /* tile_number(): not a path                */

#define ENTERING         0         /* values of usrptr->substt                 */
#define RACING           1
#define LEAVING          2
#define TALKING          100

#define KEEP_MOVING      240       /* status that keeps a player's line awake  */

/* who gets the text in the print buffer: send_to() */
#define TO_OTHERS        1         /* the others who are talking               */
#define TO_OTHERS_TOLD   2         /*   what this user said, and tell the user */
#define TO_TALKERS       3         /* everybody who is talking                 */
#define TO_RACERS        4         /* everybody who is in a maze               */

#define MAGENTA_TEXT     "\33[35m"
#define PLAIN_TEXT       "\33[0;37;40m"
#define NO_NAME          "               "

#ifdef GCWINNT
typedef short BTVINT;
#define USR(n)           (usroff(n))
#define ticker           btuTicker()
#define TICK_DIFF(a,b)   ((unsigned short)((a)-(b)))
#pragma pack(push, 1)
#else
typedef int BTVINT;
#define USR(n)           (&user[n])
#define TICK_DIFF(a,b)   ((a)-(b))
#endif

struct player {                    /* a user, also the record of TTIMAZE.DAT   */
     char name[NAME_SIZE];          /* +0x00 Btrieve key containing the player's BBS user ID. */
     BTVINT wins;                   /* +0x1E Lifetime races won. */
     BTVINT row;                    /* +0x20 One-based terminal row of the player. */
     BTVINT col;                    /* +0x22 One-based terminal column of the player. */
     BTVINT move;                   /* +0x24 Direction of the last key. */
     BTVINT has_left;               /* +0x26 The user left the maze with X. */
     BTVINT game;                   /* +0x28 Race selected at signup. */
     BTVINT is_here;                /* +0x2A Flag set when the caller enters the module. */
     BTVINT place;                  /* +0x2C One-based seat in the race. */
     char unused[54];               /* +0x2E Unused tail of the on-disk record. */
};

#ifdef GCWINNT
#pragma pack(pop)
#endif

struct place {                     /* one of the players of a game             */
     char name[SHORT_NAME];         /* Short name displayed in the on-screen race roster. */
     int unum;                      /* Channel. */
     int mark_col;                  /* Terminal column of the player's false wall. */
     int mark_row;                  /* Terminal row of the player's false wall. */
};

struct tile {                      /* a character of the maze                  */
     char glyph;                    /* Character used for this tile's passage shape. */
     int is_open[DIRECTIONS];       /* Passable exits indexed by direction. */
};

extern char activation_code[CODE_SIZE]; /* Configured activation option. */
#ifdef GCWINNT
extern HMCVFILE messages;           /* Compiled Maze Master message catalog. */
#else
extern FILE *messages;              /* Compiled Maze Master message catalog. */
#endif

/* TTIMAZE.C */
int send_to(int who);
void list_others(void);
int minutes_left(void);

/* MAZENTER.C */
int enter_module(void);
int is_activated(void);
void show_welcome(void);
