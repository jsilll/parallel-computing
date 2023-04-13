output=/tmp/tsp.out

processes = 2 4 8 16 32 64

for p in $processes; do
    rm -f ../benchmarks/mpi/$p.csv
    touch ../benchmarks/mpi/$p.csv
done

for file in ../tests/input/*.in; do 
    bname=$(basename $file)
    max=$(echo $bname | cut -d'-' -f2 | cut -d'.' -f1)
    for p in $processes; do
        echo -e "\033[34mTesting $file with $p processes:\033[0m"

        srun -n $p ./tsp-mpi $file $max 2>> ../benchmarks/mpi/$p.csv > $output

        if ! diff -q -c $output ../tests/output/${bname%.*}.out > /dev/null
        then
            echo -e "\033[31mFailure\n\033[0m"
            echo -e "\033[31m $(diff -c $output ../tests/output/${bname%.*}.out)\033[0m"
        else
            # Success in green
            echo -e "\033[32mSuccess\n\033[0m"
        fi
    done
done 

