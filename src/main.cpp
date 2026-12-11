//
//
//
//  Created by Sysadmin on 04.04.26.
//  Copyright __MyCompanyName__ 2007. All rights reserved.
//

#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <avr/wdt.h>
#include <stdint.h>
#include <avr/eeprom.h>

#include "defines.h"
//***********************************
/*
TO DO:
Lok-Adresse spiegeln.

RE 4/4: 0xCC erzeugt 00110011, muss 11001100 erzeugen

Trafo:         OK

Teensy-board: > spiegeln

H0-Interface:  OK

// ***********************************
// ***********************************
// FUSES
// low   E2
// high: D7
// terminal: avrdude -v  -p attiny84 -P /dev/tty.usbserial-AM0190V3 -c stk500v2 -U hfuse:w:0xDD:m -U lfuse:w:0xE2:m
// ***********************************

// ***********************************
// ***********************************


*/
//***********************************
//***********************************
uint8_t LOK_ADRESSE = 0x3F; //	0111 1111	Trinär
uint8_t WEICHENCODE = 0;
//***********************************
//***********************************

uint8_t SPEEDINDEX = 9;

// Ae6/6 GR 24
// uint8_t  LOK_ADRESSE = 0x33; //	00110011	Trinaer (1010)

//

/*
 commands
 LO     0x0202  // 0000 0010   0000 0010
 OPEN   0x02FE  // 0000 0010   1111 1110
 HI     0xFEFE  // 1111 1110   1111 1110
 */

#define INPORT PORTB // Input signal auf INT0
#define INPIN PINB   // Input signal

#define DATAPIN 2 // PB2, INT0

// volatile uint8_t rxbuffer[buffer_size];

/*Der Sendebuffer, der vom Master ausgelesen werden kann.*/
// volatile uint8_t txbuffer[buffer_size];

volatile uint8_t INT0status = 0x00;
volatile uint8_t pausestatus = 0x00;

volatile uint8_t ablaufstatus = 0x00; // Startdlay
volatile uint16_t startwaitcounter = STARTWAIT;

volatile uint8_t address = 0x00;
volatile uint8_t data = 0x00;

volatile uint8_t HIimpulsdauerPuffer = 22;  //	Puffer fuer HIimpulsdauer
volatile uint8_t HIimpulsdauerSpeicher = 0; //	Speicher  fuer HIimpulsdauer

volatile uint8_t LOimpulsdauerOK = 0;

volatile uint8_t pausecounter = 0;   //  neue �daten detektieren
volatile uint8_t abstandcounter = 0; // zweites Paket detektieren

volatile uint8_t tritposition = 0; // nummer des trit im Paket
// volatile uint8_t   lokadresse = 0;

volatile uint8_t lokadresseA = 0;
volatile uint8_t lokadresseB = 0;

volatile uint8_t deflokadresse = 0;
volatile uint8_t lokstatus = 0x00; // Funktion, Richtung

volatile uint8_t rawfunktionA = 0;
volatile uint8_t rawfunktionB = 0;

volatile uint8_t deffunktiondata = 0;

volatile uint8_t oldlokdata = 0;
// volatile uint8_t   lokdata = 0;
volatile uint8_t deflokdata = 0;

volatile uint8_t lokstatus16 = 0x00; // Funktion, Richtung

volatile uint8_t weichenstatus = 0;

volatile uint16_t weichenimpulscounter = 0;
volatile uint16_t weichewaitcounter = 0;

// volatile uint16_t   startdelaycounter = 0; //
// volatile uint16_t   newlokdata = 0;

// volatile uint16_t   blinkWait = 0x2FFF;
// volatile uint16_t   blinkOK = 0x1FFF;

volatile uint8_t rawdataA = 0;
volatile uint8_t rawdataB = 0;
// volatile uint32_t   oldrawdata = 0;

volatile uint8_t oldspeedcode = 0;
volatile uint8_t speedcode = 0;
volatile uint8_t speed = 0;

