//#ifdef notdef

#include <stdio.h>
#include <stdlib.h>
#include "FreeRTOS.h"
#include "semphr.h"
#include "ipc.h"

extern QueueHandle_t qToP1;
extern QueueHandle_t qToP2;

extern SemaphoreHandle_t semHitBit;
extern SemaphoreHandle_t semAlarmClock;
extern SemaphoreHandle_t semAlarmTemp;
extern SemaphoreHandle_t semBubbleLv;
extern SemaphoreHandle_t semConfSound;

extern volatile int hb;
extern volatile int bl;
extern volatile int cs;
extern volatile int alac;
extern volatile int alat;

extern void ui_cmd_detetado(const char* nome_cmd);


static int parse_int(const char *s, int *out) {
    char *end;
    long v = strtol(s, &end, 10);
    if (s == end || *end != '\0') return 0;
    *out = (int)v;
    return 1;
}

void cmd_rdt(int argc, char **argv) {
    if (argc != 1) { printf("Uso: rdt\r\n"); return; }
    ui_cmd_detetado("RDT");
}

void cmd_sd(int argc, char **argv) {
    int d, m, y;
    if (argc != 4 ||
        !parse_int(argv[1], &d) || !parse_int(argv[2], &m) || !parse_int(argv[3], &y) ||
        d < 1 || d > 31 || m < 1 || m > 12 || y < 1970 || y > 2037) {
        printf("Erro. Uso: sd <d> <M> <Y>\r\n");
        return;
    }
    Mensagem_t msg;
    msg.tipo = 'sd';
    msg.a1 = d;
    msg.a2 = m;
    msg.a3 = y;

    if (xQueueSend(qToP1, &msg, pdMS_TO_TICKS(100)) != pdPASS) {
        printf("Erro: queue cheia!\r\n");
    }
}

void cmd_rc(int argc, char **argv) {
    if (argc != 1) { printf("Uso: rc\r\n"); return; }
    ui_cmd_detetado("RC");
}

void cmd_sc(int argc, char **argv) {
    int h, m, s;
    if (argc != 4 || !parse_int(argv[1], &h) || !parse_int(argv[2], &m) || !parse_int(argv[3], &s)
        || h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59) {
        printf("Erro. Uso: sc <h 0..23> <m 0..59> <s 0..59>\r\n");
        return;
    }
    Mensagem_t msg;
    msg.tipo = 'sc'; 
    msg.a1 = h;
    msg.a2 = m;
    msg.a3 = s;

    if (xQueueSend(qToP1, &msg, pdMS_TO_TICKS(100)) != pdPASS) {
        printf("Erro: queue cheia!\r\n");
    }
}

void cmd_rt(int argc, char **argv) {
    if (argc != 1) { printf("Uso: rt\r\n"); return; }
    ui_cmd_detetado("RT");
}

void cmd_rmm(int argc, char **argv) {
    if (argc != 1) { printf("Uso: rmm\r\n"); return; }
    ui_cmd_detetado("RMM");
}

void cmd_cmm(int argc, char **argv) {
    if (argc != 1) { printf("Uso: cmm\r\n"); return; }
    ui_cmd_detetado("CMM");
}

void cmd_rp(int argc, char **argv) {
    if (argc != 1) { printf("Uso: rp\r\n"); return; }
    ui_cmd_detetado("RP");
}

void cmd_mmp(int argc, char **argv) {
    int p;
    if (argc != 2 || !parse_int(argv[1], &p) || p < 0 || p > 99) {
        printf("Erro. Uso: mmp <p 0..99>\r\n");
        return;
    }
    Mensagem_t msg;
    msg.tipo = 'mmp'; 
    msg.a1 = p;
    msg.a2 = 0;
    msg.a3 = 0;

    if (xQueueSend(qToP1, &msg, pdMS_TO_TICKS(100)) != pdPASS) {
        printf("Erro: queue cheia!\r\n");
    }
}

void cmd_mta(int argc, char **argv) {
    int t;
    if (argc != 2 || !parse_int(argv[1], &t) || t < 0 || t > 60) {
        printf("Erro. Uso: mta <t 0..60>\r\n");
        return;
    }
    Mensagem_t msg;
    msg.tipo = 'mta'; 
    msg.a1 = t;
    msg.a2 = 0;
    msg.a3 = 0;

    if (xQueueSend(qToP1, &msg, pdMS_TO_TICKS(100)) != pdPASS) {
        printf("Erro: queue cheia!\r\n");
    }
}

void cmd_rai(int argc, char **argv) {
    if (argc != 1) { printf("Uso: rai\r\n"); return; }
    ui_cmd_detetado("RAI");
}

void cmd_sac(int argc, char **argv) {
    int h, m, s;
    if (argc != 4 || !parse_int(argv[1], &h) || !parse_int(argv[2], &m) || !parse_int(argv[3], &s)
        || h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59) {
        printf("Erro. Uso: sac <h 0..23> <m 0..59> <s 0..59>\r\n");
        return;
    }
    Mensagem_t msg;
    msg.tipo = 'sac'; 
    msg.a1 = h;
    msg.a2 = m;
    msg.a3 = s;

    if (xQueueSend(qToP1, &msg, pdMS_TO_TICKS(100)) != pdPASS) {
        printf("Erro: queue cheia!\r\n");
    }
}

void cmd_sat(int argc, char **argv) {
    int tl, th;
    if (argc != 3 || !parse_int(argv[1], &tl) || !parse_int(argv[2], &th)
        || tl < 0 || tl > 50 || th < 0 || th > 50 || tl > th) {
        printf("Erro. Uso: sat <tl 0..50> <th 0..50> (tl <= th)\r\n");
        return;
    }
    ui_cmd_detetado("SAT");
}

void cmd_adac(int argc, char **argv) {
    int v;
    if (argc != 2 || !parse_int(argv[1], &v) || (v != 0 && v != 1)) {
        printf("Erro. Uso: adac <0|1>\r\n");
        return;
    }
    alac = v;
    if (alac == 1)  xSemaphoreGive(semAlarmClock);
}



void cmd_adat(int argc, char **argv) {
    int v;
    if (argc != 2 || !parse_int(argv[1], &v) || (v != 0 && v != 1)) {
        printf("Erro. Uso: adat <0|1>\r\n");
        return;
    }
    alat = v;
    if (alat == 1)  xSemaphoreGive(semAlarmTemp);
}

void cmd_rts(int argc, char **argv) {
    if (argc != 1) { printf("Uso: rts\r\n"); return; }
    ui_cmd_detetado("RTS");
}

void cmd_adbl(int argc, char **argv) {
    int v;
    if (argc != 2 || !parse_int(argv[1], &v) || (v != 0 && v != 1)) {
        printf("Erro. Uso: adbl <0|1>\r\n");
        return;
    }
        bl = v;
    if (bl == 1)  xSemaphoreGive(semBubbleLv);
}

void cmd_adhb(int argc, char **argv) {
    int v;
    if (argc != 2 || !parse_int(argv[1], &v) || (v != 0 && v != 1)) {
        printf("Erro. Uso: adhb <0|1>\r\n");
        return;
    }
    hb = v;
    if (hb == 1)  xSemaphoreGive(semHitBit);
    
}

void cmd_adcs(int argc, char **argv) {
    int v;
    if (argc != 2 || !parse_int(argv[1], &v) || (v != 0 && v != 1)) {
        printf("Erro. Uso: adcs <0|1>\r\n");
        return;
    }
        cs = v;
    if (cs == 1)  xSemaphoreGive(semConfSound);
}

//#endif //notdef