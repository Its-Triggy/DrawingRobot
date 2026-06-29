#include <Keypad.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define PI 3.14159265

const int ROW_NUM = 4;
const int COLUMN_NUM = 4; 

char keys[ROW_NUM][COLUMN_NUM] = {
  {'1','2','3', 'T'}, // 1, 2, 3, toggle
  {'4','5','6', 'L'}, // 4, 5, 6, line
  {'7','8','9', 'C'}, // 7, 8, 9, circle
  {'X','0','<', '>'}  // ESC, 0, del, Enter
};

byte pin_rows[ROW_NUM] = {A3, A0, A1, A2};
byte pin_column[COLUMN_NUM] = {10, 9, 12, 13};

Keypad keypad = Keypad( makeKeymap(keys), pin_rows, pin_column, ROW_NUM, COLUMN_NUM );

LiquidCrystal_I2C lcd(0x27, 20, 4);

bool iso = true; 
const char* ending = "ISO";
char key;

const int limZPin = 11;

void setup()
{
  Serial.begin(115200);
  initMotors();
  
  lcd.init();
  lcd.backlight();
  UI_home();

  pinMode(limZPin, INPUT_PULLUP);

  delay(1000);
  Serial.println("READY");
  // drawCircle(10);
}

void loop()
{
  key = keypad.getKey();

  if (key){
    Serial.println(key);
    switch (key){
      case 'L':
        UI_line();
        break;
      case 'C':
        UI_circle();
        break;
      case 'T':
        if (iso){
          iso = false;
          ending = "OBL";
        }
        else{
          iso = true;
          ending = "ISO";
        }
        break;
      case '0':
        Serial.print("REQUESTIMAGE0");
        waitForPic(300000); // 5 min
        listenForInputs();
      case '1':
        Serial.print("REQUESTIMAGE1");
        listenForInputs();
        break;
      case '2':
        // Serial.print("REQUESTIMAGE2");
        // listenForInputs();
        for (int i=0; i<100; i++){
          drawLine(0,20);
          drawLine(0,-20);
        }
        break;
      case '3':
        Serial.print("REQUESTIMAGE3");
        listenForInputs();
        break;
      default:
        break;
    }

    UI_home();
  }

  if (digitalRead(limZPin)==LOW){
    Serial.println("TRIGGER");

    // for (int i=0; i <10000; i++){
    //   Serial.println(i);
    //   stepX();
    // }
    
    // drawCircle(10);
    
    drawLine(0, -100);

    setEnable(false);
  }
  delay(30);
}

bool waitForPic(unsigned long timeout_ms) {
  const char target[] = "GOTPIC";
  uint8_t idx = 0;
  unsigned long start = millis();
  uint16_t remaining_sec = timeout_ms / 1000;

  UI_waiting4pic(timeout_ms/1000);
  while (true) {
    if (timeout_ms && (millis() - start > timeout_ms)) return false;
    if ((timeout_ms - (millis()-start))/1000 < remaining_sec){
      remaining_sec = (timeout_ms - (millis()-start))/1000;
      UI_waiting4pic_update(remaining_sec);
    }

    while (Serial.available()) {
      char c = Serial.read();

      if (c == target[idx]) {
        idx++;
        if (idx == sizeof(target) - 1) {
          return true;  // full match
        }
      } else {
        idx = (c == target[0]) ? 1 : 0;  // restart match smartly
      }
    }
  }
}