volatile uint8_t oldspeed = 0;
volatile uint8_t newspeed = 0;
volatile uint8_t minspeed = 0;   // Unterster Wert in speedlookup-tabelle
volatile uint8_t startspeed = 0; // Anlaufimpuls
volatile int8_t speedintervall = 0;

volatile uint16_t speed16 = 0;
volatile uint16_t motorPWM16 = 0;

volatile uint16_t saveEEPROM_Addresse = 0;
volatile uint8_t EEPROM_savestatus = 0x00;
volatile uint8_t EEPROM_lastsavedstatus = 0;

volatile uint16_t oldspeed16 = 0;
volatile uint16_t newspeed16 = 0;
volatile uint16_t minspeed16 = 0;   // Unterster Wert in speedlookup-tabelle
volatile uint16_t startspeed16 = 0; // Anlaufimpuls
volatile uint16_t speedintervall16 = 0;

volatile uint8_t dimmcounter = 0; // LED dimmwertcounter
volatile uint8_t ledpwm = 0;      // LED PWM
volatile uint8_t ledstatus = 0;   // status LED

volatile uint8_t oldfunktion = 0;
volatile uint8_t funktion = 0;
volatile uint8_t deffunktion = 0;
volatile uint8_t waitcounter = 0;
volatile uint8_t richtungcounter = 0; // delay fuer Richtungsimpuls

// volatile uint8_t	Potwert=45;
//	Zaehler fuer richtige Impulsdauer
// uint8_t				Servoposition[]={23,33,42,50,60};
//  Richtung invertiert
// volatile uint8_t				Servoposition[]={60,50,42,33,23};

// volatile uint16_t	taktimpuls=0;

volatile uint8_t motorPWM = 0;

volatile uint8_t wdtcounter = 0;

volatile uint8_t taskcounter = 0;

volatile uint8_t speedlookup[15] = {}; // aktuelle speed-tabelle

uint8_t speedlookuptable[10][15] =
    {
        {0, 18, 36, 54, 72, 90, 108, 126, 144, 162, 180, 198, 216, 234, 252}, // 0
        {0, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150, 160},   // 1
        {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 140},     // 2
        {0, 7, 14, 21, 28, 35, 42, 50, 57, 64, 71, 78, 85, 92, 100},          // 3
        {0, 33, 37, 40, 44, 47, 51, 55, 58, 62, 65, 69, 72, 76, 80},          // 4

        {0, 41, 42, 44, 47, 51, 56, 61, 67, 74, 82, 90, 99, 109, 120},      // 5
        {0, 41, 43, 45, 49, 54, 60, 66, 74, 82, 92, 103, 114, 127, 140},    // 6
        {0, 41, 44, 48, 53, 59, 67, 77, 87, 99, 113, 128, 144, 161, 180},   // 7
        {0, 42, 45, 50, 57, 65, 75, 87, 101, 116, 134, 153, 173, 196, 220}, // 8
        {0, 42, 45, 51, 58, 68, 79, 93, 108, 125, 144, 165, 188, 213, 240}  // 9
};

uint8_t speedcodelookuptable[16] = {0, 0x3, 0x0C, 0x0F, 0x30, 0x33, 0x3C, 0x3F, 0xC0, 0xC3, 0xCC, 0xCF, 0xF0, 0xF3, 0xFC, 0xFF};
 //uint8_t speedcodelookuptable[16] = {2, 3, 4, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

// volatile uint8_t SPEEDINDEX = 7;

volatile uint8_t maxspeed = 0; // speedlookuptable[SPEEDINDEX][14];

volatile uint8_t lastDIR = 0;
uint8_t loopledtakt = 0x40;
uint8_t refreshtakt = 0x40;
uint16_t speedchangetakt = 0x800; // takt fuer beschleunigen/bremsen

// https://stackoverflow.com/questions/70049553/best-way-to-handle-multiple-pcint-in-avr
volatile uint8_t portahistory = 0xFF; // default is high because the pull-up

// Stepper
#define STEP_PIN PA0
#define DIR_PIN PA1
#define ENABLE_PIN PA2
#define STEP_FWD 4
#define STEP_BCK 3

#define STELLSCHRITTE 10000

volatile uint16_t step_remaining = 0;

