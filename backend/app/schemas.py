from pydantic import BaseModel, ConfigDict
from datetime import datetime

class ScanCreate(BaseModel):
    hostname: str
    cpu_usage: float
    ram_used: float
    ram_total: float
    open_ports: list[int]

class ScanResponse(ScanCreate):
    id: int
    timestamp: datetime

    model_config = ConfigDict(from_attributes=True)

