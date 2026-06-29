const int enPin     = 8;

const int stepXPin  = 2;
const int dirXPin   = 5;
const int stepYPin  = 3;
const int dirYPin   = 6;
// const int stepZPin  = 4;
// const int dirZPin   = 7;
// const int stepAPin  = 12;
// const int dirAPin   = 13;
// const int limXPin = 9;
// const int limYPin = 10;
// const int limZPin = 11;
// const int limAPin = A3;

const unsigned long steps_per_mm = 99;
unsigned int pulseWidthMicros   = 50;   // µs HIGH time
unsigned int microsBtwnSteps    = 350;  // µs LOW time

void initMotors() {
  pinMode(enPin, OUTPUT);
  digitalWrite(enPin, HIGH);

  pinMode(stepXPin, OUTPUT);
  pinMode(dirXPin, OUTPUT);
  pinMode(stepYPin, OUTPUT);
  pinMode(dirYPin, OUTPUT);

  digitalWrite(stepXPin, LOW);
  digitalWrite(stepYPin, LOW);
  digitalWrite(stepXPin, LOW);
  digitalWrite(stepYPin, LOW);
}

void setEnable(bool state){
  if (state) digitalWrite(enPin, LOW);
  else digitalWrite(enPin, HIGH);
}

void drawLine(float dx, float dy) {
  setEnable(true);

  // Serial.print("Drawing a line dx=");
  // Serial.print(dx);
  // Serial.print(" dy=");
  // Serial.println(dy);

  int x_steps = abs((int)round(dx * steps_per_mm));
  x_steps = max(1, x_steps);
  int y_steps = abs((int)round(dy * steps_per_mm));

  float slope = (float)y_steps / (float)x_steps;
  if (dy < 0) slope = -slope;

  // Serial.print("Xsteps=");
  // Serial.println(x_steps);
  // Serial.print("Ysteps=");
  // Serial.println(y_steps);

  if (dx < 0) digitalWrite(dirXPin, LOW);
  else digitalWrite(dirXPin, HIGH);

  int sgn = 1;
  if (dy  < 0){
    digitalWrite(dirYPin, LOW);
    sgn = -1;
  }
  else digitalWrite(dirYPin, HIGH);

  Serial.print("slope=");
  Serial.println(slope);

  float excess = 0.0f; // unit is steps
  for (unsigned long i = 0; i < x_steps; i++) {
    // Serial.print("excess=");
    // Serial.println(excess);

    // Step diagonal if this is most approximately correct
    if (abs(slope-excess) > 0.5){
      stepXY();
      excess += sgn-slope;
    }
    // Step horizontal otherwise
    else{
       stepX();
       excess -= slope;
    }

    // compensate any missing y steps
    while (sgn*excess < -0.5){
      stepY();
      excess += sgn;
    }
  }
  setEnable(false);
}


void stepX() {
  // Serial.println("StepX");
  digitalWrite(stepXPin, HIGH);
  delayMicroseconds(pulseWidthMicros);
  digitalWrite(stepXPin, LOW);
  delayMicroseconds(microsBtwnSteps);
}

void stepY() {
  // Serial.println("StepY");
  digitalWrite(stepYPin, HIGH);
  delayMicroseconds(pulseWidthMicros);
  digitalWrite(stepYPin, LOW);
  delayMicroseconds(microsBtwnSteps);
}

void stepXY() {
  // Serial.println("StepXY");
  digitalWrite(stepXPin, HIGH);
  digitalWrite(stepYPin, HIGH);
  delayMicroseconds(pulseWidthMicros);
  digitalWrite(stepXPin, LOW);
  digitalWrite(stepYPin, LOW);
  delayMicroseconds(microsBtwnSteps);
}

/*

void setDir(const char motors[], int listLength, int state) {
  for (int i = 0; i < listLength; i++) {
    switch (motors[i]) {
      case 'X': digitalWrite(dirXPin, state); break;
      case 'Y': digitalWrite(dirYPin, state); break;
      case 'Z': digitalWrite(dirZPin, state); break;
      case 'A': digitalWrite(dirAPin, state); break;
    }
  }
}

void setStep(const char motors[], int listLength, int state) {
  for (int i = 0; i < listLength; i++) {
    switch (motors[i]) {
      case 'X': digitalWrite(stepXPin, state); break;
      case 'Y': digitalWrite(stepYPin, state); break;
      case 'Z': digitalWrite(stepZPin, state); break;
      case 'A': digitalWrite(stepAPin, state); break;
    }
  }
}

void runMotors(int mm, int dir, const char motors[], int listLength) {
  setDir(motors, listLength, dir);
  unsigned long totalSteps = (unsigned long)mm * steps_per_mm;
  for (unsigned long i = 0; i < totalSteps; i++) {
    setStep(motors, listLength, HIGH);
    delayMicroseconds(pulseWidthMicros);
    setStep(motors, listLength, LOW);
    delayMicroseconds(microsBtwnSteps);

    if (dir==HIGH){ // Watch for limits if dispensing
      bool xHit = (digitalRead(limXPin) == LOW);
      bool yHit = (digitalRead(limYPin) == LOW);
      bool zHit = (digitalRead(limZPin) == LOW);
      bool aHit = (digitalRead(limAPin) == LOW);

      if (xHit || yHit || zHit || aHit) {
        return;
      }
    }
  }
}

*/

// char motorsToRun[] = {'X','Y'};
// runMotors(10, HIGH, motorsToRun, 2);
