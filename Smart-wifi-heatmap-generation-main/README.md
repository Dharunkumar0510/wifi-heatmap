# WiFi Heatmap Generator - SignalScape

A comprehensive ESP32-based WiFi signal strength mapping and visualization tool with real-time analytics dashboard.

## 📋 Overview

SignalScape is an IoT device that creates detailed WiFi coverage heatmaps by combining motion sensing, compass navigation, and signal strength measurements. It features a beautiful web-based analytics dashboard with atmospheric gradient visualization.

## ✨ Features

- 🗺️ **Real-time WiFi Heatmap Generation** - Dynamic signal strength mapping with Gaussian blur interpolation
- 📊 **Analytics Dashboard** - Coverage statistics, dead zone detection, and optimization recommendations
- 🧭 **Motion Tracking** - MPU6050 accelerometer + QMC5883L compass for precise position tracking
- 📱 **Captive Portal** - Easy setup via WiFi access point
- 🎨 **Atmospheric Visualization** - Beautiful gradient-based heatmap rendering
- 📈 **Live Statistics** - Coverage percentage, mean RSSI, sample count, and recommendations

## 🛠️ Hardware Requirements

| Component           | Model                 | Purpose                                   |
| ------------------- | --------------------- | ----------------------------------------- |
| **Microcontroller** | ESP32 Dev Module      | Main processing unit with WiFi capability |
| **Display**         | SSD1306 OLED (128x64) | Status and sample count display           |
| **Accelerometer**   | MPU6050               | Motion detection for step counting        |
| **Compass**         | QMC5883L              | Heading direction for position tracking   |
| **Button**          | Push Button (GPIO 25) | State control and data collection trigger |

### Pin Configuration

```
I2C Bus:
- SDA: GPIO 21
- SCL: GPIO 22

Button:
- GPIO 25 (INPUT_PULLUP)
```

## 📦 Dependencies

Add these libraries to your `platformio.ini`:

```ini
lib_deps =
    adafruit/Adafruit GFX Library@^1.11.9
    adafruit/Adafruit SSD1306@^2.5.10
    electroniccats/MPU6050@^0.6.0
    mprograms/QMC5883LCompass@^1.2.3
```

## 🚀 Getting Started

### 1. Hardware Setup

1. Connect the SSD1306 OLED display to I2C pins (SDA: 21, SCL: 22)
2. Connect the MPU6050 accelerometer to the same I2C bus
3. Connect the QMC5883L compass to the same I2C bus
4. Connect a push button to GPIO 25 (with internal pullup)

### 2. Software Installation

```bash
# Clone the repository
git clone <repository-url>
cd wifi_heatmap

# Build and upload using PlatformIO
pio run -t upload

# Monitor serial output
pio device monitor -b 115200
```

### 3. Usage Workflow

1. **Power On** - Device creates "SignalScape" WiFi access point
2. **Connect** - Join the SignalScape network from your phone/laptop
3. **Select Network** - Browser opens automatically to captive portal
4. **Choose Target WiFi** - Select the network you want to map
5. **Start Mapping** - Press the hardware button to begin data collection
6. **Walk Around** - Move through the area while device collects samples
7. **Stop Collection** - Press button again when complete
8. **Generate Heatmap** - Click "Generate" button in the web interface
9. **Analyze Results** - View coverage statistics and recommendations

## 🎯 Operating States

| State        | Description                    | LED Display       |
| ------------ | ------------------------------ | ----------------- |
| **IDLE**     | Waiting for network selection  | "IDLE"            |
| **READY**    | Network selected, ready to map | "READY"           |
| **MAPPING**  | Actively collecting samples    | "MAPPING" + count |
| **FINISHED** | Collection complete            | "DONE" + count    |

## 📊 Web Dashboard Features

### Analytics Metrics

- **Coverage Percentage** - Areas with RSSI > -70 dBm
- **Dead Zone Percentage** - Areas with RSSI < -80 dBm
- **Mean RSSI** - Average signal strength
- **Sample Count** - Total measurements collected
- **Smart Recommendations** - AI-driven optimization suggestions

