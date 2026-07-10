#include <Wire.h> 

#include <LiquidCrystal_I2C.h> 

  

LiquidCrystal_I2C lcdQuiz(0x20, 16, 2); 

  

const int pResistor = A3;  

const int threshold = 200; // You may need to tune this for "Darkness" 

const int potPin = A0;       

  

const int btnTrue  = 3; 

const int btnFalse = 2; 

const int ledRight = 13; 

const int ledWrong = 12; 

const int buzzer   = 10; 

  

const int joyX = A1; 

const int joyY = A2; 

  

// 7-segment pins 

const int segE = 9; 

const int segD = 11; 

const int segC = 4; 

const int segF = 5; 

const int segG = 6; 

const int segA = 7; 

const int segB = 8; 

  

int score = 0; 

unsigned long startTime;     

int timeLimit = 0;           

bool timerActive = false;    

  

struct Flashcard { 

  String question; 

  bool correctAnswer; 

  bool isMastered; 

}; 

  

Flashcard deck[] = { 

  {"V = I * R?", true, false}, 

  {"KVL = Nodes?", false, false}, 

  {"C blocks DC?", true, false}, 

  {"P = V * I?", true, false}, 

  {"L resists di/dt?", true, false}, 

  {"Ideal Amm: 0R?", true, false}, 

  {"Ideal Voltm: 0R?", false, false}, 

  {"Unit of Cap: F?", true, false}, 

  {"Node = 1 path?", false, false}, 

  {"Si Diode: 0.7V?", true, false} 

}; 

  

const int totalCards = 10; 

int currentCard = 0; 

int mode = 1; 

  

void setup() { 

  lcdQuiz.init(); 

  lcdQuiz.backlight(); 

  lcdQuiz.clear(); 

  

  pinMode(pResistor, INPUT); 

  pinMode(potPin, INPUT);  

  pinMode(btnTrue, INPUT_PULLUP); 

  pinMode(btnFalse, INPUT_PULLUP); 

  pinMode(ledRight, OUTPUT); 

  pinMode(ledWrong, OUTPUT); 

  pinMode(buzzer, OUTPUT); 

  

  pinMode(segA, OUTPUT); 

  pinMode(segB, OUTPUT); 

  pinMode(segC, OUTPUT); 

  pinMode(segD, OUTPUT); 

  pinMode(segE, OUTPUT); 

  pinMode(segF, OUTPUT); 

  pinMode(segG, OUTPUT); 

  

  score = 0; 

  clearSegments(); 

  displayDigit(score); 

  

  tone(buzzer, 1000, 150); 

  

  selectMode(); 

  showQuestion(); 

} 

  

void loop() { 

  // --- UPDATED: Photoresistor "Night Mode" Logic --- 

  int lightValue = analogRead(pResistor); 

  if (lightValue < threshold) { 

    lcdQuiz.backlight();   // Turn ON when it's dark 

  } else { 

    lcdQuiz.noBacklight(); // Turn OFF when it's light 

  } 

  

  // --- Timer Logic (Only for Order Mode) --- 

  if (mode == 1 && timerActive) { 

    unsigned long elapsed = (millis() - startTime) / 1000; 

    int remaining = timeLimit - elapsed; 

  

    if (remaining <= 0) { 

      gameOver(); 

    } else { 

      lcdQuiz.setCursor(13, 1); 

      if(remaining < 10) lcdQuiz.print(" ");  

      lcdQuiz.print(remaining); 

      lcdQuiz.print("s"); 

    } 

  } 

  

  if (allMastered()) { 

    lcdQuiz.clear(); 

    lcdQuiz.setCursor(0, 0); 

    lcdQuiz.print("100% MASTERED!"); 

    lcdQuiz.setCursor(0, 1); 

    lcdQuiz.print("Score:"); 

    lcdQuiz.print(score); 

    playVictorySong(); 

    while (1); 

  } 

  

  if (mode == 2) { 

    handleJoystickBrowse(); 

  } 

  

  if (digitalRead(btnTrue) == LOW) { 

    checkAnswer(true); 

    while (digitalRead(btnTrue) == LOW) { delay(10); } 

    delay(150); 

  } 

  

  if (digitalRead(btnFalse) == LOW) { 

    checkAnswer(false); 

    while (digitalRead(btnFalse) == LOW) { delay(10); } 

    delay(150); 

  } 

} 

  

void selectMode() { 

  lcdQuiz.clear(); 

  lcdQuiz.setCursor(0, 0); 

  lcdQuiz.print("T=Order Mode"); 

  lcdQuiz.setCursor(0, 1); 

  lcdQuiz.print("F=Joy Mode"); 

  

  while (true) { 

    // UPDATED: Backlight control during mode selection 

    int lightValue = analogRead(pResistor); 

    if (lightValue < threshold) lcdQuiz.backlight(); else lcdQuiz.noBacklight(); 

  

    if (digitalRead(btnTrue) == LOW) { 

      mode = 1; 

      while (digitalRead(btnTrue) == LOW) { delay(10); } 

       

      lcdQuiz.clear(); 

      while (digitalRead(btnTrue) == HIGH) { 

        int potVal = analogRead(potPin); 

        timeLimit = map(potVal, 0, 1023, 0, 60); 

         

        // Ensure backlight works here too 

        int lv = analogRead(pResistor); 

        if (lv < threshold) lcdQuiz.backlight(); else lcdQuiz.noBacklight(); 

  

        lcdQuiz.setCursor(0, 0); 

        lcdQuiz.print("Set Time: "); 

        lcdQuiz.print(timeLimit); 

        lcdQuiz.print("s  ");  

        lcdQuiz.setCursor(0, 1); 

        lcdQuiz.print("Press T to GO!"); 

        delay(50); 

      } 

       

      while (digitalRead(btnTrue) == LOW) { delay(10); }  

      startTime = millis(); 

      timerActive = true; 

      return; 

    } 

  

    if (digitalRead(btnFalse) == LOW) { 

      mode = 2; 

      timerActive = false;  

      while (digitalRead(btnFalse) == LOW) { delay(10); } 

      lcdQuiz.clear(); 

      lcdQuiz.print("JOYSTICK MODE"); 

      delay(1000); 

      return; 

    } 

  } 

} 

  

