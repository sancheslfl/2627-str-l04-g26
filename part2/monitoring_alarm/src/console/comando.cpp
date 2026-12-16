//#ifdef notdef

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "ipc.h"
#include "src/rtc/rtc_service.h"
#include "src/temperature/temp_task.h"
#include "bubble_task.h"

#define TEMP_WAIT pdMS_TO_TICKS(1000)

extern QueueHandle_t qTempReply;

extern SemaphoreHandle_t semHitBit;
extern SemaphoreHandle_t semAlarmClock;
extern SemaphoreHandle_t semAlarmTemp;
extern SemaphoreHandle_t semBubbleLv;
extern SemaphoreHandle_t semConfSound;

extern volatile int hb;
extern volatile int bl;
extern volatile int cs;
extern volatile int ALAC;
extern volatile int alat;
extern volatile int tala; 

extern void ui_cmd_detetado(const char* nome_cmd);


static int parse_int(const char *s, int *out) {
    char *end;
    long v = strtol(s, &end, 10);
    if (s == end || *end != '\0') return 0;
    *out = (int)v;
    return 1;
}

void cmd_rdt(int argc, char **argv) {
    (void)argv;
    if (argc != 1) { printf("Uso: rdt\r\n"); return; }
    DateTime dt = clock_get_date_time();
    printf("%02d/%02d/%04d %02d:%02d:%02d\r\n",
           dt.day, dt.month, dt.year, dt.hours, dt.minutes, dt.seconds);
}

void cmd_sd(int argc, char **argv) {
    int d, m, y;
    if (argc != 4 ||
        !parse_int(argv[1], &d) || !parse_int(argv[2], &m) || !parse_int(argv[3], &y)) {
        printf("Erro. Uso: sd <d> <M> <Y>\r\n");
        return;
    }
    DateTime dt = clock_get_date_time();
    dt.day = d;
    dt.month = m;
    dt.year = y;

    if (clock_set_date_time(&dt) != 0) {
        printf("Erro: data invalida.\r\n");
        return;
    }
    printf("Data atualizada: %02d/%02d/%04d\r\n", d, m, y);
}

void cmd_rc(int argc, char **argv) {
    (void)argv;
    if (argc != 1) { printf("Uso: rc\r\n"); return; }
    DateTime dt = clock_get_date_time();
    printf("%02d:%02d:%02d\r\n", dt.hours, dt.minutes, dt.seconds);
}

void cmd_sc(int argc, char **argv) {
    int h, m, s;
    if (argc != 4 ||
        !parse_int(argv[1], &h) || !parse_int(argv[2], &m) || !parse_int(argv[3], &s)) {
        printf("Erro. Uso: sc <h 0..23> <m 0..59> <s 0..59>\r\n");
        return;
    }
    DateTime dt = clock_get_date_time();
    dt.hours = h;
    dt.minutes = m;
    dt.seconds = s;

    if (clock_set_date_time(&dt) != 0) {
        printf("Erro: hora invalida.\r\n");
        return;
    }
    printf("Hora atualizada: %02d:%02d:%02d\r\n", h, m, s);
}

/* ---------------- Temperatura ---------------- */

void cmd_rt(int argc, char **argv) {
    (void)argv;
    if (argc != 1) { printf("Uso: rt\r\n"); return; }

    TempResp rs;
    if (temp_call(TREQ_READ, 0, 0, qTempReply, &rs, TEMP_WAIT) != pdTRUE) {
        printf("Erro: timeout na tarefa de temperatura.\r\n");
        return;
    }
    if (rs.status != TEMP_OK) {
        printf("Erro: sensor LM75B nao responde.\r\n");
        return;
    }
    printf("Temp: %.1f C\r\n", rs.temp);
}

void cmd_rmm(int argc, char **argv) {
    (void)argv;
    if (argc != 1) { printf("Uso: rmm\r\n"); return; }

    TempResp rs;
    if (temp_call(TREQ_GET_MINMAX, 0, 0, qTempReply, &rs, TEMP_WAIT) != pdTRUE) {
        printf("Erro: timeout na tarefa de temperatura.\r\n");
        return;
    }
    if (!rs.hasMinMax) {
        printf("Sem registos de min/max.\r\n");
        return;
    }
    struct tm *t = localtime(&rs.tminWhen);
    printf("Min: %.1f C (%02d/%02d/%04d %02d:%02d:%02d)\r\n",
           rs.tmin, t->tm_mday, t->tm_mon + 1, t->tm_year + 1900,
           t->tm_hour, t->tm_min, t->tm_sec);

    t = localtime(&rs.tmaxWhen);
    printf("Max: %.1f C (%02d/%02d/%04d %02d:%02d:%02d)\r\n",
           rs.tmax, t->tm_mday, t->tm_mon + 1, t->tm_year + 1900,
           t->tm_hour, t->tm_min, t->tm_sec);
}

void cmd_cmm(int argc, char **argv) {
    (void)argv;
    if (argc != 1) { printf("Uso: cmm\r\n"); return; }

    TempResp rs;
    if (temp_call(TREQ_CLEAR_MINMAX, 0, 0, qTempReply, &rs, TEMP_WAIT) != pdTRUE) {
        printf("Erro: timeout na tarefa de temperatura.\r\n");
        return;
    }
    printf("Registos de min/max limpos.\r\n");
}

void cmd_rp(int argc, char **argv) {
    (void)argv;
    if (argc != 1) { printf("Uso: rp\r\n"); return; }

    TempResp rs;
    if (temp_call(TREQ_GET_PARAMS, 0, 0, qTempReply, &rs, TEMP_WAIT) != pdTRUE) {
        printf("Erro: timeout na tarefa de temperatura.\r\n");
        return;
    }
    printf("pmon = %d s | tala = %d s\r\n", rs.pmon, (int)tala);
}

