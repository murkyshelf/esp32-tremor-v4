#!/bin/bash

# Start the Python WebSocket Server

echo "🚀 Starting MPU6050 WebSocket Server..."
echo ""

cd "$(dirname "$0")"

# Check if dependencies are installed
python3 -c "import websockets, aiohttp, numpy, scipy" 2>/dev/null

if [ $? -ne 0 ]; then
    echo "⚠️  Some dependencies are missing. Installing..."
    pip install -r requirements.txt
fi

# Get local IP
LOCAL_IP=$(hostname -I | awk '{print $1}')

echo "=================================="
echo "Server Information:"
echo "=================================="
echo "WebSocket (ESP32):     ws://0.0.0.0:8765"
echo "WebSocket (Web):       ws://0.0.0.0:8766"
echo "HTTP Server:           http://0.0.0.0:8080"
echo ""
echo "Access web interface at:"
echo "  Local:  http://localhost:8080"
if [ ! -z "$LOCAL_IP" ]; then
    echo "  Network: http://$LOCAL_IP:8080"
fi
echo "=================================="
echo ""
echo "Configure your ESP32 to connect to: ws://$LOCAL_IP:8765"
echo ""
echo "Press Ctrl+C to stop the server"
echo ""

python3 server.py
