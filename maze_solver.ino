// ==============================
//    FULL MAZE SOLVER ROBOT
// ==============================

// ---- PINLER ----
#define S_LEFT   A0
#define S_MID    A1
#define S_RIGHT  A2

#define ENA 5
#define IN1 2
#define IN2 3

#define ENB 6
#define IN3 4
#define IN4 7

// ---- AYARLAR ----
int baseSpeed = 150;
int thresholdValue = 500;  // analog sensör için eşik

// Hafıza
char path[200];
int pathLength = 0;

// ---- MOTOR FONKSIYONLARI ----

void leftMotor(int speed) {
  if (speed > 0) {
    digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  } else if (speed < 0) {
    digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
    speed = -speed;
  } else {
    digitalWrite(IN1, LOW);  digitalWrite(IN2, LOW);
  }
  analogWrite(ENA, constrain(speed,0,255));
}

void rightMotor(int speed) {
  if (speed > 0) {
    digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  } else if (speed < 0) {
    digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
    speed = -speed;
  } else {
    digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW);
  }
  analogWrite(ENB, constrain(speed,0,255));
}

void forward(int spd) {
  leftMotor(spd);
  rightMotor(spd);
}

void turnLeft(int spd, int time) {
  leftMotor(-spd);
  rightMotor(spd);
  delay(time);
}

void turnRight(int spd, int time) {
  leftMotor(spd);
  rightMotor(-spd);
  delay(time);
}

void turnBack() {
  turnRight(baseSpeed, 350);
}

// ---- SENSOR OKUMA ----

int L, M, R;

void readSensors() {
  int vL = analogRead(S_LEFT);
  int vM = analogRead(S_MID);
  int vR = analogRead(S_RIGHT);

  L = (vL < thresholdValue) ? 1 : 0;
  M = (vM < thresholdValue) ? 1 : 0;
  R = (vR < thresholdValue) ? 1 : 0;
}

// ---- YOLU KISALTMA (Optimizer) ----
// LBR → S
// RBL → S
// B B → (gereksiz) → silinir

void simplifyPath() {
  if (pathLength < 3) return;

  int i = pathLength - 1;

  if (path[i-2]=='L' && path[i-1]=='B' && path[i]=='R') {
    path[i-2]='S';
    pathLength -= 2;
  }
  else if (path[i-2]=='R' && path[i-1]=='B' && path[i]=='L') {
    path[i-2]='S';
    pathLength -= 2;
  }
  else if (path[i-1]=='B' && path[i]=='B') {
    pathLength--;
  }
}

// ---- ROBOT SEÇİM KARARI ----
// Kavşaklarda hangi yöne döneceksin?

char decideTurn() {
  // Sensör oku
  readSensors();

  // Sol açık mı?
  if (L == 1) return 'L';

  // Düz gidilebilir mi?
  if (M == 1) return 'S';

  // Sağ açık mı?
  if (R == 1) return 'R';

  // Hepsi kapalı → geri dön
  return 'B';
}

// ---- KAVŞAK GEÇİŞİ ----

void doTurn(char dir) {
  switch (dir) {
    case 'L':
      turnLeft(baseSpeed, 350);
      break;
    case 'R':
      turnRight(baseSpeed, 350);
      break;
    case 'B':
      turnBack();
      break;
    case 'S':
      // bir şey yok direkt düz
      break;
  }
}


// ==============================
//           SETUP
// ==============================

void setup() {
  Serial.begin(9600);

  pinMode(S_LEFT,  INPUT);
  pinMode(S_MID,   INPUT);
  pinMode(S_RIGHT, INPUT);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  delay(1000);
}


// ==============================
//            LOOP
// ==============================

void loop() {

  // ---- LABİRENTİ ÇÖZME KISMI ----
  readSensors();

  // Bitirme koşulu (tüm sensörler siyah = bitiş)
  if (L==1 && M==1 && R==1) {
    forward(0);
    delay(1000);
    breakPathMode();
    return;
  }

  // Çizgiyi ortalayarak ilerle
  if (M == 1) {
    forward(baseSpeed);
  }
  else if (L == 1) {
    turnLeft(baseSpeed - 60, 10);
  }
  else if (R == 1) {
    turnRight(baseSpeed - 60, 10);
  }

  // Kavşak kontrolü
  if (L+M+R >= 2) {  
    char turn = decideTurn();

    // Yolu kaydet
    path[pathLength++] = turn;

    simplifyPath();

    doTurn(turn);

    // Kavşaktan çıkana kadar hafif ileri
    forward(baseSpeed);
    delay(150);
  }

  delay(5);
}


// ==============================
//      OPTIMIZE EDILMIS YOLU TEKRAR KULLAN
// ==============================

void breakPathMode() {
  Serial.println("YOL BULUNDU!");
  Serial.print("Kisa yol = ");
  for (int i=0;i<pathLength;i++) Serial.print(path[i]);
  Serial.println();

  delay(2000);

  // Şimdi robot en kısa yolu kullanarak tekrar yürür
  for (int i=0;i<pathLength;i++) {

    char dir = path[i];
    Serial.print("Yapılan komut: ");
    Serial.println(dir);

    readSensors();
    while (M==1) { forward(baseSpeed); readSensors(); }

    doTurn(dir);
    forward(baseSpeed);
    delay(150);
  }

  // Bitiş
  forward(0);
}
