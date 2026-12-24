#!/bin/bash
cd "$(dirname "$0")/../src"; O=$(cmd //c ".\\build.bat $1" 2>&1); R=$?; echo "$O" | grep -E "error|warning C" | head -20; echo "build $R"; exit $R
