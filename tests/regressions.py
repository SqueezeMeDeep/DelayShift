"""Run 0.7.1 audit cases against the same OBS stubs as group.py."""
from pathlib import Path
import subprocess as sp
import tempfile

root = Path(__file__).resolve().parents[1]
tests = root / "tests"
group = (tests / "group.py").read_text()
plugin = (root / "src/plugin.cpp").read_text()
pre = group.split("pre=r'''", 1)[1].split("'''", 1)[0]
post = group.split("post=r'''", 1)[1].split("void preservation()", 1)[0]
segment = plugin[plugin.index("static std::map<void"):plugin.index("static void CALLBACK tick")]
with tempfile.TemporaryDirectory() as folder:
    tmp = Path(folder)
    def run(*cmd):
        sp.run(cmd, cwd=tmp, check=True)
    unit = tmp / "cases.cpp"
    unit.write_text(pre + segment + post + (tests / "destinations.cpp").read_text())
    run("ffmpeg", "-v", "error", "-nostdin", "-f", "lavfi", "-i",
        "aevalsrc=0.1*sin(2*PI*(380*t+19*t*t)):s=48000:d=10.1",
        "-ar", "48000", "-ac", "2", "-c:a", "aac", "-profile:a", "aac_low", "-b:a", "160k",
        "-f", "adts", "tone.aac")
    for src in (unit, tests / "timing.cpp"):
        run("g++", "-std=c++17", "-O2", "-I", root / "src", src, "-o", tmp / "probe")
        run(tmp / "probe")
