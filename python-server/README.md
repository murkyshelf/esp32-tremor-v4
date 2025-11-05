# MPU6050 Python Server

This Python server receives real-time MPU6050 sensor data from an ESP32 via WebSocket and provides a web interface for visualization.

## Features

- **Real-time data reception** from ESP32 via WebSocket
- **Signal processing**: Low-pass Butterworth filter for noise reduction
- **FFT analysis**: Frequency domain visualization of sensor data
- **Web interface**: Interactive graphs using Plotly.js
- **Multi-axis support**: View X, Y, or Z axis data independently

## Installation

1. Install Python dependencies:
```bash
pip install -r requirements.txt
```

## Usage

1. Start the server:
```bash
python server.py
```

2. The server will start:
   - WebSocket server for ESP32 on port **8765**
   - WebSocket server for web clients on port **8766**
   - HTTP server for web interface on port **8080**

3. Open your web browser and navigate to:
```
http://localhost:8080
```

or from another device on the same network:
```
http://YOUR_PC_IP:8080
```

## Configuration

Make sure your ESP32 is configured to connect to the correct server IP address in `menuconfig`.

## Server Architecture

- **server.py**: Main WebSocket and HTTP server
- **templates/index.html**: Web interface with real-time graphs

## Data Flow

```
ESP32 (MPU6050) → WebSocket (port 8765) → Python Server → Processing
                                              ↓
                                    WebSocket (port 8766)
                                              ↓
                                    Web Browser (HTTP 8080)
```

## Visualization Features

- **Raw Data**: Unfiltered sensor readings
- **Filtered Data**: Butterworth low-pass filtered data (5Hz cutoff)
- **FFT Graphs**: Frequency spectrum analysis
- **Real-time Updates**: Live streaming at 50Hz
