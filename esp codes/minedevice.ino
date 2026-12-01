
#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>


// ============================================================
// DEVICE INFORMATION
// ============================================================

#define DEVICE_ID "MINE_01"

unsigned long sequenceNumber = 0;


// ============================================================
// PIN DEFINITIONS
// ============================================================

// ---- Future sensor pins ----

#define TEMP_SENSOR_PIN 4
#define VIBRATION_PIN   27

// Example analog gas inputs
// Replace these with the interfaces required by
// the certified gas sensors.

#define GAS_CH4_PIN 34
#define GAS_CO_PIN  35

// Battery measurement
#define BATTERY_PIN 33

// Buzzer
#define BUZZER_PIN 32


// ---- I2C ----

#define I2C_SDA 21
#define I2C_SCL 22


// ---- LoRa ----

#define LORA_SCK  18
#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_NSS  5
#define LORA_RST  14
#define LORA_DIO0 26


// ============================================================
// TIMING
// ============================================================

const unsigned long SENSOR_INTERVAL = 2000;
const unsigned long HEARTBEAT_INTERVAL = 30000;

unsigned long lastSensorRead = 0;
unsigned long lastHeartbeat = 0;


// ============================================================
// SENSOR DATA STRUCTURE
// ============================================================

struct SensorData {

  float temperature;
  float humidity;

  float methane;
  float carbonMonoxide;

  int vibration;

  float tiltX;
  float tiltY;

  float batteryVoltage;

  bool sensorFault;
};


// ============================================================
// GLOBAL SENSOR DATA
// ============================================================

SensorData sensor;


// ============================================================
// DEVICE STATUS
// ============================================================

enum DeviceStatus {

  STATUS_OK,
  STATUS_WARNING,
  STATUS_SENSOR_FAULT,
  STATUS_LOW_BATTERY
};

DeviceStatus deviceStatus = STATUS_OK;


// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("================================================");
  Serial.println("        FUTURE MINE SAFETY DEVICE");
  Serial.println("================================================");

  Serial.print("DEVICE ID: ");
  Serial.println(DEVICE_ID);


  // ----------------------------------------------------------
  // GPIO
  // ----------------------------------------------------------

  pinMode(VIBRATION_PIN, INPUT);

  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(
    BUZZER_PIN,
    LOW
  );


  // ----------------------------------------------------------
  // I2C
  // ----------------------------------------------------------

  Wire.begin(
    I2C_SDA,
    I2C_SCL
  );


  // ----------------------------------------------------------
  // LoRa
  // ----------------------------------------------------------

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

    Serial.println(
      "ERROR: LoRa initialization failed!"
    );

    while (true) {

      delay(1000);
    }
  }


  // These parameters must match the gateway.

  LoRa.setSpreadingFactor(7);

  LoRa.setSignalBandwidth(125E3);

  LoRa.setCodingRate4(5);

  LoRa.enableCrc();


  Serial.println(
    "LoRa initialized successfully."
  );


  // ----------------------------------------------------------
  // Initial sensor state
  // ----------------------------------------------------------

  sensor.sensorFault = false;


  Serial.println();
  Serial.println("DEVICE READY.");
  Serial.println();
}


// ============================================================
// TEMPERATURE
// ============================================================

float readTemperature() {

  /*
    Replace this function with the actual certified
    temperature sensor driver later.
  */

  return 0.0;
}


// ============================================================
// HUMIDITY
// ============================================================

float readHumidity() {

  /*
    Replace this function with the actual humidity
    sensor driver later.
  */

  return 0.0;
}


// ============================================================
// METHANE
// ============================================================

float readMethane() {

  /*
    IMPORTANT:

    This is only a placeholder.

    A real mine device should use an appropriately
    certified methane sensor and its validated
    measurement interface.

    Do NOT treat raw ESP32 ADC values as a real
    methane concentration.
  */

  int rawValue = analogRead(GAS_CH4_PIN);

  float value = map(
    rawValue,
    0,
    4095,
    0,
    100
  );

  return value;
}