### Visualization Features

- Atmospheric gradient color mapping
- Gaussian blur interpolation (3.5px radius)
- Isoline contouring at -50, -60, -70, -80 dBm
- Sample point overlay with glow effect
- Dual-layer composite rendering (screen + overlay)

## 🎨 Color Gradient Scale

The heatmap uses an atmospheric gradient:

| RSSI Range  | Color            | Interpretation   |
| ----------- | ---------------- | ---------------- |
| -50 to -55  | 🟡 Bright Yellow | Excellent Signal |
| -55 to -65  | 🟢 Green-Yellow  | Very Good        |
| -65 to -75  | 🔵 Blue-Green    | Good             |
| -75 to -85  | 🟣 Blue-Purple   | Weak             |
| -85 to -100 | 🔴 Dark Purple   | Very Weak        |

## 🔧 Configuration

### Key Parameters in `src/main.cpp`:

```cpp
#define BUTTON_PIN 25           // Hardware button GPIO
#define DNS_PORT 53             // Captive portal DNS port
float stepLength = 0.7;         // Distance per step (meters)
int maxSamples = 1200;          // Maximum sample count
float gaussianRadius = 3.5;     // Heatmap blur radius
```

### WiFi Settings:

```cpp
const char *apName = "SignalScape";  // Access point name
```

## 📡 API Endpoints

| Endpoint           | Method | Description                                  |
| ------------------ | ------ | -------------------------------------------- |
| `/`                | GET    | Main dashboard HTML                          |
| `/networks`        | GET    | Returns JSON list of available WiFi networks |
| `/set?ssid=<name>` | GET    | Select target network for mapping            |
| `/data`            | GET    | Returns collected sample data as JSON        |

### Example API Response (`/data`):

```json
{
  "samples": [
    { "x": 0.0, "y": 0.0, "rssi": -45 },
    { "x": 0.7, "y": 0.3, "rssi": -52 },
    { "x": 1.2, "y": 0.8, "rssi": -58 }
  ]
}
```

## 🧮 Algorithm Details

### Position Tracking

- Uses MPU6050 accelerometer magnitude to detect steps (threshold: 1.2g)
- QMC5883L compass provides heading direction
- Dead reckoning: `position += stepLength × [cos(heading), sin(heading)]`

### Signal Interpolation

- Inverse distance weighting (IDW) with Gaussian falloff
- Search radius: 15 meters
- Weight function: `exp(-distance² / 20)`

### Filtering

- RSSI threshold: -95 dBm (weaker signals ignored)
- 3-sample averaging per measurement point
- 30ms delay between RSSI reads

## 🐛 Troubleshooting

| Issue                         | Solution                                             |
| ----------------------------- | ---------------------------------------------------- |
| **Display not working**       | Check I2C address (0x3C), verify SDA/SCL connections |
| **Compass calibration**       | Move device in figure-8 pattern before mapping       |
| **No WiFi networks shown**    | Ensure you're in range of 2.4GHz networks            |
| **Erratic position tracking** | Calibrate MPU6050, ensure steady walking pace        |
| **Browser doesn't redirect**  | Manually visit `http://192.168.4.1`                  |

## 📈 Performance

- **Sample Rate**: ~3 samples/second during mapping
- **Maximum Samples**: 1200 data points
- **Memory Usage**: ~60KB for sample storage
- **Battery Life**: ~4-6 hours (2000mAh battery, typical)

## 🔐 Security Note

This device creates an **open WiFi access point** for ease of use. For production deployments, consider adding WPA2 authentication.

## 📄 License

This project is open source. See LICENSE file for details.

## 🤝 Contributing

Contributions are welcome! Please submit pull requests or open issues for bugs and feature requests.

## 📞 Support

For questions or issues, please open a GitHub issue or contact the development team.

---

**Made with ❤️ for better WiFi coverage**
