# MPU6050 WebSocket Tester for ESP32

Real-time MPU6050 sensor data acquisition and visualization system using ESP32 (ESP-IDF) and Python WebSocket server.

## 🚀 Features

- **ESP32 Application**:
  - I2C communication with MPU6050 sensor
  - WiFi connectivity with configurable credentials
  - WebSocket client for real-time data streaming
  - 50Hz sampling rate
  - Sends both raw and converted sensor data

- **Python Server**:
  - WebSocket server for receiving ESP32 data
  - Real-time signal processing with Butterworth filter
  - FFT (Fast Fourier Transform) analysis
  - Web interface with interactive graphs
  - Multi-axis visualization (X, Y, Z)

## 📋 Hardware Requirements

- ESP32 development board
- MPU6050 6-axis accelerometer/gyroscope sensor
- Jumper wires

## 🔌 Wiring Diagram

```
MPU6050          ESP32
--------        -------
VCC      →      3.3V
GND      →      GND
SDA      →      GPIO 21
SCL      →      GPIO 22
```

## 🛠️ ESP32 Setup

### 1. Configure the Project

```bash
idf.py menuconfig
```

Navigate to **"MPU6050 Tester Configuration"** and set:
- WiFi SSID
- WiFi Password
- WebSocket Server URI (e.g., `ws://192.168.1.100:8765`)

### 2. Build and Flash

```bash
idf.py build
idf.py flash monitor
```

## 🐍 Python Server Setup

### 1. Navigate to the server directory

```bash
cd python-server
```

### 2. Install dependencies

```bash
pip install -r requirements.txt
```

### 3. Run the server

```bash
python server.py
```

The server will start on:
- WebSocket (ESP32): `ws://0.0.0.0:8765`
- WebSocket (Web clients): `ws://0.0.0.0:8766`
- HTTP Server: `http://0.0.0.0:8080`

### 4. Access the web interface

Open your browser and navigate to:
```
http://localhost:8080
```

Or from another device:
```
http://YOUR_PC_IP:8080
```

## 📊 Visualization

The web interface displays:

1. **Real-time Info Panel**:
   - Current temperature
   - Sample rate
   - Data buffer size
   - Update rate

2. **Accelerometer Graphs**:
   - Raw data (red line)
   - Filtered data (cyan line)
   - FFT frequency spectrum

3. **Gyroscope Graphs**:
   - Raw data (red line)
   - Filtered data (cyan line)
   - FFT frequency spectrum

4. **Interactive Controls**:
   - Axis selection (X, Y, Z)
   - Real-time graph updates

## 🔧 Configuration

### ESP32 (via menuconfig)

- **I2C Pins**: GPIO 21 (SDA), GPIO 22 (SCL)
- **Sample Rate**: 50 Hz
- **Accelerometer Range**: ±4g
- **Gyroscope Range**: ±500°/s

### Python Server

Edit `server.py` to modify:
- `MAX_BUFFER_SIZE`: Number of samples to store (default: 500)
- Filter cutoff frequency: `cutoff = 5` (Hz)
- Sample rate: `fs = 50` (Hz)

## 📁 Project Structure

```
mpu6050-tester/
├── CMakeLists.txt
├── README.md
├── main/
│   ├── CMakeLists.txt
│   ├── Kconfig.projbuild
│   ├── main.c
│   ├── mpu6050.c
│   └── mpu6050.h
└── python-server/
    ├── README.md
    ├── requirements.txt
    ├── server.py
    └── templates/
        └── index.html
```

## 🔍 Troubleshooting

### ESP32 can't connect to WiFi
- Verify SSID and password in menuconfig
- Check if WiFi network is 2.4GHz (ESP32 doesn't support 5GHz)

### ESP32 can't connect to WebSocket server
- Verify server IP address in menuconfig
- Ensure Python server is running
- Check firewall settings on PC

### MPU6050 not detected
- Check wiring connections
- Verify I2C address (should be 0x68)
- Test with I2C scanner

### No data in web interface
- Check browser console for errors
- Verify WebSocket connection status
- Ensure ESP32 is sending data (check serial monitor)

## 📝 Data Format

ESP32 sends JSON data in this format:
```json
{
  "timestamp": 12345,
  "accel": {"x": 0.123, "y": -0.456, "z": 1.001},
  "gyro": {"x": 1.23, "y": -4.56, "z": 0.12},
  "temp": 25.3,
  "raw": {"ax": 1000, "ay": -3500, "az": 8192, "gx": 80, "gy": -300, "gz": 8}
}
```

## 🎯 Use Cases

- Motion detection and analysis
- Vibration monitoring
- Gesture recognition research
- IMU sensor characterization
- Signal processing education
- Frequency analysis of mechanical systems

## 📚 Technologies Used

- **ESP-IDF**: ESP32 framework
- **FreeRTOS**: Real-time operating system
- **WebSocket**: Real-time communication
- **Python**: Server-side processing
- **NumPy/SciPy**: Signal processing
- **Plotly.js**: Interactive visualization
- **HTML5/CSS3/JavaScript**: Web interface

## 📄 License

This project is open source and available for educational and research purposes.

## 🤝 Contributing

Feel free to submit issues, fork the repository, and create pull requests for any improvements.

## ⚡ Performance

- **Sampling Rate**: 50 Hz (20ms intervals)
- **Data Latency**: < 50ms
- **Buffer Size**: 500 samples (10 seconds)
- **Filter**: 4th order Butterworth, 5Hz cutoff

## 📧 Support

For issues and questions, please check the troubleshooting section or create an issue in the repository.
