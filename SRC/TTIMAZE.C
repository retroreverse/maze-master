/* TTIMAZE.C: Maze Master for The Major BBS 6 (DOS), by Tessier Technologies, release of 1995-02-23.  Its own texts call
 * it Mouse Trap.
 *
 * Rebuilt from TTIMAZE.DLL.  The names and comments are ours; message names come from TTIMAZE.MSG.  Remarks that start
 * with "Original:" mark behaviour that looks like a mistake and is kept as it is. */
#include "gcomm.h"
#include "majorbbs.h"
#ifdef GCWINNT
#include <stdlib.h>
#include <time.h>
#include "brkthu.h"
#endif
#include "ttimaze.h"
#include "maze.h"

#define TOP_LINE    "╔│════════════════════════════════════════════════════════╗"
#define SIDES       "║                                                         ║"
#define BOTTOM_LINE "╚════════════════════════════════════════════════════════│╝"

void EXPORT init__inimaz(void);
int maze_logon(void);
int maze_input(void);
void maze_status(void);
void maze_hangup(void);
void maze_shutdown(void);

void show_maze(int unum);
void draw_player(int row,int col,int unum);
int can_move(int row,int col,int move);
int find_tile(char glyph);
int next_col(int col,int move);
int next_row(int row,int move);
void redraw_place(int row,int col,int unum);
int take_place(void);
void put_in_place(char *name);
void show_players(void);
void read_key(void);
int is_occupied(int row,int col);
void set_colour(int number);
void leave_game(void);
void do_nothing(void);
void end_game(void);
void next_games(void);
void read_options(void);
void get_memory(void);
void list_command(void);
void list_game(void);
void join_game(void);
int is_entered(void);
void quit_game(void);
void finish_maze(void);
void begin_maze(void);
void clear_maze(void);
void dig_maze(void);
int can_dig(void);
void dig(void);
int random_number(int limit);
int find_start(void);
int tile_number(char glyph);
void prepare_games(void);
void start_games(void);
void find_game(void);
void time_is_up(void);
void scan_users(void);
void save_winner(void);
void show_high(void);
void reset_scores(void);
void put_mark(void);
int is_marked(int row,int col);
int any_players(void);

/* Module descriptor and BBS callbacks. */
struct module maze_master={
     "",                           /* name, from the .MDF file                 */
     maze_logon,
     maze_input,
     maze_status,
     NULL,                         /* injoth                                   */
     NULL,                         /* logoff                                   */
     maze_hangup,
     NULL,                         /* midnight cleanup                         */
     NULL,                         /* deleted account                          */
     maze_shutdown
};

int random_seed=3569;               /* State of the maze generator. */
char activation_code[CODE_SIZE]=""; /* Configured activation option. */
int is_restarted=0;                /* the digger did not come from last_side   */
int last_move=0;                   /* directions of the digger: the one before */
int move=0;                         /* Direction selected for the next carving step. */
int last_side=0;                   /* the side it came from                    */
int dig_row=0;                      /* Current carving row in the maze grid. */
int dig_col=0;                      /* Current carving column in the maze grid. */
int corners[4][3]={{0}};             /* set, never read                          */
struct place games[GAMES][MAX_PLAYERS]={{{""}}}; /* Roster and wall marks by race and seat. */
struct player high={""};           /* a record of the high score list          */
struct player *players=NULL;       /* one for each channel                     */
struct player *current=NULL;       /* the user of this call                    */
struct tile tiles[TILES]={{0}};     /* Maze glyphs and the directions each one connects. */
char record_name[NAME_SIZE]="";     /* User ID holding the fastest finish. */
long max_baud[GAMES]={0};          /* options of the games                     */
int limits[GAMES]={0};              /* Maximum entrants in each race. */
int game=0;                        /* the game of this call                    */
int record=0;                      /* seconds                                  */
int seconds[GAMES]={0};            /* how long the game took                   */
#ifdef GCWINNT
USHORT started=0;                  /* ticker at the start of the games         */
#else
unsigned started=0;                /* ticker at the start of the games         */
#endif
int winner[GAMES]={0};              /* Winning BBS channel for each race. */
int is_over[GAMES]={0};             /* Completion flag for each race. */
int player_count[GAMES]={0};        /* Entrants in each race. */
int colour=0;                      /* of a player                              */
int bright=0;                      /*   also the place that is_occupied() found*/
int is_playing=0;                  /* games are being prepared or played       */
BTVFILE *score_file=NULL;           /* Btrieve handle for saved wins and the course record. */
#ifdef GCWINNT
HMCVFILE messages=NULL;             /* Compiled Maze Master message catalog. */
#else
FILE *messages=NULL;                /* Compiled Maze Master message catalog. */
#endif
char maze[MAZE_LINES][LINE_SIZE]={""}; /* Shared grid for generation and display. */
int maze_state=0;                   /* BBS state assigned at module registration. */
int colour_number=0;                /* Player color selected for drawing. */

/* Register the Maze Master callbacks and initialize the files, players, and race
 * timer. */
void EXPORT init__inimaz(void)
{
     stzcpy(maze_master.descrp,gmdnam("TTIMAZE.MDF"),MNMSIZ);
     maze_state=register_module(&maze_master);
     messages=opnmsg("TTIMAZE.MCV");
     score_file=opnbtv("TTIMAZE.DAT",sizeof(struct player));
     get_memory();
     read_options();
     started=ticker+GAME_DELAY;
     is_playing=0;
     rtkick(1,begin_maze);
     rtkick(GAME_DELAY,prepare_games);
}

/* Load or create the caller's persistent score record when they sign on. */
int maze_logon(void)
{
     setbtv(score_file);
     if (!qeqbtv(usaptr->userid,0)) {
          setmem(&players[usrnum],sizeof(struct player),0);
          strcpy(players[usrnum].name,usaptr->userid);
          players[usrnum].wins=0;
          insbtv(&players[usrnum]);
     }
     else {
          gcrbtv(&players[usrnum],0);
     }
     players[usrnum].is_here=0;
     return(0);
}

