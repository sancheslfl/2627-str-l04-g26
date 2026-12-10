#include "mbed.h"
#include "RTC.h"
#include "C12832.h"

typedef enum {
    RDT = 0,   // read date/time (dd/MM/YYYY hh:mm:ss)
    SD,        // set date (d M Y)
    RC,        // read clock
    SC,        // set clock (h m s)
    RT,        // read temperature
    RMM,       // read maximum and minimum of temperature
    CMM,       // clear maximum and minimum of temperature
    RP,        // read parameters (pmon, tala)
    MMP,       // modify monitoring period (p)
    MTA,       // modify time alarm (t)
    RAI,       // read alarm info
    SAC,       // set alarm clock (h m s)
    SAT,       // set alarm temperature thresholds (tl th)
    ADAC,      // activate/deactivate alarm clock (1/0)
    ADAT,      // activate/deactivate alarm temperature (1/0)
    RTS,       // read task state (Bubble Level, Hit Bit, Config Sound)
    ADBL,      // activate/deactivate Bubble Level task (1/0)
    ADHB,      // activate/deactivate Hit Bit task (1/0)
    ADCS,      // activate/deactivate Config Sound operation (1/0)
    COUNT,     // Total de comandos (19)
    INVALID = -1
} CommandID_t;

DigitalOut led(LED1);

Serial pc(USBTX, USBRX);

C12832 lcd(p5, p7, p6, p8, p11);


void ledFunction( void )
{
    led = 1;
    RTC::detach(RTC::Second);
}

void displayFunction( void )
{
    time_t seconds = time(NULL);
    printf("%s", ctime(&seconds));
}

void alarmFunction( void )
{
//    error("Not most useful alarm function");
    printf("Not most useful alarm function\n");
}

void Uidisplay(void){

    lcd.set_auto_up(0);            
    lcd.cls();

    // Linha 1: Relógio (hh:mm:ss)
    lcd.locate(0, 0);
    lcd.printf("%02d:%02d:%02d", h, m, s);

    // Linha 2: Alarmes (mostra C e/ou T só se estiverem ativos)
    lcd.locate(0, 11);
    lcd.printf("A: %c%c", alac, alat);

    // Linha 3: Temperatura (T(C)=tt.t)
    lcd.locate(0, 22);
    lcd.printf("T(C)=%4.1f", temp);

    // Separador e lado direito: Bubble Level
    lcd.line(82, 0, 82, 31, 1);
    lcd.rect(86, 1, 126, 30, 1);   
    lcd.circle(106, 15, 4, 1);     
    lcd.fillcircle(bx, by, 2, 1);  

    lcd.copy_to_lcd();             

}

void controltask(){



}

int main()
{
//    set_time(1256729737); // Set time to Wed, 28 Oct 2009 11:35:37
    set_time(30);

    tm t = RTC::getDefaultTM();
    t.tm_sec = 5;
    t.tm_min = 1; //36;

    RTC::alarm(&alarmFunction, t);
    RTC::attach(&displayFunction, RTC::Second);
    RTC::attach(&ledFunction, RTC::Minute);

    while(1){
        
    }
}
