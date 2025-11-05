#!/bin/bash

# Quick Start Script for MPU6050 WebSocket Tester
# This script helps you get started quickly

echo "=================================="
echo "MPU6050 WebSocket Tester Setup"
echo "=================================="
echo ""

# Check if Python is installed
if ! command -v python3 &> /dev/null; then
    echo "❌ Python 3 is not installed. Please install Python 3 first."
    exit 1
fi

echo "✅ Python 3 found"

# Install Python dependencies
echo ""
echo "📦 Installing Python dependencies..."
cd python-server
pip install -r requirements.txt

if [ $? -eq 0 ]; then
    echo "✅ Python dependencies installed successfully"
else
    echo "❌ Failed to install Python dependencies"
    exit 1
fi

# Get local IP address
echo ""
echo "🌐 Detecting your PC's IP address..."
LOCAL_IP=$(hostname -I | awk '{print $1}')

if [ -z "$LOCAL_IP" ]; then
    echo "⚠️  Could not detect IP address automatically"
    echo "Please find your IP address manually using: ifconfig or ip addr"
else
    echo "✅ Your PC IP address: $LOCAL_IP"
fi

echo ""
echo "=================================="
echo "Next Steps:"
echo "=================================="
echo ""
echo "1. Configure ESP32:"
echo "   cd .."
echo "   idf.py menuconfig"
echo ""
echo "   Then navigate to 'MPU6050 Tester Configuration' and set:"
echo "   - WiFi SSID: Your WiFi network name"
echo "   - WiFi Password: Your WiFi password"
echo "   - WebSocket URI: ws://$LOCAL_IP:8765"
echo ""
echo "2. Build and flash ESP32:"
echo "   idf.py build"
echo "   idf.py flash monitor"
echo ""
echo "3. Start Python server (in another terminal):"
echo "   cd python-server"
echo "   python3 server.py"
echo ""
echo "4. Open web browser:"
echo "   http://localhost:8080"
echo "   or"
echo "   http://$LOCAL_IP:8080"
echo ""
echo "=================================="
echo "Hardware Connections:"
echo "=================================="
echo "MPU6050  →  ESP32"
echo "VCC      →  3.3V"
echo "GND      →  GND"
echo "SDA      →  GPIO 21"
echo "SCL      →  GPIO 22"
echo ""
echo "=================================="