// ============================================================
// CARBON MONOXIDE
// ============================================================

float readCarbonMonoxide() {

  /*
    Placeholder only.

    Replace with the actual certified CO sensor
    interface and calibration algorithm.
  */

  int rawValue = analogRead(GAS_CO_PIN);

  float value = map(
    rawValue,
    0,
    4095,
    0,
    100
  );

  return value;
}


// ============================================================
// VIBRATION
// ============================================================

int readVibration() {

  return digitalRead(
    VIBRATION_PIN
  );
}


// ============================================================
// TILT
// ============================================================

void readTilt(
  float &tiltX,
  float &tiltY
) {

  /*
    Replace this function with the future IMU driver.

    For now we return zero because the exact future
    IMU has not been selected.
  */

  tiltX = 0.0;

  tiltY = 0.0;
}


// ============================================================
// BATTERY
// ============================================================

float readBatteryVoltage() {

  int rawValue = analogRead(
    BATTERY_PIN
  );

  /*
    IMPORTANT:

    The actual conversion depends on the voltage
    divider/hardware used.

    This is only a placeholder.
  */

  float voltage =
    (rawValue / 4095.0) * 3.3;

  return voltage;
}


// ============================================================
// READ ALL SENSORS
// ============================================================

void readAllSensors() {

  sensor.sensorFault = false;


  sensor.temperature =
    readTemperature();


  sensor.humidity =
    readHumidity();


  sensor.methane =
    readMethane();


  sensor.carbonMonoxide =
    readCarbonMonoxide();


  sensor.vibration =
    readVibration();


  readTilt(
    sensor.tiltX,
    sensor.tiltY
  );


  sensor.batteryVoltage =
    readBatteryVoltage();


  // ----------------------------------------------------------
  // Basic validation
  // ----------------------------------------------------------

  if (
    sensor.temperature < -100 ||
    sensor.temperature > 150
  ) {

    sensor.sensorFault = true;
  }


  if (
    sensor.humidity < 0 ||
    sensor.humidity > 100
  ) {

    sensor.sensorFault = true;
  }


  if (
    sensor.batteryVoltage < 2.8
  ) {

    deviceStatus =
      STATUS_LOW_BATTERY;
  }

  else if (sensor.sensorFault) {

    deviceStatus =
      STATUS_SENSOR_FAULT;
  }

  else {

    deviceStatus =
      STATUS_OK;
  }
}


// ============================================================
// STATUS TEXT
// ============================================================

String getStatusText() {

  switch (deviceStatus) {

    case STATUS_OK:
      return "OK";

    case STATUS_WARNING:
      return "WARNING";

    case STATUS_SENSOR_FAULT:
      return "SENSOR_FAULT";

    case STATUS_LOW_BATTERY:
      return "LOW_BATTERY";
  }

  return "UNKNOWN";
}


// ============================================================
// CREATE DATA PACKET
// ============================================================

String createPacket() {

  sequenceNumber++;


  String packet = "";


  packet += "DEVICE=";
  packet += DEVICE_ID;


  packet += ",SEQ=";
  packet += String(
    sequenceNumber
  );


  packet += ",TEMP=";
  packet += String(
    sensor.temperature,
    1
  );


  packet += ",HUM=";
  packet += String(
    sensor.humidity,
    1
  );


  packet += ",GAS_CH4=";
  packet += String(
    sensor.methane,
    2
  );


  packet += ",GAS_CO=";
  packet += String(
    sensor.carbonMonoxide,
    2
  );


  packet += ",VIB=";
  packet += String(
    sensor.vibration
  );


  packet += ",TILTX=";
  packet += String(
    sensor.tiltX,
    1
  );


  packet += ",TILTY=";
  packet += String(
    sensor.tiltY,
    1
  );


  packet += ",BAT=";
  packet += String(
    sensor.batteryVoltage,
    2
  );


  packet += ",STATUS=";
  packet += getStatusText();


  return packet;
}


