#include <LiquidCrystal.h>
const int rs = 8, en = 9 , d4 = 4 , d5 = 5 , d6 = 6, d7 = 7;
const int in1= A1;
const int in2= A2;
const int in3= A3;
const int in4= A4;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);
void setup() {
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
  lcd.clear();
  lcd.begin(16, 2);
  lcd.setCursor(0,0);
  lcd.print("Time elapsed:");
}

void loop() {
  lcd.setCursor(0, 1);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
  for(int i=1; i<11; i++) {
     lcd.setCursor(0,0);
     lcd.print("Time elapsed:");
     lcd.setCursor(0,1);
     lcd.print(i);     
     delay(1000);
     lcd.clear();
  }
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("All done");
  while(true);
}

