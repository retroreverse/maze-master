/* MAZENTER.C: a user enters Maze Master.
 *
 * Rebuilt from TTIMAZE.DLL.  The names and comments are ours; message names come from TTIMAZE.MSG. */
#include "gcomm.h"
#include "majorbbs.h"
#include "ttimaze.h"
#include "maze.h"

int enter_module(void)             /* returns 0 to send the user back          */
{
     int minutes;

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

void show_welcome(void)
{
     prfmsg(WELCOM);
}
