while [ 1 ]; do
    sleep 1;
    if make -q; then
        sleep 1;
    else
        clear; 
        make && ./assembler $1 $2
        make -t
    fi;
done;
