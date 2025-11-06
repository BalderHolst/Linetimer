/* 
  Programmet lÃ¦ser dato og tid fra urmodulet Tiny RTC DS1307 og skriver det pÃ¥ et LCD.
  Ã…rstal, dato, timer og minutter skrives desuden pÃ¥ 4 stk 7-segment LED pÃ¥ skift.
  MÃ¥ling af temperatur med 10 kOhm NTC er inkluderet.
  05/03-2016  OZ1BFV/GERT 
  30/04-2016
  01/06-2016:  Start-tekst til LCD og LED
  
   
RTC DS1307 til UNO forbindelser:
  SCL    forbindes til    UNO pin  A5
  SDA    forbindes til    UNO pin  A4
  VCC    forbindes til    UNO pin  A3        A3= HIGH      Se "Indstillinger udfÃ¸res"
  GND    forbindes til    UNO pin  A2        A2= LOW       Se "Indstillinger udfÃ¸res"
   
LCD modulet:
   -     forbindes til    UNO pin  GND
   +     forbindes til    UNO pin  +5V
  VO     Kontrast justering:   *
  RS     forbindes til    UNO pin  13
  R/W    forbindes til    UNO pin  GND        ==>>       Man kan sÃ¥ kun skrive til LCD !
  E      forbindes til    UNO pin  12
  D4     forbindes til    UNO pin  11
  D5     forbindes til    UNO pin  10
  D6     forbindes til    UNO pin   9
  D7     forbindes til    UNO pin   8
  *      10K trimmer, midter-ben til LCD-pin 3 - ydre ben til +5V and GND
  
LED modulet:
  dataPin   7 (blÃ¥)    til UNO pin  4
  clockPin  9 (grÃ¥)    til UNO pin  3
  latchPin  4 (orange) til UNO pin  2
  GND       1 (sort)   til GND
  G         8 (violet) til UNO pin  5        Anvendes til lystyrke regulering (PWM)
  Komma     2 (brun)   til UNO pin  6
  Colon     5 (gul)    til UNO pin  7        1 blink pr. sekund.
    
Temperatur-fÃ¸ler-kredslÃ¸bet:
  +5V forbindes til en spÃ¦ndingsdeler bestÃ¥ende af en NTC-modsstand, som er pÃ¥ 10 kOhm 
  ved 25 grader C - i serie med 1 k Ohm til det analoge input A0. 
  Tilslut desuden en 10 kOhmÂ´s modstand fra A0 til GND. SpÃ¦ndingen pÃ¥ A0 er nu afhÃ¦ngig
  af temperaturen og laves - ved hjÃ¦lp af tempRef og lidt matematik - om til at vise grader C.  
*/

//----------------------------------- HjÃ¦lpefiler tilknyttes -----------------------------------

  #include <Wire.h>                          // De anvendte biblioteker og hjÃ¦lpe-filer -
  #include "RTClib.h"                        // til kommunikation med urmodulet
  RTC_DS1307 RTC;                            // 
  
  #include <LiquidCrystal.h>                 // Inkluder LiquidCrystal biblioteket:
  LiquidCrystal lcd(13, 12, 11, 10, 9, 8);   // Anvend disse forbindelser til LCD.
  
  const int tempRef= 253;                    // VÃ¦rdi til temperatur-beregning  (243)
  