/* Dispatch lobby commands and handle the transition into or out of a race. */
int maze_input(void)
{
     int minutes;                   /* Countdown to the next scheduled races. */

     setbtv(score_file);
     setmbk(messages);
     current=&players[usrnum];
     switch (usrptr->substt) {
     case ENTERING:
          if (!enter_module()) {
               return(0);
          }
          current->is_here=1;
          current->game=NO_GAME;
          break;
     case RACING:
          if (margc == 0) {
               current->move=NO_MOVE;
               break;
          }
          clrprf();
          return(1);
     case LEAVING:
          leave_game();
          return(0);
     case TALKING:
          if (margc == 0) {
               list_others();
               minutes=minutes_left();
               prfmsg(RACETI,minutes);
               break;
          }
          if (margc == 1) {
               if (sameas("X",margv[0])) {
                    prfmsg(EXTUSR,usaptr->userid);
                    send_to(TO_OTHERS);
                    btuech(usrnum,1);
                    quit_game();
                    clrprf();
                    prfmsg(MAZEXT);
                    btupmt(usrnum,0);
                    outprf(usrnum);
                    return(0);
               }
               if (sameas("SCORE",margv[0])) {
                    prfmsg(SCORED,current->wins);
                    break;
               }
               if (sameas("RESET",margv[0]) && usrptr->flags&MASTER) {
                    reset_scores();
                    prfmsg(RESETD);
                    break;
               }
               if (sameas("QUITGAME",margv[0])) {
                    quit_game();
                    break;
               }
               if (sameas("RECORD",margv[0])) {
                    prfmsg(RECREC,record_name,record);
                    break;
               }
               if (sameas("HIGH",margv[0])) {
                    show_high();
                    break;
               }
               if (sameas("SCAN",margv[0])) {
                    scan_users();
                    break;
               }
               if (sameas("HELP",margv[0]) || sameas("?",margv[0])) {
                    prfmsg(HELPSC);
                    break;
               }
          }
          if (margc == 2) {
               if (sameas("LISTGAME",margv[0])) {
                    list_command();
                    break;
               }
               if (sameas("JOINGAME",margv[0])) {
                    join_game();
                    break;
               }
          }
          rstrin();
          send_to(TO_OTHERS_TOLD);
          break;
     }
     prf(MAGENTA_TEXT);
     outprf(usrnum);
     return(1);
}

/* Print the maze rows and player roster for the target channel. */
void show_maze(int unum)
{
     int i;

     prf(PLAIN_TEXT);
     for (i=0 ; i < MAZE_ROWS ; i++) {
          prf("%s\n",maze[i]);
          outprf(unum);
     }
}

/* Draw a player's marker at its current screen coordinates. */
void draw_player(int row,int col,int unum)
{
     int i;

     for (i=0 ; i < MAX_PLAYERS ; i++) {
          if (games[game][i].unum == unum) {
               set_colour(i);
          }
     }
     prf("\33[%d;%dH%d\33[1D",row,col,current->place);
     for (i=0 ; i < nterms ; i++) {
          if (USR(i)->substt == RACING && USR(i)->state == maze_state
              && (players[i].row != row || players[i].col != col) && players[i].game == game) {
               outprf(i);
          }
          if (i == unum) {
               outprf(i);
          }
     }
     clrprf();
}

/* Check that the current tile and destination share an open passage. */
int can_move(int row,int col,int move)
{
     int here;                      /* Tile index at the player's origin. */
     int there;                     /* Tile index at the proposed destination. */
     int to_col;                    /* Grid column after the proposed move. */
     int to_row;                    /* Grid row after the proposed move. */
     int back;                      /* Exit direction required on the destination tile. */

     col--;
     row--;
     here=find_tile(maze[row][col]);
     to_col=next_col(col,move);
     to_row=next_row(row,move);
     there=find_tile(maze[to_row][to_col]);
     back=NO_MOVE;
     switch (move) {
     case UP:
          back=DOWN;
          break;
     case DOWN:
          back=UP;
          break;
     case RIGHT:
          back=LEFT;
          break;
     case LEFT:
          back=RIGHT;
          break;
     }
     if (tiles[here].is_open[move] == 1 && tiles[there].is_open[back] == 1) {
          return(1);
     }
     return(0);
}

/* Look up a maze character in the tile table, including the blank and exit. */
int find_tile(char glyph)
{
     int i;

     for (i=0 ; i < TILES_USED ; i++) {
          if (tiles[i].glyph == glyph) {
               return(i);
          }
     }
     return(BLANK);
}

/* Return the destination column for one step in the given direction. */
int next_col(int col,int move)
{
     switch (move) {
     case RIGHT:
          return(col+1);
     case LEFT:
          return(col-1);
     case UP:
     case DOWN:
          return(col);
     }
     return(0);
}

/* Return the destination row for one step in the given direction. */
int next_row(int row,int move)
{
     switch (move) {
     case RIGHT:
     case LEFT:
          return(row);
     case UP:
          return(row-1);
     case DOWN:
          return(row+1);
     }
     return(0);
}

/* Restore the tile, wall mark, or other player uncovered by movement. */
void redraw_place(int row,int col,int unum)
{
     int marked;                    /* Whether a false wall occupies the exposed tile. */
     int i;

     marked=is_marked(row,col);
     if (marked == 0) {
          prf("\33[%d;%dH%c",row,col,maze[row-1][col-1]);
     }
     else {
          prf("\33[%d;%dH ",row,col);
     }
     if (!is_occupied(row,col)) {
          for (i=0 ; i < nterms ; i++) {
               if (USR(i)->substt == RACING && USR(i)->state == maze_state
                   && (players[i].row != row || players[i].col != col) && players[i].game == game) {
                    outprf(i);
               }
               if (i == unum && players[i].game != NO_GAME) {
                    outprf(i);
               }
          }
     }
     else {                        /* somebody else stands there               */
          clrprf();
          prf("\33[%d;%dH%d",row,col,bright+1);
          for (i=0 ; i < nterms ; i++) {
               if (USR(i)->substt == RACING && USR(i)->state == maze_state && players[i].game == game) {
                    outprf(i);
               }
          }
     }
     clrprf();
}

/* Find the first free seat in the selected race, or return zero if full. */
int take_place(void)
{
     if (player_count[game] == limits[game]) {
          return(0);
     }
     player_count[game]++;
     put_in_place(usaptr->userid);
     return(1);
}

/* Fill the chosen race seat with the caller's name and channel. */
void put_in_place(char *name)
{
     int i;

     for (i=0 ; i < MAX_PLAYERS ; i++) {
          if (games[game][i].unum == NOBODY) {
               games[game][i].unum=usrnum;
               setmem(games[game][i].name,SHORT_NAME,0);
               sprintf(games[game][i].name,"%-15.15s",name);
               current->place=i+1;
               i=MAX_PLAYERS;
          }
     }
}

