#include <SPI.h>
#include <LoRa.h>
#include <DHT.h>
#include <Wire.h>

// =====================================================
// DHT22
// =====================================================
#define DHT_PIN 4
#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);


// =====================================================
// VIBRATION SENSOR
// =====================================================
#define VIBRATION_PIN 27


// =====================================================
// POTENTIOMETER
// Simulated gas level
// =====================================================
#define POT_PIN 34


// =====================================================
// BUZZER
// =====================================================
#define BUZZER_PIN 32


// =====================================================
// MPU6500
// =====================================================
#define MPU_ADDR 0x68


// =====================================================
// LoRa Ra-02
// =====================================================
#define LORA_SCK 18
#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_NSS 5
#define LORA_RST 14
#define LORA_DIO0 26


// =====================================================
// MPU6500 WRITE REGISTER
// =====================================================
void writeMPURegister(byte reg, byte value) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}


// =====================================================
// MPU6500 READ REGISTERS
// =====================================================
void readMPURegisters(byte reg, byte *data, byte length) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, length);

  for (byte i = 0; i < length && Wire.available(); i++) {
    data[i] = Wire.read();
  }
}


// =====================================================
// SETUP
// =====================================================
void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("========================================");
  Serial.println("       MINE SAFETY SURFACE DEVICE");
  Serial.println("========================================");


  // DHT22
  dht.begin();
  Serial.println("DHT22 initialized.");


  // Vibration sensor
  pinMode(VIBRATION_PIN, INPUT);
  Serial.println("Vibration sensor initialized.");


  // Buzzer
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  Serial.println("Buzzer initialized.");


  // MPU6500
  Wire.begin(21, 22);

  delay(100);

  // Wake MPU6500
  writeMPURegister(0x6B, 0x00);

  // Accelerometer ±2g
  writeMPURegister(0x1C, 0x00);

  delay(100);

  Serial.println("MPU6500 initialized.");


  // LoRa
  SPI.begin(
    LORA_SCK,
    LORA_MISO,
    LORA_MOSI,
    LORA_NSS
  );

  LoRa.setPins(
    LORA_NSS,
    LORA_RST,
    LORA_DIO0
  );


  if (!LoRa.begin(433E6)) {

    Serial.println("ERROR: LoRa initialization failed!");

    while (true) {
      delay(1000);
    }
  }


  // LoRa settings
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.enableCrc();


  Serial.println("LoRa initialized successfully.");

  Serial.println();
  Serial.println("SURFACE DEVICE READY.");
  Serial.println("Starting transmission...");
  Serial.println();
}


// =====================================================
// LOOP
// =====================================================
void loop() {

  // ---------------------------------------------------
  // DHT22
  // ---------------------------------------------------

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature)) {
    temperature = -999;
  }

  if (isnan(humidity)) {
    humidity = -999;
  }


  // ---------------------------------------------------
  // VIBRATION
  // ---------------------------------------------------

  int vibration = digitalRead(VIBRATION_PIN);


  // ---------------------------------------------------
  // POTENTIOMETER / GAS
  // ---------------------------------------------------

  int potValue = analogRead(POT_PIN);

  int gasLevel = map(
    potValue,
    0,
    4095,
    0,
    100
  );

  gasLevel = constrain(
    gasLevel,
    0,
    100
  );


  // ---------------------------------------------------
  // MPU6500
  // ---------------------------------------------------

  byte data[6];

  readMPURegisters(
    0x3B,
    data,
    6
  );

  int16_t rawX =
    ((int16_t)data[0] << 8) |
    data[1];

  int16_t rawY =
    ((int16_t)data[2] << 8) |
    data[3];

  int16_t rawZ =
    ((int16_t)data[4] << 8) |
    data[5];


  // ±2g = 16384 counts/g

  float x = rawX / 16384.0;
  float y = rawY / 16384.0;
  float z = rawZ / 16384.0;


  // ---------------------------------------------------
  // TILT
  // ---------------------------------------------------

  float tiltX =
    atan2(y, z)
    * 180.0
    / PI;

  float tiltY =
    atan2(
      -x,
      sqrt(y * y + z * z)
    )
    * 180.0
    / PI;


  // ---------------------------------------------------
  // BUZZER
  // ---------------------------------------------------

  if (gasLevel >= 80 || vibration == HIGH) {

    digitalWrite(
      BUZZER_PIN,
      HIGH
    );

  } else {

    digitalWrite(
      BUZZER_PIN,
      LOW
    );
  }


  // ---------------------------------------------------
  // CREATE LoRa PACKET
  // ---------------------------------------------------

  String packet = "";

  packet += "TEMP=";
  packet += String(temperature, 1);

  packet += ",HUM=";
  packet += String(humidity, 1);

  packet += ",VIB=";
  packet += String(vibration);

  packet += ",GAS=";
  packet += String(gasLevel);

  packet += ",TILTX=";
  packet += String(tiltX, 1);

  packet += ",TILTY=";
  packet += String(tiltY, 1);


  // ---------------------------------------------------
  // TRANSMIT
  // ---------------------------------------------------

  LoRa.beginPacket();

  LoRa.print(packet);

  LoRa.endPacket();


  // ---------------------------------------------------
  // SERIAL MONITOR
  // ---------------------------------------------------

  Serial.println("----------------------------------------");

  Serial.println("DATA SENT:");

  Serial.println(packet);

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" °C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  Serial.print("Vibration: ");
  Serial.println(vibration);

  Serial.print("Gas Level: ");
  Serial.print(gasLevel);
  Serial.println(" %");

  Serial.print("Tilt X: ");
  Serial.print(tiltX);
  Serial.println(" degrees");

  Serial.print("Tilt Y: ");
  Serial.print(tiltY);
  Serial.println(" degrees");

  Serial.println("----------------------------------------");

  Serial.println();


  // Send every 2 seconds
  delay(2000);
}

