from fastapi import FastAPI, Depends
from sqlalchemy.orm import Session
from app.schemas import ScanCreate, ScanResponse
from app.models import Scan
from app.database import get_db, engine, Base
from pathlib import Path
from fastapi.responses import FileResponse

app = FastAPI()
Base.metadata.create_all(bind=engine)

BASE_DIR = Path(__file__).resolve().parent.parent

@app.get("/", include_in_schema=False)
def dashboard():
    return FileResponse(BASE_DIR / "static" / "index.html")


@app.get("/api/scans", response_model=list[ScanResponse])
async def get_scans(skip: int = 0, limit: int = 50, db: Session = Depends(get_db)):
    scans = (
        db.query(Scan)
        .order_by(Scan.id.desc())
        .offset(skip)
        .limit(limit)
        .all()
    )
    return scans

@app.post("/api/scans", status_code=201, response_model=ScanResponse)
async def create_scan(scan: ScanCreate, db: Session = Depends(get_db)):
    db_scan = Scan(**scan.model_dump())
    db.add(db_scan)
    db.commit()
    db.refresh(db_scan)
    return db_scan