/* Draw the race roster in the terminal area beside the maze. */
void show_players(void)
{
     int i;
     int unum;                      /* Channel assigned to the roster seat. */

     for (unum=0 ; unum < nterms ; unum++) {
          if (USR(unum)->substt == RACING && USR(unum)->state == maze_state && players[unum].game == game) {
               for (i=0 ; i < MAX_PLAYERS ; i++) {
                    set_colour(i);
                    prf("\33[%d;3%d;44m",bright,colour);
                    prfmsg(LOCATE,i+5,i+1,games[game][i].name);
               }
               prf(PLAIN_TEXT);
               outprf(unum);
          }
     }
}

/* Translate terminal keystrokes into movement, marking, or exit actions. */
void read_key(void)
{
     int i;

     btuinp(usrnum,input);
     if (sameto(" ",input)) {
          put_mark();
     }
     if (sameto("Z",input) || sameto("2",input)) {
          current->move=DOWN;
     }
     if (sameto("A",input) || sameto("8",input)) {
          current->move=UP;
     }
     if (sameto("L",input) || sameto("6",input)) {
          current->move=RIGHT;
     }
     if (sameto("K",input) || sameto("4",input)) {
          current->move=LEFT;
     }
     if (sameto("[A",input) || sameto("A",input)) {
          current->move=UP;
     }
     if (sameto("[B",input) || sameto("B",input)) {
          current->move=DOWN;
     }
     if (sameto("[C",input) || sameto("C",input)) {
          current->move=RIGHT;
     }
     if (sameto("[D",input) || sameto("D",input)) {
          current->move=LEFT;
     }
     if (sameto("X",input)) {
          setmbk(messages);
          prfmsg(GETBAK,usaptr->userid,game+1);
          usrptr->flags&=~NOINJO;
          send_to(TO_TALKERS);
          current->has_left=1;
          setmbk(messages);
          prfmsg(RACCLR);
          list_others();
          prfmsg(TELE);
          current->game=NO_GAME;
          usrptr->substt=TALKING;
          btucli(usrnum);
          outprf(usrnum);
          btuech(usrnum,1);
          clrprf();
          leave_game();
          clrprf();
          btupmt(usrnum,':');
          is_over[game]=0;
          current->move=NO_MOVE;
          for (i=0 ; i < GAMES ; i++) {
               if (player_count[i] != 0) {
                    return;
               }
          }
          started=ticker+GAME_DELAY;
          is_playing=0;
          rtkick(1,begin_maze);
          rtkick(GAME_DELAY,prepare_games);
     }
}

/* Process a racing player's movement and arrange the next status callback. */
void maze_status(void)
{
     setmbk(messages);
     if (status == KEEP_MOVING && usrptr->substt == RACING) {
          if (TICK_DIFF(ticker,started) > TIME_LIMIT) {
               time_is_up();
          }
          else {
               find_game();
               if (is_over[game] == 0) {
                    current=&players[usrnum];
                    if (btuibw(usrnum) > 0) {
                         read_key();
                    }
                    btucli(usrnum);
                    if (current->move != NO_MOVE) {
                         if (can_move(current->row,current->col,current->move)) {
                              redraw_place(current->row,current->col,usrnum);
                              current->row=next_row(current->row,current->move);
                              current->col=next_col(current->col,current->move);
                              draw_player(current->row,current->col,usrnum);
                              current->move=NO_MOVE;
                              if (find_tile(maze[current->row-1][current->col-1]) == EXIT) {
                                   is_over[game]=1;
                                   winner[game]=usrnum;
                              }
                         }
                         else {
                              current->move=NO_MOVE;
                         }
                    }
                    if (is_over[game] != 0) {
                         end_game();
                    }
                    else if (current->has_left == 0) {
                         btuinj(usrnum,KEEP_MOVING);
                    }
               }
          }
     }
     else {
          dfsthn();
     }
}

/* Find a player at the supplied coordinates and store their seat in bright. */
int is_occupied(int row,int col)
{
     int i;
     int j;

     for (i=0 ; i < nterms ; i++) {
          if (USR(i)->substt == RACING && USR(i)->state == maze_state && players[i].row == row
              && players[i].col == col && usrnum != i && players[i].game == game) {
               for (j=0 ; j < MAX_PLAYERS ; j++) {
                    if (games[game][j].unum == i) {
                         bright=j;
                    }
               }
               return(1);
          }
     }
     return(0);
}

/* Select the marker color and intensity for the given player number. */
void set_colour(int number)
{
     colour_number=number;
     switch (colour_number) {
     case 0:
          bright=1;
          colour=1;
          break;
     case 1:
          bright=1;
          colour=2;
          break;
     case 2:
          bright=1;
          colour=3;
          break;
     case 3:
          bright=1;
          colour=4;
          break;
     case 4:
          bright=1;
          colour=5;
          break;
     case 5:
          bright=1;
          colour=6;
          break;
     case 6:
          bright=0;
          colour=1;
          break;
     case 7:
          bright=0;
          colour=2;
          break;
     }
}

/* Remove the caller from their race or signup after a disconnect. */
void maze_hangup(void)
{
     setmbk(messages);
     if (USR(usrnum)->state == maze_state) {
          prfmsg(GOTZAP,usaptr->userid);
          send_to(TO_OTHERS);
          current=&players[usrnum];
          if (current->game != NO_GAME) {
               leave_game();
               if (is_playing != 0) {
                    for (game=0 ; game < GAMES ; game++) {
                         if (player_count[game] != 0) {
                              return;
                         }
                    }
                    started=ticker+GAME_DELAY;
                    is_playing=0;
                    rtkick(1,begin_maze);
                    rtkick(GAME_DELAY,prepare_games);
               }
          }
     }
}

/* Restore lobby input and update the race roster when a player leaves. */
void leave_game(void)
{
     int i;

     current=&players[usrnum];
     find_game();
     for (i=0 ; i < MAX_PLAYERS ; i++) {
          if (games[game][i].unum == usrnum) {
               strcpy(games[game][i].name,NO_NAME);
               if (is_playing != 0) {
                    show_players();
                    redraw_place(current->col,current->row,usrnum);     /* Original: row and column are swapped */
               }
               games[game][i].unum=NOBODY;
               i=MAX_PLAYERS;
               player_count[game]--;
          }
     }
}

/* Preserve the unused no-op routine. */
void do_nothing(void)
{
}

