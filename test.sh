# -- Function to run the test -- 
function run_test {
    # Get expected output file
    bname=$(basename $1)
    expected="tests/output/${bname%.*}.out"
    
    # Display test name in blue
    echo -e "\033[34mTesting $1:\033[0m"

    # Check if expected output file exists
    if [ ! -f $expected ]
    then
        echo -e "\033[31mError: expected output file does not exist\033[0m"
        exit 1
    fi

    # Get the max value for the test from first line of expected output
    max=$(head -n 1 $expected)
    # Increment max by 1
    max=$(echo "($max + 1)" | bc)

    echo -e "\033[34mMax value: $max\033[0m"

    # Run tsp on input and redirect stderr to stdout
    ./tsp $1 $max > $output

    # Compare output with expected output
    if ! diff -q -c $output $expected > /dev/null
    then
        echo -e "\033[31mFailure\n\033[0m"
        echo -e "\033[31m $(diff -c $output $expected)\033[0m"
    else
        # Success in green
        echo -e "\033[32mSuccess\n\033[0m"
    fi
}

# -- Main --

# File where output is written
output=/tmp/tsp.out

# Check if tsp executable exists
if [ ! -f tsp ]
then
    echo -e "\033[31mError: tsp executable does not exist\033[0m"
    exit 1
fi

# Check if an argument was given
if [ $# -eq 0 ]
then
    # Run test on all input files
    for file in tests/input/*.in
    do
        run_test $file
    done
else
    # Run test on given input file
    run_test $1
fi

# Remove output file
rm $output