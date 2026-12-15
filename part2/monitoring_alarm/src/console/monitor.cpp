//#ifdef notdef

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

extern char* my_fgets(char *, int, FILE *);

       void cmd_sos  (int, char**);
extern void cmd_rdt  (int, char**);
extern void cmd_sd   (int, char**);
extern void cmd_rc   (int, char**);
extern void cmd_sc   (int, char**);
extern void cmd_rt   (int, char**);
extern void cmd_rmm  (int, char**);
extern void cmd_cmm  (int, char**);
extern void cmd_rp   (int, char**);
extern void cmd_mmp  (int, char**);
extern void cmd_mta  (int, char**);
extern void cmd_rai  (int, char**);
extern void cmd_sac  (int, char**);
extern void cmd_sat  (int, char**);
extern void cmd_adac (int, char**);
extern void cmd_adat (int, char**);
extern void cmd_rts  (int, char**);
extern void cmd_adbl (int, char**);
extern void cmd_adhb (int, char**);
extern void cmd_adcs (int, char**);

const char TitleMsg[] = "\r\n Multi-Function Device Monitor\r\n";
const char InvalMsg[] = "Invalid command!\r\n";

struct command_d {
    void (*cmd_fnct)(int, char**);
    const char *cmd_name;
    const char *cmd_help;
} const commands[] = {
    {cmd_sos,  "sos",  "                 help"},
    {cmd_rdt,  "rdt",  "                 read date/time"},
    {cmd_sd,   "sd",   "<d> <M> <Y>      set date"},
    {cmd_rc,   "rc",   "                 read clock"},
    {cmd_sc,   "sc",   "<h> <m> <s>      set clock"},
    {cmd_rt,   "rt",   "                 read temperature"},
    {cmd_rmm,  "rmm",  "                 read max/min temperature"},
    {cmd_cmm,  "cmm",  "                 clear max/min temperature"},
    {cmd_rp,   "rp",   "                 read parameters"},
    {cmd_mmp,  "mmp",  "<p>              modify monitoring period (0..99)"},
    {cmd_mta,  "mta",  "<t>              modify time alarm (0..60)"},
    {cmd_rai,  "rai",  "                 read alarm info"},
    {cmd_sac,  "sac",  "<h> <m> <s>      set alarm clock"},
    {cmd_sat,  "sat",  "<tl> <th>        set alarm temp thresholds (0..50)"},
    {cmd_adac, "adac", "<1/0>            activate/deactivate alarm clock"},
    {cmd_adat, "adat", "<1/0>            activate/deactivate alarm temp"},
    {cmd_rts,  "rts",  "                 read task state"},
    {cmd_adbl, "adbl", "<1/0>            activate/deactivate Bubble Level"},
    {cmd_adhb, "adhb", "<1/0>            activate/deactivate Hit Bit"},
    {cmd_adcs, "adcs", "<1/0>            activate/deactivate Config Sound"}
};

#define NCOMMANDS  (sizeof(commands)/sizeof(struct command_d))
#define ARGVECSIZE 6
#define MAX_LINE   64

void cmd_sos(int argc, char **argv) {
    int i;
    printf("%s", TitleMsg);
    for (i = 0; i < (int)NCOMMANDS; i++)
        printf("%-5s %s\r\n", commands[i].cmd_name, commands[i].cmd_help);
}

int my_getline(char** argv, int argvsize) {
    static char line[MAX_LINE];
    char *p;
    int argc;

    my_fgets(line, MAX_LINE, stdin);

    for (argc = 0, p = line; (*line != '\0') && (argc < argvsize); p = NULL, argc++) {
        p = strtok(p, " \t\r\n");
        argv[argc] = p;
        if (p == NULL) return argc;
    }
    argv[argc] = NULL;
    return argc;
}

void monitor (void)
{
  static char *argv[ARGVECSIZE+1], *p;
  int argc, i;

  printf("%s Type sos for help\n", TitleMsg);
  for (;;) {
    printf("\nCmd> ");
    /* Reading and parsing command line  ----------------------------------*/
    if ((argc = my_getline(argv, ARGVECSIZE)) > 0) {
      for (p=argv[0]; *p != '\0'; *p=tolower(*p), p++);
      for (i = 0; i < NCOMMANDS; i++) 
    if (strcmp(argv[0], commands[i].cmd_name) == 0) 
      break;
      /* Executing commands -----------------------------------------------*/
      if (i < NCOMMANDS)
    commands[i].cmd_fnct (argc, argv);
      else  
    printf("%s", InvalMsg);
    } /* if my_getline */
  } /* forever */
}
//#endif //notdef