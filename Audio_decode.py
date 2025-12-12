import soundcard as sc
import numpy as np
import serial
import warnings
from collections import deque

# Ignore minor warnings about discontinuities
warnings.filterwarnings("ignore", category=sc.SoundcardRuntimeWarning)

# ------------------------------
# ESP32 Bluetooth COM port
# ------------------------------
SERIAL_PORT = 'COM4'               
BAUD = 115200

# ------------------------------
# Audio capture settings
# ------------------------------
BLOCK = 2048
SR = 44100

# ------------------------------
# Audio processing settings
# ------------------------------
RMS_MULTIPLIER = 5000  # Adjust this to change sensitivity
SMOOTHING_WINDOW = 3   # Number of frames to average (reduces jitter)

# ------------------------------
# Select Bluetooth A2DP speaker
# ------------------------------
bt_speaker_name = "Speakers (SC-UA3)"  

try:
    bt_speaker = sc.get_speaker(bt_speaker_name)
    print(f"✓ Using output device: {bt_speaker.name}")
except Exception as e:
    print(f"✗ Error finding speaker '{bt_speaker_name}': {e}")
    print("\nAvailable speakers:")
    for spk in sc.all_speakers():
        print(f"  - {spk.name}")
    exit(1)

# Get loopback mic for that speaker
try:
    loopback_mic = sc.get_microphone(bt_speaker.name, include_loopback=True)
    print(f"✓ Using loopback mic: {loopback_mic.name}")
except Exception as e:
    print(f"✗ Error accessing loopback: {e}")
    exit(1)

# ------------------------------
# Stream audio levels to ESP32
# ------------------------------
def calculate_audio_level(data):
    """Calculate audio level using RMS (Root Mean Square)"""
    # Handle multi-channel audio (stereo -> mono)
    if data.ndim > 1:
        data = np.mean(data, axis=1)
    
    # Calculate RMS
    rms = np.sqrt(np.mean(data**2))
    
    # Scale and clamp to 0-255
    level = int(min(255, max(0, rms * RMS_MULTIPLIER)))
    
    return level

try:
    with serial.Serial(SERIAL_PORT, BAUD, timeout=1) as ser:
        print(f"✓ Connected to ESP32 on {SERIAL_PORT}")
        
        # Smoothing buffer
        level_buffer = deque(maxlen=SMOOTHING_WINDOW)
        
        with loopback_mic.recorder(samplerate=SR, blocksize=BLOCK) as rec:
            print("🎵 Streaming Bluetooth speaker audio levels to ESP32...")
            print("   Press Ctrl+C to stop\n")
            
            frame_count = 0
            
            while True:
                try:
                    # Record audio block
                    data = rec.record(numframes=BLOCK)
                    
                    # Calculate level
                    level = calculate_audio_level(data)
                    
                    # Apply smoothing
                    level_buffer.append(level)
                    smoothed_level = int(np.mean(level_buffer))
                    
                    # Send to ESP32
                    ser.write(bytes([smoothed_level]))
                    
                    # Print update every 10 frames (~460ms) to reduce console spam
                    frame_count += 1
                    if frame_count % 10 == 0:
                        bar_length = smoothed_level // 5  # Scale for display
                        bar = '█' * bar_length
                        print(f"Level: {smoothed_level:3d} │{bar:<51}│", end='\r')
                    
                except serial.SerialException as e:
                    print(f"\n✗ Serial error: {e}")
                    print("ESP32 may be disconnected")
                    break
                    
except KeyboardInterrupt:
    print("\n\n✓ Streaming stopped by user")
    
except serial.SerialException as e:
    print(f"\n✗ Could not open {SERIAL_PORT}: {e}")
    print("Make sure:")
    print("  1. ESP32 is connected")
    print("  2. Correct COM port is specified")
    print("  3. No other program is using the port")
    
except Exception as e:
    print(f"\n✗ Unexpected error: {e}")
    
finally:
    print("✓ Cleanup complete")