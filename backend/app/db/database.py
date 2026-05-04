"""
Database module for AI Glasses Backend

Supports SQLite for MVP with modular design for PostgreSQL/other backends.
"""

import aiosqlite
import json
import os
from datetime import datetime
from typing import Optional, List, Dict, Any

DATABASE_PATH = os.getenv("DATABASE_PATH", "./data/glasses.db")

# Ensure data directory exists
os.makedirs(os.path.dirname(DATABASE_PATH), exist_ok=True)

_db_connection: Optional[aiosqlite.Connection] = None


class Database:
    """Database operations wrapper."""
    
    def __init__(self, db_path: str = DATABASE_PATH):
        self.db_path = db_path
        self.conn: Optional[aiosqlite.Connection] = None
    
    async def connect(self):
        """Initialize database connection and create tables."""
        self.conn = await aiosqlite.connect(self.db_path)
        self.conn.row_factory = aiosqlite.Row
        await self._create_tables()
    
    async def close(self):
        """Close database connection."""
        if self.conn:
            await self.conn.close()
    
    async def _create_tables(self):
        """Create database tables if they don't exist."""
        await self.conn.executescript("""
            -- Devices table
            CREATE TABLE IF NOT EXISTS devices (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                device_id TEXT UNIQUE NOT NULL,
                api_key TEXT NOT NULL,
                registered_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                last_seen TIMESTAMP,
                firmware_version TEXT,
                is_active BOOLEAN DEFAULT 1
            );
            
            -- Device telemetry table
            CREATE TABLE IF NOT EXISTS device_telemetry (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                device_id TEXT NOT NULL,
                battery_voltage REAL,
                battery_percent INTEGER,
                rssi INTEGER,
                temperature REAL,
                is_recording BOOLEAN DEFAULT 0,
                wifi_connected BOOLEAN DEFAULT 0,
                uptime_ms INTEGER,
                timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                FOREIGN KEY (device_id) REFERENCES devices(device_id)
            );
            
            -- Events table (captures from glasses)
            CREATE TABLE IF NOT EXISTS events (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                event_id TEXT UNIQUE NOT NULL,
                device_id TEXT NOT NULL,
                event_type TEXT NOT NULL,
                image_path TEXT,
                image_id TEXT,
                audio_path TEXT,
                audio_id TEXT,
                audio_sample_rate INTEGER,
                audio_bits INTEGER,
                analysis_json TEXT,
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                processed_at TIMESTAMP,
                FOREIGN KEY (device_id) REFERENCES devices(device_id)
            );
            
            -- Memories table (structured knowledge)
            CREATE TABLE IF NOT EXISTS memories (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                memory_id TEXT UNIQUE NOT NULL,
                memory_type TEXT NOT NULL,
                event_id TEXT,
                content_json TEXT NOT NULL,
                embedding_vector TEXT,
                tags TEXT,
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                expires_at TIMESTAMP,
                is_deleted BOOLEAN DEFAULT 0,
                FOREIGN KEY (event_id) REFERENCES events(event_id)
            );
            
            -- Responses queue (pending responses for devices)
            CREATE TABLE IF NOT EXISTS response_queue (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                device_id TEXT NOT NULL,
                event_id TEXT,
                text TEXT NOT NULL,
                audio_path TEXT NOT NULL,
                status TEXT DEFAULT 'pending',
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                delivered_at TIMESTAMP,
                FOREIGN KEY (device_id) REFERENCES devices(device_id),
                FOREIGN KEY (event_id) REFERENCES events(event_id)
            );
            
            -- Settings table
            CREATE TABLE IF NOT EXISTS settings (
                key TEXT PRIMARY KEY,
                value_json TEXT NOT NULL,
                updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
            );
            
            -- Create indexes
            CREATE INDEX IF NOT EXISTS idx_events_device ON events(device_id);
            CREATE INDEX IF NOT EXISTS idx_events_created ON events(created_at);
            CREATE INDEX IF NOT EXISTS idx_memories_type ON memories(memory_type);
            CREATE INDEX IF NOT EXISTS idx_memories_created ON memories(created_at);
            CREATE INDEX IF NOT EXISTS idx_telemetry_device ON device_telemetry(device_id);
            CREATE INDEX IF NOT EXISTS idx_response_device ON response_queue(device_id, status);
        """)
        
        # Insert default settings
        await self._insert_default_settings()
        
        await self.conn.commit()
    
    async def _insert_default_settings(self):
        """Insert default settings if not present."""
        defaults = {
            "retention_days": {"value": 30},
            "max_storage_gb": {"value": 10},
            "auto_delete_enabled": {"value": True},
            "privacy_mode": {"value": False},
            "face_recognition_enabled": {"value": False}
        }
        
        for key, value in defaults.items():
            await self.conn.execute(
                "INSERT OR IGNORE INTO settings (key, value_json) VALUES (?, ?)",
                (key, json.dumps(value))
            )
    
    # Device operations
    async def get_device(self, device_id: str) -> Optional[Dict]:
        """Get device by ID."""
        cursor = await self.conn.execute(
            "SELECT * FROM devices WHERE device_id = ?",
            (device_id,)
        )
        row = await cursor.fetchone()
        return dict(row) if row else None
    
    async def save_device(self, device) -> int:
        """Save/register a device."""
        cursor = await self.conn.execute(
            "INSERT INTO devices (device_id, api_key, registered_at, last_seen) VALUES (?, ?, ?, ?)",
            (device.device_id, device.api_key, device.registered_at, device.last_seen)
        )
        await self.conn.commit()
        return cursor.lastrowid
    
    async def update_device_telemetry(self, telemetry) -> None:
        """Update device telemetry."""
        await self.conn.execute(
            """INSERT INTO device_telemetry 
               (device_id, battery_voltage, battery_percent, rssi, temperature, 
                is_recording, wifi_connected, uptime_ms, timestamp)
               VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)""",
            (telemetry.device_id, telemetry.battery_voltage, telemetry.battery_percent,
             telemetry.rssi, telemetry.temperature, telemetry.is_recording,
             telemetry.wifi_connected, telemetry.uptime_ms, telemetry.timestamp)
        )
        await self.conn.execute(
            "UPDATE devices SET last_seen = ? WHERE device_id = ?",
            (telemetry.timestamp, telemetry.device_id)
        )
        await self.conn.commit()
    
    async def get_devices(self) -> List[Dict]:
        """Get all devices."""
        cursor = await self.conn.execute("SELECT * FROM devices")
        return [dict(row) for row in await cursor.fetchall()]
    
    # Event operations
    async def save_event(self, event) -> str:
        """Save an event."""
        await self.conn.execute(
            """INSERT INTO events 
               (event_id, device_id, event_type, image_path, image_id, 
                audio_path, audio_id, audio_sample_rate, audio_bits, created_at)
               VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)""",
            (event.event_id, event.device_id, event.event_type, event.image_path,
             event.image_id, event.audio_path, event.audio_id, event.audio_sample_rate,
             event.audio_bits, event.created_at)
        )
        await self.conn.commit()
        return event.event_id
    
    async def get_event(self, event_id: str) -> Optional[Dict]:
        """Get event by ID."""
        cursor = await self.conn.execute(
            "SELECT * FROM events WHERE event_id = ?",
            (event_id,)
        )
        row = await cursor.fetchone()
        return dict(row) if row else None
    
    async def get_events(self, limit: int = 50, offset: int = 0) -> List[Dict]:
        """Get recent events."""
        cursor = await self.conn.execute(
            "SELECT * FROM events ORDER BY created_at DESC LIMIT ? OFFSET ?",
            (limit, offset)
        )
        return [dict(row) for row in await cursor.fetchall()]
    
    async def update_event_analysis(self, event_id: str, analysis: Dict) -> None:
        """Update event with analysis results."""
        existing = await self.get_event(event_id)
        if existing and existing.get("analysis_json"):
            current_analysis = json.loads(existing["analysis_json"])
            current_analysis.update(analysis)
        else:
            current_analysis = analysis
        
        await self.conn.execute(
            """UPDATE events SET analysis_json = ?, processed_at = ? WHERE event_id = ?""",
            (json.dumps(current_analysis), datetime.utcnow(), event_id)
        )
        await self.conn.commit()
    
    async def delete_event(self, event_id: str) -> None:
        """Delete an event."""
        await self.conn.execute("DELETE FROM events WHERE event_id = ?", (event_id,))
        await self.conn.commit()
    
    # Memory operations
    async def save_memory(self, memory) -> str:
        """Save a memory."""
        await self.conn.execute(
            """INSERT INTO memories 
               (memory_id, memory_type, event_id, content_json, tags, expires_at)
               VALUES (?, ?, ?, ?, ?, ?)""",
            (memory.memory_id, memory.memory_type, memory.event_id,
             json.dumps(memory.content), memory.tags, memory.expires_at)
        )
        await self.conn.commit()
        return memory.memory_id
    
    async def get_memories(self, limit: int = 50) -> List[Dict]:
        """Get recent memories."""
        cursor = await self.conn.execute(
            """SELECT * FROM memories 
               WHERE is_deleted = 0 
               ORDER BY created_at DESC 
               LIMIT ?""",
            (limit,)
        )
        rows = await cursor.fetchall()
        result = []
        for row in rows:
            d = dict(row)
            d["content_json"] = json.loads(d["content_json"]) if d["content_json"] else {}
            result.append(d)
        return result
    
    async def delete_memory(self, memory_id: str) -> None:
        """Soft delete a memory."""
        await self.conn.execute(
            "UPDATE memories SET is_deleted = 1 WHERE memory_id = ?",
            (memory_id,)
        )
        await self.conn.commit()
    
    # Response queue operations
    async def queue_response(self, device_id: str, event_id: str, text: str, audio_path: str) -> int:
        """Queue a response for a device."""
        cursor = await self.conn.execute(
            """INSERT INTO response_queue (device_id, event_id, text, audio_path)
               VALUES (?, ?, ?, ?)""",
            (device_id, event_id, text, audio_path)
        )
        await self.conn.commit()
        return cursor.lastrowid
    
    async def get_pending_response(self, device_id: str) -> Optional[Dict]:
        """Get pending response for a device."""
        cursor = await self.conn.execute(
            """SELECT * FROM response_queue 
               WHERE device_id = ? AND status = 'pending'
               ORDER BY created_at ASC LIMIT 1""",
            (device_id,)
        )
        row = await cursor.fetchone()
        return dict(row) if row else None
    
    async def mark_response_delivered(self, response_id: int) -> None:
        """Mark response as delivered."""
        await self.conn.execute(
            """UPDATE response_queue 
               SET status = 'delivered', delivered_at = ? 
               WHERE id = ?""",
            (datetime.utcnow(), response_id)
        )
        await self.conn.commit()
    
    # Settings operations
    async def get_retention_settings(self) -> Dict:
        """Get retention settings."""
        cursor = await self.conn.execute("SELECT * FROM settings")
        settings = {}
        async for row in cursor:
            settings[row["key"]] = json.loads(row["value_json"])
        return settings
    
    async def update_retention_settings(self, settings: Dict) -> None:
        """Update retention settings."""
        for key, value in settings.items():
            await self.conn.execute(
                """INSERT OR REPLACE INTO settings (key, value_json, updated_at)
                   VALUES (?, ?, ?)""",
                (key, json.dumps(value), datetime.utcnow())
            )
        await self.conn.commit()


# Global database instance
db_instance: Optional[Database] = None


async def init_db():
    """Initialize the global database instance."""
    global db_instance
    db_instance = Database()
    await db_instance.connect()


async def get_db() -> Database:
    """Get the database instance."""
    if db_instance is None:
        await init_db()
    return db_instance