//-------------------------------- LED konstanter og registre ----------------------------------

  const int colon = 7;      // Ben 7 styrer colon
  const int komma = 6;      // Ben 6 styrer komma
  
  const int dataPin = 4;    // Shifte-register signal-pins bruges af: shiftOut():
  const int clockPin = 3;
  const int latchPin = 2;   // latchPin styere parallel udlÃ¦sning i skifteregistrene
  
  // const int lightPWM = 5;      // Pin 5 er PVM output til lysstyrkekontrol via LED input G.
 
  // OmsÃ¦tning fra BCD til 7-Segment:  (a-segmentet svarer til mindst betydende bit)
  //                        0           1           2           3          4
  byte dec_digits[] = {0b00111111, 0b00000110, 0b01011011, 0b01001111, 0b01100110,
  //                        5           6           7           8          9
                       0b01101101, 0b01111101, 0b00000111, 0b01111111, 0b01101111};
                       
  int numberToDisplay = 0;  // [numberToDisplay] peger pÃ¥ de tilhÃ¸rende bit's i dec_digits[]:
  
  // Registre der bruges ved udskrivning pÃ¥ 7-segment LED:
  int R3=0;                 //  Her gemmes de lÃ¦ste vÃ¦rdier inden udsplitning i enkelte cifre.
  
  // Her gemmes de lÃ¦ste vÃ¦rdier efter udsplitning i enkelte cifre.
  int x3=0;                 //  (10^3)    Tusinde
  int x2=0;                 //  (10^2)    Hundrede
  int x1=0;                 //  (10^1)    Tiere
  int x0=0;                 //  (10^0)    Enere
  
  int CNT_value = 0;        // Sekund-tÃ¦ller initialiseres (Tiden mellem display-trin)
  int Disp_Step = 1;        // Display-trin-tÃ¦ller initialiseres
  
//---------------------------------- Indstillinger udfÃ¸res -------------------------------------

void setup()
{
  pinMode(A3, OUTPUT);                       // Forsyning af DS1307:
  digitalWrite(A3,HIGH);                     // A3 bruges som +5v til ur-modulet
  pinMode(A2, OUTPUT);
  digitalWrite(A2,LOW);                      // A2 bruges som GND til ur-modulet
  
  lcd.begin(16, 2);                          // Angiv antal karakterer og linier for LCD:
  lcd.display();                             // TÃ¦nd for displayet:
  
  Wire.begin();                              // Start kommunikationen mellem UNO og RTC DS1307
  RTC.begin();                               
  
  pinMode(colon, OUTPUT);                    // colon angiver sekunder med LED
  pinMode(komma, OUTPUT);                    // komma styrer komma-LED
  
  pinMode(clockPin, OUTPUT);                 // Output-ben til styring af skifte-register-baseret 
  pinMode(dataPin, OUTPUT);                  // 7-segment display.
  pinMode(latchPin, OUTPUT);
  
  // pinMode(lightPWM, OUTPUT);  // Lysstyrken styres af: lightPWM (pin A1 er analog input).
  
  
//--------------- Indstilling af urmodulet enten efter PC-tiden eller manuelt: --------------------

// RTC.adjust(DateTime(__DATE__, __TIME__));         // Data fra PC til ur
// RTC.adjust(DateTime(2016, 2, 22, 22, 0, 0));      // Data manuelt indtastet
// ProgrammÃ©r en ekstra gang uden RTC.adjust() for at uret fortsÃ¦tter ved batteri-backup !


//---------------------------------- Start-tekst skrives til LCD ----------------------------------

  lcd.setCursor(3, 0);                               // SÃ¦t markÃ¸r-positionen: (Plads, Linie).
  lcd.print("Tech-4-Fun");                           // Skriver teksten til LCD
  lcd.setCursor(2, 1);                               // SÃ¦t markÃ¸r-positionen: (Plads, Linie).
  lcd.print("OZ5ESB  2016");                         // Skriver teksten til LCD

//----------------------------- Start-tekst skrives til 7-segment LED -----------------------------

  shiftOut(dataPin, clockPin, MSBFIRST, 0b01111000); // Skriver:  t
  shiftOut(dataPin, clockPin, MSBFIRST, 0b01111001); // Skriver:  E
  shiftOut(dataPin, clockPin, MSBFIRST, 0b00111001); // Skriver:  C
  shiftOut(dataPin, clockPin, MSBFIRST, 0b01110110); // Skriver:  H
  
  digitalWrite(latchPin, HIGH);                      // OverfÃ¸r data til outputs !
  digitalWrite(latchPin, LOW);                       // 

  delay (3000);
  
  shiftOut(dataPin, clockPin, MSBFIRST, 0b01100110); // Skriver:  4
  shiftOut(dataPin, clockPin, MSBFIRST, 0b01110001); // Skriver:  F
  shiftOut(dataPin, clockPin, MSBFIRST, 0b00011100); // Skriver:  u
  shiftOut(dataPin, clockPin, MSBFIRST, 0b01010100); // Skriver:  n
  
  digitalWrite(latchPin, HIGH);                      // OverfÃ¸r data til outputs !
  digitalWrite(latchPin, LOW);                       // 

  delay (3000);
  
  lcd.clear();                                       // Sletter start-teksten pÃ¥ LCD.
}

