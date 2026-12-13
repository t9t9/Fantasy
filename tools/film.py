"""Optional capture of the deterministic in-engine postal flight. Requires FFmpeg."""
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parent.parent
game = root / "dist" / "Aurelia.exe"
pcm = root / "build" / "flight.pcm"
output = root / "dist" / "Aurelia-flight.mp4"
width = int(sys.argv[1]) if len(sys.argv) > 1 else 1600
assert 640 <= width <= 4096 and width % 32 == 0
if output.exists():
    raise FileExistsError(output)
hidden = subprocess.CREATE_NO_WINDOW
with pcm.open("wb") as sound:
    subprocess.run([game, "--audio"], stdout=sound, check=True, timeout=60, creationflags=hidden)
assert pcm.stat().st_size == 67 * 48000 * 4
args = [
    "ffmpeg", "-hide_banner", "-v", "warning", "-nostdin", "-n",
    "-f", "rawvideo", "-s", f"{width}x{width*9//16}", "-pix_fmt", "bgra",
    "-framerate", "30", "-i", "pipe:0",
    "-f", "s16le", "-ar", "48000", "-ac", "2", "-i", str(pcm),
    "-c:v", "libx264", "-preset", "veryfast", "-crf", "18", "-pix_fmt", "yuv420p",
    "-threads", "6", "-c:a", "aac", "-b:a", "160k", "-movflags", "+faststart", str(output)
]
with subprocess.Popen([game, "--film", str(width)], stdout=subprocess.PIPE, creationflags=hidden) as render:
    try:
        subprocess.run(args, stdin=render.stdout, timeout=300, check=True, creationflags=hidden)
    finally:
        render.stdout.close()
    if render.wait(timeout=30):
        raise RuntimeError("Incomplete route")
print("Saved 2010 frames of gameplay with stereo sound.")
