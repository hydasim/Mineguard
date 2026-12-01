#include <SPI.h>
#include <LoRa.h>

// =====================================================
// LoRa Ra-02
// =====================================================

#define LORA_SCK 18
#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_SS 5
#define LORA_RST 14
#define LORA_DIO0 26


// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(115200);

  delay(1000);


  Serial.println();
  Serial.println("================================");
  Serial.println("     MINE SAFETY RECEIVER");
  Serial.println("================================");


  // ---------------------------------------------------
  // Start SPI
  // ---------------------------------------------------

  SPI.begin(
    LORA_SCK,
    LORA_MISO,
    LORA_MOSI,
    LORA_SS
  );


  // ---------------------------------------------------
  // Configure LoRa pins
  // ---------------------------------------------------

  LoRa.setPins(
    LORA_SS,
    LORA_RST,
    LORA_DIO0
  );


  // ---------------------------------------------------
  // Start LoRa at 433 MHz
  // ---------------------------------------------------

  if (!LoRa.begin(433E6)) {

    Serial.println(
      "ERROR: LoRa initialization failed!"
    );

    while (true) {
      delay(1000);
    }
  }


  // ---------------------------------------------------
  // LoRa settings
  // MUST MATCH SURFACE DEVICE
  // ---------------------------------------------------

  LoRa.setSpreadingFactor(7);

  LoRa.setSignalBandwidth(125E3);

  LoRa.setCodingRate4(5);

  LoRa.enableCrc();


  Serial.println(
    "LoRa initialized successfully."
  );

  Serial.println();

  Serial.println(
    "Waiting for surface device data..."
  );

  Serial.println();
}


// =====================================================
// LOOP
// =====================================================

void loop() {

  int packetSize = LoRa.parsePacket();


  if (packetSize) {

    String data = "";


    // -------------------------------------------------
    // Read packet
    // -------------------------------------------------

    while (LoRa.available()) {

      data += (char)LoRa.read();
    }


    // -------------------------------------------------
    // Display received data
    // -------------------------------------------------

    Serial.println(
      "--------------------------------"
    );

    Serial.println(
      "DATA RECEIVED FROM SURFACE"
    );

    Serial.println(
      "--------------------------------"
    );

    Serial.println(data);


    // -------------------------------------------------
    // Signal information
    // -------------------------------------------------

    Serial.print("RSSI: ");

    Serial.print(
      LoRa.packetRssi()
    );

    Serial.println(" dBm");


    Serial.print("SNR: ");

    Serial.print(
      LoRa.packetSnr()
    );

    Serial.println(" dB");


    Serial.println();
  }
}
