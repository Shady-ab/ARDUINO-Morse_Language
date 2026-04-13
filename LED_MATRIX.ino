#include <EEPROM.h>

// ===== Pins =====
#define PIN_BTN 5
#define LED_Y 6
#define LED_G 7
#define LED_R 8
#define DIN 3
#define CS 4
#define CLK 2

// === Display orientation tuning ===
#define ROTATE_DEG 270   // אפשרויות: 0, 90, 180, 270
#define FLIP_X   false   // היפוך שמאל/ימין
#define FLIP_Y   false   // היפוך למעלה/למטה

// ===== Morse timing =====
#define DOT_TIME 200
#define DASH_TIME (DOT_TIME*3)
#define SYMBOL_GAP (2000)   // הפסקה לסיום אות

// ===== Scroll speeds (ms per column) =====
const uint16_t SCROLL_OPTIONS[4] = {100, 200, 300, 400};
uint8_t scrollIdx = 0;  // ברירת מחדל: 200ms לעמודה

// ===== Globals =====
String currentSymbol = "";
String message = "";
unsigned long pressStart = 0;
unsigned long lastInputTime = 0;
bool wasPressed = false;
bool symbolReady = false;
bool is1 =0;

// ===== MAX7219 =====
void sendCommand(byte reg, byte data) {
  digitalWrite(CS, LOW);
  shiftOut(DIN, CLK, MSBFIRST, reg);
  shiftOut(DIN, CLK, MSBFIRST, data);
  digitalWrite(CS, HIGH);
}

void initMatrix() {
  sendCommand(0x09,0x00); // no decode
  sendCommand(0x0A,0x08); // brightness
  sendCommand(0x0B,0x07); // scan limit
  sendCommand(0x0C,0x01); // normal operation
  sendCommand(0x0F,0x00); // test off
}

void clearMatrix() {
  for(int i=1;i<=8;i++) sendCommand(i,0x00);
}

// ===== Fonts (A–Z, 0–9) =====
byte font_A[8] = {B00011000,B00100100,B01000010,B01000010,B01111110,B01000010,B01000010,B01000010};
byte font_B[8] = {B01111100,B01000010,B01000010,B01111100,B01000010,B01000010,B01111100,B00000000};
byte font_C[8] = {B00111100,B01000010,B01000000,B01000000,B01000000,B01000010,B00111100,B00000000};
byte font_D[8] = {B01111000,B01000100,B01000010,B01000010,B01000010,B01000100,B01111000,B00000000};
byte font_E[8] = {B01111110,B01000000,B01000000,B01111100,B01000000,B01000000,B01111110,B00000000};
byte font_F[8] = {B01111110,B01000000,B01000000,B01111100,B01000000,B01000000,B01000000,B00000000};
byte font_G[8] = {B00111100,B01000010,B01000000,B01011110,B01000010,B01000010,B00111100,B00000000};
byte font_H[8] = {B01000010,B01000010,B01000010,B01111110,B01000010,B01000010,B01000010,B00000000};
byte font_I[8] = {B00111100,B00010000,B00010000,B00010000,B00010000,B00010000,B00111100,B00000000};
byte font_J[8] = {B00011110,B00000100,B00000100,B00000100,B01000100,B01000100,B00111000,B00000000};
byte font_K[8] = {B01000100,B01001000,B01010000,B01100000,B01010000,B01001000,B01000100,B00000000};
byte font_L[8] = {B01000000,B01000000,B01000000,B01000000,B01000000,B01000000,B01111110,B00000000};
byte font_M[8] = {B01000010,B01100110,B01011010,B01000010,B01000010,B01000010,B01000010,B00000000};
byte font_N[8] = {B01000010,B01100010,B01010010,B01001010,B01000110,B01000010,B01000010,B00000000};
byte font_O[8] = {B00111100,B01000010,B01000010,B01000010,B01000010,B01000010,B00111100,B00000000};
byte font_P[8] = {B01111100,B01000010,B01000010,B01111100,B01000000,B01000000,B01000000,B00000000};
byte font_Q[8] = {B00111100,B01000010,B01000010,B01000010,B01001010,B01000100,B00111010,B00000000};
byte font_R[8] = {B01111100,B01000010,B01000010,B01111100,B01010000,B01001000,B01000100,B00000000};
byte font_S[8] = {B00111110,B01000000,B01000000,B00111100,B00000010,B00000010,B01111100,B00000000};
byte font_T[8] = {B01111110,B00010000,B00010000,B00010000,B00010000,B00010000,B00010000,B00000000};
byte font_U[8] = {B01000010,B01000010,B01000010,B01000010,B01000010,B01000010,B00111100,B00000000};
byte font_V[8] = {B01000010,B01000010,B01000010,B01000010,B01000010,B00100100,B00011000,B00000000};
byte font_W[8] = {B01000010,B01000010,B01000010,B01011010,B01011010,B01100110,B01000010,B00000000};
byte font_X[8] = {B01000010,B00100100,B00011000,B00011000,B00011000,B00100100,B01000010,B00000000};
byte font_Y[8] = {B01000010,B00100100,B00011000,B00010000,B00010000,B00010000,B00010000,B00000000};
byte font_Z[8] = {B01111110,B00000010,B00000100,B00001000,B00010000,B00100000,B01111110,B00000000};

