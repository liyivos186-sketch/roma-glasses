"""
Data models for AI Glasses Backend
"""

from dataclasses import dataclass, field
from datetime import datetime
from typing import Optional


@dataclass
class Device:
    """Device representation."""
    device_id: str
    api_key: str
    registered_at: datetime = field(default_factory=datetime.utcnow)
    last_seen: datetime = field(default_factory=datetime.utcnow)
    firmware_version: Optional[str] = None
    is_active: bool = True


@dataclass
class DeviceTelemetry:
    """Device telemetry data."""
    device_id: str
    battery_voltage: Optional[float] = None
    battery_percent: Optional[int] = None
    rssi: Optional[int] = None
    temperature: Optional[float] = None
    is_recording: bool = False
    wifi_connected: bool = False
    uptime_ms: Optional[int] = None
    timestamp: datetime = field(default_factory=datetime.utcnow)


@dataclass
class EventCreate:
    """Event creation data."""
    device_id: str
    event_type: str  # image_capture, audio_capture, combined
    image_path: Optional[str] = None
    image_id: Optional[str] = None
    audio_path: Optional[str] = None
    audio_id: Optional[str] = None
    audio_sample_rate: Optional[int] = None
    audio_bits: Optional[int] = None
    created_at: datetime = field(default_factory=datetime.utcnow)


@dataclass
class Event:
    """Event representation."""
    id: int
    event_id: str
    device_id: str
    event_type: str
    image_path: Optional[str] = None
    image_id: Optional[str] = None
    audio_path: Optional[str] = None
    audio_id: Optional[str] = None
    audio_sample_rate: Optional[int] = None
    audio_bits: Optional[int] = None
    analysis_json: Optional[str] = None
    created_at: datetime = field(default_factory=datetime.utcnow)
    processed_at: Optional[datetime] = None


@dataclass
class Memory:
    """Memory representation."""
    memory_id: str
    memory_type: str  # image, conversation, fact, task, person
    event_id: Optional[str] = None
    content: dict = field(default_factory=dict)
    tags: Optional[str] = None
    embedding_vector: Optional[str] = None
    created_at: datetime = field(default_factory=datetime.utcnow)
    expires_at: Optional[datetime] = None
    is_deleted: bool = False