volatile uint8_t stepper_running = 0;
volatile uint8_t step_pin_high = 0;

// Aktuelle STEP-Periode in µs, angepasst in Ramp

volatile uint16_t current_period_us;

// Profil

uint16_t start_period_us = 1500;
uint16_t max_period_us = 30;
uint16_t acceleration_us = 50;

/* ==========================================================
   Timerperiode setzen
   ==========================================================

   Timer:
       16 MHz / 8 = 2 MHz
       1 Tick = 0,5 µs

   Ein STEP-Zyklus besteht aus:

       LOW  -> HIGH
       HIGH -> LOW

   Deshalb erzeugt jeder Timer-Interrupt eine Flanke.
   Die hier gesetzte Periode ist die halbe STEP-Periode.
   ========================================================== */

static inline void timer1_set_half_period(uint16_t period_us)
{
   uint32_t ticks;
   ticks = (uint32_t)period_us * 2UL;

   if (ticks < 2)
      ticks = 2;

   if (ticks > 65535UL)
      ticks = 65535UL;

   OCR1A = (uint16_t)(ticks - 1);
}

/* ==========================================================
   Timer1
   ========================================================== */

void timer1_init(void)
{
   TCCR1A = 0;
   TCCR1B = 0;

   TCNT1 = 0;

   /*
    * CTC
    */
   TCCR1B |= (1 << WGM12);

   /*
    * Prescaler 8
    */
   TCCR1B |= (1 << CS11);

   /*
    * Startwert
    */
   OCR1A = 3999;

   /*
    * Compare A Interrupt
    */
   TIMSK1 |= (1 << OCIE1A);
}

/* ==========================================================
   Stepper Init
   ========================================================== */

void stepper_init(void)
{
   /*
    * Ausgänge
    */
   DDRA |= (1 << STEP_PIN);
   DDRA |= (1 << DIR_PIN);
   DDRA |= (1 << ENABLE_PIN);

   /*
    * STEP LOW
    */
   PORTA &= ~(1 << STEP_PIN);

   /*
    * DIR LOW
    */
   PORTA &= ~(1 << DIR_PIN);

   /*
    * DRV8825 aus
    */
   PORTA |= (1 << ENABLE_PIN);

   timer1_init();

   sei();
}
/* ==========================================================
   Profil einstellen
   ==========================================================

   start_us:
       Startgeschwindigkeit

   max_us:
       Maximalgeschwindigkeit

   acceleration_us:
       Änderung der Periode pro Schritt

   Kleinere Periode = höhere Geschwindigkeit.
   ========================================================== */

void stepper_set_profile(uint16_t start_us,
                         uint16_t max_us,
                         uint16_t acceleration)
{
   if (start_us < max_us)
      start_us = max_us;

   if (acceleration == 0)
      acceleration = 1;

   start_period_us = start_us;
   max_period_us = max_us;
   acceleration_us = acceleration;
}

/* ==========================================================
   Geschwindigkeit während der Bewegung
   ========================================================== */

static void stepper_update_speed(void)
{
   /*
    * Beschleunigen:
    *
    * Periode verkleinern.
    */
   if (current_period_us > max_period_us)
   {
      if (current_period_us > max_period_us + acceleration_us)
      {
         current_period_us -= acceleration_us;
      }
      else
      {
         current_period_us = max_period_us;
      }

      return;
   }

   /*
    * Bremsen wird separat von der ISR entschieden.
    */
}

/* ==========================================================
   ENABLE
   ========================================================== */

static inline void stepper_enable(void)
{
   PORTA &= ~(1 << ENABLE_PIN);
}

static inline void stepper_disable(void)
{
   PORTA |= (1 << ENABLE_PIN);
}

/* ==========================================================
   Bewegung starten
   ========================================================== */

