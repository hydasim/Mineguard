# MineGuard ⛏️
### AI-Enabled Real-Time Mine Subsidence Monitoring, Prediction and Early Warning System

**MineGuard** is an AI-powered, IoT-based safety and monitoring ecosystem designed to improve underground coal mine safety through real-time sensor monitoring, intelligent anomaly detection, wireless communication, and emergency response coordination.

The system combines ESP32-based sensor nodes, LoRa wireless communication, AI-based anomaly detection, a centralized monitoring dashboard, and a worker emergency communication application to create a connected mine safety infrastructure.

---

## 1. The Problem

Underground coal mining involves several safety risks, including ground instability, roof movement, vibrations, environmental changes, and potential mine subsidence.

Conventional monitoring methods often depend on periodic inspections and manually collected measurements. These approaches can make it difficult to identify developing hazards continuously and communicate warnings quickly to personnel underground.

MineGuard aims to address these limitations by introducing an affordable, scalable, and intelligent monitoring system that continuously collects and analyses underground mine conditions.

## 2. Our Solution

MineGuard consists of five interconnected components:

1. **ESP32 Sensor Nodes:** Hardware units installed at different underground monitoring locations to collect environmental and ground movement data.
2. **LoRa Communication Network:** Enables wireless transmission of sensor readings from underground nodes to a surface gateway.
3. **AI Anomaly Detection:** Analyses incoming sensor data to identify unusual patterns and potentially hazardous conditions.
4. **Centralized Monitoring Dashboard:** Provides real-time sensor visualization, node monitoring, alerts, and location-based information.
5. **ResQ Worker Emergency Application:** Supports emergency communication and coordination during critical situations.

Together, these components aim to provide mine operators with better visibility into underground conditions and help improve emergency preparedness.

## 3. System Architecture

```text
       UNDERGROUND COAL MINE
                |
       +------------------+
       | ESP32 Sensor Node|
       +------------------+
                |
       +------------------+
       |   MPU6050        |
       |   DHT22          |
       |   Vibration      |
       +------------------+
                |
          LoRa 433 MHz
                |
                v
       +------------------+
       | Surface LoRa     |
       | Receiver/Gateway |
       +------------------+
                |
          Data Processing
                |
       +------------------+
       | Python Gateway   |
       | Serial Bridge    |
       +------------------+
                |
                v
       +------------------+
       | Firebase Realtime|
       | Database         |
       +------------------+
                |
         +------+------+
         |             |
         v             v
   +-----------+  +-----------+
   | AI Model  |  | Dashboard |
   | Anomaly   |  | Real-time |
   | Detection |  | Monitoring|
   +-----------+  +-----------+
         |             |
         +------+------+
                |
         Risk Notifications
                |
         +------+------+
         |             |
         v             v
    Mine Safety    ResQ Worker
    Personnel      Application
```

*The diagram represents the intended system workflow. Individual deployment configurations may differ.*

## 4. Hardware Components

Each monitoring node is designed around an ESP32 development board.

| Component | Purpose |
|---|---|
| ESP32 DevKit V1 | Main microcontroller |
| MPU6050 | Acceleration, inclination and movement monitoring |
| DHT22 | Temperature and humidity monitoring |
| Vibration Sensor | Detecting unusual vibration activity |
| LoRa 433 MHz Module | Long-range wireless communication |
| Buzzer | Local audible warning |
| Battery System | Independent underground power supply |

### Hardware Configuration

Current ESP32 and sensor connections:

| Component | ESP32 Pin |
|---|---|
| MPU6050 SDA | GPIO 21 |
| MPU6050 SCL | GPIO 22 |
| DHT22 Data | GPIO 4 |
| Vibration Sensor | GPIO 27 |
| Buzzer | GPIO 32 |

LoRa module connections:

| LoRa Pin | ESP32 Pin |
|---|---|
| NSS | GPIO 5 |
| SCK | GPIO 18 |
| MISO | GPIO 19 |
| MOSI | GPIO 23 |
| RESET | GPIO 14 |
| DIO0 | GPIO 26 |

The hardware architecture is designed to support multiple monitoring nodes distributed throughout underground mine sections.

**Development status:** One physical monitoring node has been built. Additional nodes are part of the planned scalable deployment.

## 5. ESP32 Firmware

The ESP32 firmware handles sensor communication, data acquisition, processing, and wireless transmission.

### Main Responsibilities

- Initialize and configure connected sensors.
- Collect acceleration and gyroscope readings.
- Monitor temperature and humidity.
- Read vibration sensor values.
- Prepare structured sensor data.
- Transmit collected readings through LoRa.
- Support configurable monitoring intervals.
- Provide local warning functionality where configured.

### Firmware Structure

```text
firmware/
├── underground_node/
│   ├── underground_node.ino
│   ├── sensor_config.h
│   ├── lora_config.h
│   └── README.md
│
└── surface_receiver/
    ├── surface_receiver.ino
    ├── receiver_config.h
    └── README.md
```