byte font_0[8] = {B00111100,B01000010,B01000110,B01001010,B01010010,B01100010,B00111100,B00000000};
byte font_1[8] = {B00010000,B00110000,B00010000,B00010000,B00010000,B00010000,B00111000,B00000000};
byte font_2[8] = {B00111100,B01000010,B00000010,B00001100,B00110000,B01000000,B01111110,B00000000};
byte font_3[8] = {B00111100,B01000010,B00000100,B00011000,B00000100,B01000010,B00111100,B00000000};
byte font_4[8] = {B00001000,B00011000,B00101000,B01001000,B01111110,B00001000,B00001000,B00000000};
byte font_5[8] = {B01111110,B01000000,B01111100,B00000010,B00000010,B01000010,B00111100,B00000000};
byte font_6[8] = {B00111100,B01000000,B01111100,B01000010,B01000010,B01000010,B00111100,B00000000};
byte font_7[8] = {B01111110,B00000010,B00000100,B00001000,B00010000,B00100000,B00100000,B00000000};
byte font_8[8] = {B00111100,B01000010,B00111100,B01000010,B01000010,B01000010,B00111100,B00000000};
byte font_9[8] = {B00111100,B01000010,B01000010,B00111110,B00000010,B00000010,B00111100,B00000000};

byte* getFont(char c) {
  switch(c) {
    case 'A': return font_A; case 'B': return font_B; case 'C': return font_C; case 'D': return font_D;
    case 'E': return font_E; case 'F': return font_F; case 'G': return font_G; case 'H': return font_H;
    case 'I': return font_I; case 'J': return font_J; case 'K': return font_K; case 'L': return font_L;
    case 'M': return font_M; case 'N': return font_N; case 'O': return font_O; case 'P': return font_P;
    case 'Q': return font_Q; case 'R': return font_R; case 'S': return font_S; case 'T': return font_T;
    case 'U': return font_U; case 'V': return font_V; case 'W': return font_W; case 'X': return font_X;
    case 'Y': return font_Y; case 'Z': return font_Z;
    case '0': return font_0; case '1': return font_1; case '2': return font_2; case '3': return font_3;
    case '4': return font_4; case '5': return font_5; case '6': return font_6; case '7': return font_7;
    case '8': return font_8; case '9': return font_9;
    default: return NULL;
  }
}
// --- Bit helpers ---
byte reverseBits8(byte b){
  b = (b & 0xF0) >> 4 | (b & 0x0F) << 4;
  b = (b & 0xCC) >> 2 | (b & 0x33) << 2;
  b = (b & 0xAA) >> 1 | (b & 0x55) << 1;
  return b;
}

