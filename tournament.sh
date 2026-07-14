#!/usr/bin/bash

# Rulează acest fișier ca arbiter/tournament.sh din directorul ataxx-tools/
# (rădăcina repoului).

SAVE_DIR=~/Desktop/ataxx-games

rm -rf $SAVE_DIR
mkdir $SAVE_DIR

php ../ataxx-tools/arbiter/tournament.php \
    --binary lorenzo --name lorenzo \
    --binary ../andromeda/build/andromeda --name andromeda \
    --rounds 10 \
    --time 60
    # --binary ../fluxx --name fluxx \
    # --binary ../lorenzocc/lorenzo --name lorenzocc \
    # --jobs 16
    # --binary lorenzo2 --name lorenzo2 \
    # --binary lorenzo_naive_eval --name lorenzo_naive_eval \
    # --binary lorenzo_sort --name lorenzo_sort \
    # --binary ../lorenzo_good/lorenzo --name lorenzo_good \

#    --binary human --name Karen \

