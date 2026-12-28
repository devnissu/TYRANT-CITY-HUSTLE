# Original sounds synthesised for this project (no third-party audio).
import math, random, struct, wave, pathlib
def write(name, seconds, f):
    w = wave.open(str(pathlib.Path(__file__).parent.parent / 'assets/sounds' / name), 'wb')
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(22050)
    w.writeframes(b''.join(struct.pack('<h', int(32000 * max(-1, min(1, f(i / 22050))))) for i in range(int(22050 * seconds)))); w.close()
tone = lambda hz, t: math.sin(2 * math.pi * hz * t)
write('cash.wav', .35, lambda t: .4 * tone(988 if t < .1 else 1319, t) * (1 - t / .35))
write('crash.wav', .3, lambda t: .5 * random.uniform(-1, 1) * (1 - t / .3) ** 2)
write('step.wav', .28, lambda t: .2 * random.uniform(-1, 1) * max(0, 1 - t / .04))
write('engine.wav', .2, lambda t: .15 * (tone(70, t) + .5 * tone(140, t)))
notes = [220, 262, 330, 262, 196, 247, 294, 247]
write('music.wav', 8, lambda t: .08 * tone(notes[int(t * 2) % 8], t) * (1 - (t * 2) % 1) + .05 * tone(notes[int(t / 2) % 8 ] / 2, t))
