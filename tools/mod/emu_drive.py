"""
Drives mupen64plus under Xvfb with scripted key presses and screenshots.

  python3 emu_drive.py <rom> <script> <outdir>
script: one step per line:  wait <sec> | key <xdotool key> [hold_sec] | shot <name> | repeat <n> key <k>
Keyboard map (mupen64plus input-sdl "Keyboard"): Start=Return, A=Shift_L, B=Control_L, Z=z, R=c, L=x,
stick=arrow keys, D-pad=w/a/s/d.
EMU_CHEATS=<n,n,..>: mupen64plus cheat-database codes to switch on (--cheats list shows a ROM's).
EMU_DISPLAY=:<n>: the X display to use (default :99; started if no Xvfb serves it).
EMU_SET=<Section[Param]=value,..>: mupen64plus settings for this run only, e.g. 'Video-Rice[Mipmapping]=0' (the
Rice plugin's own mipmapping smooths every texture, point-sampled ones too: off shows what the game asked for).
EMU_SAVE_DIR=<dir>: where the game's EEPROM (the saved game) is kept: give the same folder to two runs to save in one
and CONTINUE in the next (the start screen then has CONTINUE / NEW GAME / OPTION). Without it every run gets an empty
folder of its own, deleted afterwards: no save, so START on the start screen starts a new game, as the scripts expect.
"""
import os
import shutil
import subprocess
import tempfile
import sys
import time

rom, script, out = sys.argv[1], sys.argv[2], sys.argv[3]
os.makedirs(out, exist_ok=True)
display = os.environ.get('EMU_DISPLAY', ':99')   # EMU_DISPLAY=:57: an X display of this run's own (runs side by side)
env = dict(os.environ, DISPLAY=display, LIBGL_ALWAYS_SOFTWARE='1')
if subprocess.run(['pgrep', '-f', 'Xvfb ' + display + ' '], capture_output=True).returncode:
    subprocess.Popen(['Xvfb', display, '-screen', '0', '640x480x24'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(1)
# EMU_AUDIO=<file>: record the game's audio (SDL's disk driver writes raw s16 stereo there) instead of no audio. EMU_AUDIO_DELAY: ms a buffer; 0 may run away.
audio = ['--audio', 'mupen64plus-audio-sdl'] if os.environ.get('EMU_AUDIO') else ['--audio', 'dummy']
if os.environ.get('EMU_RSP'):                  # e.g. mupen64plus-rsp-z64 (low-level, with EMU_GFX=mupen64plus-video-z64)
    audio += ['--rsp', os.environ['EMU_RSP']]
save_dir = os.environ.get('EMU_SAVE_DIR')
own_save_dir = save_dir is None
if own_save_dir:
    save_dir = tempfile.mkdtemp(prefix='pkm_emu_save_')
os.makedirs(save_dir, exist_ok=True)
save_set = ['--set', 'Core[SaveSRAMPath]=' + os.path.abspath(save_dir) + '/']
if os.environ.get('EMU_AUDIO'):
    env.update(SDL_AUDIODRIVER='disk', SDL_DISKAUDIOFILE=os.environ['EMU_AUDIO'], SDL_DISKAUDIODELAY=os.environ.get('EMU_AUDIO_DELAY', '0'))
emu = subprocess.Popen(['/usr/games/mupen64plus', '--noosd'] + audio + ['--gfx', os.environ.get('EMU_GFX', 'mupen64plus-video-rice'),
                        '--resolution', '640x480'] + (['--emumode', os.environ['EMU_MODE']] if os.environ.get('EMU_MODE') else []) +
                       (['--cheats', os.environ['EMU_CHEATS']] if os.environ.get('EMU_CHEATS') else []) + save_set +
                       sum((['--set', v] for v in os.environ.get('EMU_SET', '').split(',') if v), ['--nosaveoptions']) + [rom], env=env, stdout=open(out + '/emu.log', 'w'), stderr=subprocess.STDOUT)
time.sleep(float(os.environ.get("EMU_START_WAIT", "4")))


def xdo(*args):
    subprocess.run(['xdotool'] + list(args), env=env, capture_output=True)


def window():
    r = subprocess.run(['xdotool', 'search', '--name', 'Mupen64Plus'], env=env, capture_output=True, text=True)
    ids = r.stdout.split()
    return ids[0] if ids else None


def key(k, hold=0.12):
    w = window()
    if w:
        xdo('windowfocus', '--sync', w)
    xdo('keydown', k)
    time.sleep(hold)
    xdo('keyup', k)
    time.sleep(0.15)


try:
    for line in open(script):
        p = line.split()
        if not p or p[0].startswith('#'):
            continue
        if p[0] == 'wait':
            time.sleep(float(p[1]))
        elif p[0] == 'key':
            key(p[1], float(p[2]) if len(p) > 2 else 0.12)
        elif p[0] in ('down', 'up'):        # hold a key (e.g. accelerate) while steering with 'key': down A ... up A
            w = window()
            if w:
                xdo('windowfocus', '--sync', w)
            xdo('key' + p[0], p[1])
        elif p[0] == 'repeat':
            for _ in range(int(p[1])):
                key(p[3], float(p[4]) if len(p) > 4 else 0.12)
        elif p[0] == 'shot':
            subprocess.run(['import', '-window', 'root', '%s/%s.png' % (out, p[1])], env=env, capture_output=True)
            print('shot', p[1], flush=True)
finally:
    emu.terminate()
    try:
        emu.wait(5)
    except Exception:
        emu.kill()
    if own_save_dir:
        shutil.rmtree(save_dir, ignore_errors=True)