The underground node collects sensor measurements and transmits them to the surface receiver. The receiver forwards the information to the data processing gateway.

## 6. LoRa Communication Network

MineGuard uses LoRa technology operating at 433 MHz for communication between underground monitoring nodes and the surface receiver.

The primary objectives are:

- Long-distance wireless communication.
- Low-power data transmission.
- Reduced dependence on underground internet connectivity.
- Support for multiple monitoring locations.
- Reliable communication between underground hardware and surface infrastructure.

### Experimental Range

Initial physical communication tests produced the following results:

| Test Condition | Observed Range |
|---|---|
| Open environment, without obstacles | 4–5 km |
| Environment with obstacles | Approximately 1 km |

These are experimental observations, not guaranteed deployment ranges. Actual performance depends on antenna configuration, terrain, interference, installation conditions, and regulatory requirements.

## 7. AI-Based Anomaly Detection

The AI component is intended to analyse sensor readings and identify abnormal behaviour that may indicate potentially hazardous underground conditions.

Instead of relying exclusively on fixed threshold values, MineGuard aims to use sensor patterns and historical observations to support intelligent risk identification.

### Model Inputs

- Accelerometer readings.
- Gyroscope readings.
- Temperature measurements.
- Humidity measurements.
- Vibration readings.
- Historical sensor observations.

### AI Model Responsibilities

1. Process incoming sensor measurements.
2. Identify unusual patterns in sensor behaviour.
3. Calculate anomaly or risk scores.
4. Identify potentially abnormal underground conditions.
5. Provide information to the monitoring dashboard.
6. Support early warning and decision-making.

### Scheduled Blast Detection

Mining operations involve planned blasting activities that naturally generate vibrations.

MineGuard incorporates scheduled blast detection to distinguish known, planned blasting events from unexpected disturbances. This helps minimise false alarms and improves the reliability of anomaly monitoring.

### Proposed AI Directory

```text
ai-model/
├── dataset/
│   ├── normal/
│   └── anomalous/
│
├── preprocessing/
│   ├── data_cleaning.py
│   └── feature_extraction.py
│
├── training/
│   └── train_model.py
│
├── inference/
│   └── predict_anomaly.py
│
├── evaluation/
│   └── evaluate_model.py
│
├── models/
│   └── README.md
│
└── requirements.txt
```

*Note: This is the proposed repository organization. The actual model architecture, training dataset, evaluation metrics, and deployment method should be documented once finalized and validated. Anomaly scores should not be interpreted as certified predictions of mine collapse.*

## 8. Real-Time Monitoring Dashboard

MineGuard includes a centralized web-based dashboard designed to provide mine operators and authorized personnel with an overview of underground monitoring conditions.

### Proposed Dashboard Capabilities

- Real-time sensor readings.
- Monitoring node status.
- Temperature and humidity visualization.
- Ground movement and vibration monitoring.
- AI anomaly scores.
- Warning and alert notifications.
- Location-based monitoring.
- Historical sensor data.
- Individual node information.
- Emergency monitoring overview.

### Technology Stack

| Technology | Purpose |
|---|---|
| HTML, CSS, JavaScript | Dashboard interface |
| Firebase Realtime Database | Real-time data storage |
| Python | Gateway and data processing |
| AI Model | Anomaly detection |
| LoRa | Hardware communication |

The dashboard receives data through the centralized backend and presents it in an accessible format for monitoring and analysis.

## 9. ResQ – Worker Emergency Communication

MineGuard integrates ResQ, an emergency communication application, to extend its capabilities beyond environmental monitoring.

ResQ is an emergency-focused mobile application developed to support communication between citizens, volunteers, and authorized rescue personnel.

Within the MineGuard ecosystem, ResQ is intended to support emergency coordination during potentially dangerous situations.

### Key Capabilities

- Emergency SOS functionality.
- Location sharing.
- Emergency communication.
- Nearby emergency request visibility.
- Rescue coordination.
- Offline-first communication capabilities.
- Bluetooth-based communication support.

The integration aims to connect underground safety monitoring with emergency response coordination, helping improve communication during critical incidents.

**Technology:** Native Android application developed using Kotlin and Jetpack Compose.

## 10. Data Flow and Backend

The current data pipeline connects physical hardware with the cloud monitoring infrastructure.

```text
ESP32 Sensor Node
       |
       v
LoRa Wireless Transmission
       |
       v
Surface Receiver
       |
       v
Python Serial Bridge
       |
       v
Firebase Realtime Database
       |
       +----------------+
       |                |
       v                v
   AI Analysis      Web Dashboard
       |
       v
 Risk Assessment
       |
       v
 Alerts and Monitoring
```

A Python serial bridge, `bridge_com_to_firebase.py`, is used to transfer incoming serial telemetry into Firebase Realtime Database.