void listenForInputs() {
  const unsigned long TIMEOUT = 5000;
  unsigned long last = millis();

  UI_listening();

  char buf[32];
  uint8_t idx = 0;
  bool started = false;
  bool haveDx = false;
  bool haveTotal = false;
  float dx = 0;
  uint32_t total = 0;
  uint32_t progress_raw = 0;
  uint8_t progress_bar = 0;

  while (true) {
    if (millis() - last > TIMEOUT){
      UI_timeout();
      Serial.println("Timeout");
      delay(2000);
      return;
    }

    while (Serial.available()) {
      char c = Serial.read();
      last = millis();

      if (c == '\r') continue;

      if (c == '\n') {
        buf[idx] = '\0';
        idx = 0;

        if (!started) {
          if (strcmp(buf, "START") == 0) {
            started = true;
            Serial.println("Got START");
            Serial.println("ACK");
          }
        } else {
          if (strcmp(buf, "END") == 0) {
            Serial.println("Got END");
            Serial.println("ACK");
            return;
          }

          float val = atof(buf);
          if (!haveTotal) {
            total = val;
            haveTotal = true;
            Serial.println("Got total");
          }
          else if (!haveDx) {
            dx = val;
            haveDx = true;
          } else {

            Serial.print("dx, dy: ");
            Serial.print(dx);
            Serial.print(", ");
            Serial.println(val);

            drawLine(dx, val);
            haveDx = false;

            progress_raw++;
            if (100*progress_raw / total > progress_bar){
              progress_bar++;
              UI_listening_update(progress_bar);
            }
            
          }
          Serial.println("ACK");
        }
      } else {
        if (idx < sizeof(buf) - 1) buf[idx++] = c;
      }
    }
  }
}

void UI_clear(){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("                 ");
  lcd.print(ending);
}

void UI_home(){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("START");
  lcd.print("            ");
  lcd.print(ending);
}

void UI_listening(){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Receiving data...");
  lcd.setCursor(0,2);
  lcd.print("0%");
  lcd.setCursor(0,3);
  lcd.print(">");
}

void UI_listening_update(uint8_t progress_pct){
  lcd.setCursor(0,2);
  lcd.print((int)progress_pct);
  lcd.print("%");
  lcd.setCursor(0,3);
  for (uint8_t i=0; i<progress_pct/5; i++) 
    lcd.print("\xff");
  if ((progress_pct/5) < 20)
    lcd.print(">");
}

void UI_waiting4pic(uint16_t sec){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Waiting for photo...");
  lcd.setCursor(0,2);
  lcd.print((int)sec);
}

void UI_waiting4pic_update(uint16_t sec){
  lcd.setCursor(0,2);
  lcd.print("                    ");
  lcd.setCursor(0,2);
  lcd.print((int)sec);
}

void UI_timeout(){
  lcd.clear();
  lcd.setCursor(0,1);
  lcd.print("Error rcving data.");
}

void UI_line(){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("LINE             ");
  lcd.print(ending);
  lcd.setCursor(0,1);
  lcd.print("Direction?");

  char key = 'Q';

  while ((key!='1') && (key!='2') && (key!='3') && (key!='4') && (key!='6') && (key!='7') && (key!='8') && (key!='9') && (key!='X')){
    delay(30);
    key = keypad.getKey();
  }

  int dir = 0;

  Serial.println(key);
  switch (key){
    case '1':
      lcd.setCursor(0,1);
      lcd.print("Direction: NW");
      dir = 1;
      break;
    case '2':
      lcd.setCursor(0,1);
      lcd.print("Direction: N");
      dir = 2;
      break;
    case '3':
      lcd.setCursor(0,1);
      lcd.print("Direction: NE");
      dir = 3;
      break;
    case '4':
      lcd.setCursor(0,1);
      lcd.print("Direction: E");
      dir = 4;
      break;
    case '6':
      lcd.setCursor(0,1);
      lcd.print("Direction: W");
      dir = 6;
      break;
    case '7':
      lcd.setCursor(0,1);
      lcd.print("Direction: SE");
      dir = 7;
      break;
    case '8':
      lcd.setCursor(0,1);
      lcd.print("Direction: S");
      dir = 8;
      break;
    case '9':
      lcd.setCursor(0,1);
      lcd.print("Direction: SW");
      dir = 9;
      break;
    case 'X':
      UI_home();
      return;
      break;
    default:
      UI_home();
      return;
      break;
  }

  lcd.setCursor(0,2);
  lcd.print("Distance mm: ");

  key = 'Q';
  int dist = 0;
  int pos = 13;

  while ((key!='X') && (key!='>')){
    key = 'Q';
    while ((key!='0') && (key!='1') && (key!='2') && (key!='3') && (key!='4') && (key!='5') && (key!='6') && (key!='7') && (key!='8') && (key!='9') && (key!='X') && (key!='<') && (key!='>')){
      delay(30);
      key = keypad.getKey();
    }

    if ((key!='X') && (key!='<') && (key!='>')){
      dist *= 10; // Shift decimal place
      dist += (int)key - 48; // Convert ascii character to corresponding int
      lcd.setCursor(pos, 2);
      lcd.print(key);
      pos ++;
    }
    else if ((key=='<') && (pos>13)){
      pos--;
      lcd.setCursor(pos,2);
      lcd.print(" ");
      lcd.setCursor(pos,2);
      dist /= 10;
    }
    else if (key=='X'){
      UI_home();
      return;
    }

    Serial.print("Direction: ");
    Serial.print(dir);
    Serial.print("   Distance: ");
    Serial.println(dist);

  }

  if (dist<=0 || dist>=300){
    Serial.print("Invalid distance.");
    UI_home();
    return;
  }

  UI_clear();
  lcd.setCursor(0,0);
  lcd.print("Drawing...");

  float deg = 0;
  switch (dir){
    case 1: 
      if (iso) deg = 150;
      else deg = 153;
      break;
    case 2:
      deg = 90;
      break;
    case 3:
      if (iso) deg = 30;
      else deg = 45;
      break;
    case 4:
      deg = 180;
      break;
    case 6:
      deg = 0;
      break;
    case 7:
      if (iso) deg = 210;
      else deg = 225;
      break;
    case 8:
      deg = 270;
      break;
    case 9:
      if (iso) deg = 330;
      else deg = 315;
      break;
    default: // Should never occur
      Serial.println("Default switch case should not occur");
      UI_home();
      return;
      break;
  }

  float rads = (float)deg * PI / 180;
  float dx = dist * cos(rads);
  float dy = dist * sin(rads);

  drawLine(dx, dy);

}

