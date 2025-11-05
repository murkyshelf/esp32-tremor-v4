#!/usr/bin/env python3
"""
WebSocket Server for MPU6050 Data
Receives sensor data from ESP32 and serves a web interface for visualization
"""

import asyncio
import websockets
import json
import numpy as np
from scipy import signal
from collections import deque
from aiohttp import web
import aiohttp_cors
import logging

# Configure logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

# Data buffer to store recent sensor readings
MAX_BUFFER_SIZE = 500  # Store last 500 samples (10 seconds at 50Hz)

class SensorDataProcessor:
    def __init__(self):
        # Buffers for raw data
        self.timestamps = deque(maxlen=MAX_BUFFER_SIZE)
        self.accel_x = deque(maxlen=MAX_BUFFER_SIZE)
        self.accel_y = deque(maxlen=MAX_BUFFER_SIZE)
        self.accel_z = deque(maxlen=MAX_BUFFER_SIZE)
        self.gyro_x = deque(maxlen=MAX_BUFFER_SIZE)
        self.gyro_y = deque(maxlen=MAX_BUFFER_SIZE)
        self.gyro_z = deque(maxlen=MAX_BUFFER_SIZE)
        self.temp = deque(maxlen=MAX_BUFFER_SIZE)
        
        # Butterworth filter parameters
        self.fs = 50  # Sample rate (Hz)
        self.cutoff = 5  # Cutoff frequency (Hz)
        self.order = 4
        self.b, self.a = signal.butter(self.order, self.cutoff, fs=self.fs, btype='low')
        
        # Connected web clients
        self.web_clients = set()
    
    def add_data(self, data):
        """Add new sensor data to buffers"""
        self.timestamps.append(data['timestamp'])
        self.accel_x.append(data['accel']['x'])
        self.accel_y.append(data['accel']['y'])
        self.accel_z.append(data['accel']['z'])
        self.gyro_x.append(data['gyro']['x'])
        self.gyro_y.append(data['gyro']['y'])
        self.gyro_z.append(data['gyro']['z'])
        self.temp.append(data['temp'])
    
    def apply_filter(self, data_array):
        """Apply low-pass Butterworth filter to data"""
        if len(data_array) < self.order * 3:
            return data_array
        
        try:
            filtered = signal.filtfilt(self.b, self.a, data_array)
            return filtered.tolist()
        except:
            return data_array
    
    def compute_fft(self, data_array):
        """Compute FFT of data"""
        if len(data_array) < 32:  # Need minimum samples for FFT
            return [], []
        
        # Apply window function
        window = signal.windows.hann(len(data_array))
        windowed_data = np.array(data_array) * window
        
        # Compute FFT
        fft_values = np.fft.rfft(windowed_data)
        fft_freq = np.fft.rfftfreq(len(data_array), 1/self.fs)
        fft_magnitude = np.abs(fft_values)
        
        return fft_freq.tolist(), fft_magnitude.tolist()
    
    def get_processed_data(self):
        """Get raw, filtered, and FFT data"""
        if len(self.timestamps) == 0:
            return None
        
        # Convert to numpy arrays
        accel_x_array = list(self.accel_x)
        accel_y_array = list(self.accel_y)
        accel_z_array = list(self.accel_z)
        gyro_x_array = list(self.gyro_x)
        gyro_y_array = list(self.gyro_y)
        gyro_z_array = list(self.gyro_z)
        
        # Apply filters
        accel_x_filtered = self.apply_filter(accel_x_array)
        accel_y_filtered = self.apply_filter(accel_y_array)
        accel_z_filtered = self.apply_filter(accel_z_array)
        gyro_x_filtered = self.apply_filter(gyro_x_array)
        gyro_y_filtered = self.apply_filter(gyro_y_array)
        gyro_z_filtered = self.apply_filter(gyro_z_array)
        
        # Compute FFTs
        accel_x_fft_freq, accel_x_fft_mag = self.compute_fft(accel_x_array)
        gyro_x_fft_freq, gyro_x_fft_mag = self.compute_fft(gyro_x_array)
        
        return {
            'timestamps': list(self.timestamps),
            'raw': {
                'accel': {
                    'x': accel_x_array,
                    'y': accel_y_array,
                    'z': accel_z_array
                },
                'gyro': {
                    'x': gyro_x_array,
                    'y': gyro_y_array,
                    'z': gyro_z_array
                }
            },
            'filtered': {
                'accel': {
                    'x': accel_x_filtered,
                    'y': accel_y_filtered,
                    'z': accel_z_filtered
                },
                'gyro': {
                    'x': gyro_x_filtered,
                    'y': gyro_y_filtered,
                    'z': gyro_z_filtered
                }
            },
            'fft': {
                'accel_x': {
                    'freq': accel_x_fft_freq,
                    'magnitude': accel_x_fft_mag
                },
                'gyro_x': {
                    'freq': gyro_x_fft_freq,
                    'magnitude': gyro_x_fft_mag
                }
            },
            'temp': list(self.temp)[-1] if self.temp else 0
        }