void stepper_move(uint16_t steps, uint8_t direction)
{
   if (steps == 0)
      return;

   /*
    * Während einer Bewegung nicht neu starten.
    */
   if (stepper_running)
      return;

   // Richtung setzen

   if (direction)
      PORTA |= (1 << DIR_PIN);
   else
      PORTA &= ~(1 << DIR_PIN);

   /*
    * Schrittzahl
    */
   step_remaining = steps;

   /*
    * Startgeschwindigkeit
    */
   current_period_us = start_period_us;

   // STEP LOW

   PORTA &= ~(1 << STEP_PIN);

   step_pin_high = 0;

   // Timer auf Startgeschwindigkeit setzen
   timer1_set_half_period(current_period_us);

   // Motor aktivieren
   stepper_enable();
   stepper_running = 1;
}

/* ==========================================================
   Ein einzelner Schritt
   ========================================================== */

void stepper_step(uint8_t direction)
{
   stepper_move(1, direction);
}

/* ==========================================================
   Status
   ========================================================== */

uint8_t stepper_busy(void)
{
   return stepper_running;
}

/* ==========================================================
   Timer1 ISR
   ========================================================== */

ISR(TIM1_COMPA_vect)
{
   /*
    * Keine Bewegung
    */
   if (!stepper_running)
   {
      PORTA &= ~(1 << STEP_PIN);
      return;
   }

   /*
    * ----------------------------------------------
    * LOW -> HIGH
    * ----------------------------------------------
    */

   if (!step_pin_high)
   {
      PORTA |= (1 << STEP_PIN);

      step_pin_high = 1;

      return;
   }

   /*
    * ----------------------------------------------
    * HIGH -> LOW
    * ----------------------------------------------
    */

   PORTA &= ~(1 << STEP_PIN);

   step_pin_high = 0;

   /*
    * Ein vollständiger STEP
    */
   if (step_remaining > 0)
      step_remaining--;

   /*
    * ----------------------------------------------
    * Fertig
    * ----------------------------------------------
    */

   if (step_remaining == 0)
   {
      stepper_running = 0;

      PORTA &= ~(1 << STEP_PIN);

      /*
       * Motor stromlos
       */
      stepper_disable();

      return;
   }

   // ----------------------------------------------
   // Beschleunigen / Bremsen
   // ----------------------------------------------

   // Wenn noch genug Schritte vorhanden sind:
   //      beschleunigen.

   // Wenn nicht mehr genug Schritte für das Abbremsen vorhanden sind:
   //      abbremsen.

   // Anzahl Schritte, die ungefähr zum Abbremsen benötigt werden.

   uint16_t brake_steps = 0;

   if (acceleration_us > 0 &&
       current_period_us < start_period_us)
   {
      brake_steps =
          (start_period_us - current_period_us + acceleration_us - 1) / acceleration_us;
   }

   if (step_remaining <= brake_steps + 1)
   {
      // Bremsen: Periode erhöhen
      uint32_t next =
          (uint32_t)current_period_us + acceleration_us;

      if (next >= start_period_us)
         current_period_us = start_period_us;
      else
         current_period_us = (uint16_t)next;
   }
   else
   {
      // Beschleunigen: Periode verkleinern
      if (current_period_us > max_period_us)
      {
         if ((uint32_t)current_period_us <=
             (uint32_t)max_period_us + acceleration_us)
         {
            current_period_us = max_period_us;
         }
         else
         {
            current_period_us -= acceleration_us;
         }
      }
   }

   timer1_set_half_period(current_period_us);
}

// End Stepper
// Funktion, um ein Byte in den EEPROM zu schreiben
void EEPROM_Write(uint16_t address, uint8_t data)
{
   eeprom_update_byte((uint8_t *)address, data);
}

void EEPROM_Clear(void)
{
   for (uint16_t addr = 0; addr < MAX_EEPROM; addr++)
   {
      EEPROM_Write(addr, 0xFF);
   }
}

// Funktion, um ein Byte aus dem EEPROM zu lesen
uint8_t EEPROM_Read(uint16_t address)
{
   return eeprom_read_byte((uint8_t *)address);
}