void UI_circle(){
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("CIRCLE           ");
  lcd.print(ending);
  lcd.setCursor(0,1);
  lcd.print("Radius mm: ");

  key = 'Q';
  int radius = 0;
  int pos = 11;

  while ((key!='X') && (key!='>')){
    key = 'Q';
    while ((key!='0') && (key!='1') && (key!='2') && (key!='3') && (key!='4') && (key!='5') && (key!='6') && (key!='7') && (key!='8') && (key!='9') && (key!='X') && (key!='<') && (key!='>')){
      delay(30);
      key = keypad.getKey();
    }

    if ((key!='X') && (key!='<') && (key!='>')){
      radius *= 10; // Shift decimal place
      radius += (int)key - 48; // Convert ascii character to corresponding int
      lcd.setCursor(pos, 2);
      lcd.print(key);
      pos ++;
    }
    else if ((key=='<') && (pos>13)){
      pos--;
      lcd.setCursor(pos,2);
      lcd.print(" ");
      lcd.setCursor(pos,2);
      radius /= 10;
    }
    else if (key=='X'){
      UI_home();
      return;
    }

    Serial.print("Radius: ");
    Serial.print(radius);

  }

  if (radius<=0 || radius>=100){
    Serial.print("Invalid radius.");
    UI_home();
    return;
  }

  UI_clear();
  lcd.setCursor(0,0);
  lcd.print("Drawing...");

  drawCircle(radius);

}

void drawCircle(float r_mm){
  // drawLine(r_mm,0); // Move to edge of circle

  float prev_x = r_mm;
  float prev_y = 0;

  float step = radians(5);
  for (float theta = 0; theta <= 2*PI; theta += step) {
    float x = r_mm * cos(theta);
    float y = r_mm * sin(theta);

    float dx = x - prev_x;
    float dy = y - prev_y;

    drawLine(dx, dy);

    prev_x = x;
    prev_y = y;
  }
}

void drawEllipse(float rx, float ry, float angle) {
    // First point (theta = 0)
    float prev_x = rx * cos(angle);
    float prev_y = rx * sin(angle);

    // Move to starting point
    drawLine(prev_x, prev_y);

    float step = radians(5);
    for (float theta = 0; theta <= 2*PI + step; theta+=step) {
        float ex = rx * cos(theta);
        float ey = ry * sin(theta);

        float x = ex * cos(angle) - ey * sin(angle);
        float y = ex * sin(angle) + ey * cos(angle);

        // Move by the difference
        float dx = x - prev_x;
        float dy = y - prev_y;

        drawLine(dx, dy);

        prev_x = x;
        prev_y = y;
    }

    // Return to center
    drawLine(-prev_x, -prev_y);
}


