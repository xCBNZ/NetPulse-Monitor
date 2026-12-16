from sqlalchemy import create_engine
from sqlalchemy.orm import Session, declarative_base
from pathlib import Path

BACKEND_DIR = Path(__file__).resolve().parent.parent
SQLALCHEMY_DATABASE_URL = f"sqlite:///{BACKEND_DIR / 'netpulse.db'}"


engine = create_engine("sqlite:///./netpulse.db", connect_args={"check_same_thread": False})

Base = declarative_base()

def get_db():
    db = Session(engine)
    try:
        yield db
    finally:
        db.close()