/* ==========================================================
   Weichenlage im EEPROM als Ringpuffer (Wear Leveling)
   ==========================================================
   Jeder Eintrag ist ein Byte mit der Lage (GERADE bit 7 / ABLENKUNG bit 6).
   Hinter dem neuesten Eintrag steht immer genau ein 0xFF als Endmarke.
   saveEEPROM_Addresse zeigt auf diese Endmarke = naechster Schreibplatz.

   Reihenfolge beim Speichern (stromausfallsicher):
     1. naechsten Platz (Addresse+1, mit Wrap) auf 0xFF loeschen
     2. Eintrag an Addresse schreiben
   Faellt der Strom zwischen 1 und 2 aus, ist der vorherige Eintrag
   weiterhin der letzte vor dem ersten 0xFF.
   ========================================================== */

static inline uint16_t EEPROM_next(uint16_t addr)
{
   return (addr + 1 < MAX_EEPROM) ? addr + 1 : 0;
}

void EEPROM_save_lage(uint8_t lage)
{
   uint16_t addr = saveEEPROM_Addresse;
   uint16_t next = EEPROM_next(addr);

   EEPROM_Write(next, 0xFF); // neue Endmarke zuerst
   EEPROM_Write(addr, lage); // dann den Eintrag

   saveEEPROM_Addresse = next;
   EEPROM_lastsavedstatus = lage;
}

// Function to read a byte from the EEPROM from ChatGPT
uint8_t EEPROM_read(uint16_t address)
{
   // Wait for completion of previous write
   while (EECR & (1 << EEPE))
      ;

   // Set up address register
   EEAR = address;

   // Start EEPROM read by writing EERE
   EECR |= (1 << EERE);

   // Return data from the data register
   return EEDR;
}

void slaveinit(void)
{
   OSZIPORT |= (1 << OSZIA); // Ausgang fuer OSZI A
   OSZIDDR |= (1 << OSZIA);  // Ausgang fuer OSZI A

   LOOPLEDDDR |= (1 << LOOPLED); // HI
   LOOPLEDPORT |= (1 << LOOPLED);

   WEICHEDIP_DDR &= ~(1 << WEICHEDIP0);
   WEICHEDIP_DDR &= ~(1 << WEICHEDIP1);
   WEICHEDIP_DDR &= ~(1 << WEICHEDIP2);
   WEICHEDIP_DDR &= ~(1 << WEICHEDIP3);

   WEICHEDIP_PORT |= (1 << WEICHEDIP0); // pullup
   WEICHEDIP_PORT |= (1 << WEICHEDIP1);
   WEICHEDIP_PORT |= (1 << WEICHEDIP2);
   WEICHEDIP_PORT |= (1 << WEICHEDIP3);

   WEICHEDDR |= (1 << WEICHEA_PIN);   // Weichedir A OUTPUT
   WEICHEPORT &= ~(1 << WEICHEA_PIN); // LO

   WEICHEDDR |= (1 << WEICHEB_PIN);   // Weichedir B OUTPUT
   WEICHEPORT &= ~(1 << WEICHEB_PIN); // LO

   maxspeed = 254;

   // |= (1<<FIRSTRUNBIT);
}

void int0_init(void)
{

   GIMSK |= (1 << INT0);                // enable external int0
   MCUCR = (1 << ISC00 | (1 << ISC01)); // raise int0 on rising edge

   INT0status = 0;
   // sei();
   //  INT0status |= (1<<INT0_RISING);
   INT0status = 0;
   INT0status |= (1 << INT0_WAIT);
}

void timer0(uint8_t wert)
{
   // set up timer with prescaler = 8 and CTC mode
   TCCR0A = 0;
   TCCR0B = 0;

   TCCR0A |= (1 << WGM01);
   TCCR0B |= (1 << CS01);

   // initialize counter
   TCNT0 = 0;

   // initialize compare value
   OCR0A = wert; //

   // clear compare interrupt flag as a precaution (write 1 to clear)
   TIFR0 = (1 << OCF0A);

   // enable compare interrupt
   TIMSK0 |= (1 << OCIE0A);

   // enable global interrupts
   // sei();
}

