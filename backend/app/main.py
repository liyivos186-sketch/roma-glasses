"""
AI Glasses Backend - Main Application

A FastAPI-based backend for processing sensor data from AI glasses,
running AI analysis, managing memory, and generating responses.
"""

from fastapi import FastAPI, UploadFile, File, Header, HTTPException, Depends
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles
from fastapi.responses import JSONResponse, StreamingResponse
import asyncio
import io
import os
import uuid
from datetime import datetime
from typing import Optional, List
import json

from app.db.database import init_db, get_db
from app.models.event import Event, EventCreate
from app.models.device import Device, DeviceTelemetry
from app.services.speech_to_text import transcribe_audio
from app.services.vision import analyze_image
from app.services.llm import generate_response
from app.services.tts import text_to_speech
from app.services.memory import store_memory, query_context

app = FastAPI(
    title="AI Glasses Backend",
    description="Edge/Cloud backend for AI Glasses sensor bridge",
    version="1.0.0"
)

# CORS middleware for dashboard
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],  # Configure appropriately for production
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# Storage paths
UPLOAD_DIR = os.getenv("UPLOAD_DIR", "./uploads")
os.makedirs(UPLOAD_DIR, exist_ok=True)

# ============================================================================
# STARTUP EVENTS
# ============================================================================
@app.on_event("startup")
async def startup_event():
    """Initialize database and services on startup."""
    await init_db()
    print("=== AI Glasses Backend Started ===")

# ============================================================================
# DEVICE ENDPOINTS
# ============================================================================
@app.post("/api/v1/devices/register")
async def register_device(
    device_id: str = Header(..., alias="X-Device-ID"),
    api_key: str = Header(..., alias="X-API-Key")
):
    """Register a new device or verify existing device."""
    db = await get_db()
    
    # Check if device exists
    device = await db.get_device(device_id)
    if device:
        return {"status": "exists", "device_id": device_id}
    
    # Register new device
    new_device = Device(
        device_id=device_id,
        api_key=api_key,
        registered_at=datetime.utcnow(),
        last_seen=datetime.utcnow()
    )
    await db.save_device(new_device)
    
    return {"status": "registered", "device_id": device_id}

@app.post("/api/v1/devices/upload/image")
async def upload_image(
    image: bytes = File(...),
    device_id: str = Header(..., alias="X-Device-ID"),
    api_key: str = Header(..., alias="X-API-Key")
):
    """Upload captured image from device."""
    # Verify device
    db = await get_db()
    device = await db.get_device(device_id)
    if not device:
        raise HTTPException(status_code=401, detail="Device not registered")
    
    # Save image
    image_id = str(uuid.uuid4())
    image_path = os.path.join(UPLOAD_DIR, f"{image_id}.jpg")
    
    with open(image_path, "wb") as f:
        f.write(image)
    
    # Create event record
    event = EventCreate(
        device_id=device_id,
        event_type="image_capture",
        image_path=image_path,
        image_id=image_id,
        created_at=datetime.utcnow()
    )
    event_id = await db.save_event(event)
    
    # Queue for async processing
    asyncio.create_task(process_image_async(event_id, image))
    
    return {
        "status": "received",
        "event_id": event_id,
        "message": "Image queued for processing"
    }

@app.post("/api/v1/devices/upload/audio")
async def upload_audio(
    audio: bytes = File(...),
    device_id: str = Header(..., alias="X-Device-ID"),
    api_key: str = Header(..., alias="X-API-Key"),
    sample_rate: int = Header(16000, alias="X-Sample-Rate"),
    bits_per_sample: int = Header(16, alias="X-Bits-Per-Sample")
):
    """Upload captured audio from device."""
    # Verify device
    db = await get_db()
    device = await db.get_device(device_id)
    if not device:
        raise HTTPException(status_code=401, detail="Device not registered")
    
    # Save audio
    audio_id = str(uuid.uuid4())
    audio_path = os.path.join(UPLOAD_DIR, f"{audio_id}.pcm")
    
    with open(audio_path, "wb") as f:
        f.write(audio)
    
    # Create event record
    event = EventCreate(
        device_id=device_id,
        event_type="audio_capture",
        audio_path=audio_path,
        audio_id=audio_id,
        audio_sample_rate=sample_rate,
        audio_bits=bits_per_sample,
        created_at=datetime.utcnow()
    )
    event_id = await db.save_event(event)
    
    # Queue for async processing
    asyncio.create_task(process_audio_async(event_id, audio, sample_rate))
    
    return {
        "status": "received",
        "event_id": event_id,
        "message": "Audio queued for processing"
    }

@app.post("/api/v1/devices/telemetry")
async def upload_telemetry(
    telemetry: dict,
    device_id: str = Header(..., alias="X-Device-ID"),
    api_key: str = Header(..., alias="X-API-Key")
):
    """Upload device telemetry data."""
    db = await get_db()
    device = await db.get_device(device_id)
    if not device:
        raise HTTPException(status_code=401, detail="Device not registered")
    
    # Update device telemetry
    device_telemetry = DeviceTelemetry(
        device_id=device_id,
        battery_voltage=telemetry.get("battery_voltage"),
        battery_percent=telemetry.get("battery_percent"),
        rssi=telemetry.get("rssi"),
        temperature=telemetry.get("temperature"),
        is_recording=telemetry.get("is_recording", False),
        wifi_connected=telemetry.get("wifi_connected", False),
        uptime_ms=telemetry.get("uptime_ms"),
        timestamp=datetime.utcnow()
    )
    await db.update_device_telemetry(device_telemetry)
    
    return {"status": "received"}