/* Declare the caller the winner, record the finish, and notify the other racers. */
void end_game(void)
{
     int is_busy;                   /* Whether other races still have active players. */

     setmbk(messages);
     seconds[game]=TICK_DIFF(ticker,started);
     for (usrnum=0 ; usrnum < nterms ; usrnum++) {
          current=&players[usrnum];
          if (USR(usrnum)->substt == RACING && USR(usrnum)->state == maze_state && current->game == game) {
               othuap=uacoff(usrnum);
               prfmsg(GETBAK,othuap->userid,game+1);
               USR(usrnum)->flags&=~NOINJO;
               send_to(TO_TALKERS);
               prfmsg(RACCLR);
               USR(usrnum)->substt=TALKING;
               btuech(usrnum,1);
               btupmt(usrnum,':');
               btucli(usrnum);
               outprf(usrnum);
               clrprf();
          }
     }
     players[winner[game]].wins++;
     save_winner();
     othuap=uacoff(winner[game]);
     prfmsg(RACEOV,othuap->userid,game+1,seconds[game]);
     send_to(TO_TALKERS);
     if (seconds[game] < record) {
          record=seconds[game];
          setmem(record_name,NAME_SIZE,0);
          othuap=uacoff(winner[game]);
          strcpy(record_name,othuap->userid);
          prfmsg(RECORD,record_name,record);
          send_to(TO_TALKERS);
     }
     is_busy=0;
     for (game=0 ; game < GAMES ; game++) {
          if (is_over[game] != 1) {
               is_busy=1;
          }
     }
     if (!is_busy) {
          prfmsg(GAMFIN);
          send_to(TO_TALKERS);
          is_playing=0;
          rtkick(5,next_games);
     }
}

/* Clear the race completion flags and schedule maze generation and the next staging
 * call. */
void next_games(void)
{
     setmbk(messages);
     for (game=0 ; game < GAMES ; game++) {
          is_over[game]=0;
     }
     started=ticker+GAME_DELAY;
     is_playing=0;
     rtkick(1,begin_maze);
     rtkick(GAME_DELAY,prepare_games);
}

/* Load race limits and baud thresholds from the message catalog. */
void read_options(void)
{
     int i;

     for (i=0 ; i < GAMES ; i++) {
          player_count[i]=0;
          is_over[i]=0;
          winner[i]=NOBODY;
     }
     setmbk(messages);
     for (i=0 ; i < GAMES ; i++) {
          for (usrnum=0 ; usrnum < MAX_PLAYERS ; usrnum++) {
               strcpy(games[i][usrnum].name,NO_NAME);
               games[i][usrnum].unum=NOBODY;
          }
     }
     limits[0]=numopt(LIMIT1,2,MAX_PLAYERS);
     limits[1]=numopt(LIMIT2,2,MAX_PLAYERS);
     limits[2]=numopt(LIMIT3,2,MAX_PLAYERS);
     limits[3]=numopt(LIMIT4,2,MAX_PLAYERS);
     limits[4]=numopt(LIMIT5,2,MAX_PLAYERS);
     max_baud[0]=lngopt(BAUDR1,SLOWEST_BAUD,FASTEST_BAUD);
     max_baud[1]=lngopt(BAUDR2,SLOWEST_BAUD,FASTEST_BAUD);
     max_baud[2]=lngopt(BAUDR3,SLOWEST_BAUD,FASTEST_BAUD);
     max_baud[3]=lngopt(BAUDR4,SLOWEST_BAUD,FASTEST_BAUD);
     max_baud[4]=lngopt(BAUDR5,SLOWEST_BAUD,FASTEST_BAUD);
     started=ticker+GAME_DELAY;
     record=NO_RECORD;
     setmem(record_name,NAME_SIZE,0);
     strcpy(record_name,"--------------------");
     is_playing=0;
     setmem(activation_code,CODE_SIZE,0);
     strcpy(activation_code,stgopt(ACTCOD));
}

