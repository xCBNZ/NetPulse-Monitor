from sqlalchemy import Column, Integer, String, Float, DateTime, JSON
from datetime import datetime, timezone
from app.database import Base

class Scan(Base):
    __tablename__ = "scans"

    id = Column(Integer, primary_key=True, index=True)
    hostname = Column(String, index=True)
    cpu_usage = Column(Float)
    ram_used = Column(Float)
    ram_total = Column(Float)
    open_ports = Column(JSON)
    timestamp = Column(DateTime, default=lambda: datetime.now(timezone.utc))

    def __repr__(self):
        return f"<Scan(id={self.id}, hostname={self.hostname}, cpu_usage={self.cpu_usage}, ram_used={self.ram_used}, ram_total={self.ram_total}, open_ports={self.open_ports}, timestamp={self.timestamp})>"

        