"""Generate the BLDC source snapshot without modifying BK370."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import tarfile
import io

ROOT=Path(__file__).resolve().parent
REPO=ROOT.parent
BASE="ed74f553886e61b2c5594bc7aede6eb68c41574c"
def prepare():
    blob=subprocess.check_output(["git","-C",str(REPO),"archive",BASE,"BK370/src","BK370/boards"],stderr=subprocess.STDOUT)
    with tempfile.TemporaryDirectory() as td:
        with tarfile.open(fileobj=io.BytesIO(blob)) as tf:
            tf.extractall(td)
        dest=ROOT/".generated"
        shutil.rmtree(dest,ignore_errors=True)
        shutil.copytree(Path(td)/"BK370/src",dest)
        for f in (ROOT/"overrides").glob("*.h"):
            shutil.copy2(f,dest/f.name)
        shutil.rmtree(ROOT/"boards",ignore_errors=True)
        shutil.copytree(Path(td)/"BK370/boards",ROOT/"boards")
if __name__=="__main__":
    prepare()
else:
    prepare()
