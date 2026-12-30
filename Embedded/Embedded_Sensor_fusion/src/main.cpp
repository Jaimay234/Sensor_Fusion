#include <Arduino.h>
#include <Wire.h>
#include <cmath>
//Variables

  //Constants
#define MPU6050_I2C_ADDR 0x68
#define Monitor_Speed 115200
#define ACCEL_REG 0x3B
#define GYRO_REG 0x43


  //Volatile Variables
float accel_X, accel_Y, accel_Z;
float gyro_x, gyro_y, gyro_z;
volatile float accAngleX, accAngleY, gyroAngleX, gyroAngleY, gyroAngleZ;
volatile float roll, pitch, yaw;
volatile float AccErrorX, AccErrorY, GyroErrorX, GyroErrorY, GyroErrorZ;
volatile float elapsedTime, currentTime, previousTime;
volatile float dt;
volatile float angle;
volatile float A;


volatile float print_time;

    // Pitch Angles
volatile float pitch_angle_prediction;
volatile float pitch_angle;
volatile float pitch_accel_angle_prediction;

    //Roll Angles
volatile float roll_angle_prediction;
volatile float roll_angle;
volatile float roll_accel_angle_prediction;

// put function declarations here:
void writeReg(uint8_t, uint8_t);
void readReg(uint8_t, float&, float&, float&,float,bool);
void complementaryFilter();

void setup() {
  Serial.begin(Monitor_Speed);
  writeReg(0x6B, 0x00);
  writeReg(0x1B, 0x08);
  writeReg(0x1C, 0x08);
  dt = 0.01f;
  pitch_angle = 0.0f; //x value
  roll_angle =0.0f;
  A = 0.9f;
  print_time = float(millis())/1000.0f;
  currentTime = float(millis()) /1000;
}

void loop() {
  // put your main code here, to run repeatedly:
  readReg(ACCEL_REG,accel_X, accel_Y, accel_Z, 8192.0f,false);
  readReg(GYRO_REG, gyro_x, gyro_y, gyro_z, 65.5f, true);
  complementaryFilter();

  if( float(millis())/1000 - print_time > 0.5){
    //Print Pitch info
    Serial.println("===PITCH ANGLE===");
    Serial.print(" Prediction: ");
    Serial.print(pitch_angle_prediction*180.0f/PI);
    Serial.print(" Measured: ");
    Serial.print(pitch_accel_angle_prediction*180.0f/PI);
    Serial.print( " Filtered: ");
    Serial.print(pitch_angle*180.0f/PI);
    Serial.println();

    //Print Roll info

    Serial.println("===ROLL ANGLE===");
    Serial.print(" Prediciton: ");
    Serial.print(roll_angle_prediction*180.0f/PI);
    Serial.print( " Measured: ");
    Serial.print(roll_accel_angle_prediction*180.0f/PI);
    Serial.print(" Filtered: ");
    Serial.print(roll_angle*180.0f/PI);
    Serial.println();


    //calculate new printing interval
    print_time = float(millis())/1000.0f;
  }
  
}

void writeReg(uint8_t reg, uint8_t value){ //I2C communication method
  Wire.begin();
  Wire.beginTransmission(MPU6050_I2C_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission(true);
}

void readReg(uint8_t reg ,float& reg_x, float& reg_y, float& reg_z, float Sensitivity, bool time_diff){
  Wire.beginTransmission(MPU6050_I2C_ADDR);
  Wire.write(reg);
  Wire.endTransmission(true);
  Wire.requestFrom(MPU6050_I2C_ADDR, 6); //Request 6 bytes
  
  //Separated reads to allow for proper assignment
  int16_t temp_x = (Wire.read() <<8 | Wire.read());
  reg_x = float(temp_x) / Sensitivity;

  int16_t temp_y = (Wire.read() <<8 | Wire.read());
  reg_y = float(temp_y) / Sensitivity;

  int16_t temp_z = (Wire.read() <<8 | Wire.read());
  reg_z = float(temp_z) / Sensitivity;
  Wire.endTransmission(true);
  if(time_diff){
    previousTime = currentTime;
    currentTime = float(millis()) /1000;
    dt = currentTime - previousTime;
  }

}

void complementaryFilter(){
  

  //Pitch
  pitch_angle_prediction = pitch_angle + (gyro_x *dt)*PI/180.0f;
  pitch_accel_angle_prediction = atan2(accel_Y, accel_Z);
  pitch_angle = A * (pitch_angle_prediction) + (1-A) * pitch_accel_angle_prediction;


  //Roll
  roll_angle_prediction = roll_angle + (gyro_y * dt)*PI/180.0f;
  roll_accel_angle_prediction = atan2(-1.0f*accel_X, accel_Z);
  roll_angle = A * (roll_angle_prediction) + (1-A) * roll_accel_angle_prediction;
}