// ============================================================
// TRANSMIT LoRa PACKET
// ============================================================

void transmitPacket(
  String packet
) {

  LoRa.beginPacket();

  LoRa.print(packet);

  LoRa.endPacket();


  Serial.println();
  Serial.println("----------------------------------------");
  Serial.println("DATA TRANSMITTED");
  Serial.println("----------------------------------------");

  Serial.println(packet);

  Serial.println("----------------------------------------");
}


// ============================================================
// HEARTBEAT
// ============================================================

void sendHeartbeat() {

  String heartbeat = "";

  heartbeat += "DEVICE=";
  heartbeat += DEVICE_ID;

  heartbeat += ",TYPE=HEARTBEAT";

  heartbeat += ",SEQ=";
  heartbeat += String(
    sequenceNumber
  );

  heartbeat += ",BAT=";
  heartbeat += String(
    sensor.batteryVoltage,
    2
  );

  heartbeat += ",STATUS=";
  heartbeat += getStatusText();


  LoRa.beginPacket();

  LoRa.print(
    heartbeat
  );

  LoRa.endPacket();


  Serial.println();

  Serial.println(
    "HEARTBEAT SENT:"
  );

  Serial.println(
    heartbeat
  );
}


// ============================================================
// LOCAL DEVICE WARNING
// ============================================================

void updateLocalWarning() {

  /*
    This function is deliberately kept separate from
    server/operator decisions.

    In a future certified system, local safety behavior
    must be determined by the actual safety engineering
    requirements.

    This prototype simply indicates a warning condition.
  */


  bool warning =
    sensor.sensorFault ||
    deviceStatus == STATUS_LOW_BATTERY;


  if (warning) {

    digitalWrite(
      BUZZER_PIN,
      HIGH
    );

  }

  else {

    digitalWrite(
      BUZZER_PIN,
      LOW
    );
  }
}


// ============================================================
// SERIAL DIAGNOSTICS
// ============================================================

void printSensorData() {

  Serial.println();
  Serial.println("SENSOR STATUS");
  Serial.println("----------------------------------------");

  Serial.print("Device ID: ");
  Serial.println(DEVICE_ID);

  Serial.print("Temperature: ");
  Serial.println(sensor.temperature);

  Serial.print("Humidity: ");
  Serial.println(sensor.humidity);

  Serial.print("CH4: ");
  Serial.println(sensor.methane);

  Serial.print("CO: ");
  Serial.println(sensor.carbonMonoxide);

  Serial.print("Vibration: ");
  Serial.println(sensor.vibration);

  Serial.print("Tilt X: ");
  Serial.println(sensor.tiltX);

  Serial.print("Tilt Y: ");
  Serial.println(sensor.tiltY);

  Serial.print("Battery: ");
  Serial.println(sensor.batteryVoltage);

  Serial.print("Status: ");
  Serial.println(getStatusText());

  Serial.println("----------------------------------------");
}


// ============================================================
// MAIN LOOP
// ============================================================

void loop() {

  unsigned long currentTime =
    millis();


  // ----------------------------------------------------------
  // Read sensors periodically
  // ----------------------------------------------------------

  if (
    currentTime - lastSensorRead
    >= SENSOR_INTERVAL
  ) {

    lastSensorRead =
      currentTime;


    // Read sensors
    readAllSensors();


    // Local device behavior
    updateLocalWarning();


    // Display information
    printSensorData();


    // Create packet
    String packet =
      createPacket();


    // Transmit packet
    transmitPacket(
      packet
    );
  }


  // ----------------------------------------------------------
  // Heartbeat
  // ----------------------------------------------------------

  if (
    currentTime - lastHeartbeat
    >= HEARTBEAT_INTERVAL
  ) {

    lastHeartbeat =
      currentTime;


    sendHeartbeat();
  }
}
