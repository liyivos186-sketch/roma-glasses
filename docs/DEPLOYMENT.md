# Deployment Guide

## Local Development Setup

### Backend (FastAPI)

1. **Create Virtual Environment**
```bash
cd backend
python3 -m venv venv
source venv/bin/activate  # Linux/Mac
# or: venv\Scripts\activate  # Windows
```

2. **Install Dependencies**
```bash
pip install -r requirements.txt
```

3. **Set Environment Variables**
```bash
cp ../.env.example .env
# Edit .env with your settings
```

4. **Run the Server**
```bash
cd app
uvicorn main:app --host 0.0.0.0 --port 8080 --reload
```

5. **Verify**
- API: http://localhost:8080/health
- Dashboard: http://localhost:8080

### Firmware (ESP32-S3)

1. **Install PlatformIO**
```bash
pip install platformio
```

2. **Configure Hardware**
Edit `firmware/esp32-s3-glasses/include/hardware_config.h`:
```c
#define WIFI_SSID "YourNetwork"
#define WIFI_PASSWORD "YourPassword"
#define BACKEND_HOST "192.168.1.100"  // Your computer's IP
```

3. **Build and Flash**
```bash
cd firmware/esp32-s3-glasses
pio run -t upload
pio device monitor  # View serial output
```

---

## Production Deployment

### Option 1: Docker Deployment

Create `Dockerfile` in backend directory:
```dockerfile
FROM python:3.11-slim

WORKDIR /app
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

COPY app ./app
COPY uploads ./uploads
COPY data ./data

EXPOSE 8080

CMD ["uvicorn", "app.main:app", "--host", "0.0.0.0", "--port", "8080"]
```

Build and run:
```bash
docker build -t ai-glasses-backend .
docker run -p 8080:8080 -v ./data:/app/data -v ./uploads:/app/uploads ai-glasses-backend
```

### Option 2: Systemd Service (Linux)

Create `/etc/systemd/system/ai-glasses.service`:
```ini
[Unit]
Description=AI Glasses Backend
After=network.target

[Service]
Type=simple
User=ai-glasses
WorkingDirectory=/opt/ai-glasses/backend
Environment="PATH=/opt/ai-glasses/venv/bin"
ExecStart=/opt/ai-glasses/venv/bin/uvicorn app.main:app --host 0.0.0.0 --port 8080
Restart=always

[Install]
WantedBy=multi-user.target
```

Enable and start:
```bash
sudo systemctl enable ai-glasses
sudo systemctl start ai-glasses
sudo systemctl status ai-glasses
```

### Option 3: Cloud Deployment

#### AWS EC2
1. Launch Ubuntu instance
2. Install Python, dependencies
3. Deploy as systemd service
4. Configure security group for port 8080
5. Use Elastic IP for static address

#### Google Cloud Run
1. Containerize application
2. Push to Container Registry
3. Deploy to Cloud Run
4. Configure CORS for dashboard

#### Railway/Render
1. Connect GitHub repository
2. Set environment variables
3. Deploy automatically on push

---

## HTTPS Configuration

### Using Nginx Reverse Proxy

Install nginx:
```bash
sudo apt install nginx
```

Create `/etc/nginx/sites-available/ai-glasses`:
```nginx
server {
    listen 80;
    server_name your-domain.com;
    
    location /.well-known/acme-challenge/ {
        root /var/www/certbot;
    }
    
    location / {
        return 301 https://$server_name$request_uri;
    }
}

server {
    listen 443 ssl http2;
    server_name your-domain.com;
    
    ssl_certificate /etc/letsencrypt/live/your-domain.com/fullchain.pem;
    ssl_certificate_key /etc/letsencrypt/live/your-domain.com/privkey.pem;
    
    location / {
        proxy_pass http://127.0.0.1:8080;
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
    }
}
```

Get SSL certificate:
```bash
sudo certbot certonly --webroot -w /var/www/certbot -d your-domain.com
sudo systemctl reload nginx
```

Update firmware config:
```c
#define BACKEND_USE_HTTPS true
#define BACKEND_HOST "your-domain.com"
#define BACKEND_PORT 443
```

---

## Database Migration (PostgreSQL)

For production deployments with multiple devices:

1. **Install PostgreSQL**
```bash
sudo apt install postgresql postgresql-contrib
```

2. **Create Database**
```bash
sudo -u postgres psql
CREATE DATABASE ai_glasses;
CREATE USER ai_glasses WITH PASSWORD 'secure-password';
GRANT ALL PRIVILEGES ON DATABASE ai_glasses TO ai_glasses;
```

3. **Update Code**
Replace SQLite with asyncpg in `database.py`:
```python
import asyncpg

DATABASE_URL = "postgresql://ai_glasses:password@localhost/ai_glasses"
```

---

## Monitoring and Logging

### Application Logs

Add logging configuration to `main.py`:
```python
import logging

logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s',
    handlers=[
        logging.FileHandler('app.log'),
        logging.StreamHandler()
    ]
)
```

### Health Monitoring

Use a monitoring service like UptimeRobot or Pingdom to check `/health` endpoint.

### Metrics

Add Prometheus metrics:
```bash
pip install prometheus-fastapi-instrumentator
```

```python
from prometheus_fastapi_instrumentator import Instrumentator

instrumentator = Instrumentator()
instrumentator.instrument(app).expose(app)
```

---

## Backup Strategy

### Database Backup
```bash
#!/bin/bash
# backup.sh
DATE=$(date +%Y%m%d_%H%M%S)
sqlite3 ./data/glasses.db ".backup './backups/glasses_$DATE.db'"
find ./backups -mtime +30 -delete  # Keep 30 days
```

### Media Backup
```bash
rsync -av ./uploads/ backup-server:/backups/uploads/
```

---

## Scaling Considerations

### Horizontal Scaling
- Use Redis for session management
- Load balance with nginx/HAProxy
- Shared object storage (S3, GCS)

### Vertical Scaling
- Increase server resources
- Add GPU for AI processing
- Use dedicated vector database

### Edge Deployment
- Run backend on Raspberry Pi/Jetson Nano
- Reduces latency for local devices
- Works offline with limited functionality
