#!/bin/bash
set -e
echo "========================================"
echo " University of Birjand - OS1 HW2"
echo " Environment: $(uname -a)"
echo " GCC: $(gcc --version | head -1)"
echo " Whoami: $(whoami)  UID=$(id -u)"
echo "========================================"
echo
echo "===== [1-a] SJF Non-Preemptive ====="
gcc -O2 -o sjf sjf.c
printf '3\nP1 0 6\nP2 2 4\nP3 4 8\n' | ./sjf
echo
echo "===== [1-b] Round Robin ====="
gcc -O2 -o rr rr.c
printf '3\nP1 0 5\nP2 1 3\nP3 2 7\n2\n' | ./rr
echo
echo "===== [2] fork + nice (needs sudo for nice -5) ====="
gcc -O2 -o priority_nice priority_nice.c
if sudo -n true 2>/dev/null; then
  sudo ./priority_nice
else
  echo "(trying without sudo)"
  ./priority_nice
fi
echo
echo "===== DONE ====="