// --- transforms ---
void flipHorizontal(const byte in_[8], byte out_[8]){ // שמאל/ימין
  for(int r=0;r<8;r++) out_[r] = reverseBits8(in_[r]);
}
void flipVertical(const byte in_[8], byte out_[8]){   // מעלה/מטה
  for(int r=0;r<8;r++) out_[7-r] = in_[r];
}
void rotate90CW(const byte in_[8], byte out_[8]){     // 90° עם כיוון השעון
  for(int x=0;x<8;x++){
    byte col = 0;
    for(int y=0;y<8;y++){
      if(in_[7-y] & (1<<x)) col |= (1<<y);
    }
    out_[x] = col;
  }
}
void rotate180(const byte in_[8], byte out_[8]){      // 180°
  byte tmp[8];
  flipHorizontal(in_, tmp);
  flipVertical(tmp, out_);
}
void rotate270CW(const byte in_[8], byte out_[8]){    // 270° (90° נגד כיוון השעון)
  byte tmp[8];
  rotate90CW(in_, tmp);
  rotate180(tmp, out_);
}

void applyTransform(const byte in_[8], byte out_[8]){
  byte a[8], b[8];
  for(int i=0;i<8;i++) a[i]=in_[i];

  // סיבוב
  if(ROTATE_DEG==90)       rotate90CW(a,b);
  else if(ROTATE_DEG==180) rotate180(a,b);
  else if(ROTATE_DEG==270) rotate270CW(a,b);
  else { for(int i=0;i<8;i++) b[i]=a[i]; }

  // היפוכים אופציונליים
  byte c[8], d[8];
  for(int i=0;i<8;i++) c[i]=b[i];
  if(FLIP_X){ flipHorizontal(c,d); for(int i=0;i<8;i++) c[i]=d[i]; }
  if(FLIP_Y){ flipVertical(c,d);   for(int i=0;i<8;i++) c[i]=d[i]; }

  for(int i=0;i<8;i++) out_[i]=c[i];
}

void showChar(byte pattern[8], int ms=2000) {
  if(pattern==NULL) return;

  byte t[8];
  applyTransform(pattern, t);

  for(int i=1;i<=8;i++){
    sendCommand(i, t[i-1]);
  }

  delay(ms);
  clearMatrix();
}


// ===== Morse Table =====
struct MorseMap { String code; char letter; };
MorseMap morseTable[] = {
  {".-", 'A'}, {"-...", 'B'}, {"-.-.", 'C'}, {"-..", 'D'}, {".", 'E'},
  {"..-.", 'F'}, {"--.", 'G'}, {"....", 'H'}, {"..", 'I'}, {".---", 'J'},
  {"-.-", 'K'}, {".-..", 'L'}, {"--", 'M'}, {"-.", 'N'}, {"---", 'O'},
  {".--.", 'P'}, {"--.-", 'Q'}, {".-.", 'R'}, {"...", 'S'}, {"-", 'T'},
  {"..-", 'U'}, {"...-", 'V'}, {".--", 'W'}, {"-..-", 'X'}, {"-.--", 'Y'},
  {"--..", 'Z'},
  {"-----",'0'}, {".----",'1'}, {"..---",'2'}, {"...--",'3'}, {"....-",'4'},
  {".....",'5'}, {"-....",'6'}, {"--...",'7'}, {"---..",'8'}, {"----.",'9'}
};
int morseCount = sizeof(morseTable)/sizeof(MorseMap);

char morseToLetter(String code) {
  for(int i=0;i<morseCount;i++) {
    if(morseTable[i].code == code) return morseTable[i].letter;
  }
  return '?';
}

// ===== EEPROM =====
void saveMessage(String msg) {
  if(is1 && msg != NULL)
{
  is1=0;
  saveMessage("");
}  
int len = msg.length();
  EEPROM.write(0,len);
  for(int i=0;i<len;i++) EEPROM.write(1+i,msg[i]);
}
String loadMessage() {
  int len = EEPROM.read(0);
  String msg="";
  for(int i=0;i<len;i++) msg+=char(EEPROM.read(1+i));
  return msg;
}


