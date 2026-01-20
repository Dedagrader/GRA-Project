#!/bin/bash
# filepath: /Users/hisha/Desktop/TUM/2. Semester/GRA/gra25sproject-t110/build.sh
echo "Building Cache Project!"
if make project; then
  echo "Build succeeded."
else
  echo "Build failed." >&2
  exit 1
fi

echo "Running help"
./project --help

# Run test case
echo "Running test case: test/test01_requests.csv"
./project --cycles 10000 test/test01_requests.csv