# Global data processor
data_processor = SensorDataProcessor()

# WebSocket handler for ESP32 data
async def esp32_handler(websocket):
    """Handle incoming data from ESP32"""
    logger.info(f"✅ ESP32 connected from {websocket.remote_address}")
    message_count = 0
    
    try:
        async for message in websocket:
            try:
                data = json.loads(message)
                data_processor.add_data(data)
                message_count += 1
                
                # Log every 25 messages (0.5 seconds at 50Hz)
                if message_count % 25 == 0:
                    logger.info(f"📊 Received message #{message_count} - Timestamp: {data.get('timestamp')}, "
                               f"Accel: ({data['accel']['x']:.3f}, {data['accel']['y']:.3f}, {data['accel']['z']:.3f}), "
                               f"Temp: {data.get('temp'):.2f}°C")
                
                # Broadcast to all web clients
                if data_processor.web_clients:
                    processed_data = data_processor.get_processed_data()
                    if processed_data:
                        message_to_send = json.dumps(processed_data)
                        # Send to all connected web clients
                        websockets.broadcast(data_processor.web_clients, message_to_send)
                        
            except json.JSONDecodeError:
                logger.error("❌ Invalid JSON received")
            except Exception as e:
                logger.error(f"❌ Error processing data: {e}")
    
    except websockets.exceptions.ConnectionClosed:
        logger.info(f"❌ ESP32 disconnected (received {message_count} messages total)")

# WebSocket handler for web clients
async def web_client_handler(websocket):
    """Handle web client connections"""
    logger.info(f"Web client connected from {websocket.remote_address}")
    data_processor.web_clients.add(websocket)
    
    try:
        # Send initial data
        processed_data = data_processor.get_processed_data()
        if processed_data:
            await websocket.send(json.dumps(processed_data))
        
        # Keep connection alive and handle incoming messages
        async for message in websocket:
            # Echo back or handle commands if needed
            pass
    
    except websockets.exceptions.ConnectionClosed:
        logger.info("Web client disconnected")
    finally:
        data_processor.web_clients.remove(websocket)

# HTTP server for serving the web interface
async def handle_index(request):
    """Serve the main HTML page"""
    with open('templates/index.html', 'r') as f:
        html_content = f.read()
    return web.Response(text=html_content, content_type='text/html')

async def handle_data(request):
    """API endpoint to get current processed data"""
    processed_data = data_processor.get_processed_data()
    if processed_data:
        return web.json_response(processed_data)
    else:
        return web.json_response({'error': 'No data available'}, status=404)

async def start_http_server():
    """Start HTTP server for web interface"""
    app = web.Application()
    
    # Setup CORS
    cors = aiohttp_cors.setup(app, defaults={
        "*": aiohttp_cors.ResourceOptions(
            allow_credentials=True,
            expose_headers="*",
            allow_headers="*",
        )
    })
    
    # Add routes
    cors.add(app.router.add_get('/', handle_index))
    cors.add(app.router.add_get('/api/data', handle_data))
    
    runner = web.AppRunner(app)
    await runner.setup()
    site = web.TCPSite(runner, '0.0.0.0', 8080)
    await site.start()
    logger.info("HTTP server started on http://0.0.0.0:8080")

async def main():
    """Main function to start all servers"""
    # Start HTTP server
    await start_http_server()
    
    # Start WebSocket servers
    # Port 8765 for ESP32 data
    esp32_server = await websockets.serve(esp32_handler, "0.0.0.0", 8765)
    logger.info("WebSocket server for ESP32 started on ws://0.0.0.0:8765")
    
    # Port 8766 for web clients
    web_client_server = await websockets.serve(web_client_handler, "0.0.0.0", 8766)
    logger.info("WebSocket server for web clients started on ws://0.0.0.0:8766")
    
    logger.info("All servers running. Press Ctrl+C to stop.")
    
    # Keep running
    await asyncio.Future()

if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        logger.info("Server stopped by user")
