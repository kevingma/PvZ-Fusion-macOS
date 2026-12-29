# steps.py <control pipe> <steps file>...: sends the steps in these files to the running test copy, one line each
import os
import sys
import time

pipe = os.open(sys.argv[1], os.O_WRONLY | os.O_NONBLOCK)
for name in sys.argv[2:]:
    for line in open(name):
        step = line.strip()
        if step.startswith("+"):
            time.sleep(float(step[1:]))
        elif step:
            os.write(pipe, (step + "\n").encode())