// MARK: ISR(EXT_INT0_vect)
ISR(EXT_INT0_vect)
{
   {

      if (INT0status == 0) // neue Daten beginnen
      {

         INT0status |= (1 << INT0_START);
         INT0status |= (1 << INT0_WAIT); // delay, um Wert des Eingangs zum richtigen Zeitpunkt zu messen

         INT0status |= (1 << INT0_PAKET_A); // erstes Paket lesen

         pausecounter = 0;   // pausen detektieren, reset fuer jedes HI
         abstandcounter = 0; // zweites Paket detektieren,

         waitcounter = 0;
         tritposition = 0;
         funktion = 0;
      }

      else // Data im Gang, neuer Interrupt
      {
         INT0status |= (1 << INT0_WAIT);

         pausecounter = 0;
         abstandcounter = 0;
         waitcounter = 0;
         //     OSZIALO;
      }
   }
   /*
   else
   {
      INT0status = 0;
   }
   */
}

// MARK: ISR Timer0
// Bitmaske pro Trit-Position: 0..7 Adresse, 8..9 Funktion, 10..17 Daten
// Ersetzt (1 << tritposition): variable Shifts sind auf AVR Schleifen (bis 8 x 3 Zyklen)
static const uint8_t tritmaske[18] =
    {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80,  // Adresse
     0x01, 0x02,                                      // Funktion
     0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80}; // Daten

static inline uint8_t bit_setzen(uint8_t wert, uint8_t maske, uint8_t hi)
{
   return hi ? (wert | maske) : (wert & (uint8_t)~maske);
}

// Auswertung eines gueltigen Paketpaars fuer diese Adresse
// Laeuft einmal pro Paket am Paketende, nicht zeitkritisch fuer die Abtastung
static inline void weiche_auswerten(void)
{
   uint8_t ls = lokstatus | (1 << ADDRESSBIT);
   deflokadresse = lokadresseB;
   deffunktion = rawfunktionB;

   if (deffunktion)
      ls |= (1 << FUNKTIONBIT);
   else
      ls &= ~(1 << FUNKTIONBIT);
   lokstatus = ls;
   ledstatus |= (1 << LED_CHANGEBIT); // led-change setzen

   deflokdata = rawdataB;
   OSZIALO;

   // Weichennummer checken: DIP-Schalter active LOW > invertieren, 4 Bit
   WEICHENCODE = (uint8_t)~WEICHEDIP_PIN & 0x0F;

   if (deflokdata == speedcodelookuptable[WEICHENCODE]) // Weiche passt
   {
      uint8_t ws = weichenstatus;
      if (!(ws & ((1 << WEICHEWAIT) | (1 << WEICHESTART)))) // nicht in Sperre, kein Impuls aktiv
      {
         // Weiche starten
         ws |= (1 << WEICHESTART);
         weichenimpulscounter = 0;

         if (ls & (1 << FUNKTIONBIT)) // Weiche auf Ablenkung stellen
         {
            ws |= (1 << ABLENKUNG);
            ws &= ~(1 << GERADE);
            WEICHEPORT &= ~(1 << WEICHEA_PIN);
            WEICHEPORT |= (1 << WEICHEB_PIN);
            EEPROM_savestatus = (1 << ABLENKUNG); // Speichern im main-loop anfordern
         }
         else // Weiche auf Gerade stellen
         {
            ws |= (1 << GERADE);
            ws &= ~(1 << ABLENKUNG);
            EEPROM_savestatus = (1 << GERADE); // Speichern im main-loop anfordern
            WEICHEPORT |= (1 << WEICHEA_PIN);
            WEICHEPORT &= ~(1 << WEICHEB_PIN);
         }
         weichenstatus = ws;
      }
   }
   OSZIAHI;
}