void cmd_mmp(int argc, char **argv) {
    int p;
    if (argc != 2 || !parse_int(argv[1], &p) || p < 0 || p > 99) {
        printf("Erro. Uso: mmp <p 0..99>\r\n");
        return;
    }
    TempResp rs;
    if (temp_call(TREQ_SET_PMON, p, 0, qTempReply, &rs, TEMP_WAIT) != pdTRUE || rs.status != TEMP_OK) {
        printf("Erro ao alterar pmon.\r\n");
        return;
    }
    printf("pmon atualizado: %d s\r\n", p);
}

void cmd_mta(int argc, char **argv) {
    int t;
    if (argc != 2 || !parse_int(argv[1], &t) || t < 0 || t > 60) {
        printf("Erro. Uso: mta <t 0..60>\r\n");
        return;
    }
    tala = t;
    printf("tala atualizado: %d s\r\n", t);
}

/* ---------------- Alarmes ---------------- */

void cmd_rai(int argc, char **argv) {
    (void)argv;
    if (argc != 1) { printf("Uso: rai\r\n"); return; }

    AlarmConfig ac = clock_get_alarm();
    TempResp rs;
    if (temp_call(TREQ_GET_PARAMS, 0, 0, qTempReply, &rs, TEMP_WAIT) != pdTRUE) {
        printf("Erro: timeout na tarefa de temperatura.\r\n");
        return;
    }
    printf("Alarm Clock: %02d:%02d:%02d (%s)\r\n",
           ac.hours, ac.minutes, ac.seconds, ALAC ? "ativo" : "inativo");
    printf("Alarm Temp:  tlow=%d C, thigh=%d C (%s)\r\n",
           rs.tlow, rs.thigh, rs.alarmEn ? "ativo" : "inativo");
}

void cmd_sac(int argc, char **argv) {
    int h, m, s;
    if (argc != 4 ||
        !parse_int(argv[1], &h) || !parse_int(argv[2], &m) || !parse_int(argv[3], &s)) {
        printf("Erro. Uso: sac <h 0..23> <m 0..59> <s 0..59>\r\n");
        return;
    }
    AlarmConfig cfg = {h, m, s};
    if (clock_set_alarm(&cfg) != 0) {
        printf("Erro: hora de alarme invalida.\r\n");
        return;
    }
    printf("Alarme relogio definido: %02d:%02d:%02d\r\n", h, m, s);
}

void cmd_sat(int argc, char **argv) {
    int tl, th;
    if (argc != 3 || !parse_int(argv[1], &tl) || !parse_int(argv[2], &th)
        || tl < 0 || tl > 50 || th < 0 || th > 50 || tl > th) {
        printf("Erro. Uso: sat <tl 0..50> <th 0..50> (tl <= th)\r\n");
        return;
    }
    TempResp rs;
    if (temp_call(TREQ_SET_THRESH, tl, th, qTempReply, &rs, TEMP_WAIT) != pdTRUE || rs.status != TEMP_OK) {
        printf("Erro ao atualizar limiares.\r\n");
        return;
    }
    printf("Limiares atualizados: tlow=%d C, thigh=%d C\r\n", tl, th);
}

void cmd_adac(int argc, char **argv) {
    int v;
    if (argc != 2 || !parse_int(argv[1], &v) || (v != 0 && v != 1)) {
        printf("Erro. Uso: adac <0|1>\r\n");
        return;
    }
    clock_set_alarm_enabled(v != 0);
    printf("Alarme relogio %s.\r\n", v ? "ativado" : "desativado");
}

void cmd_adat(int argc, char **argv) {
    int v;
    if (argc != 2 || !parse_int(argv[1], &v) || (v != 0 && v != 1)) {
        printf("Erro. Uso: adat <0|1>\r\n");
        return;
    }
    TempResp rs;
    if (temp_call(TREQ_SET_ALARM, v, 0, qTempReply, &rs, TEMP_WAIT) != pdTRUE) {
        printf("Erro ao alterar alarme de temperatura.\r\n");
        return;
    }
    printf("Alarme temperatura %s.\r\n", v ? "ativado" : "desativado");
}

/* ---------------- Tarefas Auxiliares ---------------- */

void cmd_rts(int argc, char **argv) {
    (void)argv;
    if (argc != 1) { printf("Uso: rts\r\n"); return; }
    printf("Bubble Level: %d | Hit Bit: %d | Config Sound: %d\r\n",
           bubbleIsActive() ? 1 : 0, (int)hb, (int)cs);
}

void cmd_adbl(int argc, char **argv) {
    int v;
    if (argc != 2 || !parse_int(argv[1], &v) || (v != 0 && v != 1)) {
        printf("Erro. Uso: adbl <0|1>\r\n");
        return;
    }
    bubbleSetActive(v != 0);
    printf("Bubble Level %s.\r\n", v ? "ativado" : "desativado");
}

void cmd_adhb(int argc, char **argv) {
    int v;
    if (argc != 2 || !parse_int(argv[1], &v) || (v != 0 && v != 1)) {
        printf("Erro. Uso: adhb <0|1>\r\n");
        return;
    }
    hb = v;
    if (hb == 1) xSemaphoreGive(semHitBit);
    printf("Hit Bit %s.\r\n", v ? "ativado" : "desativado");
}

void cmd_adcs(int argc, char **argv) {
    int v;
    if (argc != 2 || !parse_int(argv[1], &v) || (v != 0 && v != 1)) {
        printf("Erro. Uso: adcs <0|1>\r\n");
        return;
    }
    cs = v;
    if (cs == 1) xSemaphoreGive(semConfSound);
    printf("Config Sound %s (tarefa ainda nao implementada).\r\n", v ? "ativado" : "desativado");
}