// ===== Scroll helpers =====

// ציור פריים של 8 שורות למסך
void drawFrame(const byte rows[8]){
  for (int r=1; r<=8; r++) sendCommand(r, rows[r-1]);
}

// המתנה עם אפשרות להחלפת מהירות בלחיצת כפתור
// המתנה עם אפשרות להחלפת מהירות בלחיצת כפתור
void waitScrollStep() {
  unsigned long t0 = millis();
  uint16_t step = SCROLL_OPTIONS[scrollIdx];  // 100/200/300/400ms

  while (millis() - t0 < step) {
    // לחיצה קצרה -> החלפת מהירות
    if (digitalRead(PIN_BTN) == LOW) {
      delay(35); // debounce
      if (digitalRead(PIN_BTN) == LOW) {
        scrollIdx = (scrollIdx + 1) % 4;      // מעביר למהירות הבאה
        while (digitalRead(PIN_BTN) == LOW) { // חכה לשחרור
          delay(5);
        }
        // התחל מחדש את חלון ההמתנה עם המהירות החדשה
        t0 = millis();
        step = SCROLL_OPTIONS[scrollIdx];
        Serial.print("Scroll speed = ");
        Serial.print(step);
        Serial.println(" ms/col");
      }
    }
    delay(1); // שיהיה ל-CPU אוורור קטן
  }
}


// ממיר גליף 8x8 (אחרי טרנספורם) ל-8 עמודות משמאל→ימין
// ואז נגלול אותן מימין לשמאל על הצג (טבעי לטקסט).
void glyphToColumns(byte glyph[8], byte cols[8]){
  byte t[8];
  applyTransform(glyph, t); // לשמור על אותו כיוון כמו showChar

  for (int c=0;c<8;c++){
    byte col=0;
    for (int r=0;r<8;r++){
      if (t[r] & (1<<(7-c))) col |= (1<<r);
    }
    cols[c]=col;
  }
}

// ===== Scroll (Right-to-Left across the matrix) =====
// חלון עמודות בגודל 8. מוסיפים עמודה חדשה מימין (window[7]) ודוחפים שמאלה.
void scrollMessage(String msg, int delayMs /*ignored, speed נקבע מהכפתור*/) {
  // אופציונלי: אם התקבל delayMs מתוך הקריאה – כוון מהירות התחלתית בהתאם
  if      (delayMs == 100) scrollIdx = 0;
  else if (delayMs == 200) scrollIdx = 1;
  else if (delayMs == 300) scrollIdx = 2;
  else if (delayMs == 400) scrollIdx = 3;

  byte window[8] = {0,0,0,0,0,0,0,0}; // buffer של עמודות (מימין לשמאל)

  for (int i = 0; i < msg.length(); i++) {
    byte* glyph = getFont(msg[i]);
    if (!glyph) continue;

    byte cols[8];
    glyphToColumns(glyph, cols); // כיוון/סיבוב בהתאם ל-applyTransform

    // נכניס את עמודות התו מ-שמאל→ימין (c=0..7), אבל תנועת החלון היא ימינה→שמאלה
  // נכניס את עמודות התו מ-ימין לשמאל, ונעשה היפוך ביטים כדי לקבל 90° נגד השעון
for (int c = 7; c >= 0; c--) {
  uint8_t col = 0;
  for (int r = 0; r < 8; r++) {
    if (glyph[r] & (1 << c)) {
      col |= (1 << r);
    }
  }
 // col = reverseBits8(col);  // <<< היפוך הביטים בעמודה (מסובב אנכית)

  // דוחפים שמאלה ומכניסים את העמודה החדשה מצד ימין
  for (int k = 0; k < 7; k++) window[k] = window[k+1];
  window[7] = col;

  drawFrame(window);
  waitScrollStep();
}


    // רווח קטן בין תווים (עמודת ריק אחת)
    for (int k = 0; k < 7; k++) window[k] = window[k+1];
    window[7] = 0;
    drawFrame(window);
    waitScrollStep();
  }

  // ניקוי סופי – לתת לטקסט "לצאת" שמאלה
  for (int s = 0; s < 8; s++) {
    for (int k = 0; k < 7; k++) window[k] = window[k+1];
    window[7] = 0;
    drawFrame(window);
    waitScrollStep();
  }
  clearMatrix();
}

