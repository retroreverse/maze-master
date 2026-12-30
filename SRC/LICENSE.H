/* LICENSE.H: the activation check of Maze Master, included by MAZENTER.C.  Do not publish or commit this file. */

int is_activated(void)
{
     int i;
     int digit[8];
     char code[10];

     setmbk(messages);
     if (cofdat(today()) < 5479
         && (sameas(usaptr->userid, "SYSOP") || sameas(usaptr->userid, "COSYSOP")) && haskey("MASTER")) {
          return 1;
     }
     for (i = 0 ; i < 8 ; i++) {
          digit[i] = bturno[i]-'0';
     }
     code[0] = digit[1]*2+'F';
     code[1] = (digit[2]*2+4)/3+'0';
     code[2] = digit[3]+digit[2]+'D';
     code[3] = '-';
     code[4] = '9'-digit[7];
     code[5] = digit[6]+'P';
     code[6] = (digit[4]*digit[5]+5)/11+'0';
     code[7] = 'V'-digit[3];
     code[8] = (digit[0]+digit[1]+digit[2])/2+'C';
     code[9] = '\0';
     if (sameto(code, activation_code)) {
          return 1;
     }
     return 0;
}
