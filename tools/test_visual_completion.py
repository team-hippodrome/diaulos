"""The production visual probe must wait for both actors and all queued work."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def function(signature):
    text = (ROOT / 'src/port/xcheck.c').read_text()
    start = text.index(signature)
    brace = text.index('{', start)
    depth, end = 1, brace + 1
    while depth:
        depth += (text[end] == '{') - (text[end] == '}')
        end += 1
    return text[start:end]


class VisualCompletion(unittest.TestCase):
    def test_real_producer_does_not_cut_target_particles(self):
        source = r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
struct { unsigned visualMove,visualSide,visualActorMask,visualBusy,visualEnded; FILE* out; } g;
uint8_t packet[16]; uint8_t* sActiveSnapshotPtr=packet;
int events=0;
int Port_XcheckVisualEnabled() { return 1; }
uint64_t Port_RouteTick() { return 0; }
void State(const char* name,unsigned side,unsigned move) {
    assert(!strcmp(name,"visual_end") && side==1 && move==63); ++events;
}
''' + function('void Port_XcheckVisualActorDone(') + '\n' + function('void Port_XcheckVisualProbe(') + r'''
int main() {
    g.out=tmpfile(); assert(g.out); g.visualMove=63; g.visualSide=1; packet[8]=63;
    Port_XcheckVisualProbe(1,1,0,0,4,0);
    Port_XcheckVisualActorDone(1);
    Port_XcheckVisualProbe(0,0,0,0,0,0);
    assert(events==0); // An intermediate owner->target gap is still animation.
    Port_XcheckVisualProbe(0,0,0,0,24,3);
    Port_XcheckVisualActorDone(2);
    Port_XcheckVisualProbe(0,0,0,0,1,0);
    assert(events==0);
    packet[8]=0;
    Port_XcheckVisualProbe(0,0,0,0,0,0);
    assert(events==1); // Idle packet after the same move's final actor is safe.
    Port_XcheckVisualProbe(0,0,0,0,0,0);
    assert(events==1);
    g.visualActorMask=g.visualBusy=g.visualEnded=0; packet[8]=63;
    Port_XcheckVisualActorDone(1); packet[8]=0;
    Port_XcheckVisualActorDone(2); // Another packet cannot complete this move.
    Port_XcheckVisualProbe(0,0,0,0,0,0);
    assert(events==1 && g.visualActorMask==1);
    g.visualActorMask=g.visualBusy=g.visualEnded=0; packet[8]=63;
    Port_XcheckVisualActorDone(1); Port_XcheckVisualActorDone(2);
    Port_XcheckVisualProbe(0,0,0,0,0,0);
    assert(events==1); // Never observed visual work: preserve old scope.
    fclose(g.out);
}
'''
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            (path / 'probe.c').write_text(source)
            subprocess.run(['cc', '-std=c11', str(path / 'probe.c'), '-o', str(path / 'probe')], check=True)
            subprocess.run([str(path / 'probe')], check=True)


if __name__ == '__main__':
    unittest.main()
