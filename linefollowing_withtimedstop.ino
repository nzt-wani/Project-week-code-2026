v#include <LiquidCrystal.h>
const int L=12,R=13,ENA=3,ENB=11,IN1=A1,IN2=A2,IN3=A3,IN4=A4;
const int distanceread = 2;
const int rs = 8, en = 9 , d4 = 4 , d5 = 5 , d6 = 6, d7 = 7;
int lastSide = 0;
const unsigned long END_LINE_CONFIRM_MS = 80;
unsigned long bothOnSince = 0;
bool timingBothOn = false;
bool stoppedAtEnd = false;
unsigned long time=0;
volatile long pulsecount = 0;
const float diameter = 3.0;
const int encoderbreaks = 20;
const long STOP_PULSES =
  (long)(245 * encoderbreaks / (PI * diameter) + 0.5);
float distancecm = 0.0;
bool distancePauseDone = false;
volatile unsigned long secondPulseCount = 0;
volatile bool lastA5State = false;

ISR(PCINT1_vect) {
  bool current = (PINC & _BV(PC5)) != 0;

  // Count rising edges, like the encoder on pin 2.
  if (current && !lastA5State) {
    secondPulseCount++;
  }
  lastA5State = current;
}
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

void motors(int left,int right){
  left = -left;
  right = -right;
  digitalWrite(IN1,left>=0); digitalWrite(IN2,left<0);
  digitalWrite(IN3,right>=0); digitalWrite(IN4,right<0);
  analogWrite(ENA,constrain(abs(left),0,255));
  analogWrite(ENB,constrain(abs(right),0,255));
}

void brakeMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 255);
  analogWrite(ENB, 255);
}

void setup(){
  pinMode(A5, INPUT_PULLUP);  // use INPUT instead if your encoder drives the signal HIGH and LOW

  lastA5State = (PINC & _BV(PC5)) != 0;
  PCIFR |= _BV(PCIF1);        // clear any pending interrupt
  PCMSK1 |= _BV(PCINT13);     // enable pin-change interrupt for A5
  PCICR |= _BV(PCIE1);        // enable the A0–A5 pin-change interrupt group
  pinMode(L,INPUT);pinMode(R,INPUT);
  pinMode(ENA,OUTPUT);pinMode(ENB,OUTPUT);
  pinMode(IN1,OUTPUT);pinMode(IN2,OUTPUT);pinMode(IN3,OUTPUT);pinMode(IN4,OUTPUT);
  pinMode(distanceread, INPUT_PULLUP);

  lcd.begin(16, 2);

  //clear the lcd
  lcd.clear();

  //count pulses whenever the IR beam breaks in the encoder pin
  attachInterrupt(digitalPinToInterrupt(distanceread), count, RISING);

  delay(100);

  noInterrupts();
  secondPulseCount = 0;
  pulsecount = 0;
  interrupts();

  time = millis();
}
void loop() 
{
  bool left  = digitalRead(L) == LOW;
  bool right = digitalRead(R) == LOW;

  if (stoppedAtEnd) {
    brakeMotors();
    return;
  }

  if (left && right) {
    if (!timingBothOn) {
      bothOnSince = millis();
      timingBothOn = true;
    }

    if (millis() - bothOnSince >= END_LINE_CONFIRM_MS) {
      stoppedAtEnd = true;
      motors(0, 0);
      return;
    }

    if (lastSide == 1)      motors(250, -250);
    else if (lastSide == 2) motors(-250, 250);
    else                    motors(0, 0);
  } else {
    timingBothOn = false;

    if (!left && !right) {
      motors(93, 98);
    } else if (left) {
      lastSide = 1;
      motors(255, -255);
    } else {
      lastSide = 2;
      motors(-255, 255);
    }
  }

  //aight while that's running we gotta calculate the distance n stuff
  noInterrupts();
  unsigned long pulses1 = pulsecount;
  unsigned long pulses2 = secondPulseCount;
  interrupts();

  float distance1 = pulses1 * (PI * diameter) / encoderbreaks;
  float distance2 = pulses2 * (PI * diameter) / encoderbreaks;
  distancecm = (distance1 + distance2) / 2.0;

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
  if (distancecm >= 245.0 && !distancePauseDone) {
    motors(0, 0);

    unsigned long pauseStarted = millis();
    while (millis() - pauseStarted < 3000) {
      float seconds = (millis() - time) / 1000.0;

      lcd.setCursor(0, 0);
      lcd.print("T:  ");
      lcd.print(seconds, 1);
      lcd.print(" s    ");  // clears leftover characters

      delay(200); // refresh the display about 5 times per second
    }

    distancePauseDone = true;
  }
}

//every time encoder slot passes, add one to slot count yeah, and definition of the function count :/
void count()
{
  pulsecount++;
}
