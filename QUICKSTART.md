# 🚀 Quick Start Guide

## Step 1: Setup Python Environment

```bash
./setup.sh
```

This will install all Python dependencies automatically.

## Step 2: Configure ESP32

```bash
idf.py menuconfig
```

Navigate to **"MPU6050 Tester Configuration"** and configure:
- **WiFi SSID**: Your WiFi network name
- **WiFi Password**: Your WiFi password  
- **WebSocket URI**: `ws://YOUR_PC_IP:8765` (replace YOUR_PC_IP with your computer's IP address)

💡 **Tip**: Run `hostname -I | awk '{print $1}'` to find your PC's IP address

## Step 3: Build and Flash ESP32

```bash
idf.py build
idf.py flash monitor
```

## Step 4: Start Python Server

In a new terminal:

```bash
cd python-server
./start_server.sh
```

Or manually:

```bash
cd python-server
python3 server.py
```

## Step 5: Open Web Interface

Open your browser and go to:
- **Local**: http://localhost:8080
- **Network**: http://YOUR_PC_IP:8080

---

## 📊 What You'll See

The web interface displays:

1. **Real-time statistics**: Temperature, sample rate, data points, update rate
2. **Accelerometer graphs**: Raw vs filtered data for X/Y/Z axes
3. **Gyroscope graphs**: Raw vs filtered data for X/Y/Z axes
4. **FFT graphs**: Frequency spectrum analysis for both sensors

## 🔧 Hardware Connections

```
MPU6050  →  ESP32
VCC      →  3.3V
GND      →  GND
SDA      →  GPIO 21
SCL      →  GPIO 22
```

## 📡 Network Ports

- **8765**: WebSocket for ESP32 data
- **8766**: WebSocket for web clients
- **8080**: HTTP web interface

## 🐛 Troubleshooting

### ESP32 won't connect to WiFi
- Double-check SSID and password
- Ensure 2.4GHz WiFi (ESP32 doesn't support 5GHz)

### Can't connect to WebSocket server
- Verify PC IP address is correct
- Check that Python server is running
- Disable firewall temporarily to test

### MPU6050 not detected
- Check all wire connections
- Verify power (3.3V, not 5V)
- Try different I2C pins if needed

### No graphs showing
- Check browser console (F12) for errors
- Verify WebSocket connection status
- Ensure ESP32 is streaming data (check serial monitor)

---

## 📝 File Overview

### ESP32 Code
- `main/main.c` - Main application with WiFi and WebSocket
- `main/mpu6050.c/h` - MPU6050 I2C driver
- `main/Kconfig.projbuild` - Configuration menu

### Python Server
- `python-server/server.py` - WebSocket and HTTP server
- `python-server/templates/index.html` - Web visualization interface
- `python-server/requirements.txt` - Python dependencies

---

## 🎯 Sample Rate Configuration

Default: **50 Hz** (20ms interval)

To change, edit in `main.c`:
```c
vTaskDelay(pdMS_TO_TICKS(20));  // Change 20 to desired interval in ms
```

And update in `server.py`:
```python
self.fs = 50  # Sample rate in Hz
```

---

## 📈 Filter Configuration

Default: **5 Hz cutoff**, **4th order Butterworth**

To change, edit in `server.py`:
```python
self.cutoff = 5  # Cutoff frequency (Hz)
self.order = 4   # Filter order
```

---

**Enjoy your real-time sensor visualization! 🎉**
