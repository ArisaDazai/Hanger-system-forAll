// motor.cpp
// ハンガーを動かす（モーター担当）。
// 今は FS90R（連続回転サーボ）を 1 つ、試作機のハンガー 1 番だけで動かす（Code 2.1 から移したもの）。
// 使うピンは pins.h に書く（GPIO4・5 は重量用なので使わない）。
// 必要なライブラリ：ESP32Servo（Arduino IDE のライブラリマネージャで入れる）
//
// ---- 今の動き ----
//   GET:<番号>          番号の回数だけ LED を点滅（円盤はまだないので代用）
//   PUT:1:<幅>          幅が 40〜55 cm なら、LED を 5 回点滅して FS90R を 1 秒正転
//                       範囲外なら止める。1 番以外のハンガーは何もしない
//   DROP:<番号>         LED を短く 2 回点滅（落とす仕組みはまだない）
//   USB シリアルモニタ   MOTOR1 = 正転 / MOTOR2 = 逆転 / MOTOR0 = 停止（1 秒で自動的に止まる）
//
// FS90R は角度ではなく「回る速さと向き」しか決められない。幅を cm で合わせるには、
// 回す時間で幅を決める（要実測）か、角度を決められるサーボに替えるかを決める必要がある。
//
// ほかの処理（Bluetooth・重量計測）を止めないよう、delay は使わない。
// motorGet / motorPut / motorDrop では「動き始め」だけを決め、止めるのは motorLoop で行う。

#include <Arduino.h>
#include <ESP32Servo.h>
#include "motor.h"
#include "pins.h"

// ---- 試作機の設定 ----
static const int TEST_HANGER = 1;         // FS90R が付いているハンガーの番号
static const float MIN_WIDTH = 40.0;      // この範囲の肩幅なら動かす（cm）
static const float MAX_WIDTH = 55.0;

// ---- FS90R の設定 ----
static const int FORWARD_PWM = 1700;      // 正転（マイクロ秒）
static const int STOP_PWM = 1500;         // 停止
static const int REVERSE_PWM = 1300;      // 逆転
static const unsigned long RUN_TIME = 1000;  // 1 回に回す時間（ミリ秒）

// ---- LED の設定 ----
static const unsigned long BLINK_TIME = 200;  // 点滅の間隔（ミリ秒）

static Servo motor;
static bool isRunning = false;
static unsigned long motorStartTime = 0;

static int ledEdges = 0;          // 残りの「点く／消える」の回数
static bool ledState = false;
static unsigned long ledTime = 0;

static void stopMotor() {
  if (motor.attached()) {
    motor.writeMicroseconds(STOP_PWM);
  }
  isRunning = false;
  Serial.println("[MOTOR] STOP");
}

static void startMotor(int pwm) {
  if (!motor.attached()) {
    Serial.println("[MOTOR] サーボが使えません");
    return;
  }
  if (isRunning) {
    Serial.println("[MOTOR] 回っている途中なので受け付けません");
    return;
  }
  motor.writeMicroseconds(pwm);
  motorStartTime = millis();
  isRunning = true;
  Serial.print("[MOTOR] PWM = ");
  Serial.println(pwm);
}

static void startBlink(int count) {
  digitalWrite(LED_PIN, LOW);
  ledState = false;
  ledEdges = count * 2;
  ledTime = millis() - BLINK_TIME;
}

void motorSetup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  motor.setPeriodHertz(50);
  motor.attach(MOTOR_PIN, 1000, 2000);
  if (motor.attached()) {
    stopMotor();
  } else {
    Serial.println("[MOTOR] ERROR: サーボを接続できませんでした");
  }
}

void motorLoop() {
  if (isRunning && millis() - motorStartTime >= RUN_TIME) {
    stopMotor();
  }
  if (ledEdges > 0 && millis() - ledTime >= BLINK_TIME) {
    ledTime = millis();
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState);
    ledEdges--;
  }
}

void motorGet(int hanger) {
  // 円盤はまだないので、番号の回数だけ LED を点滅して代わりにする
  startBlink(hanger);
}

void motorPut(int hanger, float shoulderCm) {
  Serial.print("[MOTOR] PUT hanger ");
  Serial.print(hanger);
  Serial.print(" shoulder ");
  Serial.print(shoulderCm);
  Serial.println(" cm");

  if (hanger != TEST_HANGER) {
    Serial.println("[MOTOR] 試作機（1 番）以外なので動かしません");
    return;
  }
  if (shoulderCm >= MIN_WIDTH && shoulderCm <= MAX_WIDTH) {
    Serial.println("[WIDTH] IN RANGE");
    startBlink(5);
    startMotor(FORWARD_PWM);
  } else {
    Serial.println("[WIDTH] OUT OF RANGE");
    ledEdges = 0;
    digitalWrite(LED_PIN, LOW);
    stopMotor();
  }
}

void motorDrop(int hanger) {
  // 落とす仕組みはまだないので、LED を短く 2 回点滅して代わりにする
  Serial.print("[MOTOR] DROP hanger ");
  Serial.println(hanger);
  startBlink(2);
}

void motorManual(int direction) {
  if (direction > 0) {
    startMotor(FORWARD_PWM);
  } else if (direction < 0) {
    startMotor(REVERSE_PWM);
  } else {
    stopMotor();
  }
}