// Periode TIMER0_TICK_US. Die ISR muss kuerzer als die Periode bleiben,
// sonst laufen alle Zaehler in "ISR-Durchlaeufen" statt in us.
// Volatile-Variablen werden einmal gelesen und einmal geschrieben (lokale Kopien).
ISR(TIM0_COMPA_vect)
{
   // Eingang genau einmal, am Anfang lesen: fester Zeitbezug zum Timer-Tick
   const uint8_t pinhi = INPIN & (1 << DATAPIN);

   uint8_t status = INT0status; // INT0-ISR kann hier nicht dazwischenkommen (kein Nesting)

   // MARK: TIMER0 TIMER0_COMPA INT0
   // 1. Abtastung (zeitkritisch, deshalb zuerst)
   if (status & (1 << INT0_WAIT))
   {
      uint8_t wc = waitcounter + 1;
      waitcounter = wc;
      if (wc >= SAMPLE_TICKS) // Bitmitte erreicht, Eingang auswerten
      {
         status &= ~(1 << INT0_WAIT);

         const uint8_t pos = tritposition;
         const uint8_t maske = tritmaske[pos];

         if (status & (1 << INT0_PAKET_A))
         {
            if (pos < 8) // Adresse
               lokadresseA = bit_setzen(lokadresseA, maske, pinhi);
            else if (pos < 10) // Funktion
               rawfunktionA = bit_setzen(rawfunktionA, maske, pinhi);
            else // Daten
               rawdataA = bit_setzen(rawdataA, maske, pinhi);
         }
         else if (status & (1 << INT0_PAKET_B))
         {
            if (pos < 8) // Adresse
               lokadresseB = bit_setzen(lokadresseB, maske, pinhi);
            else if (pos < 10) // Funktion
               rawfunktionB = bit_setzen(rawfunktionB, maske, pinhi);
            else // Daten
               rawdataB = bit_setzen(rawdataB, maske, pinhi);
         }

         if (pos < 17)
         {
            tritposition = pos + 1;
         }
         else if (status & (1 << INT0_PAKET_A)) // erstes Paket gelesen
         {
            oldfunktion = funktion;
            status &= ~(1 << INT0_PAKET_A);
            status |= (1 << INT0_PAKET_B);
            tritposition = 0;
         }
         else if (status & (1 << INT0_PAKET_B)) // zweites Paket gelesen, Werte testen
         {
            // MARK: EQUAL
            const uint8_t adrB = lokadresseB;
            if (lokadresseA && (rawfunktionA == rawfunktionB) && (rawdataA == rawdataB) && (lokadresseA == adrB))
            {
               if (adrB == LOK_ADRESSE) // Adresse stimmt
               {
                  weiche_auswerten();
                  status |= (1 << INT0_END);
               }
               else
               {
                  status = 0; // aussteigen, neue Daten abwarten
               }
            }
            else
            {
               lokstatus &= ~(1 << ADDRESSBIT);
               status = 0;
            }
         }
         OSZIAHI;
      }
   }

   // 2. Pausenerkennung: LO-Dauer zaehlen (Reset durch steigende Flanke in INT0)
   if (!pinhi)
   {
      uint8_t ac = abstandcounter;
      abstandcounter = (ac < 20) ? ac + 1 : 0;

      uint8_t pc = pausecounter;
      if (pc < PAUSE_TICKS)
      {
         pausecounter = pc + 1;
      }
      else
      {
         pausecounter = 0;
         status = 0; // Neue Daten abwarten
      }
   }

   INT0status = status;

   // 3. Weichenimpuls und Sperrzeit
   uint8_t ws = weichenstatus;
   if (ws & ((1 << WEICHESTART) | (1 << WEICHEWAIT)))
   {
      if (ws & (1 << WEICHESTART)) // Impuls noch ON
      {
         uint16_t ic = weichenimpulscounter;
         if (ic > WEICHENIMPULSDAUER)
         {
            // Impuls beenden
            WEICHEPORT &= ~((1 << WEICHEA_PIN) | (1 << WEICHEB_PIN));
            ws &= ~((1 << ABLENKUNG) | (1 << GERADE) | (1 << WEICHESTART));

            // Wait starten
            ws |= (1 << WEICHEWAIT);
            weichewaitcounter = 0;
         }
         else
         {
            weichenimpulscounter = ic + 1;
         }
      }

      if (ws & (1 << WEICHEWAIT))
      {
         uint16_t wwc = weichewaitcounter;
         if (wwc > WEICHENWAITDAUER)
            ws &= ~(1 << WEICHEWAIT);
         else
            weichewaitcounter = wwc + 1; // noch warten, doppelte Pulse vermeiden
      }
      weichenstatus = ws;
   }
} // TIME0