/* Allocate and clear a player record for every BBS channel. */
void get_memory(void)
{
#ifdef GCWINNT
     if ((players=(struct player *)malloc((size_t)nterms*sizeof(struct player))) == NULL) {
#else
     if ((players=(struct player *)farmalloc((long)nterms*sizeof(struct player))) == NULL) {
#endif
          catastro("INIEML: NOT ENOUGH MEMORY");
     }
     for (usrnum=0 ; usrnum < nterms ; usrnum++) {
          setmem(&players[usrnum],sizeof(struct player),0);
     }
}

/* Send the print buffer to a selected group of racers or lobby users. */
int send_to(int who)
{
     int found;                     /* Whether the buffer was sent to another caller. */

     switch (who) {
     case TO_OTHERS_TOLD:
          found=0;
          prfmsg(DISPLA,usaptr->userid,margv[0]);
          break;
     }
     prf(MAGENTA_TEXT);
#ifdef GCWINNT
     for (othusn=0 ; othusn < nterms ; othusn++) {
          othusp=usroff(othusn);
#else
     for (othusn=0,othusp=user ; othusn < nterms ; othusn++,othusp++) {
#endif
          switch (who) {
          case TO_OTHERS:
               if (othusp->state == maze_state && othusp->substt == TALKING && othusn != usrnum) {
                    outprf(othusn);
               }
               break;
          case TO_OTHERS_TOLD:
               if (othusp->state == maze_state && othusp->substt == TALKING && othusn != usrnum) {
                    found=1;
                    outprf(othusn);
               }
               break;
          case TO_TALKERS:
               if (othusp->state == maze_state && othusp->substt == TALKING) {
                    outprf(othusn);
               }
               break;
          case TO_RACERS:
               if (othusp->state == maze_state && othusp->substt == RACING) {
                    btucli(othusn);
                    outprf(othusn);
               }
               break;
          }
     }
     clrprf();
     switch (who) {
     case TO_OTHERS_TOLD:
          if (!found) {
               prfmsg(ONYHRE);
          }
          else {
               prfmsg(MESENT);
          }
          break;
     }
     return(0);
}

/* List the callers in the module and their current activity. */
void list_others(void)
{
     int i;
     int found;                     /* Whether another lobby caller was listed. */

     found=0;
     setmbk(messages);
     for (i=0 ; i < nterms ; i++) {
          if (USR(i)->state == maze_state && USR(i)->substt == TALKING && usrnum != i) {
               othuap=uacoff(i);
               found++;
               if (found > 1) {
                    prfmsg(WHOHR2,othuap->userid);
               }
               else {
                    prfmsg(WHOHR1,othuap->userid);
               }
          }
     }
     if (!found) {
          prfmsg(ONYHRE);
     }
     else {
          prfmsg(PERIOD);
     }
}

/* Calculate the minutes until the next scheduled races. */
int minutes_left(void)
{
     int minutes;                   /* Rounded countdown to the scheduled start. */

     minutes=TICK_DIFF(started,ticker)/60+1;
     if (minutes < 0 || minutes > 3) {
          minutes=0;
     }
     return(minutes);
}

/* Dispatch the lobby request to list entrants in a race. */
void list_command(void)
{
     int number;                    /* Race number requested by the caller. */

     number=atoi(margv[1]);
     if (number < 1 || number > GAMES) {
          prfmsg(INVRAC);
     }
     else {
          game=number-1;
          list_game();
     }
}

/* Print the roster for the selected race. */
void list_game(void)
{
     int i;

     prfmsg(LISGAM,game+1,limits[game]);
     for (i=0 ; i < limits[game] ; i++) {
          prfmsg(LISTIT,i+1,games[game][i].name);
     }
     prf("\n");
}

/* Enroll the caller in an available race subject to its entry limits. */
void join_game(void)
{
     int number;                    /* Race number requested by the caller. */

     if (!(usaptr->ansifl)&ANSON) {     /* Original: any flag, not only ANSON, will do */
          prfmsg(CNTANS);
          return;
     }
     if (is_playing != 0) {
          prfmsg(CNTJOI);
          return;
     }
     number=atoi(margv[1]);
     if (number < 1 || number > GAMES) {
          prfmsg(INVRAC);
          return;
     }
     game=number-1;
     if (usrptr->baud > max_baud[game]) {
          prfmsg(MINBAD,l2as(max_baud[game]));
          return;
     }
     if (is_entered()) {
          prfmsg(CANTEN);
          return;
     }
     if (!take_place()) {
          prfmsg(SORRYN);
          return;
     }
     current->game=game;
     prfmsg(JOIDON,game+1);
}

/* Find the caller in the current signups and select their race. */
int is_entered(void)
{
     int i;
     int j;

     for (i=0 ; i < GAMES ; i++) {
          for (j=0 ; j < MAX_PLAYERS ; j++) {
               if (games[i][j].unum == usrnum) {
                    return(1);
               }
          }
     }
     return(0);
}

/* Clear the caller's signup and update the race's player count. */
void quit_game(void)
{
     int i;
     int j;

     if (!is_entered()) {
          prfmsg(NOTENT);
          return;
     }
     for (i=0 ; i < GAMES ; i++) {
          for (j=0 ; j < MAX_PLAYERS ; j++) {
               if (games[i][j].unum == usrnum) {
                    setmem(games[i][j].name,SHORT_NAME,0);
                    strcpy(games[i][j].name,NO_NAME);
                    games[i][j].unum=NOBODY;
                    current->game=NO_GAME;
                    player_count[i]--;
                    j=MAX_PLAYERS;
                    i=GAMES;
               }
          }
     }
     prfmsg(TAKOUT);
}

/* Switch from maze generation to staging the racers for play. */
void finish_maze(void)
{
     tiles[0].glyph='┌';
     tiles[0].is_open[UP]=0;
     tiles[0].is_open[DOWN]=1;
     tiles[0].is_open[RIGHT]=1;
     tiles[0].is_open[LEFT]=0;
     tiles[1].glyph='┐';
     tiles[1].is_open[UP]=0;
     tiles[1].is_open[DOWN]=1;
     tiles[1].is_open[RIGHT]=0;
     tiles[1].is_open[LEFT]=1;
     tiles[2].glyph='└';
     tiles[2].is_open[UP]=1;
     tiles[2].is_open[DOWN]=0;
     tiles[2].is_open[RIGHT]=1;
     tiles[2].is_open[LEFT]=0;
     tiles[3].glyph='┘';
     tiles[3].is_open[UP]=1;
     tiles[3].is_open[DOWN]=0;
     tiles[3].is_open[RIGHT]=0;
     tiles[3].is_open[LEFT]=1;
     tiles[4].glyph='─';
     tiles[4].is_open[UP]=0;
     tiles[4].is_open[DOWN]=0;
     tiles[4].is_open[RIGHT]=1;
     tiles[4].is_open[LEFT]=1;
     tiles[5].glyph='├';
     tiles[5].is_open[UP]=1;
     tiles[5].is_open[DOWN]=1;
     tiles[5].is_open[RIGHT]=1;
     tiles[5].is_open[LEFT]=0;
     tiles[6].glyph='┤';
     tiles[6].is_open[UP]=1;
     tiles[6].is_open[DOWN]=1;
     tiles[6].is_open[RIGHT]=0;
     tiles[6].is_open[LEFT]=1;
     tiles[7].glyph='│';
     tiles[7].is_open[UP]=1;
     tiles[7].is_open[DOWN]=1;
     tiles[7].is_open[RIGHT]=0;
     tiles[7].is_open[LEFT]=0;
     tiles[8].glyph='┴';
     tiles[8].is_open[UP]=1;
     tiles[8].is_open[DOWN]=0;
     tiles[8].is_open[RIGHT]=1;
     tiles[8].is_open[LEFT]=1;
     tiles[9].glyph='┬';
     tiles[9].is_open[UP]=0;
     tiles[9].is_open[DOWN]=1;
     tiles[9].is_open[RIGHT]=1;
     tiles[9].is_open[LEFT]=1;
     tiles[CROSSING].glyph='┼';
     tiles[CROSSING].is_open[UP]=1;
     tiles[CROSSING].is_open[DOWN]=1;
     tiles[CROSSING].is_open[RIGHT]=1;
     tiles[CROSSING].is_open[LEFT]=1;
     tiles[BLANK].glyph=' ';
     tiles[BLANK].is_open[UP]=0;
     tiles[BLANK].is_open[DOWN]=0;
     tiles[BLANK].is_open[RIGHT]=0;
     tiles[BLANK].is_open[LEFT]=0;
     tiles[EXIT].glyph='\x15';
     tiles[EXIT].is_open[UP]=1;
     tiles[EXIT].is_open[DOWN]=0;
     tiles[EXIT].is_open[RIGHT]=0;
     tiles[EXIT].is_open[LEFT]=0;
     maze[EXIT_ROW][EXIT_COL]='\x15';
     for (othusn=0 ; othusn < MAZE_ROWS ; othusn++) {
          maze[othusn][60]=0;
     }
}

/* Reset the maze grid and queue the first digging steps. */
void begin_maze(void)
{
     setmbk(messages);
     dig_col=1;
     dig_row=1;
     last_side=0;
     is_restarted=0;
     clear_maze();
     rtkick(1,dig_maze);
}

/* Lay out the empty grid, borders, and tile connectivity for generation. */
void clear_maze(void)
{
     int i;

     tiles[0].glyph='┌';
     tiles[0].is_open[UP]=0;
     tiles[0].is_open[DOWN]=1;
     tiles[0].is_open[RIGHT]=1;
     tiles[0].is_open[LEFT]=0;
     tiles[1].glyph='┐';
     tiles[1].is_open[UP]=0;
     tiles[1].is_open[DOWN]=1;
     tiles[1].is_open[RIGHT]=0;
     tiles[1].is_open[LEFT]=1;
     tiles[2].glyph='└';
     tiles[2].is_open[UP]=1;
     tiles[2].is_open[DOWN]=0;
     tiles[2].is_open[RIGHT]=1;
     tiles[2].is_open[LEFT]=0;
     tiles[3].glyph='┘';
     tiles[3].is_open[UP]=1;
     tiles[3].is_open[DOWN]=0;
     tiles[3].is_open[RIGHT]=0;
     tiles[3].is_open[LEFT]=1;
     tiles[4].glyph='─';
     tiles[4].is_open[UP]=0;
     tiles[4].is_open[DOWN]=0;
     tiles[4].is_open[RIGHT]=1;
     tiles[4].is_open[LEFT]=1;
     tiles[5].glyph='├';
     tiles[5].is_open[UP]=1;
     tiles[5].is_open[DOWN]=1;
     tiles[5].is_open[RIGHT]=1;
     tiles[5].is_open[LEFT]=0;
     tiles[6].glyph='┤';
     tiles[6].is_open[UP]=1;
     tiles[6].is_open[DOWN]=1;
     tiles[6].is_open[RIGHT]=0;
     tiles[6].is_open[LEFT]=1;
     tiles[7].glyph='│';
     tiles[7].is_open[UP]=1;
     tiles[7].is_open[DOWN]=1;
     tiles[7].is_open[RIGHT]=0;
     tiles[7].is_open[LEFT]=0;
     tiles[8].glyph='┴';
     tiles[8].is_open[UP]=1;
     tiles[8].is_open[DOWN]=0;
     tiles[8].is_open[RIGHT]=1;
     tiles[8].is_open[LEFT]=1;
     tiles[9].glyph='┬';
     tiles[9].is_open[UP]=0;
     tiles[9].is_open[DOWN]=1;
     tiles[9].is_open[RIGHT]=1;
     tiles[9].is_open[LEFT]=1;
     tiles[CROSSING].glyph='┼';
     tiles[CROSSING].is_open[UP]=1;
     tiles[CROSSING].is_open[DOWN]=1;
     tiles[CROSSING].is_open[RIGHT]=1;
     tiles[CROSSING].is_open[LEFT]=1;
     corners[0][0]=2;
     corners[0][1]=3;
     corners[0][2]=7;
     corners[1][0]=0;
     corners[1][1]=1;
     corners[1][2]=7;
     corners[2][0]=0;
     corners[2][1]=2;
     corners[2][2]=4;
     corners[3][0]=1;
     corners[3][1]=3;
     corners[3][2]=4;
     for (i=0 ; i < MAZE_LINES ; i++) {
          setmem(maze[i],LINE_SIZE,0);
     }
     sprintf(maze[0],"%s",TOP_LINE);
     sprintf(maze[1],"%s",SIDES);
     sprintf(maze[2],"%s",SIDES);
     sprintf(maze[3],"%s",SIDES);
     sprintf(maze[4],"%s",SIDES);
     sprintf(maze[5],"%s",SIDES);
     sprintf(maze[6],"%s",SIDES);
     sprintf(maze[7],"%s",SIDES);
     sprintf(maze[8],"%s",SIDES);
     sprintf(maze[9],"%s",SIDES);
     sprintf(maze[10],"%s",SIDES);
     sprintf(maze[11],"%s",SIDES);
     sprintf(maze[12],"%s",SIDES);
     sprintf(maze[13],"%s",SIDES);
     sprintf(maze[14],"%s",SIDES);
     sprintf(maze[15],"%s",SIDES);
     sprintf(maze[16],"%s",SIDES);
     sprintf(maze[17],"%s",SIDES);
     sprintf(maze[18],"%s",SIDES);
     sprintf(maze[19],"%s",BOTTOM_LINE);
}

/* Run a short batch of carving steps, then yield to other BBS work. */
void dig_maze(void)
{
     int i;
     int is_done;                   /* Whether the generator has exhausted the branches. */

     is_done=0;
     setmbk(messages);
     for (i=0 ; i < 10 ; i++) {
          move=random_number(DIRECTIONS);
          if (can_dig()) {
               dig();
               last_move=move;
          }
          else {
               is_restarted=1;
               if (!find_start()) {
                    is_done=1;
                    i=10;
               }
               if (maze[LAST_ROW][LAST_COL] == '─') {
                    maze[LAST_ROW][LAST_COL]='┐';
               }
          }
     }
     if (!is_done) {
          rtkick(1,dig_maze);
     }
     else {
          finish_maze();
     }
}

/* Pick a new digging direction that leads to an uncarved cell. */
int can_dig(void)
{
     int is_tried[DIRECTIONS];      /* Directions already checked at the current cell. */
     int count;                     /* Number of directions tested. */

     count=0;
     is_tried[UP]=0;
     is_tried[DOWN]=0;
     is_tried[RIGHT]=0;
     is_tried[LEFT]=0;
     while (1) {
          if (move == UP && last_side != move && dig_row > 1 && maze[dig_row-1][dig_col] == ' ') {
               return(1);
          }
          if (move == DOWN && last_side != move && dig_row < LAST_ROW && maze[dig_row+1][dig_col] == ' ') {
               return(1);
          }
          if (move == RIGHT && last_side != move && dig_col < LAST_COL+1 && maze[dig_row][dig_col+2] == ' ') {
               return(1);
          }
          if (move == LEFT && last_side != move && dig_col > 1 && maze[dig_row][dig_col-2] == ' ') {
               return(1);
          }
          count++;
          is_tried[move]=1;
          do {
               move=random_number(DIRECTIONS);
          } while (is_tried[move] == 1
                   && (is_tried[UP] == 0 || is_tried[DOWN] == 0 || is_tried[RIGHT] == 0 || is_tried[LEFT] == 0));
          if (count > 3) {
               if (last_move == DOWN || last_move == UP) {
                    if (maze[dig_row][dig_col] == ' ') {
                         maze[dig_row][dig_col]='│';
                    }
               }
               if (last_move == RIGHT || last_move == LEFT) {
                    if (maze[dig_row][dig_col] == ' ') {
                         maze[dig_row][dig_col]='─';
                    }
               }
               return(0);
          }
     }
}

/* Carve a step and update the glyphs to reflect the newly connected passage. */
void dig(void)
{
     int is_open[DIRECTIONS];       /* Passages to preserve or open at the current tile. */
     int number;                    /* Table index of the resulting tile shape. */
     int i;

     for (i=0 ; i < DIRECTIONS ; i++) {
          is_open[i]=0;
     }
     if (is_restarted == 0) {
          is_open[last_side]=1;
     }
     is_restarted=1;
     is_open[move]=1;
     if (dig_row > 0) {
          number=tile_number(maze[dig_row-1][dig_col]);
          if (number != ' ' && maze[dig_row-1][dig_col] != ' ' && tiles[number].is_open[DOWN] == 1) {
               is_open[UP]=1;
          }
     }
     if (dig_row < LAST_ROW+1) {
          number=tile_number(maze[dig_row+1][dig_col]);
          if (number != ' ' && maze[dig_row+1][dig_col] != ' ' && tiles[number].is_open[UP] == 1) {
               is_open[DOWN]=1;
          }
     }
     if (dig_col < LAST_COL+1) {
          number=tile_number(maze[dig_row][dig_col+1]);
          if (number != ' ' && maze[dig_row][dig_col+1] != ' ' && tiles[number].is_open[LEFT] == 1) {
               is_open[RIGHT]=1;
          }
     }
     if (dig_col > 1) {
          number=tile_number(maze[dig_row][dig_col-1]);
          if (number != ' ' && maze[dig_row][dig_col-1] != ' ' && tiles[number].is_open[RIGHT] == 1) {
               is_open[LEFT]=1;
          }
     }
     for (i=0 ; i < PATH_TILES ; i++) {
          if (tiles[i].is_open[UP] == is_open[UP] && tiles[i].is_open[DOWN] == is_open[DOWN]
              && tiles[i].is_open[RIGHT] == is_open[RIGHT] && tiles[i].is_open[LEFT] == is_open[LEFT]) {
               maze[dig_row][dig_col]=tiles[i].glyph;
               if (i == 4 || i == 8 || i == 9 || i == CROSSING) {
                    maze[dig_row][dig_col+1]='─';
                    maze[dig_row][dig_col-1]='─';
               }
          }
     }
     if (move == UP) {
          last_side=DOWN;
          dig_row--;
     }
     if (move == DOWN) {
          last_side=UP;
          dig_row++;
     }
     if (move == RIGHT) {
          last_side=LEFT;
          maze[dig_row][dig_col+1]='─';
          dig_col+=2;
     }
     if (move == LEFT) {
          last_side=RIGHT;
          maze[dig_row][dig_col-1]='─';
          dig_col-=2;
     }
}

/* Draw a value from zero through limit minus one, mixing in the DOS clock. */
int random_number(int limit)
{
#ifdef GCWINNT
     unsigned long ticks;

     ticks=(unsigned long)clock();
     random_seed=random_seed+random_seed*(int)(((ticks/1000)%60)+1)*(int)(((ticks%1000)/10)+1)+(int)((ticks%1000)/10);
     return((int)((unsigned int)abs(random_seed)%(unsigned int)limit));
#else
     union REGS regs;

     regs.h.ah=0x2C;
     int86(0x21,&regs,&regs);
     random_seed=random_seed+random_seed*(regs.h.dh+1)*(regs.h.dl+1)+regs.h.dl;
     return(abs(random_seed)%limit);
#endif
}

/* Search the existing paths for a place to branch. */
int find_start(void)
{
     int first_col;                 /* Starting column of the branch-point scan. */
     int first_row;                 /* Starting row of the branch-point scan. */
     int is_done;                   /* Whether the branch scan has wrapped. */
     int col;                       /* Candidate branch column. */
     int row;                       /* Candidate branch row. */

     is_done=0;
     col=random_number(29)*2+1;
     row=random_number(18)+1;
     first_col=col;
     first_row=row;
     do {
          if (maze[row][col] != ' ' && (maze[row+1][col] == ' ' || maze[row-1][col] == ' '
              || maze[row][col+2] == ' ' || maze[row][col-2] == ' ')) {
               dig_col=col;
               dig_row=row;
               return(1);
          }
          col+=2;
          if (col > LAST_COL) {
               col=1;
               row++;
               if (row > LAST_ROW) {
                    row=1;
               }
          }
          if (first_col == col && first_row == row) {
               is_done=1;
          }
     } while (is_done == 0);
     dig_col=col;
     dig_row=row;
     return(0);
}

/* Convert a maze glyph to a path index for the generator. */
int tile_number(char glyph)
{
     if (glyph == '┌') {
          return(0);
     }
     if (glyph == '┐') {
          return(1);
     }
     if (glyph == '└') {
          return(2);
     }
     if (glyph == '┘') {
          return(3);
     }
     if (glyph == '─') {
          return(4);
     }
     if (glyph == '├') {
          return(5);
     }
     if (glyph == '┤') {
          return(6);
     }
     if (glyph == '│') {
          return(7);
     }
     if (glyph == '┴') {
          return(8);
     }
     if (glyph == '┬') {
          return(9);
     }
     if (glyph == '┼') {
          return(CROSSING);
     }
     if (glyph == ' ') {
          return(' ');
     }
     return(UNKNOWN);
}

/* Place the signed-up callers in their mazes and show the starting screens. */
void prepare_games(void)
{
     int i;
     int number;                   /*   of players, then a place               */

     number=0;
     setmbk(messages);
     for (i=0 ; i < GAMES ; i++) {
          if (player_count[i] != 0) {
               number=1;
          }
     }
     if (!number) {
          started=ticker+GAME_DELAY;
          is_playing=0;
          rtkick(GAME_DELAY,prepare_games);
          return;
     }
     is_playing=1;
     for (game=0 ; game < GAMES ; game++) {
          for (number=0 ; number < limits[game] ; number++) {
               games[game][number].mark_col=NOWHERE;
               games[game][number].mark_row=NOWHERE;
          }
     }
     for (game=0 ; game < GAMES ; game++) {
          for (usrnum=0 ; usrnum < nterms ; usrnum++) {
               current=&players[usrnum];
               if (USR(usrnum)->state == maze_state && current->game == game) {
                    USR(usrnum)->flags|=NOINJO;
                    USR(usrnum)->substt=RACING;
                    othuap=uacoff(usrnum);
                    prfmsg(GONGAM,othuap->userid,game+1);
                    send_to(TO_TALKERS);
                    btupmt(usrnum,0);
                    current->col=2;
                    current->row=1;
                    current->move=NO_MOVE;
                    current->has_left=0;
                    prf("\33[2J");
                    show_maze(usrnum);
                    prfmsg(RUNGAM);
                    outprf(usrnum);
                    prfmsg(USERSL);
                    prfmsg(RECRDT,record);
                    outprf(usrnum);
                    prf(PLAIN_TEXT);
                    draw_player(current->row,current->col,usrnum);
                    clrprf();
                    btuech(usrnum,0);
               }
          }
          show_players();
     }
     for (game=0 ; game < GAMES ; game++) {
          if (player_count[game] == 0) {
               is_over[game]=1;
          }
     }
     rtkick(GET_READY,start_games);
}

/* Enable movement for staged players and schedule the race deadline. */
void start_games(void)
{
     int i;

     setmbk(messages);
     if (!any_players()) {
          is_playing=0;
          return;
     }
     prfmsg(RSAGAM);
     for (game=0 ; game < GAMES ; game++) {
          for (i=0 ; i < limits[game] ; i++) {
               btucli(games[game][i].unum);
               btuinj(games[game][i].unum,KEEP_MOVING);
               outprf(games[game][i].unum);
          }
     }
     started=ticker;
}

/* Find the race containing the current channel and store its index in game. */
void find_game(void)
{
     int i;
     int j;

     for (i=0 ; i < GAMES ; i++) {
          for (j=0 ; j < MAX_PLAYERS ; j++) {
               if (games[i][j].unum == usrnum) {
                    game=i;
                    return;
               }
          }
     }
}

/* End races that reached the time limit and return their players to the lobby. */
void time_is_up(void)
{
     setmbk(messages);
     for (game=0 ; game < GAMES ; game++) {
          is_over[game]=1;
          for (usrnum=0 ; usrnum < nterms ; usrnum++) {
               current=&players[usrnum];
               if (USR(usrnum)->substt == RACING && USR(usrnum)->state == maze_state && current->game == game) {
                    othuap=uacoff(usrnum);
                    prfmsg(GETBAK,othuap->userid,game+1);
                    USR(usrnum)->flags&=~NOINJO;
                    send_to(TO_TALKERS);
                    prfmsg(RACCLR);
                    USR(usrnum)->substt=TALKING;
                    btuech(usrnum,1);
                    btupmt(usrnum,':');
                    outprf(usrnum);
                    clrprf();
               }
          }
     }
     prfmsg(TIMEUP);
     send_to(TO_TALKERS);
     is_playing=0;
     rtkick(5,next_games);
}

/* Close the message catalog and score database on shutdown. */
void maze_shutdown(void)
{
     clsmsg(messages);
     clsbtv(score_file);
}

/* List BBS callers and show their Maze Master status. */
void scan_users(void)
{
     prfmsg(SCANTO);
     for (othusn=0 ; othusn < nterms ; othusn++) {
          if (USR(othusn)->state == maze_state) {
               othuap=uacoff(othusn);
               prfmsg(SCANME,othuap->userid);
               if (USR(othusn)->substt == RACING) {
                    prf("Playing Game    ");
               }
               else if (USR(othusn)->substt == TALKING) {
                    prf("Teleconference  ");
               }
               else {
                    prf("Unknown         ");
               }
               if (players[othusn].game == NO_GAME) {
                    prf("--\n");
               }
               else {
                    prf("%2d\n",players[othusn].game+1);
               }
          }
     }
}

/* Persist the winning caller's updated score record. */
void save_winner(void)
{
     setbtv(score_file);
     if (qeqbtv(&players[winner[game]],0)) {
          gcrbtv(NULL,0);
          updbtv(&players[winner[game]]);
     }
}

/* Read the top win totals from the score database and print the leaderboard. */
void show_high(void)
{
     int i;

     setbtv(score_file);
     prfmsg(TOPTEN);
     if (qhibtv(1)) {
          gcrbtv(&high,1);
          prfmsg(TOPTN1,high.name,high.wins);
          i=1;
          while (qprbtv()) {
               gcrbtv(&high,1);
               prfmsg(TOPTN1,high.name,high.wins);
               i++;
               if (i == HIGH_ROWS) {
                    break;
               }
          }
     }
}

/* Clear win totals in the score database and online player records. */
void reset_scores(void)
{
     int i;

     setbtv(score_file);
     ghibtv(&high,1);
     if (high.wins != 0) {
          do {
               high.wins=0;
               updbtv(&high);
               ghibtv(&high,1);
          } while (high.wins != 0);
     }
     for (i=0 ; i < nterms ; i++) {
          players[i].wins=0;
     }
}

/* Move the player's false wall mark to their current tile and redraw the old spot. */
void put_mark(void)
{
     int place;                    /* Original: not set if there is no match   */
     int i;
     int row;                       /* Previous wall row to redraw. */
     int col;                       /* Previous wall column to redraw. */

     for (i=0 ; i < limits[game] ; i++) {
          if (games[game][i].unum == usrnum) {
               place=i;
               i=MAX_PLAYERS;
          }
     }
     col=games[game][place].mark_col;
     row=games[game][place].mark_row;
     games[game][place].mark_col=current->col;
     games[game][place].mark_row=current->row;
     if (col != NOWHERE || row != NOWHERE) {
          redraw_place(row,col,NOBODY);
     }
}

/* Find a false wall at the given coordinates in the current race. */
int is_marked(int row,int col)
{
     int i;

     if (row != 0 && col != 0) {
          for (i=0 ; i < limits[game] ; i++) {
               if (games[game][i].mark_row == row && games[game][i].mark_col == col) {
                    return(1);
               }
          }
     }
     return(0);
}

/* Check for entrants across all races and leave game at the first nonempty race. */
int any_players(void)
{
     for (game=0 ; game < GAMES ; game++) {
          if (player_count[game] != 0) {
               return(1);
          }
     }
     return(0);
}
