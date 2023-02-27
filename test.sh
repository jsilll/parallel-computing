# Function to run the test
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

    # Run tsp on input and redirect stderr to stdout
    ./tsp $1 1000 > $output

    # Compare output with expected output
    if ! diff -q -c $output $expected > /dev/null
    then
        # Display diff
        echo -e "\033[31mError: output does not match expected output\033[0m"
        diff $output $expected
        exit 1
    fi

    # Success in green
    echo -e "\033[32mSuccess\n\033[0m"
}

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