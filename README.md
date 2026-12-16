# NetPulse-Monitor

A lightweight end to end system monitoring tool for Linux. A native system agent wirtten in C captures metrics in real time directly from the Kernels /proc filesystem and transmits them via HTTP Post to a Python FastAPI backend, which persists the data in SQLite and visualizes it through an integrated live web dashboard

## Project Structure

```text
NetPulse-Monitor/
├── agent/                  # Native Linux system agent (C + libcurl)
│   ├── scanner.c           # Sensor logic (/proc) & HTTP client
│   └── Makefile            # Build automation (gcc)
├── backend/                # REST API & web interface (Python)
│   ├── app/
│   │   ├── database.py     # SQLAlchemy engine & session management
│   │   ├── main.py         # FastAPI endpoints & dashboard serving
│   │   ├── models.py       # Database model (Scan)
│   │   └── schemas.py      # Pydantic validation schemas
│   ├── static/
│   │   └── index.html      # Live dashboard (auto-refresh every 5s)
│   └── requirements.txt    # Python dependencies
└── tests/                  # Automated API tests
    └── test_api.py         # Pytest suite with isolated in-memory DB
```


## Prerequisites
- Operating System: Linux (requires /proc filesystem!)
- C Compiler & Libraries: gcc, make, libcurl developement headers(libcurl4-openssl-dev)
- Python: Python 3.10+ including venv and pip

Install system packages on Debian/Ubuntu
``` code
`sudo apt update && sudo apt install -y build-essential libcurl4-openssl-dev python3-venv`
```

## Instalation and Running

1. Start Backend & Live Dashboard (Terminal 1)
```
`# Create and activate virtual environment`
`python3 -m venv .venv`
`source .venv/bin/activate`
```
```
`# Install dependencies`
`pip install -r backend/requirements.txt`
```
```
`# Start FastAPI server`
`cd backend`
`uvicorn app.main:app --reload`
```
The dashboard will then be accessible in your browser (`http://127.0.0.1:8000/`). (Press `Ctrl + C` to terminate)

2. Compile and Start C-Agent (Terminal 2)
```
`cd agent`
`make run`
```
The agent sends CPU usage, RAM usage, hostname and active TCP listening ports to the backend every 10 seconds. (Press `Ctrl + C` to terminate)

## Running Tests
The API endpoint `POST /api/scans`, `GET /api/scans`, and validation errors are covered by pytest and run against an isolated in-memory SQLite database
```
`source .venv/bin/activate`
`pytest -v`
```