int main(void)
{
   // WDT ausschalten
   MCUSR = 0;
   wdt_disable();
   //   lastDIR = 1;
   slaveinit();

   int0_init();
   _delay_ms(2);

   timer0(TIMER0_TICK_US - 1);
   uint16_t loopcount0 = 0;
   uint16_t loopcount1 = 0;

   _delay_ms(2);
   oldfunktion = 0x03; // 0x02
   oldlokdata = 0xCC;  //

   // WDT
   // https://bigdanzblog.wordpress.com/2015/07/20/resetting-rebooting-attiny85-with-watchdog-timer-wdt/

   wdt_reset();
   ledpwm = LEDPWM;

   uint8_t i = 0;
   for (i = 0; i < 15; i++)
   {
      // speedlookup[i] = speedlookuptable[SPEEDINDEX][i]; // soeedlookup fuer Lok laden
   }

   // von H0_Decoder_A84_PIO
   // EEPROM
   // Endmarke (erstes 0xFF) = naechster Schreibplatz im Ringpuffer
   // kein 0xFF gefunden (altes, voll beschriebenes EEPROM) > bei 0 weiterschreiben
   saveEEPROM_Addresse = 0;
   for (uint16_t loc = 0; loc < MAX_EEPROM; loc++)
   {
      if (EEPROM_Read(loc) == 0xFF)
      {
         saveEEPROM_Addresse = loc;
         break;
      }
   }

   // letzter Eintrag steht vor der Endmarke, mit Wrap
   // leeres EEPROM: Endmarke bei 0 > liest MAX_EEPROM-1 = 0xFF > ungueltig > Default
   uint16_t lastaddr = saveEEPROM_Addresse ? saveEEPROM_Addresse - 1 : MAX_EEPROM - 1;

   // Lage der Weiche: GERADE (bit 7) oder ABLENKUNG (bit 6)
   uint8_t lage = EEPROM_Read(lastaddr);

   // gueltig ist nur genau eines der beiden Bits (0x40 oder 0x80), sonst Default Gerade
   if (lage != (1 << ABLENKUNG))
   {
      lage = (1 << GERADE);
   }
   EEPROM_lastsavedstatus = lage; // Default Gerade erst bei Aenderung speichern
   EEPROM_savestatus = 0;

   weichenstatus = lage | (1 << WEICHESTART); // Stellimpuls beim Start
   weichenimpulscounter = 0;

   if (lage & (1 << ABLENKUNG))
   {
      WEICHEPORT &= ~(1 << WEICHEA_PIN); // sicher ist sicher
      WEICHEPORT |= (1 << WEICHEB_PIN);
   }
   else
   {
      WEICHEPORT &= ~(1 << WEICHEB_PIN);
      WEICHEPORT |= (1 << WEICHEA_PIN);
   }
   // end EEPROM

   sei();
   while (1)
   {
      // Timing: loop: 40 us, takt 85us, mit if-teil 160 us
      wdt_reset();

      // Weichenlage speichern, angefordert von der Timer0-ISR
      // EEPROM-Schreiben dauert ~3.4 ms pro Byte > nie in der ISR
      if (EEPROM_savestatus)
      {
         cli(); // lesen und loeschen ohne dass die ISR dazwischen schreibt
         uint8_t neuelage = EEPROM_savestatus;
         EEPROM_savestatus = 0;
         sei();

         if (neuelage != EEPROM_lastsavedstatus) // nur bei Aenderung schreiben
         {
            EEPROM_save_lage(neuelage);
         }
      }
      {

         loopcount1++;
         if (loopcount1 >= speedchangetakt)
         {
            LOOPLEDPORT ^= (1 << LOOPLED); // Kontrolle lastDIR
            loopcount1 = 0;
            // OSZIATOG;

         } // loopcount1 >= speedchangetakt

      } // Source OK

      loopcount0++;
      if (loopcount0 >= refreshtakt)
      {

         loopcount0 = 0;

      } // loopcount0>=refreshtakt

      // OSZIAHI;
   } // while
   return 0;
}