@app.get("/api/v1/devices/response")
async def get_response(
    device_id: str = Header(..., alias="X-Device-ID"),
    api_key: str = Header(..., alias="X-API-Key")
):
    """Poll for audio response to play back."""
    db = await get_db()
    
    # Check for pending response
    response = await db.get_pending_response(device_id)
    
    if response:
        # Load audio file
        if os.path.exists(response["audio_path"]):
            with open(response["audio_path"], "rb") as f:
                audio_data = f.read()
            
            # Mark as delivered
            await db.mark_response_delivered(response["id"])
            
            return StreamingResponse(
                io.BytesIO(audio_data),
                media_type="audio/pcm",
                headers={
                    "X-Response-Text": response.get("text", ""),
                    "X-Event-ID": response.get("event_id", "")
                }
            )
    
    # No response ready
    return JSONResponse(content={"status": "no_response"})

# ============================================================================
# ASYNC PROCESSING
# ============================================================================
async def process_image_async(event_id: str, image_data: bytes):
    """Process image asynchronously."""
    try:
        db = await get_db()
        
        # Analyze image
        analysis = await analyze_image(image_data)
        
        # Update event with analysis
        await db.update_event_analysis(event_id, {
            "vision": analysis
        })
        
        # Store in memory
        await store_memory({
            "type": "image",
            "event_id": event_id,
            "analysis": analysis,
            "timestamp": datetime.utcnow().isoformat()
        })
        
        print(f"Image {event_id} processed successfully")
    except Exception as e:
        print(f"Error processing image: {e}")

async def process_audio_async(event_id: str, audio_data: bytes, sample_rate: int):
    """Process audio asynchronously."""
    try:
        db = await get_db()
        
        # Transcribe audio
        transcript = await transcribe_audio(audio_data, sample_rate)
        
        # Get context from memory
        context = await query_context(transcript)
        
        # Generate response
        response_text = await generate_response(transcript, context)
        
        # Convert to speech
        audio_response = await text_to_speech(response_text)
        
        # Save response audio
        response_id = str(uuid.uuid4())
        response_path = os.path.join(UPLOAD_DIR, f"response_{response_id}.pcm")
        with open(response_path, "wb") as f:
            f.write(audio_response)
        
        # Update event
        await db.update_event_analysis(event_id, {
            "transcript": transcript,
            "context": context,
            "response_text": response_text
        })
        
        # Queue response for device
        await db.queue_response(
            device_id=(await db.get_event(event_id)).device_id,
            event_id=event_id,
            text=response_text,
            audio_path=response_path
        )
        
        # Store in memory
        await store_memory({
            "type": "conversation",
            "event_id": event_id,
            "transcript": transcript,
            "response": response_text,
            "timestamp": datetime.utcnow().isoformat()
        })
        
        print(f"Audio {event_id} processed successfully")
    except Exception as e:
        print(f"Error processing audio: {e}")

# ============================================================================
# DASHBOARD API ENDPOINTS
# ============================================================================
@app.get("/api/v1/events")
async def list_events(limit: int = 50, offset: int = 0):
    """List recent events."""
    db = await get_db()
    events = await db.get_events(limit=limit, offset=offset)
    return {"events": events}

@app.get("/api/v1/events/{event_id}")
async def get_event(event_id: str):
    """Get single event details."""
    db = await get_db()
    event = await db.get_event(event_id)
    if not event:
        raise HTTPException(status_code=404, detail="Event not found")
    return event

@app.delete("/api/v1/events/{event_id}")
async def delete_event(event_id: str):
    """Delete an event/memory."""
    db = await get_db()
    await db.delete_event(event_id)
    return {"status": "deleted"}

@app.get("/api/v1/devices")
async def list_devices():
    """List all registered devices."""
    db = await get_db()
    devices = await db.get_devices()
    return {"devices": devices}

@app.get("/api/v1/devices/{device_id}")
async def get_device(device_id: str):
    """Get device status."""
    db = await get_db()
    device = await db.get_device(device_id)
    if not device:
        raise HTTPException(status_code=404, detail="Device not found")
    return device

@app.get("/api/v1/memories")
async def list_memories(limit: int = 50):
    """List stored memories."""
    db = await get_db()
    memories = await db.get_memories(limit=limit)
    return {"memories": memories}

@app.delete("/api/v1/memories/{memory_id}")
async def delete_memory(memory_id: str):
    """Delete a memory."""
    db = await get_db()
    await db.delete_memory(memory_id)
    return {"status": "deleted"}

@app.get("/api/v1/settings/retention")
async def get_retention_settings():
    """Get data retention settings."""
    db = await get_db()
    settings = await db.get_retention_settings()
    return settings

@app.put("/api/v1/settings/retention")
async def update_retention_settings(settings: dict):
    """Update data retention settings."""
    db = await get_db()
    await db.update_retention_settings(settings)
    return {"status": "updated"}

# ============================================================================
# HEALTH CHECK
# ============================================================================
@app.get("/health")
async def health_check():
    """Health check endpoint."""
    return {
        "status": "healthy",
        "timestamp": datetime.utcnow().isoformat()
    }

if __name__ == "__main__":
    import uvicorn
    uvicorn.run(app, host="0.0.0.0", port=8080)
