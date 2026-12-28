#include <LiquidCrystal.h>

//defining all the pins
const int rs = 8, en = 9 , d4 = 4 , d5 = 5 , d6 = 6, d7 = 7;

const int in1= A1;
const int in2= A2;
const int in3= A3;
const int in4= A4;
const int enA= 3;
const int enB= 11;

const int left= 12;
const int right= 13;

const int distanceread = 2;

unsigned long time=0;

//remembers which sensor saw the line last: 0 = none, 1 = right, 2 = left
int lastSide = 0;

//variables to calculate distance
//volatile is used here bcs it's going to change and usually arduino assumes that its constant if it's outside void loop()
volatile long pulsecount = 0;
const float diameter = 6.5;
const int encoderbreaks = 20;
float distancecm = 0.0;

// set lcd pins
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

void setup() {
  //sensor stuff here gotta set if is input or output
  pinMode(left, INPUT);
  pinMode(right, INPUT);

  //for distance tracking
  pinMode(distanceread, INPUT_PULLUP);

  //all the motor pins, enA and enB used to control speed
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  pinMode(enA, OUTPUT);
  pinMode(enB, OUTPUT);

  //turn off all the motors
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
  analogWrite(enA, 0);
  analogWrite(enB, 0);

  //turn on the lcd (begin must come before clear)
  lcd.begin(16, 2);

  //clear the lcd
  lcd.clear();

  //count pulses whenever the IR beam breaks in the encoder pin
  attachInterrupt(digitalPinToInterrupt(distanceread), count, RISING);

  delay(100);

  noInterrupts();
  pulsecount = 0;
  interrupts();

  time = millis();
}

void loop() {
  //read the status of the sensor whether off or on and simplify the if-else-if-else loop
  int leftstatus = digitalRead(left);
  int rightstatus = digitalRead(right);

  //confirm the reading: it must stay the same for 3 checks (~24 ms)
  //joins in the cardboard pass by quickly, the real black line doesn't
  //still reacts to joins -> increase 3 to 4 or 5 / misses real corners -> decrease
  for (int i = 0; i < 3; i++)
  {
    delay(8);
    if (digitalRead(left) != leftstatus || digitalRead(right) != rightstatus)
    {
      return;   //reading changed -> it was a join/edge, ignore it and keep doing the last move
    }
  }

  //now the if-else-if-else loop here to decide what to do with the sensor read values

  //if no line is detected, then it just moves forward
  if (leftstatus == HIGH && rightstatus == HIGH)
  {
    analogWrite(enA, 120);   //slower so sensors catch the corner
    analogWrite(enB, 100);
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
    digitalWrite(in3, LOW);
    digitalWrite(in4, HIGH);
  }

  //if line is detected on the right we turn left
  //(if the car steers AWAY from the line, swap the motor lines of this block with the next block)
  else if (leftstatus == HIGH && rightstatus == LOW)
  {
    lastSide = 1;

    //step 1: GENTLE correction - left side stops, right side keeps going forward
    analogWrite(enA, 150);
    analogWrite(enB, 150);
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
    digitalWrite(in3, LOW);
    digitalWrite(in4, HIGH);

    unsigned long t0 = millis();
    while (digitalRead(right) == LOW && millis() - t0 < 200) { }

    //step 2: still on the line after 200 ms -> it's a sharp (90 degree) corner -> brake and pivot
    if (digitalRead(right) == LOW)
    {
      digitalWrite(in1, LOW);
      digitalWrite(in2, LOW);
      digitalWrite(in3, LOW);
      digitalWrite(in4, LOW);
      delay(40);

      analogWrite(enA, 170);   //max is 255
      analogWrite(enB, 150);
      digitalWrite(in1, HIGH);
      digitalWrite(in2, LOW);
      digitalWrite(in3, LOW);
      digitalWrite(in4, HIGH);

      t0 = millis();
      while (digitalRead(right) == LOW && millis() - t0 < 1500) { }

      //finish the corner: turns too little -> increase / turns too far -> decrease
      delay(100);
    }
  }

  //if line is detected on the left we turn right
  else if (leftstatus == LOW && rightstatus == HIGH)
  {
    lastSide = 2;

    //step 1: GENTLE correction - right side stops, left side keeps going forward
    analogWrite(enA, 150);
    analogWrite(enB, 150);
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
    digitalWrite(in3, LOW);
    digitalWrite(in4, LOW);

    unsigned long t0 = millis();
    while (digitalRead(left) == LOW && millis() - t0 < 200) { }

    //step 2: still on the line after 200 ms -> sharp corner -> brake and pivot
    if (digitalRead(left) == LOW)
    {
      digitalWrite(in1, LOW);
      digitalWrite(in2, LOW);
      digitalWrite(in3, LOW);
      digitalWrite(in4, LOW);
      delay(40);

      analogWrite(enA, 170);
      analogWrite(enB, 150);
      digitalWrite(in1, LOW);
      digitalWrite(in2, HIGH);
      digitalWrite(in3, HIGH);
      digitalWrite(in4, LOW);

      t0 = millis();
      while (digitalRead(left) == LOW && millis() - t0 < 1500) { }

      delay(100);
    }
  }

  //both sensors on the line (junction / wide line) -> go forward slowly to cross it
  //(no stopping = no getting stuck, no turning = no spinning)
  else
  {
    analogWrite(enA, 120);   //slower so sensors catch the corner
    analogWrite(enB, 100);
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
    digitalWrite(in3, LOW);
    digitalWrite(in4, HIGH);
  }

  //aight while that's running we gotta calculate the distance n stuff
  noInterrupts();
  long pulses = pulsecount;
  interrupts();
  distancecm = (pulses * (PI * diameter)) / encoderbreaks;

  //update the lcd lol
  //static remembers the value of last loop
  static unsigned long lastLCDUpdateTime = 0;

  //time to update is 200 milliseconds so every 200 milliseconds it checks the value of distance and updates it
  if(millis() - lastLCDUpdateTime > 200)
  {
    lastLCDUpdateTime = millis();

    float seconds = (millis() - time) / 1000.0;
    //start printing at coordinates on lcd: (0,0)
    lcd.setCursor(0,0);
    lcd.print("T:  ");
    lcd.print(seconds, 1);
    lcd.print(" s   ");
    //move cursor down and next printed characters is below 'Time'
    lcd.setCursor(0, 1);
    //the '1' is for decimal place :/
    lcd.print("D:");
    lcd.print(distancecm, 1);
    lcd.print(" cm    ");
  }
}

//every time encoder slot passes, add one to slot count yeah, and definition of the function count :/
void count()
{
  pulsecount++;
}