//------------------------------------  Udskriver til LCD  -------------------------------------

void loop()
{
  DateTime now = RTC.now();                          // Data hentes i uret
  
// Udskriv urets data til LCD:
  lcd.setCursor(0, 0);                               // SÃ¦t markÃ¸r positionen: (Plads, Linie).
  lcd.print(now.day());
  lcd.print(".");
  lcd.print(now.month());
  lcd.print(".");
  lcd.print(now.year());

  lcd.setCursor(0, 1);                               // SÃ¦t markÃ¸r positionen: (Plads, Linie).
  lcd.print(now.hour());
  lcd.print(":");
  lcd.print(now.minute());
  lcd.print(":");
  lcd.print(now.second());
  
// Udskriv temperaturen til LCD:
  lcd.setCursor(11, 1);                              // SÃ¦t markÃ¸r positionen:
  lcd.print(float(analogRead(A0)-tempRef)/10, 1);    // Beregn og udskriv temperaturen
  lcd.print(char(0xDF));                             // Udskriv grad-tegnet

//--------------------------------- Udskriver til 7-segment LED --------------------------------

  if (CNT_value < 5)                                 // Tiden mellem display-skift (Disp_Step)
    {
      CNT_value++;                                   // Sekund-tÃ¦ller
    }
  else 
    {
      Disp_Step++;                                   // NÃ¦ste Disp_Step 
      CNT_value = 0;                                 // Reset (sekund) tÃ¦ller
    }
    
  if (Disp_Step > 6) Disp_Step = 1;                  // Display-trin tÃ¦ller (Bruges i switch)

//---------------------------------- Skift mellem LED visninger --------------------------------

  switch (Disp_Step)                                 // UdfÃ¸r det aktuelle Display-trin
  { 
    case 1:   R3= now.year();                        // Hent Ã¥rstal
              digitalWrite(komma, LOW);              // Sluk komma 
              digitalWrite(colon, LOW);              // Sluk colon
              break;                                 // Udskriv til 7-segment LED

    case 2:   R3= (now.day()*100 + now.month());     // Dag (flyttet 2 pladser) + mÃ¥ned
              digitalWrite(komma, HIGH);             // TÃ¦nd komma
              break;                                 // Udskriv til 7-segment LED
    
    case 3:   R3= (now.hour()*100 + now.minute());   // Timer (flyttet 2 pladser) + minutter
              digitalWrite(colon, HIGH);             // TÃ¦nd colon (Blink)
              digitalWrite(komma, LOW);              // Sluk komma
              break;                                 // Udskriv til 7-segment LED
    
    case 4:   R3= (now.hour()*100 + now.minute());   // Timer (flyttet 2 pladser) + minutter
              digitalWrite(colon, HIGH);             // TÃ¦nd colon (Blink)
              break;                                 // Udskriv til 7-segment LED
    
    case 5:   R3= (analogRead(A0)- tempRef);         // Beregn og udskriv temperaturen
              digitalWrite(komma, HIGH);             // TÃ¦nd komma
              break;                                 // Udskriv til 7-segment LED
    
    case 6:   R3= (analogRead(A0)- tempRef);         // Beregn og udskriv temperaturen
              digitalWrite(komma, HIGH);             // TÃ¦nd komma
              break;                                 // Udskriv til 7-segment LED
    
    //default : 
  }
  
//--------------------------------- Udskriv til 7-segment LED ----------------------------------

// Split vÃ¦rdien af R3 i enkelte cifre og gem dem i x3, x2, x1, x0:

  int x3 = R3/1000;       // 4.Ciffer
  int R2 = R3 - x3*1000;
  int x2 = R2/100;        // 3.Ciffer
  int R1 = R2 - x2*100;
  int x1 = R1/10;         // 2.Ciffer
  int R0 = R1 - x1*10;
  int x0 = R0;            // 1.Ciffer
 
// Start pÃ¥ seriel overfÃ¸rsel til skifteregister baserede 7-segment display enheder:

  // 4.Ciffer   VÃ¦rdien der er gemt i x3 peger pÃ¥ et bit-mÃ¸nster i: dec_digits
  numberToDisplay = x3;
  shiftOut(dataPin, clockPin, MSBFIRST, dec_digits[numberToDisplay]); 
  
  // 3.Ciffer   VÃ¦rdien der er gemt i x2 peger pÃ¥ et bit-mÃ¸nster i: dec_digits
  numberToDisplay = x2;
  shiftOut(dataPin, clockPin, MSBFIRST, dec_digits[numberToDisplay]);  
  
  // 2.Ciffer   VÃ¦rdien der er gemt i x1 peger pÃ¥ et bit-mÃ¸nster i: dec_digits
  numberToDisplay = x1;
  shiftOut(dataPin, clockPin, MSBFIRST, dec_digits[numberToDisplay]); 
 
  // 1.Ciffer   VÃ¦rdien der er gemt i x0 peger pÃ¥ et bit-mÃ¸nster i: dec_digits 
  numberToDisplay = x0;
  shiftOut(dataPin, clockPin, MSBFIRST, dec_digits[numberToDisplay]);
  
  // TilfÃ¸j lille c nÃ¥r temperatur vises:
//if (Disp_Step == 5) shiftOut(dataPin, clockPin, MSBFIRST, 0b01011000); // Skriver: c lavtstillet
//if (Disp_Step == 6) shiftOut(dataPin, clockPin, MSBFIRST, 0b01011000); // Skriver: c lavtstillet
  if (Disp_Step == 5) shiftOut(dataPin, clockPin, MSBFIRST, 0b01100001); // Skriver: c hÃ¸jtstillet
  if (Disp_Step == 6) shiftOut(dataPin, clockPin, MSBFIRST, 0b01100001); // Skriver: c hÃ¸jtstillet
 
// Slut pÃ¥ seriel udskrift til 7-segment LED.
  digitalWrite(latchPin, HIGH);                // OverfÃ¸r data til outputs !
  digitalWrite(latchPin, LOW);                 // 

//--------------------------------- Afslutning pÃ¥ display-cyklus -------------------------------

// analogWrite(lightPWM, analogRead(A1)/4);    // Indstil lysstyrken for 7-segm. LED

// Generer blink pÃ¥ colon LED's
  delay(500);
  digitalWrite(colon,LOW);                     // Colon blink.  1Hz firkant-impuls pÃ¥ colon-LED
  delay(500);
  
// GÃ¸r klar til nÃ¦ste udlÃ¦sning pÃ¥ LCD:
  lcd.setCursor(0, 0);                         // SÃ¦t markÃ¸r positionen:
  lcd.print("          ");                     // Ryd dato og Ã¥rstal omrÃ¥det
  
  lcd.setCursor(0, 1);                         // SÃ¦t markÃ¸r positionen:
  lcd.print("        ");                       // Ryd klokkeslet omrÃ¥det
  
  lcd.setCursor(11, 1);                        // SÃ¦t markÃ¸r positionen:
  lcd.print("     ");                          // Ryd temperatur omrÃ¥det
  
}                                              // Tilbage til loop


