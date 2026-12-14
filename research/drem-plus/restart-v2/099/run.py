from pathlib import Path
import sys,subprocess
subprocess.run([sys.executable,Path(__file__).resolve().parents[1]/'run.py','099',*sys.argv[1:]],check=True)
