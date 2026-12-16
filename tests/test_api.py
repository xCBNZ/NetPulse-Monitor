import sys
from pathlib import Path

import pytest
from fastapi.testclient import TestClient
from sqlalchemy import create_engine
from sqlalchemy.orm import sessionmaker
from sqlalchemy.pool import StaticPool

BACKEND_DIR = Path(__file__).resolve().parent.parent / "backend"
sys.path.insert(0, str(BACKEND_DIR))

from app.database import Base, get_db
from app.main import app

TEST_DATABASE_URL = "sqlite:///:memory:"
engine = create_engine(TEST_DATABASE_URL, connect_args={"check_same_thread": False}, poolclass=StaticPool)
TestingSessionLocal = sessionmaker(autocommit=False, autoflush=False, bind=engine)

def override_get_db():
    db = TestingSessionLocal()
    try:
        yield db
    finally:
        db.close()

app.dependency_overrides[get_db] = override_get_db
client = TestClient(app)

@pytest.fixture(autouse=True)
def setup_and_teardown():
    Base.metadata.create_all(bind=engine)
    yield
    Base.metadata.drop_all(bind=engine)

def test_create_scan_success():
    payload = {
        "hostname": "test-host-01",
        "cpu_usage": 23.5,
        "ram_used": 2048.0,
        "ram_total": 8192.0,
        "open_ports": [22, 80, 8000],
    }

    response = client.post("/api/scans", json=payload)

    assert response.status_code == 201
    data = response.json()
    assert data["hostname"] == "test-host-01"
    assert data["cpu_usage"] == 23.5
    assert data["ram_used"] == 2048.0
    assert data["ram_total"] == 8192.0
    assert data["open_ports"] == [22, 80, 8000]
    assert "id" in data
    assert "timestamp" in data

def test_get_scans_returns_created_entries():
    client.post(
        "/api/scans",
        json={
            "hostname": "test-host-02",
            "cpu_usage": 10.0,
            "ram_used": 1000.0,
            "ram_total": 4000.0,
            "open_ports": [22],
        },
    )
    client.post(
        "/api/scans",
        json={
            "hostname": "test-host-03",
            "cpu_usage": 50.0,
            "ram_used": 3000.0,
            "ram_total": 4000.0,
            "open_ports": [22, 443],
        },
    )

    response = client.get("/api/scans")

    assert response.status_code == 200
    scans = response.json()
    assert len(scans) == 2
    hostnames = {s["hostname"] for s in scans}
    assert hostnames == {"test-host-02", "test-host-03"}

def test_create_scan_validation_error():
    invalid_payload = {
        "hostname": "broken-host",
        "cpu_usage": "not-a-number",
        "ram_used": "not-a-number",
        "ram_total": "not-a-number",
        "open_ports": "not-a-list",
    }

    response = client.post("/api/scans", json=invalid_payload)

    assert response.status_code == 422