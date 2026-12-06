"""Exercise Lua changes and load failures without modifying the game's script."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parent.parent
source = (root / 'gameplay/rules.lua').read_text()
changes = '''
rules.max_health = 120
rules.magazine = 17
rules.match_seconds = 42
rules.initial_points = 123
rules.initial_reserve = 40
rules.max_reserve = 100
rules.ammo_price = 25
rules.prep_seconds = 2
rules.shot_seconds = 0.2
rules.reload_seconds = 0.7
rules.instant_seconds = 3.5
rules.wave = function(round)
    return {count = 3, health = 250, speed = 1.7, spawn_interval = 0.8}
end
rules.damage = function(mode, headshot, instant) return 7 end
rules.hit_points = function(headshot, killed, twice) return 7 end
return rules
'''
with tempfile.TemporaryDirectory(prefix='erim-lua-') as folder:
    script = Path(folder) / 'gameplay/rules.lua'
    script.parent.mkdir()
    script.write_text(source.replace('return rules\n', changes))
    binary = root / '.build/rules-tests'
    subprocess.run([str(binary)], cwd=folder, check=True)
    for contents, expected in [
        ('this is not valid Lua!', 'Lua loading gameplay/rules.lua:'),
        (source.replace('max_health = 100', 'max_health = -1'),
         "invalid numeric field 'max_health'"),
        (source.replace('function rules.wave(round)', 'function rules.wave(round) error("wave failed")'),
         'wave failed'),
    ]:
        script.write_text(contents)
        # The default survival test reaches a broken wave function after startup.
        executable = root / '.build/zombies-tests' if expected == 'wave failed' else binary
        failed = subprocess.run([str(executable)], cwd=folder, capture_output=True, text=True)
        if failed.returncode != 1 or expected not in failed.stderr:
            raise RuntimeError(f'Lua error did not fail clearly: {failed.stderr}')
print('Lua error tests passed: syntax, invalid settings, runtime errors.')