// ... [The rest of the functions (gameOver, showQuestion, etc.) remain the same] ... 

  

void gameOver() { 

  lcdQuiz.clear(); 

  lcdQuiz.setCursor(0, 0); 

  lcdQuiz.print("TIME IS UP!"); 

  lcdQuiz.setCursor(0, 1); 

  lcdQuiz.print("GAME OVER"); 

  tone(buzzer, 300); 

  delay(2000); 

  noTone(buzzer); 

  while(1);  

} 

  

void showQuestion() { 

  lcdQuiz.clear(); 

  lcdQuiz.setCursor(0, 0); 

  lcdQuiz.print(deck[currentCard].question); 

  

  lcdQuiz.setCursor(0, 1); 

  if (mode == 1) { 

    lcdQuiz.print("Order T/F"); 

  } else { 

    lcdQuiz.print("Joy L/R T/F"); 

  } 

} 

  

void checkAnswer(bool userGuess) { 

  if (userGuess == deck[currentCard].correctAnswer) { 

    digitalWrite(ledRight, HIGH); 

    tone(buzzer, 1500, 100); 

    lcdQuiz.clear(); 

    lcdQuiz.setCursor(0, 0); 

    lcdQuiz.print("Correct!"); 

    deck[currentCard].isMastered = true; 

    score++; 

    if (score > 9) score = 0; 

    displayDigit(score); 

    delay(700); 

    digitalWrite(ledRight, LOW); 

    if (allMastered()) return; 

    if (mode == 1) currentCard = findNextUnmastered(currentCard + 1); 

    showQuestion(); 

  } else { 

    digitalWrite(ledWrong, HIGH); 

    tone(buzzer, 250, 250); 

    lcdQuiz.clear(); 

    lcdQuiz.setCursor(0, 0); 

    lcdQuiz.print("Wrong!"); 

    delay(700); 

    digitalWrite(ledWrong, LOW); 

    if (mode == 1) currentCard = findNextUnmastered(currentCard + 1); 

    showQuestion(); 

  } 

} 

  

void handleJoystickBrowse() { 

  int xValue = analogRead(joyX); 

  if (xValue < 100) { 

    movePrevious(); 

    while (analogRead(joyX) < 300) { delay(10); } 

    delay(150); 

  } 

  if (xValue > 900) { 

    moveNext(); 

    while (analogRead(joyX) > 700) { delay(10); } 

    delay(150); 

  } 

} 

  

void moveNext() { 

  currentCard++; 

  if (currentCard >= totalCards) currentCard = 0; 

  showQuestion(); 

} 

  

void movePrevious() { 

  currentCard--; 

  if (currentCard < 0) currentCard = totalCards - 1; 

  showQuestion(); 

} 

  

int findNextUnmastered(int startIndex) { 

  for (int offset = 0; offset < totalCards; offset++) { 

    int idx = (startIndex + offset) % totalCards; 

    if (!deck[idx].isMastered) return idx; 

  } 

  return 0; 

} 

  

bool allMastered() { 

  for (int i = 0; i < totalCards; i++) { 

    if (!deck[i].isMastered) return false; 

  } 

  return true; 

} 

  

void playVictorySong() { 

  int melody[] = {523, 659, 783, 1046}; 

  for (int i = 0; i < 4; i++) { 

    tone(buzzer, melody[i], 150); 

    delay(200); 

  } 

} 

  

void clearSegments() { 

  int pins[] = {segA, segB, segC, segD, segE, segF, segG}; 

  for(int i=0; i<7; i++) digitalWrite(pins[i], LOW); 

} 

  

void setSegments(bool a, bool b, bool c, bool d, bool e, bool f, bool g) { 

  digitalWrite(segA, a); digitalWrite(segB, b); digitalWrite(segC, c); 

  digitalWrite(segD, d); digitalWrite(segE, e); digitalWrite(segF, f); 

  digitalWrite(segG, g); 

} 

  

void displayDigit(int digit) { 

  clearSegments(); 

  switch (digit) { 

    case 0: setSegments(1,1,1,1,1,1,0); break; 

    case 1: setSegments(0,1,1,0,0,0,0); break; 

    case 2: setSegments(1,1,0,1,1,0,1); break; 

    case 3: setSegments(1,1,1,1,0,0,1); break; 

    case 4: setSegments(0,1,1,0,0,1,1); break; 

    case 5: setSegments(1,0,1,1,0,1,1); break; 

    case 6: setSegments(1,0,1,1,1,1,1); break; 

    case 7: setSegments(1,1,1,0,0,0,0); break; 

    case 8: setSegments(1,1,1,1,1,1,1); break; 

    case 9: setSegments(1,1,1,1,0,1,1); break; 

  } 

} 