// pins.h
// ESP32 で使うピンの一覧。ピンを使うときは、自分のファイルに直接番号を書かずに、ここに足すこと。
// 同じ番号が 2 回出てきたら、誰かとぶつかっている。
#pragma once

// ---- モーター担当（motor.cpp）----
const int LED_PIN = 2;     // ボード上の LED（Freenove の ESP32 ボードは GPIO2）。動作の目印
const int MOTOR_PIN = 32;  // FS90R（連続回転サーボ）の信号線。試作機のハンガー 1 番

// ---- 重量担当（weight.cpp）----
const int WEIGHT_SCK_PIN = 4;   // HX711 の SCK
const int WEIGHT_DOUT_PIN = 5;  // HX711 の DOUT（DT）
