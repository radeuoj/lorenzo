#!/usr/bin/bash

# Rulează acest fișier ca arbiter/tournament.sh din directorul ataxx-tools/
# (rădăcina repoului).

SAVE_DIR=~/Desktop/ataxx-games

rm -rf $SAVE_DIR
mkdir $SAVE_DIR

php ../ataxx-tools/arbiter/tournament.php \
    --binary ../andromeda/build/andromeda --name andromeda \
    --binary lorenzo --name lorenzo \
    --rounds 10 \
    --time 60

#    --binary human --name Karen \

