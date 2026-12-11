//
//  defines.h
//  H0_Decoder
//
//  Created by Ruedi Heimlicher on 11.09.2020.
//

#ifndef defines_h
#define defines_h

#define MAX_EEPROM      512

#define LOOPLEDPORT     PORTA
#define LOOPLEDDDR      DDRA
#define LOOPLED         4 // 
#define LEDPWM          50

#define INT0_RISING      0
#define INT0_FALLING      1


#define SHORT 0 // Abstand im doppelpaket
#define LONG 2 // Abstand zwischen Daten

#define OSZIPORT  PORTA      // Ausgang fuer OSZI
#define OSZIDDR   DDRA

#define OSZIA 7           // 



#define PAKETA   0
#define PAKETB   1

#define OSZIALO OSZIPORT &= ~(1<<OSZIA)
#define OSZIAHI OSZIPORT |= (1<<OSZIA)
#define OSZIATOG OSZIPORT ^= (1<<OSZIA)

/*
#define TESTPORT       PORTB
#define TESTDDR        DDRB

#define TEST0     0
#define TEST1     1
*/




#define MOTORPORT   PORTB
#define MOTORDDR    DDRB
#define MOTORPIN    PINB

//PINS

#define MOTORA_PIN      0
#define MOTORB_PIN      1



#define LAMPEPORT    PORTA
#define LAMPEDDR     DDRA
#define LAMPEPIN     PINA

#define LAMPEA_PIN   2
#define LAMPEB_PIN   3


/*
#define SNIFFPORT    PORTA 
#define SNIFFDDR     DDRA
#define SNIFFPIN     PINA
*/

// Bits
#define FUNKTIONOK   2
#define ADDRESSOK    3
#define DATAOK       4

#define LED_CHANGEBIT    7

// lokstatus-Bits

#define ADDRESSBIT      0
#define STARTBIT        1 // Startimpuls
#define DATABIT         2
#define PROGBIT         3 // Programmiermodus
#define FUNKTIONBIT     4
#define RUNBIT          5
#define RICHTUNGBIT     6
#define LOK_CHANGEBIT   7  

#define STARTDELAY      100
#define STARTWAIT       100

// speed
//#define SPEEDREDFAKTOR  3   // faktor fuer Bremse

// old
#define ADDRESSBIT   0
#define STARTBIT        1 // Startimpuls
#define BACKBIT      2
#define VORBIT       3 // eingestellte Richtung
#define FUNKTIONBIT  4
#define RUNBIT         5  // Lok hat speed
#define RICHTUNGBIT  6

//#define STARTDELAY 100

#define TRIT0 0
#define TRIT1 1
#define TRIT2 2
#define TRIT3 3
#define TRIT4 4


//#define INPIN        PINA
#define INT0_START   0
#define INT0_END     1
#define INT0_WAIT    2

#define INT0_PAKET_A 4
#define INT0_PAKET_B 5



#define WEICHEPORT PORTB
#define WEICHEDDR  DDRB
#define WEICHEPIN   PINB

#define LED_CHANGEBIT       7  
#define WEICHEA_PIN      1 
#define WEICHEB_PIN      0

#define WEICHEDIP_PORT    PORTA
#define WEICHEDIP_DDR     DDRA
#define WEICHEDIP_PIN     PINA


#define WEICHEDIP0        0
#define WEICHEDIP1        1
#define WEICHEDIP2        2
#define WEICHEDIP3        3


#define WEICHESTART       0
#define WEICHERUN         1
#define WEICHEWAIT        2
#define WEICHEREADY       3

#define WEICHEOFF         5
#define ABLENKUNG         6
#define GERADE            7
// Timer0-Takt: 8 MHz / 8 = 1 us pro Timer-Schritt, OCR0A = TIMER0_TICK_US - 1
// Die ISR muss sicher kuerzer sein als TIMER0_TICK_US * 8 Zyklen (16 us = 128 Zyklen)
#define TIMER0_TICK_US     16

// Abtastung des Bits nach steigender Flanke (Bitdauer 208 us, Mitte ~104 us)
// Erster Tick kommt 0..16 us nach der Flanke > Abtastung bei 96..112 us
#define SAMPLE_TICKS       7

// LO-Dauer, nach der ein Paket als beendet gilt (~1.57 ms)
// > Abstand Paket A/B (~1.25 ms), < Pause zwischen Paketpaaren
#define PAUSE_TICKS        98

#define WEICHENIMPULSDAUER  (80000UL / TIMER0_TICK_US)  // 80 ms Stellimpuls

#define WEICHENWAITDAUER  (100000UL / TIMER0_TICK_US)   // 100 ms Sperre gegen Doppelpulse


#define WEICHE         3
#define MEM           6 // Eingang fuer last richtung (Kondensator)

#define WEICHEMAX 0x40 // 50%

//#define SPEEDFAKTOR 18

#define FIRSTRUN_END 80


#endif /* defines_h */
