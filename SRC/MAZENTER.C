/* MAZENTER.C: a user enters Maze Master.
 *
 * Rebuilt from TTIMAZE.DLL.  The names and comments are ours; message names come from TTIMAZE.MSG. */
#include "gcomm.h"
#include "majorbbs.h"
#include "ttimaze.h"
#include "maze.h"

/* Check entry requirements and show the time remaining until the next races. */
int enter_module(void)
{
     int minutes;                   /* Countdown displayed in the lobby. */

     if (!is_activated()) {
          if (usrptr->flags&MASTER) {
               prfmsg(SYSREG);
          }
          else {
               prfmsg(NOTREG);
          }
          return(0);
     }
     btumil(usrnum,150);
     btupmt(usrnum,':');
     prfmsg(GOTHER,usaptr->userid);
     send_to(TO_OTHERS);
     show_welcome();
     minutes=minutes_left();
     prfmsg(HELLOH,minutes);
     list_others();
     prfmsg(TELE);
     usrptr->substt=TALKING;
     return(1);
}

#include "license.h"

/* Print the Maze Master welcome text. */
void show_welcome(void)
{
     prfmsg(WELCOM);
}