Current development configuration includes:
- Serial communication at 115200 baud.
- ESP32 serial connections through COM ports.
- Firebase Realtime Database.
- Python-based gateway processing.

## 11. Battery and Power Management

MineGuard is being designed for long-term operation in underground environments where regular charging and maintenance can be difficult.

The project explores low-power hardware configurations and long-life battery technologies, including Lithium Thionyl Chloride (Li-SOCl2) batteries.

Battery research has been completed, but extended real-world deployment testing is still pending.

The intended objective is to support continuous monitoring with minimal maintenance requirements.

## 12. Repository Structure

The proposed GitHub repository organization is:

```text
MineGuard/
│
├── firmware/
│   ├── underground_node/
│   └── surface_receiver/
│
├── gateway/
│   ├── bridge_com_to_firebase.py
│   └── requirements.txt
│
├── ai-model/
│   ├── dataset/
│   ├── preprocessing/
│   ├── training/
│   ├── inference/
│   └── models/
│
├── dashboard/
│   ├── index.html
│   ├── css/
│   ├── js/
│   └── assets/
│
├── worker-app/
│   ├── android/
│   └── README.md
│
├── documentation/
│   ├── architecture/
│   ├── hardware/
│   ├── research/
│   └── diagrams/
│
├── images/
│
├── LICENSE
├── CONTRIBUTING.md
└── README.md
```

## 13. Getting Started

### Prerequisites

- Arduino IDE or compatible ESP32 development environment.
- ESP32 development board.
- Compatible LoRa modules.
- MPU6050, DHT22 and vibration sensors.
- Python 3.
- Firebase project and Realtime Database.
- Android Studio for the worker application.

### Firmware Setup

1. Clone the repository.
2. Open the required firmware project in Arduino IDE.
3. Install the necessary sensor and LoRa libraries.
4. Configure the hardware pin assignments.
5. Connect the ESP32 board.
6. Select the correct board and serial port.
7. Upload the firmware.

### Gateway Setup

```bash
git clone <repository-url>
cd MineGuard
```

Install the Python dependencies:

```bash
pip install -r gateway/requirements.txt
```

Configure the Firebase credentials and serial port before running the gateway.

```bash
python gateway/bridge_com_to_firebase.py
```

### Dashboard Setup

Configure Firebase connection settings using your own project credentials. Open the dashboard through a local development server or your chosen hosting platform.

### Worker Application Setup

Open the Android project in Android Studio, configure the required application services, and build the application for a compatible Android device.

## 14. Current Development Status

| Component | Development Status |
|---|---|
| ESP32 monitoring node | <badge color="success">Built</badge> |
| Sensor integration | <badge color="success">Implemented</badge> |
| LoRa communication | <badge color="success">Physically tested</badge> |
| Scheduled blast detection | <badge color="success">Implemented and tested</badge> |
| Firebase data pipeline | <badge color="success">Integrated</badge> |
| Monitoring dashboard | <badge color="info">Under development</badge> |
| AI anomaly detection | <badge color="info">Under development</badge> |
| Multiple-node deployment | <badge color="warning">Planned</badge> |
| ResQ integration | <badge color="info">Integrated</badge> |
| Long-life battery deployment | <badge color="warning">Research completed; testing pending</badge> |

## 15. Future Scope

Future development will focus on:

- Deploying multiple underground monitoring nodes.
- Improving AI models using larger and more representative datasets.
- Developing more advanced subsidence prediction capabilities.
- Improving sensor calibration and anomaly detection accuracy.
- Implementing intelligent risk classification.
- Expanding the monitoring dashboard.
- Strengthening ResQ integration.
- Optimizing battery life and power consumption.
- Conducting extensive underground field testing.
- Exploring large-scale deployment across underground coal mines.

## 16. Research and Innovation

MineGuard explores the combination of low-cost IoT hardware, long-range wireless communication, intelligent anomaly detection, and emergency response technology for underground mine safety.

The project also investigates practical deployment challenges, including underground communication limitations, sensor reliability, false alarms during scheduled blasting, and long-term power requirements.

Its objective is to develop a scalable monitoring architecture that can be adapted to different underground mining environments.

## 17. Disclaimer

MineGuard is a research and development project. Its monitoring and anomaly detection capabilities are intended to support mine safety personnel and should not replace certified mine safety equipment, statutory inspections, established emergency procedures, or professional engineering assessments.

All deployment decisions require appropriate calibration, validation, testing, and regulatory approval.

## 18. Team and Acknowledgements

**Project:** MineGuard

**Problem Statement:** SIH PS26025 – AI Enabled Low Cost Real Time Mine Subsidence Monitoring, Prediction and Early Warning System for Underground Coal Mines in India.

**Team:** GearByte

We are working towards making underground mining safer through accessible technology, intelligent monitoring, and connected emergency response systems.

---

**Building safer mines through intelligent technology.**