// ===== Setup =====
void setup() {
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(LED_Y, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_R, OUTPUT);
  pinMode(DIN, OUTPUT);
  pinMode(CS, OUTPUT);
  pinMode(CLK, OUTPUT);

  Serial.begin(9600);
  Serial.println("=== System Boot ===");
  initMatrix();
  clearMatrix();

 // אם הכפתור לחוץ בזמן הדלקה -> הצג RESET והמתן לשידור חדש (לא מוחקים EEPROM)
if(digitalRead(PIN_BTN)==LOW) {
  Serial.println("RESET MODE: button held at boot");
  scrollMessage("RESET",100);  // אפשר לשנות מהירות עם הכפתור בזמן ההצגה
  message="";   
  is1=1;               // מתחילים הודעה חדשה בזיכרון ה-RAM
  // אל תעשה saveMessage("") כאן!
  Serial.println("Waiting for new transmission...");
   
} 
else {
  // טען הודעה קודמת (אם יש) והצג אותה בגלילה
  message = loadMessage();
  if(message.length()>0) {
    Serial.print("Loaded message from EEPROM: ");
    Serial.println(message);
    scrollMessage(message,100);
  } else {
    Serial.println("EEPROM empty (no saved message)");
    
  }
}
 }

// ===== Loop =====
void loop() {
  int btn = digitalRead(PIN_BTN);

  if(btn==LOW && !wasPressed) { // התחלת לחיצה
    digitalWrite(LED_Y,HIGH);
    pressStart = millis();
    wasPressed = true;
    Serial.print("PRESS start @ "); Serial.println(pressStart);
  }

  if(btn==HIGH && wasPressed) { // שחרור
    digitalWrite(LED_Y,LOW);
    unsigned long duration = millis()-pressStart;
    if(30<duration && duration<DASH_TIME) {
      currentSymbol += ".";
      Serial.print("INPUT: .  ("); Serial.print(duration); Serial.println(" ms)");
    } else {
      if(duration > DASH_TIME){
      currentSymbol += "-";
      Serial.print("INPUT: -  ("); Serial.print(duration); Serial.println(" ms)");
      }
    }
    wasPressed=false;
    lastInputTime = millis();
    symbolReady = true;
  }

  // סיום אות אחרי הפסקה
  if(symbolReady && millis()-lastInputTime > SYMBOL_GAP) {
    Serial.print("Symbol completed: ");
    Serial.println(currentSymbol);

    if(currentSymbol=="..--") { // סוף תשדורת
      digitalWrite(LED_G,HIGH);
      // שמור EEPROM (מחליף את ההודעה הקודמת)
      saveMessage(message);
      Serial.print("End Of Transmission. Message saved: ");
      Serial.println(message);
      scrollMessage(message,100);   // הצג את ההודעה – מהירות ניתנת לשינוי בכפתור
      digitalWrite(LED_G,LOW);
      
    } else {
      char letter = morseToLetter(currentSymbol);
      if(letter!='?') {
        digitalWrite(LED_G,HIGH);
        byte* f = getFont(letter);
        showChar(f,2000);
        digitalWrite(LED_G,LOW);
        message += letter;
        Serial.print("Decoded letter: ");
        Serial.println(letter);
        Serial.print("Message so far: ");
        Serial.println(message);
      } else {
        digitalWrite(LED_R,HIGH);
        delay(1000);
        digitalWrite(LED_R,LOW);
        Serial.print("Unknown symbol: ");
        Serial.println(currentSymbol);
      }
    }
    currentSymbol="";
    symbolReady=false;
  }
}
